/* Issue #68: repeated borrowed-resource calls must neither transfer
 * ownership nor double-drop the caller's handle. */
#include <stdio.h>

resource struct Box { int id; };
void Box_drop(Box *b) { (void)b; }

static void consume(Box b) {
    b.id = b.id + 1;
    printf("box %d\n", b.id);
}

static void helper(void) {
    Box r = {1};
    consume(r);
    consume(r);
    printf("helper %d\n", r.id);
}

int main(void) {
    Box r = {2};
    helper();
    printf("main %d\n", r.id);
    return 0;
}
