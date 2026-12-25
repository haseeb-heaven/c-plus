#include <cplus/cplus.h>
#include <stdio.h>
static void both(int *a, int *b) { *a = 1; *b = 2; }
int main(void) {
    int x = 0, y = 0;
    both(&x, &y);
    printf("%d %d\n", x, y);
    return 0;
}
