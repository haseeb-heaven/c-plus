/*===-- test_retired_reuse_alloc.c - #239 managed alloc reuse ---------------===
 *
 * Regression for the deep-suite failure
 *   "allocation registration: allocator returned a live or retired address"
 * (104): cplus_alloc() used to consult cplus_retired_address_stale() and abort
 * when malloc handed back an address the side table had just retired.  On a
 * platform without a usable-size probe that check rejected every reuse.
 *
 * A one-slot malloc/free stub makes the reuse deterministic: the managed
 * allocation immediately after cplus_release() of a 64-byte block returns the
 * exact retired address.  cplus_alloc() must accept it, issue a fresh
 * generation and leave it live.  Compiled together with the runtime through
 * its non-Apple preprocessor path (see run_runtime_tests.sh).
 *
 *===----------------------------------------------------------------------===*/

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Only the runtime's allocator calls are redirected; libc keeps the real
 * malloc/free so stdio and the pthread setup are unaffected. */
static union {
  void *align;
  long double wide;
  unsigned char bytes[64];
} reuse_storage;
static void *reuse_slot;
static int slot_busy;

static void *reuse_malloc(size_t n) {
  if (n == 64u && !slot_busy) {
    slot_busy = 1;
    return reuse_slot;
  }
  return malloc(n);
}

static void reuse_free(void *p) {
  if (p == reuse_slot) {
    slot_busy = 0;
    return;
  }
  free(p);
}

#define malloc reuse_malloc
#define free reuse_free
#include "runtime/cplus_runtime.c"

/* The stale-check probe must never be consulted on the accept path.  Returning
 * 0 for the retired address would otherwise make a probe conclude "dead". */
size_t malloc_usable_size(void *p) {
  (void)p;
  return 0u;
}

static jmp_buf trap;
static cplus_exit_code got_code = (cplus_exit_code)0;

static void hook(cplus_exit_code code, const char *kind) {
  (void)kind;
  got_code = code;
  longjmp(trap, 1);
}

int main(void) {
  cplus_fatal_hook = hook;
  reuse_slot = reuse_storage.bytes;

  if (setjmp(trap) == 0) {
    /* First managed allocation registers the fresh block. */
    void *a = cplus_alloc(64);
    if (a != reuse_slot) return 1;
    uint64_t gen_a = cplus_allocation_generation(a);
    if (gen_a == 0u) return 2;

    /* Release retires the address and returns the slot to malloc. */
    cplus_release(a);
    if (slot_busy) return 3;

    /* The next managed allocation reuses the exact retired address. */
    void *b = cplus_alloc(64);
    if (b != a) return 4;
    if (cplus_allocation_generation(b) <= gen_a) return 5;
    cplus_check_live(b);
    if (!slot_busy) return 6;
    cplus_free_registered(b, __FILE__, __LINE__);
    if (slot_busy) return 7;
    if (got_code != 0) return 8;
  } else {
    fprintf(stderr, "  FAIL cplus_alloc reused address: fatal %d\n",
            (int)got_code);
    return 9;
  }

  puts("retired_reuse_alloc: ok");
  return 0;
}
