#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(void){ int x=7; int *p=&x; if(p) printf("%d\n", *p); else printf("0\n"); return 0; }
