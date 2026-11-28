/* C+ STL side by side: priority_queue
 *
 * OLD C++:
 *   std::priority_queue<int> ranked;
 *   ranked.push(30);
 *   ranked.push(10);
 *   ranked.push(20);
 *   int top_value = ranked.top();
 *   ranked.pop();
 *
 * NEW C+: (C+ keeps a sorted vector: top at back, pop_back removes top)
 *   vector ranked = vector();
 *   ranked.insert(0, 10);
 *   ranked.insert(0, 20);
 *   ranked.insert(0, 30);
 *   int top_value = ranked.at(ranked.size() - 1);
 *
 * Expected stdout (exact):
 *   SIZE 3 TOP 30
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/vector.hp"

int main(void) {
    vector ranked = vector();
    int incoming_values[3] = {30, 10, 20};
    for (size_t index = 0; index < 3; index++) {
        int incoming_value = incoming_values[index];
        size_t insert_at = 0;
        while (insert_at < ranked.size() && ranked.at(insert_at) < incoming_value)
            insert_at++;
        ranked.insert(insert_at, incoming_value);
    }
    int top_value = ranked.at(ranked.size() - 1);
    size_t item_count = ranked.size();
    int popped_value = 0;
    ranked.pop_back(&popped_value);
    println("SIZE", item_count, "TOP", top_value);
    println("POPPED", popped_value, "REMAIN", ranked.size());
    return 0;
}
