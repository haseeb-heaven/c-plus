/* Inspired by the image-filtering sample in the upstream Goose suite.
 * Original C+ code: a generated grayscale picture is blurred and put through
 * a Sobel edge detector. The 3x3 kernels are macros over caller-owned fixed
 * arrays, so all subscripts stay inside statically known extents and the
 * whole run is reproducible without files or timing.
 */
#include "gs.hp"
#include <math.h>

#define IF_W 96
#define IF_H 64
#define IF_N (IF_W * IF_H)
#define IF_PGM_BYTES (32 + IF_N)

static unsigned char if_src[IF_N];
static unsigned char if_tmp[IF_N];
static unsigned char if_edges[IF_N];
static unsigned char if_pgm[IF_PGM_BYTES];

static void if_generate(void) {
    uint32_t seed = 99u;
    int x;
    int y;
    for (y = 0; y < IF_H; y++) {
        for (x = 0; x < IF_W; x++) {
            double dx = (double)(x - IF_W / 2);
            double dy = (double)(y - IF_H / 2);
            double d = sqrt(dx * dx + dy * dy);
            double v = 96.0 + 64.0 * sin(d / 5.0) + (double)x / IF_W * 60.0;
            if (d < 14.0)
                v = 230.0;
            if ((x / 16 + y / 16) % 2 == 0 && y > IF_H * 3 / 4)
                v = 40.0;
            v += (double)gs_rand_below(&seed, 21) - 10.0;
            if (v < 0.0)
                v = 0.0;
            if (v > 255.0)
                v = 255.0;
            if_src[y * IF_W + x] = (unsigned char)(v + 0.5);
        }
    }
}

/* Box blur of the interior; the border is copied. SRC/DST are array names,
 * not pointers, so the checker sees each array's real extent. */
#define IF_BLUR(SRC, DST)                                                                          \
    do {                                                                                           \
        int if_y_, if_x_, if_r0_, if_r1_, if_r2_, if_s_;                                           \
        for (if_x_ = 0; if_x_ < IF_W; if_x_++) {                                                   \
            (DST)[if_x_] = (SRC)[if_x_];                                                           \
            (DST)[(IF_H - 1) * IF_W + if_x_] = (SRC)[(IF_H - 1) * IF_W + if_x_];                   \
        }                                                                                          \
        for (if_y_ = 1; if_y_ < IF_H - 1; if_y_++) {                                               \
            if_r0_ = (if_y_ - 1) * IF_W;                                                           \
            if_r1_ = if_y_ * IF_W;                                                                 \
            if_r2_ = (if_y_ + 1) * IF_W;                                                           \
            for (if_x_ = 0; if_x_ < IF_W; if_x_++) {                                               \
                int a0, a1, a2, b0, b1, b2, c0, c1, c2;                                            \
                if (if_x_ == 0 || if_x_ == IF_W - 1) {                                             \
                    (DST)[if_r1_ + if_x_] = (SRC)[if_r1_ + if_x_];                                 \
                    continue;                                                                      \
                }                                                                                  \
                a0 = (SRC)[if_r0_ + if_x_ - 1];                                                    \
                a1 = (SRC)[if_r0_ + if_x_];                                                        \
                a2 = (SRC)[if_r0_ + if_x_ + 1];                                                    \
                b0 = (SRC)[if_r1_ + if_x_ - 1];                                                    \
                b1 = (SRC)[if_r1_ + if_x_];                                                        \
                b2 = (SRC)[if_r1_ + if_x_ + 1];                                                    \
                c0 = (SRC)[if_r2_ + if_x_ - 1];                                                    \
                c1 = (SRC)[if_r2_ + if_x_];                                                        \
                c2 = (SRC)[if_r2_ + if_x_ + 1];                                                    \
                if_s_ = a0 + a1 + a2 + b0 + b1 + b2 + c0 + c1 + c2;                                \
                (DST)[if_r1_ + if_x_] = (unsigned char)(if_s_ / 9);                                \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Sobel edge magnitude, same shape and same static extents. */
#define IF_SOBEL(SRC, DST)                                                                         \
    do {                                                                                           \
        int if_y_, if_x_, if_r0_, if_r1_, if_r2_, if_gx_, if_gy_, if_g_;                           \
        for (if_x_ = 0; if_x_ < IF_W; if_x_++) {                                                   \
            (DST)[if_x_] = 0;                                                                      \
            (DST)[(IF_H - 1) * IF_W + if_x_] = 0;                                                  \
        }                                                                                          \
        for (if_y_ = 1; if_y_ < IF_H - 1; if_y_++) {                                               \
            if_r0_ = (if_y_ - 1) * IF_W;                                                           \
            if_r1_ = if_y_ * IF_W;                                                                 \
            if_r2_ = (if_y_ + 1) * IF_W;                                                           \
            for (if_x_ = 0; if_x_ < IF_W; if_x_++) {                                               \
                int a0, a1, a2, b0, b2, c0, c1, c2;                                                \
                if (if_x_ == 0 || if_x_ == IF_W - 1) {                                             \
                    (DST)[if_r1_ + if_x_] = 0;                                                     \
                    continue;                                                                      \
                }                                                                                  \
                a0 = (SRC)[if_r0_ + if_x_ - 1];                                                    \
                a1 = (SRC)[if_r0_ + if_x_];                                                        \
                a2 = (SRC)[if_r0_ + if_x_ + 1];                                                    \
                b0 = (SRC)[if_r1_ + if_x_ - 1];                                                    \
                b2 = (SRC)[if_r1_ + if_x_ + 1];                                                    \
                c0 = (SRC)[if_r2_ + if_x_ - 1];                                                    \
                c1 = (SRC)[if_r2_ + if_x_];                                                        \
                c2 = (SRC)[if_r2_ + if_x_ + 1];                                                    \
                if_gx_ = (a2 - a0) + 2 * (b2 - b0) + (c2 - c0);                                    \
                if_gy_ = (c0 - a0) + 2 * (c1 - a1) + (c2 - a2);                                    \
                if_g_ = (if_gx_ < 0 ? -if_gx_ : if_gx_) + (if_gy_ < 0 ? -if_gy_ : if_gy_);         \
                (DST)[if_r1_ + if_x_] = (unsigned char)(if_g_ > 255 ? 255 : if_g_);                \
            }                                                                                      \
        }                                                                                          \
    } while (0)

#define IF_HIST(IMG, OUT)                                                                          \
    do {                                                                                           \
        size_t if_i_;                                                                              \
        int if_b_;                                                                                 \
        for (if_b_ = 0; if_b_ < 8; if_b_++)                                                        \
            (OUT)[if_b_] = 0;                                                                      \
        for (if_i_ = 0; if_i_ < IF_N; if_i_++) {                                                   \
            if_b_ = (IMG)[if_i_] / 32;                                                             \
            if (if_b_ > 7)                                                                         \
                if_b_ = 7;                                                                         \
            (OUT)[if_b_]++;                                                                        \
        }                                                                                          \
    } while (0)

int main(void) {
    int hist_src[8];
    int hist_edges[8];
    int strong = 0;
    int pass;
    int i;
    int x;
    int y;
    int n;
    uint32_t sum_src = 2166136261u;
    uint32_t sum_edges = 2166136261u;
    uint32_t sum_pgm = 2166136261u;
    static const char ramp[] = " .:-=+*#%@";

    if_generate();
    for (pass = 0; pass < 4; pass++) {
        IF_BLUR(if_src, if_tmp);
        IF_BLUR(if_tmp, if_src);
    }
    IF_SOBEL(if_src, if_edges);
    IF_HIST(if_src, hist_src);
    IF_HIST(if_edges, hist_edges);
    for (i = 0; i < IF_N; i++)
        if (if_edges[i] > 128)
            strong++;

    n = snprintf((char *)if_pgm, 32, "P5\n%d %d\n255\n", IF_W, IF_H);
    if (n < 0 || n > 31)
        return 2;
    for (i = 0; i < IF_N; i++)
        if_pgm[n + i] = if_src[i];
    for (i = 0; i < IF_N; i++) {
        sum_src ^= (uint32_t)if_src[i];
        sum_src *= 16777619u;
        sum_edges ^= (uint32_t)if_edges[i];
        sum_edges *= 16777619u;
    }
    for (i = 0; i < n + IF_N; i++) {
        sum_pgm ^= (uint32_t)if_pgm[i];
        sum_pgm *= 16777619u;
    }

    printf("image_filters P5 %dx%d pgm-header %d bytes %d\n", IF_W, IF_H, n, n + IF_N);
    printf("image_filters blurred-fnv1a %08x edges-fnv1a %08x pgm-fnv1a %08x\n",
           (unsigned int)sum_src, (unsigned int)sum_edges, (unsigned int)sum_pgm);
    printf("image_filters blurred-hist");
    for (i = 0; i < 8; i++)
        printf(" %d", hist_src[i]);
    printf("\nimage_filters edges-hist");
    for (i = 0; i < 8; i++)
        printf(" %d", hist_edges[i]);
    printf("\nimage_filters strong-edges %d of %d\n", strong, IF_N);
    for (y = 0; y < IF_H / 2; y++) {
        printf("image_filters ");
        for (x = 0; x < IF_W / 2; x++) {
            int v = if_edges[y * 2 * IF_W + x * 2];
            int q = v * (int)(sizeof(ramp) - 1) / 256;
            if (q > (int)(sizeof(ramp) - 2))
                q = (int)(sizeof(ramp) - 2);
            putchar(ramp[q]);
        }
        putchar('\n');
    }
    return 0;
}
