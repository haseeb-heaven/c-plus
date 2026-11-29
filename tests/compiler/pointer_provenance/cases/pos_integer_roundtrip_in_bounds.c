#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(void){ int *p=malloc(16); uintptr_t u=(uintptr_t)p; int *q=(int*)u; q[3]=7; printf("%d\n",q[3]); free(p); return 0; }
