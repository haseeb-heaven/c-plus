#include <string.h>
/* SAFE: strlen gives the exact sentinel-free length, so i < n stays in bounds. */
int sum_bytes(const char *s) {
    size_t n = strlen(s);
    int sum = 0;
    for (size_t i = 0; i < n; ++i) sum += (unsigned char)s[i];
    return sum;
}

int main(void) { return 0; }
