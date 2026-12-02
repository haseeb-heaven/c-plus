/* StdLibs: arena-backed string<policy> with append and format printing.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/strings.cp -o /tmp/strings
 *   /tmp/strings
 */
#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> greeting = "Hello";
    greeting.append(", C+!");
    size_t len = greeting.length();

    println("Greeting: {} (length {})", greeting, len);
    return 0;
}
