#include <stddef.h>
/* SAFE: the array bound (4) limits every indexed field access. */
struct Item { int a; char b; };
int total(void) {
    struct Item items[4];
    int sum = 0;
    for (size_t i = 0; i < 4; ++i) { items[i].a = 1; sum += items[i].a; }
    return sum;
}

int main(void) { return 0; }
