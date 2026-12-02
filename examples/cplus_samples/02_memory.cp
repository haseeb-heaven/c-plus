#include "gs.hp"
#include "stdlib/error.hp"
#include "stdlib/alloc_iface.hp"
#include "stdlib/datastack.hp"

/* The TLS descriptor is normally provided by libcplus_hardened.a; linking a
 * single sample against the small C+ runtime requires the one definition. */
__thread stdlib_datastack stdlib_tls_datastack;

/* Inspired by Goose 02_memory: make storage lifetimes visible. Original C+. */
struct Item {
    int id;
    float weight;
};

struct Row {
    char label[12];
    int cells[8];
    int used;
};

int main(void) {
    error err = error();
    stdlib_datastack *ds = stdlib_thread_datastack(&err);
    managed struct Item *items = cplus_new_array(struct Item, 100001);
    managed int *a = cplus_new_array(int, 4);
    managed int *b = cplus_new_array(int, 4);
    managed int *stack = cplus_new_array(int, 8);
    managed struct Row *rows = cplus_new_array(struct Row, 3);
    struct Item *first;
    int n = 0;
    int i;
    int popped = 0;
    int top = 0;
    int slot_next[4] = {1, 2, 3, -1};
    int slot_live[4] = {0, 0, 0, 0};
    int s0, s1, s2;
    size_t bytes = 0;
    size_t round;

    if (ds == (stdlib_datastack *)0) {
        print("memory datastack unavailable");
        return 1;
    }

    /* An element reference survives later appends because C+ allocations
     * do not move while their owner is alive. */
    first = &items[0];
    items[n].id = 1;
    items[n].weight = 0.5f;
    n++;
    for (i = 2; i <= 100000; i++) {
        items[n].id = i;
        items[n].weight = (float)i * 0.5f;
        n++;
    }
    first->weight = 99.5f;
    printf("memory %d items, first weight %.1f, checked len %d\n", n, (double)items[0].weight,
           (int)items.len);

    /* One scratch scope rewinds the bump pointer in a single store. */
    for (round = 0; round < 3; round++) {
        stdlib_scratch_scope guard = stdlib_scratch_scope(ds);
        void *scratch = stdlib_datastack_alloc(ds, 10000u, 16u, &err);
        if (scratch == (void *)0) {
            print("memory scratch refused");
            return 1;
        }
        memset(scratch, (int)round, 10000u);
        printf("memory round %zu: 10000 bytes of scratch\n", round);
        guard.drop();
    }

    /* A line buffer written with a checked bounded formatter. */
    {
        char line[32];
        for (i = 1; i <= 3; i++) {
            snprintf(line, sizeof(line), "line %d of 3", i);
            printf("memory %s\n", line);
        }
    }

    /* Five inline strings: lengths and bytes stay next to each other. */
    {
        char word[16];
        for (i = 0; i < 5; i++) {
            snprintf(word, sizeof(word), "word%d", i);
            bytes += strlen(word);
        }
    }
    printf("memory 5 words, %zu bytes of text, %zu bytes with lengths\n", bytes, bytes + 5u * 4u);

    /* A copy is explicit: a and b are separate checked allocations. */
    a[0] = 1;
    a[1] = 2;
    a[2] = 3;
    for (i = 0; i < 3; i++)
        b[i] = a[i];
    b[3] = 4;
    GS_PRINT_INTS("memory copy", a, 3);
    GS_PRINT_INTS("memory extended", b, 4);

    for (i = 0; i < 5; i++)
        stack[top++] = i * 10;
    while (top > 2) {
        top--;
        popped += stack[top];
    }
    printf("memory stack popped %d, left %d\n", popped, top);

    /* Flat rows: an inline label and an inline limited cell array. */
    for (i = 0; i < 3; i++) {
        snprintf(rows[i].label, sizeof(rows[i].label), "row%d", i);
    }
    for (i = 0; i < 3; i++) {
        int c;
        rows[i].used = i + 1;
        for (c = 0; c < rows[i].used; c++)
            rows[i].cells[c] = i * 10 + c;
        printf("memory %s:", rows[i].label);
        for (c = 0; c < rows[i].used; c++)
            printf(" %d", rows[i].cells[c]);
        printf(" (%d/8)\n", rows[i].used);
    }

    /* Bounded slot pool with a freelist: no allocator, stable addresses. */
    s0 = 0;
    slot_next[0] = 1;
    slot_live[s0] = 1;
    s1 = 1;
    slot_next[1] = 2;
    slot_live[s1] = 1;
    slot_live[s0] = 0;
    slot_next[s0] = -1;
    s2 = s0;
    slot_live[s2] = 1;
    printf("memory slots %d %d %d, pool length 2\n", s0, s1, s2);
    slot_live[s2] = 0;
    printf("memory pool length after free 1\n");
    return 0;
}
