/* StdLibs 002: fixed-size array<T, N, [policy]> with bounds checking and format printing.
 *
 * Build & run (from repo root):
 *   ./build/c+ --no-werror examples/stdlibs/example_002_arrays.cp -o /tmp/ex2 && /tmp/ex2
 */
#include "stdlib/ctl/array.hp"

int main(void) {
    array<int, 5, stack> readings = {10, 20, 30};

    println("Length is {}", readings.length());
    println("First is {} and last is {}", readings.front(), readings.back());
    println("Array is {}", readings);
    return 0;
}
