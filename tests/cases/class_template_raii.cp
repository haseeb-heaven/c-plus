/* Issue #298: the RAII drop() convention on a template member.  A template
 * class that owns a value type with a destructor drops it exactly once, at
 * scope exit, through its own drop().
 *
 * Both instantiations declare a field named `item` with a different type, so
 * the field type of `this->item` has to come from the class being lowered
 * rather than from another class that reuses the name. */
#include <stdio.h>

int drops = 0;

class Buffer {
    int value;
public:
    Buffer(int v) { this->value = v; }
    int get(void) { return this->value; }
    void drop(void) { drops = drops + 1; printf("buffer drop %d\n", this->value); }
};

class Ticket {
    int id;
public:
    Ticket(int v) { this->id = v; }
    int get(void) { return this->id; }
    void drop(void) { drops = drops + 1; printf("ticket drop %d\n", this->id); }
};

template <typename T>
class Box {
    T item;
public:
    Box(T value) { this->item = value; }
    int peek(void) { return this->item.get(); }
    void drop(void) { this->item.drop(); }
};

int main(void) {
    {
        Box<Buffer> box = Box<Buffer>(Buffer(11));
        printf("buffer peek %d\n", box.peek());
    }
    printf("drops after buffer scope: %d\n", drops);
    {
        Box<Ticket> ticket = Box<Ticket>(Ticket(22));
        printf("ticket peek %d\n", ticket.peek());
    }
    printf("drops after ticket scope: %d\n", drops);
    return 0;
}
