/* C+ syntax 064: zero-argument whitespace split without templates or heap.
 * Plain C+ spelling, with no foreign-language syntax:
 *   string text = string("This is a space");
 *   vector_string words = text.split_whitespace();
 * 'vector<string>' template syntax is NOT_SUPPORTED by this compiler; the
 * C+ spelling is 'vector_string' from stdlib/vector_string.hp.  It stores a
 * fixed-capacity inline array of string values (no malloc/realloc/free).
 * words.at(index) returns a read-only string value that borrows the vector's
 * inline bytes; bind it to a local before calling c_str(), because C+ does
 * not lower a method call on a returned class value.
 * See docs/cplus/NONNULL_TYPE_DESIGN.md section 8 for design notes.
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
#include "stdlib/vector_string.hp"

int main(void) {
    string text = string("This is a space");
    vector_string words = text.split_whitespace();

    string first_word = words.at(0);
    string second_word = words.at(1);
    string third_word = words.at(2);
    string last_word = words.last();

    println("COUNT", words.len(), "EMPTY", words.is_empty(),
            "CAPACITY", words.capacity());
    println("FIRST", first_word.c_str(), "LEN", first_word.len());
    println("SECOND", second_word.c_str(), "THIRD", third_word.c_str());
    println("LAST", last_word.c_str(), "LEN", last_word.len());

    size_t total_word_bytes = 0u;
    for (size_t word_index = 0u; word_index < words.len(); word_index++) {
        string current_word = words.at(word_index);
        total_word_bytes += current_word.len();
        println("WORD", word_index, current_word.c_str(),
                current_word.len());
    }
    println("TOTAL", total_word_bytes);
    text.drop();
    words.drop();
    return 0;
}
