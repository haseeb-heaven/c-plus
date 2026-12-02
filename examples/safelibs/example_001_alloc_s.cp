/* SafeLibs 001: tracked heap allocation with malloc_s / calloc_s / realloc_s / free_s.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/example_001_alloc_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/ex_s1 && /tmp/ex_s1
 */
#include "stdlib/safe/safe_alloc.h"
#include "stdlib/io.hp"

int main(void) {
    int *nums = (int *)calloc_s(4, sizeof(int));
    if (nums == NULL) {
        println("calloc_s failed");
        return 1;
    }

    nums[0] = 10;
    nums[1] = 20;
    nums[2] = 30;
    nums[3] = 40;
    println("Allocated {} ints ({} bytes)", cplus_safe_ptr_count(nums), cplus_safe_ptr_size(nums));

    int *grown = (int *)realloc_s(nums, 6 * sizeof(int));
    if (grown == NULL) {
        free_s(nums);
        return 1;
    }
    grown[4] = 50;
    grown[5] = 60;
    println("Grown to {} bytes, last={}", cplus_safe_ptr_size(grown), grown[5]);

    free_s(grown);
    return 0;
}
