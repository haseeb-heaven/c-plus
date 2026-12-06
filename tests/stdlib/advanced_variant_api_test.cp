/* Coverage test for advanced_variant.hp.  It defines optional_double, which
 * optional.hp also defines, so it cannot share a translation unit with the
 * other value tests; each closure stays isolated.  Real invocations only. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/advanced_variant.hp"

static int checks = 0;
static int failures = 0;
static void ck(int cond, const char *tag) {
    checks++;
    if (!cond) { failures++; printf("FAIL %s\n", tag); }
}

int main(void) {
    result_double ok = result_double_ok(2.0);
    result_double bad = result_double_fail();
    double payload = 0.0;
    optional_double some = optional_double_some(3.0);
    optional_double none = optional_double_none();
    variant_string_int vi = variant_string_int_from_int(7);
    variant_string_int vt = variant_string_int_from_text("hi");
    variant_string_int empty = variant_string_int_none();
    variant_string_int fresh = variant_string_int();
    int as_int = 0;

    ck(ok.is_ok() == 1 && ok.get(&payload) == 1 && payload == 2.0,
       "variant_result_ok");
    ck(ok.value_or(0.0) == 2.0, "variant_result_value_or");
    ok.reset();
    ck(bad.is_ok() == 0 && bad.value_or(9.0) == 9.0, "variant_result_fail");
    ck(some.has_value() == 1 && some.get(&payload) == 1 && payload == 3.0,
       "variant_optional_some");
    ck(some.value_or(0.0) == 3.0, "variant_optional_value_or");
    some.reset();
    ck(none.has_value() == 0 && none.value_or(4.0) == 4.0, "variant_optional_none");
    ck(vi.kind() == 1 && vi.as_int() == 7 && vi.get_int(&as_int) == 1 &&
       as_int == 7, "variant_from_int");
    ck(vi.value_or_text("x")[0] == 'x', "variant_value_or_text");
    vi.reset();
    ck(vi.kind() == 0, "variant_reset");
    ck(vt.kind() == 2 && vt.value_or_text("x")[0] == 'h', "variant_from_text");
    vt.reset();
    ck(empty.kind() == 0, "variant_none");
    ck(fresh.kind() == 0 && fresh.value_or_text("z")[0] == 'z',
       "variant_constructor");

    printf("ADVANCED_VARIANT_API %d %d\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
