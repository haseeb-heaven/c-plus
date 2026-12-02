#include "gs.hp"

/* Inspired by Goose 13_linked_list. C+ keeps the same sentinel + freelist idea
 * with bounded integer indices instead of self-relative addresses. Original C+.
 */
#define LL_CAP 16
#define LL_END 0

struct Node {
    int val;
    int prev;
    int next;
    int used;
};

static struct Node nodes[LL_CAP];
static int free_head = -1;
static int slots = 1; /* slot 0 is the sentinel */

static int alloc_slot(int v) {
    int s;
    if (free_head >= 0) {
        s = free_head;
        free_head = nodes[s].next;
    } else {
        s = slots++;
        if (s >= LL_CAP)
            return -1;
    }
    nodes[s].val = v;
    nodes[s].used = 1;
    nodes[s].prev = s;
    nodes[s].next = s;
    return s;
}

static void free_slot(int s) {
    nodes[s].used = 0;
    nodes[s].next = free_head;
    free_head = s;
}

static void insert_after(int p, int v) {
    int n = alloc_slot(v);
    if (n < 0 || n == LL_END)
        return;
    nodes[n].prev = p;
    nodes[n].next = nodes[p].next;
    nodes[nodes[n].next].prev = n;
    nodes[p].next = n;
}

static void remove_node(int n) {
    nodes[nodes[n].prev].next = nodes[n].next;
    nodes[nodes[n].next].prev = nodes[n].prev;
    free_slot(n);
}

static void push_front(int v) {
    insert_after(LL_END, v);
}

static void push_back(int v) {
    insert_after(nodes[LL_END].prev, v);
}

static int pop_front(void) {
    int n = nodes[LL_END].next;
    int v;
    if (n == LL_END)
        return -1;
    v = nodes[n].val;
    remove_node(n);
    return v;
}

static void show(const char *label) {
    int n = nodes[LL_END].next;
    printf("linked_list %s:", label);
    while (n != LL_END) {
        printf(" %d", nodes[n].val);
        n = nodes[n].next;
    }
    printf("   (%d slots)\n", slots);
}

int main(void) {
    int v;
    int a;
    int b;
    int next;

    nodes[LL_END].prev = LL_END;
    nodes[LL_END].next = LL_END;
    nodes[LL_END].used = 1;

    for (v = 1; v <= 5; v++)
        push_back(v * 10);
    push_front(5);
    show("built");

    /* Read the successor before the callback, which may free this node. */
    v = nodes[LL_END].next;
    while (v != LL_END) {
        next = nodes[v].next;
        if (nodes[v].val % 20 == 0)
            remove_node(v);
        v = next;
    }
    show("evens removed");

    push_back(7);
    push_back(8);
    push_back(9);
    show("three more");

    {
        int p1 = pop_front();
        int p2 = pop_front();
        printf("linked_list popped %d and %d\n", p1, p2);
    }
    show("after pops");

    /* Move-to-front: unlink then relink, without touching the slot count. */
    v = nodes[LL_END].next;
    while (v != LL_END) {
        next = nodes[v].next;
        if (nodes[v].val == 9) {
            a = nodes[v].prev;
            b = nodes[v].next;
            nodes[a].next = b;
            nodes[b].prev = a;
            nodes[v].prev = LL_END;
            nodes[v].next = nodes[LL_END].next;
            nodes[nodes[v].next].prev = v;
            nodes[LL_END].next = v;
        }
        v = next;
    }
    show("9 moved to front");

    printf("linked_list backwards:");
    v = nodes[LL_END].prev;
    while (v != LL_END) {
        printf(" %d", nodes[v].val);
        v = nodes[v].prev;
    }
    printf("\n");
    printf("linked_list node %zu bytes: value and two 4-byte links\n", sizeof(struct Node));
    return 0;
}
