#include <stdio.h>

template <typename T>
bool swap_values(T *a, T *b)
{
    T temporary = *a;
    *a = *b;
    *b = temporary;
    return true;
}

int main(void) {
    int i1 = 1, i2 = 2;
    double d1 = 1.5, d2 = 2.5;
    swap_values(&i1, &i2);
    swap_values(&d1, &d2);
    printf("i=%d,%d d=%.1f,%.1f\n", i1, i2, d1, d2);
    return 0;
}
