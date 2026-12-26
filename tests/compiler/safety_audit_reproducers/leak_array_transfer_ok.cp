#include <cplus/cplus.h>
#include <stdio.h>
static int *g_arr[2];
int fill(void) {
    int *p = cplus_alloc(sizeof(int));
    if (!p) return -1;
    *p = 5;
    g_arr[0] = p;
    return 0;
}
int main(void) {
    fill();
    printf("%d\n", *g_arr[0]);
    return 0;
}
