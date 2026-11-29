#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
union U{int *p; uintptr_t u;};
int main(void){ int *p=malloc(16); union U x; x.u=(uintptr_t)p; x.p[5]=1; printf("%d\n",x.p[5]); free(p); return 0; }
