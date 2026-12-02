#include "gs.hp"

/* Inspired by the pool-snapshot sample: a flat snapshot of initialized items
 * plus allocator metadata is copied into a worker, which rebuilds its own
 * root owners from ordinary arguments. Original C+ code. The "worker" is a
 * separate function called in the same thread so the transcript is exact. */
#define SLOT_CAP 8
#define CELL_CAP 16
#define RUN_CAP 8

struct SlotPool {
    int item[SLOT_CAP];
    int next[SLOT_CAP];
    int used;
    int head;
};

struct SlicePool {
    int cell[CELL_CAP];
    int runs[RUN_CAP][2];
    int nruns;
    int free_runs[RUN_CAP][2];
    int nfree;
    int used;
};

struct Snap {
    int item[SLOT_CAP];
    int next[SLOT_CAP];
    int used;
    int head;
    int cell[CELL_CAP];
    int runs[RUN_CAP][2];
    int nruns;
    int free_runs[RUN_CAP][2];
    int nfree;
    int used_cells;
};

static void slot_init(struct SlotPool *p) {
    int i;
    for (i = 0; i < SLOT_CAP; i++) {
        p->item[i] = 0;
        p->next[i] = i + 1;
    }
    p->next[SLOT_CAP - 1] = -1;
    p->used = 0;
    p->head = 0;
}

static int slot_alloc(struct SlotPool *p) {
    int at;
    if (p->head >= 0) {
        at = p->head;
        p->head = p->next[at];
    } else
        at = p->used++;
    return at < SLOT_CAP ? at : -1;
}

static void slot_free(struct SlotPool *p, int at) {
    p->next[at] = p->head;
    p->head = at;
}

static void slice_init(struct SlicePool *p) {
    int i;
    for (i = 0; i < CELL_CAP; i++)
        p->cell[i] = 0;
    p->nruns = 0;
    p->nfree = 0;
    p->used = 0;
}

static int slice_alloc(struct SlicePool *p, int cap) {
    int at;
    int found = -1;
    int i;
    for (i = 0; i < p->nfree; i++)
        if (p->free_runs[i][1] >= cap) {
            found = i;
            break;
        }
    if (found >= 0) {
        at = p->free_runs[found][0];
        p->free_runs[found][0] = p->free_runs[p->nfree - 1][0];
        p->free_runs[found][1] = p->free_runs[p->nfree - 1][1];
        p->nfree--;
    } else
        at = p->used;
    if (at + cap > CELL_CAP || p->nruns >= RUN_CAP)
        return -1;
    if (at == p->used)
        p->used += cap;
    p->runs[p->nruns][0] = at;
    p->runs[p->nruns][1] = cap;
    return p->nruns++;
}

static void slice_free(struct SlicePool *p, int r) {
    if (r < 0 || p->nfree >= RUN_CAP)
        return;
    p->free_runs[p->nfree][0] = p->runs[r][0];
    p->free_runs[p->nfree][1] = p->runs[r][1];
    p->nfree++;
}

static void take_snapshot(struct Snap *s, const struct SlotPool *slots,
                          const struct SlicePool *slices) {
    int i;
    int j;
    s->used = slots->used;
    s->head = slots->head;
    s->nruns = slices->nruns;
    s->nfree = slices->nfree;
    s->used_cells = slices->used;
    for (i = 0; i < SLOT_CAP; i++) {
        s->item[i] = slots->item[i];
        s->next[i] = slots->next[i];
    }
    for (i = 0; i < CELL_CAP; i++)
        s->cell[i] = slices->cell[i];
    for (i = 0; i < RUN_CAP; i++) {
        for (j = 0; j < 2; j++) {
            s->runs[i][j] = slices->runs[i][j];
            s->free_runs[i][j] = slices->free_runs[i][j];
        }
    }
}

static void worker(const struct Snap *s) {
    struct SlotPool slots;
    struct SlicePool slices;
    int i;
    int j;
    int slot;
    int run;
    slots.used = s->used;
    slots.head = s->head;
    slices.nruns = s->nruns;
    slices.nfree = s->nfree;
    slices.used = s->used_cells;
    for (i = 0; i < SLOT_CAP; i++) {
        slots.item[i] = s->item[i];
        slots.next[i] = s->next[i];
    }
    for (i = 0; i < CELL_CAP; i++)
        slices.cell[i] = s->cell[i];
    for (i = 0; i < RUN_CAP; i++) {
        for (j = 0; j < 2; j++) {
            slices.runs[i][j] = s->runs[i][j];
            slices.free_runs[i][j] = s->free_runs[i][j];
        }
    }
    slot = slot_alloc(&slots);
    run = slice_alloc(&slices, 2);
    if (run >= 0)
        slices.cell[slices.runs[run][0]] = 30;
    printf("pool worker slot %d, run %d at %d, first cell %d\n", slot, run,
           run >= 0 ? slices.runs[run][0] : -1, run >= 0 ? slices.cell[slices.runs[run][0]] : -1);
    printf("pool worker reused the copied slot and span: %d %d\n", slot == 0, run == 1);
}

int main(void) {
    managed struct SlotPool *slots = cplus_new_array(struct SlotPool, 1);
    managed struct SlicePool *slices = cplus_new_array(struct SlicePool, 1);
    managed struct Snap *snap = cplus_new_array(struct Snap, 1);
    int first;
    int run;
    slot_init(slots);
    slice_init(slices);
    first = slot_alloc(slots);
    slots->item[first] = 10;
    slot_free(slots, first);
    run = slice_alloc(slices, 4);
    slices->cell[slices->runs[run][0] + 1] = 11;
    slice_free(slices, run);
    printf("pool parent slot %d freed, run %d at %d retained\n", first, run, slices->runs[run][0]);
    take_snapshot(snap, slots, slices);
    worker(snap);
    printf("pool parent item %d, cell %d unchanged\n", slots->item[0],
           slices->cell[slices->runs[run][0] + 1]);
    printf("pool parent realloc slot %d, run at %d\n", slot_alloc(slots),
           slices->runs[slice_alloc(slices, 2)][0]);
    return 0;
}
