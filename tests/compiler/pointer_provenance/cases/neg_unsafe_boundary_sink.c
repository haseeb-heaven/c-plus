#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
extern void cplus_unverified_sink(void *p);
int main(void){ int v=7; cplus_unverified_sink(&v); return 0; }
