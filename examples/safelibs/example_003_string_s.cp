/* SafeLibs 003: bounds-checked C strings (strcpy_s / strcat_s / strnlen_s).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/example_003_string_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/ex_s3 && /tmp/ex_s3
 */
#include "stdlib/safe/safe_string.h"
#include "stdlib/io.hp"

int main(void) {
    char buf[32] = {0};

    if (strcpy_s(buf, sizeof(buf), "Hello") != 0) return 1;
    if (strcat_s(buf, sizeof(buf), ", SafeLibs!") != 0) return 1;

    size_t len = strnlen_s(buf, sizeof(buf));
    println("buf='{}' len={}", buf, len);
    return 0;
}
