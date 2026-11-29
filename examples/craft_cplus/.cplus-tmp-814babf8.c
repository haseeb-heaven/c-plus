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
#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/examples/craft_cplus/voxel_gameplay.cp"
/* First person movement, AABB collision, sight-ray block selection and
 * block place/break.  The integration constants match the classic game. */
#include "/var/folders/q0/rj0k1xgn28x14thfz4gnbm5c0000gn/T/cplus-hp-873399..h"

void vox_sight(float rx, float ry, float *vx, float *vy, float *vz) {
    float m = cosf(ry);
    *CPLUS_NONNULL(vx) = cosf(rx - VOX_PI / 2.0f) * m;
    *CPLUS_NONNULL(vy) = sinf(ry);
    *CPLUS_NONNULL(vz) = sinf(rx - VOX_PI / 2.0f) * m;
}

void vox_motion(int flying, int sz, int sx, float rx, float ry,
                float *vx, float *vy, float *vz) {
    *CPLUS_NONNULL(vx) = 0.0f;
    *CPLUS_NONNULL(vy) = 0.0f;
    *CPLUS_NONNULL(vz) = 0.0f;
    if (sz == 0 && sx == 0) {
        return;
    }
    float strafe = atan2f((float)sz, (float)sx);
    if (flying) {
        float m = cosf(ry);
        float y = sinf(ry);
        if (sx != 0) {
            if (sz == 0) {
                y = 0.0f;
            }
            m = 1.0f;
        }
        if (sz > 0) {
            y = -y;
        }
        *CPLUS_NONNULL(vx) = cosf(rx + strafe) * m;
        *CPLUS_NONNULL(vy) = y;
        *CPLUS_NONNULL(vz) = sinf(rx + strafe) * m;
    }
    else {
        *CPLUS_NONNULL(vx) = cosf(rx + strafe);
        *CPLUS_NONNULL(vy) = 0.0f;
        *CPLUS_NONNULL(vz) = sinf(rx + strafe);
    }
}

void vox_player_spawn(VoxPlayer *p, VoxWorld *w) {
    int x = 16;
    int z = 16;
    int top = 0;
    for (int y = VOX_HEIGHT - 1; y >= 0; CPLUS_INC(sub, y, int, 32, 1, 1, 1)) {
        int b = vox_world_get(w, x, y, z);
        if (vox_is_obstacle(b)) {
            top = y;
            break;
        }
    }
    CPLUS_NONNULL(p)->x = (float)x;
    CPLUS_NONNULL(p)->y = (float)(((int)__cplus_inline_add_i64((int64_t)(top ), (int64_t)( 2), 32, 1)));
    CPLUS_NONNULL(p)->z = (float)z;
    CPLUS_NONNULL(p)->rx = 0.0f;
    CPLUS_NONNULL(p)->ry = 0.0f;
    CPLUS_NONNULL(p)->vy = 0.0f;
    CPLUS_NONNULL(p)->flying = 0;
}

static int vox_collide(VoxWorld *w, int height, float *x, float *y, float *z) {
    int result = 0;
    int nx = ((int)__cplus_inline_f2i_i64((double)(roundf(*x)), 32, 1));
    int ny = ((int)__cplus_inline_f2i_i64((double)(roundf(*y)), 32, 1));
    int nz = ((int)__cplus_inline_f2i_i64((double)(roundf(*z)), 32, 1));
    float px = *CPLUS_NONNULL(x) - (float)nx;
    float py = *CPLUS_NONNULL(y) - (float)ny;
    float pz = *CPLUS_NONNULL(z) - (float)nz;
    float pad = 0.25f;
    for (int dy = 0; dy < height; CPLUS_INC(add, dy, int, 32, 1, 1, 1)) {
        if (px < -pad && vox_is_obstacle(vox_world_get(w, ((int)__cplus_inline_sub_i64((int64_t)(nx ), (int64_t)( 1), 32, 1)), ((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( dy), 32, 1)), nz))) {
            *CPLUS_NONNULL(x) = (float)nx - pad;
        }
        if (px > pad && vox_is_obstacle(vox_world_get(w, ((int)__cplus_inline_add_i64((int64_t)(nx ), (int64_t)( 1), 32, 1)), ((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( dy), 32, 1)), nz))) {
            *CPLUS_NONNULL(x) = (float)nx + pad;
        }
        if (py < -pad && vox_is_obstacle(vox_world_get(w, nx, ((int)__cplus_inline_sub_i64((int64_t)(((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( dy), 32, 1)) ), (int64_t)( 1), 32, 1)), nz))) {
            *CPLUS_NONNULL(y) = (float)ny - pad;
            result = 1;
        }
        if (py > pad && vox_is_obstacle(vox_world_get(w, nx, ((int)__cplus_inline_add_i64((int64_t)(((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( dy), 32, 1)) ), (int64_t)( 1), 32, 1)), nz))) {
            *CPLUS_NONNULL(y) = (float)ny + pad;
            result = 1;
        }
        if (pz < -pad && vox_is_obstacle(vox_world_get(w, nx, ((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( dy), 32, 1)), ((int)__cplus_inline_sub_i64((int64_t)(nz ), (int64_t)( 1), 32, 1))))) {
            *CPLUS_NONNULL(z) = (float)nz - pad;
        }
        if (pz > pad && vox_is_obstacle(vox_world_get(w, nx, ((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( dy), 32, 1)), ((int)__cplus_inline_add_i64((int64_t)(nz ), (int64_t)( 1), 32, 1))))) {
            *CPLUS_NONNULL(z) = (float)nz + pad;
        }
    }
    return result;
}

void vox_player_move(VoxPlayer *p, VoxWorld *w, float dt,
                     int sz, int sx, int jump) {
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    vox_motion(CPLUS_NONNULL(p)->flying, sz, sx, CPLUS_NONNULL(p)->rx, CPLUS_NONNULL(p)->ry, &vx, &vy, &vz);
    if (jump != 0) {
        if (CPLUS_NONNULL(p)->flying) {
            vy = 1.0f;
        }
        else if (CPLUS_NONNULL(p)->vy == 0.0f) {
            CPLUS_NONNULL(p)->vy = 8.0f;
        }
    }
    float speed = CPLUS_NONNULL(p)->flying ? 20.0f : 5.0f;
    float avy = CPLUS_NONNULL(p)->vy;
    if (avy < 0.0f) {
        avy = -avy;
    }
    float magnitude = sqrtf(vx * vx * speed * speed +
                            (vy * speed + avy * 2.0f) *
                            (vy * speed + avy * 2.0f) +
                            vz * vz * speed * speed);
    int estimate = ((int)__cplus_inline_f2i_i64((double)((magnitude * dt * 8.0f)), 32, 1));
    int step = estimate > 8 ? estimate : 8;
    if (step > 64) {
        step = 64;
    }
    float ut = dt / (float)step;
    vx = vx * ut * speed;
    vy = vy * ut * speed;
    vz = vz * ut * speed;

    float x = CPLUS_NONNULL(p)->x;
    float y = CPLUS_NONNULL(p)->y;
    float z = CPLUS_NONNULL(p)->z;
    float dy = CPLUS_NONNULL(p)->vy;
    for (int i = 0; i < step; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        if (CPLUS_NONNULL(p)->flying) {
            dy = 0.0f;
        }
        else {
            dy -= ut * 25.0f;
            if (dy < -250.0f) {
                dy = -250.0f;
            }
        }
        x += vx;
        y += vy + dy * ut;
        z += vz;
        if (vox_collide(w, 2, &x, &y, &z)) {
            dy = 0.0f;
        }
    }
    if (y < 0.0f) {
        int top = 0;
        int cx = ((int)__cplus_inline_f2i_i64((double)(roundf(x)), 32, 1));
        int cz = ((int)__cplus_inline_f2i_i64((double)(roundf(z)), 32, 1));
        for (int ty = VOX_HEIGHT - 1; ty >= 0; CPLUS_INC(sub, ty, int, 32, 1, 1, 1)) {
            if (vox_is_obstacle(vox_world_get(w, cx, ty, cz))) {
                top = ty;
                break;
            }
        }
        y = (float)(((int)__cplus_inline_add_i64((int64_t)(top ), (int64_t)( 2), 32, 1)));
    }
    CPLUS_NONNULL(p)->x = x;
    CPLUS_NONNULL(p)->y = y;
    CPLUS_NONNULL(p)->z = z;
    CPLUS_NONNULL(p)->vy = dy;
}

int vox_raycast(VoxWorld *w, float x, float y, float z, float rx, float ry,
                int previous, VoxBlockHit *out) {
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    vox_sight(rx, ry, &vx, &vy, &vz);
    int m = 32;
    int px = 0;
    int py = 0;
    int pz = 0;
    for (int i = 0; i < ((int)__cplus_inline_mul_i64((int64_t)(8 ), (int64_t)( m), 32, 1)); CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        int nx = ((int)__cplus_inline_f2i_i64((double)(roundf(x)), 32, 1));
        int ny = ((int)__cplus_inline_f2i_i64((double)(roundf(y)), 32, 1));
        int nz = ((int)__cplus_inline_f2i_i64((double)(roundf(z)), 32, 1));
        if (nx != px || ny != py || nz != pz) {
            int b = vox_world_get(w, nx, ny, nz);
            if (b > 0) {
                CPLUS_NONNULL(out)->x = previous ? px : nx;
                CPLUS_NONNULL(out)->y = previous ? py : ny;
                CPLUS_NONNULL(out)->z = previous ? pz : nz;
                CPLUS_NONNULL(out)->w = b;
                return b;
            }
            px = nx;
            py = ny;
            pz = nz;
        }
        x += vx / (float)m;
        y += vy / (float)m;
        z += vz / (float)m;
    }
    CPLUS_NONNULL(out)->x = 0;
    CPLUS_NONNULL(out)->y = 0;
    CPLUS_NONNULL(out)->z = 0;
    CPLUS_NONNULL(out)->w = 0;
    return 0;
}

int vox_player_intersects(VoxPlayer *p, int hx, int hy, int hz) {
    int nx = ((int)__cplus_inline_f2i_i64((double)(roundf(CPLUS_NONNULL(p)->x)), 32, 1));
    int ny = ((int)__cplus_inline_f2i_i64((double)(roundf(CPLUS_NONNULL(p)->y)), 32, 1));
    int nz = ((int)__cplus_inline_f2i_i64((double)(roundf(CPLUS_NONNULL(p)->z)), 32, 1));
    for (int i = 0; i < 2; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        if (nx == hx && ((int)__cplus_inline_sub_i64((int64_t)(ny ), (int64_t)( i), 32, 1)) == hy && nz == hz) {
            return 1;
        }
    }
    return 0;
}

void vox_break(VoxWorld *w, VoxPlayer *p) {
    VoxBlockHit hit = {0, 0, 0, 0};
    int b = vox_raycast(w, CPLUS_NONNULL(p)->x, CPLUS_NONNULL(p)->y, CPLUS_NONNULL(p)->z, CPLUS_NONNULL(p)->rx, CPLUS_NONNULL(p)->ry, 0, &hit);
    if (hit.y > 0 && hit.y < VOX_HEIGHT && vox_is_destructable(b)) {
        vox_world_set(w, hit.x, hit.y, hit.z, VOX_AIR);
        CPLUS_INC(add, CPLUS_NONNULL(p)->breaks, int, 32, 1, 1, 1);
        if (vox_is_plant(vox_world_get(w, hit.x, ((int)__cplus_inline_add_i64((int64_t)(hit.y ), (int64_t)( 1), 32, 1)), hit.z))) {
            vox_world_set(w, hit.x, ((int)__cplus_inline_add_i64((int64_t)(hit.y ), (int64_t)( 1), 32, 1)), hit.z, VOX_AIR);
        }
    }
}

void vox_place(VoxWorld *w, VoxPlayer *p) {
    VoxBlockHit hit = {0, 0, 0, 0};
    int b = vox_raycast(w, CPLUS_NONNULL(p)->x, CPLUS_NONNULL(p)->y, CPLUS_NONNULL(p)->z, CPLUS_NONNULL(p)->rx, CPLUS_NONNULL(p)->ry, 1, &hit);
    if (hit.y > 0 && hit.y < VOX_HEIGHT && vox_is_obstacle(b)) {
        if (!vox_player_intersects(p, hit.x, hit.y, hit.z)) {
            vox_world_set(w, hit.x, hit.y, hit.z, CPLUS_NONNULL(p)->selected);
            CPLUS_INC(add, CPLUS_NONNULL(p)->places, int, 32, 1, 1, 1);
        }
    }
}

unsigned int vox_player_digest(VoxPlayer *p) {
    unsigned int h = 2166136261u;
    int vals[6];
    vals[0] = ((int)__cplus_inline_f2i_i64((double)((CPLUS_NONNULL(p)->x * 16.0f)), 32, 1));
    vals[1] = ((int)__cplus_inline_f2i_i64((double)((CPLUS_NONNULL(p)->y * 16.0f)), 32, 1));
    vals[2] = ((int)__cplus_inline_f2i_i64((double)((CPLUS_NONNULL(p)->z * 16.0f)), 32, 1));
    vals[3] = ((int)__cplus_inline_f2i_i64((double)((CPLUS_NONNULL(p)->rx * 1024.0f)), 32, 1));
    vals[4] = ((int)__cplus_inline_f2i_i64((double)((CPLUS_NONNULL(p)->ry * 1024.0f)), 32, 1));
    vals[5] = CPLUS_NONNULL(p)->selected;
    for (int i = 0; i < 6; CPLUS_INC(add, i, int, 32, 1, 1, 1)) {
        h = (h ^ (unsigned int)vals[__cplus_bounds_check((size_t)(i), 6, "vals")]) * 16777619u;
    }
    h = (h ^ (unsigned int)CPLUS_NONNULL(p)->breaks) * 16777619u;
    h = (h ^ (unsigned int)CPLUS_NONNULL(p)->places) * 16777619u;
    return h;
}
