/* spec: DEC-8 -- .len() is not a call; it is a property of arrays and
 * managed allocations only. */
#include <stdio.h>

struct S { int v; };

int main(void) {
    struct S s;
    printf("%d\n", s.len());
    return 0;
}
