/* C+ STL associative example: flat_map (scope policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * C+ has no operator overloading: get/set are the operator[] equivalents.
 */
#include "cplus/cplus.h"
#include "stdlib/stl/flat_map.hp"

int main(void) {
    flat_map(int, int, scope) m;
    flat_map_init(int, int, scope, m);
    flat_map_insert(int, int, scope, m, 7, 70);
    flat_map_set(int, int, scope, m, 3, 30);
    flat_map_insert(int, int, scope, m, 9, 90);

    {
        int value = -1;
        flat_map_get(int, int, scope, m, 7, &value);
        println("FLAT_MAP", "size", flat_map_size(int, int, scope, m), "len",
                flat_map_len(int, int, scope, m), "get7", value, "has3",
                flat_map_contains(int, int, scope, m, 3));
    }
    {
        int keys[32];
        int values[32];
        size_t nk = flat_map_keys(int, int, scope, m, keys);
        size_t nv = flat_map_values(int, int, scope, m, values);
        println("FLAT_MAP", "keys", nk, keys[0], keys[1], keys[2], "values", nv, values[0],
                values[1], values[2]);
    }

    flat_map_erase(int, int, scope, m, 3);
    println("FLAT_MAP", "after", flat_map_size(int, int, scope, m), "find3",
            flat_map_find(int, int, scope, m, 3), "find9", flat_map_find(int, int, scope, m, 9));

    flat_map_clear(int, int, scope, m);
    println("FLAT_MAP", "clear", flat_map_is_empty(int, int, scope, m));
    flat_map_drop(int, int, scope, m);
    return 0;
}
