/* #326: a CTL map keyed by a managed string.  Keys compare by content, the map
 * keeps its own copy of each key's text, and dropping the map hands every key
 * copy back so repeated scopes do not leak. */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/string.hp"

int main(void) {
    map<string<arena>, int, data_stack> by_arena;
    map<string<data_stack>, int, arena> by_stack;

    char word[16];
    strcpy(word, "apple");
    by_arena.insert(word, 1);
    strcpy(word, "pear");
    by_arena.insert(word, 2);
    strcpy(word, "apple");
    by_arena.insert(word, 11);
    println("size {} apple {} pear {}", by_arena.size(), by_arena.at("apple"),
            by_arena.at("pear"));
    println("has pear {} has fig {}", by_arena.contains("pear"),
            by_arena.contains("fig"));
    println("miss {}", by_arena.contains("fig"));
    println("first {} last {}", by_arena.first(), by_arena.last());
    println("remove fig {} remove pear {}", by_arena.remove("fig"),
            by_arena.remove("pear"));
    println("size {} apple {}", by_arena.size(), by_arena.at("apple"));

    by_stack.insert("beta", 3);
    by_stack.insert("alpha", 4);
    println("swapped policies size {} first {} beta {}", by_stack.size(),
            by_stack.first(), by_stack.at("beta"));

    by_arena.clear();
    println("cleared {} empty {}", by_arena.size(), by_arena.empty());

    size_t live_before = cplus_stl_pool_live;
    int round = 0;
    int short_round = 0;
    while (round < 40) {
        {
            map<string<pool>, int, data_stack> scoped;
            char name[16];
            int i = 0;
            while (i < 60) {
                snprintf(name, sizeof(name), "k%d", i);
                scoped.insert(name, i);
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
