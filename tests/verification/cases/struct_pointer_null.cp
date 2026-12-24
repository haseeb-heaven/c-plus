/* A struct pointer field that may be NULL is dereferenced; the lowered
 * CPLUS_NONNULL wrapper passes it to cplus_check_nonnull.
 * Expected: an Eva alarm at the modelled non-null assertion. */
extern int __VERIFIER_nondet_int(void);

struct Node {
    int *value;
};

int main(void) {
    int slot = 7;
    struct Node node = {&slot};
    struct Node *p = &node;
    if (__VERIFIER_nondet_int()) p->value = 0;
    return *p->value;
}
