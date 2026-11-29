/* C+ STL associative example: flat_multiset (arena policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * All storage is heap-free: DataStack / arena only, released by drop().
 */
#include "cplus/cplus.h"
#include "stdlib/stl/flat_multiset.hp"

int main(void) {
    flat_multiset(int, arena) s;
    flat_multiset_init(int, arena, s);
    flat_multiset_insert(int, arena, s, 5);
    flat_multiset_add(int, arena, s, 2);
    flat_multiset_add(int, arena, s, 9);

    println("FLAT_MULTISET", "size", flat_multiset_size(int, arena, s),
            "len", flat_multiset_len(int, arena, s),
            "has5", flat_multiset_contains(int, arena, s, 5),
            "min", flat_multiset_min(int, arena, s),
            "max", flat_multiset_max(int, arena, s));
    {   int keys[32];
        size_t n = flat_multiset_keys(int, arena, s, keys);
        println("FLAT_MULTISET", "keys", n, keys[0], keys[1], keys[2]);
    }

    flat_multiset_erase(int, arena, s, 2);
    flat_multiset_remove(int, arena, s, 9);
    println("FLAT_MULTISET", "after", flat_multiset_size(int, arena, s),
            "empty", flat_multiset_empty(int, arena, s),
            "find2", flat_multiset_find(int, arena, s, 2),
            "find5", flat_multiset_find(int, arena, s, 5));

    flat_multiset_clear(int, arena, s);
    println("FLAT_MULTISET", "clear", flat_multiset_is_empty(int, arena, s));
    flat_multiset_drop(int, arena, s);
    return 0;
}
