#include <string.h>
/* SAFE: copied bytes are capped by the destination size and NUL is restored. */
void copy_bounded(const char *src) {
    char dst[8];
    strncpy(dst, src, sizeof dst - 1u);
    dst[sizeof dst - 1u] = '\0';
}

int main(void) { return 0; }
