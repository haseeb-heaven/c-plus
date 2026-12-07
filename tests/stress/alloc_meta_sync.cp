/* Allocator metadata synchronization under concurrency (P1.5).
 *
 * cplus_alloc/cplus_release/cplus_realloc keep live-size and generation
 * metadata in a side table guarded by one metadata lock.  This test hammers
 * that metadata from several threads doing interleaved allocate / realloc /
 * release on their OWN pointers, then checks the invariants that a torn or
 * unsynchronised update would violate:
 *
 *   - every live allocation reports a byte count equal to the last size the
 *     allocator was told for it (no half-updated size records);
 *   - after all threads release everything, cplus_alloc_count() and
 *     cplus_alloc_bytes() return to their pre-test baseline;
 *   - a per-thread realloc chain never loses data (generation bookkeeping is
 *     consistent with the running checksum).
 *
 * Run under ThreadSanitizer this also reports any data race on the metadata.
 * It requires no wall-clock assertions: threads are joined, and only
 * deterministic accounting is checked.
 */
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "cplus/cplus.h"

#define MM_THREADS 8
#define MM_ITER 4000

#include <stdatomic.h>
static _Atomic int mm_meta_fail = 0;

/* Keep data alive across realloc so a lost/garbled block is observable. */
static int mm_thread_body(unsigned tid, unsigned long long *sum_out) {
    unsigned long long sum = 0x1234567890abcdefULL ^ (unsigned long long)tid;
    unsigned char * CPLUS_NULLABLE p = (unsigned char * CPLUS_NULLABLE)0;
    size_t size = 0;
    for (int i = 0; i < MM_ITER; ++i) {
        size_t want = 16u + (size_t)((i * 7 + (int)tid) % 200);
        if (p == (unsigned char *)0) {
            p = (unsigned char *)cplus_alloc(want);
            if (p == (unsigned char *)0)
                return 1;
            memset(p, (int)(unsigned char)(tid + 1u), want);
            size = want;
        } else {
            unsigned char *np = (unsigned char *)cplus_realloc(p, want);
            if (np == (unsigned char *)0)
                return 2;
            /* Realloc must preserve contents up to min(old,new). */
            size_t keep = size < want ? size : want;
            for (size_t b = 0; b < keep; ++b) {
                if (np[b] != (unsigned char)(tid + 1u)) {
                    atomic_store(&mm_meta_fail, 1);
                    return 3;
                }
            }
            if (want > keep)
                memset(np + keep, (int)(unsigned char)(tid + 1u), want - keep);
            p = np;
            size = want;
        }
        /* The metadata side table must agree with the size we asked for. */
        size_t recorded = cplus_alloc_bytes(p);
        if (recorded != size) {
            atomic_store(&mm_meta_fail, 1);
            return 4;
        }
        sum = (sum ^ (unsigned long long)recorded) * 0x100000001b3ULL;
        if ((i % 97) == 0) {
            cplus_release(p);
            p = (unsigned char * CPLUS_NULLABLE)0;
            size = 0;
        }
    }
    if (p != (unsigned char *)0)
        cplus_release(p);
    *sum_out = sum;
    return 0;
}

struct mm_arg {
    unsigned tid;
    unsigned long long sum;
    int rc;
};

static void * CPLUS_NULLABLE mm_entry(void *arg) {
    struct mm_arg *a = (struct mm_arg *)arg;
    a->rc = mm_thread_body(a->tid, &a->sum);
    return NULL;
}

int main(void) {
    /* Warm the runtime so the baseline reflects steady-state metadata. */
    void * CPLUS_NULLABLE warm = cplus_alloc(64);
    if (warm == (void *)0) {
        printf("MM_META_SYNC INIT_FAIL\n");
        return 1;
    }
    cplus_release(warm);

    size_t base_cap = 0, base_live = 0, base_tomb = 0;
    cplus_live_table_stats(&base_cap, &base_live, &base_tomb);

    pthread_t th[MM_THREADS];
    struct mm_arg args[MM_THREADS];
    int started[MM_THREADS];
    memset(args, 0, sizeof(args));
    memset(started, 0, sizeof(started));
    int start_ok = 1;
    for (unsigned t = 0; t < MM_THREADS; ++t) {
        args[t].tid = t;
        if (pthread_create(&th[t], (const pthread_attr_t *)0, mm_entry,
                           &args[t]) != 0) {
            start_ok = 0;
        } else {
            started[t] = 1;
        }
    }
    /* Join only threads that were actually created; an uninitialised
     * pthread_t must never be passed to pthread_join. */
    for (unsigned t = 0; t < MM_THREADS; ++t)
        if (started[t])
            pthread_join(th[t], (void **)0);

    int all_ok = start_ok && (atomic_load(&mm_meta_fail) == 0);
    /* Every clean thread folds the SAME deterministic sequence of requested
     * sizes into its checksum, so each thread's sum must equal a value that
     * depends only on its id.  A torn size record (metadata race) would make
     * cplus_alloc_bytes() disagree with `want`, which either fails the thread
     * or diverges this sum -- so compare against the recomputed expectation. */
    for (unsigned t = 0; t < MM_THREADS; ++t) {
        unsigned long long expect =
            0x1234567890abcdefULL ^ (unsigned long long)t;
        for (int i = 0; i < MM_ITER; ++i) {
            size_t want = 16u + (size_t)((i * 7 + (int)t) % 200);
            expect = (expect ^ (unsigned long long)want) * 0x100000001b3ULL;
        }
        if (started[t] && (args[t].rc != 0 || args[t].sum != expect))
            all_ok = 0;
    }

    size_t end_cap = 0, end_live = 0, end_tomb = 0;
    cplus_live_table_stats(&end_cap, &end_live, &end_tomb);
    int leaked = (end_live != base_live);

    printf("MM_META_SYNC start_ok=%d consistent=%d leaked=%d live=%zu->%zu "
           "cap=%zu->%zu\n",
           start_ok, atomic_load(&mm_meta_fail) ? 0 : 1, leaked ? 1 : 0,
           base_live, end_live, base_cap, end_cap);
    if (!all_ok || leaked)
        return 1;
    return 0;
}
