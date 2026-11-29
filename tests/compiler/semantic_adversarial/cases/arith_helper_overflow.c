#include <limits.h>
static int safe_add(int a, int b){ return a + b; }
int main(void){ volatile int big = INT_MAX; return safe_add(big, 1); }
