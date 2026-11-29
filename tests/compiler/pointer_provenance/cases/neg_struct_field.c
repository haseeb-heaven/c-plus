#include <stdio.h>
#include "cplus/cplus.h"
struct S{int *p;};
int main(void){ struct S s; s.p=cplus_new_array(int,4); s.p[5]=1; printf("%d\n",s.p[5]); cplus_release(s.p); return 0; }
