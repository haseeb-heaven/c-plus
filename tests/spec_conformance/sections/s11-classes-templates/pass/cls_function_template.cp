/* spec: CLS-5 -- function templates are monomorphised per type argument. */
#include <stdio.h>

template <typename T> T add(T a, T b) { return a + b; }

int main(void) {
    printf("%d %.1f\n", add(1, 2), add(1.5, 2.5));
    return 0;
}
