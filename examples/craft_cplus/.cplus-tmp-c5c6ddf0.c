#if defined(CPLUS_AUTO_RUNTIME)
extern void cplus_set_auto_runtime(int);
static void __attribute__((constructor)) __cplus_auto_runtime_init(void) {
  cplus_set_auto_runtime(1);
}
#endif
#include <stddef.h>
extern size_t __cplus_bounds_check(size_t, size_t, const char *);
extern void cplus_check_nonnull(const void *, const char *, int, const char *);
#if defined(__GNUC__) || defined(__clang__)
#define CPLUS_NONNULL(P) ({ __typeof__(P) __cplus_nn_p = (P); \
  cplus_check_nonnull((const void *)__cplus_nn_p, __FILE__, __LINE__, #P); \
  __cplus_nn_p; })
#else
#define CPLUS_NONNULL(P) \
  (cplus_check_nonnull((const void *)(P), __FILE__, __LINE__, #P), (P))
#endif
#include <stdint.h>
#if defined(__GNUC__) || defined(__clang__)
#  define CPLUS_STATIC_INLINE __attribute__((unused)) static
#else
#  define CPLUS_STATIC_INLINE static
#endif
extern int64_t __cplus_checked_add_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_sub_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_mul_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_div_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_rem_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_shl_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_shr_i64(int64_t, int64_t, unsigned, unsigned);
extern int64_t __cplus_checked_narrow_i64(uint64_t, unsigned, unsigned, unsigned, unsigned);
extern int64_t __cplus_checked_f2i_i64(double, unsigned, unsigned);
CPLUS_STATIC_INLINE int64_t __cplus_inline_f2i_i64(double v, unsigned bits, unsigned sgn) {
  double lo, hi;
  if (v != v) return __cplus_checked_f2i_i64(v, bits, sgn);
  if (sgn) {
    if (bits == 32) { lo = -2147483648.0; hi = 2147483648.0; }
    else if (bits == 64) {
      lo = -9223372036854775808.0; hi = 9223372036854775808.0;
    } else {
      int b = (int)bits, i; double p = 1.0;
      for (i = 0; i < b - 1; ++i) p *= 2.0;
      lo = -p; hi = p;
    }
  } else {
    if (bits == 32) { lo = 0.0; hi = 4294967296.0; }
    else if (bits == 64) {
      lo = 0.0; hi = 18446744073709551616.0;
    } else {
      int b = (int)bits, i; double p = 1.0;
      for (i = 0; i < b; ++i) p *= 2.0;
      lo = 0.0; hi = p;
    }
  }
  if (!(v >= lo && v < hi)) return __cplus_checked_f2i_i64(v, bits, sgn);
  return (int64_t)v;
}
#if defined(__has_builtin)
#  if __has_builtin(__builtin_add_overflow) && __has_builtin(__builtin_sub_overflow) && __has_builtin(__builtin_mul_overflow)
#    define CPLUS_HAVE_INLINE_ARITH 1
#  endif
#endif
#ifdef CPLUS_HAVE_INLINE_ARITH
#define CPLUS_ARITH_INLINE CPLUS_STATIC_INLINE
CPLUS_ARITH_INLINE int64_t __cplus_inline_add_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  int64_t r; int32_t r32;
  if (bits == 32) {
    if (__builtin_add_overflow((int32_t)a, (int32_t)b, &r32))
      return __cplus_checked_add_i64(a, b, bits, sgn);
    return (int64_t)r32;
  }
  if (bits == 64 && sgn) {
    if (__builtin_add_overflow(a, b, &r))
      return __cplus_checked_add_i64(a, b, bits, sgn);
    return r;
  }
  return __cplus_checked_add_i64(a, b, bits, sgn);
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_sub_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  int64_t r; int32_t r32;
  if (bits == 32) {
    if (__builtin_sub_overflow((int32_t)a, (int32_t)b, &r32))
      return __cplus_checked_sub_i64(a, b, bits, sgn);
    return (int64_t)r32;
  }
  if (bits == 64 && sgn) {
    if (__builtin_sub_overflow(a, b, &r))
      return __cplus_checked_sub_i64(a, b, bits, sgn);
    return r;
  }
  return __cplus_checked_sub_i64(a, b, bits, sgn);
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_mul_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  int64_t r; int32_t r32;
  if (bits == 32) {
    if (__builtin_mul_overflow((int32_t)a, (int32_t)b, &r32))
      return __cplus_checked_mul_i64(a, b, bits, sgn);
    return (int64_t)r32;
  }
  if (bits == 64 && sgn) {
    if (__builtin_mul_overflow(a, b, &r))
      return __cplus_checked_mul_i64(a, b, bits, sgn);
    return r;
  }
  return __cplus_checked_mul_i64(a, b, bits, sgn);
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_div_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  uint64_t ua, ub;
  if (sgn) {
    if (b == 0)
      return __cplus_checked_div_i64(a, b, bits, sgn);
    if (bits > 1 && bits <= 64 && b == -1 &&
        a == (bits == 32 ? (int64_t)INT32_MIN : INT64_MIN))
      return __cplus_checked_div_i64(a, b, bits, sgn);
    return a / b;
  }
  ua = (uint64_t)a; ub = (uint64_t)b;
  if (bits > 0 && bits < 64) {
    uint64_t m = (((uint64_t)1) << bits) - 1;
    ua &= m; ub &= m;
  }
  if (ub == 0)
    return __cplus_checked_div_i64(a, b, bits, sgn);
  return (int64_t)(ua / ub);
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_rem_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  uint64_t ua, ub;
  if (sgn) {
    if (b == 0)
      return __cplus_checked_rem_i64(a, b, bits, sgn);
    if (bits > 1 && bits <= 64 && b == -1 &&
        a == (bits == 32 ? (int64_t)INT32_MIN : INT64_MIN))
      return __cplus_checked_rem_i64(a, b, bits, sgn);
    return a % b;
  }
  ua = (uint64_t)a; ub = (uint64_t)b;
  if (bits > 0 && bits < 64) {
    uint64_t m = (((uint64_t)1) << bits) - 1;
    ua &= m; ub &= m;
  }
  if (ub == 0)
    return __cplus_checked_rem_i64(a, b, bits, sgn);
  return (int64_t)(ua % ub);
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_shl_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  if (b < 0 || (unsigned long long)b >= bits)
    return __cplus_checked_shl_i64(a, b, bits, sgn);
  if (sgn) {
    uint64_t ua = (uint64_t)a; unsigned c = (unsigned)b;
    // Allowed result bits are 0..bits-2; bit bits-1 is the
    // sign bit.  The old mask covered bits-1..0, so bits==64
    // gave ~limit==0 (no check at all) and bits==32 missed
    // a value reaching bit 31.
    uint64_t limit = (((uint64_t)1) << (bits - 1)) - 1;
    if (a < 0 || ((ua << c) & ~limit))
      return __cplus_checked_shl_i64(a, b, bits, sgn);
  }
  return (int64_t)((uint64_t)a << (uint64_t)b);
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_shr_i64(int64_t a, int64_t b, unsigned bits, unsigned sgn) {
  if (b < 0 || (unsigned long long)b >= bits)
    return __cplus_checked_shr_i64(a, b, bits, sgn);
  if (sgn)
    return (int64_t)(a >> (uint64_t)b);
  {
    uint64_t ua = (uint64_t)a;
    if (bits > 0 && bits < 64)
      ua &= (((uint64_t)1) << bits) - 1;
    return (int64_t)(ua >> (uint64_t)b);
  }
}
CPLUS_ARITH_INLINE int64_t __cplus_inline_narrow_i64(
    uint64_t v, unsigned sb, unsigned ss, unsigned db, unsigned ds) {
  uint64_t sv = v;
  if (ss && sb > 0 && sb < 64 && ((v >> (sb - 1)) & 1u))
    sv = v | (~((uint64_t)0) << sb);
  if (db < 64) {
    uint64_t m = (((uint64_t)1) << db) - 1;
    uint64_t t = sv & m;
    if (ds && ((t >> (db - 1)) & 1u)) t |= ~m;
    if (t == sv) return (int64_t)t;
  } else if (sv == v) {
    return (int64_t)v;
  }
  return __cplus_checked_narrow_i64(v, sb, ss, db, ds);
}
#else
#define __cplus_inline_add_i64 __cplus_checked_add_i64
#define __cplus_inline_sub_i64 __cplus_checked_sub_i64
#define __cplus_inline_mul_i64 __cplus_checked_mul_i64
#define __cplus_inline_div_i64 __cplus_checked_div_i64
#define __cplus_inline_rem_i64 __cplus_checked_rem_i64
#define __cplus_inline_shl_i64 __cplus_checked_shl_i64
#define __cplus_inline_shr_i64 __cplus_checked_shr_i64
#define __cplus_inline_narrow_i64 __cplus_checked_narrow_i64
#endif
#if defined(__GNUC__) || defined(__clang__)
#define CPLUS_CMPD_BIN(OP, P, T, B, BT, SG) \
  ({ __typeof__(&(P)) __cplus_ap = &(P); \
     *__cplus_ap = (T)__cplus_inline_##OP##_i64( \
         (int64_t)(*__cplus_ap), (int64_t)(B), (BT), (SG)); \
     *__cplus_ap; })
#define CPLUS_INC(OP, P, T, BT, SG, D, POST) \
  ({ __typeof__(&(P)) __cplus_ap = &(P); \
     __typeof__(*__cplus_ap) __cplus_ov = *__cplus_ap; \
     *__cplus_ap = (T)__cplus_inline_##OP##_i64( \
         (int64_t)__cplus_ov, (int64_t)(D), (BT), (SG)); \
     (POST) ? __cplus_ov : *__cplus_ap; })
#else
#define CPLUS_CMPD_BIN(OP, P, T, B, BT, SG) \
  ((P) = (T)__cplus_inline_##OP##_i64( \
      (int64_t)(P), (int64_t)(B), (BT), (SG)))
#define CPLUS_INC(OP, P, T, BT, SG, D, POST) \
  ((P) = (T)__cplus_inline_##OP##_i64((int64_t)(P), \
      (int64_t)(D), (BT), (SG)))
#endif
#define CPLUS_NEG(X, T, BT, SG) \
  ((T)__cplus_inline_sub_i64(0, (int64_t)(X), (BT), (SG)))
#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/examples/craft_cplus/voxel_world.cp"
/* Voxel world: terrain, chunk storage, face-culled meshing with ambient
 * occlusion and column light.  All storage comes from checked C+ allocators;
 * mesh CPU buffers are allocated once at maximum capacity and re-uploaded. */
#include "/var/folders/q0/rj0k1xgn28x14thfz4gnbm5c0000gn/T/cplus-hp-882d7a..h"

static const int VOX_FU[6][3] = {
    {0, 0, 1}, {0, 0, -1}, {1, 0, 0},
    {1, 0, 0}, {1, 0, 0}, {-1, 0, 0}
};
static const int VOX_FV[6][3] = {
    {0, 1, 0}, {0, 1, 0}, {0, 0, -1},
    {0, 0, 1}, {0, 1, 0}, {0, 1, 0}
};
static const int VOX_FN[6][3] = {
    {-1, 0, 0}, {1, 0, 0}, {0, 1, 0},
    {0, -1, 0}, {0, 0, -1}, {0, 0, 1}
};
static const int VOX_SU[4] = {-1, 1, 1, -1};
static const int VOX_SV[4] = {-1, -1, 1, 1};
static const int VOX_TRI[6] = {0, 1, 2, 0, 2, 3};

int vox_chunked(int x) {
    if (x >= 0) {
        return x / VOX_CHUNK;
    }
    return CPLUS_NEG(((((int)__cplus_inline_sub_i64((int64_t)(CPLUS_NEG(x, int, 32, 1) + VOX_CHUNK ), (int64_t)( 1), 32, 1))) / VOX_CHUNK), int, 32, 1);
}

int vox_is_plant(int w) {
    return w >= VOX_TALL_GRASS && w <= VOX_BLUE_FLOWER;
}

int vox_is_obstacle(int w) {
    if (w < 0) {
        w = CPLUS_NEG(w, int, 32, 1);
    }
    if (vox_is_plant(w) || w == VOX_AIR || w == VOX_CLOUD) {
        return 0;
    }
    return 1;
}

int vox_is_transparent(int w) {
    if (w == VOX_AIR) {
        return 1;
    }
    if (w < 0) {
        w = CPLUS_NEG(w, int, 32, 1);
    }
    if (vox_is_plant(w) || w == VOX_GLASS || w == VOX_LEAVES) {
        return 1;
    }
    return 0;
}

int vox_is_destructable(int w) {
    return w != VOX_AIR && w != VOX_CLOUD;
}

void vox_block_color(int w, float *r, float *g, float *b) {
    switch (w) {
        case VOX_GRASS:        *CPLUS_NONNULL(r) = 0.32f; *CPLUS_NONNULL(g) = 0.60f; *CPLUS_NONNULL(b) = 0.26f; break;
        case VOX_SAND:         *CPLUS_NONNULL(r) = 0.86f; *CPLUS_NONNULL(g) = 0.79f; *CPLUS_NONNULL(b) = 0.54f; break;
        case VOX_STONE:        *CPLUS_NONNULL(r) = 0.53f; *CPLUS_NONNULL(g) = 0.53f; *CPLUS_NONNULL(b) = 0.55f; break;
        case VOX_BRICK:        *CPLUS_NONNULL(r) = 0.66f; *CPLUS_NONNULL(g) = 0.34f; *CPLUS_NONNULL(b) = 0.27f; break;
        case VOX_WOOD:         *CPLUS_NONNULL(r) = 0.48f; *CPLUS_NONNULL(g) = 0.34f; *CPLUS_NONNULL(b) = 0.19f; break;
        case VOX_CEMENT:       *CPLUS_NONNULL(r) = 0.62f; *CPLUS_NONNULL(g) = 0.62f; *CPLUS_NONNULL(b) = 0.62f; break;
        case VOX_DIRT:         *CPLUS_NONNULL(r) = 0.45f; *CPLUS_NONNULL(g) = 0.32f; *CPLUS_NONNULL(b) = 0.20f; break;
        case VOX_PLANK:        *CPLUS_NONNULL(r) = 0.72f; *CPLUS_NONNULL(g) = 0.56f; *CPLUS_NONNULL(b) = 0.32f; break;
        case VOX_SNOW:         *CPLUS_NONNULL(r) = 0.92f; *CPLUS_NONNULL(g) = 0.94f; *CPLUS_NONNULL(b) = 0.96f; break;
        case VOX_GLASS:        *CPLUS_NONNULL(r) = 0.60f; *CPLUS_NONNULL(g) = 0.82f; *CPLUS_NONNULL(b) = 0.88f; break;
        case VOX_COBBLE:       *CPLUS_NONNULL(r) = 0.42f; *CPLUS_NONNULL(g) = 0.42f; *CPLUS_NONNULL(b) = 0.44f; break;
        case VOX_LIGHT_STONE:  *CPLUS_NONNULL(r) = 0.78f; *CPLUS_NONNULL(g) = 0.77f; *CPLUS_NONNULL(b) = 0.70f; break;
        case VOX_DARK_STONE:   *CPLUS_NONNULL(r) = 0.27f; *CPLUS_NONNULL(g) = 0.27f; *CPLUS_NONNULL(b) = 0.30f; break;
        case VOX_CHEST:        *CPLUS_NONNULL(r) = 0.70f; *CPLUS_NONNULL(g) = 0.48f; *CPLUS_NONNULL(b) = 0.20f; break;
        case VOX_LEAVES:       *CPLUS_NONNULL(r) = 0.22f; *CPLUS_NONNULL(g) = 0.48f; *CPLUS_NONNULL(b) = 0.22f; break;
        case VOX_CLOUD:        *CPLUS_NONNULL(r) = 0.93f; *CPLUS_NONNULL(g) = 0.95f; *CPLUS_NONNULL(b) = 0.98f; break;
        case VOX_TALL_GRASS:   *CPLUS_NONNULL(r) = 0.30f; *CPLUS_NONNULL(g) = 0.66f; *CPLUS_NONNULL(b) = 0.26f; break;
        case VOX_YELLOW_FLOWER:*CPLUS_NONNULL(r) = 0.96f; *CPLUS_NONNULL(g) = 0.84f; *CPLUS_NONNULL(b) = 0.20f; break;
        case VOX_RED_FLOWER:   *CPLUS_NONNULL(r) = 0.88f; *CPLUS_NONNULL(g) = 0.24f; *CPLUS_NONNULL(b) = 0.22f; break;
        case VOX_PURPLE_FLOWER:*CPLUS_NONNULL(r) = 0.62f; *CPLUS_NONNULL(g) = 0.34f; *CPLUS_NONNULL(b) = 0.78f; break;
        case VOX_SUN_FLOWER:   *CPLUS_NONNULL(r) = 0.98f; *CPLUS_NONNULL(g) = 0.72f; *CPLUS_NONNULL(b) = 0.18f; break;
        case VOX_WHITE_FLOWER: *CPLUS_NONNULL(r) = 0.96f; *CPLUS_NONNULL(g) = 0.96f; *CPLUS_NONNULL(b) = 0.94f; break;
        case VOX_BLUE_FLOWER:  *CPLUS_NONNULL(r) = 0.28f; *CPLUS_NONNULL(g) = 0.48f; *CPLUS_NONNULL(b) = 0.86f; break;
        default:               *CPLUS_NONNULL(r) = 0.55f; *CPLUS_NONNULL(g) = 0.55f; *CPLUS_NONNULL(b) = 0.55f; break;
    }
}

const char *vox_block_name(int w) {
    switch (w) {
        case VOX_GRASS: return "GRASS";
        case VOX_SAND: return "SAND";
        case VOX_STONE: return "STONE";
        case VOX_BRICK: return "BRICK";
        case VOX_WOOD: return "WOOD";
        case VOX_CEMENT: return "CEMENT";
        case VOX_DIRT: return "DIRT";
        case VOX_PLANK: return "PLANK";
        case VOX_SNOW: return "SNOW";
        case VOX_GLASS: return "GLASS";
        case VOX_COBBLE: return "COBBLE";
        case VOX_LIGHT_STONE: return "LIGHT STONE";
        case VOX_DARK_STONE: return "DARK STONE";
        case VOX_CHEST: return "CHEST";
        case VOX_LEAVES: return "LEAVES";
        case VOX_CLOUD: return "CLOUD";
        case VOX_TALL_GRASS: return "TALL GRASS";
        default: return "FLOWER";
    }
}

VoxChunk *vox_world_find(VoxWorld *w, int p, int q) {
    for (int i = 0; i < CPLUS_NONNULL(w)->count; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        if (CPLUS_NONNULL(w)->chunks[i].p == p && CPLUS_NONNULL(w)->chunks[i].q == q) {
            return &CPLUS_NONNULL(w)->chunks[i];
        }
    }
    return (VoxChunk *)0;
}

int vox_world_get(VoxWorld *w, int x, int y, int z) {
    if (y < 0 || y >= VOX_HEIGHT) {
        return VOX_AIR;
    }
    int p = vox_chunked(x);
    int q = vox_chunked(z);
    VoxChunk *c = vox_world_find(w, p, q);
    if (c == (VoxChunk *)0) {
        return VOX_AIR;
    }
    int lx = x - p * VOX_CHUNK;
    int lz = z - q * VOX_CHUNK;
    if (lx < 0 || lx >= VOX_CHUNK || lz < 0 || lz >= VOX_CHUNK) {
        return VOX_AIR;
    }
    return (int)CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][((int)__cplus_inline_add_i64((int64_t)(lz * VOX_CHUNK ), (int64_t)( lx), 32, 1))];
}

static void vox_mark_neighbor(VoxWorld *w, int p, int q) {
    VoxChunk *c = vox_world_find(w, p, q);
    if (c != (VoxChunk *)0) {
        CPLUS_NONNULL(c)->dirty = 1;
    }
}

void vox_world_set(VoxWorld *w, int x, int y, int z, int b) {
    if (y < 0 || y >= VOX_HEIGHT) {
        return;
    }
    int p = vox_chunked(x);
    int q = vox_chunked(z);
    VoxChunk *c = vox_world_find(w, p, q);
    if (c == (VoxChunk *)0) {
        return;
    }
    int lx = x - p * VOX_CHUNK;
    int lz = z - q * VOX_CHUNK;
    int off = ((int)__cplus_inline_add_i64((int64_t)(lz * VOX_CHUNK ), (int64_t)( lx), 32, 1));
    if ((int)CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][off] == b) {
        return;
    }
    CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][off] = (unsigned char)((unsigned char)__cplus_inline_narrow_i64((uint64_t)(b), 32, 1, 8, 0));
    CPLUS_NONNULL(c)->dirty = 1;
    if (lx == 0) {
        vox_mark_neighbor(w, ((int)__cplus_inline_sub_i64((int64_t)(p ), (int64_t)( 1), 32, 1)), q);
    }
    if (lx == VOX_CHUNK - 1) {
        vox_mark_neighbor(w, ((int)__cplus_inline_add_i64((int64_t)(p ), (int64_t)( 1), 32, 1)), q);
    }
    if (lz == 0) {
        vox_mark_neighbor(w, p, ((int)__cplus_inline_sub_i64((int64_t)(q ), (int64_t)( 1), 32, 1)));
    }
    if (lz == VOX_CHUNK - 1) {
        vox_mark_neighbor(w, p, ((int)__cplus_inline_add_i64((int64_t)(q ), (int64_t)( 1), 32, 1)));
    }
}

void vox_world_generate(VoxWorld *w) {
    int r = CPLUS_NONNULL(w)->radius;
    for (int dp = CPLUS_NEG(r, int, 32, 1); dp <= r; CPLUS_INC(add, dp, int, 32, 1, 1, 1)) {
        for (int dq = CPLUS_NEG(r, int, 32, 1); dq <= r; CPLUS_INC(add, dq, int, 32, 1, 1, 1)) {
            if (CPLUS_NONNULL(w)->count >= VOX_MAX_CHUNKS) {
                return;
            }
            VoxChunk *c = &CPLUS_NONNULL(w)->chunks[CPLUS_NONNULL(w)->count];
            CPLUS_NONNULL(c)->p = dp;
            CPLUS_NONNULL(c)->q = dq;
            CPLUS_NONNULL(c)->index = CPLUS_NONNULL(w)->count;
            CPLUS_NONNULL(c)->blocks = (unsigned char (*)[VOX_AREA])cplus_alloc_array(
                VOX_HEIGHT, VOX_AREA);
            CPLUS_NONNULL(c)->face_count = 0;
            CPLUS_NONNULL(c)->max_vertices = 0;
            CPLUS_NONNULL(c)->mesh_ready = 0;
            CPLUS_NONNULL(c)->dirty = 1;
            CPLUS_INC(add, CPLUS_NONNULL(w)->count, int, 32, 1, 1, 1);
        }
    }

    for (int dp = CPLUS_NEG(r, int, 32, 1); dp <= r; CPLUS_INC(add, dp, int, 32, 1, 1, 1)) {
        for (int dq = CPLUS_NEG(r, int, 32, 1); dq <= r; CPLUS_INC(add, dq, int, 32, 1, 1, 1)) {
            for (int lz = 0; lz < VOX_CHUNK; CPLUS_INC(add, lz, int, 32, 1, 1, 1)) {
                for (int lx = 0; lx < VOX_CHUNK; CPLUS_INC(add, lx, int, 32, 1, 1, 1)) {
                    int x = ((int)__cplus_inline_add_i64((int64_t)(dp * VOX_CHUNK ), (int64_t)( lx), 32, 1));
                    int z = ((int)__cplus_inline_add_i64((int64_t)(dq * VOX_CHUNK ), (int64_t)( lz), 32, 1));
                    float fx = (float)x;
                    float fz = (float)z;
                    float f = vox_noise2(fx * 0.01f, fz * 0.01f, 4, 0.5f, 2.0f);
                    float g = vox_noise2(-fx * 0.01f, -fz * 0.01f, 2, 0.9f, 2.0f);
                    float mh = g * 32.0f + 16.0f;
                    float hf = f * mh;
                    int h = ((int)__cplus_inline_f2i_i64((double)(hf), 32, 1));
                    int surface = VOX_GRASS;
                    if (h <= 12) {
                        h = 12;
                        surface = VOX_SAND;
                    }
                    if (h > VOX_HEIGHT - 12) {
                        h = VOX_HEIGHT - 12;
                    }
                    for (int y = 0; y < h; CPLUS_INC(add, y, int, 32, 1, 1, 1)) {
                        vox_world_set(w, x, y, z, surface);
                    }

                    if (surface == VOX_GRASS) {
                        if (vox_noise2(-fx * 0.1f, fz * 0.1f, 4, 0.8f, 2.0f) > 0.16f) {
                            vox_world_set(w, x, h, z, VOX_TALL_GRASS);
                        }
                        float fn = vox_noise2(fx * 0.05f, -fz * 0.05f, 4, 0.8f, 2.0f);
                        if (fn > 0.22f) {
                            float pick = vox_noise2(fx * 0.1f, fz * 0.1f, 4, 0.8f, 2.0f);
                            int flower = ((int)__cplus_inline_add_i64((int64_t)(VOX_YELLOW_FLOWER ), (int64_t)( ((int)__cplus_inline_f2i_i64((double)((pick * 6.0f)), 32, 1))), 32, 1));
                            if (flower > VOX_BLUE_FLOWER) {
                                flower = VOX_BLUE_FLOWER;
                            }
                            if (flower < VOX_YELLOW_FLOWER) {
                                flower = VOX_YELLOW_FLOWER;
                            }
                            vox_world_set(w, x, h, z, flower);
                        }
                        if (vox_noise2(fx, fz, 6, 0.5f, 2.0f) > 0.26f) {
                            for (int ty = ((int)__cplus_inline_add_i64((int64_t)(h ), (int64_t)( 3), 32, 1)); ty < ((int)__cplus_inline_add_i64((int64_t)(h ), (int64_t)( 8), 32, 1)); CPLUS_INC(add, ty, int, 32, 1, 1, 1)) {
                                for (int ox = -3; ox <= 3; CPLUS_INC(add, ox, int, 32, 1, 1, 1)) {
                                    for (int oz = -3; oz <= 3; CPLUS_INC(add, oz, int, 32, 1, 1, 1)) {
                                        int dy = ((int)__cplus_inline_sub_i64((int64_t)(ty ), (int64_t)( (((int)__cplus_inline_add_i64((int64_t)(h ), (int64_t)( 4), 32, 1)))), 32, 1));
                                        int d = ((int)__cplus_inline_add_i64((int64_t)(((int)__cplus_inline_add_i64((int64_t)(ox * ox ), (int64_t)( oz * oz), 32, 1)) ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(dy ), (int64_t)( dy), 32, 1))), 32, 1));
                                        if (d < 11 && ty < VOX_HEIGHT) {
                                            int wx = ((int)__cplus_inline_add_i64((int64_t)(x ), (int64_t)( ox), 32, 1));
                                            int wz = ((int)__cplus_inline_add_i64((int64_t)(z ), (int64_t)( oz), 32, 1));
                                            if (vox_world_get(w, wx, ty, wz) == VOX_AIR) {
                                                vox_world_set(w, wx, ty, wz, VOX_LEAVES);
                                            }
                                        }
                                    }
                                }
                            }
                            for (int ty = h; ty < ((int)__cplus_inline_add_i64((int64_t)(h ), (int64_t)( 7), 32, 1)) && ty < VOX_HEIGHT; CPLUS_INC(add, ty, int, 32, 1, 1, 1)) {
                                vox_world_set(w, x, ty, z, VOX_WOOD);
                            }
                        }
                    }

                    for (int y = 64; y < 72; CPLUS_INC(add, y, int, 32, 1, 1, 1)) {
                        float cn = vox_noise3(fx * 0.01f, (float)y * 0.1f,
                                              fz * 0.01f, 8, 0.5f, 2.0f);
                        if (cn > 0.30f) {
                            vox_world_set(w, x, y, z, VOX_CLOUD);
                        }
                    }
                }
            }
        }
    }
}

static int vox_column_light(VoxWorld *w, int x, int z, int y) {
    int top = 0;
    for (int ty = VOX_HEIGHT - 1; ty >= 0; CPLUS_INC(sub, ty, int, 32, 1, 1, 1)) {
        int b = vox_world_get(w, x, ty, z);
        if (b != VOX_AIR && !vox_is_transparent(b)) {
            top = ty;
            break;
        }
    }
    int depth = ((int)__cplus_inline_sub_i64((int64_t)(top ), (int64_t)( y), 32, 1));
    float light = 1.0f;
    if (depth > 0) {
        light = 1.0f - (float)depth * 0.09f;
        if (light < 0.35f) {
            light = 0.35f;
        }
    }
    return ((int)__cplus_inline_f2i_i64((double)((light * 255.0f)), 32, 1));
}

static int vox_face_ao(VoxWorld *w, int x, int y, int z, int f, int corner) {
    int ax = ((int)__cplus_inline_add_i64((int64_t)(x ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][0]), 32, 1));
    int ay = ((int)__cplus_inline_add_i64((int64_t)(y ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][1]), 32, 1));
    int az = ((int)__cplus_inline_add_i64((int64_t)(z ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][2]), 32, 1));
    int su = VOX_SU[__cplus_bounds_check((size_t)(corner), 4, "VOX_SU")];
    int sv = VOX_SV[__cplus_bounds_check((size_t)(corner), 4, "VOX_SV")];
    int s1 = vox_world_get(w,
        ((int)__cplus_inline_add_i64((int64_t)(ax ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(su ), (int64_t)( VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][0]), 32, 1))), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(ay ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(su ), (int64_t)( VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][1]), 32, 1))), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(az ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(su ), (int64_t)( VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][2]), 32, 1))), 32, 1)));
    int s2 = vox_world_get(w,
        ((int)__cplus_inline_add_i64((int64_t)(ax ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(sv ), (int64_t)( VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][0]), 32, 1))), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(ay ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(sv ), (int64_t)( VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][1]), 32, 1))), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(az ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(sv ), (int64_t)( VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][2]), 32, 1))), 32, 1)));
    int cr = vox_world_get(w,
        ((int)__cplus_inline_add_i64((int64_t)(((int)__cplus_inline_add_i64((int64_t)(ax ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(su ), (int64_t)( VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][0]), 32, 1))), 32, 1)) ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(sv ), (int64_t)( VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][0]), 32, 1))), 32, 1)),
        ((int)__cplus_inline_add_i64((int64_t)(((int)__cplus_inline_add_i64((int64_t)(ay ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(su ), (int64_t)( VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][1]), 32, 1))), 32, 1)) ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(sv ), (int64_t)( VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][1]), 32, 1))), 32, 1)),
        ((int)__cplus_inline_add_i64((int64_t)(((int)__cplus_inline_add_i64((int64_t)(az ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(su ), (int64_t)( VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][2]), 32, 1))), 32, 1)) ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(sv ), (int64_t)( VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][2]), 32, 1))), 32, 1)));
    int b1 = (s1 != VOX_AIR && !vox_is_transparent(s1)) ? 1 : 0;
    int b2 = (s2 != VOX_AIR && !vox_is_transparent(s2)) ? 1 : 0;
    int b3 = (cr != VOX_AIR && !vox_is_transparent(cr)) ? 1 : 0;
    int value = (b1 && b2) ? 3 : (((int)__cplus_inline_add_i64((int64_t)(((int)__cplus_inline_add_i64((int64_t)(b1 ), (int64_t)( b2), 32, 1)) ), (int64_t)( b3), 32, 1)));
    return ((int)__cplus_inline_sub_i64((int64_t)(255 ), (int64_t)( ((int)__cplus_inline_mul_i64((int64_t)(value ), (int64_t)( 64), 32, 1))), 32, 1));
}

/* Emission is a macro so the checked allocator extent is visible at each
 * call site: no helper takes an unbounded pointer parameter. */
#define VOX_EMIT(v, n, c, idx, vx, vy, vz, nx, ny, nz, cr, cg, cb) do {       \
    int vo_o = (idx);                                                         \
    (v)[vo_o * 3 + 0] = (vx);                                                 \
    (v)[vo_o * 3 + 1] = (vy);                                                 \
    (v)[vo_o * 3 + 2] = (vz);                                                 \
    (n)[vo_o * 3 + 0] = (nx);                                                 \
    (n)[vo_o * 3 + 1] = (ny);                                                 \
    (n)[vo_o * 3 + 2] = (nz);                                                 \
    int vo_r = (int)((cr) * 255.0f);                                          \
    int vo_g = (int)((cg) * 255.0f);                                          \
    int vo_b = (int)((cb) * 255.0f);                                          \
    if (vo_r < 0) vo_r = 0;                                                   \
    if (vo_r > 255) vo_r = 255;                                               \
    if (vo_g < 0) vo_g = 0;                                                   \
    if (vo_g > 255) vo_g = 255;                                               \
    if (vo_b < 0) vo_b = 0;                                                   \
    if (vo_b > 255) vo_b = 255;                                               \
    (c)[vo_o * 4 + 0] = (unsigned char)vo_r;                                  \
    (c)[vo_o * 4 + 1] = (unsigned char)vo_g;                                  \
    (c)[vo_o * 4 + 2] = (unsigned char)vo_b;                                  \
    (c)[vo_o * 4 + 3] = 255;                                                  \
    (idx) = vo_o + 1;                                                         \
} while (0)

static void vox_build_mesh(VoxWorld *w, VoxChunk *c) {
    int faces = 0;
    int solid = 0;
    for (int y = 0; y < VOX_HEIGHT; CPLUS_INC(add, y, int, 32, 1, 1, 1)) {
        for (int lz = 0; lz < VOX_CHUNK; CPLUS_INC(add, lz, int, 32, 1, 1, 1)) {
            for (int lx = 0; lx < VOX_CHUNK; CPLUS_INC(add, lx, int, 32, 1, 1, 1)) {
                int b = (int)CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][((int)__cplus_inline_add_i64((int64_t)(lz * VOX_CHUNK ), (int64_t)( lx), 32, 1))];
                if (b == VOX_AIR) {
                    continue;
                }
                CPLUS_INC(add, solid, int, 32, 1, 1, 1);
                if (vox_is_plant(b)) {
                    CPLUS_CMPD_BIN(add, faces , int,  4, 32, 1);
                    continue;
                }
                int x = ((int)__cplus_inline_add_i64((int64_t)(CPLUS_NONNULL(c)->p * VOX_CHUNK ), (int64_t)( lx), 32, 1));
                int z = ((int)__cplus_inline_add_i64((int64_t)(CPLUS_NONNULL(c)->q * VOX_CHUNK ), (int64_t)( lz), 32, 1));
                for (int f = 0; f < 6; CPLUS_INC(add, f, int, 32, 1, 1, 1)) {
                    int nb = vox_world_get(w,
                        ((int)__cplus_inline_add_i64((int64_t)(x ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][0]), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(y ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][1]), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(z ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][2]), 32, 1)));
                    if (!vox_is_transparent(nb)) {
                        continue;
                    }
                    if (f == 3 && y == 0) {
                        continue;
                    }
                    CPLUS_INC(add, faces, int, 32, 1, 1, 1);
                }
            }
        }
    }
    CPLUS_NONNULL(c)->face_count = faces;
    CPLUS_NONNULL(c)->dirty = 0;

    int capacity = solid * 36;
    if (capacity <= 0) {
        return;
    }
    if (!CPLUS_NONNULL(c)->mesh_ready) {
        CPLUS_NONNULL(c)->mv = (float *)cplus_alloc_array((size_t)capacity * 3u, sizeof(float));
        CPLUS_NONNULL(c)->mn = (float *)cplus_alloc_array((size_t)capacity * 3u, sizeof(float));
        CPLUS_NONNULL(c)->mc = (unsigned char *)cplus_alloc_array((size_t)capacity * 4u, (size_t)1);
        CPLUS_NONNULL(c)->max_vertices = capacity;
    }

    int vi = 0;
    ScratchStack scratch = ScratchStack_ctor(256);
    for (int y = 0; y < VOX_HEIGHT; CPLUS_INC(add, y, int, 32, 1, 1, 1)) {
        for (int lz = 0; lz < VOX_CHUNK; CPLUS_INC(add, lz, int, 32, 1, 1, 1)) {
            for (int lx = 0; lx < VOX_CHUNK; CPLUS_INC(add, lx, int, 32, 1, 1, 1)) {
                int b = (int)CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][((int)__cplus_inline_add_i64((int64_t)(lz * VOX_CHUNK ), (int64_t)( lx), 32, 1))];
                if (b == VOX_AIR) {
                    continue;
                }
                int x = ((int)__cplus_inline_add_i64((int64_t)(CPLUS_NONNULL(c)->p * VOX_CHUNK ), (int64_t)( lx), 32, 1));
                int z = ((int)__cplus_inline_add_i64((int64_t)(CPLUS_NONNULL(c)->q * VOX_CHUNK ), (int64_t)( lz), 32, 1));
                float br = 0.0f;
                float bg = 0.0f;
                float bb = 0.0f;
                vox_block_color(b, &br, &bg, &bb);
                int light = vox_column_light(w, x, z, y);
                float lf = (float)light / 255.0f;

                if (vox_is_plant(b)) {
                    int pu[2][3] = {{1, 0, 0}, {0, 0, 1}};
                    int pv[2][3] = {{0, 1, 0}, {0, 1, 0}};
                    for (int plane = 0; plane < 2; CPLUS_INC(add, plane, int, 32, 1, 1, 1)) {
                        for (int winding = 0; winding < 2; CPLUS_INC(add, winding, int, 32, 1, 1, 1)) {
                            for (int t = 0; t < 6; CPLUS_INC(add, t, int, 32, 1, 1, 1)) {
                                int k = VOX_TRI[__cplus_bounds_check((size_t)(t), 6, "VOX_TRI")];
                                if (winding == 1 && k > 0) {
                                    k = ((int)__cplus_inline_sub_i64((int64_t)(3 ), (int64_t)( k), 32, 1));
                                }
                                float px = (float)x + 0.5f *
                                    ((float)VOX_SU[__cplus_bounds_check((size_t)(k), 4, "VOX_SU")] * (float)pu[__cplus_bounds_check((size_t)(plane), 2, "pu")][0] +
                                     (float)VOX_SV[__cplus_bounds_check((size_t)(k), 4, "VOX_SV")] * (float)pv[__cplus_bounds_check((size_t)(plane), 2, "pv")][0]);
                                float py = (float)y + 0.5f *
                                    ((float)VOX_SU[__cplus_bounds_check((size_t)(k), 4, "VOX_SU")] * (float)pu[__cplus_bounds_check((size_t)(plane), 2, "pu")][1] +
                                     (float)VOX_SV[__cplus_bounds_check((size_t)(k), 4, "VOX_SV")] * (float)pv[__cplus_bounds_check((size_t)(plane), 2, "pv")][1]);
                                float pz = (float)z + 0.5f *
                                    ((float)VOX_SU[__cplus_bounds_check((size_t)(k), 4, "VOX_SU")] * (float)pu[__cplus_bounds_check((size_t)(plane), 2, "pu")][2] +
                                     (float)VOX_SV[__cplus_bounds_check((size_t)(k), 4, "VOX_SV")] * (float)pv[__cplus_bounds_check((size_t)(plane), 2, "pv")][2]);
                                VOX_EMIT(CPLUS_NONNULL(c)->mv, CPLUS_NONNULL(c)->mn, CPLUS_NONNULL(c)->mc, vi, px, py, pz,
                                    0.0f, 1.0f, 0.0f,
                                    br * lf, bg * lf, bb * lf);
                            }
                        }
                    }
                    continue;
                }

                for (int f = 0; f < 6; CPLUS_INC(add, f, int, 32, 1, 1, 1)) {
                    int nb = vox_world_get(w,
                        ((int)__cplus_inline_add_i64((int64_t)(x ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][0]), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(y ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][1]), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(z ), (int64_t)( VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][2]), 32, 1)));
                    if (!vox_is_transparent(nb)) {
                        continue;
                    }
                    if (f == 3 && y == 0) {
                        continue;
                    }
                    size_t mark = ScratchStack_mark(&scratch);
                    unsigned char *ao = (unsigned char *)ScratchStack_take(&scratch, 8);
                    if (ao == (unsigned char *)0) {
                        continue;
                    }
                    for (int k = 0; k < 4; CPLUS_INC(add, k, int, 32, 1, 1, 1)) {
                        ao[k] = (unsigned char)((unsigned char)__cplus_inline_narrow_i64((uint64_t)(vox_face_ao(w, x, y, z, f, k)), 32, 1, 8, 0));
                    }
                    for (int t = 0; t < 6; CPLUS_INC(add, t, int, 32, 1, 1, 1)) {
                        int k = VOX_TRI[__cplus_bounds_check((size_t)(t), 6, "VOX_TRI")];
                        float px = (float)x + 0.5f *
                            ((float)VOX_SU[__cplus_bounds_check((size_t)(k), 4, "VOX_SU")] * (float)VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][0] +
                             (float)VOX_SV[__cplus_bounds_check((size_t)(k), 4, "VOX_SV")] * (float)VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][0]);
                        float py = (float)y + 0.5f *
                            ((float)VOX_SU[__cplus_bounds_check((size_t)(k), 4, "VOX_SU")] * (float)VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][1] +
                             (float)VOX_SV[__cplus_bounds_check((size_t)(k), 4, "VOX_SV")] * (float)VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][1]);
                        float pz = (float)z + 0.5f *
                            ((float)VOX_SU[__cplus_bounds_check((size_t)(k), 4, "VOX_SU")] * (float)VOX_FU[__cplus_bounds_check((size_t)(f), 6, "VOX_FU")][2] +
                             (float)VOX_SV[__cplus_bounds_check((size_t)(k), 4, "VOX_SV")] * (float)VOX_FV[__cplus_bounds_check((size_t)(f), 6, "VOX_FV")][2]);
                        float a = (float)CPLUS_NONNULL(ao)[k] / 255.0f;
                        VOX_EMIT(CPLUS_NONNULL(c)->mv, CPLUS_NONNULL(c)->mn, CPLUS_NONNULL(c)->mc, vi, px, py, pz,
                            (float)VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][0], (float)VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][1],
                            (float)VOX_FN[__cplus_bounds_check((size_t)(f), 6, "VOX_FN")][2],
                            br * lf * a, bg * lf * a, bb * lf * a);
                    }
                    ScratchStack_reset(&scratch, mark);
                }
            }
        }
    }

    if (CPLUS_NONNULL(c)->mesh_ready) {
        Mesh old = CPLUS_NONNULL(c)->mesh;
        old.vertices = (float *)0;
        old.normals = (float *)0;
        old.colors = (unsigned char *)0;
        old.texcoords = (float *)0;
        old.texcoords2 = (float *)0;
        old.tangents = (float *)0;
        old.indices = (unsigned short *)0;
        UnloadMesh(old);
    }
    Mesh mesh = {0};
    mesh.vertexCount = vi;
    mesh.triangleCount = ((int)__cplus_inline_div_i64((int64_t)(vi ), (int64_t)( 3), 32, 1));
    mesh.vertices = CPLUS_NONNULL(c)->mv;
    mesh.normals = CPLUS_NONNULL(c)->mn;
    mesh.colors = CPLUS_NONNULL(c)->mc;
    UploadMesh(&mesh, false);
    CPLUS_NONNULL(c)->mesh = mesh;
    CPLUS_NONNULL(c)->mesh_ready = 1;
ScratchStack_drop(&scratch); 
#line 494 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/examples/craft_cplus/voxel_world.cp"
}

void vox_world_remesh(VoxWorld *w) {
    for (int i = 0; i < CPLUS_NONNULL(w)->count; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        if (CPLUS_NONNULL(w)->chunks[i].dirty || !CPLUS_NONNULL(w)->chunks[i].mesh_ready) {
            vox_build_mesh(w, &CPLUS_NONNULL(w)->chunks[i]);
        }
    }
}

void vox_world_release(VoxWorld *w) {
    for (int i = 0; i < CPLUS_NONNULL(w)->count; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        VoxChunk *c = &CPLUS_NONNULL(w)->chunks[i];
        if (CPLUS_NONNULL(c)->mesh_ready) {
            Mesh m = CPLUS_NONNULL(c)->mesh;
            m.vertices = (float *)0;
            m.normals = (float *)0;
            m.colors = (unsigned char *)0;
            m.texcoords = (float *)0;
            m.texcoords2 = (float *)0;
            m.tangents = (float *)0;
            m.indices = (unsigned short *)0;
            UnloadMesh(m);
            CPLUS_NONNULL(c)->mesh_ready = 0;
        }
        float *v = CPLUS_NONNULL(c)->mv;
        float *n = CPLUS_NONNULL(c)->mn;
        unsigned char *col = CPLUS_NONNULL(c)->mc;
        unsigned char (*b)[VOX_AREA] = CPLUS_NONNULL(c)->blocks;
        CPLUS_NONNULL(c)->mv = (float *)0;
        CPLUS_NONNULL(c)->mn = (float *)0;
        CPLUS_NONNULL(c)->mc = (unsigned char *)0;
        CPLUS_NONNULL(c)->blocks = (unsigned char (*)[VOX_AREA])0;
        if (v != (float *)0) cplus_release(v);
        if (n != (float *)0) cplus_release(n);
        if (col != (unsigned char *)0) cplus_release(col);
        if (b != (unsigned char (*)[VOX_AREA])0) cplus_release(b);
    }
    CPLUS_NONNULL(w)->count = 0;
}

unsigned int vox_world_digest(VoxWorld *w) {
    unsigned int h = 2166136261u;
    for (int i = 0; i < CPLUS_NONNULL(w)->count; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        VoxChunk *c = &CPLUS_NONNULL(w)->chunks[i];
        for (int y = 0; y < VOX_HEIGHT; CPLUS_INC(add, y, int, 32, 1, 1, 1)) {
            for (int off = 0; off < VOX_AREA; CPLUS_INC(add, off, int, 32, 1, 1, 1)) {
                h = (h ^ (unsigned int)CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][off]) * 16777619u;
            }
        }
    }
    h = (h ^ (unsigned int)CPLUS_NONNULL(w)->count) * 16777619u;
    return h;
}

int vox_world_blocks(VoxWorld *w) {
    int total = 0;
    for (int i = 0; i < CPLUS_NONNULL(w)->count; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        VoxChunk *c = &CPLUS_NONNULL(w)->chunks[i];
        for (int y = 0; y < VOX_HEIGHT; CPLUS_INC(add, y, int, 32, 1, 1, 1)) {
            for (int off = 0; off < VOX_AREA; CPLUS_INC(add, off, int, 32, 1, 1, 1)) {
                if (CPLUS_NONNULL(c)->blocks[__cplus_bounds_check((size_t)(y), (size_t)(VOX_HEIGHT), "blocks")][off] != VOX_AIR) {
                    CPLUS_INC(add, total, int, 32, 1, 1, 1);
                }
            }
        }
    }
    return total;
}

int vox_world_faces(VoxWorld *w) {
    int total = 0;
    for (int i = 0; i < CPLUS_NONNULL(w)->count; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        CPLUS_CMPD_BIN(add, total , int,  CPLUS_NONNULL(w)->chunks[i].face_count, 32, 1);
    }
    return total;
}
