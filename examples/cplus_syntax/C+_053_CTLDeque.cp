/* C+ syntax 053: vendored CTL deque owned by a C+ class; RAII drop()
 * releases it once.  A managed C+ allocation supplies the window size,
 * so no raw new/free appears in the example.
 * Build: c+ <file> --legacy-c --sanitize=none -Ithird_party/ctl -o /tmp/syn
 * Expected stdout (exact):
 *   DEQUE size 3 first 2 last 4
 *   DEQUE sum 9
 *   DEQUE dropped 1
 */
#include "cplus/cplus.h"
#define POD
#define T int
#include <ctl/deque.h>
class CtlDeque {
    deq_int items;
    size_t keep;
    int released;

    CtlDeque(size_t window_size) {
        this->items = deq_int_init();
        this->keep = window_size;
        this->released = 0;
    }

    void add(int incoming_value) {
        deq_int_push_back(&this->items, incoming_value);
        while (deq_int_size(&this->items) > this->keep)
            deq_int_pop_front(&this->items);
    }

    size_t size(void) { return deq_int_size(&this->items); }

    int value_at(size_t index) { return *deq_int_at(&this->items, index); }

    void drop(void) {
        if (this->released) return;
        this->released = 1;
        deq_int_free(&this->items);
        println("DEQUE dropped", 1);
    }
};
int main(void) {
    managed size_t *window_setting = cplus_new(size_t);
    *window_setting = 3;
    CtlDeque recent = CtlDeque(*window_setting);
    recent.add(100);
    recent.add(2);
    recent.add(3);
    recent.add(4);
    int total = 0; size_t index = 0;
    while (index < recent.size()) {
        total += recent.value_at(index);
        index++;
    }
    println("DEQUE size", recent.size(), "first", recent.value_at(0),
            "last", recent.value_at(recent.size() - 1));
    println("DEQUE sum", total);
    return 0;   /* window_setting and CtlDeque release at scope exit */
}
