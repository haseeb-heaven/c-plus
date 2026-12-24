#include <stdio.h>
int main(void) {
    int n = 5;
    int a[n];
    for (int i = 0; i < n; i++) a[i] = i + 1;
    printf("%zu %zu %d\n", sizeof a, sizeof(a), a[4]);
    return 0;
}
