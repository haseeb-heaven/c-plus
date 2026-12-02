/* Inspired by the threaded Mandelbrot sample in the upstream Goose suite.
 * Original C+ code. The gate is headless and must be reproducible, so the
 * worker pool is modelled explicitly: rows are handed to four logical
 * workers, collected in a fixed out-of-order completion pattern, then put
 * back in row order. No OS threads, clocks or shared mutable state are used;
 * see the suite README for why this is an honest headless model.
 */
#include "gs.hp"

#define MB_W 78
#define MB_H 36
#define MB_N (MB_W * MB_H)
#define MB_MAXITER 512
#define MB_WORKERS 4

static unsigned char mb_serial[MB_N];
static unsigned char mb_arrival[MB_N];
static unsigned char mb_ordered[MB_N];
static unsigned char mb_row[MB_W];
static int mb_where[MB_H];
static int mb_deepest;

static int mb_iterate(double cx, double cy) {
    double x = 0.0;
    double y = 0.0;
    int i = 0;
    while (i < MB_MAXITER && x * x + y * y <= 4.0) {
        double nx = x * x - y * y + cx;
        y = 2.0 * x * y + cy;
        x = nx;
        i++;
    }
    if (i > mb_deepest)
        mb_deepest = i;
    return i;
}

static void mb_render_row(int y) {
    static const char ramp[] = " .:-=+*#%@";
    int x;
    for (x = 0; x < MB_W; x++) {
        double cx = -2.2 + 3.0 * (double)x / MB_W;
        double cy = -1.2 + 2.4 * (double)y / MB_H;
        int n = mb_iterate(cx, cy);
        int q;
        if (n == MB_MAXITER) {
            mb_row[x] = (unsigned char)'@';
        } else {
            q = (n * 3) % (int)(sizeof(ramp) - 1);
            mb_row[x] = (unsigned char)ramp[q];
        }
    }
}

int main(void) {
    static const int finish[MB_WORKERS] = {2, 0, 3, 1};
    int y;
    int x;
    int i;
    int wave;
    int worker;
    int done = 0;
    int same = 1;
    uint32_t sum_arrival = 2166136261u;
    uint32_t sum_ordered = 2166136261u;

    for (y = 0; y < MB_H; y++) {
        mb_render_row(y);
        for (x = 0; x < MB_W; x++)
            mb_serial[y * MB_W + x] = mb_row[x];
    }

    /* Four logical workers, rows dealt round-robin; each wave finishes in a
     * fixed scrambled order so the collection step is actually exercised. */
    for (wave = 0; wave * MB_WORKERS < MB_H; wave++) {
        for (i = 0; i < MB_WORKERS; i++) {
            worker = finish[i];
            y = wave * MB_WORKERS + worker;
            if (y >= MB_H)
                continue;
            mb_render_row(y);
            mb_where[y] = done;
            for (x = 0; x < MB_W; x++)
                mb_arrival[done * MB_W + x] = mb_row[x];
            done++;
        }
    }
    if (done != MB_H)
        return 2;
    for (y = 0; y < MB_H; y++) {
        int src = mb_where[y];
        if (src < 0 || src >= MB_H)
            return 2;
        for (x = 0; x < MB_W; x++) {
            unsigned char v = mb_arrival[src * MB_W + x];
            mb_ordered[y * MB_W + x] = v;
            if (v != mb_serial[y * MB_W + x])
                same = 0;
        }
    }
    for (i = 0; i < MB_N; i++) {
        sum_arrival ^= (uint32_t)mb_arrival[i];
        sum_arrival *= 16777619u;
        sum_ordered ^= (uint32_t)mb_ordered[i];
        sum_ordered *= 16777619u;
    }

    printf("mandelbrot grid %dx%d workers %d maxiter %d deepest %d\n", MB_W, MB_H, MB_WORKERS,
           MB_MAXITER, mb_deepest);
    printf("mandelbrot arrival-fnv1a %08x ordered-fnv1a %08x rows-match %d\n",
           (unsigned int)sum_arrival, (unsigned int)sum_ordered, same);
    for (y = 0; y < MB_H; y++) {
        printf("mandel ");
        for (x = 0; x < MB_W; x++)
            putchar((int)mb_ordered[y * MB_W + x]);
        putchar('\n');
    }
    return same ? 0 : 3;
}
