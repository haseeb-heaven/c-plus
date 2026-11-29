/* C+ STL side by side: unordered_map
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::unordered_map<std::string, int> word_counts;
 *   word_counts["alpha"] = 1;
 *   word_counts["beta"] = 2;
 *   int alpha_count = word_counts.at("alpha");
 *   word_counts.erase("alpha");
 *
 * NEW C+: same type noun and C++ method names; the memory policy is the
 * extra macro argument of the unordered_map(T, U, P) alias.  This compiler
 * instantiates int -> int only, so keys 1 and 2 stand in for the C++ string
 * keys; the declaration/method shape is otherwise unchanged.
 *   unordered_map(int, int, arena) word_counts;
 *   unordered_map_init(int, int, arena, word_counts);
 *   unordered_map_insert(int, int, arena, word_counts, 1, 1);
 *
 * Expected stdout (exact):
 *   SIZE 2 ALPHA 1 HASBETA 1
 *   AFTER_REMOVE 1 HASALPHA 0
 */
#include "cplus/cplus.h"
#include "stdlib/stl/unordered_map.hp"

int main(void) {
    unordered_map(int, int, arena) word_counts;
    unordered_map_init(int, int, arena, word_counts);
    unordered_map_insert(int, int, arena, word_counts, 1, 1);
    unordered_map_insert(int, int, arena, word_counts, 2, 2);
    int alpha_count = -1;
    unordered_map_get(int, int, arena, word_counts, 1, &alpha_count);
    int has_beta = unordered_map_contains(int, int, arena, word_counts, 2);
    size_t item_count = unordered_map_size(int, int, arena, word_counts);
    unordered_map_erase(int, int, arena, word_counts, 1);
    println("SIZE", item_count, "ALPHA", alpha_count, "HASBETA", has_beta);
    println("AFTER_REMOVE", unordered_map_size(int, int, arena, word_counts),
            "HASALPHA", unordered_map_contains(int, int, arena, word_counts, 1));
    unordered_map_drop(int, int, arena, word_counts);
    return 0;
}
