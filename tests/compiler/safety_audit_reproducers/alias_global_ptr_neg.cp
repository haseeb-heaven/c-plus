#include <cplus/cplus.h>
static int g_x;
static int *g_p = &g_x;
static void fill(int *dst, int *src) { *dst = *src + 1; }
int main(void) { g_x = 1; fill(&g_x, g_p); return g_x; }
