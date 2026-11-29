#include <stdio.h>
#include "cplus/cplus.h"
static int *identity(int *p){ return (int*)(void*)p; }
int main(void){ int *p=cplus_new_array(int,4); int *q=identity(p); q[5]=1; printf("%d\n",q[5]); cplus_release(p); return 0; }
