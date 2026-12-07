#include "stdlib/safe/safe_c.h"

/* Public code frees through the checked `_s` API.  A release must end the
 * pointer's lifetime exactly like libc free(), so dereferencing it after
 * free_s() is a use-after-free the compiler must reject. */
int main(void) {
    int *item = (int *)malloc_s(sizeof(int));
    if (item == (int *)0)
        return 1;
    *item = 1;
    free_s(item);
    return *item; /* [CPLUS-LIFETIME] use-after-free refused */
}
