/* C+ syntax 058: stdlib string used like std::string, without any manual
 * allocation in user code.  Storage is owned internally by the class.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   TEXT Hello, world SIZE 12 CMP 0 APPEND 1
 *   FIND 7
 */
#include "cplus/cplus.h"
#include "stdlib/string.hp"

int main(void) {
    string greeting = string("Hello");
    int append_ok = greeting.append(", world") == 0;
    size_t text_size = greeting.size();
    int same_text = greeting.compare("Hello, world");
    long world_position = greeting.find("world");

    println("TEXT", greeting.c_str(), "SIZE", text_size,
            "CMP", same_text, "APPEND", append_ok);
    println("FIND", world_position);
    return 0;
}
