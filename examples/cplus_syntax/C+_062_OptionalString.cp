/* C+ syntax 062: checked optional<std::string> equivalent.  The C+ variant
 * owns a stdlib string; value() / value_or() return a borrowed const char*.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   NAME 1 Haseeb Haseeb
 *   BLANK 0 anonymous
 *   COPY Haseeb
 *   RESET 0 0
 */
#include "cplus/cplus.h"
#include "stdlib/optional.hp"

int main(void) {
    optional_string user_name = optional_string_present("Haseeb");
    optional_string blank_name = optional_string_absent();

    println("NAME", user_name.has_value(), user_name.value(),
            user_name.value_or("anonymous"));
    println("BLANK", blank_name.has_value(), blank_name.value_or("anonymous"));

    string copied_name = user_name.copy_value();
    println("COPY", copied_name.c_str());
    copied_name.drop();

    user_name.reset();
    blank_name.reset();
    println("RESET", user_name.has_value(), blank_name.has_value());
    return 0;
}
