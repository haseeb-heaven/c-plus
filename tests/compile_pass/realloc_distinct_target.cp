#include "stdlib/safe/safe_c.h"

/* The canonical safe realloc pattern: reallocate into a DISTINCT variable and
 * free the original on failure.  The original pointer is preserved when
 * realloc returns NULL, so this is correct and must compile with no
 * [CPLUS-ALIAS] "realloc result and original pointer" warning.
 *
 * `realloc` here is the safe_c.h macro redirect to realloc_s, so this also
 * guards the macro-expansion location handling: the alias detector must scan
 * the real call site, not the header the macro expands from. */
int main(void) {
    unsigned char *buf;
    unsigned char *grown;
    buf = (unsigned char *)malloc(8);
    if (!buf)
        return 1;
    grown = (unsigned char *)realloc(buf, 16);
    if (!grown) {
        free(buf);
        return 1;
    }
    buf = grown;
    buf[15] = 0;
    free(buf);
    return 0;
}
