#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-core/tests/compiler/exceptions/result_fail.cp"
#include "cplus/cplus.h"
#include "/var/folders/q0/rj0k1xgn28x14thfz4gnbm5c0000gn/C/cplus-hp-4cf22d.h"
struct result_int { int ok; int value; };
static int checked_double(int input, struct result_int *out, error *why) {
    error_reset(why);
    if (input < 0) {
        error_fail(why, CPLUS_EXIT_CONVERSION, "negative input");
        out->ok = 0; out->value = -1; return STDLIB_FAIL;
    }
    out->ok = 1; out->value = input * 2; return STDLIB_OK;
}
int main(void) {
    error why = error_ctor();
    struct result_int r;
    int rc = checked_double(-7, &r, &why);
    print("bad", rc, r.ok, error_ok(&why), error_code(&why), error_category(&why), error_what(&why));
    return 0;
}
