/* spec: CLS-6 -- explicit template specialisation is rejected. */
#include <stdio.h>

template <typename T> struct Box { T value; };
template <> struct Box<int> { long value; };

int main(void) {
    Box<int> b;
    b.value = 1;
    printf("%ld\n", b.value);
    return 0;
}
