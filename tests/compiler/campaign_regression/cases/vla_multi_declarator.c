#include <stdio.h>
int main(void) {
    int n = 5, a[n];
    a[0] = 7;
    printf("%zu %d\n", sizeof a, a[0]);
    return 0;
}
