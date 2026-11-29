/* C+ syntax 027: stdlib string used as a building block with an explicit
 * RAII drop that retires its published view.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   BUILD text=alphabetagamma size=14 append=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/string.hp"

int main(void) {
    string assembled = string("alpha");
    int append_ok = assembled.append("beta") == 0 &&
                    assembled.append("gamma") == 0;

    printf("BUILD text=%s size=%zu append=%d\n",
           assembled.c_str(), assembled.size(), append_ok);
    assembled.drop();   /* idempotent; scope exit calls drop again safely */
    return append_ok ? 0 : 1;
}
