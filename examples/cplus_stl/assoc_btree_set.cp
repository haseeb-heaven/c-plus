/* C+ STL associative example: btree_set (data_stack policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * All storage is heap-free: DataStack / arena only, released by drop().
 */
#include "cplus/cplus.h"
#include "stdlib/stl/btree_set.hp"

int main(void) {
    btree_set(int, data_stack) s;
    btree_set_init(int, data_stack, s);
    btree_set_insert(int, data_stack, s, 5);
    btree_set_add(int, data_stack, s, 2);
    btree_set_add(int, data_stack, s, 9);

    println("BTREE_SET", "size", btree_set_size(int, data_stack, s),
            "len", btree_set_len(int, data_stack, s),
            "has5", btree_set_contains(int, data_stack, s, 5),
            "min", btree_set_min(int, data_stack, s),
            "max", btree_set_max(int, data_stack, s));
    {   int keys[32];
        size_t n = btree_set_keys(int, data_stack, s, keys);
        println("BTREE_SET", "keys", n, keys[0], keys[1], keys[2]);
    }

    btree_set_erase(int, data_stack, s, 2);
    btree_set_remove(int, data_stack, s, 9);
    println("BTREE_SET", "after", btree_set_size(int, data_stack, s),
            "empty", btree_set_empty(int, data_stack, s),
            "find2", btree_set_find(int, data_stack, s, 2),
            "find5", btree_set_find(int, data_stack, s, 5));

    btree_set_clear(int, data_stack, s);
    println("BTREE_SET", "clear", btree_set_is_empty(int, data_stack, s));
    btree_set_drop(int, data_stack, s);
    return 0;
}
