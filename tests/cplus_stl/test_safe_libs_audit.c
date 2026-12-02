/* Strict pure-C memory-safety and leak-accounting audit for stdlib/safe/. */
#define CPLUS_SAFE_NO_UNPREFIXED_MACROS
#include "stdlib/safe/safe_alloc.h"
#include "stdlib/safe/safe_memory.h"
#include "stdlib/safe/safe_string.h"
#include "stdlib/safe/safe_format.h"
#include "stdlib/safe/safe_io.h"
#include "stdlib/safe/safe_runtime.h"
#include <stdio.h>
#include <string.h>

static unsigned int lcg_next(unsigned int *s) {
    *s = (*s * 1664525u) + 1013904223u;
    return *s;
}

int main(void) {
    size_t base_bytes;
    size_t base_count;
    void *z;
    char *p;
    char *q;
    char small[8];
    FILE *fp;
    unsigned int seed = 0xA11D1701u;
    int i;

    cplus_runtime_set_violation_trap(0);
    base_bytes = cplus_safe_alloc_live_bytes();
    base_count = cplus_safe_alloc_live_count();

    /* 1. Zero-size (1-byte tracked block), overflow, and NULL free. */
    z = malloc_s(0u);
    if (!z) return 1;
    free_s(z);
    if (calloc_s((size_t)-1, 2u) != NULL) return 2;
    free_s(NULL);

    /* 2. Allocation-failure injection + baseline preservation. */
    cplus_safe_alloc_fail_after(0);
    if (malloc_s(64u) != NULL) return 3;
    cplus_safe_alloc_fail_reset();
    if (cplus_safe_alloc_live_bytes() != base_bytes ||
        cplus_safe_alloc_live_count() != base_count)
        return 4;

    /* 3. Checked alloc, realloc, memcpy_s, strcpy_s, and double-free guard. */
    p = (char *)malloc_s(16u);
    if (!p) return 5;
    if (cplus_strcpy_s(p, 16u, "hello") != 0) return 6;
    if (cplus_strcat_s(p, 16u, " world") != 0) return 7;
    if (strcmp(p, "hello world") != 0) return 8;

    q = (char *)realloc_s(p, 32u);
    if (!q) { free_s(p); return 9; }
    p = q;
    if (strcmp(p, "hello world") != 0) return 10;

    /* Oversized dmax on tracked heap buffer must be refused safely. */
    if (cplus_memcpy_s(p, 64u, "abc", 4u) == 0) return 11;
    if (cplus_strcpy_s(p, 64u, "abc") == 0) return 12;

    free_s(p);
    if (!cplus_safe_ptr_was_freed(p)) return 13;
    /* Double-free must be refused safely without corrupting heap. */
    free_s(p);

    /* 4. Checked formatting & stack buffer bounds. */
    if (cplus_snprintf_s(small, sizeof(small), "n=%d", 42) < 0) return 14;
    if (strcmp(small, "n=42") != 0) return 15;

    /* 5. Checked FILE* open/close/double-close guard. */
    fp = cplus_fopen_s("/dev/null", "r");
    if (!fp) return 16;
    if (cplus_fclose_s(fp) != 0) return 17;
    if (cplus_fclose_s(fp) == 0) return 18;

    /* 6. Deterministic randomized alloc/realloc/free stress returning to baseline. */
    for (i = 0; i < 200; ++i) {
        size_t sz = (size_t)((lcg_next(&seed) % 128u) + 8u);
        char *buf = (char *)calloc_s(sz, 1u);
        char *grown;
        if (!buf) return 19;
        if (cplus_memset_s(buf, sz, 0x41, sz - 1u) != 0) return 20;
        grown = (char *)realloc_s(buf, sz * 2u);
        if (!grown) { free_s(buf); return 21; }
        free_s(grown);
    }

    if (cplus_safe_alloc_live_bytes() != base_bytes ||
        cplus_safe_alloc_live_count() != base_count)
        return 22;

    printf("SAFE_LIBS_AUDIT_OK\n");
    return 0;
}
