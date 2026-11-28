#include <stdlib.h>
/* SAFE: a static cache pointer is initialized once and read; process-lifetime
   caches are intentionally not freed before main returns. */
static int *cache;
int cached_value(void) {
    if (cache == NULL) {
        int *p = malloc(sizeof(*p));
        if (p == NULL) return 0;
        *p = 11;
        cache = p;
    }
    return *cache;
}

int main(void) { return 0; }
