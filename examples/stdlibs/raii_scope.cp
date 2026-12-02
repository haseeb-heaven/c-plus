/* StdLibs: deterministic RAII cleanup at scope exit (no GC, no malloc/free).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/raii_scope.cp -o /tmp/raii_scope
 *   /tmp/raii_scope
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
