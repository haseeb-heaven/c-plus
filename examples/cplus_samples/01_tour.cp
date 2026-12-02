#include "gs.hp"

/* A tour of the C+ subset used by the rest of these ports: explicit widths,
 * fixed arrays with .len, checked managed allocations, small classes with
 * constructors and methods, and status-returning helpers.
 *
 * Inspired by Goose 01_tour; original C+ code. */
class Point {
    double x;
    double y;

    Point(double a, double b) {
        this->x = a;
        this->y = b;
    }

    double sum(void) {
        return this->x + this->y;
    }

    void shift(double dx, double dy) {
        this->x += dx;
        this->y += dy;
    }
};

struct Player {
    char name[16];
    struct Point pos;
    int hp;
    int alive;
};

static long long total(const int *xs, size_t n) {
    size_t i;
    long long t = 0;
    for (i = 0; i < n; i++)
        t += xs[i];
    return t;
}

/* A trailing status instead of a tuple: out is written only on success. */
static int divide(int a, int b, int *out) {
    if (b == 0)
        return GS_FAIL;
    *out = a / b;
    return GS_OK;
}

static const int *first_at_least(const int *xs, size_t n, int min) {
    size_t i;
    for (i = 0; i < n; i++)
        if (xs[i] >= min)
            return &xs[i];
    return (const int *)0;
}

int main(void) {
    int answer = 42;
    int count = 0;
    unsigned char byte = 255;
    double ratio = 0.75;
    float single = 1.5f;
    int q = -1;
    int ok = 0;
    const int *found;
    int fixed[4] = {1, 2, 3, 4};
    int zeros[8] = {0};
    managed int *grow = cplus_new_array(int, 8);
    size_t used = 0;
    size_t i;
    struct Player p;

    count += 1;
    count++;
    printf("tour answer=%d count=%d byte=%u ratio=%.2f single=%.1f yes=%d\n", answer, count,
           (unsigned)byte, ratio, (double)single, 3 > 2);

    /* Wrap at the declared width, widen into a long long, narrow with a mask. */
    printf("tour widths %u %lld %d\n", (unsigned)((byte + 1u) & 255u), (long long)byte + answer,
           answer & 255);

    fixed[0] = 10;
    for (i = 0; i < 5; i++)
        grow[used++] = (int)(i * i);
    GS_PRINT_INTS("tour fixed", fixed, fixed.len);
    printf("tour zeros=%d grow=%d total=%lld\n", zeros.len, (int)used, total(grow, used));
    printf("tour middle=%d,%d last=%d\n", grow[1], grow[2], grow[4]);

    ok = divide(7, 2, &q);
    printf("tour divide=%d status=%d\n", q, ok);
    ok = divide(1, 0, &q);
    printf("tour zero_status=%d q=%d\n", ok, q);
    found = first_at_least(grow, used, 5);
    printf("tour first_ge5=%d none=%d\n", found == (const int *)0 ? -1 : *found,
           first_at_least(grow, used, 100) == (const int *)0);

    snprintf(p.name, sizeof(p.name), "gus");
    p.pos = Point(1.0, 2.0);
    p.pos.shift(0.5, 0.5);
    p.hp = 70;
    p.alive = 1;
    printf("tour player=%s %.1f,%.1f sum=%.1f hp=%d\n", p.name, p.pos.x, p.pos.y, p.pos.sum(),
           p.hp);

    /* auto and range-for over a fixed array; the loop bound is its .len. */
    {
        long long acc = 0;
        for (auto v : fixed)
            acc += v;
        for (auto i2 = 0; i2 < fixed.len; i2++)
            acc += i2;
        printf("tour acc=%lld\n", acc);
    }
    println("tour print", fixed[0], grow[0], p.name);
    return 0;
}
