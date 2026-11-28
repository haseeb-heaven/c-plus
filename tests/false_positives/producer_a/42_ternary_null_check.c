#include <stddef.h>
/* SAFE: the condition guards the dereference in both ternary branches. */
int value_or_zero(const int *p) { return p != NULL ? *p : 0; }

int main(void) { return 0; }
