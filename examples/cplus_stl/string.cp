/* C+ STL side by side: string
 *
 * OLD C++:
 *   std::string greeting = "Hello";
 *   greeting.append(", world");
 *   int same_text = greeting == "Hello, world";
 *   size_t word_position = greeting.find("world");
 *
 * NEW C+:
 *   string greeting = string("Hello");
 *   greeting.append(", world");
 *   int same_text = greeting.equals("Hello, world");
 *   long word_position = greeting.find("world");
 *
 * Expected stdout (exact):
 *   TEXT Hello, world SIZE 12
 *   SAME 1 FIND 7
 */
#include "cplus/cplus.h"
#include "stdlib/string.hp"

int main(void) {
    string greeting = string("Hello");
    greeting.append(", world");
    size_t text_size = greeting.size();
    int same_text = greeting.equals("Hello, world");
    long word_position = greeting.find("world");
    println("TEXT", greeting.c_str(), "SIZE", text_size);
    println("SAME", same_text, "FIND", word_position);
    return 0;
}
