/* C+ STL associative example: set (stack policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * All storage is heap-free: DataStack / arena only, released by drop().
 */
#include "cplus/cplus.h"
#include "stdlib/stl/set.hp"

int main(void) {
    set(int, stack) s;
    set_init(int, stack, s);
    set_insert(int, stack, s, 5);
    set_add(int, stack, s, 2);
    set_add(int, stack, s, 9);

    println("SET", "size", set_size(int, stack, s),
            "len", set_len(int, stack, s),
            "has5", set_contains(int, stack, s, 5),
            "min", set_min(int, stack, s),
            "max", set_max(int, stack, s));
    {   int keys[32];
        size_t n = set_keys(int, stack, s, keys);
        println("SET", "keys", n, keys[0], keys[1], keys[2]);
    }

    set_erase(int, stack, s, 2);
    set_remove(int, stack, s, 9);
    println("SET", "after", set_size(int, stack, s),
            "empty", set_empty(int, stack, s),
            "find2", set_find(int, stack, s, 2),
            "find5", set_find(int, stack, s, 5));

    set_clear(int, stack, s);
    println("SET", "clear", set_is_empty(int, stack, s));
    set_drop(int, stack, s);
    return 0;
}
