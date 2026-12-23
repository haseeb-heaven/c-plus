/* Issue #298: an instantiation may use another instantiation of the same
 * template as its type argument.  The inner struct is defined first, and the
 * outer struct names it.  Two different instantiations of one template coexist
 * in the same program. */
#include <stdio.h>

template <typename T>
struct Box {
    T value;
    T get(void) { return this->value; }
    void set(T next) { this->value = next; }
};

template <typename T>
struct Sum {
    T first;
    T second;
    T total(void) { return this->first + this->second; }
};

int main(void) {
    Box<Box<int>> nested;
    nested.value.set(40);
    nested.value.set(nested.value.get() + 1);
    printf("nested: %d\n", nested.value.get());

    Box<int> whole;
    whole.set(5);
    printf("whole: %d\n", whole.get());

    Box<double> real;
    real.set(1.5);
    printf("real: %.1f\n", real.get());

    Sum<int> ints;
    ints.first = 2;
    ints.second = 3;
    printf("int sum: %d\n", ints.total());

    Sum<double> reals;
    reals.first = 0.5;
    reals.second = 0.25;
    printf("double sum: %.2f\n", reals.total());
    return 0;
}
