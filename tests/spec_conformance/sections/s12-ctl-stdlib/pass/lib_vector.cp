/* spec: LIB-1, LIB-2 -- the CTL vector is imported from its .hp header and used
 * through its class spelling. */
#include <stdio.h>
#include "stdlib/vector.hp"

int main(void) {
    vector v = vector();
    v.push_back(3);
    v.push_back(4);
    printf("size %zu first %d\n", v.size(), v.at(0));
    return 0;
}
