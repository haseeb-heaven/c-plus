/* C+ syntax 029: stdlib file handle RAII - an owned temp file closes on
 * drop while a borrowed stdout handle stays open.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   FILE open=1 wrote=1 read=0 text=hello closed=1
 *   BORROW stdout_open=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/file.hp"

int main(void) {
    error status = error();
    file journal = file_temp(&status);
    FILE *borrowed_stream;
    char line[32] = {0};
    int open_ok = journal.is_open();
    int wrote_ok = journal.write("hello");
    int read_rc = 0;
    int closed_ok = 0;

    journal.flush(&status);
    journal.seek(0L, SEEK_SET, &status);
    read_rc = journal.read_line(line, sizeof(line), &status);
    journal.drop();                       /* owned stream is closed here */
    closed_ok = journal.close(&status) == STDLIB_FAIL;

    printf("FILE open=%d wrote=%d read=%d text=%s closed=%d\n",
           open_ok, wrote_ok, read_rc, line, closed_ok);

    file console = file_borrow(stdout);
    borrowed_stream = console.native();
    console.drop();                       /* borrow must not close stdout */
    printf("BORROW stdout_open=%d\n", borrowed_stream == stdout);
    return 0;
}
