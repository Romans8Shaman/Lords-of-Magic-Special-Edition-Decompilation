/* storm.dll reimplementation for Lords of Magic Special Edition.
 *
 * Behaviour reconstructed from Blizzard Storm Library 1.06 (1998).
 * Exports are ordinal-only. lomse.exe imports:
 *   SNet 101,102,103,104,105,107,109,113,114,116,117,118,121,123,127,130
 *   SFileCloseArchive 252, SFileCloseFile 253, SFileGetFileSize 265,
 *   SFileOpenArchive 266, SFileOpenFileEx 268, SFileReadFile 269,
 *   StormDestroy 301, SMemAlloc 401, SMemFree 403, SErrSuppressErrors 468.
 *
 * MPQ reading covers the archives shipped with the game: encrypted hash and
 * block tables, encrypted sectors, PKWARE implode, and zlib sectors.
 */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "zlib/zlib.h"
#include "blast/blast.h"

#define MPQ_FILE_IMPLODE     0x00000100u
#define MPQ_FILE_COMPRESS    0x00000200u
#define MPQ_FILE_ENCRYPTED   0x00010000u
#define MPQ_FILE_FIX_KEY     0x00020000u
#define MPQ_FILE_SINGLE_UNIT 0x01000000u
#define MPQ_FILE_EXISTS      0x80000000u

#define HASH_EMPTY   0xFFFFFFFFu
#define HASH_DELETED 0xFFFFFFFEu

static uint32_t crypt_table[0x500];
static int crypt_ready;
static CRITICAL_SECTION storm_cs;
static int storm_cs_ready;
static DWORD last_error;

static void init_crypt(void)
{
    uint32_t seed = 0x00100001u;
    int i, j;
    if (crypt_ready) return;
    for (i = 0; i < 0x100; i++) {
        int idx = i;
        for (j = 0; j < 5; j++) {
            uint32_t t1, t2;
            seed = (seed * 125u + 3u) % 0x2AAAABu;
            t1 = (seed & 0xFFFFu) << 16;
            seed = (seed * 125u + 3u) % 0x2AAAABu;
            t2 = seed & 0xFFFFu;
            crypt_table[idx] = t1 | t2;
            idx += 0x100;
        }
    }
    crypt_ready = 1;
}

static uint32_t hash_string(const char *s, uint32_t type)
{
    uint32_t s1 = 0x7FED7FEDu;
    uint32_t s2 = 0xEEEEEEEEu;
    init_crypt();
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
        if (c == '/') c = '\\';
        s1 = crypt_table[(type << 8) + c] ^ (s1 + s2);
        s2 = c + s1 + s2 + (s2 << 5) + 3u;
    }
    return s1;
}

static void decrypt_block(uint32_t *data, uint32_t count, uint32_t key)
{
    uint32_t s2 = 0xEEEEEEEEu;
    uint32_t i;
    init_crypt();
    for (i = 0; i < count; i++) {
        uint32_t r;
        s2 += crypt_table[0x400 + (key & 0xFF)];
        r = data[i] ^ (key + s2);
        data[i] = r;
        key = ((~key << 21) + 0x11111111u) | (key >> 11);
        s2 = r + s2 + (s2 << 5) + 3u;
    }
}

typedef struct HashEnt {
    uint32_t a, b;
    uint16_t locale, platform;
    uint32_t block;
} HashEnt;

typedef struct BlockEnt {
    uint32_t pos, csize, fsize, flags;
} BlockEnt;

typedef struct Archive {
    uint32_t magic;
    HANDLE file;
    char path[MAX_PATH];
    uint32_t priority;
    uint32_t sector_size;
    uint32_t hash_count;
    uint32_t block_count;
    HashEnt *hash;
    BlockEnt *block;
    struct Archive *next;
} Archive;

typedef struct StormFile {
    uint32_t magic;
    Archive *arc;
    uint32_t block_index;
    uint32_t pos;
    uint32_t size;
    uint8_t *data;      /* fully decoded contents, owned */
    HANDLE disk;       /* INVALID_HANDLE_VALUE if archive file */
    struct StormFile *next;
} StormFile;

#define ARC_MAGIC  0x53544152u
#define FILE_MAGIC 0x5354464Cu

static Archive *archives;
static StormFile *files;

static void lock_storm(void)
{
    if (!storm_cs_ready) {
        InitializeCriticalSection(&storm_cs);
        storm_cs_ready = 1;
    }
    EnterCriticalSection(&storm_cs);
}

static void unlock_storm(void)
{
    LeaveCriticalSection(&storm_cs);
}

static int read_at(HANDLE h, uint32_t off, void *buf, uint32_t len)
{
    DWORD got = 0;
    if (SetFilePointer(h, (LONG)off, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
        return 0;
    if (!ReadFile(h, buf, len, &got, NULL) || got != len)
        return 0;
    return 1;
}

static const char *base_name(const char *name)
{
    const char *p = name;
    const char *b = name;
    for (; *p; p++) {
        if (*p == '\\' || *p == '/') b = p + 1;
    }
    return b;
}

/* ---- decompression ---- */

typedef struct BlastIn {
    const uint8_t *data;
    uint32_t len;
    int used;
} BlastIn;

static unsigned storm_blast_in(void *desc, unsigned char **buf)
{
    BlastIn *in = (BlastIn *)desc;
    if (in->used) return 0;
    in->used = 1;
    *buf = (unsigned char *)in->data;
    return in->len;
}

typedef struct BlastOut {
    uint8_t *out;
    uint32_t cap;
    uint32_t len;
} BlastOut;

static int storm_blast_out(void *desc, unsigned char *buf, unsigned len)
{
    BlastOut *o = (BlastOut *)desc;
    if (o->len + len > o->cap) return 1;
    memcpy(o->out + o->len, buf, len);
    o->len += len;
    return 0;
}

static int explode_pk(const uint8_t *in, uint32_t in_len, uint8_t *out, uint32_t out_cap, uint32_t *out_len)
{
    BlastIn bi;
    BlastOut bo;
    int rc;
    bi.data = in;
    bi.len = in_len;
    bi.used = 0;
    bo.out = out;
    bo.cap = out_cap;
    bo.len = 0;
    rc = blast(storm_blast_in, &bi, storm_blast_out, &bo, NULL, NULL);
    if (rc != 0) return 0;
    *out_len = bo.len;
    return 1;
}

static int inflate_zlib(const uint8_t *in, uint32_t in_len, uint8_t *out, uint32_t out_cap, uint32_t *out_len)
{
    z_stream zs;
    int rc;
    memset(&zs, 0, sizeof(zs));
    zs.next_in = (Bytef *)in;
    zs.avail_in = in_len;
    zs.next_out = out;
    zs.avail_out = out_cap;
    if (inflateInit(&zs) != Z_OK) return 0;
    rc = inflate(&zs, Z_FINISH);
    *out_len = (uint32_t)zs.total_out;
    inflateEnd(&zs);
    return rc == Z_STREAM_END || (rc == Z_OK && zs.avail_out == 0) || *out_len > 0;
}

static int decompress_sector(const uint8_t *in, uint32_t in_len, uint8_t *out, uint32_t want, uint32_t flags)
{
    uint32_t got = 0;
    if (in_len == want) {
        memcpy(out, in, want);
        return 1;
    }
    if (flags & MPQ_FILE_IMPLODE) {
        if (!explode_pk(in, in_len, out, want, &got)) return 0;
        return got == want || got > 0;
    }
    if (in_len < 1) return 0;
    {
        uint8_t type = in[0];
        const uint8_t *payload = in + 1;
        uint32_t plen = in_len - 1;
        if (type == 0x08) {
            if (!explode_pk(payload, plen, out, want, &got)) return 0;
            return 1;
        }
        if (type == 0x02) {
            if (!inflate_zlib(payload, plen, out, want, &got)) return 0;
            return 1;
        }
        /* stored after a method byte that we do not implement */
        if (plen == want) {
            memcpy(out, payload, want);
            return 1;
        }
    }
    return 0;
}

static uint8_t *decode_block(Archive *arc, uint32_t bi, const char *name)
{
    BlockEnt *b;
    uint8_t *raw = NULL;
    uint8_t *out = NULL;
    uint32_t key = 0;
    if (bi >= arc->block_count) return NULL;
    b = &arc->block[bi];
    if (!(b->flags & MPQ_FILE_EXISTS)) return NULL;
    if (b->fsize == 0) {
        out = (uint8_t *)malloc(1);
        return out;
    }
    raw = (uint8_t *)malloc(b->csize ? b->csize : 1);
    if (!raw) return NULL;
    if (!read_at(arc->file, b->pos, raw, b->csize)) {
        free(raw);
        return NULL;
    }
    if (b->flags & MPQ_FILE_ENCRYPTED) {
        key = hash_string(base_name(name), 3);
        if (b->flags & MPQ_FILE_FIX_KEY)
            key = (key + b->pos) ^ b->fsize;
    }
    out = (uint8_t *)malloc(b->fsize);
    if (!out) {
        free(raw);
        return NULL;
    }

    if (arc->sector_size == 0) {
        free(raw); free(out); return NULL;
    }

    if (!(b->flags & (MPQ_FILE_IMPLODE | MPQ_FILE_COMPRESS))) {
        if (b->flags & MPQ_FILE_ENCRYPTED) {
            uint32_t off = 0;
            while (off < b->csize) {
                uint32_t chunk = b->csize - off;
                if (chunk > arc->sector_size) chunk = arc->sector_size;
                decrypt_block((uint32_t *)(raw + off), chunk / 4, key + off / arc->sector_size);
                off += arc->sector_size;
            }
        }
        memcpy(out, raw, b->fsize < b->csize ? b->fsize : b->csize);
        if (b->fsize > b->csize) memset(out + b->csize, 0, b->fsize - b->csize);
        free(raw);
        return out;
    }

    if (b->flags & MPQ_FILE_SINGLE_UNIT) {
        if (b->flags & MPQ_FILE_ENCRYPTED)
            decrypt_block((uint32_t *)raw, b->csize / 4, key);
        if (!decompress_sector(raw, b->csize, out, b->fsize, b->flags)) {
            free(raw); free(out); return NULL;
        }
        free(raw);
        return out;
    }

    {
        uint32_t ns = (uint32_t)(((uint64_t)b->fsize + arc->sector_size - 1) / arc->sector_size);
        uint32_t table_bytes;
        if (ns == 0 || ns > 0x10000000u) {
            free(raw); free(out); return NULL;
        }
        table_bytes = (ns + 1) * 4;
        if (table_bytes < 8) {
            free(raw); free(out); return NULL;
        }
        uint32_t *offs;
        uint32_t s;
        if (b->csize < table_bytes) {
            free(raw); free(out); return NULL;
        }
        offs = (uint32_t *)malloc(table_bytes);
        if (!offs) {
            free(raw); free(out); return NULL;
        }
        memcpy(offs, raw, table_bytes);
        if (b->flags & MPQ_FILE_ENCRYPTED)
            decrypt_block(offs, ns + 1, key - 1);
        for (s = 0; s < ns; s++) {
            uint32_t start = offs[s];
            uint32_t end = offs[s + 1];
            uint32_t clen;
            uint32_t want = arc->sector_size;
            uint8_t *chunk;
            if (s == ns - 1) want = b->fsize - s * arc->sector_size;
            if (end < start || end > b->csize) {
                free(offs); free(raw); free(out); return NULL;
            }
            clen = end - start;
            chunk = (uint8_t *)malloc(clen ? clen : 1);
            if (!chunk) {
                free(offs); free(raw); free(out); return NULL;
            }
            memcpy(chunk, raw + start, clen);
            if (b->flags & MPQ_FILE_ENCRYPTED)
                decrypt_block((uint32_t *)chunk, clen / 4, key + s);
            if (!decompress_sector(chunk, clen, out + s * arc->sector_size, want, b->flags)) {
                free(chunk); free(offs); free(raw); free(out); return NULL;
            }
            free(chunk);
        }
        free(offs);
    }
    free(raw);
    return out;
}

static int find_block(Archive *arc, const char *name, uint32_t *bi_out)
{
    uint32_t n = arc->hash_count;
    uint32_t i, start;
    uint32_t ha, hb;
    if (!n) return 0;
    start = hash_string(name, 0) % n;
    ha = hash_string(name, 1);
    hb = hash_string(name, 2);
    i = start;
    do {
        HashEnt *e = &arc->hash[i];
        if (e->block == HASH_EMPTY) return 0;
        if (e->a == ha && e->b == hb && e->block < HASH_DELETED)
            { *bi_out = e->block; return 1; }
        i = (i + 1) % n;
    } while (i != start);
    return 0;
}

static int load_archive(Archive *arc)
{
    uint8_t hdr[32];
    uint32_t header_size, hash_pos, block_pos, hash_count, block_count;
    uint16_t sector_shift;
    uint32_t offset = 0;
    uint8_t probe[4];
    if (!read_at(arc->file, 0, probe, 4)) return 0;
    if (memcmp(probe, "MPQ\x1a", 4) != 0) {
        /* scan first 1MB for an embedded header */
        uint32_t off;
        int found = 0;
        for (off = 0x200; off < 0x100000; off += 0x200) {
            if (!read_at(arc->file, off, probe, 4)) break;
            if (memcmp(probe, "MPQ\x1a", 4) == 0) { offset = off; found = 1; break; }
        }
        if (!found) return 0;
    }
    if (!read_at(arc->file, offset, hdr, 32)) return 0;
    header_size = *(uint32_t *)(hdr + 4);
    sector_shift = *(uint16_t *)(hdr + 14);
    hash_pos = *(uint32_t *)(hdr + 16);
    block_pos = *(uint32_t *)(hdr + 20);
    hash_count = *(uint32_t *)(hdr + 24);
    block_count = *(uint32_t *)(hdr + 28);
    (void)header_size;
    /* sector size is 512 << shift; reject shifts that would overflow the 32-bit shift */
    if (sector_shift > 16) return 0;
    arc->sector_size = 512u << sector_shift;
    arc->hash_count = hash_count;
    arc->block_count = block_count;
    if (hash_count == 0 || hash_count > 0x100000 || block_count > 0x100000) return 0;
    arc->hash = (HashEnt *)malloc((size_t)hash_count * sizeof(HashEnt));
    arc->block = (BlockEnt *)malloc(((size_t)block_count ? (size_t)block_count : 1) * sizeof(BlockEnt));
    if (!arc->hash || !arc->block) return 0;
    if (!read_at(arc->file, offset + hash_pos, arc->hash, hash_count * 16)) return 0;
    if (!read_at(arc->file, offset + block_pos, arc->block, block_count * 16)) return 0;
    decrypt_block((uint32_t *)arc->hash, hash_count * 4, hash_string("(hash table)", 3));
    decrypt_block((uint32_t *)arc->block, block_count * 4, hash_string("(block table)", 3));
    if (offset) {
        uint32_t i;
        for (i = 0; i < block_count; i++)
            arc->block[i].pos += offset;
    }
    return 1;
}

static Archive *find_archive_handle(HANDLE h)
{
    Archive *a;
    for (a = archives; a; a = a->next)
        if ((HANDLE)a == h && a->magic == ARC_MAGIC) return a;
    return NULL;
}

static StormFile *find_file_handle(HANDLE h)
{
    StormFile *f;
    for (f = files; f; f = f->next)
        if ((HANDLE)f == h && f->magic == FILE_MAGIC) return f;
    return NULL;
}

/* 266 SFileOpenArchive */
BOOL __stdcall SFileOpenArchive(const char *name, DWORD priority, DWORD flags, HANDLE *out)
{
    Archive *arc;
    HANDLE hf;
    (void)flags;
    if (out) *out = NULL;
    if (!name || !name[0] || !out) {
        last_error = 0x57;
        SetLastError(0x57);
        return FALSE;
    }
    hf = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) {
        last_error = GetLastError();
        return FALSE;
    }
    arc = (Archive *)calloc(1, sizeof(Archive));
    if (!arc) {
        CloseHandle(hf);
        return FALSE;
    }
    arc->magic = ARC_MAGIC;
    arc->file = hf;
    arc->priority = priority;
    lstrcpynA(arc->path, name, MAX_PATH);
    if (!load_archive(arc)) {
        CloseHandle(hf);
        free(arc->hash);
        free(arc->block);
        free(arc);
        last_error = 0x85100065; /* STORM_ERROR_NOT_ARCHIVE-ish */
        return FALSE;
    }
    lock_storm();
    arc->next = archives;
    archives = arc;
    unlock_storm();
    *out = (HANDLE)arc;
    return TRUE;
}

/* 252 SFileCloseArchive */
BOOL __stdcall SFileCloseArchive(HANDLE h)
{
    Archive *a, **pp;
    lock_storm();
    pp = &archives;
    while (*pp) {
        if ((HANDLE)*pp == h) {
            a = *pp;
            *pp = a->next;
            unlock_storm();
            CloseHandle(a->file);
            free(a->hash);
            free(a->block);
            a->magic = 0;
            free(a);
            return TRUE;
        }
        pp = &(*pp)->next;
    }
    unlock_storm();
    return FALSE;
}

static void discard_file(StormFile *f)
{
    StormFile **pp = &files;
    while (*pp) {
        if (*pp == f) { *pp = f->next; break; }
        pp = &(*pp)->next;
    }
    if (f->disk != INVALID_HANDLE_VALUE) CloseHandle(f->disk);
    free(f->data);
    free(f);
}

static StormFile *new_file(void)
{
    StormFile *f = (StormFile *)calloc(1, sizeof(StormFile));
    if (!f) return NULL;
    f->magic = FILE_MAGIC;
    f->disk = INVALID_HANDLE_VALUE;
    f->next = files;
    files = f;
    return f;
}

static int open_local(const char *name, HANDLE *out)
{
    HANDLE hf = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    StormFile *f;
    DWORD sz;
    if (hf == INVALID_HANDLE_VALUE) return 0;
    sz = GetFileSize(hf, NULL);
    f = new_file();
    if (!f) { CloseHandle(hf); return 0; }
    f->disk = hf;
    f->size = sz == INVALID_FILE_SIZE ? 0 : sz;
    *out = (HANDLE)f;
    return 1;
}

/* 268 SFileOpenFileEx */
BOOL __stdcall SFileOpenFileEx(HANDLE archive, const char *name, DWORD mode, HANDLE *out)
{
    Archive *a;
    if (out) *out = NULL;
    if (!name || !name[0] || !out) {
        last_error = 0x57;
        SetLastError(0x57);
        return FALSE;
    }
    lock_storm();
    if (mode & 1) {
        int ok = open_local(name, out);
        unlock_storm();
        if (!ok) { last_error = GetLastError(); SetLastError(last_error); }
        return ok ? TRUE : FALSE;
    }
    if (archive) {
        a = find_archive_handle(archive);
        if (!a) {
            unlock_storm();
            last_error = 0x8510006b;
            return FALSE;
        }
        {
            uint32_t bi;
            if (find_block(a, name, &bi)) {
                StormFile *f = new_file();
                uint8_t *data;
                if (!f) { unlock_storm(); return FALSE; }
                data = decode_block(a, bi, name);
                if (!data && a->block[bi].fsize != 0) {
                    discard_file(f);
                    unlock_storm();
                    return FALSE;
                }
                f->arc = a;
                f->block_index = bi;
                f->size = a->block[bi].fsize;
                f->data = data;
                *out = (HANDLE)f;
                unlock_storm();
                return TRUE;
            }
        }
    } else {
        Archive *best = NULL;
        uint32_t best_bi = 0;
        for (a = archives; a; a = a->next) {
            uint32_t bi;
            if (find_block(a, name, &bi)) {
                if (!best || a->priority >= best->priority) {
                    best = a;
                    best_bi = bi;
                }
            }
        }
        if (best) {
            StormFile *f = new_file();
            uint8_t *data;
            if (!f) { unlock_storm(); return FALSE; }
            data = decode_block(best, best_bi, name);
            if (!data && best->block[best_bi].fsize != 0) {
                discard_file(f);
                unlock_storm();
                return FALSE;
            }
            f->arc = best;
            f->block_index = best_bi;
            f->size = best->block[best_bi].fsize;
            f->data = data;
            *out = (HANDLE)f;
            unlock_storm();
            return TRUE;
        }
    }
    /* fall back to a local file */
    {
        int ok = open_local(name, out);
        unlock_storm();
        if (!ok) {
            last_error = 2;
            SetLastError(2);
        }
        return ok ? TRUE : FALSE;
    }
}

/* 267 SFileOpenFile */
BOOL __stdcall SFileOpenFile(const char *name, HANDLE *out)
{
    return SFileOpenFileEx(NULL, name, 0, out);
}

/* 265 SFileGetFileSize */
DWORD __stdcall SFileGetFileSize(HANDLE h, DWORD *high)
{
    StormFile *f;
    if (high) *high = 0;
    lock_storm();
    f = find_file_handle(h);
    if (!f) {
        unlock_storm();
        SetLastError(6);
        return 0xFFFFFFFFu;
    }
    {
        DWORD sz = f->size;
        unlock_storm();
        return sz;
    }
}

/* 269 SFileReadFile */
BOOL __stdcall SFileReadFile(HANDLE h, void *buf, DWORD to_read, DWORD *read_out, void *overlap)
{
    StormFile *f;
    DWORD n;
    (void)overlap;
    if (read_out) *read_out = 0;
    if (!buf) {
        SetLastError(0x57);
        return FALSE;
    }
    lock_storm();
    f = find_file_handle(h);
    if (!f) {
        unlock_storm();
        SetLastError(6);
        return FALSE;
    }
    if (f->disk != INVALID_HANDLE_VALUE) {
        DWORD got = 0;
        BOOL ok = ReadFile(f->disk, buf, to_read, &got, NULL);
        if (read_out) *read_out = got;
        f->pos += got;
        unlock_storm();
        return ok && got == to_read;
    }
    if (f->pos >= f->size) {
        unlock_storm();
        return to_read == 0;
    }
    n = f->size - f->pos;
    if (n > to_read) n = to_read;
    if (n && f->data) memcpy(buf, f->data + f->pos, n);
    f->pos += n;
    if (read_out) *read_out = n;
    unlock_storm();
    return n == to_read;
}

/* 271 SFileSetFilePointer */
LONG __stdcall SFileSetFilePointer(HANDLE h, LONG dist, LONG *dist_high, DWORD method)
{
    StormFile *f;
    LONG base;
    LONGLONG np;
    (void)dist_high;
    lock_storm();
    f = find_file_handle(h);
    if (!f) {
        unlock_storm();
        return -1;
    }
    if (method == FILE_BEGIN) base = 0;
    else if (method == FILE_CURRENT) base = (LONG)f->pos;
    else if (method == FILE_END) base = (LONG)f->size;
    else {
        unlock_storm();
        return -1;
    }
    np = (LONGLONG)base + dist;
    if (np < 0) np = 0;
    f->pos = (uint32_t)np;
    if (f->disk != INVALID_HANDLE_VALUE)
        SetFilePointer(f->disk, (LONG)f->pos, NULL, FILE_BEGIN);
    unlock_storm();
    return (LONG)f->pos;
}

/* 253 SFileCloseFile */
BOOL __stdcall SFileCloseFile(HANDLE h)
{
    StormFile **pp;
    lock_storm();
    pp = &files;
    while (*pp) {
        if ((HANDLE)*pp == h) {
            StormFile *f = *pp;
            *pp = f->next;
            unlock_storm();
            if (f->disk != INVALID_HANDLE_VALUE) CloseHandle(f->disk);
            free(f->data);
            f->magic = 0;
            free(f);
            return TRUE;
        }
        pp = &(*pp)->next;
    }
    unlock_storm();
    return FALSE;
}

/* 401 SMemAlloc */
void * __stdcall SMemAlloc(DWORD amount, const char *file, DWORD line, DWORD flags)
{
    void *p;
    (void)file; (void)line;
    if (amount > 0x7FFFFFFFu) {
        SetLastError(8);
        return NULL;
    }
    p = HeapAlloc(GetProcessHeap(), 0, amount ? amount : 1);
    if (!p) return NULL;
    if (flags & 8)
        memset(p, 0, amount);
    return p;
}

/* 403 SMemFree */
BOOL __stdcall SMemFree(void *p, const char *file, DWORD line, DWORD flags)
{
    (void)file; (void)line; (void)flags;
    if (!p) return FALSE;
    return HeapFree(GetProcessHeap(), 0, p) ? TRUE : FALSE;
}

/* 468 SErrSuppressErrors */
void __stdcall SErrSuppressErrors(BOOL suppress)
{
    (void)suppress;
}

/* 463 SErrGetLastError */
DWORD __cdecl SErrGetLastError(void)
{
    return last_error;
}

/* 465 SErrSetLastError */
void __stdcall SErrSetLastError(DWORD err)
{
    last_error = err;
    SetLastError(err);
}

/* 301 StormDestroy */
BOOL __cdecl StormDestroy(void)
{
    return TRUE;
}

/* 302 StormGetInstance */
HMODULE __cdecl StormGetInstance(void)
{
    return GetModuleHandleA("storm.dll");
}

/* ---- SNet: single-player campaign does not need a live network.
 * These return the same "no provider / no game" results Storm gives when
 * no network provider is selected, and keep the stdcall stack balanced. */

/* Ordinal 101 takes 10 stack arguments (the original ends with ret 40). */
BOOL __stdcall SNetCreateGame(const char *a, const char *b, const char *c, int d, int e, int f, char *g, char *h, int *playerid, int extra)
{
    (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)extra;
    if (playerid) *playerid = 0;
    return FALSE;
}
BOOL __cdecl SNetDestroy(void) { return TRUE; }
/* Ordinal 103 takes 1 stack argument (the original ends with ret 4). */
BOOL __stdcall SNetEnumProviders(void *cb) { (void)cb; return TRUE; }
/* Ordinal 104 takes 4 stack arguments (the original ends with ret 16). */
BOOL __stdcall SNetEnumDevices(int a, int b, int c, void *cb) { (void)a;(void)b;(void)c;(void)cb; return TRUE; }
BOOL __stdcall SNetEnumGames(void *cb, int *hint) { (void)cb; if (hint) *hint = 0; return TRUE; }
BOOL __stdcall SNetGetGameInfo(int type, void *src, unsigned int length, int *written)
{
    (void)type;(void)src;(void)length;
    if (written) *written = 0;
    return FALSE;
}
BOOL __stdcall SNetGetNumPlayers(int *first, int *last, int *active)
{
    if (first) *first = 0;
    if (last) *last = 0;
    if (active) *active = 0;
    return FALSE;
}
BOOL __stdcall SNetGetPlayerName(int playerid, char *buf, size_t n)
{
    (void)playerid;
    if (buf && n) buf[0] = 0;
    return FALSE;
}
BOOL __stdcall SNetGetProviderCaps(void *caps) { (void)caps; return FALSE; }
BOOL __stdcall SNetInitializeDevice(int a, int b, int c, int d, int e)
{ (void)a;(void)b;(void)c;(void)d;(void)e; return FALSE; }
BOOL __stdcall SNetInitializeProvider(DWORD provider, void *a, void *b, void *c, DWORD tid)
{ (void)provider;(void)a;(void)b;(void)c;(void)tid; return FALSE; }
BOOL __stdcall SNetJoinGame(int a, char *b, char *c, char *player, char *e, int *playerid)
{
    (void)a;(void)b;(void)c;(void)player;(void)e;
    if (playerid) *playerid = 0;
    return FALSE;
}
BOOL __stdcall SNetReceiveMessage(int *sender, void **data, int *bytes)
{
    if (sender) *sender = 0;
    if (data) *data = NULL;
    if (bytes) *bytes = 0;
    SetLastError(0x8510006e); /* no messages waiting, typical */
    return FALSE;
}
HANDLE __stdcall SNetRegisterEventHandler(int event, void *cb) { (void)event;(void)cb; return NULL; }
BOOL __stdcall SNetSendMessage(int player, void *data, int bytes)
{ (void)player;(void)data;(void)bytes; return FALSE; }
BOOL __stdcall SNetSetGameMode(DWORD mode) { (void)mode; return TRUE; }

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID reserved)
{
    (void)h; (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        init_crypt();
        if (!storm_cs_ready) {
            InitializeCriticalSection(&storm_cs);
            storm_cs_ready = 1;
        }
    }
    return TRUE;
}
