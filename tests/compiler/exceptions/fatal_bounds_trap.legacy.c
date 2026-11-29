#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-core/tests/compiler/exceptions/fatal_bounds_trap.cp"
#include "cplus/cplus.h"
int main(void) {
    int a[4] = {1, 2, 3, 4};
    int i = 0;
    print("idx"); scan(i); print(a[i]);
    return 0;
}
