/* Regression for issue #1112: an Annex K scanf_s capacity larger than the
 * old 16 MiB magnitude heuristic (CPLUS_SCAN_CAP_MAX) was misread as the next
 * conversion's pointer, so the call fell through to host vsscanf with the
 * capacity value as an address (SIGSEGV write at 0x1400000).  The checked
 * wrapper folds the exact argument count into scan_dispatch, so the Annex K
 * shape must follow from that count instead of the value's magnitude. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "safe_format.h"
#include "safe_runtime.h"

/* Annex K capacities intentionally follow %s/%c/%[ pointers, which the
 * host's scanf format attribute does not describe. */
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wformat"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wformat"
#endif

static char big[20 * 1024 * 1024];
#define BIG_CAP (size_t)(20 * 1024 * 1024)

int main(void) {
    struct {
        char b[4];
        char guard[4];
    } box;
    char word[8];
    char other[8];
    char chs[16];
    int x = 0;
    int r = 0;
    int i;

    cplus_runtime_set_violation_trap(0);

    /* Large Annex K capacity followed by another conversion: the capacity
     * must be consumed as a capacity, not forwarded as %d's pointer. */
    memset(big, 0, 64);
    x = 0;
    r = sscanf_s("hello 42", "%6s %d", big, BIG_CAP, &x);
    assert(r == 2);
    assert(x == 42 && strcmp(big, "hello") == 0);

    /* Large Annex K capacity on the trailing conversion. */
    memset(big, 0, 64);
    r = sscanf_s("hello", "%s", big, BIG_CAP);
    assert(r == 1 && strcmp(big, "hello") == 0);

    /* Large capacity with an explicit width on a %c conversion. */
    memset(big, 0, 16);
    x = 0;
    r = sscanf_s("ABCDE 9", "%5c %d", big, BIG_CAP, &x);
    assert(r == 2 && x == 9 && memcmp(big, "ABCDE", 5) == 0 && big[5] == '\0');

    /* A small capacity still bounds the write and leaves the guard intact. */
    memset(&box, 0, sizeof box);
    memset(box.guard, 'G', sizeof box.guard);
    r = sscanf_s("abcdef", "%s", box.b, (size_t)sizeof box.b);
    assert(r == 1 && strcmp(box.b, "abc") == 0);
    assert(box.guard[0] == 'G' && box.guard[1] == 'G' &&
           box.guard[2] == 'G' && box.guard[3] == 'G');

    /* Small capacity followed by another conversion. */
    memset(&box, 0, sizeof box);
    memset(box.guard, 'G', sizeof box.guard);
    x = 0;
    r = sscanf_s("abc 7", "%4s %d", box.b, (size_t)sizeof box.b, &x);
    assert(r == 2 && x == 7 && strcmp(box.b, "abc") == 0);
    assert(box.guard[0] == 'G');

    /* POSIX shape without capacities: an unbounded %s is refused before it
     * can write into the destination. */
    memset(word, 0, sizeof word);
    errno = 0;
    r = sscanf_s("abcdef", "%s", word);
    assert(r == -1 && errno == EINVAL && word[0] == '\0');

    /* POSIX shape with explicit field widths stays accepted. */
    memset(word, 0, sizeof word);
    memset(other, 0, sizeof other);
    r = sscanf_s("abc def", "%3s %3s", word, other);
    assert(r == 2 && strcmp(word, "abc") == 0 && strcmp(other, "def") == 0);

    /* The full Annex K shape at the 16-conversion table bound: every %c
     * carries a one-byte capacity, including the trailing one. */
    memset(chs, 0, sizeof chs);
    r = sscanf_s("0123456789abcdef",
                 "%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c",
                 &chs[0], (size_t)1, &chs[1], (size_t)1,
                 &chs[2], (size_t)1, &chs[3], (size_t)1,
                 &chs[4], (size_t)1, &chs[5], (size_t)1,
                 &chs[6], (size_t)1, &chs[7], (size_t)1,
                 &chs[8], (size_t)1, &chs[9], (size_t)1,
                 &chs[10], (size_t)1, &chs[11], (size_t)1,
                 &chs[12], (size_t)1, &chs[13], (size_t)1,
                 &chs[14], (size_t)1, &chs[15], (size_t)1);
    assert(r == 16);
    for (i = 0; i < 16; ++i) assert(chs[i] == "0123456789abcdef"[i]);

    cplus_runtime_set_violation_trap(1);
    puts("issue1112_scanf_large_capacity: ok");
    return 0;
}
