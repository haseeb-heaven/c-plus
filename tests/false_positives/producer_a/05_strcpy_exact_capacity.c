#include <string.h>
/* SAFE: the literal (4 bytes) fits exactly in dst[8], including its NUL. */
void copy_greeting(void) {
    char dst[8];
    const char src[] = "abc";
    strcpy(dst, src);
}

int main(void) { return 0; }
