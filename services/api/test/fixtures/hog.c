#include <stdlib.h>
#include <string.h>

/* Allocates and touches memory in a loop, and never returns: the resident
   budget is the only thing that can stop it before the wall clock. */
int main(void) {
    for (;;) {
        char *chunk = malloc(4 * 1024 * 1024);
        if (chunk == NULL) {
            return 3;
        }
        memset(chunk, 1, 4 * 1024 * 1024);
    }
    return 0;
}
