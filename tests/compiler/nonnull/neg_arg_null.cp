#include <stddef.h>
static void takes(int *p) { (void)p; }
int main(void) { takes(NULL); return 0; }
