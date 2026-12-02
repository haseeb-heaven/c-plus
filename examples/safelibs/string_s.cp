/* SafeLibs: bounds-checked C string operations (strcpy_s / strcat_s / strnlen_s).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/string_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/string_s
 *   /tmp/string_s
 */
#include "stdlib/safe/safe_string.h"
#include "stdlib/io.hp"

int main(void) {
    char buf[32] = {0};

    if (strcpy_s(buf, sizeof(buf), "Hello") != 0) {
        println("strcpy_s failed");
        return 1;
    }
    if (strcat_s(buf, sizeof(buf), ", SafeLibs!") != 0) {
        println("strcat_s failed");
        return 1;
    }

    size_t len = strnlen_s(buf, sizeof(buf));
    println("buf='{}' len={}", buf, len);
    return 0;
}
