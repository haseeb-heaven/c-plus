/* #326: the word-count program from the issue.  Counts depend only on the key
 * text, so the result does not depend on input or iteration order. */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/string.hp"

static const char *const kWords[12] = {"the", "quick", "brown", "fox", "the",
                                       "lazy", "dog", "the", "quick", "the",
                                       "dog", "fox"};

int main(void) {
    map<string<arena>, int, data_stack> counts;
    int i = 0;
    while (i < 12) {
        int seen = 0;
        if (counts.find(kWords[i], &seen)) {
            counts.insert(kWords[i], seen + 1);
        } else {
            counts.insert(kWords[i], 1);
        }
        i += 1;
    }
    println("distinct {}", counts.size());
    println("the {} quick {} brown {} fox {} lazy {} dog {}", counts.at("the"),
            counts.at("quick"), counts.at("brown"), counts.at("fox"),
            counts.at("lazy"), counts.at("dog"));
    println("stray {}", counts.contains("cat"));

    const char *keys[8];
    int found = (int)counts.keys(keys, 8u);
    int total = 0;
    i = 0;
    while (i < found) {
        total += counts.at(keys[i]);
        i += 1;
    }
    println("keys {} total {}", found, total);
    return 0;
}
