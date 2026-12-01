/* Issue #250 part E - checked CRT boundary example.
 *
 * Calls a representative subset of the public cplus_*_s family from
 * stdlib/safe/ and the two namespaced upstream checked entries declared via
 * libc/install-include/cplus_safecrt_upstream.h.  runtime/include/cplus/
 * deliberately exposes NO cplus_*_s symbol; it provides compiler-invoked
 * primitives (cplus_check_bounds, cplus_check_nonnull, ...) instead.
 *
 * Build (from the repository root, writer cwd for the run):
 *   c+ build examples/stdlib_migration/checked_crt_boundary.cp \
 *     --strict --sanitize=none -I. \
 *     -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened \
 *     -o checked_crt_boundary
 * Run with CHECKED_CRT_TOKEN=issue250 in a writable directory.
 *
 * Output: deterministic "CHECKED_CRT <tag> OK|FAIL <detail>" lines plus the
 * safeclib IGNORE CONSTRAINT HANDLER lines for the two intentional refusals.
 * Exit status is 0 only when every check passed.
 */
#define CPLUS_SAFE_NO_UNPREFIXED_MACROS 1
#include "cplus/cplus.h"
#include "stdlib/safe/safe_error.h"
#include "stdlib/safe/safe_memory.h"
#include "stdlib/safe/safe_string.h"
#include "stdlib/safe/safe_format.h"
#include "stdlib/safe/safe_io.h"
#include "libc/install-include/cplus_safecrt_upstream.h"

#include <stdio.h>
#include <string.h>

/* safeclib constraint codes (third_party/safeclib/include/safe_lib_errno.h).
 * These are positive; test with != 0 / == 406, never with < 0. */
#define CHECKED_ESZEROL 401
#define CHECKED_ESNOSPC 406

static int checked_count = 0;
static int checked_failures = 0;

static void checked_mark(const char *tag, int ok, const char *detail) {
    ++checked_count;
    if (!ok) ++checked_failures;
    printf("CHECKED_CRT %s %s %s\n", tag, ok ? "OK" : "FAIL", detail);
}

static int checked_compare_int(const void *key, const void *element,
                               void *context) {
    int a;
    int b;
    (void)context;
    a = *(const int *)key;
    b = *(const int *)element;
    return (a > b) - (a < b);
}

int main(void) {
    unsigned char checked_src[4] = {1, 2, 3, 4};
    unsigned char checked_dst[8] = {0};
    char checked_line[32] = {0};
    char checked_fmt[32] = {0};
    char checked_read[16] = {0};
    char checked_env[32] = {0};
    size_t checked_env_len = 0;
    int checked_diff = 99;
    int checked_indicator = 99;
    int checked_scanned = -1;
    int checked_key = 5;
    int checked_values[4] = {1, 3, 5, 7};
    CPLUS_NULLABLE int *checked_hit = NULL;
    char checked_tokens[16] = "a,b";
    rsize_t checked_dmax = sizeof(checked_tokens);
    CPLUS_NULLABLE char *checked_ctx = NULL;
    CPLUS_NULLABLE char *checked_t1 = NULL;
    CPLUS_NULLABLE char *checked_t2 = NULL;
    CPLUS_NULLABLE void *checked_found = NULL;
    errno_t checked_rc = CPLUS_SAFE_OK;
    FILE *checked_stream = NULL;
    size_t checked_written = 0;
    size_t checked_got = 0;

    /* Memory: exact fit succeeds, one-byte over-read is refused (406),
     * comparison publishes ordering through the out-parameter. */
    checked_rc = cplus_memcpy_s(checked_dst, sizeof(checked_dst),
                                checked_src, sizeof(checked_src));
    checked_mark("memcpy_ok", checked_rc == CPLUS_SAFE_OK &&
                                 checked_dst[3] == 4, "rc=0 byte3=4");
    checked_rc = cplus_memcpy_s(checked_dst, 3, checked_src, 4);
    checked_mark("memcpy_refused", checked_rc == CHECKED_ESNOSPC, "rc=406");
    checked_rc = cplus_memcmp_s(checked_src, 4, checked_dst, 4,
                                &checked_diff);
    checked_mark("memcmp_ok", checked_rc == CPLUS_SAFE_OK &&
                                 checked_diff == 0, "rc=0 diff=0");
    checked_rc = cplus_memzero_s(checked_dst, sizeof(checked_dst));
    checked_mark("memzero_ok", checked_rc == CPLUS_SAFE_OK &&
                                   checked_dst[0] == 0 &&
                                   checked_dst[3] == 0, "rc=0 zero=1");
    /* A zero-length memzero is a DEFINED refusal, not success. */
    checked_rc = cplus_memzero_s(checked_dst, 0);
    checked_mark("memzero_zero_refused", checked_rc == CHECKED_ESZEROL,
                 "rc=401");

    /* Strings: strcpy, bounded length, concatenation and comparison. */
    checked_rc = cplus_strcpy_s(checked_line, sizeof(checked_line),
                                "issue250");
    checked_mark("strcpy_ok", checked_rc == CPLUS_SAFE_OK &&
                                  strcmp(checked_line, "issue250") == 0,
                 "rc=0");
    checked_rc = cplus_strcpy_s(checked_line, 4, "issue250");
    checked_mark("strcpy_refused", checked_rc == CHECKED_ESNOSPC, "rc=406");
    /* A refused strcpy clears dest in safeclib; restore it before strcat. */
    checked_rc = cplus_strcpy_s(checked_line, sizeof(checked_line),
                                "issue250");
    checked_mark("strnlen", cplus_strnlen_s("issue250", 9) == 8, "len=8");
    checked_rc = cplus_strcat_s(checked_line, sizeof(checked_line), "-ok");
    checked_rc = cplus_strcmp_s(checked_line, sizeof(checked_line),
                                "issue250-ok", &checked_indicator);
    checked_mark("strcat_cmp", checked_rc == CPLUS_SAFE_OK &&
                                   checked_indicator == 0 &&
                                   strcmp(checked_line, "issue250-ok") == 0,
                 "rc=0 indicator=0");
    checked_t1 = cplus_strtok_s(checked_tokens, &checked_dmax, ",",
                                &checked_ctx);
    checked_t2 = cplus_strtok_s(NULL, &checked_dmax, ",", &checked_ctx);
    checked_mark("strtok", checked_t1 != NULL && checked_t2 != NULL &&
                               checked_t1[0] == 'a' && checked_t2[0] == 'b',
                 "tokens=2");

    /* Formatting: literal-format snprintf and width-bounded sscanf. */
    checked_scanned = cplus_snprintf_s(checked_fmt, sizeof(checked_fmt),
                                       "cnt=%d", 42);
    checked_mark("snprintf", checked_scanned == 6 &&
                                 strcmp(checked_fmt, "cnt=42") == 0, "rc=6");
    checked_scanned = cplus_sscanf_s("n=7", "n=%d", &checked_scanned);
    checked_mark("sscanf", checked_scanned == 1, "rc=1");

    /* I/O: checked open, bounded write/read, double-close refusal. */
    checked_stream = cplus_fopen_s("checked_crt_boundary.scratch", "w+");
    checked_mark("fopen", checked_stream != NULL, "stream=1");
    if (checked_stream != NULL) {
        checked_written = cplus_fwrite_s("CRT", 3, 1, 3, checked_stream);
        rewind(checked_stream);
        checked_got = cplus_fread_s(checked_read, sizeof(checked_read), 1, 3,
                                    checked_stream);
        checked_mark("fwrite_fread", checked_written == 3 && checked_got == 3 &&
                                         memcmp(checked_read, "CRT", 3) == 0,
                     "w=3 r=3");
        checked_rc = (errno_t)cplus_fclose_s(checked_stream);
        checked_mark("fclose", checked_rc == 0, "rc=0");
        checked_mark("fclose_double",
                     cplus_fclose_s(checked_stream) != 0 &&
                         cplus_io_stream_is_closed(checked_stream) == 1,
                     "refused=1");
    }
    checked_rc = cplus_getenv_s(&checked_env_len, checked_env,
                                sizeof(checked_env), "CHECKED_CRT_TOKEN");
    checked_mark("getenv", checked_rc == CPLUS_SAFE_OK &&
                               checked_env_len == 8 &&
                               strcmp(checked_env, "issue250") == 0,
                 "len=8");

    /* Two namespaced upstream entries (libcplus_hardened.a, not stdlib/safe). */
    checked_scanned = cplus_sc_upstream_memrchr_s("abcba", 5, 'b',
                                                  &checked_found);
    checked_mark("upstream_memrchr",
                 checked_scanned == CPLUS_SC_UPSTREAM_EOK &&
                     checked_found != NULL &&
                     ((const char *)checked_found)[1] == 'a',
                 "rc=0 index=3");
    checked_hit = (int *)cplus_sc_upstream_bsearch_s(
        &checked_key, checked_values, 4, sizeof(int), checked_compare_int,
        NULL);
    checked_mark("upstream_bsearch", checked_hit != NULL && *checked_hit == 5,
                 "value=5");

    printf("CHECKED_CRT SUMMARY %d %d\n", checked_count, checked_failures);
    return checked_failures == 0 ? 0 : 1;
}
