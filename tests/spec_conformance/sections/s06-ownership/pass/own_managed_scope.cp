/* spec: OWN-5 -- a managed allocation is released at scope exit with no
 * explicit cplus_release. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    managed int *p = cplus_new_array(int, 2);
    p[0] = 1;
    p[1] = 2;
    printf("%d %d %zu\n", p[0], p[1], (size_t)p.len);
    return 0;
}
