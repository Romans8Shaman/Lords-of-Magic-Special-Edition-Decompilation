#include <stdio.h>
/* Smacker audio (packed DPCM) decoding. Trees reuse the small-tree reader in smk_decode.c
 * through the exported helpers below. */
#include "smk.h"
#include <stdlib.h>
#include <string.h>

/* small-tree helpers exported from smk_decode.c via smk_audio_internal.h */
#include "smk_audio_internal.h"

/* Audio chunk layout: u32 chunk_len, u32 unpacked_len, then bitstream.
 * Returns number of output bytes, or -1. out must hold unpacked_len bytes. */
int smk_decode_audio(const uint8_t *chunk, uint32_t chunk_len, uint8_t *out, uint32_t out_cap,
                     int *stereo_out, int *bits16_out)
{
    ABR b;
    uint32_t unp, written = 0;
    int stereo, bits, ntrees, i;
    ATree tr[4];
    if (chunk_len < 8) return 0;
    unp = (uint32_t)chunk[4] | ((uint32_t)chunk[5] << 8) | ((uint32_t)chunk[6] << 16) | ((uint32_t)chunk[7] << 24);
    if (unp > out_cap) unp = out_cap;
    abr_init(&b, chunk + 8, chunk_len - 8);
    if (!abr_bit(&b)) return 0;
    stereo = abr_bit(&b);
    bits = abr_bit(&b);
    if (stereo_out) *stereo_out = stereo;
    if (bits16_out) *bits16_out = bits;
    ntrees = 1 << (bits + stereo);
    memset(tr, 0, sizeof tr);
    for (i = 0; i < ntrees; i++) {
        if (atree_read_audio(&tr[i], &b) < 0) { for (i = 0; i < 4; i++) atree_free(&tr[i]); return -1; }
    }
    if (bits) {
        uint16_t pred[2] = { 0, 0 };
        int16_t *o = (int16_t *)out;
        uint32_t count = unp / 2;
        for (i = stereo; i >= 0; i--) {
            uint32_t v = abr_bits(&b, 16);
            /* stored high byte first */
            pred[i] = (uint16_t)(((v & 0xff) << 8) | (v >> 8));
        }
        for (i = 0; i <= stereo; i++) { if ((uint32_t)i < count) o[i] = (int16_t)pred[i]; }
        for (; (uint32_t)i < count; i++) {
            unsigned idx = 2u * (unsigned)(i & stereo);
            uint32_t lo = atree_decode(&tr[idx], &b);
            uint32_t hi = atree_decode(&tr[idx + 1], &b);
            uint16_t val = (uint16_t)(lo | (hi << 8));
            pred[idx / 2] = (uint16_t)(pred[idx / 2] + val);
            o[i] = (int16_t)pred[idx / 2];
        }
        written = (count) * 2;
    } else {
        uint8_t pred[2];
        for (i = stereo; i >= 0; i--) { pred[i] = (uint8_t)abr_bits(&b, 8); }
        for (i = 0; i <= stereo && (uint32_t)i < unp; i++) out[i] = pred[i];
        for (; (uint32_t)i < unp; i++) {
            unsigned idx = (unsigned)(i & stereo);
            pred[idx] = (uint8_t)(pred[idx] + atree_decode(&tr[idx], &b));
            out[i] = pred[idx];
        }
        written = unp;
    }
    for (i = 0; i < 4; i++) atree_free(&tr[i]);
    return (int)written;
}
