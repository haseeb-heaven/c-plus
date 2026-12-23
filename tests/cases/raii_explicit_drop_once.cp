/* Issue #288: an explicit destructor call followed by scope exit must run the
 * destructor exactly once.  The automatic cleanup obligation of the binding is
 * discharged by the call instead of being replayed on a zeroed handle. */
#include <stdio.h>

int destructor_count = 0;

resource struct Buffer {
    int value;
};

void Buffer_drop(Buffer *b) {
    destructor_count++;
    printf("destructor invocation %d, value %d\n",
           destructor_count, b->value);
}

int main(void) {
    Buffer b = {42};
    Buffer_drop(&b);
    printf("after explicit destructor: count=%d\n", destructor_count);
    return 0;
}
