#include <stdlib.h>
/* SAFE: the callee is the documented owner and frees the freshly allocated
   argument exactly once; the caller never touches it again. */
static void consume(int *p) { if (p != NULL) free(p); }
void producer(void) {
    int *p = malloc(sizeof(*p));
    consume(p);
}

int main(void) { return 0; }
