#include <stdlib.h>
/* SAFE: the heap struct is checked, its fields are in bounds, and it is freed once. */
struct Node { int id; int next; };
int node_id(void) {
    struct Node *n = malloc(sizeof(*n));
    if (n == NULL) return -1;
    n->id = 9; n->next = 0;
    int v = n->id;
    free(n);
    return v;
}

int main(void) { return 0; }
