/* C+_036_ErrorCategoryMessage.cp - ADVANCED: an error's stable category is
 * inferred from the exit code by set() or chosen explicitly by
 * set_category(); stdlib_category_name() renders it without a lookup table.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   CATEGORY inferred kind=memory code=107 what=out-of-memory
 *   CATEGORY explicit kind=io code=109 what=read-failed
 *   CATEGORY cleared ok=1 kind=ok
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"

int main(void) {
    error status = error();
    status.set(CPLUS_EXIT_RESOURCE, "out-of-memory");
    printf("CATEGORY inferred kind=%s code=%d what=%s\n",
           stdlib_category_name(status.category()), status.code(),
           status.what());
    status.set_category(STDLIB_CATEGORY_IO, CPLUS_EXIT_IO, "read-failed");
    printf("CATEGORY explicit kind=%s code=%d what=%s\n",
           stdlib_category_name(status.category()), status.code(),
           status.what());
    status.clear();
    printf("CATEGORY cleared ok=%d kind=%s\n", status.ok(),
           stdlib_category_name(status.category()));
    return 0;
}
