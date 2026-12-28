#include <stdlib.h>
#include <stdio.h>
/* Shared bit reader / small Huffman tree from smk_decode.c */
#include <stdint.h>
#include <stddef.h>
typedef struct { const uint8_t *p; size_t len; size_t bit; } BR;
typedef struct { uint8_t leaf; uint8_t value; int child[2]; } SNode;
typedef struct { SNode *n; int count, cap; int present; uint8_t single; } STree;
int br_bit(BR *b);
uint32_t br_bits(BR *b, int n);
int stree_read(STree *t, BR *b);
uint8_t stree_decode(STree *t, BR *b);
typedef BR ABR;
typedef STree ATree;
static inline void abr_init(ABR *b, const uint8_t *p, size_t len) { b->p = p; b->len = len; b->bit = 0; }
#define abr_bit br_bit
#define abr_bits br_bits
#define atree_read stree_read
#define atree_decode stree_decode
static inline void atree_free(ATree *t) { free(t->n); t->n = NULL; }
int stree_build(STree *t, BR *b, int depth);
/* Audio trees are always present, wrapped in one skipped bit on each side. */
static inline int atree_read_audio(ATree *t, ABR *b)
{
    int leaves = 0, i;
    abr_bit(b);
    t->cap = 600; t->count = 0;
    t->n = calloc((size_t)t->cap, sizeof(SNode));
    if (!t->n) return -1;
    if (stree_build(t, b, 0) < 0) return -1;
    abr_bit(b);
    for (i = 0; i < t->count; i++) if (t->n[i].leaf) { leaves++; }
    if (leaves <= 1) { t->present = 0; t->single = leaves ? t->n[0].value : 0; }
    else t->present = 1;
    return 0;
}
