#include "gs.hp"

/* Inspired by Goose 14_bst: one flat node array, integer child links and
 * recursive walks with caller-owned output. Original C+ code. */
#define BST_CAP 512
#define BST_NONE (-1)

struct Node {
    int key;
    int count;
    int left;
    int right;
};

static int used = 0;

static int new_node(struct Node *nodes, int key) {
    int i;
    if (used >= BST_CAP)
        return BST_NONE;
    i = used++;
    nodes[i].key = key;
    nodes[i].count = 1;
    nodes[i].left = BST_NONE;
    nodes[i].right = BST_NONE;
    return i;
}

static void insert(struct Node *nodes, int key) {
    int cur;
    int child;
    if (used == 0) {
        new_node(nodes, key);
        return;
    }
    cur = 0;
    for (;;) {
        if (key == nodes[cur].key) {
            nodes[cur].count++;
            return;
        }
        child = key < nodes[cur].key ? nodes[cur].left : nodes[cur].right;
        if (child != BST_NONE) {
            cur = child;
            continue;
        }
        child = new_node(nodes, key);
        if (child == BST_NONE)
            return;
        if (key < nodes[cur].key)
            nodes[cur].left = child;
        else
            nodes[cur].right = child;
        return;
    }
}

static int find(const struct Node *nodes, int key) {
    int cur = 0;
    if (used == 0)
        return BST_NONE;
    for (;;) {
        if (key == nodes[cur].key)
            return cur;
        cur = key < nodes[cur].key ? nodes[cur].left : nodes[cur].right;
        if (cur == BST_NONE)
            return BST_NONE;
    }
}

static int min_key(const struct Node *nodes) {
    int cur = 0;
    while (nodes[cur].left != BST_NONE)
        cur = nodes[cur].left;
    return nodes[cur].key;
}

static int max_key(const struct Node *nodes) {
    int cur = 0;
    while (nodes[cur].right != BST_NONE)
        cur = nodes[cur].right;
    return nodes[cur].key;
}

static void in_order(const struct Node *nodes, int cur, int *out, int *n) {
    if (cur == BST_NONE)
        return;
    if (nodes[cur].left != BST_NONE)
        in_order(nodes, nodes[cur].left, out, n);
    {
        int c;
        for (c = 0; c < nodes[cur].count; c++)
            out[(*n)++] = nodes[cur].key;
    }
    if (nodes[cur].right != BST_NONE)
        in_order(nodes, nodes[cur].right, out, n);
}

static int height(const struct Node *nodes, int cur) {
    int h = 0;
    if (cur == BST_NONE)
        return 0;
    if (nodes[cur].left != BST_NONE) {
        int lh = height(nodes, nodes[cur].left);
        if (lh > h)
            h = lh;
    }
    if (nodes[cur].right != BST_NONE) {
        int rh = height(nodes, nodes[cur].right);
        if (rh > h)
            h = rh;
    }
    return h + 1;
}

int main(void) {
    managed struct Node *nodes = cplus_new_array(struct Node, BST_CAP);
    managed int *sorted = cplus_new_array(int, 1000);
    managed int *mid = cplus_new_array(int, 64);
    uint32_t seed = 7u;
    int keys[4] = {17, 42, 250, 499};
    int i;
    int n = 0;
    int ok = 1;
    int cx;
    int chained_used;

    for (i = 0; i < 1000; i++)
        insert(nodes, gs_rand_below(&seed, 500));
    printf("bst %d inserts, %d distinct keys, %zu bytes of tree\n", 1000, used,
           (size_t)used * sizeof(nodes[0]));
    printf("bst height %d, min %d, max %d\n", height(nodes, 0), min_key(nodes), max_key(nodes));

    in_order(nodes, 0, sorted, &n);
    printf("bst %d keys in order, first ten [", n);
    for (i = 0; i < 10; i++)
        printf("%s%d", i ? ", " : "", sorted[i]);
    printf("]\n");
    for (i = 1; i < n; i++)
        if (sorted[i - 1] > sorted[i])
            ok = 0;
    printf("bst sorted: %d\n", ok);

    for (i = 0; i < 4; i++) {
        cx = find(nodes, keys[i]);
        if (cx != BST_NONE)
            printf("bst %d present, seen %d times\n", keys[i], nodes[cx].count);
        else
            printf("bst %d absent\n", keys[i]);
    }
    n = 0;
    {
        int stack[64];
        int sp = 0;
        int cur = 0;
        while (cur != BST_NONE || sp > 0) {
            while (cur != BST_NONE) {
                stack[sp++] = cur;
                cur = nodes[cur].left;
            }
            cur = stack[--sp];
            if (nodes[cur].key >= 240 && nodes[cur].key <= 260 && n < 64)
                mid[n++] = nodes[cur].key;
            cur = nodes[cur].right;
        }
    }
    printf("bst keys in 240..260 [");
    for (i = 0; i < n; i++)
        printf("%s%d", i ? ", " : "", mid[i]);
    printf("]\n");

    used = 0;
    chained_used = 0;
    for (i = 0; i < 100; i++) {
        insert(nodes, i);
        chained_used++;
    }
    printf("bst %d sorted inserts: height %d\n", chained_used, height(nodes, 0));
    return 0;
}
