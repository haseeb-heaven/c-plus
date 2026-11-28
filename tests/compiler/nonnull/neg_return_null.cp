#include <stddef.h>
static int *bad(void) { return NULL; }
int main(void) { return bad() != 0; }
