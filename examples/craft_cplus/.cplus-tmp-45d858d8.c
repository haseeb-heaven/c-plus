#if defined(CPLUS_AUTO_RUNTIME)
extern void cplus_set_auto_runtime(int);
static void __attribute__((constructor)) __cplus_auto_runtime_init(void) {
  cplus_set_auto_runtime(1);
}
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
#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/examples/craft_cplus/voxel_noise.cp"
/* Deterministic value noise used by the voxel terrain generator.
 * No global PRNG state: results depend only on the integer lattice, so proof
 * runs are bit-for-bit reproducible without seeding time(). */
#include "/var/folders/q0/rj0k1xgn28x14thfz4gnbm5c0000gn/T/cplus-hp-d506bb..h"

static unsigned int vox_hash_mix(unsigned int v) {
    v ^= ((unsigned int)__cplus_inline_shr_i64((int64_t)(v ), (int64_t)( 16), 32, 0));
    v *= 0x7feb352du;
    v ^= ((unsigned int)__cplus_inline_shr_i64((int64_t)(v ), (int64_t)( 15), 32, 0));
    v *= 0x846ca68bu;
    v ^= ((unsigned int)__cplus_inline_shr_i64((int64_t)(v ), (int64_t)( 16), 32, 0));
    return v;
}

static unsigned int vox_hash3(int x, int y, int z) {
    unsigned int h = (unsigned int)x * 0x27d4eb2du;
    h ^= (unsigned int)y * 0x165667b1u;
    h ^= (unsigned int)z * 0x9e3779b1u;
    return vox_hash_mix(h);
}

static float vox_unit(unsigned int h) {
    return (float)(h & 0xffffu) / 32767.5f - 1.0f;
}

static float vox_smooth(float t) {
    return t * t * (3.0f - 2.0f * t);
}

static float vox_value2(float x, float z) {
    int xi = ((int)__cplus_inline_f2i_i64((double)(floorf(x)), 32, 1));
    int zi = ((int)__cplus_inline_f2i_i64((double)(floorf(z)), 32, 1));
    float tx = vox_smooth(x - (float)xi);
    float tz = vox_smooth(z - (float)zi);
    float a = vox_unit(vox_hash3(xi, 0, zi));
    float b = vox_unit(vox_hash3(((int)__cplus_inline_add_i64((int64_t)(xi ), (int64_t)( 1), 32, 1)), 0, zi));
    float c = vox_unit(vox_hash3(xi, 0, ((int)__cplus_inline_add_i64((int64_t)(zi ), (int64_t)( 1), 32, 1))));
    float d = vox_unit(vox_hash3(((int)__cplus_inline_add_i64((int64_t)(xi ), (int64_t)( 1), 32, 1)), 0, ((int)__cplus_inline_add_i64((int64_t)(zi ), (int64_t)( 1), 32, 1))));
    float top = a + (b - a) * tx;
    float bottom = c + (d - c) * tx;
    return top + (bottom - top) * tz;
}

static float vox_value3(float x, float y, float z) {
    int xi = ((int)__cplus_inline_f2i_i64((double)(floorf(x)), 32, 1));
    int yi = ((int)__cplus_inline_f2i_i64((double)(floorf(y)), 32, 1));
    int zi = ((int)__cplus_inline_f2i_i64((double)(floorf(z)), 32, 1));
    float tx = vox_smooth(x - (float)xi);
    float ty = vox_smooth(y - (float)yi);
    float tz = vox_smooth(z - (float)zi);
    float c000 = vox_unit(vox_hash3(xi, yi, zi));
    float c100 = vox_unit(vox_hash3(((int)__cplus_inline_add_i64((int64_t)(xi ), (int64_t)( 1), 32, 1)), yi, zi));
    float c010 = vox_unit(vox_hash3(xi, ((int)__cplus_inline_add_i64((int64_t)(yi ), (int64_t)( 1), 32, 1)), zi));
    float c110 = vox_unit(vox_hash3(((int)__cplus_inline_add_i64((int64_t)(xi ), (int64_t)( 1), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(yi ), (int64_t)( 1), 32, 1)), zi));
    float c001 = vox_unit(vox_hash3(xi, yi, ((int)__cplus_inline_add_i64((int64_t)(zi ), (int64_t)( 1), 32, 1))));
    float c101 = vox_unit(vox_hash3(((int)__cplus_inline_add_i64((int64_t)(xi ), (int64_t)( 1), 32, 1)), yi, ((int)__cplus_inline_add_i64((int64_t)(zi ), (int64_t)( 1), 32, 1))));
    float c011 = vox_unit(vox_hash3(xi, ((int)__cplus_inline_add_i64((int64_t)(yi ), (int64_t)( 1), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(zi ), (int64_t)( 1), 32, 1))));
    float c111 = vox_unit(vox_hash3(((int)__cplus_inline_add_i64((int64_t)(xi ), (int64_t)( 1), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(yi ), (int64_t)( 1), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(zi ), (int64_t)( 1), 32, 1))));
    float x00 = c000 + (c100 - c000) * tx;
    float x10 = c010 + (c110 - c010) * tx;
    float x01 = c001 + (c101 - c001) * tx;
    float x11 = c011 + (c111 - c011) * tx;
    float y0 = x00 + (x10 - x00) * ty;
    float y1 = x01 + (x11 - x01) * ty;
    return y0 + (y1 - y0) * tz;
}

float vox_noise2(float x, float z, int octaves, float persistence, float scale) {
    if (octaves <= 0) {
        return 0.0f;
    }
    float total = 0.0f;
    float amplitude = 1.0f;
    float frequency = scale;
    float maximum = 0.0f;
    for (int i = 0; i < octaves; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        total += vox_value2(x * frequency, z * frequency) * amplitude;
        maximum += amplitude;
        amplitude *= persistence;
        frequency *= 2.0f;
    }
    if (maximum <= 0.0f) {
        return 0.0f;
    }
    return total / maximum;
}

float vox_noise3(float x, float y, float z, int octaves, float persistence,
                 float scale) {
    if (octaves <= 0) {
        return 0.0f;
    }
    float total = 0.0f;
    float amplitude = 1.0f;
    float frequency = scale;
    float maximum = 0.0f;
    for (int i = 0; i < octaves; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        total += vox_value3(x * frequency, y * frequency, z * frequency) * amplitude;
        maximum += amplitude;
        amplitude *= persistence;
        frequency *= 2.0f;
    }
    if (maximum <= 0.0f) {
        return 0.0f;
    }
    return total / maximum;
}
