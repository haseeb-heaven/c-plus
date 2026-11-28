#include <string.h>
/* SAFE: both buffers have 16 bytes and the copy length is exactly 16. */
void copy_block(const unsigned char *src) {
    unsigned char dst[16];
    memcpy(dst, src, sizeof dst);
}

int main(void) { return 0; }
