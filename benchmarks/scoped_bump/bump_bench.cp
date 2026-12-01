/* scoped-memory-style fast-path benchmark: VM data-stack bump allocation vs checked heap.
 * Measures append throughput and one-store scope release. Deterministic output
 * (timings reported in buckets to avoid flaky exact numbers). */
#include <stdio.h>
#include <time.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/alloc_iface.hp"
#include "stdlib/datastack.hp"

static long long ns_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

int main(void) {
    error e = error();
    stdlib_set_error_callback((stdlib_error_callback)0);
    enum { N = 200000, ROUNDS = 3 };
    long long bump_best = -1, scope_best = -1, heap_best = -1;
    int round;
    size_t i;

    /* scoped-memory-style: bump on the thread data stack inside a scratch scope. */
    stdlib_datastack *ds = stdlib_thread_datastack(&e);
    if (ds == (stdlib_datastack *)0) { println("BENCH FATAL datastack"); return 1; }

    /* Best-of-ROUNDS per arm: a single timing sample is dominated by
     * scheduler/page-fault noise on a loaded host, which would make the
     * deterministic bump-vs-heap claim flaky rather than wrong. */
    for (round = 0; round < ROUNDS; ++round) {
        long long t0 = ns_now(), t1 = 0, t2 = 0, t3 = 0, b, s, h;
        {
            stdlib_scratch_scope sc = stdlib_scratch_scope(ds);
            for (i = 0; i < N; ++i) {
                unsigned char *p = (unsigned char *)stdlib_datastack_alloc(ds, 32, 16, &e);
                if (p == (unsigned char *)0) { println("BENCH FATAL bump"); return 1; }
                p[0] = (unsigned char)(i & 255u);
            }
            t1 = ns_now();
            unsigned char *saved = ds->top;   /* scope exit will restore top */
            (void)saved;
        } /* one-store release; t2 marks the reclaimed stack */
        t2 = ns_now();

        /* Checked heap baseline (same element size and count). */
        for (i = 0; i < N; ++i) {
            void *p = stdlib_alloc(32);
            if (p == (void *)0) { println("BENCH FATAL heap"); return 1; }
            ((unsigned char *)p)[0] = (unsigned char)(i & 255u);
            stdlib_release(p);
        }
        t3 = ns_now();

        b = t1 - t0;
        s = t2 - t1;
        h = t3 - t2;
        if (bump_best < 0 || b < bump_best) bump_best = b;
        if (scope_best < 0 || s < scope_best) scope_best = s;
        if (heap_best < 0 || h < heap_best) heap_best = h;
    }

    /* Bucketed verdicts stay the deterministic gate; exact per-op timings
     * are printed as measured evidence for the proof document (host-specific). */
    println("BENCH bump_ms_bucket", (bump_best < 50000000LL) ? "fast" : "slow");
    println("BENCH release_ms_bucket", (scope_best < 1000000LL) ? "one_store" : "slow");
    println("BENCH heap_ms_bucket", (heap_best < 50000000LL) ? "fast" : "slow");
    println("BENCH ratio_ge_2", (heap_best > bump_best * 2) ? "yes" : "no");
    println("BENCH bump_ns_per_op", (unsigned long long)(bump_best / (long long)N));
    println("BENCH heap_ns_per_op", (unsigned long long)(heap_best / (long long)N));
    println("BENCH scope_release_ns", (unsigned long long)scope_best);
    println("BENCH_OK");
    return 0;
}
