#include <stdio.h>
static int pick(int i) {
    int v[3] = {10, 20, 30};
    return v[i];
}
int main(void) {
    printf("%d\n", pick(1));
    return 0;
}
