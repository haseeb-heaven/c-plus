#include <stdlib.h>
/* SAFE: the switch selects a value; the single free runs once on every path. */
int choose(int k) {
    int v = 0;
    switch (k) {
        case 1: v = 1; break;
        case 2: v = 2; break;
        default: v = 3; break;
    }
    int *p = malloc(sizeof(*p));
    if (p == NULL) return v;
    *p = v;
    v = *p;
    free(p);
    return v;
}

int main(void) { return 0; }
