#ifndef SMK_H
#define SMK_H
#include <stdint.h>
#include <stddef.h>

typedef struct SmkTrees SmkTrees;

typedef struct SmkFile {
    uint8_t *data; size_t size;
    int smk4;
    uint32_t width, height, frames, flags, nframes_stored;
    int32_t fps_field;
    uint32_t audio_max[7], audio_rate[7];
    uint32_t tree_size, mmap_size, mclr_size, full_size, type_size;
    uint32_t *frame_sizes, *frame_off;
    const uint8_t *frame_types;
    size_t trees_off, frames_off;
    SmkTrees *trees;
    uint8_t *frame;          /* decoded 8-bit image, width*height */
    uint8_t pal[768];        /* current palette, RGB */
    int palette_changed;
    uint32_t cur;
    const uint8_t *audio[7]; uint32_t audio_len[7];
    const uint8_t *video; uint32_t video_len;
} SmkFile;

int smk_parse(SmkFile *f, uint8_t *data, size_t size);
int smk_decode_frame(SmkFile *f, uint32_t i);
void smk_free(SmkFile *f);

#endif
int smk_decode_audio(const uint8_t *chunk, uint32_t chunk_len, uint8_t *out, uint32_t out_cap, int *stereo_out, int *bits16_out);
