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
 *     otherwise (runtime/cplus_runtime.c:157).  Modelled as that assertion.
 *   - `cplus_check_nonnull` aborts on a NULL argument (line 328).
 *   - `cplus_check_bounds` aborts unless index < count (line 302), and
 *     `cplus_check_ptr_formation` aborts unless 0 <= index <= count
 *     (line 314); both are modelled as those assertions.
 *   - The checked arithmetic helpers compute the exact result and abort only
 *     when a *signed* result does not fit the source width (line 348); the
 *     unsigned forms are defined to wrap and are modelled as wrapping.
 *   - `cplus_register_allocation` / `cplus_realloc_registered` maintain a
 *     bookkeeping side table and return the pointer unchanged; the table is
 *     not modelled (issue #285 does not verify the registry itself).
 *   - Not modelled: `cplus_exception_raise`, the logging entry points, and the
 *     float-to-int conversions.  A lowered program that references an
 *     unmodelled entry point is reported UNSUPPORTED by run_esbmc.sh instead
 *     of being checked with an unconstrained function body.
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

int64_t __cplus_checked_mul_i64(int64_t a, int64_t b, unsigned bits,
                                unsigned isSigned) {
  if (!isSigned || bits == 0 || bits > 64)
    return (int64_t)((uint64_t)a * (uint64_t)b);
  if (a == 0 || b == 0)
    return 0;
  if (bits == 64) {
    int64_t r;
    assert(!(a == -1 && b == INT64_MIN));
    assert(!(b == -1 && a == INT64_MIN));
    r = a * b;
    assert(r / b == a);
    return r;
  }
  {
    int64_t limit = (int64_t)(((uint64_t)1) << (bits - 1));
    int64_t abs_a = a < 0 ? -a : a;
    int64_t abs_b = b < 0 ? -b : b;
    assert(abs_a <= (limit - 1) / abs_b);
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
