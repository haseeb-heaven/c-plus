/* spec: CLS-1 -- methods lower to free functions and this is the receiver. */
#include <stdio.h>

class Point {
    int x;
    int y;

    Point(int a, int b) {
        this->x = a;
        this->y = b;
    }

    int sum(void) { return this->x + this->y; }
};

int main(void) {
    Point p = Point(2, 3);
    printf("sum %d\n", p.sum());
    return 0;
}
