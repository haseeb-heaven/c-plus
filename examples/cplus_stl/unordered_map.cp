/* C+ STL side by side: unordered_map
 *
 * OLD C++:
 *   std::unordered_map<std::string, int> word_counts;
 *   word_counts["alpha"] = 1;
 *   word_counts["beta"] = 2;
 *   int alpha_count = word_counts.at("alpha");
 *   word_counts.erase("alpha");
 *
 * NEW C+: (strmap is an open-addressed hash map with owned string keys)
 *   strmap word_counts = strmap();
 *   word_counts.put("alpha", 1);
 *   word_counts.put("beta", 2);
 *   int alpha_count = 0; word_counts.get("alpha", &alpha_count);
 *
 * Expected stdout (exact):
 *   SIZE 2 ALPHA 1 HASBETA 1
 *   AFTER_REMOVE 1 HASALPHA 0
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    strmap word_counts = strmap();
    word_counts.put("alpha", 1);
    word_counts.put("beta", 2);
    int alpha_count = 0;
    word_counts.get("alpha", &alpha_count);
    int has_beta = word_counts.contains("beta");
    size_t item_count = word_counts.size();
    word_counts.remove("alpha");
    println("SIZE", item_count, "ALPHA", alpha_count, "HASBETA", has_beta);
    println("AFTER_REMOVE", word_counts.size(), "HASALPHA",
            word_counts.contains("alpha"));
    return 0;
}
