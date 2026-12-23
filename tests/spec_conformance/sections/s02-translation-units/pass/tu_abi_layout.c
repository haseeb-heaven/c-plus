/* spec: GEN-2 -- C ABI is untouched: scalar and pointer layout is the host's. */
#include <stdio.h>

struct pair { char c; long l; void *p; };

int main(void) {
    int host_int = (int)sizeof(int) * 1000 + (int)sizeof(void *);
    printf("int%d ptr%d pair%d\n", (int)sizeof(int), (int)sizeof(void *),
           (int)sizeof(struct pair));
    (void)host_int;
    return 0;
}
