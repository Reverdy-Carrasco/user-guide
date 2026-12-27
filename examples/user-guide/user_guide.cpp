// The pack `user guide`: chapters 1 and up of the unit's own user guide (shift + help), for OS 1.7.3.
//
// The firmware's guide already turns between chapters (T1, T4), pages (T2, T3) and scrolls; its disk only holds one.
// This pack hands it more lines of its index, and paints the pictures those lines ask for instead of reading files.
// The letters and the pictures of keys come from the unit's own guide pages on its disk: none is carried here.
//
// Threads: ug_read at the start (main thread); ug_alloc and ug_free on the thread that turns the chapter; ug_tile on
// the background worker, one job at a time.
//
// Memory: the pictures of our chapters lie in three slots of the working memory the base gives, chapter modulo three. The
// firmware keeps the chapter shown and its two neighbours, so the three never share a slot.
#include "build_r4b_card.h"
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
struct Glyph { u8 code, tile; u32 at; u8 w, adv; };
struct TitleGlyph { u8 code; u16 at; u8 w; };
struct Tile { u8 kind; u32 arg; u16 w, h; u32 at; };
struct Chapter { u16 first, count; };
struct Pic { u8 a; u16 ta; u8 b; u16 tb; };
#include "ug_data.h"

typedef int (*ReadFn)(void*, int, int, int);
typedef int (*OpenFn)(const char*, const char*);
typedef void (*CloseFn)(int);
typedef void* (*NewFn)(u32);
typedef void (*FreeFn)(void*);
typedef void (*TileFn)(void*);
typedef void (*LogFn)(int, const char*, int, const char*, ...);
#define STOCK_OPEN ((OpenFn)0x8fc2bd78u)
#define STOCK_CLOSE ((CloseFn)0x8fc2bd34u)
#define STOCK_NEW ((NewFn)0x8fcc7560u)
#define STOCK_DELETE ((FreeFn)0x8fcc6c30u)
#define STOCK_TILE ((TileFn)0x8fc2c014u)
#define STOCK_LOAD ((FreeFn)0x8fc2c4f2u)            // a chapter's pictures, those not loaded yet
#define STOCK_KEEP ((void (*)(int))0x8fc2ceecu)    // a chapter and its neighbours loaded, the others let go
#define STOCK_RESET ((void (*)())0x8fc2bf80u)      // the first chapter, at its top
#define STOCK_LOG ((LogFn)0x8c053a20u)

extern "C" u8 op1f_ug_read_room[] asm("op1f_ug_read_room");
extern "C" int op1f_ug_read(void* to, int size, int count, int file) asm("op1f_ug_read");
extern "C" void op1f_ug_tile(u8* image) asm("op1f_ug_tile");
extern "C" void* op1f_ug_alloc(u8* image, u32 bytes) asm("op1f_ug_alloc");
extern "C" void op1f_ug_free(u8* image) asm("op1f_ug_free");
#define STOCK_READ ((ReadFn)(void*)op1f_ug_read_room)

#define CURRENT (*(volatile int*)0x84c96d58u)      // the chapter shown
#define COMING (*(volatile int*)0x848d2f38u)       // the one it is turning to, or -1
static u8* volatile room;                           // three slots of SLOT_BYTES, then the scratch
static u16* scratch;                                // one page of the unit's guide while its letters are taken
enum { SCRATCH = 111000, ROOM_BYTES = 3 * SLOT_BYTES + 2 * SCRATCH };
extern "C" const Op1fCard op1f_card_user_guide asm("op1f_card_user_guide");
static volatile u8 left;                            // the guide was left at its end
extern "C" void op1f_ug_leave() asm("op1f_ug_leave");
extern "C" void user_guide_frame(const Op1fFrame*) asm("user_guide_frame");
#define ACROSS (*(volatile int*)0x84c96d50u)       // how far to the right the guide stands, times 1024
#define WAITING (*(volatile int*)0x84c96d5cu)      // turns asked for during a turn: below 0 back, above 0 on
void user_guide_frame(const Op1fFrame*) {
    if (!room) room = (u8*)op1f_memory(&op1f_card_user_guide, 0);
    // The firmware leaves a turn past the first or the last chapter waiting, and it would undo a later one.
    if (COMING == -1 && WAITING) WAITING = 0;
    if (left) { left = 0; if (COMING == -1) STOCK_KEEP(CURRENT); }      // between two draws: nothing on the screen is let go
}
// T4 at the end of the last chapter leaves the guide. The firmware goes back to the first chapter without loading its
// pictures again, and stops at the next draw. They are loaded first; the last chapters are let go by the next frame.
void op1f_ug_leave() {
    u8** first = *(u8***)0x84c96d8cu;
    if (first && *first) STOCK_LOAD(*first);
    STOCK_RESET();
    ACROSS = 0;                                     // nor does it go back to the left: the first chapter would be out of sight
    left = 1;
}
static u8 part[4096] __attribute__((aligned(4)));
static u8 letters[GLYPHS][16 * 14];                 // 0..63
static u8 by_code[128];
static u16 keys[4][87 * 88], unit[221 * 80];
static u32 index_at;
static u8 ready;

int op1f_ug_read(void* to, int size, int count, int file) {
    int got = STOCK_READ(to, size, count, file);
    if (got || size != 1 || count != 1 || index_at >= INDEX_BYTES) return got;
    *(char*)to = INDEX[index_at++];
    return 1;
}

static int number(const char*& s) { int n = 0; while (*s >= '0' && *s <= '9') n = n * 10 + *s++ - '0'; return n; }
// "content/guide/<chapter>/<tile>"
static int which(u8* image, int* tile) {
    const char* s = (const char*)(image + 4);
    if (*(u32*)(image + 0x18) >= 16) s = *(const char**)s;
    while (*s && (*s < '0' || *s > '9')) ++s;
    int c = number(s); if (*s) ++s; *tile = number(s); return c;
}
static inline int third(int c) { while (c >= 3) c -= 3; return c; }
static inline int ours(int c, int k) { return c >= 1 && c <= CHAPTERS && k >= 0 && k < CHAPTER[c - 1].count; }

void* op1f_ug_alloc(u8* image, u32 bytes) {
    int k, c = which(image, &k);
    if (!ours(c, k)) return STOCK_NEW(bytes);
    if (!room) return COMING == -1 ? 0 : STOCK_NEW(bytes);      // the start asks before the base has given the memory: later, then
    return room + (u32)third(c) * SLOT_BYTES + TILE[CHAPTER[c - 1].first + k].at;
}
void op1f_ug_free(u8* image) {
    u8* p = *(u8**)(image + 0x28);
    if (room && p >= room && p < room + ROOM_BYTES) return;
    STOCK_DELETE(p);
}

// One page of the unit's guide into the scratch: a word, and after two equal words how many more of them follow.
static int page(int k) {
    char path[] = "content/guide/0/0\0"; 
    if (k >= 10) { path[16] = '1'; path[17] = (char)('0' + k - 10); } else path[16] = (char)('0' + k);
    int f = STOCK_OPEN(path, (const char*)0x848d3084u);
    if (f < 0) return 0;
    u32 n = 0, last = 0x10000; int run = 0;
    for (;;) {
        int got = STOCK_READ(part, 1, sizeof part, f);
        if (got <= 1) break;
        const u16* w = (const u16*)part;
        for (int i = 0; i < got >> 1; ++i) {
            u32 v = w[i];
            if (run) { for (u32 j = 0; j < v && n < SCRATCH; ++j) scratch[n++] = (u16)last; run = 0; last = 0x10000; continue; }
            if (n < SCRATCH) scratch[n++] = (u16)v;
            if (v == last) run = 1; else last = v;
        }
        if (got < (int)sizeof part) break;
    }
    STOCK_CLOSE(f);
    return (int)n;
}
static u8 nibble(u32 at, u32 i) { u8 b = BITS[at + (i >> 1)]; return (u8)(((i & 1) ? b >> 4 : b & 15) << 2); }

static void take_letters() {
    static const u8 PAGES[5] = {2, 4, 6, 8, 10};
    static const u8 WIDE[5] = {231, 230, 228, 229, 226};
    for (int i = 0; i < 128; ++i) by_code[i] = 255;
    for (int g = 0; g < GLYPHS; ++g) {
        by_code[GLYPH[g].code] = (u8)g;
        if (GLYPH[g].tile == 255) for (int i = 0; i < 16 * GLYPH[g].w; ++i) letters[g][i] = nibble(GLYPH[g].at, i);
    }
    for (int p = 0; p < 5; ++p) {
        int n = page(PAGES[p]);
        for (int g = 0; g < GLYPHS; ++g) {
            if (GLYPH[g].tile != PAGES[p]) continue;
            int y = GLYPH[g].at >> 9, x = GLYPH[g].at & 511, w = GLYPH[g].w;
            for (int r = 0; r < 16; ++r) for (int c = 0; c < w; ++c) {
                int at = (y + r) * WIDE[p] + x + c;
                letters[g][r * w + c] = at < n ? (u8)((scratch[at] >> 5) & 63) : 0;
            }
        }
    }
    for (int k = 0; k < 4; ++k) {
        int n = page(3 + 2 * k), wide = k == 0 ? 239 : 164;
        for (int y = 0; y < 88; ++y) for (int x = 0; x < 87; ++x) { int at = (y + 66) * wide + 77 + x; keys[k][y * 87 + x] = at < n ? scratch[at] : 0; }
    }
    int n = page(0);
    for (int y = 0; y < 80; ++y) for (int x = 0; x < 221; ++x) { int at = (y + 91) * 479 + 130 + x; unit[y * 221 + x] = at < n ? scratch[at] : 0; }
}

static constexpr u16 rgb(int r, int g, int b) { return (u16)((r >> 3 << 11) | (g >> 2 << 5) | (b >> 3)); }
static u16 mix(u32 under, u32 over, int a) {        // a 0..64
    int r = (int)(under >> 11), g = (int)((under >> 5) & 63), b = (int)(under & 31);
    r += (((int)(over >> 11) - r) * a) >> 6; g += (((int)((over >> 5) & 63) - g) * a) >> 6; b += (((int)(over & 31) - b) * a) >> 6;
    return (u16)((r << 11) | (g << 5) | b);
}
static const u16 INK[6] = {0xffff, rgb(82, 134, 196), rgb(186, 132, 62), rgb(140, 150, 166), rgb(255, 78, 40), 0xffff};

static int letter(u16* to, int w, int h, int x, int base, u8 code, u16 ink) {
    int g = by_code[code & 127];
    if (code == ' ' || g == 255) return x + 5;
    int gw = GLYPH[g].w;
    for (int r = 0; r < 16; ++r) {
        int y = base - 11 + r; if (y < 0 || y >= h) continue;
        for (int c = 0; c < gw; ++c) {
            int a = letters[g][r * gw + c];
            if (a && x + c >= 0 && x + c < w) { u16* p = to + y * w + x + c; *p = mix(*p, ink, a); }
        }
    }
    return x + GLYPH[g].adv;
}
static void words(u16* to, int w, int h, const u8* s) {
    u16 ink = INK[0]; int x = 11, line = 0;
    for (; *s; ++s) {
        if (*s == '\n') { x = 11; line += 56; continue; }
        if (*s < 6) { ink = INK[*s]; continue; }
        x = letter(to, w, h, x, 17 + (((line + 2) * 21846) >> 16), *s, ink);
    }
}
static void disc(u16* to, int w, int cx, int cy, int r, u16 ink) {
    for (int y = -r - 1; y <= r + 1; ++y) for (int x = -r - 1; x <= r + 1; ++x) {
        int in = r * r + r - (x * x + y * y);           // about 2r a pixel at the rim
        int a = in <= 0 ? 0 : in >= 2 * r ? 64 : (r == 26 ? (in * 79) >> 6 : r == 16 ? in * 2 : 64);
        if (a) { u16* p = to + (cy + y) * w + cx + x; *p = mix(*p, ink, a); }
    }
}
static void key(u16* to, int w, int h, int x0, int y0, int kind, const u8* label) {
    const u16* from = keys[kind < 4 ? kind : 1];
    for (int y = 0; y < 88 && y0 + y < h; ++y) for (int x = 0; x < 87; ++x) {
        u16 v = from[y * 87 + x];
        if (kind == 4 && x >= 26 && x < 62 && y >= 31 && y < 58) v = from[25 * 87 + 43];
        to[(y0 + y) * w + x0 + x] = v;
    }
    if (kind != 4) return;
    int wide = 0;
    for (const u8* s = label; *s; ++s) wide += *s == ' ' ? 5 : GLYPH[by_code[*s]].adv;
    int x = x0 + 43 - (wide >> 1);
    for (const u8* s = label; *s; ++s) x = letter(to, w, h, x, y0 + 48, *s, rgb(66, 78, 92));
}
static void picture(u16* to, int w, int h, int x, int y, const Pic& p) {
    if (p.a == 5) { for (int r = 0; r < 80; ++r) for (int c = 0; c < 221; ++c) to[(y + r) * w + x + c] = unit[r * 221 + c]; return; }
    if (p.a == 6) {
        static const u16 CAP[4] = {rgb(52, 84, 134), rgb(150, 108, 52), rgb(140, 142, 144), rgb(246, 96, 40)};
        for (int i = 0; i < 4; ++i) {
            int cx = x + 28 + (i & 1) * 64, cy = y + 28 + (i >> 1) * 64;
            disc(to, w, cx, cy, 26, rgb(206, 210, 200)); disc(to, w, cx, cy, 16, CAP[i]);
        }
        return;
    }
    key(to, w, h, x, y, p.a, TEXT + p.ta);
    if (p.b != 255) key(to, w, h, x + 93, y, p.b, TEXT + p.tb);
}
static void title(u16* to, int w, int h, u32 arg) {
    const u8* t = TEXT + (arg & 0xffffff); int wide = 0;
    for (int pass = 0; pass < 2; ++pass) {
        int x = (w - wide) >> 1;
        for (const u8* s = t; *s; ++s) {
            if (*s == ' ') { x += 9; if (!pass) wide += 9; continue; }
            for (int i = 0; i < TITLE_GLYPHS; ++i) if (TITLE[i].code == *s) {
                int gw = TITLE[i].w;
                if (pass) for (int r = 0; r < 24; ++r) for (int c = 0; c < gw; ++c) {
                    int a = nibble(TITLE[i].at, r * gw + c);
                    if (a) to[(42 + r) * w + x + c] = mix(to[(42 + r) * w + x + c], 0xffff, a);
                }
                x += gw + 1; if (!pass) wide += gw + 1; break;
            }
        }
    }
    const Pic& p = PIC[arg >> 24];
    int pw = p.a == 5 ? 221 : p.a == 6 ? 120 : p.b == 255 ? 87 : 180;
    picture(to, w, h, (w - pw) >> 1, p.a == 6 ? 84 : 91, p);
}

void op1f_ug_tile(u8* image) {
    int k, c = which(image, &k);
    if (!ours(c, k)) { STOCK_TILE(image); return; }
    u16* to = *(u16**)(image + 0x28);
    if (!to || !room) { *(u32*)(image + 0x24) = to ? 2 : 0; return; }
    if (!ready) { scratch = (u16*)(room + 3 * SLOT_BYTES); take_letters(); ready = 1; STOCK_LOG(3, "op1f/user_guide.cpp", 1, "%d chapters added to the user guide", (int)CHAPTERS); }
    // A chapter left behind before its turn came: its slot may be another's by now. Given back unpainted, unless wanted again.
    u32 mask; asm volatile("cli %0;" : "=d"(mask));
    int at = COMING == -1 ? CURRENT : COMING, away = c - at;
    if (away > 1 || away < -1) { *(u32*)(image + 0x28) = 0; *(u32*)(image + 0x24) = 0; asm volatile("sti %0;" : : "d"(mask)); return; }
    asm volatile("sti %0;" : : "d"(mask));
    const Tile& t = TILE[CHAPTER[c - 1].first + k];
    if (t.kind == 0) title(to, t.w, t.h, t.arg);
    else if (t.kind == 1) picture(to, t.w, t.h, 0, 0, PIC[t.arg]);
    else words(to, t.w, t.h, TEXT + t.arg);
    *(u32*)(image + 0x24) = 2;
}
