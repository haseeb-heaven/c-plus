/* C+ STL associative example: unordered_map (stack policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * C+ has no operator overloading: get/set are the operator[] equivalents.
 */
#include "cplus/cplus.h"
#include "stdlib/stl/unordered_map.hp"

int main(void) {
    unordered_map(int, int, stack) m;
    unordered_map_init(int, int, stack, m);
    unordered_map_insert(int, int, stack, m, 7, 70);
    unordered_map_set(int, int, stack, m, 3, 30);
    unordered_map_insert(int, int, stack, m, 9, 90);

    {
        int value = -1;
        unordered_map_get(int, int, stack, m, 7, &value);
        println("UNORDERED_MAP", "size", unordered_map_size(int, int, stack, m), "len",
                unordered_map_len(int, int, stack, m), "get7", value, "has3",
                unordered_map_contains(int, int, stack, m, 3));
    }
    {
        int keys[32];
        int values[32];
        size_t nk = unordered_map_keys(int, int, stack, m, keys);
        size_t nv = unordered_map_values(int, int, stack, m, values);
        println("UNORDERED_MAP", "keys", nk, keys[0], keys[1], keys[2], "values", nv, values[0],
                values[1], values[2]);
    }

    unordered_map_erase(int, int, stack, m, 3);
    println("UNORDERED_MAP", "after", unordered_map_size(int, int, stack, m), "find3",
            unordered_map_find(int, int, stack, m, 3), "find9",
            unordered_map_find(int, int, stack, m, 9));

    unordered_map_clear(int, int, stack, m);
    println("UNORDERED_MAP", "clear", unordered_map_is_empty(int, int, stack, m));
    unordered_map_drop(int, int, stack, m);
    return 0;
}
