/* A function template whose parameter is a policy-container reference has to
 * be instantiated once per distinct element type (#307): the element type and
 * the allocator policy inside `vector<T, policy>` are both resolved, and a
 * syntax the template cannot accept is rejected instead of emitted. */
#include "stdlib/ctl/vector.hp"
#include "stdlib/io.hp"
#include <stddef.h>

typedef struct Employee { int id; int salary; } Employee;

template <typename T>
bool swap_vector(vector<T, data_stack> &vec, size_t first_index, size_t second_index)
{
    size_t len = vec.length();
    if (first_index >= len || second_index >= len) return false;
    if (first_index == second_index) return true;
    T temp = vec.at(first_index);
    vec[first_index] = vec.at(second_index);
    vec[second_index] = temp;
    return true;
}

template <typename T>
bool swap_arena_vector(vector<T, arena> &vec, size_t first_index, size_t second_index)
{
    size_t len = vec.length();
    if (first_index >= len || second_index >= len) return false;
    T temp = vec.at(first_index);
    vec[first_index] = vec.at(second_index);
    vec[second_index] = temp;
    return true;
}

int main(void)
{
    int failures = 0;
    bool reached;

    vector<int, data_stack> ints;
    ints.push(10);
    ints.push(20);
    ints.push(30);
    reached = swap_vector(ints, 0, 2);
    if (!reached) failures++;
    if (ints.at(0) != 30 || ints.at(1) != 20 || ints.at(2) != 10) failures++;
    if (!swap_vector(ints, 1, 1)) failures++;
    if (ints.at(1) != 20) failures++;
    if (swap_vector(ints, 0, 9)) failures++;
    if (ints.at(0) != 30) failures++;

    vector<double, data_stack> reals;
    reals.push(1.5);
    reals.push(2.5);
    reals.push(3.5);
    if (!swap_vector(reals, 0, 2)) failures++;
    if (reals.at(0) != 3.5 || reals.at(2) != 1.5) failures++;

    vector<char, data_stack> letters;
    letters.push('a');
    letters.push('b');
    letters.push('c');
    if (!swap_vector(letters, 1, 2)) failures++;
    if (letters.at(1) != 'c' || letters.at(2) != 'b') failures++;

    vector<Employee, data_stack> staff;
    Employee one;
    one.id = 1;
    one.salary = 100;
    Employee two;
    two.id = 2;
    two.salary = 200;
    staff.push(one);
    staff.push(two);
    if (!swap_vector(staff, 0, 1)) failures++;
    if (staff.at(0).id != 2 || staff.at(0).salary != 200) failures++;
    if (staff.at(1).id != 1 || staff.at(1).salary != 100) failures++;

    vector<float, arena> floats;
    floats.push(1.5f);
    floats.push(2.5f);
    floats.push(3.5f);
    if (!swap_arena_vector(floats, 0, 2)) failures++;
    if (floats.at(0) != 3.5f || floats.at(2) != 1.5f) failures++;

    println("int {}", ints.at(0));
    println("double {}", reals.at(0));
    println("char {}", letters.at(1));
    println("struct {}", staff.at(0).id);
    println("arena {}", floats.at(0));
    if (failures != 0) {
        println("policy vector template: {} failures", failures);
        return 1;
    }
    println("policy vector template: ok");
    return 0;
}
