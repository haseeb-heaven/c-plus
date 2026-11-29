/* C+ STL associative example: map (arena policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * C+ has no operator overloading: get/set are the operator[] equivalents.
 */
#include "cplus/cplus.h"
#include "stdlib/stl/map.hp"

int main(void) {
    map(int, int, arena) m;
    map_init(int, int, arena, m);
    map_insert(int, int, arena, m, 7, 70);
    map_set(int, int, arena, m, 3, 30);
    map_insert(int, int, arena, m, 9, 90);

    {   int value = -1;
        map_get(int, int, arena, m, 7, &value);
        println("MAP", "size", map_size(int, int, arena, m),
                "len", map_len(int, int, arena, m),
                "get7", value, "has3", map_contains(int, int, arena, m, 3));
    }
    {   int keys[32]; int values[32];
        size_t nk = map_keys(int, int, arena, m, keys);
        size_t nv = map_values(int, int, arena, m, values);
        println("MAP", "keys", nk, keys[0], keys[1], keys[2],
                "values", nv, values[0], values[1], values[2]);
    }

    map_erase(int, int, arena, m, 3);
    println("MAP", "after", map_size(int, int, arena, m),
            "find3", map_find(int, int, arena, m, 3),
            "find9", map_find(int, int, arena, m, 9));

    map_clear(int, int, arena, m);
    println("MAP", "clear", map_is_empty(int, int, arena, m));
    map_drop(int, int, arena, m);
    return 0;
}
