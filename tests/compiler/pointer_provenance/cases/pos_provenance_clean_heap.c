#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(void){ int *p=malloc(16); p[3]=7; printf("%d\n", p[3]); free(p); return 0; }
