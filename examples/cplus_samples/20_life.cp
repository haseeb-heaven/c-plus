#include "gs.hp"

/* Inspired by Goose 20_life: two byte grids swap roles so no cell is copied.
 * Original C+ code; fixed-size grids keep every index check statically known. */
#define W 12
#define H 8
#define CELLS (W * H)
#define WIDE_W 64
#define WIDE_H 32
#define WIDE_CELLS (WIDE_W * WIDE_H)

static unsigned char small_a[CELLS];
static unsigned char small_b[CELLS];
static unsigned char wide_a[WIDE_CELLS];
static unsigned char wide_b[WIDE_CELLS];

static int neighbours_small(int x, int y) {
    int n = 0;
    int dy;
    int dx;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            int nx;
            int ny;
            if (dx == 0 && dy == 0)
                continue;
            nx = (x + dx + W) % W;
            ny = (y + dy + H) % H;
            n += small_a[ny * W + nx];
        }
    }
    return n;
}

static int neighbours_wide(int x, int y) {
    int n = 0;
    int dy;
    int dx;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            int nx;
            int ny;
            if (dx == 0 && dy == 0)
                continue;
            nx = (x + dx + WIDE_W) % WIDE_W;
            ny = (y + dy + WIDE_H) % WIDE_H;
            n += wide_a[ny * WIDE_W + nx];
        }
    }
    return n;
}

static void step_small(void) {
    int y;
    int x;
    for (y = 0; y < H; y++) {
        for (x = 0; x < W; x++) {
            int i = y * W + x;
            int n = neighbours_small(x, y);
            small_b[i] = (unsigned char)(n == 3 || (small_a[i] == 1 && n == 2) ? 1 : 0);
        }
    }
}

static void step_wide(void) {
    int y;
    int x;
    for (y = 0; y < WIDE_H; y++) {
        for (x = 0; x < WIDE_W; x++) {
            int i = y * WIDE_W + x;
            int n = neighbours_wide(x, y);
            wide_b[i] = (unsigned char)(n == 3 || (wide_a[i] == 1 && n == 2) ? 1 : 0);
        }
    }
}

static void show_small(void) {
    int y;
    int x;
    for (y = 0; y < H; y++) {
        printf("life ");
        for (x = 0; x < W; x++)
            putchar(small_a[y * W + x] == 1 ? '#' : '.');
        putchar('\n');
    }
}

static void show_wide(void) {
    int y;
    int x;
    for (y = 0; y < WIDE_H; y++) {
        printf("life ");
        for (x = 0; x < WIDE_W; x++)
            putchar(wide_a[y * WIDE_W + x] == 1 ? '#' : '.');
        putchar('\n');
    }
}

static int pop_small(void) {
    int i;
    int p = 0;
    for (i = 0; i < CELLS; i++)
        p += small_a[i];
    return p;
}

static int pop_wide(void) {
    int i;
    int p = 0;
    for (i = 0; i < WIDE_CELLS; i++)
        p += wide_a[i];
    return p;
}

int main(void) {
    uint32_t seed = 2024u;
    int cells[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    int scratch[CELLS] = {0};
    int i;
    int round;
    int x;

    for (i = 0; i < 5; i++)
        small_a[cells[i][1] * W + cells[i][0]] = 1;
    for (x = 8; x <= 10; x++)
        small_a[5 * W + x] = 1;

    for (round = 0; round < 3; round++) {
        printf("life generation %d population %d\n", round * 2, pop_small());
        show_small();
        step_small();
        for (i = 0; i < CELLS; i++) {
            scratch[i] = small_a[i];
            small_a[i] = small_b[i];
            small_b[i] = (unsigned char)scratch[i];
        }
        printf("life generation %d population %d\n", round * 2 + 1, pop_small());
        show_small();
        step_small();
        for (i = 0; i < CELLS; i++) {
            scratch[i] = small_a[i];
            small_a[i] = small_b[i];
            small_b[i] = (unsigned char)scratch[i];
        }
    }

    for (i = 0; i < WIDE_CELLS; i++)
        wide_a[i] = (unsigned char)(gs_rand_below(&seed, 4) == 0 ? 1 : 0);
    printf("life soup %d alive at start\n", pop_wide());
    for (round = 0; round < 100; round++) {
        step_wide();
        for (i = 0; i < WIDE_CELLS; i++) {
            int t = wide_a[i];
            wide_a[i] = wide_b[i];
            wide_b[i] = (unsigned char)t;
        }
        step_wide();
        for (i = 0; i < WIDE_CELLS; i++) {
            int t = wide_a[i];
            wide_a[i] = wide_b[i];
            wide_b[i] = (unsigned char)t;
        }
    }
    printf("life soup %d alive after 200 generations\n", pop_wide());
    show_wide();
    return 0;
}
