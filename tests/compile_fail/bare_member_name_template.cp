/* The this-> field rule holds for class templates too (#323). */
#include <stdio.h>

template <typename T>
struct Box {
    T value;
    Box(T v) { this->value = v; }
    T get(void) { return value; }
};

int main(void) {
    Box<int> b = Box<int>(7);
    printf("%d\n", b.get());
    return 0;
}
