/* C+ STL side by side: string
 *
 * OLD C++:
 *   std::string greeting = "Hello";
 *   greeting.append(", world");
 *   size_t word_position = greeting.find("world");
 *
 * NEW C+: the literal C+ template adds arena storage. Segmented growth keeps
 * existing character addresses stable and uses no process heap.
 *   std::string<arena> greeting = "Hello";
 *   greeting.append(", world");
 *
 * Expected stdout (exact):
 *   TEXT Hello, world SIZE 12
 *   SAME 1 FIND 7
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::string<arena> greeting = "Hello";
    greeting.append(", world");
    size_t text_size = greeting.size();
    int same_text = greeting.compare("Hello, world") == 0;
    long word_position = greeting.find("world");
    println("TEXT", greeting.c_str(), "SIZE", text_size);
    println("SAME", same_text, "FIND", word_position);

    std::string<arena> growing = "A";
    const char *anchor = growing.c_str();
    size_t i = 0u;
    while (i < 64u) {
        growing.push('B');
        ++i;
    }
    return anchor == growing.c_str() ? 0 : 1;
}
