/* spec: FFI-1, NIM -- cplus_trusted is declared in LangFeatures.h but is not a
 * working annotation: the C compiler reports it as unknown. */
#include <stdio.h>

__attribute__((cplus_trusted)) static void poke(int *p) { *p = 1; }

int main(void) {
    int v = 0;
    poke(&v);
    printf("%d\n", v);
    return 0;
}
