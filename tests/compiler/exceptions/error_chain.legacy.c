#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-core/tests/compiler/exceptions/error_chain.cp"
#include "cplus/cplus.h"
#include "/var/folders/q0/rj0k1xgn28x14thfz4gnbm5c0000gn/C/cplus-hp-9ae03d.h"
static int leaf(int input, error *why) {
    if (input <= 0) { error_fail(why, CPLUS_EXIT_IO, "leaf refused input"); return STDLIB_FAIL; }
    return STDLIB_OK;
}
static int middle(int input, error *why) {
    int rc = leaf(input, why);
    if (rc != STDLIB_OK) return rc;
    return leaf(input + 1, why);
}
static int top(int input, error *why) { return middle(input, why); }
int main(void) {
    error why = error_ctor();
    int rc = top(0, &why);
    print("top", rc, error_ok(&why), error_code(&why), error_category(&why), error_what(&why));
    return 0;
}
