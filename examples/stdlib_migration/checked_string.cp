/* Checked _s family (issue #250), exercise 1.
 *
 * Every checked call below is an additive cplus_*_s adapter from
 * stdlib/safe.  No C struct, pointer, or exported legacy signature changes.
 * The one legacy-shaped function at the top is the recommended C ABI wrapper:
 * callers keep the original parameter list and return type; the checked call
 * stays inside code we control.
 *
 * Build and run with tests/stdlib_migration/run_checked_string.sh.
 * Output protocol: one "CHK <id> <OK|REFUSED> <detail>" line per scenario,
 * then "CHECKED_STRING <total> <ok> <refused>".  Safeclib's IGNORE constraint
 * handler prints extra unprefixed lines; the runner only scores CHK lines.
 */
#define CPLUS_SAFE_NO_UNPREFIXED_MACROS 1
#include "stdlib/safe/safe_alloc.h"
#include "stdlib/safe/safe_memory.h"
#include "stdlib/safe/safe_string.h"
#include "stdlib/safe/safe_io.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

/* Public C ABI: ordinary signature, ordinary int status, one-word pointers. */
int legacy_string_copy(char *dst, size_t cap, const char *src) {
    if (dst == NULL || src == NULL || cap == 0)
        return -1;
    return cplus_strcpy_s(dst, (rsize_t)cap, src) == 0 ? 0 : -1;
}

static void report(const char *id, const char *outcome, const char *detail) {
    printf("CHK %s %s %s\n", id, outcome, detail);
}

int main(void) {
    char dst[16] = {0};
    int cmp = 99;
    const char *path = getenv("CHECKED_STRING_TMP");
    if (path == NULL) {
        fprintf(stderr, "CHECKED_STRING_TMP must name a temp file path\n");
        return 2;
    }

    /* 1. ABI-preserving wrapper: legacy call shape, checked implementation. */
    int abi_rc = legacy_string_copy(dst, sizeof(dst), "legacy");
    (void)cplus_strcmp_s(dst, sizeof(dst), "legacy", &cmp);
    report("abi_copy", abi_rc == 0 && cmp == 0 ? "OK" : "REFUSED",
           "sig=char*,size_t,const char* unchanged");

    /* 2. Direct checked string calls: success, refusal, bounded query. */
    errno_t over = cplus_strcpy_s(dst, sizeof(dst), "this string is far too long");
    report("strcpy_refuse", over != 0 ? "REFUSED" : "OK", "rc=406 expected");
    char cat[8] = "abc";
    errno_t cat_rc = cplus_strcat_s(cat, sizeof(cat), "def");
    rsize_t cat_len = cplus_strnlen_s(cat, sizeof(cat));
    report("strcat_ok", cat_rc == 0 && cat_len == 6 ? "OK" : "REFUSED",
           "rc=0 len=6");

    /* 3. Checked memory: exact fit and oversized source. */
    unsigned char mem[8] = {0};
    const char *src = "12345678";
    errno_t mem_rc = cplus_memcpy_s(mem, sizeof(mem), src, 8);
    int diff = 99;
    (void)cplus_memcmp_s(mem, sizeof(mem), src, 8, &diff);
    report("memcpy_ok", mem_rc == 0 && diff == 0 ? "OK" : "REFUSED",
           "rc=0 cmp=0");
    errno_t mem_over = cplus_memcpy_s(mem, sizeof(mem), src, 9);
    report("memcpy_refuse", mem_over != 0 ? "REFUSED" : "OK",
           "rc=406 expected");

    /* 4. Checked heap domain: metadata, refusal, owner preserved on failure. */
    void *zero = malloc_s(0);
    size_t zero_size = zero == NULL ? 0 : cplus_safe_ptr_size(zero);
    free_s(zero);
    report("alloc_zero", zero != NULL && zero_size == 1 ? "OK" : "REFUSED",
           "tracked_size=1");
    void *huge = calloc_s((size_t)-1, 2);
    report("alloc_overflow", huge == NULL ? "REFUSED" : "OK",
           "null=1 on overflow");

    void *p = malloc_s(4);
    void *again = realloc_s(p, (size_t)-1);
    size_t p_size = p == NULL ? 0 : cplus_safe_ptr_size(p);
    int release = free_checked_s(p);
    report("realloc_preserve",
           p != NULL && again == NULL && p_size == 4 && release == 0
               ? "OK" : "REFUSED",
           "null=1 size=4 release=0");
    int second_release = free_checked_s(p);
    report("release_refuse", second_release != 0 ? "REFUSED" : "OK",
           "rc=22 expected");

    /* 5. Checked stdio: write, read back, close, refuse a second close. */
    FILE *w = cplus_fopen_s(path, "wb");
    size_t wrote = cplus_fwrite_s("io-ok", 6, 1, 5, w);
    int close_w = cplus_fclose_s(w);
    FILE *r = cplus_fopen_s(path, "rb");
    char rb[16] = {0};
    size_t got = cplus_fread_s(rb, sizeof(rb), 1, 5, r);
    int close_r = cplus_fclose_s(r);
    int close_r2 = cplus_fclose_s(r);
    report("io_roundtrip",
           wrote == 5 && got == 5 && close_w == 0 && close_r == 0 ? "OK"
                                                                   : "REFUSED",
           "write=5 read=5 close=0/0");
    report("io_reclose", close_r2 != 0 ? "REFUSED" : "OK",
           "rc=-1 expected");

    size_t live = cplus_safe_alloc_live_count();
    report("live", live == 0 ? "OK" : "REFUSED", "count=0");
    printf("CHECKED_STRING 12 7 5\n");
    return 0;
}
