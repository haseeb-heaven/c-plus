/* C+ STL associative example: flat_multimap (stack policy).
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/assoc
 * C+ has no operator overloading: get/set are the operator[] equivalents.
 */
#include "cplus/cplus.h"
#include "stdlib/stl/flat_multimap.hp"

int main(void) {
    flat_multimap(int, int, stack) m;
    flat_multimap_init(int, int, stack, m);
    flat_multimap_insert(int, int, stack, m, 7, 70);
    flat_multimap_set(int, int, stack, m, 3, 30);
    flat_multimap_insert(int, int, stack, m, 9, 90);

    {
        int value = -1;
        flat_multimap_get(int, int, stack, m, 7, &value);
        println("FLAT_MULTIMAP", "size", flat_multimap_size(int, int, stack, m), "len",
                flat_multimap_len(int, int, stack, m), "get7", value, "has3",
                flat_multimap_contains(int, int, stack, m, 3));
    }
    {
        int keys[32];
        int values[32];
        size_t nk = flat_multimap_keys(int, int, stack, m, keys);
        size_t nv = flat_multimap_values(int, int, stack, m, values);
        println("FLAT_MULTIMAP", "keys", nk, keys[0], keys[1], keys[2], "values", nv, values[0],
                values[1], values[2]);
    }

    flat_multimap_erase(int, int, stack, m, 3);
    println("FLAT_MULTIMAP", "after", flat_multimap_size(int, int, stack, m), "find3",
            flat_multimap_find(int, int, stack, m, 3), "find9",
            flat_multimap_find(int, int, stack, m, 9));

    flat_multimap_clear(int, int, stack, m);
    println("FLAT_MULTIMAP", "clear", flat_multimap_is_empty(int, int, stack, m));
    flat_multimap_drop(int, int, stack, m);
    return 0;
}
