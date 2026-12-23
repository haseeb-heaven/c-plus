#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Allocates and touches memory in a loop, and never returns: the resident
   budget is the only thing that can stop it before the wall clock.

   The loop keeps going when the allocator refuses, which is what happens on a
   host whose kernel enforces the service's address-space backstop. The pages it
   already holds stay resident and it keeps asking for more, so the run is still
   alive when the supervisor next samples the group and `memory` is the limit it
   names. Returning on a NULL instead would report that backstop as this
   program's own exit status, and whether the resident budget was credited with
   the stop would then depend on a sample landing in the few milliseconds
   between the first allocation and the exit. */
int main(void) {
    for (;;) {
        char *chunk = malloc(4 * 1024 * 1024);
        if (chunk == NULL) {
            sleep(1);
            continue;
        }
        memset(chunk, 1, 4 * 1024 * 1024);
    }
    return 0;
}
