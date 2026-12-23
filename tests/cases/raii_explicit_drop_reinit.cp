/* Issue #288 follow-up: a dropped owner can be re-initialised, and that re-arms
 * the cleanup obligation.  A dropped C+ class value is a valid empty object --
 * a later append/reserve/copy_from allocates again -- so the automatic drop must
 * still run at scope exit, while a repeat immediately after a drop stays inert.
 * The same holds for a structural resource re-initialised through its own API. */
#include <stdio.h>
#include "cplus/cplus.h"

static int frees = 0;

class Guard {
    int id;
    void drop(void) {
        if (this->id) { frees++; this->id = 0; }
    }
    int reinit(int value) {
        if (this->id) return 1;
        this->id = value;
        return 0;
    }
    int valid(void) { return this->id != 0; }
};

resource struct Cell { int id; };

void Cell_drop(Cell *c) {
    if (c->id) { frees++; c->id = 0; }
}

void Cell_reinit(Cell *c, int value) {
    if (!c->id) c->id = value;
}

static int class_scenario(void) {
    int fails = 0;
    {
        Guard g;
        g.reinit(1);
        g.drop();
        fails += g.valid() != 0;
        g.reinit(2);
        fails += g.valid() != 1;
        g.drop();
        g.drop(); /* repeat immediately after a drop is inert */
        fails += g.valid() != 0;
        fails += frees != 2;
        g.reinit(3);
        fails += g.valid() != 1;
    } /* scope exit must drop the re-initialised value */
    fails += frees != 3;
    return fails;
}

static int cell_scenario(void) {
    int fails = 0;
    {
        Cell c = {1};
        Cell_drop(&c);
        Cell_reinit(&c, 5);
        Cell_drop(&c);
        fails += frees != 5;
        Cell_reinit(&c, 6);
    } /* scope exit must drop the re-initialised cell */
    fails += frees != 6;
    return fails;
}

int main(void) {
    int class_fails = class_scenario();
    int cell_fails = cell_scenario();
    printf("class fails %d\n", class_fails);
    printf("cell fails %d\n", cell_fails);
    printf("frees %d\n", frees);
    return class_fails + cell_fails == 0 && frees == 6 ? 0 : 1;
}
