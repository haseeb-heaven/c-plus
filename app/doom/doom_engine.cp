/* DOOM, episode one (shareware), ported to Modern C+ from R44VC0RP/bloom.
 *
 * Original engine: BLOOM by R44VC0RP (https://github.com/R44VC0RP/bloom),
 * GPL-2.0. DOOM and doom1.wad belong to id Software; this port is unaffiliated.
 * See NOTICE and LICENSE in this directory.
 */
#include "doom_engine.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t i32;
typedef float f32;

#define NONE 0xffffu
#define PI 3.1415927f
#define FAR 1000000000.0f

#define SOLID 1u
#define SHOOT 2u
#define MISSILE 4u
#define ITEM 8u
#define FLOAT_ 16u
#define ONCE 32u
#define BRIGHT 64u
#define MONSTER 128u
#define COUNT 256u
#define AMBUSH 512u
#define DROPPED 1024u
#define FUZZ 2048u

typedef struct Thing {
    u32 k;
    f32 x, y, z, mx, my, mz, a, r, h, fz, cz;
    i32 hp;
    u32 fl, st, ph, fr, tm, tg, dir, mc, rt;
} Thing;

typedef struct Sector {
    f32 f, c;
    u32 ff, cf, base, li, sp, tag, mv;
    f32 dst, spd;
    u32 wait;
    f32 ret;
    u32 hold, heard;
} Sector;

typedef struct Side { f32 x, y; u32 up, lo, mid, s; } Side;

typedef struct Line {
    f32 x, y, dx, dy;
    u32 fl, sp, tag, s0, s1, f, b, seen;
} Line;

typedef struct Tex { u32 w, h, o, n; } Tex;
typedef struct Sfx { f32 p; u32 o; f32 n, l, r; } Sfx;
typedef struct Voice {
    u32 i, n, c;
    f32 v, f;
    u32 on;
    f32 p0, p1;
    f32 e0, e1;
    u32 s0, s1;
    f32 m0, m1;
} Voice;

typedef struct G {
    u32 wp, t;
    f32 tf;
    u32 skill, ws, mp, hl;
    f32 tc;
    u32 wipe;
    f32 cs, sn;
    u32 ar, cm;
    f32 vz;
    u32 pain, bonus, level, mw;
    f32 ez;
    u32 own, at, dir, mode;
    f32 vx, vy;
    u32 nw;
    f32 wy;
    u32 n, mn, flash, swt, next, sky, slime, nuke;
    f32 a, td;
    u32 ht, wt, refire, bag, key, msg, seed, tcount, mus, ch, open, moving;
    u32 kills, items, secrets, tk, ti, ts, keys, map, pal, gen, s0, skyt, sws, auto_;
    u32 am[3];
    u32 pw[4];
    u32 l[12];
    u32 c[12];
    u32 ins[16];
    f32 vol[16];
    f32 bend[16];
    f32 vel[16];
    Sfx sfx[8];
    i32 melt[160];
    u32 hi[320];
    u32 lo[320];
    Voice vo[24];
    u32 ms[512];
    Tex tn[160];
    f32 sin[1024];
    Sector sec[256];
    Side sd[2048];
    u8 fb[64000];
    u8 old[64000];
    Thing th[768];
    Line ln[1536];
    f32 zb[64000];
    u16 tx[1400000];
    u32 out[64000];
    f32 aud[2520];
    u8 wad[8388608];
} G;

static G g;

typedef struct Kind {
    u32 sp;
    u16 id;
    u16 hp;
    u16 fl;
    u8 f, n, tc, r, h;
} Kind;

typedef struct Monster {
    u8 spd, pc, tc, hit, pf, df, dn, xn;
    const char *see;
    u8 sn;
    const char *pain;
    const char *die;
    u8 kn;
    const char *act;
} Monster;

typedef struct KindSrc {
    u16 id;
    const char *sp;
    u8 f, n, tc, r, h;
    u16 hp, fl;
} KindSrc;

static Kind KINDS[54];

static const KindSrc KIND_SRC[54] = {
    {0, "----", 0, 0, 0, 0, 0, 0, 0},
    {1, "PLAY", 0, 1, 9, 16, 56, 100, 3},
    {3004, "POSS", 0, 2, 9, 20, 56, 20, 131},
    {9, "SPOS", 0, 2, 9, 20, 56, 30, 131},
    {3001, "TROO", 0, 2, 9, 20, 56, 60, 131},
    {3002, "SARG", 0, 2, 9, 30, 56, 150, 131},
    {58, "SARG", 0, 2, 9, 30, 56, 150, 2179},
    {3003, "BOSS", 0, 2, 9, 24, 64, 1000, 131},
    {0, "BAL1", 0, 2, 4, 6, 8, 10, 84},
    {0, "BAL1", 2, 3, 6, 6, 8, 0, 112},
    {0, "BAL7", 0, 2, 4, 6, 16, 15, 84},
    {0, "BAL7", 2, 3, 6, 6, 16, 0, 112},
    {0, "MISL", 0, 1, 4, 11, 8, 20, 84},
    {0, "MISL", 1, 3, 6, 11, 8, 0, 112},
    {2035, "BAR1", 0, 2, 6, 10, 42, 20, 3},
    {0, "BEXP", 0, 5, 6, 10, 42, 0, 112},
    {0, "PUFF", 0, 4, 4, 4, 4, 0, 48},
    {0, "BLUD", 0, 3, 8, 4, 4, 0, 32},
    {0, "TFOG", 0, 10, 6, 4, 4, 0, 112},
    {14, "----", 0, 1, 9, 4, 4, 0, 0},
    {2001, "SHOT", 0, 1, 6, 20, 16, 0, 8},
    {2002, "MGUN", 0, 1, 6, 20, 16, 0, 8},
    {2003, "LAUN", 0, 1, 6, 20, 16, 0, 8},
    {2005, "CSAW", 0, 1, 6, 20, 16, 0, 8},
    {2007, "CLIP", 0, 1, 6, 20, 16, 0, 8},
    {2048, "AMMO", 0, 1, 6, 20, 16, 0, 8},
    {2008, "SHEL", 0, 1, 6, 20, 16, 0, 8},
    {2049, "SBOX", 0, 1, 6, 20, 16, 0, 8},
    {2010, "ROCK", 0, 1, 6, 20, 16, 0, 8},
    {2046, "BROK", 0, 1, 6, 20, 16, 0, 8},
    {8, "BPAK", 0, 1, 6, 20, 16, 0, 8},
    {2011, "STIM", 0, 1, 6, 20, 16, 0, 8},
    {2012, "MEDI", 0, 1, 6, 20, 16, 0, 8},
    {2014, "BON1", 0, 4, 6, 20, 16, 0, 264},
    {2015, "BON2", 0, 4, 6, 20, 16, 0, 264},
    {2013, "SOUL", 0, 4, 6, 20, 16, 0, 328},
    {2018, "ARM1", 0, 2, 6, 20, 16, 0, 8},
    {2019, "ARM2", 0, 2, 6, 20, 16, 0, 8},
    {5, "BKEY", 0, 2, 6, 20, 16, 0, 8},
    {6, "YKEY", 0, 2, 6, 20, 16, 0, 8},
    {13, "RKEY", 0, 2, 6, 20, 16, 0, 8},
    {2024, "PINS", 0, 4, 6, 20, 16, 0, 328},
    {2025, "SUIT", 0, 1, 6, 20, 16, 0, 72},
    {2045, "PVIS", 0, 2, 6, 20, 16, 0, 328},
    {2026, "PMAP", 0, 4, 6, 20, 16, 0, 328},
    {2028, "COLU", 0, 1, 9, 16, 48, 0, 65},
    {48, "ELEC", 0, 1, 9, 16, 128, 0, 1},
    {46, "TRED", 0, 4, 4, 16, 56, 0, 65},
    {35, "CBRA", 0, 1, 9, 16, 56, 0, 65},
    {34, "CAND", 0, 1, 9, 8, 16, 0, 64},
    {24, "POL5", 0, 1, 9, 8, 16, 0, 0},
    {15, "PLAY", 13, 1, 9, 8, 16, 0, 0},
    {10, "PLAY", 22, 1, 9, 8, 16, 0, 0},
    {12, "PLAY", 22, 1, 9, 8, 16, 0, 0},
};

static const Monster MON[6] = {
    {8, 200, 4, 1, 6, 7, 5, 9, "DSPOSIT1", 3, "DSPOPAIN", "DSPODTH1", 3, "DSBGACT"},
    {8, 170, 3, 1, 6, 7, 5, 9, "DSPOSIT1", 3, "DSPOPAIN", "DSPODTH1", 3, "DSBGACT"},
    {8, 200, 3, 2, 7, 8, 5, 8, "DSBGSIT1", 2, "DSPOPAIN", "DSBGDTH1", 2, "DSBGACT"},
    {10, 180, 2, 2, 7, 8, 6, 0, "DSSGTSIT", 1, "DSDMPAIN", "DSSGTDTH", 1, "DSDMACT"},
    {10, 180, 2, 2, 7, 8, 6, 0, "DSSGTSIT", 1, "DSDMPAIN", "DSSGTDTH", 1, "DSDMACT"},
    {8, 50, 3, 2, 7, 8, 7, 0, "DSBRSSIT", 1, "DSDMPAIN", "DSBRSDTH", 1, "DSDMACT"},
};

typedef struct Special { u8 sp, trig, act; } Special;

static const Special SPECIALS[34] = {
    {1, 4, 'd'}, {26, 4, 'd'}, {27, 4, 'd'}, {28, 4, 'd'}, {31, 0, 'o'}, {32, 0, 'o'}, {33, 0, 'o'}, {34, 0, 'o'},
    {2, 1, 'o'}, {5, 1, 'r'}, {7, 0, 's'}, {8, 1, 's'}, {9, 0, 'n'}, {11, 0, 'x'}, {16, 1, 'c'}, {18, 0, 'f'}, {20, 0, 'g'},
    {22, 1, 'g'}, {23, 0, 'l'}, {35, 1, 'i'}, {36, 1, 't'}, {46, 6, 'o'}, {51, 0, 'h'}, {62, 4, 'p'}, {63, 4, 'd'}, {70, 4, 't'},
    {76, 5, 'c'}, {82, 5, 'l'}, {86, 5, 'o'}, {88, 5, 'p'}, {90, 5, 'd'}, {91, 5, 'r'}, {98, 5, 't'}, {103, 0, 'o'},
};

static const char *const ANIM[6] = {
    "B4c4D5C4B5", "A4b6C4B5", "A3a7B5C5D4C5B5A3A7", "a4b4", "B8b<", "a4b4"
};
static u32 GUNS[6];
static const u32 AMMO[6] = {3, 0, 1, 0, 2, 3};
static const u32 MAXAMMO[3] = {200, 50, 50};
static const u32 MAP_SIZE[9] = {1, 10, 14, 30, 4, 12, 4, 28, 26};

static f32 minf(f32 a, f32 b) { return a < b ? a : b; }
static f32 maxf(f32 a, f32 b) { return a > b ? a : b; }
static u32 minu(u32 a, u32 b) { return a < b ? a : b; }
static u32 maxu(u32 a, u32 b) { return a > b ? a : b; }
static i32 min_i(i32 a, i32 b) { return a < b ? a : b; }
static i32 max_i(i32 a, i32 b) { return a > b ? a : b; }
static f32 clampf(f32 v, f32 lo, f32 hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* Wasm-like float conversions: saturate negative to 0 for unsigned. */
static u32 f2u(f32 v) {
    if (!(v > 0.0f)) { return 0; }
    if (v >= 4294967295.0f) { return 0xffffffffu; }
    return (u32)v;
}
static u32 f2i_u(f32 v) {
    if (!(v > -2147483648.0f)) { return 0x80000000u; }
    if (v >= 2147483647.0f) { return 0x7fffffffu; }
    return (u32)(i32)v;
}

static u32 cc4(const char s[4]) {
    return (u32)(u8)s[0] | ((u32)(u8)s[1] << 8) | ((u32)(u8)s[2] << 16) | ((u32)(u8)s[3] << 24);
}

static void init_kinds(void) {
    for (u32 i = 0; i < 54; i++) {
        Kind k;
        k.id = KIND_SRC[i].id;
        k.sp = cc4(KIND_SRC[i].sp);
        k.f = KIND_SRC[i].f;
        k.n = KIND_SRC[i].n;
        k.tc = KIND_SRC[i].tc;
        k.r = KIND_SRC[i].r;
        k.h = KIND_SRC[i].h;
        k.hp = KIND_SRC[i].hp;
        k.fl = KIND_SRC[i].fl;
        KINDS[i] = k;
    }
    GUNS[0] = cc4("PUNG");
    GUNS[1] = cc4("PISG");
    GUNS[2] = cc4("SHTG");
    GUNS[3] = cc4("CHGG");
    GUNS[4] = cc4("MISG");
    GUNS[5] = cc4("SAWG");
}

