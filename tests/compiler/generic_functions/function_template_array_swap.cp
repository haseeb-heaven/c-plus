#include "stdlib/ctl/array.hp"
#include <stdio.h>

template <typename T, size_t N>
void swap_array(array<T, N, stack> *values);

int main(void) {
    array<int, 5, stack> values = {1, 2, 3, 4, 5};
    swap_array<int, 5>(&values);
    if (values.at(0) != 5 || values.at(1) != 4 || values.at(2) != 3 ||
        values.at(3) != 2 || values.at(4) != 1) {
        return 1;
    }
    printf("%d %d %d %d %d\n", values.at(0), values.at(1), values.at(2),
           values.at(3), values.at(4));
    return 0;
}

template <typename T, size_t N>
void swap_array(array<T, N, stack> *values) {
    for (size_t i = 0; i < N / 2; ++i) {
        T tmp = values->at(i);
        values->set(i, values->at(N - 1 - i));
        values->set(N - 1 - i, tmp);
    }
}
