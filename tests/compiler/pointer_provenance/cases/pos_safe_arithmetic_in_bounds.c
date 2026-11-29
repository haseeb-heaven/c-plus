#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(void){ int a[4]={0}; int *p=a+3; *p=7; printf("%d\n", *p); return 0; }
