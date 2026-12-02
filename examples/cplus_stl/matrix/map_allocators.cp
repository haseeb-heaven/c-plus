/* C+ STL Allocator Matrix: map<K, V> (ordered & type::unordered) across default, arena, pool,
 * datastack. Expected stdout: MAP_MATRIX_OK
 */
#include "stdlib/cplus_stl/map.hp"

int main(void) {
    map<string, int> ordered;
    ordered.insert({"Alice", 25});
    ordered.insert({"Bob", 30});
    int age = ordered.at("Alice");
    bool found = ordered.contains("Bob");
    ordered.erase("Alice");
    if (age != 25 || !found || ordered.size() != 1u)
        return 1;
    ordered.clear();

    map<string, int, type::unordered> hashed;
    hashed.insert({"Alice", 25});
    hashed.insert({"Bob", 30});
    int hashed_age = hashed.at("Alice");
    hashed.erase("Bob");
    if (hashed_age != 25 || hashed.size() != 1u || hashed.contains("Bob"))
        return 2;
    hashed.clear();

    map<string, int, arena> ma;
    ma.insert({"k", 1});
    map<string, int, pool> mp;
    mp.insert({"k", 2});
    map<string, int, datastack> md;
    md.insert({"k", 3});
    map<string, int, type::unordered, arena> mua;
    mua.insert({"k", 4});
    map<string, int, type::unordered, pool> mup;
    mup.insert({"k", 5});
    map<string, int, type::unordered, datastack> mud;
    mud.insert({"k", 6});

    if (ma.at("k") != 1 || mp.at("k") != 2 || md.at("k") != 3 || mua.at("k") != 4 ||
        mup.at("k") != 5 || mud.at("k") != 6)
        return 3;

    println("MAP_MATRIX_OK");
    return 0;
}
