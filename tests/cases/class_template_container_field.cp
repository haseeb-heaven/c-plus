/* Issue #298: a policy-container field whose element type is the template
 * parameter.  Each instantiation owns its own container type, so both element
 * types are stored correctly and the container methods resolve against the
 * field of the class being lowered rather than the last declaration of a field
 * with that name in the file. */
#include "stdlib/ctl/vector.hp"
#include <stddef.h>
#include <stdio.h>

typedef struct Employee { int id; int salary; } Employee;

template <typename T>
class Bag {
    vector<T, arena> items;
public:
    void add(T value) { this->items.push(value); }
    T first(void) { return this->items.at(0); }
    size_t count(void) { return this->items.length(); }
};

int main(void) {
    Bag<int> ints = Bag<int>();
    ints.add(5);
    ints.add(6);
    printf("ints: count=%zu first=%d\n", ints.count(), ints.first());

    Bag<Employee> staff = Bag<Employee>();
    Employee employee;
    employee.id = 3;
    employee.salary = 900;
    staff.add(employee);
    printf("staff: count=%zu id=%d salary=%d\n", staff.count(),
           staff.first().id, staff.first().salary);
    return 0;
}
