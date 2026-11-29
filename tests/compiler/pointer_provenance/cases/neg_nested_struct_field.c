#include <stdio.h>
#include "cplus/cplus.h"
struct I{int *p;}; struct O{struct I i;};
int main(void){ struct O o; int *p=cplus_new_array(int,4); o.i.p=p; o.i.p[5]=1; printf("%d\n",o.i.p[5]); cplus_release(p); return 0; }
