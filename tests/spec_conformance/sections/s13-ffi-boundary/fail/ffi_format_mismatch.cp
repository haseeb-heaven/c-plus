/* spec: FFI-2 -- a call-boundary diagnostic is surfaced, not dropped. */
#include <stdio.h>

int main(void) {
    int n = 1;
    printf("%s\n", n);
    return 0;
}
