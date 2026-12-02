/* C+ STL associative example: hash_map (scope policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * C+ has no operator overloading: get/set are the operator[] equivalents.
 */
#include "cplus/cplus.h"
#include "stdlib/stl/hash_map.hp"

int main(void) {
    hash_map(int, int, scope) m;
    hash_map_init(int, int, scope, m);
    hash_map_insert(int, int, scope, m, 7, 70);
    hash_map_set(int, int, scope, m, 3, 30);
    hash_map_insert(int, int, scope, m, 9, 90);

    {
        int value = -1;
        hash_map_get(int, int, scope, m, 7, &value);
        println("HASH_MAP", "size", hash_map_size(int, int, scope, m), "len",
                hash_map_len(int, int, scope, m), "get7", value, "has3",
                hash_map_contains(int, int, scope, m, 3));
    }
    {
        int keys[32];
        int values[32];
        size_t nk = hash_map_keys(int, int, scope, m, keys);
        size_t nv = hash_map_values(int, int, scope, m, values);
        println("HASH_MAP", "keys", nk, keys[0], keys[1], keys[2], "values", nv, values[0],
                values[1], values[2]);
    }

    hash_map_erase(int, int, scope, m, 3);
    println("HASH_MAP", "after", hash_map_size(int, int, scope, m), "find3",
            hash_map_find(int, int, scope, m, 3), "find9", hash_map_find(int, int, scope, m, 9));

    hash_map_clear(int, int, scope, m);
    println("HASH_MAP", "clear", hash_map_is_empty(int, int, scope, m));
    hash_map_drop(int, int, scope, m);
    return 0;
}
