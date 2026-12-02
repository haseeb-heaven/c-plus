/* StdLibs: ordered map<K, V, policy> and set<T, policy>.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/maps_sets.cp -o /tmp/maps_sets
 *   /tmp/maps_sets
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

    println("User 1 score: {}, has tag 10: {}", scores.at(1), tags.contains(10));
    return 0;
}
