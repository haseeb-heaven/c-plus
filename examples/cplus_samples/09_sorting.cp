#include "gs.hp"
#include <stdlib.h>

/* Inspired by Goose 09_sorting: hand-written sorts, caller-owned scratch and
 * binary search. Original C+ code; no timing so stdout is reproducible. */
#define SORT_N 1000000
#define SORT_SAMPLE 8

static void insertion_sort(int *xs, int n) {
    int i;
    for (i = 1; i < n; i++) {
        int v = xs[i];
        int j = i;
        while (j > 0 && xs[j - 1] > v) {
            xs[j] = xs[j - 1];
            j--;
        }
        xs[j] = v;
    }
}

/* Merge [lo, hi) using tmp as caller-owned scratch, then copy back. */
static void merge_sort(int *xs, int *tmp, int lo, int hi) {
    int mid;
    int i;
    int j;
    int k;
    if (hi - lo <= 16) {
        for (i = lo; i < hi; i++)
            tmp[i] = xs[i];
        insertion_sort(tmp + lo, hi - lo);
        for (i = lo; i < hi; i++)
            xs[i] = tmp[i];
        return;
    }
    mid = lo + (hi - lo) / 2;
    merge_sort(xs, tmp, lo, mid);
    merge_sort(xs, tmp, mid, hi);
    i = lo;
    j = mid;
    k = lo;
    while (i < mid && j < hi) {
        if (xs[j] < xs[i]) {
            tmp[k++] = xs[j++];
        } else {
            tmp[k++] = xs[i++];
        }
    }
    while (i < mid)
        tmp[k++] = xs[i++];
    while (j < hi)
        tmp[k++] = xs[j++];
    for (i = lo; i < hi; i++)
        xs[i] = tmp[i];
}

/* Caller-side macros keep each array's extent visible to the checker. */
#define BS_GE_3_(a, b, c) ((a) >= (b) ? (a) : (b))
#define BSEARCH_INT(xs, n, v, out)                                                                 \
    do {                                                                                           \
        int lo_ = 0;                                                                               \
        int hi_ = (n);                                                                             \
        while (lo_ < hi_) {                                                                        \
            int mid_ = lo_ + (hi_ - lo_) / 2;                                                      \
            if ((xs)[mid_] < (v))                                                                  \
                lo_ = mid_ + 1;                                                                    \
            else                                                                                   \
                hi_ = mid_;                                                                        \
        }                                                                                          \
        (out) = lo_ < (n) && (xs)[lo_] == (v) ? lo_ : -1;                                          \
    } while (0)

#define IS_SORTED(xs, n, out)                                                                      \
    do {                                                                                           \
        int i_;                                                                                    \
        (out) = 1;                                                                                 \
        for (i_ = 1; i_ < (n); i_++) {                                                             \
            if ((xs)[i_ - 1] > (xs)[i_]) {                                                         \
                (out) = 0;                                                                         \
                break;                                                                             \
            }                                                                                      \
        }                                                                                          \
    } while (0)

static void fill_random(int *xs, int n, uint32_t seed) {
    int i;
    for (i = 0; i < n; i++)
        xs[i] = (int)gs_rand_below(&seed, 1000000);
}

struct City {
    char name[12];
    int pop;
};

static int by_pop_desc(const void *a, const void *b) {
    const struct City *x = (const struct City *)a;
    const struct City *y = (const struct City *)b;
    return (y->pop > x->pop) - (y->pop < x->pop);
}

int main(void) {
    managed int *a = cplus_new_array(int, SORT_N);
    managed int *b = cplus_new_array(int, SORT_N);
    managed int *scratch = cplus_new_array(int, SORT_N);
    int small[7] = {5, 2, 9, 1, 5, 6, 3};
    int part[9] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
    struct City cities[5];
    uint32_t seed = 1u;
    int hits = 0;
    int agree = 0;
    int i;

    insertion_sort(small, 7);
    GS_PRINT_INTS("sorting small", small, 7);
    {
        int s = 0;
        int k6 = 0, k4 = 0, k1 = 0;
        IS_SORTED(small, 7, s);
        BSEARCH_INT(small, 7, 6, k6);
        BSEARCH_INT(small, 7, 4, k4);
        BSEARCH_INT(small, 7, 1, k1);
        printf("sorting sorted=%d bsearch(6)=%d bsearch(4)=%d bsearch(1)=%d\n", s, k6, k4, k1);
    }
    insertion_sort(part + 2, 5);
    GS_PRINT_INTS("sorting range", part, 9);

    fill_random(a, SORT_N, seed);
    merge_sort(a, scratch, 0, SORT_N);
    fill_random(b, SORT_N, seed);
    qsort(b, (size_t)SORT_N, sizeof(b[0]), gs_cmp_i32);
    {
        int s = 0;
        IS_SORTED(a, SORT_N, s);
        printf("sorting million sorted=%d same=%d\n", s,
               memcmp(a, b, (size_t)SORT_N * sizeof(a[0])) == 0);
    }
    printf("sorting sample");
    for (i = 0; i < SORT_SAMPLE; i++)
        printf(" %d", a[i]);
    printf(" mid=%d last=%d\n", a[SORT_N / 2], a[SORT_N - 1]);

    for (i = 0; i < 1000; i++) {
        int v = i * 997;
        int k = 0;
        int k2 = 0;
        BSEARCH_INT(a, SORT_N, v, k);
        BSEARCH_INT(b, SORT_N, v, k2);
        if (k >= 0)
            hits++;
        if ((k >= 0) == (k2 >= 0))
            agree++;
    }
    printf("sorting hits=%d agree=%d\n", hits, agree == 1000);

    snprintf(cities[0].name, sizeof(cities[0].name), "oslo");
    cities[0].pop = 700;
    snprintf(cities[1].name, sizeof(cities[1].name), "lima");
    cities[1].pop = 9700;
    snprintf(cities[2].name, sizeof(cities[2].name), "bern");
    cities[2].pop = 130;
    snprintf(cities[3].name, sizeof(cities[3].name), "rome");
    cities[3].pop = 2800;
    snprintf(cities[4].name, sizeof(cities[4].name), "riga");
    cities[4].pop = 600;
    qsort(cities, 5, sizeof(cities[0]), by_pop_desc);
    for (i = 0; i < 5; i++)
        printf("sorting city %s %d\n", cities[i].name, cities[i].pop);
    {
        int ci;
        for (ci = 1; ci < 5; ci++) {
            struct City v = cities[ci];
            int j = ci;
            while (j > 0 && cities[j - 1].name[0] > v.name[0]) {
                cities[j] = cities[j - 1];
                j--;
            }
            cities[j] = v;
        }
    }
    for (i = 0; i < 5; i++)
        printf("sorting initial %s %d\n", cities[i].name, cities[i].pop);
    return 0;
}
