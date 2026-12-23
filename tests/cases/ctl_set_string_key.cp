/* #326: a CTL set of managed strings.  Membership, duplicates and ordering are
 * decided by string content, and the set owns one copy of each element's text. */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/string.hp"

int main(void) {
    set<string<arena>, data_stack> words;
    set<string<data_stack>, arena> swapped;

    char word[16];
    strcpy(word, "beta");
    println("insert beta {}", words.insert(word));
    strcpy(word, "alpha");
    println("insert alpha {}", words.insert(word));
    strcpy(word, "beta");
    println("insert beta again {}", words.insert(word));
    println("size {} first {} last {}", words.size(), words.first(), words.last());
    println("has alpha {} has gamma {}", words.contains("alpha"),
            words.contains("gamma"));
    println("remove gamma {} remove beta {}", words.remove("gamma"),
            words.remove("beta"));
    println("size {}", words.size());
    println("find alpha {}", words.find("alpha"));

    swapped.insert("zulu");
    swapped.insert("alpha");
    println("swapped size {} first {} last {}", swapped.size(), swapped.first(),
            swapped.last());

    words.clear();
    println("cleared {} empty {}", words.size(), words.empty());

    size_t live_before = cplus_stl_pool_live;
    int round = 0;
    int short_round = 0;
    while (round < 40) {
        {
            set<string<pool>, data_stack> scoped;
            char name[16];
            int i = 0;
            while (i < 60) {
                snprintf(name, sizeof(name), "k%d", i);
                scoped.insert(name);
                scoped.insert(name);
                i += 1;
            }
            if (scoped.size() != 60u) short_round += 1;
        }
        round += 1;
    }
    int recycled = (cplus_stl_pool_live - live_before) <= 120u ? 1 : 0;
    println("rounds 40 short {} copies recycled {}", short_round, recycled);
    return 0;
}
