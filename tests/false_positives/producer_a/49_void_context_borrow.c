#include <stddef.h>
/* SAFE: a void* borrow of a live stack object is cast back to its true type
   and read within the object's lifetime; no ownership is taken. */
int read_context(void *v) {
    int *p = (int *)v;
    return p != NULL ? *p : 0;
}
int use_context(void) { int x = 23; return read_context(&x); }

int main(void) { return 0; }
