#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    (void)argv;
    void *p = calloc((size_t)argc, (size_t)0x8000000000000000ull);
    printf("%s\n", p ? "nonnull" : "null");
    free(p);
    return 0;
}
