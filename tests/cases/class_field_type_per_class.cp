/* Issue #298 (pre-existing bug exposed by class templates): a method body
 * that reaches a field through `this->` must use the field type declared in
 * that class.  The lowered field table is keyed by field name across the file,
 * so two classes that reuse a name with different types used to pick up
 * whichever declaration was recorded last. */
#include "stdlib/ctl/vector.hp"
#include <stdio.h>

class IntBox {
    int value;
public:
    IntBox(int v) { this->value = v; }
    int get(void) { return this->value; }
};

class CharBox {
    char value;
public:
    CharBox(char v) { this->value = v; }
    char get(void) { return this->value; }
};

class IntBag {
    vector<int, arena> items;
public:
    void add(int v) { this->items.push(v); }
    int first(void) { return this->items.at(0); }
};

class CharBag {
    vector<char, arena> items;
public:
    void add(char v) { this->items.push(v); }
    char first(void) { return this->items.at(0); }
};

class Outer {
    IntBox inner;
public:
    Outer(IntBox value) { this->inner = value; }
    int through(void) { return this->inner.get(); }
};

class OtherOuter {
    CharBox inner;
public:
    OtherOuter(CharBox value) { this->inner = value; }
    char through(void) { return this->inner.get(); }
};

int main(void) {
    IntBag ints = IntBag();
    ints.add(7);
    CharBag chars = CharBag();
    chars.add('z');
    printf("bags: %d %c\n", ints.first(), chars.first());

    Outer outer = Outer(IntBox(19));
    OtherOuter other = OtherOuter(CharBox('q'));
    printf("outers: %d %c\n", outer.through(), other.through());
    return 0;
}
