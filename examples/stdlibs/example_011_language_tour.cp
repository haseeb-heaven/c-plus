/* StdLibs 011: a compact tour of C+ language syntax.
 *
 * Shows the syntax that is not container-specific:
 *   - class with constructor, this->, methods, and a drop() destructor
 *   - struct and enum declarations
 *   - switch, for, while, and a helper function
 *   - try / catch around a checked container access
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_011_language_tour.cp -o /tmp/ex11
 *   /tmp/ex11
 */
#include "stdlib/ctl/array.hp"

class Counter {
    int value;

    Counter(int start) { this->value = start; }

    void add(int amount) { this->value += amount; }

    int get(void) { return this->value; }

    void drop(void) { println("Counter drop value={}", this->value); }
};

struct Point {
    int x;
    int y;
};

enum Color { COLOR_RED, COLOR_GREEN, COLOR_BLUE };

static int twice(int value) { return value * 2; }

int main(int argc, char **argv) {
    (void)argv;

    /* class + constructor + methods + RAII drop */
    Counter counter = Counter(10);
    counter.add(5);
    println("counter={} twice={}", counter.get(), twice(counter.get()));

    /* struct + field access */
    struct Point point = {3, 4};
    println("point=({},{})", point.x, point.y);

    /* enum + switch */
    enum Color color = COLOR_GREEN;
    switch (color) {
    case COLOR_RED:
        println("color=red");
        break;
    case COLOR_GREEN:
        println("color=green");
        break;
    case COLOR_BLUE:
        println("color=blue");
        break;
    default:
        println("color=unknown");
        break;
    }

    /* for + while loops */
    int sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += i;
    }
    int n = 3;
    while (n > 0) {
        sum += n;
        n--;
    }
    println("sum={}", sum);

    /* checked access + try/catch */
    array<int, 3, stack> values = {1, 2, 3};
    size_t idx = (size_t)argc + 5u;
    try {
        println("values[{}]={}", idx, values.at(idx));
    } catch (Exception err) {
        println("caught code={} message={}", err.code, err.message);
    }

    println("done");
    return 0;
}
