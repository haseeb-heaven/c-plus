#include <stdio.h>
#include "cplus/cplus.h"
int main(void){ int *p=cplus_new_array(int,4); int f=0; int *q=f?p:p; q[5]=1; printf("%d\n",q[5]); cplus_release(p); return 0; }
