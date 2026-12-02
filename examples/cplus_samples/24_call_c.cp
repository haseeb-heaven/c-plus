/* Inspired by the "calling C" sample in the upstream Goose suite.
 * Original C+ code: a narrow, honest demonstration of the C ABI. Libc math
 * and qsort are reached through extern "C" declarations; the local helpers
 * take plain scalars / fixed arrays and return plain POD values. No timing
 * and no platform-specific paths, so stdout is deterministic.
 */
#include "gs.hp"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#if defined(__cplusplus)
extern "C" {
#endif
extern double cbrt(double x);
extern double hypot(double x, double y);
extern int abs(int x);
extern size_t strlen(const char *s);
extern void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
#if defined(__cplusplus)
}
#endif

#define CC_TEXT_CAP 160
#define CC_XS 24

struct cc_stats {
    int lo;
    int hi;
    double mean;
};

static char cc_text[CC_TEXT_CAP];
static int cc_xs[CC_XS] = {17, -3, 42, 8,  -11, 0,  25, 6,  -7, 19, 13, -2,
                           31, 4,  -9, 22, 1,   15, -5, 28, 10, -1, 37, 3};

static int cc_cmp_i32(const void *a, const void *b) {
    int x = 0;
    int y = 0;
    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    return (x > y) - (x < y);
}

/* CRC-32 (IEEE, reflected) over a caller-visible fixed array. */
#define CC_CRC32(BYTES, N, OUT)                                                                    \
    do {                                                                                           \
        uint32_t cc_c_ = 0xffffffffu;                                                              \
        size_t cc_i_, cc_b_;                                                                       \
        for (cc_i_ = 0; cc_i_ < (size_t)(N); cc_i_++) {                                            \
            cc_c_ ^= (uint32_t)(unsigned char)(BYTES)[cc_i_];                                      \
            for (cc_b_ = 0; cc_b_ < 8; cc_b_++) {                                                  \
                uint32_t cc_mask_ = (uint32_t) - (int)(cc_c_ & 1u);                                \
                cc_c_ = (cc_c_ >> 1) ^ (0xedb88320u & cc_mask_);                                   \
            }                                                                                      \
        }                                                                                          \
        (OUT) = cc_c_ ^ 0xffffffffu;                                                               \
    } while (0)

/* Plain C-style statistics into a caller-owned POD result. */
#define CC_STATS(XS, N, OUT)                                                                       \
    do {                                                                                           \
        int cc_i_, cc_lo_ = 0, cc_hi_ = 0;                                                         \
        double cc_sum_ = 0.0;                                                                      \
        if ((N) > 0) {                                                                             \
            cc_lo_ = (XS)[0];                                                                      \
            cc_hi_ = (XS)[0];                                                                      \
        }                                                                                          \
        for (cc_i_ = 0; cc_i_ < (N); cc_i_++) {                                                    \
            int cc_v_ = (XS)[cc_i_];                                                               \
            if (cc_v_ < cc_lo_)                                                                    \
                cc_lo_ = cc_v_;                                                                    \
            if (cc_v_ > cc_hi_)                                                                    \
                cc_hi_ = cc_v_;                                                                    \
            cc_sum_ += (double)cc_v_;                                                              \
        }                                                                                          \
        (OUT).lo = cc_lo_;                                                                         \
        (OUT).hi = cc_hi_;                                                                         \
        (OUT).mean = (N) > 0 ? cc_sum_ / (double)(N) : 0.0;                                        \
    } while (0)

int main(void) {
    static const char phrase[] = "The quick brown fox jumps over the lazy dog";
    struct cc_stats full;
    struct cc_stats head;
    uint32_t crc_phrase = 0;
    uint32_t crc_builder = 0;
    size_t len_phrase;
    size_t len_builder;
    size_t n;
    int i;

    n = (size_t)snprintf(cc_text, CC_TEXT_CAP, "%s", phrase);
    if (n >= CC_TEXT_CAP)
        return 2;
    len_phrase = strlen(cc_text);
    CC_CRC32(cc_text, len_phrase, crc_phrase);

    /* A deterministic "builder": append numbers the way a C caller would. */
    n = (size_t)snprintf(cc_text, CC_TEXT_CAP, "values:");
    for (i = 0; i < CC_XS; i++) {
        int used = snprintf(cc_text + n, CC_TEXT_CAP - n, "%d,", cc_xs[i]);
        if (used < 0 || (size_t)used >= CC_TEXT_CAP - n)
            return 2;
        n += (size_t)used;
    }
    len_builder = strlen(cc_text);
    CC_CRC32(cc_text, len_builder, crc_builder);

    CC_STATS(cc_xs, CC_XS, full);
    CC_STATS(cc_xs, 10, head);
    qsort(cc_xs, CC_XS, sizeof(cc_xs[0]), cc_cmp_i32);

    printf("call_c libm cbrt(27)=%.3f hypot(3,4)=%.1f abs(-42)=%d\n", cbrt(27.0), hypot(3.0, 4.0),
           abs(-42));
    printf("call_c crc32 phrase %08x len %zu\n", (unsigned int)crc_phrase, len_phrase);
    printf("call_c crc32 builder %08x len %zu\n", (unsigned int)crc_builder, len_builder);
    printf("call_c stats all %d %d %.3f\n", full.lo, full.hi, full.mean);
    printf("call_c stats first10 %d %d %.3f\n", head.lo, head.hi, head.mean);
    printf("call_c qsort");
    for (i = 0; i < CC_XS; i++)
        printf(" %d", cc_xs[i]);
    printf("\n");
    return 0;
}
