#include <stddef.h>
/* SAFE: the callback borrows a live automatic struct and never frees it. */
struct Ctx { int base; int factor; };
typedef int (*map_fn)(int, void *);
static int scale(int x, void *ctx) {
    struct Ctx *c = (struct Ctx *)ctx;
    if (c == NULL) return 0;
    return (x + c->base) * c->factor;
}
int run(map_fn fn) { struct Ctx c = {1, 2}; return fn(3, &c); }

int main(void) { return 0; }
