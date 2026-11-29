#include <stdio.h>
#include "cplus/cplus.h"
struct S{int *p;};
int main(void){ struct S s; s.p=cplus_new_array(int,4); int *q=s.p+2; q[3]=1; printf("%d\n",q[3]); cplus_release(s.p); return 0; }
