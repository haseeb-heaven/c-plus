#include <stdio.h>
struct S { int *p; };
static void leak(struct S *arr) { int local = 6; arr[0].p = &local; }
int main(void) {
    struct S arr[1];
    leak(arr);
    printf("%d\n", *arr[0].p);
    return 0;
}
