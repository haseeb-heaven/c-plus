/* spec: FFI-1 -- an ordinary C library call needs no annotation. */
#include <stdio.h>
#include <string.h>

int main(void) {
    char buffer[16];
    strcpy(buffer, "hi");
    printf("len %zu text %s\n", strlen(buffer), buffer);
    return 0;
}
