#include <stddef.h>
/* SAFE: each scope shadows the previous x with its own independent object. */
int shadow(void) {
    int x = 1;
    { int x = 2; { int x = 3; if (x > 0) ++x; } }
    return x;
}

int main(void) { return 0; }
