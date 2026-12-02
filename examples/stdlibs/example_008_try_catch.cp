/* StdLibs 008: try/catch exception handling on checked container bounds.
 *
 * Build & run (from repo root):
 *   ./build/c+ --no-werror examples/stdlibs/example_008_try_catch.cp -o /tmp/ex8 && /tmp/ex8
 */
#include "stdlib/ctl/array.hp"

int main(int argc, char **argv) {
    (void)argv;
    array<int, 5, arena> arr = {10, 20, 30};
    size_t idx = (size_t)argc + 9u;

    try {
        int val = arr.at(idx);
        println("Value: {}", val);
    } catch (Exception err) {
        println("Caught exception (code {}): {}", err.code, err.message);
    }

    println("Program continues, array is {}", arr);
    return 0;
}
