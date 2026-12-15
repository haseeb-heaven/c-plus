/* A struct field named `base` must not turn `uint8_t` into a pointer
 * typedef: `return 0;` from a uint8_t function is an integer, not NULL. */
#include <stdint.h>
#include <stdio.h>

typedef struct { uint8_t *base; int64_t length; } Header;

static uint8_t status(void) {
    return 0;
}

int main(void) {
    Header header = {0};
    printf("status %d base %d\n", (int)status(),
           header.base == (uint8_t *)0);
    return 0;
}
