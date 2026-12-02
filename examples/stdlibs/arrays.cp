/* StdLibs: fixed-size array<T, N, [policy]> with bounds checking and format printing.
 *
 * Build & run (from repo root):
 *   ./build/c+ --no-werror examples/stdlibs/arrays.cp -o /tmp/arrays
 *   /tmp/arrays
 */
#include "stdlib/ctl/array.hp"

int main(void) {
    array<int, 5, stack> readings = {10, 20, 30};

    println("Length is {}", readings.length());
    println("First is {} and last is {}", readings.front(), readings.back());
    println("Array is {}", readings);
    return 0;
}
