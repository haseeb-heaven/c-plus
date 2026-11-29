/* C+ STL associative example: unordered_set (scope policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * All storage is heap-free: DataStack / arena only, released by drop().
 */
#include "cplus/cplus.h"
#include "stdlib/stl/unordered_set.hp"

int main(void) {
    unordered_set(int, scope) s;
    unordered_set_init(int, scope, s);
    unordered_set_insert(int, scope, s, 5);
    unordered_set_add(int, scope, s, 2);
    unordered_set_add(int, scope, s, 9);

    println("UNORDERED_SET", "size", unordered_set_size(int, scope, s),
            "len", unordered_set_len(int, scope, s),
            "has5", unordered_set_contains(int, scope, s, 5),
            "min", unordered_set_min(int, scope, s),
            "max", unordered_set_max(int, scope, s));
    {   int keys[32];
        size_t n = unordered_set_keys(int, scope, s, keys);
        println("UNORDERED_SET", "keys", n, keys[0], keys[1], keys[2]);
    }

    unordered_set_erase(int, scope, s, 2);
    unordered_set_remove(int, scope, s, 9);
    println("UNORDERED_SET", "after", unordered_set_size(int, scope, s),
            "empty", unordered_set_empty(int, scope, s),
            "find2", unordered_set_find(int, scope, s, 2),
            "find5", unordered_set_find(int, scope, s, 5));

    unordered_set_clear(int, scope, s);
    println("UNORDERED_SET", "clear", unordered_set_is_empty(int, scope, s));
    unordered_set_drop(int, scope, s);
    return 0;
}
