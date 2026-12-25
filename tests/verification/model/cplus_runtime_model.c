/* Verification model of the C+ runtime entry points that `c+ --emit-c`
 * leaves as `extern` declarations in lowered programs.
 *
 * Contract of this file: for every modelled entry point, the model asserts
 * exactly the abort condition of the real implementation in
 * `runtime/cplus_runtime.c` and returns the value the real implementation
 * returns when it does not abort.  Nothing is stubbed out to make a proof
 * easier: a violated assertion here is a reachable C+ runtime abort.
 *
 * Fidelity notes, read before trusting a verdict:
 *   - `__cplus_bounds_check` returns its index when index < length and aborts
 *     otherwise (runtime/cplus_runtime.c:165).  Modelled as that assertion.
 *   - `cplus_check_nonnull` aborts on a NULL argument (line 336).
 *   - `cplus_check_bounds` aborts unless index < count (line 310), and
 *     `cplus_check_ptr_formation` aborts unless 0 <= index <= count
 *     (line 322); both are modelled as those assertions.
 *   - `cplus_check_index` aborts unless index < count (line 1498) and
 *     `cplus_resource_check_borrow` aborts on a NULL borrow (line 614); both
 *     are modelled as those assertions.
 *   - The checked arithmetic helpers compute the exact result and abort only
 *     when a *signed* result does not fit the source width (lines 378-611);
 *     the unsigned forms are defined to wrap and are modelled as wrapping.
 *     All of add/sub/mul/div/rem/shl/shr/narrow/f2i and the size_t helpers are
 *     modelled, including the division-by-zero, INT_MIN/-1, invalid-shift and
 *     narrowing abort conditions.
 *   - `cplus_register_allocation` / `cplus_realloc_registered` maintain a
 *     bookkeeping side table and return the pointer unchanged; the table is
 *     not modelled (issue #285 does not verify the registry itself), and
 *     `cplus_free_registered` is modelled as plain free(), so a registry-only
 *     double-free abort is outside this model.
 *   - Not modelled: `cplus_exception_enter` / `cplus_exception_pop` /
 *     `cplus_exception_raise` (exception lowering), `cplus_check_live` /
 *     `cplus_release` (the live-allocation side table), the logging, print
 *     and scan entry points, and the mutex/TLS/allocation wrappers.  A lowered
 *     program that references an unmodelled entry point is reported UNSUPPORTED
 *     by the backend adapter instead of being checked with an unconstrained
 *     function body.
 *
 * This model says nothing about whether C+'s checks are the right checks.  It
 * only makes the checks that lowered C actually performs visible to ESBMC.
 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

size_t __cplus_bounds_check(size_t index, size_t length, const char *name) {
  (void)name;
  assert(index < length);
  return index;
}

void cplus_check_nonnull(const void *ptr, const char *file, int line,
                         const char *expr) {
  (void)file;
  (void)line;
  (void)expr;
  assert(ptr != NULL);
}

void *cplus_register_allocation(void *p, size_t bytes, const char *file,
                                int line) {
  (void)bytes;
  (void)file;
  (void)line;
  return p;
}

void *cplus_realloc_registered(void *oldp, void *newp, size_t bytes,
                               const char *file, int line) {
  (void)oldp;
  (void)bytes;
  (void)file;
  (void)line;
  return newp;
}

void cplus_free_registered(void *p, const char *file, int line) {
  (void)file;
  (void)line;
  free(p);
}

size_t __cplus_checked_size_mul(size_t a, size_t b) {
  assert(b == 0 || a <= ((size_t)-1) / b);
  return a * b;
}

int64_t __cplus_checked_add_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  if (!isSigned || bits == 0 || bits > 64)
    return (int64_t)((uint64_t)a + (uint64_t)b);
  if (bits == 64) {
    int64_t r = (int64_t)((uint64_t)a + (uint64_t)b);
    assert(((a ^ r) & (b ^ r)) >= 0);
    return r;
  }
  {
    int64_t limit = (int64_t)(((uint64_t)1) << (bits - 1));
    assert(!((b > 0 && a > limit - 1 - b) || (b < 0 && a < -limit - b)));
    return a + b;
  }
}

int64_t __cplus_checked_sub_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  if (!isSigned || bits == 0 || bits > 64)
    return (int64_t)((uint64_t)a - (uint64_t)b);
  if (bits == 64) {
    int64_t r = (int64_t)((uint64_t)a - (uint64_t)b);
    assert(((a ^ b) & (a ^ r)) >= 0);
    return r;
  }
  {
    int64_t limit = (int64_t)(((uint64_t)1) << (bits - 1));
    assert(!((b < 0 && a > limit - 1 + b) || (b > 0 && a < -limit + b)));
    return a - b;
  }
}

static void cplus_model_assert_mul_fits(int64_t a, int64_t b,
                                         int64_t lo, int64_t hi) {
  if (a > 0) {
    if (b > 0)
      assert(a <= hi / b);
    else
      assert(b >= lo / a);
  } else {
    if (b > 0)
      assert(a >= lo / b);
    else
      assert(a >= hi / b);
  }
}

int64_t __cplus_checked_mul_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  if (!isSigned || bits == 0 || bits > 64)
    return (int64_t)((uint64_t)a * (uint64_t)b);
  if (a == 0 || b == 0)
    return 0;
  if (bits == 64) {
    assert(!(a == -1 && b == INT64_MIN));
    assert(!(b == -1 && a == INT64_MIN));
    cplus_model_assert_mul_fits(a, b, INT64_MIN, INT64_MAX);
    return a * b;
  }
  {
    int64_t limit = (int64_t)(((uint64_t)1) << (bits - 1));
    cplus_model_assert_mul_fits(a, b, -limit, limit - 1);
    return a * b;
  }
}

void cplus_check_bounds(const void *base, size_t count, size_t index,
                        const char *file, int line, const char *expr) {
  (void)base;
  (void)file;
  (void)line;
  (void)expr;
  assert(index < count);
}

void cplus_check_ptr_formation(const void *base, size_t count, int64_t index,
                               const char *file, int line, const char *expr) {
  (void)base;
  (void)file;
  (void)line;
  (void)expr;
  assert(index >= 0 && (uintmax_t)index <= (uintmax_t)count);
}

size_t __cplus_checked_size_add(size_t a, size_t b) {
  assert(a <= ((size_t)-1) - b);
  return a + b;
}

int64_t __cplus_checked_div_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  if (isSigned) {
    if (bits > 1 && bits <= 64) {
      int64_t min_value =
          bits == 64 ? INT64_MIN
                     : -(int64_t)(((uint64_t)1) << (bits - 1));
      assert(!(b == -1 && a == min_value));
    }
    assert(b != 0);
    return a / b;
  }
  {
    uint64_t ua = (uint64_t)a;
    uint64_t ub = (uint64_t)b;
    if (bits > 0 && bits < 64) {
      uint64_t mask = (((uint64_t)1) << bits) - 1;
      ua &= mask;
      ub &= mask;
    }
    assert(ub != 0);
    return (int64_t)(ua / ub);
  }
}

int64_t __cplus_checked_rem_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  if (isSigned) {
    if (bits > 1 && bits <= 64) {
      int64_t min_value =
          bits == 64 ? INT64_MIN
                     : -(int64_t)(((uint64_t)1) << (bits - 1));
      assert(!(b == -1 && a == min_value));
    }
    assert(b != 0);
    return a % b;
  }
  {
    uint64_t ua = (uint64_t)a;
    uint64_t ub = (uint64_t)b;
    if (bits > 0 && bits < 64) {
      uint64_t mask = (((uint64_t)1) << bits) - 1;
      ua &= mask;
      ub &= mask;
    }
    assert(ub != 0);
    return (int64_t)(ua % ub);
  }
}

static int64_t cplus_model_checked_shift(int64_t a, int64_t b, unsigned bits,
                                         unsigned isSigned, int left) {
  uint64_t ua = (uint64_t)a;
  uint64_t count = (uint64_t)b;
  if (bits == 0 || bits > 64) {
    if (count >= 64)
      return 0;
    return left ? (int64_t)(ua << count)
                : (isSigned ? (int64_t)(a >> (unsigned)count)
                            : (int64_t)(ua >> count));
  }
  assert(!(b < 0 || count >= bits));
  if (!isSigned && bits < 64)
    ua &= (((uint64_t)1) << bits) - 1;
  if (left && isSigned) {
    uint64_t max = bits == 64 ? (uint64_t)INT64_MAX
                              : ((((uint64_t)1) << (bits - 1)) - 1);
    assert(a >= 0);
    assert((uint64_t)a <= (max >> count));
  }
  return left ? (int64_t)(ua << count)
              : (isSigned ? (int64_t)(a >> (unsigned)count)
                          : (int64_t)(ua >> count));
}

int64_t __cplus_checked_shl_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  return cplus_model_checked_shift(a, b, bits, isSigned, 1);
}

int64_t __cplus_checked_shr_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  return cplus_model_checked_shift(a, b, bits, isSigned, 0);
}

int64_t __cplus_checked_narrow_i64(uint64_t value, unsigned sb, unsigned ss,
                                   unsigned db, unsigned ds) {
  uint64_t src_bits = value;
  int src_neg = 0;
  uint64_t mask, truncated, dst_bits;
  int dst_neg;
  if (ss && sb > 0) {
    if (sb >= 64) {
      src_bits = value;
      src_neg = (int)((value >> 63) & 1u);
    } else if ((value >> (sb - 1)) & 1u) {
      src_bits = value | (~((uint64_t)0) << sb);
      src_neg = 1;
    }
  }
  mask = db >= 64 ? ~((uint64_t)0) : ((((uint64_t)1) << db) - 1);
  truncated = value & mask;
  if (ds && db >= 64) {
    dst_bits = truncated;
    dst_neg = (int)((truncated >> 63) & 1u);
  } else if (ds && db > 0 && ((truncated >> (db - 1)) & 1u)) {
    dst_bits = truncated | (~((uint64_t)0) << db);
    dst_neg = 1;
  } else {
    dst_bits = truncated;
    dst_neg = 0;
  }
  assert(src_bits == dst_bits && src_neg == dst_neg);
  return (int64_t)dst_bits;
}

int64_t __cplus_checked_f2i_i64(double value, unsigned bits,
                                unsigned isSigned) {
  double lo, hi;
  if (bits == 0 || bits > 64) {
    bits = 64;
    isSigned = 1;
  }
  if (isSigned) {
    if (bits == 64) {
      lo = -9223372036854775808.0;
      hi = 9223372036854775808.0;
    } else {
      int i;
      double p = 1.0;
      for (i = 0; i < (int)bits - 1; ++i)
        p *= 2.0;
      lo = -p;
      hi = p;
    }
  } else {
    if (bits == 64) {
      lo = 0.0;
      hi = 18446744073709551616.0;
    } else {
      int i;
      double p = 1.0;
      for (i = 0; i < (int)bits; ++i)
        p *= 2.0;
      lo = 0.0;
      hi = p;
    }
  }
  assert(value == value && value >= lo && value < hi);
  if (!isSigned && bits == 64)
    return (int64_t)(uint64_t)value;
  return (int64_t)value;
}

size_t cplus_check_index(size_t index, size_t count, const char *file,
                         int line, const char *expr) {
  (void)file;
  (void)line;
  (void)expr;
  assert(index < count);
  return index;
}

void cplus_resource_check_borrow(const void *self, const char *file, int line,
                                 const char *expr) {
  (void)file;
  (void)line;
  (void)expr;
  assert(self != NULL);
}
