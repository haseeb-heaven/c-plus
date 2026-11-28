/* C+ syntax 064: zero-argument whitespace split without templates or heap.
 * Plain C+ spelling, with no foreign-language syntax:
 *   string text = string("This is a space");
 *   string_words words = text.split_whitespace();
 * Words are borrowed views reached with words.len() / words.at(index);
 * The spelling words.at(0).c_str() is NOT_SUPPORTED here: C+ does not lower
 * a method call on a returned class value.  Use words.c_str(0), or bind the
 * view first with string_view first_word = words.at(0).
 * See docs/cplus/NONNULL_TYPE_DESIGN.md for related design notes.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   COUNT 4 EMPTY 0 CAPACITY 16
 *   FIRST This LEN 4
 *   SECOND is THIRD a
 *   LAST space LEN 5
 *   WORD 0 This 4
 *   WORD 1 is 2
 *   WORD 2 a 1
 *   WORD 3 space 5
 *   TOTAL 12
 */
#include "cplus/cplus.h"
#include "stdlib/string.hp"

int main(void) {
    string text = string("This is a space");
    string_words words = text.split_whitespace();

    string_view first_word = words.at(0);
    string_view last_word = words.last();

    println("COUNT", words.len(), "EMPTY", words.is_empty(),
            "CAPACITY", words.capacity());
    println("FIRST", words.c_str(0), "LEN", first_word.len());
    println("SECOND", words.c_str(1), "THIRD", words.c_str(2));
    println("LAST", words.c_str(words.len() - 1), "LEN", last_word.len());

    size_t total_word_bytes = 0u;
    for (size_t word_index = 0u; word_index < words.len(); word_index++) {
        string_view current_word = words.at(word_index);
        total_word_bytes += current_word.len();
        println("WORD", word_index, words.c_str(word_index),
                current_word.len());
    }
    println("TOTAL", total_word_bytes);
    text.drop();
    return 0;
}
