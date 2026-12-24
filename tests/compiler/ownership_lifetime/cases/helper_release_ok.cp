#include <cplus/cplus.h>
static void rel(void *p) { cplus_release(p); }
int main(void) { int *p = cplus_alloc(sizeof(int)); *p = 7; rel(p); return 0; }
