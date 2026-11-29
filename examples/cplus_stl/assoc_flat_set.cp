/* C+ STL associative example: flat_set (data_stack policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * All storage is heap-free: DataStack / arena only, released by drop().
 */
#include "cplus/cplus.h"
#include "stdlib/stl/flat_set.hp"

int main(void) {
    flat_set(int, data_stack) s;
    flat_set_init(int, data_stack, s);
    flat_set_insert(int, data_stack, s, 5);
    flat_set_add(int, data_stack, s, 2);
    flat_set_add(int, data_stack, s, 9);

    println("FLAT_SET", "size", flat_set_size(int, data_stack, s),
            "len", flat_set_len(int, data_stack, s),
            "has5", flat_set_contains(int, data_stack, s, 5),
            "min", flat_set_min(int, data_stack, s),
            "max", flat_set_max(int, data_stack, s));
    {   int keys[32];
        size_t n = flat_set_keys(int, data_stack, s, keys);
        println("FLAT_SET", "keys", n, keys[0], keys[1], keys[2]);
    }

    flat_set_erase(int, data_stack, s, 2);
    flat_set_remove(int, data_stack, s, 9);
    println("FLAT_SET", "after", flat_set_size(int, data_stack, s),
            "empty", flat_set_empty(int, data_stack, s),
            "find2", flat_set_find(int, data_stack, s, 2),
            "find5", flat_set_find(int, data_stack, s, 5));

    flat_set_clear(int, data_stack, s);
    println("FLAT_SET", "clear", flat_set_is_empty(int, data_stack, s));
    flat_set_drop(int, data_stack, s);
    return 0;
}
