/* C+ STL Allocator Matrix: vector<T> across default, arena, pool, datastack.
 * Expected stdout: VECTOR_MATRIX_OK
 */
#include "stdlib/ctl/vector.hp"

int main(void) {
    vector<int> values = {10, 20, 30};
    values.push(40);
    values.push(50);
    int first = values[0];
    values.erase(1);
    size_t count = values.size();
    int sum = 0;
    for (auto x : values)
        sum += x;
    values.clear();
    if (first != 10 || count != 4u || sum != 130 || !values.empty())
        return 1;

    vector<int, arena> va = {1, 2};
    va.push(3);
    if (!va.contains(2) || va.at(2) != 3)
        return 2;
    va.clear();

    vector<int, pool> vp;
    vp.push(7);
    vp.push(8);
    if (vp.pop() != 8 || vp.size() != 1u)
        return 3;
    vp.clear();

    vector<int, datastack> vd = {9, 10};
    vd.remove(9);
    if (vd.size() != 1u || vd[0] != 10)
        return 4;
    vd.clear();

    println("VECTOR_MATRIX_OK");
    return 0;
}
