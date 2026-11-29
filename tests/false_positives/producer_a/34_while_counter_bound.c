#include <stddef.h>
/* SAFE: the counter is incremented on every iteration and capped by n. */
void mark(char *buf, size_t n) {
    size_t i = 0;
    while (i < n) { buf[i] = 1; ++i; }
}

int main(void) { return 0; }
