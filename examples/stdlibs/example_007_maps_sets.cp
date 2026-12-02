/* StdLibs 007: map<K, V, policy>, set<T, policy>, unordered_map, and unordered_set.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_007_maps_sets.cp -o /tmp/ex7 && /tmp/ex7
 */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/set.hp"

int main(void) {
    map<int, int, arena> scores;
    scores.insert({1, 95});
    scores.insert({2, 88});

    set<int, arena> tags;
    tags.insert(10);
    tags.insert(20);

    unordered_map<int, int, data_stack> fast_map;
    fast_map.insert({7, 777});

    println("User 1={}, has tag 10={}, fast[7]={}",
            scores.at(1), tags.contains(10), fast_map.at(7));
    return 0;
}
