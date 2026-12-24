/* Regression: a narrowing conversion inside a multiplication must close its
 * helper call before the enclosing arithmetic suffix is emitted. */
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *code = "10";
    int bits = 0;
    int freq = 3;
    bits += freq * (int)strlen(code);
    printf("%d\n", bits);
    return 0;
}
