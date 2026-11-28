#include <stdio.h>
/* SAFE: all accesses are to named fields of a live automatic struct object. */
struct Pair { int key; int value; };
int pair_sum(void) {
    struct Pair p;
    p.key = 1;
    p.value = 2;
    printf("%d\n", p.key + p.value);
    return p.key + p.value;
}

int main(void) { return 0; }
