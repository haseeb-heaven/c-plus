/* SafeLibs 006: drop-in hardened standard C calls via stdlib/safe/safe_c.h.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/example_006_safe_c_dropin.cp -o /tmp/ex_s6 && /tmp/ex_s6
 */
#include "stdlib/safe/safe_c.h"
#include "stdlib/io.hp"

int main(void) {
    char *buf = (char *)malloc(32);
    if (buf == NULL) return 1;

    memset(buf, 0, 32);
    strcpy(buf, "Drop-in safe C");
    println("buf='{}' tracked_bytes={}", buf, cplus_safe_ptr_size(buf));

    free(buf);
    return 0;
}
