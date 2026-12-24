/* Independent modern-C port of the "memory" the inspiration language sample workload.
 * C11, no the inspiration language source copied. See proof/modern_c_ports/README.md. */
#include "common.h"

int main(void) {
    unsigned char *arena = (unsigned char *)malloc(256);
    size_t used = 0;
    int i;
    if (!arena) return 1;
    for (i = 0; i < 8; ++i) {
        int *p = (int *)(arena + used);
        *p = i * i;
        used += sizeof(int);
    }
    CHECK("memory_bump", used == 8u * sizeof(int));
    printf("memory last %d\n", ((int *)arena)[7]);
    free(arena); report("MEMORY"); return fails;
}
