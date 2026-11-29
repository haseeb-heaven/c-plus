/* C+ STL side by side: unordered_map
 *
 * OLD C++:
 *   std::unordered_map<const char *, int> word_counts;
 *   word_counts["alpha"] = 1;
 *   int alpha_count = word_counts.at("alpha");
 *   word_counts.erase("alpha");
 *
 * NEW C+: the literal C+ template preserves string keys and integer values.
 * C+ hashes string contents; the literals have static storage duration.
 *   std::unordered_map<const char *, int, arena> word_counts;
 *   word_counts.set("alpha", 1);
 *
 * Expected stdout (exact):
 *   SIZE 2 ALPHA 1 HASBETA 1
 *   AFTER_REMOVE 1 HASALPHA 0
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::unordered_map<const char *, int, arena> word_counts;
    word_counts.set("alpha", 1);
    word_counts.set("beta", 2);
    int alpha_count = word_counts.get("alpha");
    int has_beta = word_counts.contains("beta");
    size_t item_count = word_counts.size();
    word_counts.erase("alpha");
    println("SIZE", item_count, "ALPHA", alpha_count, "HASBETA", has_beta);
    println("AFTER_REMOVE", word_counts.size(), "HASALPHA",
            word_counts.contains("alpha"));
    return 0;
}
