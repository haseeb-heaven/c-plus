/* C+ STL side by side: set
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::set<int> values{10, 20};
 *   values.insert(10);
 *   bool has_ten = values.count(10) != 0;
 *   values.erase(20);
 *
 * NEW C+: same type noun and C++ method names; the memory policy is the
 * extra, third macro argument of the set(T, P) alias (stdlib/stl/set.hp).
 *   set(int, scope) values;
 *   set_init(int, scope, values);
 *   set_insert(int, scope, values, 10);
 *
 * Expected stdout (exact):
 *   SIZE 2 HAS10 1 HAS9 0
 *   AFTER_REMOVE 1 HAS20 0
 */
#include "cplus/cplus.h"
#include "stdlib/stl/set.hp"

int main(void) {
    set(int, scope) values;
    set_init(int, scope, values);
    set_insert(int, scope, values, 10);
    set_insert(int, scope, values, 20);
    set_insert(int, scope, values, 10);
    int has_ten = set_contains(int, scope, values, 10);
    int has_nine = set_contains(int, scope, values, 9);
    size_t item_count = set_size(int, scope, values);
    set_erase(int, scope, values, 20);
    println("SIZE", item_count, "HAS10", has_ten, "HAS9", has_nine);
    println("AFTER_REMOVE", set_size(int, scope, values), "HAS20",
            set_contains(int, scope, values, 20));
    set_drop(int, scope, values);
    return 0;
}
