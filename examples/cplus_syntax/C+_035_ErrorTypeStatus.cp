/* C+_035_ErrorTypeStatus.cp - ADVANCED: the stdlib error type records a
 * status code, category and message while the called function returns a
 * status; a rejected length leaves the caller's output untouched.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   STATUS bad rc=-1 failed=1 code=101 category=2 what=length-too-large
 *   STATUS good rc=0 failed=0 ok=1 length=3
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"

static int accept_length(error *status_out, int requested_length) {
    status_out->clear();
    if (requested_length > 8) {
        status_out->set_category(STDLIB_CATEGORY_RANGE, CPLUS_EXIT_BOUNDS,
                                 "length-too-large");
        return STDLIB_FAIL;
    }
    return STDLIB_OK;
}

int main(void) {
    error status = error();
    int accepted_length = 3;
    int status_code = accept_length(&status, 9);
    printf("STATUS bad rc=%d failed=%d code=%d category=%d what=%s\n",
           status_code, status.failed_now(), status.code(), status.category(),
           status.what());
    status_code = accept_length(&status, 8);
    printf("STATUS good rc=%d failed=%d ok=%d length=%d\n", status_code,
           status.failed_now(), status.ok(), accepted_length);
    return 0;
}
