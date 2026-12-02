/* SafeLibs: bounds-checked memory operations (memcpy_s / memset_s / memmove_s).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/memory_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/memory_s
 *   /tmp/memory_s
 */
#include "stdlib/safe/safe_memory.h"
#include "stdlib/io.hp"

int main(void) {
    unsigned char src[4] = {1, 2, 3, 4};
    unsigned char dst[8] = {0};

    if (memcpy_s(dst, sizeof(dst), src, sizeof(src)) != 0) {
        println("memcpy_s failed");
        return 1;
    }

    if (memset_s(dst + 4, 4, 0x2A, 4) != 0) {
        println("memset_s failed");
        return 1;
    }

    if (memmove_s(dst + 2, sizeof(dst) - 2, dst, 4) != 0) {
        println("memmove_s failed");
        return 1;
    }

    println("dst[0]={} dst[2]={} dst[5]={}", (int)dst[0], (int)dst[2], (int)dst[5]);
    return 0;
}
