/* C+ STL associative example: swiss_map (arena policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * C+ has no operator overloading: get/set are the operator[] equivalents.
 */
#include "cplus/cplus.h"
#include "stdlib/stl/swiss_map.hp"

int main(void) {
    swiss_map(int, int, arena) m;
    swiss_map_init(int, int, arena, m);
    swiss_map_insert(int, int, arena, m, 7, 70);
    swiss_map_set(int, int, arena, m, 3, 30);
    swiss_map_insert(int, int, arena, m, 9, 90);

    {
        int value = -1;
        swiss_map_get(int, int, arena, m, 7, &value);
        println("SWISS_MAP", "size", swiss_map_size(int, int, arena, m), "len",
                swiss_map_len(int, int, arena, m), "get7", value, "has3",
                swiss_map_contains(int, int, arena, m, 3));
    }
    {
        int keys[32];
        int values[32];
        size_t nk = swiss_map_keys(int, int, arena, m, keys);
        size_t nv = swiss_map_values(int, int, arena, m, values);
        println("SWISS_MAP", "keys", nk, keys[0], keys[1], keys[2], "values", nv, values[0],
                values[1], values[2]);
    }

    swiss_map_erase(int, int, arena, m, 3);
    println("SWISS_MAP", "after", swiss_map_size(int, int, arena, m), "find3",
            swiss_map_find(int, int, arena, m, 3), "find9", swiss_map_find(int, int, arena, m, 9));

    swiss_map_clear(int, int, arena, m);
    println("SWISS_MAP", "clear", swiss_map_is_empty(int, int, arena, m));
    swiss_map_drop(int, int, arena, m);
    return 0;
}
