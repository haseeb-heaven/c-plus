/* Issue #336: the same declared-initializer rule for a class template.  The
 * initializers run once, before the constructor body, for one type argument
 * and for a second instantiation, and the constructor that assigns the field
 * overwrites the declared initializer. */
#include <stdio.h>

template <typename T>
class Box {
    T value = 7;
    T bonus = 3;
    Box(void) { }
    Box(T v) { this->value = v; }
    T get(void) { return this->value + this->bonus; }
};

template <typename T>
class Holder {
    T value = 1;
    T before = 0;
    Holder(void) {
        this->before = this->value;
        this->value = 50;
    }
    T get(void) { return this->value + this->before; }
};

int main(void) {
    Box<int> i;
    Box<double> d;
    Box<int> explicit_arg = Box<int>(100);
    Holder<int> h;
    printf("int=%d double=%.1f arg=%d holder=%d\n", i.get(), d.get(),
           explicit_arg.get(), h.get());
    return 0;
}
