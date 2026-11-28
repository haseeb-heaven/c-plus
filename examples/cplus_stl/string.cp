/* C+ STL side by side: string
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::string greeting = "Hello";
 *   greeting.append(", world");
 *   int same_text = greeting == "Hello, world";
 *   size_t word_position = greeting.find("world");
 *
 * NEW C+: same type noun and C++ method names.  C+ has no namespaces or
 * templates, so the arena policy is selected by the constructor macro
 * string_arena(TEXT) from stdlib/string_policy.hp; storage is a DataStack
 * bump with no per-string heap malloc.
 *   string greeting = string_arena("Hello");
 *   greeting.append(", world");
 *   int same_text = greeting.compare("Hello, world") == 0;
 *
 * Expected stdout (exact):
 *   TEXT Hello, world SIZE 12
 *   SAME 1 FIND 7
 */
#include "cplus/cplus.h"
#include "stdlib/string_policy.hp"

int main(void) {
    string greeting = string_arena("Hello");
    greeting.append(", world");
    size_t text_size = greeting.size();
    int same_text = greeting.compare("Hello, world") == 0;
    long word_position = greeting.find("world");
    println("TEXT", greeting.c_str(), "SIZE", text_size);
    println("SAME", same_text, "FIND", word_position);
    return 0;
}
