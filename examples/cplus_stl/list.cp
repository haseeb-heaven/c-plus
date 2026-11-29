/* C+ STL side by side: list
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::list<int> items{20, 30};
 *   items.push_front(10);
 *   int middle_value = *std::next(items.begin());
 *   int popped_value = items.back();
 *   items.pop_back();
 *
 * NEW C+: same type noun and C++ method names; the constructor gains only
 * the memory-policy argument (SCOPE-rewound DataStack storage).
 *   list items = list(4, CPLUS_STL_SCOPE);
 *   items.push_back(20);
 *   int popped_value = items.pop_back();
 *
 * Expected stdout (exact):
 *   SIZE 3 MIDDLE 20
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/list.hp"

int main(void) {
    list items = list(4, CPLUS_STL_SCOPE);
    items.push_back(20);
    items.push_back(30);
    items.push_front(10);
    int middle_value = 0;
    items.at(1, &middle_value);
    size_t item_count = items.size();
    int popped_value = items.pop_back();
    println("SIZE", item_count, "MIDDLE", middle_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
