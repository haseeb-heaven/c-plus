/*
 * Bug CLASS: stdio lifecycle misuse.
 *
 * Raw C traps: fopen(NULL), fclose twice, fread/fwrite into an undersized or
 * NULL buffer, reading more elements than the buffer can hold. The checked C+
 * stdio adapters turn each into a defined result:
 *   - fopen_s validates out/name/mode; a failed open returns non-zero and
 *     leaves the handle NULL.
 *   - fclose_s clears the handle; a second close is a defined error, not UB.
 *   - fread_s/fwrite_s return 0 on NULL/degenerate args and REFUSE a request
 *     whose size * count exceeds bmax with errno = EINVAL; no byte moves.
 *   - an exact-fit write/rewind/read round-trip returns the exact bytes.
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

int main(void) {
    cplus_safe_log_set_level(CPLUS_SAFE_LOG_OFF);
    cplus_safe_set_constraint_mode(CPLUS_SAFE_CONSTRAINT_IGNORE);

    const char *path = "/tmp/cplus_h2_io_lifecycle.tmp";
    const char payload[] = "ABCDEFGH";   /* 8 bytes, no NUL sentinel needed */
    FILE *f = NULL;
    char buf[16];

    /* --- NULL argument contract: never dereferenced --- */
    CHECK(cplus_fopen_s(NULL, "wb") == NULL);
    CHECK(cplus_fopen_s(path, NULL) == NULL);

    /* --- failed open: returns NULL --- */
    CHECK(cplus_fopen_s("/no/such/cplus/h2/lifecycle", "rb") == NULL);

    /* --- fclose of NULL is a defined error --- */
    CHECK(cplus_fclose_s(NULL) == EOF);

    /* --- open a scratch stream for the round-trip and refusal checks --- */
    f = cplus_fopen_s(path, "wb+");
    CHECK(f != NULL);

    /* --- read/write with NULL buf, NULL stream, size 0, count 0 -> 0, no I/O - */
    memset(buf, 0, sizeof buf);
    CHECK(cplus_fwrite_s(NULL, sizeof buf, 1, 1, f) == 0);    /* NULL buffer */
    CHECK(cplus_fwrite_s(buf, sizeof buf, 1, 1, NULL) == 0);  /* NULL stream */
    CHECK(cplus_fwrite_s(buf, sizeof buf, 0, 1, f) == 0);     /* size == 0   */
    CHECK(cplus_fwrite_s(buf, sizeof buf, 1, 0, f) == 0);     /* count == 0  */
    CHECK(cplus_fread_s(NULL, sizeof buf, 1, 1, f) == 0);     /* NULL buffer */
    CHECK(cplus_fread_s(buf, sizeof buf, 1, 1, NULL) == 0);   /* NULL stream */
    CHECK(cplus_fread_s(buf, sizeof buf, 0, 1, f) == 0);      /* size == 0   */
    CHECK(cplus_fread_s(buf, sizeof buf, 1, 0, f) == 0);      /* count == 0  */

    /* --- oversized write: ask 8, bound 4 -> EINVAL, no byte written --- */
    errno = 0;
    CHECK(cplus_fwrite_s(payload, 4, 1, 8, f) == 0);
    CHECK(errno == EINVAL);
    CHECK(ftell(f) == 0L);

    /* --- oversized read: EINVAL, destination untouched --- */
    rewind(f);
    {
        char r[16];
        memset(r, 0, sizeof r);
        errno = 0;
        CHECK(cplus_fread_s(r, 4, 1, 8, f) == 0);
        CHECK(errno == EINVAL);
        CHECK(r[0] == '\0');
    }

    /* --- an exact-fit write/read round-trip returns the exact bytes --- */
    CHECK(cplus_fwrite_s(payload, 4, 1, 4, f) == 4);
    rewind(f);
    {
        char r[16];
        memset(r, 0, sizeof r);
        CHECK(cplus_fread_s(r, sizeof r, 1, 4, f) == 4);
        CHECK(memcmp(r, "ABCD", 4) == 0);
    }

    /* --- bound smaller than one element -> EINVAL refusal --- */
    rewind(f);
    errno = 0;
    CHECK(cplus_fread_s(buf, 1, 4, 2, f) == 0);
    CHECK(errno == EINVAL);

    /* --- close exactly once: double close caught safely --- */
    CHECK(cplus_fclose_s(f) == 0);
    CHECK(cplus_fclose_s(f) == EOF);   /* double close caught */

    remove(path);

    if (failures == 0) {
        printf("bugclass2_io_lifecycle: ok\n");
        return 0;
    }
    printf("bugclass2_io_lifecycle: FAILURES=%d\n", failures);
    return 1;
}
