/* Passing both null spellings to a pointer parameter that accepts NULL. */
#include <stddef.h>
#include <stdio.h>

/* The parameter is nullable: NULL means "no value". */
static int read_optional(const int *maybe) {
    return maybe == NULL ? -1 : *maybe;
}

int main(void) {
    int value = 42;
    if (read_optional(nullptr) != -1) return 1;
    if (read_optional(NULL) != -1) return 1;
    if (read_optional(&value) != 42) return 1;
    puts("NULLABLE_PARAM_OK");
    return 0;
}
