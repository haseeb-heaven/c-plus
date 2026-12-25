#include <cplus/cplus.h>
int f(int c) { int *p = cplus_alloc(sizeof(int)); if (c) return -1; *p = 1; int v = *p; cplus_release(p); return v; }
int main(int argc, char **argv) { (void)argv; return f(argc > 1); }
