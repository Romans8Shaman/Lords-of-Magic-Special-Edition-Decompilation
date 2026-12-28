#include "zutil.h"
static unsigned long crc_table[256];
static int crc_ready;
static void make_crc(void) {
    unsigned long c;
    int n, k;
    for (n = 0; n < 256; n++) {
        c = (unsigned long)n;
        for (k = 0; k < 8; k++)
            c = (c & 1) ? (0xedb88320UL ^ (c >> 1)) : (c >> 1);
        crc_table[n] = c;
    }
    crc_ready = 1;
}
unsigned long ZEXPORT crc32(unsigned long crc, const unsigned char *buf, unsigned len) {
    if (!crc_ready) make_crc();
    if (buf == Z_NULL) return 0;
    crc = crc ^ 0xffffffffUL;
    while (len--) crc = crc_table[(crc ^ *buf++) & 0xff] ^ (crc >> 8);
    return crc ^ 0xffffffffUL;
}
