/* C+ STL Allocator Matrix: list<T> across default, arena, pool, datastack.
 * Expected stdout: LIST_MATRIX_OK
 */
#include "stdlib/cplus_stl/list.hp"

int main(void) {
    list<int> values;
    values.push(10);
    values.push(20);
    values.push(30);
    size_t count = values.size();
    values.remove(20);
    int sum = 0;
    for (auto x : values)
        sum += x;
    values.clear();
    if (count != 3u || sum != 40 || !values.empty())
        return 1;

    list<int, arena> la;
    la.push(1);
    la.push_front(0);
    if (la.front() != 0 || la.back() != 1)
        return 2;
    la.clear();

    list<int, pool> lp;
    lp.push(5);
    lp.push(6);
    if (!lp.contains(6) || lp.pop() != 6)
        return 3;
    lp.clear();

    list<int, datastack> ld;
    ld.push(100);
    if (ld.size() != 1u || ld.front() != 100)
        return 4;
    ld.clear();

    println("LIST_MATRIX_OK");
    return 0;
}
