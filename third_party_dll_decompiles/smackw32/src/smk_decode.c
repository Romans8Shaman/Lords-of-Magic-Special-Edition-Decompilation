/* Smacker (SMK2/SMK4) container parsing, Huffman trees and video decoding.
 * Written from the smackw32.dll disassembly / Ghidra output in ../ghidra_out_seeded
 * (tree builder at 0040aba0/0040ab00, frame setup at 004059e0, decoder entry 0040d820).
 */
#include "smk.h"
#include <stdlib.h>
#include <string.h>

/* ---------- bit reader, least-significant bit first ---------- */
typedef struct { const uint8_t *p; size_t len; size_t bit; } BR;

int br_bit(BR *b)
{
    size_t byte = b->bit >> 3;
    int v;
    if (byte >= b->len) { b->bit++; return 0; }
    v = (b->p[byte] >> (b->bit & 7)) & 1;
    b->bit++;
    return v;
}
uint32_t br_bits(BR *b, int n)
{
    uint32_t v = 0; int i;
    for (i = 0; i < n; i++) v |= (uint32_t)br_bit(b) << i;
    return v;
}

/* ---------- small 8-bit Huffman tree (used for the low/high bytes of big trees) ---------- */
typedef struct { uint8_t leaf; uint8_t value; int child[2]; } SNode;
typedef struct { SNode *n; int count, cap; int present; uint8_t single; } STree;

static int snode(STree *t)
{
    if (t->count >= t->cap) return -1;
    t->n[t->count].leaf = 0; t->n[t->count].child[0] = t->n[t->count].child[1] = -1;
    return t->count++;
}

int stree_build(STree *t, BR *b, int depth)
{
    int me;
    if (depth > 40) return -1;
    me = snode(t);
    if (me < 0) return -1;
    if (!br_bit(b)) {
        t->n[me].leaf = 1;
        t->n[me].value = (uint8_t)br_bits(b, 8);
        return me;
    }
    {
        int l = stree_build(t, b, depth + 1);
        int r;
        if (l < 0) return -1;
        r = stree_build(t, b, depth + 1);
        if (r < 0) return -1;
        t->n[me].child[0] = l;
        t->n[me].child[1] = r;
    }
    return me;
}

int stree_read(STree *t, BR *b)
{
    int leaves = 0, i;
    if (!br_bit(b)) { t->present = 0; t->single = 0; return 0; }
    t->cap = 600; t->count = 0;
    t->n = calloc((size_t)t->cap, sizeof(SNode));
    if (!t->n) return -1;
    if (stree_build(t, b, 0) < 0) return -1;
    br_bit(b);
    for (i = 0; i < t->count; i++) if (t->n[i].leaf) leaves++;
    if (leaves <= 1) { t->present = 0; t->single = leaves ? t->n[0].value : 0; }
    else t->present = 1;
    return 0;
}

uint8_t stree_decode(STree *t, BR *b)
{
    int k = 0;
    if (!t->present) return t->single;
    while (!t->n[k].leaf) {
        k = t->n[k].child[br_bit(b)];
        if (k < 0) return 0;
    }
    return t->n[k].value;
}

/* ---------- big tree: nodes stored as flat array, leaves are 16-bit values ---------- */
#define SMK_NODE 0x80000000u

typedef struct {
    uint32_t *v;      /* node: SMK_NODE | offset to right child; leaf: value */
    int count, cap;
    int last[3];
    uint16_t esc[3];
    STree lo, hi;
} BTree;

static int btree_build(BTree *t, BR *b, int depth)
{
    int me;
    if (depth > 600 || t->count >= t->cap) return -1;
    if (!br_bit(b)) {
        uint16_t lo = stree_decode(&t->lo, b);
        uint16_t hi = stree_decode(&t->hi, b);
        uint16_t val = (uint16_t)(lo | (hi << 8));
        int k;
        for (k = 0; k < 3; k++) if (val == t->esc[k]) { t->last[k] = t->count; val = 0; break; }
        t->v[t->count++] = val;
        return 1;
    }
    me = t->count++;
    {
        int l = btree_build(t, b, depth + 1);
        int r;
        if (l < 0) return -1;
        t->v[me] = SMK_NODE | (uint32_t)l;
        r = btree_build(t, b, depth + 1);
        if (r < 0) return -1;
        return l + r + 1;
    }
}

static int btree_read(BTree *t, BR *b, uint32_t size)
{
    int k;
    if (!br_bit(b)) { /* tree absent */
        t->v = calloc(4, sizeof(uint32_t));
        if (!t->v) return -1;
        t->v[0] = 0; t->count = 1;
        t->last[0] = t->last[1] = t->last[2] = 1;
        return 0;
    }
    if (stree_read(&t->lo, b) < 0) return -1;
    if (stree_read(&t->hi, b) < 0) return -1;
    for (k = 0; k < 3; k++) t->esc[k] = (uint16_t)br_bits(b, 16);
    t->last[0] = t->last[1] = t->last[2] = -1;
    t->cap = (int)((size + 3) >> 2) + 4;
    t->count = 0;
    t->v = calloc((size_t)t->cap + 4, sizeof(uint32_t));
    if (!t->v) return -1;
    if (btree_build(t, b, 0) < 0) return -1;
    br_bit(b);
    for (k = 0; k < 3; k++) if (t->last[k] == -1) { t->last[k] = t->count; t->v[t->count++] = 0; }
    return 0;
}

static void btree_reset(BTree *t)
{
    int k;
    if (!t->v) return;
    for (k = 0; k < 3; k++)
        if (t->last[k] >= 0 && t->last[k] < t->count) t->v[t->last[k]] = 0;
}

static int btree_code(BTree *t, BR *b)
{
    int k = 0, v;
    if (!t->v || t->count <= 0) return 0;
    while (t->v[k] & SMK_NODE) {
        if (br_bit(b)) k += (int)(t->v[k] & ~SMK_NODE);
        k++;
        if (k < 0 || k >= t->count) return 0;
    }
    v = (int)t->v[k];
    if (t->last[0] < 0 || t->last[0] >= t->count || t->last[1] < 0 || t->last[1] >= t->count ||
        t->last[2] < 0 || t->last[2] >= t->count) return v;
    if (v != (int)t->v[t->last[0]]) {
        t->v[t->last[2]] = t->v[t->last[1]];
        t->v[t->last[1]] = t->v[t->last[0]];
        t->v[t->last[0]] = (uint32_t)v;
    }
    return v;
}

static void btree_free(BTree *t)
{
    free(t->v); free(t->lo.n); free(t->hi.n);
    memset(t, 0, sizeof(*t));
}

struct SmkTrees { BTree mmap, mclr, full, type; };

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }

int smk_parse(SmkFile *f, uint8_t *data, size_t size)
{
    uint32_t tree_size, n;
    size_t p;
    int i;
    memset(f, 0, sizeof(*f));
    if (size < 104) return -1;
    if (memcmp(data, "SMK2", 4) && memcmp(data, "SMK4", 4)) return -1;
    f->data = data; f->size = size;
    f->smk4 = data[3] == '4';
    f->width = rd32(data + 4);
    f->height = rd32(data + 8);
    f->frames = rd32(data + 12);
    f->fps_field = (int32_t)rd32(data + 16);
    f->flags = rd32(data + 20);
    for (i = 0; i < 7; i++) f->audio_max[i] = rd32(data + 24 + 4 * i);
    tree_size = rd32(data + 52);
    f->tree_size = tree_size;
    f->mmap_size = rd32(data + 56);
    f->mclr_size = rd32(data + 60);
    f->full_size = rd32(data + 64);
    f->type_size = rd32(data + 68);
    for (i = 0; i < 7; i++) f->audio_rate[i] = rd32(data + 72 + 4 * i);
    /* Reject headers whose sizes cannot describe a real file before allocating.
     * Every shipped movie is 500x292 or 640x480 with at most 1098 frames. */
    if (f->width == 0 || f->height == 0 || f->width > 8192 || f->height > 8192) return -1;
    if ((uint64_t)f->width * f->height > 8192ull * 8192ull) return -1;
    if (f->frames > 0x1000000u) return -1;
    n = f->frames + ((f->flags & 1) ? 1 : 0);
    f->nframes_stored = n;
    p = 104;
    if ((uint64_t)p + 5ull * n + tree_size > size) return -1;
    f->frame_sizes = malloc(sizeof(uint32_t) * ((size_t)n + 1));
    if (!f->frame_sizes) return -1;
    for (i = 0; i < (int)n; i++) f->frame_sizes[i] = rd32(data + p + 4 * i);
    f->frame_types = data + p + 4 * n;
    f->trees_off = p + 5 * n;
    f->frames_off = f->trees_off + tree_size;
    f->frame_off = malloc(sizeof(uint32_t) * ((size_t)n + 1));
    if (!f->frame_off) return -1;
    {
        uint32_t off = (uint32_t)f->frames_off;
        for (i = 0; i < (int)n; i++) { f->frame_off[i] = off; off += f->frame_sizes[i] & ~3u; }
    }
    /* decode the four Huffman trees */
    {
        BR b;
        SmkTrees *t = calloc(1, sizeof(SmkTrees));
        if (!t) return -1;
        f->trees = t;
        b.p = data + f->trees_off; b.len = tree_size; b.bit = 0;
        if (btree_read(&t->mmap, &b, f->mmap_size) < 0) return -1;
        if (btree_read(&t->mclr, &b, f->mclr_size) < 0) return -1;
        if (btree_read(&t->full, &b, f->full_size) < 0) return -1;
        if (btree_read(&t->type, &b, f->type_size) < 0) return -1;
    }
    f->frame = calloc((size_t)f->width * f->height + 16, 1);
    if (!f->frame) return -1;
    return 0;
}

void smk_free(SmkFile *f)
{
    if (f->trees) {
        btree_free(&f->trees->mmap); btree_free(&f->trees->mclr);
        btree_free(&f->trees->full); btree_free(&f->trees->type);
        free(f->trees);
    }
    free(f->frame_sizes); free(f->frame_off); free(f->frame);
    free(f->data);
    memset(f, 0, sizeof(*f));
}

static const uint8_t pal6[64] = {
    0x00, 0x04, 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30, 0x34, 0x38, 0x3C,
    0x41, 0x45, 0x49, 0x4D, 0x51, 0x55, 0x59, 0x5D, 0x61, 0x65, 0x69, 0x6D, 0x71, 0x75, 0x79, 0x7D,
    0x82, 0x86, 0x8A, 0x8E, 0x92, 0x96, 0x9A, 0x9E, 0xA2, 0xA6, 0xAA, 0xAE, 0xB2, 0xB6, 0xBA, 0xBE,
    0xC3, 0xC7, 0xCB, 0xCF, 0xD3, 0xD7, 0xDB, 0xDF, 0xE3, 0xE7, 0xEB, 0xEF, 0xF3, 0xF7, 0xFB, 0xFF };

/* returns bytes consumed, or -1 */
static int palette_chunk(SmkFile *f, const uint8_t *p, size_t avail)
{
    uint8_t old[768];
    size_t pos = 1, out = 0;
    int sz;
    if (avail < 1) return -1;
    memcpy(old, f->pal, 768);
    sz = p[0] * 4;
    if ((size_t)sz > avail) return -1;
    while (out < 256 && pos < (size_t)sz) {
        uint8_t t = p[pos];
        if (t & 0x80) {
            int cnt = (t & 0x7f) + 1;
            pos += 1;
            out += (size_t)cnt;
        } else if (t & 0x40) {
            int cnt, off;
            if (pos + 1 >= (size_t)sz) return -1;
            cnt = (t & 0x3f) + 1;
            off = p[pos + 1];
            pos += 2;
            if (off + cnt > 256) return -1;
            while (cnt-- && out < 256) {
                memcpy(f->pal + out * 3, old + off * 3, 3);
                out++; off++;
            }
        } else {
            if (pos + 2 >= (size_t)sz) return -1;
            f->pal[out * 3 + 0] = pal6[t & 0x3f];
            f->pal[out * 3 + 1] = pal6[p[pos + 1] & 0x3f];
            f->pal[out * 3 + 2] = pal6[p[pos + 2] & 0x3f];
            pos += 3;
            out++;
        }
    }
    return sz;
}

static const int block_runs[64] = {
      1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16,
     17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
     33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
     49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 128, 256, 512, 1024, 2048 };

static int decode_video(SmkFile *f, const uint8_t *p, size_t len)
{
    BR b;
    SmkTrees *t = f->trees;
    int bw = (int)f->width >> 2, bh = (int)f->height >> 2;
    int blocks = bw * bh, blk = 0;
    int W = (int)f->width;
    b.p = p; b.len = len; b.bit = 0;
    btree_reset(&t->mmap); btree_reset(&t->mclr); btree_reset(&t->full); btree_reset(&t->type);
    while (blk < blocks) {
        int type = btree_code(&t->type, &b);
        int run = block_runs[(type >> 2) & 0x3f];
        switch (type & 3) {
        case 0: /* mono */
            while (run-- && blk < blocks) {
                int clr = btree_code(&t->mclr, &b);
                int map = btree_code(&t->mmap, &b);
                int hi = (clr >> 8) & 0xff, lo = clr & 0xff;
                uint8_t *o = f->frame + (blk / bw) * W * 4 + (blk % bw) * 4;
                int i, k;
                for (i = 0; i < 4; i++) {
                    for (k = 0; k < 4; k++) o[k] = (uint8_t)((map & (1 << k)) ? hi : lo);
                    map >>= 4;
                    o += W;
                }
                blk++;
            }
            break;
        case 1: { /* full */
            int mode = 0;
            if (f->smk4) {
                if (br_bit(&b)) mode = 1;
                else if (br_bit(&b)) mode = 2;
            }
            while (run-- && blk < blocks) {
                uint8_t *o = f->frame + (blk / bw) * W * 4 + (blk % bw) * 4;
                int i;
                if (mode == 0) {
                    for (i = 0; i < 4; i++) {
                        int p1 = btree_code(&t->full, &b);
                        int p0 = btree_code(&t->full, &b);
                        o[2] = (uint8_t)p1; o[3] = (uint8_t)(p1 >> 8);
                        o[0] = (uint8_t)p0; o[1] = (uint8_t)(p0 >> 8);
                        o += W;
                    }
                } else if (mode == 1) {
                    for (i = 0; i < 2; i++) {
                        int px = btree_code(&t->full, &b);
                        o[0] = o[1] = (uint8_t)px; o[2] = o[3] = (uint8_t)(px >> 8); o += W;
                        o[0] = o[1] = (uint8_t)px; o[2] = o[3] = (uint8_t)(px >> 8); o += W;
                    }
                } else {
                    for (i = 0; i < 2; i++) {
                        int p2 = btree_code(&t->full, &b);
                        int p1 = btree_code(&t->full, &b);
                        o[0] = (uint8_t)p1; o[1] = (uint8_t)(p1 >> 8);
                        o[2] = (uint8_t)p2; o[3] = (uint8_t)(p2 >> 8); o += W;
                        o[0] = (uint8_t)p1; o[1] = (uint8_t)(p1 >> 8);
                        o[2] = (uint8_t)p2; o[3] = (uint8_t)(p2 >> 8); o += W;
                    }
                }
                blk++;
            }
            break; }
        case 2: /* skip */
            while (run-- && blk < blocks) blk++;
            break;
        case 3: { /* fill */
            uint8_t col = (uint8_t)(type >> 8);
            while (run-- && blk < blocks) {
                uint8_t *o = f->frame + (blk / bw) * W * 4 + (blk % bw) * 4;
                int i;
                for (i = 0; i < 4; i++) { memset(o, col, 4); o += W; }
                blk++;
            }
            break; }
        }
    }
    return 0;
}

/* Locate chunks of stored frame i. */
int smk_decode_frame(SmkFile *f, uint32_t i)
{
    const uint8_t *p, *end;
    uint32_t fsize;
    uint8_t flags;
    int k;
    if (i >= f->nframes_stored) return -1;
    fsize = f->frame_sizes[i] & ~3u;
    if ((size_t)f->frame_off[i] + fsize > f->size) return -1;
    p = f->data + f->frame_off[i];
    end = p + fsize;
    flags = f->frame_types[i];
    f->palette_changed = 0;
    for (k = 0; k < 7; k++) { f->audio[k] = NULL; f->audio_len[k] = 0; }
    if (flags & 1) {
        int used = palette_chunk(f, p, (size_t)(end - p));
        if (used < 0) return -1;
        p += used;
        f->palette_changed = 1;
    }
    for (k = 0; k < 7; k++) {
        if (flags & (2 << k)) {
            uint32_t clen;
            if (end - p < 4) return -1;
            clen = rd32(p);
            if (clen < 4 || p + clen > end) return -1;
            f->audio[k] = p; f->audio_len[k] = clen;
            p += clen;
        }
    }
    f->video = p; f->video_len = (uint32_t)(end - p);
    if (end > p) decode_video(f, p, (size_t)(end - p));
    f->cur = i;
    return 0;
}
