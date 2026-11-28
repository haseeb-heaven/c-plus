#include "cplus/cplus.h"

static int process(int early) {
    println("open");
    defer println("close");
    println("alloc");
    defer println("free");
    if (early) return -1;
    println("work");
    return 0;
}

int main(void) {
    int a = process(0);
    println("a", a);
    int b = process(1);
    println("b", b);
    return 0;
}
