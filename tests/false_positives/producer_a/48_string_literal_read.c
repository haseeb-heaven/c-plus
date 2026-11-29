#include <stdio.h>
/* SAFE: string literals have static storage duration; a const pointer to one
   is read-only and must never be passed to free. */
void print_literal(void) {
    const char *s = "literal";
    printf("%s\n", s);
}

int main(void) { return 0; }
