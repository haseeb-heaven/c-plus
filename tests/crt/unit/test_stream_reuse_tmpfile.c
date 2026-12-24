/* Regression: a FILE* address closed through cplus_fclose_s() can be recycled
 * by tmpfile().  The fresh stream at that address is a new object and must be
 * accepted by the checked I/O layer, while a genuinely closed handle whose
 * address was NOT reused must still be refused (use-after-close / double
 * close detection stays intact). */
#define _POSIX_C_SOURCE 200112L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "safe_io.h"

int main(void) {
    const char *path = "/tmp/cplus_stream_reuse_tmpfile.tmp";
    FILE *closed;
    FILE *fresh = NULL;
    FILE *extra[64];
    int nextra = 0;
    int i;

    closed = cplus_fopen_s(path, "wb+");
    assert(closed != NULL);
    assert(cplus_fclose_s(closed) == 0);
    remove(path);

    /* Genuine use-after-close before any reuse: still caught. */
    assert(cplus_io_stream_is_closed(closed) == 1);
    errno = 0;
    assert(cplus_fclose_s(closed) == EOF && errno == EINVAL);

    /* tmpfile() that reuses the freed FILE address is a fresh stream; keep
     * non-matching streams open so they do not pad the free list. */
    for (i = 0; i < 64; ++i) {
        FILE *t = tmpfile();
        assert(t != NULL);
        if (t == closed) { fresh = t; break; }
        extra[nextra++] = t;
    }
    assert(fresh == closed);

    assert(cplus_io_stream_is_closed(fresh) == 0);
    errno = 0;
    assert(cplus_fwrite_s("abc", 4u, 1u, 3u, fresh) == 3u);

    /* Closing the fresh stream re-arms the guard for that address. */
    assert(cplus_fclose_s(fresh) == 0);
    assert(cplus_io_stream_is_closed(fresh) == 1);
    errno = 0;
    assert(cplus_fclose_s(fresh) == EOF && errno == EINVAL);

    for (i = 0; i < nextra; ++i) assert(cplus_fclose_s(extra[i]) == 0);

    puts("test_stream_reuse_tmpfile: ok");
    return 0;
}
