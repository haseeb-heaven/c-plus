#include <stdio.h>

typedef struct Node {
    int val;
} Node;

class Box {
    int base;
    int bonus;

    Box(Node *n) {
        int seed = n != (Node *)0 ? n->val : 0;
        this->reset(seed);
    }

    void reset(int seed) {
        this->base = seed;
        this->bonus = this->scaled(seed);
    }

    int scaled(int x) {
        return x * 2 + 1;
    }

    int total(void) {
        return this->base + this->bonus;
    }
};

int main(void) {
    Node n = {10};
    Box b = Box(&n);
    printf("total=%d\n", b.total());
    return 0;
}
