/* StdLibs 009: deterministic RAII cleanup at scope exit (no GC, no malloc/free).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_009_raii_scope.cp -o /tmp/ex9 && /tmp/ex9
 */
#include "stdlib/ctl/vector.hp"
#include "stdlib/ctl/string.hp"

int main(void) {
    {
        vector<int, data_stack> inner;
        inner.push(1);
        inner.push(2);
        string<arena> label = "scoped";
        size_t len = inner.length();
        println("Inner {} len={}", label, len);
    }
    println("Inner scope cleaned up deterministically");
    return 0;
}
