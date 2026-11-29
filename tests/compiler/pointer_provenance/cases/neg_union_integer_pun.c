#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
union U{int *p; uintptr_t u;};
int main(void){ union U x; x.u=(uintptr_t)malloc(16); x.p[5]=1; printf("%d\n",x.p[5]); free(x.p); return 0; }
