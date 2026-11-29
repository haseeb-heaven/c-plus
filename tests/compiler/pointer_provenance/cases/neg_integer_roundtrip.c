#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(void){ int *p=malloc(16); uintptr_t u=(uintptr_t)p; int *q=(int*)u; q[5]=1; printf("%d\n",q[5]); free(p); return 0; }
