#include <stdio.h>
#include "cplus/cplus.h"
int main(void){ int *p=cplus_new_array(int,4); int f=1; int *q=f?(int*)(void*)p:(int*)(void*)p; q[5]=1; printf("%d\n",q[5]); cplus_release(p); return 0; }
