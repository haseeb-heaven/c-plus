/* StdLibs 004: arena-backed string<policy> with append, length, and format printing.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_004_strings.cp -o /tmp/ex4 && /tmp/ex4
 */
#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> greeting = "Hello";
    greeting.append(", C+!");
    size_t len = greeting.length();

    println("Greeting: {} (length {})", greeting, len);
    return 0;
}
