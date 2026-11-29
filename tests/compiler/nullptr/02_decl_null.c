/* The C spelling NULL from <stddef.h> must still work unchanged. */
#include <stddef.h>
#include <stdio.h>

int main(void) {
    int *p = NULL;
    printf("%s\n", p == NULL ? "DECL_NULL_OK" : "DECL_NULL_BAD");
    return p == NULL ? 0 : 1;
}
