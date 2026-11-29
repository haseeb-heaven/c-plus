/* C+_037_StdlibOkPattern.cp - ADVANCED: the three-way STDLIB_OK /
 * STDLIB_EOF / STDLIB_FAIL status pattern. EOF is not a failure and leaves
 * the error record clear; only FAIL sets it.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   READ 2 rc=0 ok=1
 *   READ 0 rc=1 ok=1
 *   READ -1 rc=-1 ok=0 what=negative-length
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"

static int read_next(error *status_out, int remaining_length) {
    status_out->clear();
    if (remaining_length == 0) {
        return STDLIB_EOF;
    }
    if (remaining_length < 0) {
        status_out->set(CPLUS_EXIT_NULL_POINTER, "negative-length");
        return STDLIB_FAIL;
    }
    return STDLIB_OK;
}

int main(void) {
    error status = error();
    int sample_lengths[3] = {2, 0, -1};
    int sample_index = 0;
    while (sample_index < 3) {
        int status_code = read_next(&status, sample_lengths[sample_index]);
        printf("READ %d rc=%d ok=%d", sample_lengths[sample_index],
               status_code, status.ok());
        if (!status.ok()) {
            printf(" what=%s", status.what());
        }
        printf("\n");
        sample_index++;
    }
    return 0;
}
