/* C+_010_SafetyModes.cp - ADVANCED: stdlib .hp RAII plus error-return
 * pattern with the error type and STDLIB_OK / STDLIB_FAIL.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   SAFE fail rc=-1 code=101 category=5 what=refused
 *   SAFE ok rc=0 ok=1 text=alpha size=5
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/string.hp"

static int make_label(error *e, string *out, int allow) {
    e->clear();
    if (!allow) {
        e->set(CPLUS_EXIT_BOUNDS, "refused");
        return STDLIB_FAIL;
    }
    *out = string("alpha");
    return STDLIB_OK;
}

int main(void) {
    error e = error();
    string label;
    int rc = make_label(&e, &label, 0);
    printf("SAFE fail rc=%d code=%d category=%d what=%s\n",
           rc, e.code(), e.category(), e.what());
    rc = make_label(&e, &label, 1);
    printf("SAFE ok rc=%d ok=%d text=%s size=%zu\n",
           rc, e.ok(), label.c_str(), label.size());
    label.drop();
    return 0;
}
