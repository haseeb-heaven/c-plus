/* C+ STL Allocator Matrix: array<T, N>
 * Fixed-size inline storage; policy tag is accepted uniformly (default/stack/arena/pool/datastack).
 * Expected stdout: ARRAY_MATRIX_OK
 */
#include "stdlib/cplus_stl/stl.hp"

int main(void) {
    array<int, 5> values = {10, 20, 30, 40, 50};
    int first = values[0];
    int third = values.at(2);
    size_t count = values.size();
    int sum = 0;
    for (auto x : values)
        sum += x;

    array<int, 3, arena> a_vals = {1, 2, 3};
    array<int, 3, pool> p_vals = {4, 5, 6};
    array<int, 3, datastack> d_vals = {7, 8, 9};
    d_vals[1] = 80;

    if (first != 10 || third != 30 || count != 5u || sum != 150 || values.empty())
        return 1;
    if (a_vals[0] != 1 || p_vals[2] != 6 || d_vals[1] != 80)
        return 2;
    println("ARRAY_MATRIX_OK");
    return 0;
}
