/* A policy-container template parameter fixes the allocator policy, so a call
 * with a different policy has no instantiation to bind: the element type
 * cannot be deduced and the call must be rejected with a C+ diagnostic (#307)
 * rather than surviving into the lowered C as an implicit declaration. */
#include "stdlib/ctl/vector.hp"
#include "stdlib/io.hp"
#include <stddef.h>

template <typename T>
bool swap_vector(vector<T, data_stack> &vec, size_t first_index, size_t second_index)
{
    T temp = vec.at(first_index);
    vec[first_index] = vec.at(second_index);
    vec[second_index] = temp;
    return true;
}

int main(void)
{
    vector<int, arena> integers;
    integers.push(10);
    integers.push(20);
    swap_vector(integers, 0, 1);
    println("{}", integers);
    return 0;
}
