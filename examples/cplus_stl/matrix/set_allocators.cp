/* C+ STL Allocator Matrix: set<T> (ordered & type::unordered) across default, arena, pool,
 * datastack. Expected stdout: SET_MATRIX_OK
 */
#include "stdlib/cplus_stl/set.hp"

int main(void) {
    set<int> ordered;
    ordered.insert(30);
    ordered.insert(10);
    ordered.insert(20);
    ordered.insert(20);
    bool found = ordered.contains(20);
    ordered.erase(10);
    if (!found || ordered.size() != 2u || ordered.first() != 20)
        return 1;
    ordered.clear();

    set<int, type::unordered> hashed;
    hashed.insert(30);
    hashed.insert(10);
    hashed.insert(20);
    bool hash_found = hashed.contains(20);
    hashed.erase(10);
    if (!hash_found || hashed.size() != 2u || hashed.contains(10))
        return 2;
    hashed.clear();

    set<int, arena> sa;
    sa.insert(1);
    set<int, pool> sp;
    sp.insert(2);
    set<int, datastack> sd;
    sd.insert(3);
    set<int, type::unordered, arena> sua;
    sua.insert(4);
    set<int, type::unordered, pool> sup;
    sup.insert(5);
    set<int, type::unordered, datastack> sud;
    sud.insert(6);

    if (!sa.contains(1) || !sp.contains(2) || !sd.contains(3) || !sua.contains(4) ||
        !sup.contains(5) || !sud.contains(6))
        return 3;

    println("SET_MATRIX_OK");
    return 0;
}
