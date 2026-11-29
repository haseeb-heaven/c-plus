#include <stddef.h>
/* SAFE: every iteration checks both the NUL sentinel and the array capacity. */
int count_digits(const char buf[16]) {
    size_t i = 0;
    int n = 0;
    while (i < 16 && buf[i] != '\0') {
        if (buf[i] >= '0' && buf[i] <= '9') ++n;
        ++i;
    }
    return n;
}

int main(void) { return 0; }
