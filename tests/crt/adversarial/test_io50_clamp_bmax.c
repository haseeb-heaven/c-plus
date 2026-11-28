/*
 * Adversarial io50 #4: oversized fread_s / fwrite_s requests are REFUSED.
 *
 * bmax is a hard bound, not a truncation target.  When size * count exceeds
 * bmax the hardened I/O layer refuses the request with errno = EINVAL, returns
 * the API's failure value (0), and leaves both the stream position and the
 * caller's buffer untouched (the issue #191 contract).  Multiplication
 * overflow keeps its distinct EOVERFLOW code; exact-fit requests still
 * succeed.  See docs/CRT_IO_BOUNDS_CONTRACT.md.
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "safe_io.h"
#include "safe_error.h"
#include "safe_log.h"

static int failures = 0;
#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            failures++;                                                        \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__,   \
                    #cond);                                                    \
        }                                                                      \
    } while (0)

#define REJECT_WRITE(bmax_, size_, count_)                                     \
    do {                                                                       \
        errno = 0;                                                             \
        CHECK(cplus_fwrite_s(payload, (bmax_), (size_), (count_), f) == 0);    \
        CHECK(errno == EINVAL);                                                \
    } while (0)

#define REJECT_READ(dst_, bmax_, size_, count_)                                \
    do {                                                                       \
        errno = 0;                                                             \
        CHECK(cplus_fread_s((dst_), (bmax_), (size_), (count_), f) == 0);      \
        CHECK(errno == EINVAL);                                                \
    } while (0)

int main(void) {
    cplus_safe_log_set_level(CPLUS_SAFE_LOG_OFF);
    cplus_safe_set_constraint_mode(CPLUS_SAFE_CONSTRAINT_IGNORE);

    const char *path = "/tmp/cplus_io50_clamp.tmp";
    const char payload[] = "ABCDEFGHIJKLMNOP";   /* 16 bytes */
    FILE *f = cplus_fopen_s(path, "wb+");
    char r[32];
    size_t n;

    CHECK(f != NULL);
    if (!f) return 1;

    /* --- oversized writes are refused; no byte reaches the stream --- */
    REJECT_WRITE(4, 1, 8);
    CHECK(ftell(f) == 0L);
    REJECT_WRITE(8, 2, 100);
    CHECK(ftell(f) == 0L);
    REJECT_WRITE(5, 2, 9);
    CHECK(ftell(f) == 0L);
    REJECT_WRITE(0, 1, 3);                     /* zero bound holds nothing */
    CHECK(ftell(f) == 0L);
    REJECT_WRITE(3, 3, 10);                    /* bound smaller than 1 element */
    CHECK(ftell(f) == 0L);

    /* --- exact fit still succeeds --- */
    CHECK(cplus_fwrite_s(payload, 16, 1, 16, f) == 16);
    CHECK(ftell(f) == 16L);

    /* --- oversized reads are refused; guard bytes past the bound survive --- */
    rewind(f);
    memset(r, 0x7E, sizeof r);
    REJECT_READ(r, 4, 1, 8);
    CHECK(r[0] == (char)0x7E && r[16] == (char)0x7E);

    rewind(f);
    memset(r, 0x7E, sizeof r);
    REJECT_READ(r, 8, 2, 100);
    CHECK(r[0] == (char)0x7E && r[16] == (char)0x7E);

    rewind(f);
    {
        char s[8];
        memset(s, 0x7E, sizeof s);
        REJECT_READ(s, 5, 2, 9);
        CHECK(s[0] == (char)0x7E && s[7] == (char)0x7E);
    }

    rewind(f);
    memset(r, 0x7E, sizeof r);
    REJECT_READ(r, 0, 1, 3);
    CHECK(r[0] == (char)0x7E);

    /* --- multiplication overflow keeps its distinct EOVERFLOW code --- */
    rewind(f);
    memset(r, 0x7E, sizeof r);
    errno = 0;
    n = cplus_fread_s(r, 16, 8, (size_t)-1, f);
    CHECK(n == 0 && errno == EOVERFLOW);
    CHECK(r[0] == (char)0x7E && r[16] == (char)0x7E);

    /* --- a truthful exact-fit read still returns the exact bytes --- */
    rewind(f);
    memset(r, 0, sizeof r);
    CHECK(cplus_fread_s(r, sizeof r, 1, 16, f) == 16);
    CHECK(memcmp(r, payload, 16) == 0);

    CHECK(cplus_fclose_s(f) == 0);

    remove(path);

    if (failures == 0) {
        printf("test_io50_clamp_bmax: ok\n");
        return 0;
    }
    printf("test_io50_clamp_bmax: FAILURES=%d\n", failures);
    return 1;
}
