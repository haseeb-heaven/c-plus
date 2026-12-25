#include <cplus/cplus.h>
int f(int c) { int *p = cplus_alloc(sizeof(int)); switch (c) { case 0: *p = 1; break; default: return 0; } int v = *p; cplus_release(p); return v; }
int main(int argc, char **argv) { (void)argv; return f(argc); }
