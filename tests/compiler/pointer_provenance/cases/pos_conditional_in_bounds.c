#include <stdio.h>
#include "cplus/cplus.h"
int main(void){ int *p=cplus_new_array(int,4); int f=0; int *q=f?p:p; q[3]=7; printf("%d\n",q[3]); cplus_release(p); return 0; }
