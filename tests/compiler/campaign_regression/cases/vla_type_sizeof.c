#include <stdio.h>
int main(void) {
    int n = 4;
    size_t s1 = sizeof(int[n]);
    size_t s2 = sizeof(double[n]);
    printf("%zu %zu\n", s1, s2);
    return 0;
}
