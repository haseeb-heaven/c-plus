#include "cplus/cplus.h"

/* A C+ program built from an ordinary CMake project.  It uses a class with
 * deterministic cleanup (`drop`), a managed allocation that is released
 * automatically at scope exit, and a plain C struct whose layout C+ keeps. */

typedef struct Point {
    int x;
    int y;
} Point;

class Greeter {
public:
    const char *who;

    Greeter(const char *name) { this->who = name; }
    void hello(void) { println("hello {}", this->who); }
    void drop(void) { println("bye {}", this->who); }
};

int main(void) {
    Point p = {3, 4};
    println("Point: sizeof={} ({}, {})", sizeof(Point), p.x, p.y);

    Greeter g = {"cmake"};
    g.hello();

    managed int *box = cplus_new(int);
    if (!box)
        return 1;
    *box = 42;
    println("box={}", *box);
    return 0;
}
