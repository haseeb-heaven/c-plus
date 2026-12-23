#if defined(CPLUS_AUTO_RUNTIME)
extern void cplus_set_auto_runtime(int);
static void __attribute__((constructor)) __cplus_auto_runtime_init(void) {
  cplus_set_auto_runtime(1);
}
#endif
extern void cplus_check_nonnull(const void *, const char *, int, const char *);
#if defined(__GNUC__) || defined(__clang__)
#define CPLUS_NONNULL(P) ({ __typeof__(1 ? (P) : (P)) __cplus_nn_p = (P); \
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
#ifndef CPLUS_EXCEPTION_DEFINED
#define CPLUS_EXCEPTION_DEFINED
#include <setjmp.h>
#include <stdint.h>
typedef struct Exception { int code; const char *message; const char *file; int line; } Exception;
typedef struct CPlusExceptionFrame { jmp_buf env; struct CPlusExceptionFrame *prev; Exception exc; uint64_t generation; } CPlusExceptionFrame;
#endif
extern void cplus_exception_enter(CPlusExceptionFrame *);
extern void cplus_exception_pop(void);
extern void cplus_exception_raise(int, const char *, const char *, int);
#if defined(__GNUC__) || defined(__clang__)
#  define CPLUS_EXC_TLS __thread
#else
#  define CPLUS_EXC_TLS
#endif
static CPLUS_EXC_TLS Exception cplus_rethrow_exc = {1, 0, 0, 0};
typedef struct CPlusExcGuard { CPlusExceptionFrame base; volatile int active; } CPlusExcGuard;
static void cplus_exc_guard_cleanup(CPlusExcGuard *g) {
  if (CPLUS_NONNULL(g)->active) { CPLUS_NONNULL(g)->active = 0; cplus_exception_pop(); }
}
#if defined(__GNUC__) || defined(__clang__)
#  define CPLUS_EXC_FRAME(N) CPlusExcGuard N __attribute__((cleanup(cplus_exc_guard_cleanup)))
#else
#  define CPLUS_EXC_FRAME(N) CPlusExcGuard N
#endif
typedef struct CPlusRethrowGuard { Exception saved; } CPlusRethrowGuard;
static void cplus_rethrow_guard_cleanup(CPlusRethrowGuard *g) {
  cplus_rethrow_exc = CPLUS_NONNULL(g)->saved;
}
#if defined(__GNUC__) || defined(__clang__)
#  define CPLUS_RETHROW_GUARD(N) CPlusRethrowGuard N __attribute__((cleanup(cplus_rethrow_guard_cleanup)))
#else
#  define CPLUS_RETHROW_GUARD(N) CPlusRethrowGuard N
#endif
#line 1 "/Users/haseeb-mir/.capy/worktrees/jam_01MAHDDHE77SD06Q5B55XG34Z0/c-plus/tests/compiler/auto_runtime/fixtures/with_handler.cp"
// Auto-runtime probe: the same runtime division-by-zero inside a try frame.
// With --auto-runtime the diagnostic is still printed, the catch handler runs
// and execution continues after the try with the exact stdout asserted below.
#include "cplus/cplus.h"

static volatile int divisor = 0;

static int divide(int a, int b) { return ((int)__cplus_inline_div_i64((int64_t)(a ), (int64_t)( b), 32, 1)); }

int main(void) {
  println("start");
  { CPLUS_EXC_FRAME(__cplus_exc_0); __cplus_exc_0.active = 1; if (setjmp(__cplus_exc_0.base.env) == 0) { cplus_exception_enter(&__cplus_exc_0.base); 
    int result = divide(10, divisor);
    println("in try", result);
   __cplus_exc_0.active = 0; cplus_exception_pop(); } else { __cplus_exc_0.active = 0; CPLUS_RETHROW_GUARD(__cplus_exc_0_rethrow); __cplus_exc_0_rethrow.saved = cplus_rethrow_exc; cplus_rethrow_exc = __cplus_exc_0.base.exc;  Exception ex = __cplus_exc_0.base.exc; 
    println("caught", ex.code);
   } }
  println("after try");
  return 0;
}
