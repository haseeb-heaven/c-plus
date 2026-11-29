/* C+ STL associative example: multiset (data_stack policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * All storage is heap-free: DataStack / arena only, released by drop().
 */
#include "cplus/cplus.h"
#include "stdlib/stl/multiset.hp"

int main(void) {
    multiset(int, data_stack) s;
    multiset_init(int, data_stack, s);
    multiset_insert(int, data_stack, s, 5);
    multiset_add(int, data_stack, s, 2);
    multiset_add(int, data_stack, s, 9);

    println("MULTISET", "size", multiset_size(int, data_stack, s),
            "len", multiset_len(int, data_stack, s),
            "has5", multiset_contains(int, data_stack, s, 5),
            "min", multiset_min(int, data_stack, s),
            "max", multiset_max(int, data_stack, s));
    {   int keys[32];
        size_t n = multiset_keys(int, data_stack, s, keys);
        println("MULTISET", "keys", n, keys[0], keys[1], keys[2]);
    }

    multiset_erase(int, data_stack, s, 2);
    multiset_remove(int, data_stack, s, 9);
    println("MULTISET", "after", multiset_size(int, data_stack, s),
            "empty", multiset_empty(int, data_stack, s),
            "find2", multiset_find(int, data_stack, s, 2),
            "find5", multiset_find(int, data_stack, s, 5));

    multiset_clear(int, data_stack, s);
    println("MULTISET", "clear", multiset_is_empty(int, data_stack, s));
    multiset_drop(int, data_stack, s);
    return 0;
}
