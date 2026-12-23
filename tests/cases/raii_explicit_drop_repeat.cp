/* Issue #288 semantics for repeated explicit destruction: a second call on the
 * same binding is a deterministic no-op in safe modes, because the first call
 * already destroyed the value.  STRICT rejects the program instead (see
 * tests/compile_fail/raii_explicit_drop_repeat.cp), so this fixture is built
 * with the default warnings-as-errors policy relaxed and pins the run-time
 * behaviour: the destructor still runs exactly once. */
#include <stdio.h>

static int drops = 0;

resource struct R {
    int id;
};

void R_drop(R *r) {
    drops++;
    printf("drop id=%d\n", r->id);
    r->id = 0;
}

int main(void) {
    { R a = {1}; R_drop(&a); R_drop(&a); }
    printf("drops=%d\n", drops);
    return 0;
}
