#include <stdio.h>
static void one(int n) {
    int a[n];
    for (int i = 0; i < n; i++) a[i] = i;
    printf("%d %zu %zu %d\n", n, sizeof a, sizeof(a), a[n - 1]);
}
int main(void) {
    one(1); one(3); one(5); one(7);
    return 0;
}
