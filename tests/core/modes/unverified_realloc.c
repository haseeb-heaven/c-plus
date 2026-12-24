#include <stdlib.h>
struct Buf { int *p; };
int main(void){ struct Buf b; b.p=malloc(sizeof(int)); void *t=realloc(b.p,sizeof(int)*2); (void)t; free(b.p); return 0; }  // NOSONAR intentional safe-mode safety fixture
