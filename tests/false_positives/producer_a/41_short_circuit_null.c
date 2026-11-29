#include <stddef.h>
/* SAFE: && short-circuits, so the dereference is reached only when p != NULL. */
int read_if_present(const int *p) { return (p != NULL && *p > 0) ? *p : 0; }

int main(void) { return 0; }
