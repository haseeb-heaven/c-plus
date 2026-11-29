#include <stddef.h>
/* SAFE: the loop body executes once and the condition ends it immediately. */
int once(void) {
    size_t i = 0;
    int calls = 0;
    do { ++calls; ++i; } while (i < 1);
    return calls;
}

int main(void) { return 0; }
