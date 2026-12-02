/* C+ STL Allocator Matrix: deque<T> across default, arena, pool, datastack.
 * Expected stdout: DEQUE_MATRIX_OK
 */
#include "stdlib/cplus_stl/deque.hp"

int main(void) {
    deque<int> values;
    values.push_front(20);
    values.push_back(30);
    values.push_front(10);
    int first = values.front();
    int last = values.back();
    int sum = 0;
    for (auto x : values)
        sum += x;
    values.pop_front();
    values.pop_back();
    if (first != 10 || last != 30 || sum != 60 || values.size() != 1u)
        return 1;
    values.clear();

    deque<int, arena> da;
    da.push(1);
    da.push(2);
    if (da[1] != 2 || !da.contains(1))
        return 2;
    da.clear();

    deque<int, pool> dp;
    dp.push_front(4);
    dp.push_back(5);
    if (dp.front() != 4 || dp.back() != 5)
        return 3;
    dp.clear();

    deque<int, datastack> dd;
    dd.push(9);
    if (dd.size() != 1u || dd.pop() != 9 || !dd.empty())
        return 4;

    println("DEQUE_MATRIX_OK");
    return 0;
}
