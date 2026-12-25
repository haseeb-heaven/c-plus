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

/* -- Maths ------------------------------------------------------------------ */

static f32 bsin(f32 x) {
    f32 q = x / (PI * 2.0f);
    q -= floorf(q + 0.5f);
    if (q > 0.25f) { q = 0.5f - q; }
    if (q < -0.25f) { q = -0.5f - q; }
    f32 z = q * PI * 2.0f;
    f32 s = z * z;
    return z * (1.0f - s * (0.16666667f - s * (0.008333333f - s * 0.00019515296f)));
}

static f32 bcos(f32 x) { return bsin(x + PI / 2.0f); }

static f32 batan2(f32 y, f32 x) {
    f32 p = fabsf(x);
    f32 q = fabsf(y);
    f32 a = minf(p, q) / maxf(maxf(p, q), 0.000001f);
    f32 s = a * a;
    f32 r = a * (0.999866f + s * (-0.3302995f + s * (0.180141f + s * (-0.085133f + s * 0.0208351f))));
    if (q > p) { r = PI / 2.0f - r; }
    if (x < 0.0f) { r = PI - r; }
    return y < 0.0f ? -r : r;
}

static f32 bexp2(f32 x) {
    f32 n = floorf(x);
    f32 f = x - n;
    u32 bits = ((u32)((i32)n + 127)) << 23;
    f32 scale;
    memcpy(&scale, &bits, sizeof(scale));
    return (1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0111222f)))) * scale;
}

static f32 bhypot(f32 x, f32 y) { return sqrtf(x * x + y * y); }

/* -- WAD -------------------------------------------------------------------- */

static u32 wb(u32 o) { return g.wad[o & 0x7fffffu]; }

static u32 rw(u32 o) { return wb(o) | (wb(o + 1) << 8); }

static u32 lw(u32 o) { return rw(o) | (rw(o + 2) << 16); }

static i32 shs(u32 o) {
    u32 v = rw(o) & 0xffffu;
    return v >= 32768u ? (i32)v - 65536 : (i32)v;
}

static f32 sh(u32 o) { return (f32)shs(o); }

static u32 find_lump(const char *name, u32 add) {
    u32 i = g.n;
    size_t len = strlen(name);
    while (i > 0) {
        i--;
        u32 j = 0;
        while (j < 8) {
            u32 c = j < len ? (u32)(u8)name[j] : 0;
            if (j + 1 == len) { c += add; }
            if (wb(g.dir + i * 16 + 8 + j) != c) { break; }
            j++;
        }
        if (j == 8) { return i; }
    }
    return 0;
}

static u32 off(u32 i) { return lw(g.dir + i * 16); }

static u32 lump(const char *name, u32 add) { return off(find_lump(name, add)); }

static u32 twin(u32 o) {
    u32 i = g.n;
    while (i > 0) {
        i--;
        u32 d = g.dir + i * 16 + 8;
        if (lw(d) == lw(o) && lw(d + 4) == lw(o + 4)) { return i; }
    }
    return 0;
}

static u32 texture(u32 o, u32 flip) {
    for (u32 i = 1; i < g.tcount; i++) {
        u32 n = g.tn[i].n;
        if ((lw(n) ^ flip) == lw(o) && lw(n + 4) == lw(o + 4)) { return i; }
    }
    return 0;
}

/* -- Drawing ---------------------------------------------------------------- */

static u32 px(f32 x, u32 hi) { return minu(f2u(ceilf(x - 0.5f)), hi); }

static u32 wrapf(f32 v, u32 m) {
    if (m == 0) { return 0; }
    i32 r = (i32)floorf(v) % (i32)m;
    return r < 0 ? (u32)(r + (i32)m) : (u32)r;
}

static u32 shade(u32 li, f32 z) {
    if (g.pw[2] > 0) { return g.cm; }
    u32 k = minu((li >> 4) + (g.flash > 0 ? 1u : 0u), 15);
    f32 t = (60.0f - (f32)(k * 4)) - 1280.0f / (z + 16.0f);
    return g.cm + minu(f2u(t), 31) * 256;
}

static void patch(u32 o, f32 x, f32 y, f32 sc, f32 z, u32 cm, bool flip) {
    u32 pw = rw(o);
    u32 sx_end = px(x + (f32)pw * sc, 320);
    for (u32 sx = px(x, 320); sx < sx_end; sx++) {
        u32 c = minu(f2u(((f32)sx + 0.5f - x) / sc), pw - 1);
        if (flip) { c = pw - 1 - c; }
        u32 po = o + lw(o + 8 + c * 4);
        while (wb(po) != 255) {
            f32 top = y + (f32)wb(po) * sc;
            u32 n = wb(po + 1);
            u32 sy_end = px(top + (f32)n * sc, 200);
            for (u32 sy = px(top, 200); sy < sy_end; sy++) {
                u32 i = sy * 320 + sx;
                if (z <= g.zb[i]) {
                    u32 v = po + 3 + minu(f2u(((f32)sy + 0.5f - top) / sc), n - 1);
                    if (cm == 0) {
                        g.fb[i] = g.wad[(g.cm + 1536 + g.fb[(i + 320 * ((i + g.t) % 3)) % 53760]) & 0x7fffffu];
                    } else {
                        g.fb[i] = g.wad[(cm + wb(v)) & 0x7fffffu];
                    }
                    g.zb[i] = z;
                }
            }
            po += n + 4;
        }
    }
}

static void hud(const char *name, u32 add, f32 x, f32 y) {
    u32 o = lump(name, add);
    u32 cm = g.cm;
    patch(o, x - sh(o + 4), y - sh(o + 6), 1.0f, -1.0f, cm, false);
}

static void center(const char *name, u32 add, f32 y) {
    f32 x = 160.0f - sh(lump(name, add)) / 2.0f;
    hud(name, add, x, y);
}

static void number(const char *name, u32 v, f32 x, f32 y, f32 step) {
    u32 n = v;
    f32 at = x;
    for (;;) {
        at -= step;
        hud(name, n % 10, at, y);
        n /= 10;
        if (n == 0) { break; }
    }
}

static void text(const char *s, f32 x, f32 y) {
    f32 at = x;
    for (size_t si = 0; s[si]; si++) {
        u8 c = (u8)s[si];
        if (c > ' ') {
            char name[9];
            u32 v = c;
            name[0] = 'S'; name[1] = 'T'; name[2] = 'C'; name[3] = 'F'; name[4] = 'N';
            name[5] = (char)('0' + v / 100);
            name[6] = (char)('0' + (v / 10) % 10);
            name[7] = (char)('0' + v % 10);
            name[8] = 0;
            hud(name, 0, at, y);
            at += sh(lump(name, 0));
        } else {
            at += 4.0f;
        }
    }
}

static void flat(u32 x, u32 y0, u32 y1, f32 h, u32 f, u32 li) {
    f32 k = (159.5f - (f32)x) / 160.0f;
    if (f == g.sky) {
        u32 o = g.tn[g.skyt].o + wrapf((g.a + batan2(k, 1.0f)) * 162.97466f, 256) * 128;
        for (u32 y = y0; y < y1; y++) { g.fb[y * 320 + x] = (u8)(g.tx[o + ((y + 16) & 127)] & 255u); }
        return;
    }
    u32 o = off(f);
    if (f - g.nuke < 3) { o = off(g.nuke + (f - g.nuke + g.t / 8) % 3); }
    f32 rx = g.cs - g.sn * k;
    f32 ry = g.sn + g.cs * k;
    for (u32 y = y0; y < y1; y++) {
        f32 d = (h - g.vz) * 160.0f / (83.5f - (f32)y);
        if (d > 0.0f) {
            u32 i = y * 320 + x;
            u32 u = f2i_u(floorf(g.vx + d * rx)) & 63;
            u32 v = f2i_u(floorf(-g.vy - d * ry)) & 63;
            g.fb[i] = (u8)wb(shade(li, d) + wb(o + v * 64 + u));
            g.zb[i] = d * 1.15f + 8.0f;
        }
    }
}

static void wall(u32 x, u32 y0, u32 y1, u32 tex, f32 u, f32 top, f32 z, u32 cm, bool once) {
    if (tex == 0) { return; }
    u32 t = tex;
    if (t - g.slime < 3) { t = g.slime + (t - g.slime + g.t / 8) % 3; }
    Tex q = g.tn[t];
    u32 o = q.o + wrapf(u, q.w) * q.h;
    for (u32 y = y0; y < y1; y++) {
        f32 v = top - g.vz - (83.5f - (f32)y) * z / 160.0f;
        u32 i = y * 320 + x;
        if (z <= g.zb[i] && !(once && (v < 0.0f || v >= (f32)q.h))) {
            u32 p = g.tx[o + wrapf(v, q.h)];
            if (p != 0) {
                g.fb[i] = (u8)wb(cm + (p & 255));
                g.zb[i] = z;
            }
        }
    }
}

static void seg(u32 s, bool masked) {
    u32 o = g.l[5] + s * 12;
    u32 li = rw(o + 6);
    Line ln = g.ln[li];
    bool back = rw(o + 8) == 1;
    Side side = g.sd[back ? ln.s1 : ln.s0];
    u32 v1 = g.l[4] + rw(o) * 4;
    u32 v2 = g.l[4] + rw(o + 2) * 4;
    f32 ax = sh(v1) - g.vx;
    f32 ay = sh(v1 + 2) - g.vy;
    f32 bx = sh(v2) - g.vx;
    f32 by = sh(v2 + 2) - g.vy;
    f32 z1 = ax * g.cs + ay * g.sn;
    f32 z2 = bx * g.cs + by * g.sn;
    f32 s1 = ax * g.sn - ay * g.cs;
    f32 s2 = bx * g.sn - by * g.cs;
    f32 u1 = sh(o + 10) + side.x;
    f32 u2 = u1 + bhypot(bx - ax, by - ay);
    if (ln.sp == 48) {
        u1 += (f32)g.t;
        u2 += (f32)g.t;
    }
    if (z1 < 1.0f && z2 < 1.0f) { return; }
    if (z1 < 1.0f) {
        f32 k = (1.0f - z1) / (z2 - z1);
        s1 += (s2 - s1) * k;
        u1 += (u2 - u1) * k;
        z1 = 1.0f;
    }
    if (z2 < 1.0f) {
        f32 k = (1.0f - z2) / (z1 - z2);
        s2 += (s1 - s2) * k;
        u2 += (u1 - u2) * k;
        z2 = 1.0f;
    }
    f32 p1 = 160.0f + s1 * 160.0f / z1;
    f32 p2 = 160.0f + s2 * 160.0f / z2;
    if (p1 >= p2) { return; }
    g.ln[li].seen = 1;
    Sector f = g.sec[side.s];
    bool two = ln.b != NONE;
    Sector r = g.sec[back ? ln.f : (two ? ln.b : ln.f)];
    bool sky = two && f.cf == g.sky && r.cf == g.sky;
    if (sky) { f.c = r.c; }
    if (two && side.mid != 0 && !masked && g.mn < 512) {
        g.ms[g.mn] = s;
        g.mn += 1;
    }
    bool low = (ln.fl & 16) != 0;
    u32 light = f.li;
    if (ax == bx) { light += 16; }
    if (ay == by && light > 15) { light -= 16; }
    u32 x_end = px(p2, 320);
    for (u32 x = px(p1, 320); x < x_end; x++) {
        u32 hi = masked ? 0 : g.hi[x];
        u32 lo = masked ? 168 : g.lo[x];
        if (hi < lo) {
            f32 k = ((f32)x + 0.5f - p1) / (p2 - p1);
            f32 iz = 1.0f / z1 + (1.0f / z2 - 1.0f / z1) * k;
            f32 z = 1.0f / iz;
            f32 u = (u1 / z1 + (u2 / z2 - u1 / z1) * k) * z;
            f32 m = iz * 160.0f;
            u32 cm = shade(light, z);
            u32 yc = maxu(px(84.0f - (f.c - g.vz) * m, lo), hi);
            u32 yf = maxu(px(84.0f - (f.f - g.vz) * m, lo), yc);
            u32 yt = maxu(px(84.0f - (r.c - g.vz) * m, yf), yc);
            u32 yb = maxu(px(84.0f - (r.f - g.vz) * m, yf), yt);
            f32 h = (f32)g.tn[side.mid].h;
            if (masked) {
                f32 top = low ? maxf(f.f, r.f) + h : minf(f.c, r.c);
                wall(x, yt, yb, side.mid, u, top + side.y, z, cm, true);
            } else {
                flat(x, hi, yc, f.c, f.cf, f.li);
                flat(x, yf, lo, f.f, f.ff, f.li);
                if (two) {
                    if (r.c < f.c) {
                        f32 top = (ln.fl & 8) != 0 ? f.c : r.c + (f32)g.tn[side.up].h;
                        wall(x, yc, yt, side.up, u, top + side.y, z, cm, false);
                    }
                    if (r.f > f.f) {
                        f32 top = low ? f.c : r.f;
                        wall(x, yb, yf, side.lo, u, top + side.y, z, cm, false);
                    }
                    g.hi[x] = yt;
                    g.lo[x] = yb;
                } else {
                    wall(x, yc, yf, side.mid, u, (low ? f.f + h : f.c) + side.y, z, cm, false);
                    g.hi[x] = 168;
                }
                if (g.hi[x] >= g.lo[x]) { g.open -= 1; }
            }
        }
    }
}

