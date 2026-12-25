#include "cplus/cplus.h"
#include <stdio.h>
resource struct R { int id; };
void R_drop(R *r) { if (r->id) { printf("D%d ", r->id); r->id = 0; } }
int main(void) {
    try {
        R a = {1};
        R_drop(&a);
        throw "boom";
    } catch (Exception e) {
        printf("caught\n");
    }
    return 0;
}
