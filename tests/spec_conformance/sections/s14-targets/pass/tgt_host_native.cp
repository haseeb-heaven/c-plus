/* spec: TGT-1 -- the host target: lower to C, compile with the host compiler,
 * link, run. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    int values[2] = {20, 22};
    managed int *p = cplus_new_array(int, 2);
    p[0] = values[0];
    p[1] = values[1];
    printf("total %d\n", p[0] + p[1]);
    return 0;
}
