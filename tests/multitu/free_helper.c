/* Sibling translation unit of the cross-TU free fixtures: the callee releases
 * the pointer it is given, which releases the caller's pointer too. */
#include <stdlib.h>

void free_it(void *p) { free(p); }
