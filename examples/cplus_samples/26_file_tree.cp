#include "gs.hp"

/* Inspired by the directory-tree sample: an N-ary tree of pool slots whose
 * child lists are runs in a second pool. Original C+ code. Links are bounded
 * integer indices; freeing a subtree returns its runs and slots for reuse. */
#define NODE_CAP 64
#define RUN_CAP 128
#define NAME_CAP 16

struct FNode {
    char name[NAME_CAP];
    int run;
    int len;
    int cap;
    int live;
};

static int free_slots[NODE_CAP];
static int nfree_slots;
static int free_runs[RUN_CAP][2]; /* {start, capacity} */
static int nfree_runs;
static int used_slots;
static int used_runs;

static int alloc_slot(struct FNode *nodes, const char *name) {
    int at;
    if (nfree_slots > 0)
        at = free_slots[--nfree_slots];
    else
        at = used_slots++;
    if (at >= NODE_CAP)
        return -1;
    snprintf(nodes[at].name, NAME_CAP, "%s", name);
    nodes[at].run = -1;
    nodes[at].len = 0;
    nodes[at].cap = 0;
    nodes[at].live = 1;
    return at;
}

static int alloc_run(int *runs, int cap) {
    int at;
    int i;
    int found = -1;
    for (i = 0; i < nfree_runs; i++) {
        if (free_runs[i][1] >= cap) {
            found = i;
            break;
        }
    }
    if (found >= 0) {
        at = free_runs[found][0];
        free_runs[found][0] = free_runs[nfree_runs - 1][0];
        free_runs[found][1] = free_runs[nfree_runs - 1][1];
        nfree_runs--;
    } else
        at = used_runs;
    if (at + cap > RUN_CAP)
        return -1;
    if (at == used_runs)
        used_runs = at + cap;
    for (i = 0; i < cap; i++)
        runs[at + i] = -1;
    return at;
}

static void free_run(int at, int cap) {
    if (at < 0)
        return;
    if (nfree_runs < RUN_CAP) {
        free_runs[nfree_runs][0] = at;
        free_runs[nfree_runs][1] = cap;
        nfree_runs++;
    }
}

static int grow(struct FNode *nodes, struct FNode *d, int *runs) {
    int newcap = d->cap == 0 ? 2 : d->cap * 2;
    int newrun = alloc_run(runs, newcap);
    int i;
    if (newrun < 0)
        return 0;
    for (i = 0; i < d->len; i++)
        runs[newrun + i] = runs[d->run + i];
    free_run(d->run, d->cap);
    d->run = newrun;
    d->cap = newcap;
    return 1;
}

static void link(struct FNode *nodes, struct FNode *d, int *runs, int child) {
    if (d->len == d->cap && !grow(nodes, d, runs))
        return;
    runs[d->run + d->len++] = child;
}

static int unlink(struct FNode *d, int *runs, int child) {
    int i;
    for (i = 0; i < d->len; i++) {
        if (runs[d->run + i] == child) {
            int k;
            for (k = i; k + 1 < d->len; k++)
                runs[d->run + k] = runs[d->run + k + 1];
            d->len--;
            return child;
        }
    }
    return -1;
}

static void release(struct FNode *nodes, int *runs, int at) {
    int i;
    for (i = 0; i < nodes[at].len; i++) {
        int c = runs[nodes[at].run + i];
        if (c >= 0)
            release(nodes, runs, c);
    }
    free_run(nodes[at].run, nodes[at].cap);
    nodes[at].live = 0;
    nodes[at].len = 0;
    nodes[at].cap = 0;
    nodes[at].run = -1;
    if (nfree_slots < NODE_CAP)
        free_slots[nfree_slots++] = at;
}

static int add(struct FNode *nodes, int *runs, int parent, const char *name) {
    int at = alloc_slot(nodes, name);
    if (at >= 0)
        link(nodes, &nodes[parent], runs, at);
    return at;
}

static void remove_node(struct FNode *nodes, int *runs, int parent, int child) {
    int at = unlink(&nodes[parent], runs, child);
    if (at >= 0)
        release(nodes, runs, at);
}

static void move_node(struct FNode *nodes, int *runs, int from, int child, int to) {
    link(nodes, &nodes[to], runs, unlink(&nodes[from], runs, child));
}

static int show(struct FNode *nodes, int *runs, int at, int depth, char *out, int cap, int *n) {
    int i;
    int count = 1;
    for (i = 0; i < depth; i++) {
        if (*n + 2 < cap) {
            out[(*n)++] = ' ';
            out[(*n)++] = ' ';
        }
    }
    i = 0;
    while (nodes[at].name[i] != 0 && *n + 1 < cap)
        out[(*n)++] = nodes[at].name[i++];
    if (*n + 1 < cap) {
        out[(*n)++] = '\n';
        out[*n] = 0;
    }
    for (i = 0; i < nodes[at].len; i++) {
        int c = runs[nodes[at].run + i];
        if (c >= 0)
            count += show(nodes, runs, c, depth + 1, out, cap, n);
    }
    return count;
}

static void listing(struct FNode *nodes, int *runs, const char *what) {
    char out[1024];
    int n = 0;
    int live = show(nodes, runs, 0, 0, out, (int)sizeof(out), &n);
    printf("tree -- %s: %d nodes in %d slots, %d links in %d cells\n", what, live, used_slots,
           live - 1, used_runs);
    printf("%s", out);
}

int main(void) {
    managed struct FNode *nodes = cplus_new_array(struct FNode, NODE_CAP);
    managed int *runs = cplus_new_array(int, RUN_CAP);
    int root = alloc_slot(nodes, "/");
    int home;
    int ann;
    int todo;
    int bob;
    int etc;
    int carl;

    home = add(nodes, runs, root, "home/");
    ann = add(nodes, runs, home, "ann/");
    add(nodes, runs, ann, "notes.txt");
    todo = add(nodes, runs, ann, "todo.txt");
    bob = add(nodes, runs, home, "bob/");
    add(nodes, runs, bob, "game.sav");
    etc = add(nodes, runs, root, "etc/");
    add(nodes, runs, etc, "hosts");
    listing(nodes, runs, "built");

    remove_node(nodes, runs, home, bob);
    listing(nodes, runs, "rm -r /home/bob");
    carl = add(nodes, runs, home, "carl/");
    add(nodes, runs, carl, "a.txt");
    listing(nodes, runs, "mkdir /home/carl, touch a.txt");

    move_node(nodes, runs, ann, todo, etc);
    listing(nodes, runs, "mv /home/ann/todo.txt /etc");
    for (int i = 0; i < 3; i++) {
        char name[12];
        snprintf(name, sizeof(name), "log%d", i);
        add(nodes, runs, etc, name);
    }
    add(nodes, runs, ann, "b.txt");
    add(nodes, runs, carl, "c.txt");
    listing(nodes, runs, "more files");
    return 0;
}
