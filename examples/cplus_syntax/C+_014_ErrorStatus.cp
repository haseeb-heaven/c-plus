/* C+_014_ErrorStatus.cp - ADVANCED: error type with category, code and
 * message, used with an early-return STDLIB_OK / STDLIB_FAIL status pattern.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   fail rc=-1 code=102 category=1 what=null-input
 *   ok rc=0 count=7 ok=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"

static int parse_count(error *status_out, int *count_out, const char *input) {
    status_out->clear();
    if (input == (const char *)0) {
        status_out->set_category(STDLIB_CATEGORY_INVALID,
                                 CPLUS_EXIT_NULL_POINTER, "null-input");
        return STDLIB_FAIL; /* early return: no output is written */
    }
    *count_out = 7;
    return STDLIB_OK;
}

int main(void) {
    error status = error();
    int parsed_count = -1;
    int status_code = parse_count(&status, &parsed_count, (const char *)0);
    printf("fail rc=%d code=%d category=%d what=%s\n", status_code,
           status.code(), status.category(), status.what());

    status_code = parse_count(&status, &parsed_count, "ready");
    printf("ok rc=%d count=%d ok=%d\n", status_code, parsed_count, status.ok());
    return 0;
}
