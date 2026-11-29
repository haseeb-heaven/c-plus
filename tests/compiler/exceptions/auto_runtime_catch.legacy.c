#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-core/tests/compiler/exceptions/auto_runtime_catch.cp"
#include "cplus/cplus.h"
int main(void) {
    short v = 0;
    print("start");
    try { scan(v); print("value", v); }
    catch (Exception ex) { print("caught", ex.code, ex.message); }
    print("done"); return 0;
}
