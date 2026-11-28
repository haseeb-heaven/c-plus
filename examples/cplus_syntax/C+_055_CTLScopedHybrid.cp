/* C+ syntax 055: hybrid - a durable CTL vector owned by a C+ class and a
 * datastack scratch scope holding transient query data.  Leaving the scope
 * rewinds the top with one store; the durable CTL data survives.
 * Build: c+ <file> --legacy-c --sanitize=none -Ithird_party/ctl -o /tmp/syn
 * Expected stdout (exact):
 *   HYBRID scratch bonus 2 top_restored 1
 *   HYBRID durable 2 1 2
 *   HYBRID dropped 1
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#define POD
#define T int
#include <ctl/vector.h>
__thread stdlib_datastack stdlib_tls_datastack;
class CtlTally {
    vec_int durable;
    int released;
    CtlTally(void) {
        this->durable = vec_int_init();
        this->released = 0;
    }
    void record(int item) { vec_int_push_back(&this->durable, item); }
    size_t size(void) { return vec_int_size(&this->durable); }
    int at(size_t index) { return *vec_int_at(&this->durable, index); }
    void drop(void) {
        if (this->released) return;
        this->released = 1;
        vec_int_free(&this->durable);
        println("HYBRID dropped", 1);
    }
};
int main(void) {
    error e = error();
    stdlib_datastack *ds = stdlib_thread_datastack(&e);
    if (ds == (stdlib_datastack *)0) return 1;
    size_t base = (size_t)(ds->top - ds->base);
    CtlTally tally = CtlTally();
    tally.record(2);
    tally.record(1);
    tally.record(2);
    size_t index = 0;
    int bonus = 0; int top_restored = 0;
    {
        stdlib_scratch_scope scope = stdlib_scratch_scope(ds);
        int *scratch_bonus = (int *)stdlib_datastack_alloc(ds, sizeof(int), 1u, &e);
        if (scratch_bonus == (int *)0) return 2;
        *scratch_bonus = 0;
        while (index < tally.size()) {
            if (tally.at(index) == 2) (*scratch_bonus)++;
            index++;
        }
        bonus = *scratch_bonus;
    }   /* scope.drop() rewinds the scratch top here */
    top_restored = (size_t)(ds->top - ds->base) == base ? 1 : 0;
    println("HYBRID scratch bonus", bonus, "top_restored", top_restored);
    println("HYBRID durable", tally.at(0), tally.at(1), tally.at(2));
    return 0;
}
