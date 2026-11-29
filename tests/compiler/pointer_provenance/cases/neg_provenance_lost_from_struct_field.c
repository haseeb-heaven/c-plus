#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
struct S{uintptr_t u;}; int main(void){ struct S s; s.u=(uintptr_t)malloc(16); int *q=(int*)s.u; q[9]=7; printf("%d\n", q[9]); return 0; }
