#include <stdio.h>
static int div10(int d){ if (d == 0) return -1; return 10 / d; }
int main(void){ printf("%d\n", div10(2)); return 0; }
