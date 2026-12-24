#include <cplus/cplus.h>
extern void *saved;
static void rel(void *p) { cplus_release(p); }
int main(void) { rel(saved); return 0; }
