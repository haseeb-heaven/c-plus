/* SafeLibs: checked formatting and input (sprintf_s / snprintf_s / sscanf_s / printf_s).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/io_format_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/io_format_s
 *   /tmp/io_format_s
 */
#include "stdlib/safe/safe_format.h"
#include "stdlib/io.hp"

int main(void) {
    char out[48] = {0};
    int written = snprintf_s(out, sizeof(out), "item=%s count=%d", "widget", 7);
    if (written < 0) {
        println("snprintf_s failed");
        return 1;
    }

    char copy[48] = {0};
    if (sprintf_s(copy, sizeof(copy), "%s", out) < 0) {
        println("sprintf_s failed");
        return 1;
    }

    printf_s("Formatted (%d bytes): %s\n", written, copy);
    return 0;
}
