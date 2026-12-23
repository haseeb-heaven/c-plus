/* Issue #298: a class or struct template is monomorphised per type argument
 * instead of being rejected, so a field, a constructor and a member function
 * that all name the type parameter lower to one plain C struct each.  The
 * instantiated struct keeps the layout of the fields as written, which the
 * sizeof check pins.
 *
 * The member function reads its field through `this->`, the C+ spelling for
 * member access inside a method body. */
#include <stdio.h>

template <typename T>
struct Box {
    T value;
    T get(void) { return this->value; }
};

template <typename T>
class Counter {
    T value;
public:
    Counter(T start) { this->value = start; }
    T get(void) { return this->value; }
    void add(T amount) { this->value = this->value + amount; }
};

int main(void) {
    Box<int> box;
    box.value = 41;
    printf("int box: %d\n", box.get());

    Box<double> real;
    real.value = 2.5;
    printf("double box: %.1f\n", real.get());

    Counter<int> counter = Counter<int>(10);
    counter.add(5);
    printf("counter: %d\n", counter.get());

    Counter<double> scaled = Counter<double>(0.5);
    scaled.add(1.25);
    printf("scaled: %.2f\n", scaled.get());

    printf("box layout: %zu\n", sizeof(Box<int>));
    return 0;
}
