#include <cplus/cplus.h>
static void fill(int *dst, int *src) { *dst = *src + 1; }
int main(void) { int arr[2] = {1, 2}; fill(&arr[0], &arr[0]); return arr[0]; }
