/* smackw32.dll reimplementation for Lords of Magic Special Edition.
 *
 * Behaviour reconstructed from the original RAD smackw32.dll (1997, Watcom build):
 * exports, ordinals and the public Smack structure layout follow the original
 * (see ../ghidra_out_seeded). Video and audio decoding are in smk_decode.c / smk_audio.c.
 *
 * The game (lomse.exe) imports ordinals 14, 17, 18, 19, 21, 23, 32, 38 and reads
 * Smack fields Width(+4), Height(+8), Frames(+0xc), NewPalette(+0x68),
 * Palette(+0x6c), FrameNum(+0x374). storm.dll looks exports up by decorated name.
 */
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "smk.h"

/* Public Smack structure (RAD layout, 0x4bc bytes). Only documented fields are named. */
typedef struct Smack {
    uint32_t Version;        /* 0x00 */
    uint32_t Width;          /* 0x04 */
    uint32_t Height;         /* 0x08 */
    uint32_t Frames;         /* 0x0c */
    int32_t  MSPerFrame;     /* 0x10 */
    uint32_t SmackerType;    /* 0x14 */
    uint32_t LargestInTrack[7]; /* 0x18 */
    uint32_t tablesize;      /* 0x34 */
    uint32_t codesize;       /* 0x38 */
    uint32_t absize;         /* 0x3c */
    uint32_t detailsize;     /* 0x40 */
    uint32_t typesize;       /* 0x44 */
    uint32_t TrackType[7];   /* 0x48 */
    uint32_t extra;          /* 0x64 */
    uint32_t NewPalette;     /* 0x68 */
    uint8_t  Palette[772];   /* 0x6c */
    uint32_t PalType;        /* 0x370 */
    uint32_t FrameNum;       /* 0x374 */
    uint8_t  rest[0x4bc - 0x378];
} Smack;

typedef struct SmkPriv {
    Smack pub;               /* must be first: callers hold &pub */
    SmkFile file;
    uint8_t *cur_image;      /* image of the frame currently displayed */
    uint32_t open_flags;
    int sound_on;
    int track;               /* audio track used for playback, -1 none */
    /* timing */
    double frame_ms;
    double next_due;         /* time when current frame should end */
    int timer_started;
    /* audio */
    uint8_t *pcm; uint32_t pcm_len, pcm_cap;
    uint32_t *frame_audio_end; /* cumulative audio bytes at end of each frame */
    int audio_bits16, audio_stereo, audio_rate;
    /* SmackToBuffer registers the destination; SmackDoFrame renders the current frame into it */
    uint8_t *dst; uint32_t dst_left, dst_top, dst_pitch, dst_height, dst_flags;
} SmkPriv;

static HMODULE g_dsound_dll;
static HRESULT (WINAPI *g_DirectSoundCreate)(LPCGUID, LPDIRECTSOUND *, LPUNKNOWN);
static LPDIRECTSOUND g_ds;
static HWND g_ds_hwnd;
static int g_use_dsound;

#if defined(__GNUC__)
static void dbg(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#endif
static void dbg(const char *fmt, ...)
{
    FILE *fp;
    va_list ap;
    if (!getenv("SMK_LOG")) return;
    fp = fopen("smk_rebuild.log", "a");
    if (!fp) return;
    va_start(ap, fmt);
    vfprintf(fp, fmt, ap);
    va_end(ap);
    fclose(fp);
}

static double now_ms(void)
{
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c);
    QueryPerformanceFrequency(&f);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

static uint8_t *read_whole_file(const char *name, size_t *size_out)
{
    HANDLE h = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD sz, got;
    uint8_t *buf;
    if (h == INVALID_HANDLE_VALUE) return NULL;
    sz = GetFileSize(h, NULL);
    buf = malloc(sz ? sz : 1);
    if (!buf) { CloseHandle(h); return NULL; }
    if (!ReadFile(h, buf, sz, &got, NULL) || got != sz) { free(buf); CloseHandle(h); return NULL; }
    CloseHandle(h);
    *size_out = sz;
    return buf;
}

/* ---------------- DirectSound output ---------------- */
typedef struct DsTrack {
    LPDIRECTSOUNDBUFFER buf;
    uint32_t size;
    uint32_t written;
} DsTrack;
static DsTrack g_track;

static void ds_stop(void)
{
    if (g_track.buf) {
        IDirectSoundBuffer_Stop(g_track.buf);
        IDirectSoundBuffer_Release(g_track.buf);
        g_track.buf = NULL;
    }
}

static int ds_start(SmkPriv *p)
{
    WAVEFORMATEX wf;
    DSBUFFERDESC bd;
    void *p1, *p2; DWORD l1, l2;
    uint32_t prefill;
    if (!g_use_dsound || !g_DirectSoundCreate || p->pcm_len == 0) return 0;
    if (!g_ds) {
        if (FAILED(g_DirectSoundCreate(NULL, &g_ds, NULL))) { g_ds = NULL; return 0; }
        IDirectSound_SetCooperativeLevel(g_ds, g_ds_hwnd ? g_ds_hwnd : GetDesktopWindow(), DSSCL_PRIORITY);
    }
    ds_stop();
    memset(&wf, 0, sizeof wf);
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = (WORD)(p->audio_stereo ? 2 : 1);
    wf.nSamplesPerSec = (DWORD)p->audio_rate;
    wf.wBitsPerSample = (WORD)(p->audio_bits16 ? 16 : 8);
    wf.nBlockAlign = (WORD)(wf.nChannels * wf.wBitsPerSample / 8);
    wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
    memset(&bd, 0, sizeof bd);
    bd.dwSize = sizeof bd;
    bd.dwFlags = DSBCAPS_GLOBALFOCUS | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME;
    /* one buffer holding the whole decoded track: no streaming or wrap handling needed */
    g_track.size = p->pcm_len;
    bd.dwBufferBytes = g_track.size;
    bd.lpwfxFormat = &wf;
    if (FAILED(IDirectSound_CreateSoundBuffer(g_ds, &bd, &g_track.buf, NULL))) { g_track.buf = NULL; return 0; }
    prefill = g_track.size;
    if (prefill > p->pcm_len) prefill = p->pcm_len;
    if (SUCCEEDED(IDirectSoundBuffer_Lock(g_track.buf, 0, prefill, &p1, &l1, &p2, &l2, 0))) {
        memcpy(p1, p->pcm, l1);
        if (p2 && l2) memcpy(p2, p->pcm + l1, l2);
        IDirectSoundBuffer_Unlock(g_track.buf, p1, l1, p2, l2);
    }
    g_track.written = prefill;
    IDirectSoundBuffer_SetCurrentPosition(g_track.buf, 0);
    IDirectSoundBuffer_Play(g_track.buf, 0, 0, 0);
    return 1;
}

/* bytes played so far */
static uint32_t ds_played(void)
{
    DWORD play = 0, write = 0;
    static DWORD last_pos = 0; static uint32_t wraps = 0;
    if (!g_track.buf) return 0;
    if (FAILED(IDirectSoundBuffer_GetCurrentPosition(g_track.buf, &play, &write))) return 0;
    (void)last_pos; (void)wraps;
    return play;
}

static void ds_pump(SmkPriv *p)
{
    /* refill streamed data if the track is longer than the buffer */
    (void)p;
}

/* ---------------- API ---------------- */

#define SMACK_OPEN(n, ord) /* placeholder */

Smack * __stdcall SmackOpen(const char *name, uint32_t flags, uint32_t extrabuf)
{
    SmkPriv *p;
    uint8_t *data;
    size_t size = 0;
    uint32_t i;
    int t;
    (void)extrabuf;
    dbg("SmackOpen name=%s flags=%x extra=%x\n", name?name:"(null)", flags, extrabuf);
    if (!name) return NULL;
    if (flags & 0x1000) return NULL; /* file handle / memory sources are not used by the game */
    data = read_whole_file(name, &size);
    if (!data) { dbg("  open file failed\n"); return NULL; }
    p = calloc(1, sizeof(SmkPriv));
    if (!p) { free(data); return NULL; }
    if (smk_parse(&p->file, data, size) < 0) {
        /* smk_parse takes ownership of data once the header is accepted */
        if (p->file.data == data) smk_free(&p->file);
        else free(data);
        free(p);
        return NULL;
    }
    p->open_flags = flags;
    p->track = -1;
    p->pub.Version = p->file.smk4 ? 0x344b4d53 : 0x324b4d53;
    p->pub.Width = p->file.width;
    p->pub.Height = p->file.height;
    p->pub.Frames = p->file.frames;
    p->pub.MSPerFrame = p->file.fps_field;
    p->pub.SmackerType = p->file.flags;
    for (t = 0; t < 7; t++) {
        p->pub.LargestInTrack[t] = p->file.audio_max[t];
        p->pub.TrackType[t] = p->file.audio_rate[t];
    }
    p->pub.tablesize = p->file.tree_size;
    p->pub.codesize = p->file.mmap_size;
    p->pub.absize = p->file.mclr_size;
    p->pub.detailsize = p->file.full_size;
    p->pub.typesize = p->file.type_size;
    if (p->file.fps_field < 0) p->frame_ms = -(double)p->file.fps_field / 100.0;
    else if (p->file.fps_field > 0) p->frame_ms = (double)p->file.fps_field * 10.0;
    else p->frame_ms = 100.0;

    /* choose the first enabled audio track */
    for (t = 0; t < 7; t++) {
        uint32_t r = p->file.audio_rate[t];
        if ((r & 0xffffff) && (flags & (0x2000u << t))) { p->track = t; break; }
    }
    if (p->track < 0) {
        for (t = 0; t < 7; t++) if (p->file.audio_rate[t] & 0xffffff) { p->track = t; break; }
    }
    if (p->track >= 0) {
        uint32_t r = p->file.audio_rate[p->track];
        p->audio_rate = r & 0xffffff;
        p->audio_stereo = (r >> 24) & 0x10 ? 1 : 0;
        p->audio_bits16 = (r >> 24) & 0x20 ? 1 : 0;
    }

    /* decode every frame once: keeps image history for skip blocks and gathers audio */
    p->frame_audio_end = calloc((size_t)p->file.nframes_stored + 1, sizeof(uint32_t));
    p->cur_image = calloc((size_t)p->file.width * p->file.height + 1, 1);
    if (!p->frame_audio_end || !p->cur_image) goto fail;
    {
        uint32_t total = 0;
        uint8_t *img_store = NULL; (void)img_store;
        for (i = 0; i < p->file.nframes_stored; i++) {
            smk_decode_frame(&p->file, i);
            if (p->track >= 0 && p->file.audio[p->track]) {
                uint32_t clen = p->file.audio_len[p->track];
                uint32_t unp = clen >= 8 ? ((uint32_t)p->file.audio[p->track][4] | ((uint32_t)p->file.audio[p->track][5] << 8) |
                               ((uint32_t)p->file.audio[p->track][6] << 16) | ((uint32_t)p->file.audio[p->track][7] << 24)) : 0;
                if ((uint64_t)p->pcm_len + unp + 16 > p->pcm_cap) {
                    uint64_t want = ((uint64_t)p->pcm_len + unp + 16) * 2;
                    uint8_t *np;
                    if (want > 0x7fffffffu) goto fail;
                    np = realloc(p->pcm, (size_t)want);
                    if (!np) goto fail;
                    p->pcm = np;
                    p->pcm_cap = (uint32_t)want;
                }
                {
                    int n = smk_decode_audio(p->file.audio[p->track], clen, p->pcm + p->pcm_len, p->pcm_cap - p->pcm_len, NULL, NULL);
                    if (n > 0) p->pcm_len += (uint32_t)n;
                }
            }
            total = p->pcm_len;
            p->frame_audio_end[i] = total;
            if (i == 0) memcpy(p->cur_image, p->file.frame, (size_t)p->file.width * p->file.height);
        }
    }
    /* palette and image of frame 0 */
    smk_decode_frame(&p->file, 0);
    memcpy(p->cur_image, p->file.frame, (size_t)p->file.width * p->file.height);
    memcpy(p->pub.Palette, p->file.pal, 768);
    p->pub.NewPalette = 1;
    p->pub.FrameNum = 0;
    p->sound_on = 1;
    dbg("  opened %ux%u frames=%u track=%d pcm=%u frame_ms=%.2f flags=%x\n", p->pub.Width, p->pub.Height, p->pub.Frames, p->track, p->pcm_len, p->frame_ms, p->file.flags);
    return &p->pub;

fail:
    dbg("  open failed (out of memory or bad audio size)\n");
    smk_free(&p->file);
    free(p->frame_audio_end);
    free(p->pcm);
    free(p->cur_image);
    free(p);
    return NULL;
}

static SmkPriv *priv(Smack *s) { return (SmkPriv *)s; }

/* decoded images per frame are regenerated on demand by decoding from frame 0.
 * To avoid re-decoding, keep a cache of all frames (game videos are small enough). */
typedef struct Cache { SmkPriv *owner; uint8_t **imgs; uint8_t **pals; uint8_t *palchg; uint32_t count; int ok; } Cache;
static Cache g_cache;

static void cache_release(void)
{
    uint32_t k;
    if (g_cache.imgs)
        for (k = 0; k < g_cache.count; k++) free(g_cache.imgs[k]);
    if (g_cache.pals)
        for (k = 0; k < g_cache.count; k++) free(g_cache.pals[k]);
    free(g_cache.imgs); free(g_cache.pals); free(g_cache.palchg);
    memset(&g_cache, 0, sizeof g_cache);
}

/* returns 0 if the cache for p is ready, -1 if memory ran out */
static int cache_build(SmkPriv *p)
{
    uint32_t i, n = p->file.nframes_stored;
    size_t isz = (size_t)p->file.width * p->file.height;
    if (g_cache.owner == p) return g_cache.ok ? 0 : -1;
    if (g_cache.owner) cache_release();
    g_cache.owner = p;
    g_cache.count = n;
    g_cache.imgs = calloc((size_t)n + 1, sizeof(uint8_t *));
    g_cache.pals = calloc((size_t)n + 1, sizeof(uint8_t *));
    g_cache.palchg = calloc((size_t)n + 1, 1);
    if (!g_cache.imgs || !g_cache.pals || !g_cache.palchg) return -1;
    /* the decoder was already run through every frame at open; start the replay from a clean state */
    memset(p->file.pal, 0, sizeof p->file.pal);
    memset(p->file.frame, 0, (size_t)p->file.width * p->file.height);
    for (i = 0; i < n; i++) {
        smk_decode_frame(&p->file, i);
        g_cache.imgs[i] = malloc(isz ? isz : 1);
        g_cache.pals[i] = malloc(768);
        if (!g_cache.imgs[i] || !g_cache.pals[i]) return -1;
        memcpy(g_cache.imgs[i], p->file.frame, isz);
        memcpy(g_cache.pals[i], p->file.pal, 768);
        g_cache.palchg[i] = (uint8_t)p->file.palette_changed;
    }
    g_cache.ok = 1;
    return 0;
}

static void show_frame(SmkPriv *p, uint32_t i)
{
    if (cache_build(p) < 0) return;
    if (i >= p->file.nframes_stored) return;
    memcpy(p->cur_image, g_cache.imgs[i], (size_t)p->file.width * p->file.height);
    memcpy(p->pub.Palette, g_cache.pals[i], 768);
    p->pub.NewPalette = g_cache.palchg[i] || i == 0;
}

static void blit_to_dest(SmkPriv *p)
{
    uint32_t y, w, h;
    if (!p->dst) return;
    w = p->pub.Width; h = p->pub.Height;
    if (p->dst_top + h > p->dst_height && p->dst_height > p->dst_top) h = p->dst_height - p->dst_top;
    /* never write past the right edge of a destination row (the game always passes a wide enough pitch) */
    if (p->dst_left >= p->dst_pitch) return;
    if (w > p->dst_pitch - p->dst_left) w = p->dst_pitch - p->dst_left;
    for (y = 0; y < h; y++)
        memcpy(p->dst + (size_t)(p->dst_top + y) * p->dst_pitch + p->dst_left, p->cur_image + (size_t)y * p->pub.Width, w);
}

void __stdcall SmackDoFrame(Smack *s)
{
    SmkPriv *p = priv(s);
    if (!s) return;
    dbg("DoFrame frame=%u\n", s ? p->pub.FrameNum : 9999);
    show_frame(p, p->pub.FrameNum);
    blit_to_dest(p);
    if (!p->timer_started) {
        p->timer_started = 1;
        p->next_due = now_ms() + p->frame_ms;
        if (p->track >= 0 && p->sound_on) ds_start(p);
        dbg("  ds_start -> buf=%p use=%d pcm=%u\n", (void*)g_track.buf, g_use_dsound, p->pcm_len);
    }
}

static void update_palette_flag(SmkPriv *p)
{
    uint32_t f = p->pub.FrameNum;
    if (cache_build(p) < 0) { p->pub.NewPalette = 0; return; }
    if (f >= p->file.nframes_stored) { p->pub.NewPalette = 0; return; }
    /* original: NewPalette = 1 when this frame's palette differs from the one last applied */
    if (memcmp(p->pub.Palette, g_cache.pals[f], 768) != 0 || g_cache.palchg[f]) {
        memcpy(p->pub.Palette, g_cache.pals[f], 768);
        p->pub.NewPalette = 1;
    } else p->pub.NewPalette = 0;
}

void __stdcall SmackNextFrame(Smack *s)
{
    SmkPriv *p = priv(s);
    if (!s) return;
    dbg("NextFrame from %u\n", p->pub.FrameNum);
    p->pub.FrameNum++;
    if (p->pub.FrameNum >= p->pub.Frames) {
        if (p->file.flags & 1) p->pub.FrameNum = 1; /* ring frame */
        else p->pub.FrameNum = p->pub.Frames;       /* stays at end; game checks FrameNum == Frames-1 */
    }
    p->next_due += p->frame_ms;
    update_palette_flag(p);
}

uint32_t __stdcall SmackWait(Smack *s)
{
    SmkPriv *p = priv(s);
    double t;
    if (!s) return 0;
    ds_pump(p);
    if (p->track >= 0 && p->sound_on && g_track.buf) {
        /* sync to audio: frame n ends when audio for frames 0..n has played */
        uint32_t played = ds_played();
        uint32_t need = p->frame_audio_end[p->pub.FrameNum < p->file.nframes_stored ? p->pub.FrameNum : p->file.nframes_stored - 1];
        DWORD status = 0;
        IDirectSoundBuffer_GetStatus(g_track.buf, &status);
        if (!(status & DSBSTATUS_PLAYING)) return 0;
        return played < need ? 1 : 0;
    }
    t = now_ms();
    return t < p->next_due ? 1 : 0;
}

void __stdcall SmackToBuffer(Smack *s, uint32_t left, uint32_t top, uint32_t pitch,
                              uint32_t destheight, void *dest, uint32_t flags)
{
    dbg("ToBuffer left=%u top=%u pitch=%u desth=%u dest=%p flags=%x frame=%u\n", left, top, pitch, destheight, dest, flags, s?((SmkPriv*)s)->pub.FrameNum:9999);
    SmkPriv *p = priv(s);
    if (!s) return;
    if (!dest) { p->dst = NULL; return; }
    p->dst = dest;
    p->dst_left = left; p->dst_top = top; p->dst_pitch = pitch; p->dst_height = destheight; p->dst_flags = flags;
    blit_to_dest(p);
}

void __stdcall SmackClose(Smack *s)
{
    SmkPriv *p = priv(s);
    if (!s) return;
    ds_stop();
    if (g_cache.owner == p) cache_release();
    smk_free(&p->file);
    free(p->frame_audio_end);
    free(p->pcm);
    free(p->cur_image);
    free(p);
}

uint32_t __stdcall SmackSoundOnOff(Smack *s, uint32_t on)
{
    SmkPriv *p = priv(s);
    if (!s) return 0;
    if (!on) { ds_stop(); p->sound_on = 0; }
    else p->sound_on = 1;
    return 1;
}

void * __stdcall SmackSoundUseDirectSound(void *ds)
{
    g_ds_hwnd = NULL;
    g_use_dsound = 1;
    dbg("UseDirectSound ds=%p\n", ds);
    if (ds) { g_ds = (LPDIRECTSOUND)ds; }
    if (!g_DirectSoundCreate) {
        g_dsound_dll = LoadLibraryA("DSOUND.DLL");
        if (g_dsound_dll) g_DirectSoundCreate = (void *)GetProcAddress(g_dsound_dll, "DirectSoundCreate");
    }
    return g_DirectSoundCreate ? (void *)1 : NULL;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID reserved)
{
    (void)h; (void)reserved;
    if (reason == DLL_PROCESS_DETACH) {
        ds_stop();
        if (g_ds) { IDirectSound_Release(g_ds); g_ds = NULL; }
    }
    return TRUE;
}

/* ---- Remaining exports. Not imported by lomse.exe and not looked up by storm.dll.
 * Present so the export table (names + ordinals) matches the original. ---- */
void * __stdcall SmackBufferOpen(HWND wnd, uint32_t blittype, uint32_t w, uint32_t h, uint32_t x, uint32_t y) { (void)wnd;(void)blittype;(void)w;(void)h;(void)x;(void)y; return NULL; }
void __stdcall SmackBufferClose(void *b) { (void)b; }
uint32_t __stdcall SmackBufferBlit(void *b, HDC dc, uint32_t a, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g) { (void)b;(void)dc;(void)a;(void)c;(void)d;(void)e;(void)f;(void)g; return 0; }
uint32_t __stdcall SmackBufferFocused(void *b) { (void)b; return 1; }
void __stdcall SmackBufferNewPalette(void *b, void *pal, uint32_t flags) { (void)b;(void)pal;(void)flags; }
void __stdcall SmackBufferSetPalette(void *b) { (void)b; }
void __stdcall SmackBufferClear(void *b, uint32_t colour) { (void)b;(void)colour; }
void * __stdcall SmackBufferFromScreen(void *b, HWND wnd, uint32_t x, uint32_t y) { (void)b;(void)wnd;(void)x;(void)y; return NULL; }
void __stdcall SmackBufferToBuffer(void *sb, uint32_t sx, uint32_t sy, void *db, uint32_t dp, uint32_t dh, uint32_t dx, uint32_t dy) { (void)sb;(void)sx;(void)sy;(void)db;(void)dp;(void)dh;(void)dx;(void)dy; }
void __stdcall SmackBufferToBufferTrans(void *sb, uint32_t sx, uint32_t sy, void *db, uint32_t dp, uint32_t dh, uint32_t dx, uint32_t dy, uint32_t t) { (void)sb;(void)sx;(void)sy;(void)db;(void)dp;(void)dh;(void)dx;(void)dy;(void)t; }
void __stdcall SmackBufferCopyPalette(void *db, uint32_t a, uint32_t b) { (void)db;(void)a;(void)b; }
char * __stdcall SmackBufferString(char *s, uint32_t n) { (void)n; return s; }
uint32_t __stdcall SmackSetSystemRes(uint32_t r) { (void)r; return 0; }
uint32_t __stdcall SmackSimulate(uint32_t f) { (void)f; return 0; }
uint32_t __stdcall SmackFrameRate(Smack *s) { (void)s; return 0; }
void __stdcall SmackSummary(Smack *s, void *sum) { (void)s;(void)sum; }
void __stdcall SmackToScreen(Smack *s, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { (void)s;(void)a;(void)b;(void)c;(void)d;(void)e; }
void __stdcall SmackColorRemap(Smack *s, void *r, uint32_t a, uint32_t b) { (void)s;(void)r;(void)a;(void)b; }
void __stdcall SmackColorTrans(Smack *s, void *t) { (void)s;(void)t; }
uint32_t __stdcall SmackGetTrackData(Smack *s, void *d, uint32_t t) { (void)s;(void)d;(void)t; return 0; }
void __stdcall SmackGoto(Smack *s, uint32_t f) { SmkPriv *p = priv(s); if (!s) return; if (f > 0 && f <= p->pub.Frames) { p->pub.FrameNum = f - 1; show_frame(p, p->pub.FrameNum); } }
void __stdcall SmackToBufferRect(Smack *s, void *r) { (void)s;(void)r; }
uint32_t __stdcall SmackSoundInTrack(Smack *s, uint32_t t) { (void)s;(void)t; return 0; }
void __stdcall SmackVolumePan(Smack *s, uint32_t track, uint32_t vol, uint32_t pan) { (void)s;(void)track;(void)vol;(void)pan; }
void __stdcall SmackSoundCheck(void) { }
void * __stdcall SmackSoundUseMSS(void *d) { (void)d; return NULL; }
void * __stdcall SmackSoundUseDW(void *a, void *b, uint32_t c) { (void)a;(void)b;(void)c; return NULL; }
void __stdcall donemarker(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { (void)a;(void)b;(void)c;(void)d;(void)e; }
void __stdcall TimerFunc(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { (void)a;(void)b;(void)c;(void)d;(void)e; }
void __stdcall SetDirectSoundHWND(HWND h) { g_ds_hwnd = h; }
void * __stdcall SmackSoundUseWin(void) { return NULL; }
