/* spec: CLS-3 -- a constructor may be declared = delete or = default. */
#include <stdio.h>

class Closed {
    int value;
    Closed(int v) = delete;
};

class Open {
    int value;
    Open(void) = default;
};

int main(void) {
    Open o;
    printf("open %zu\n", sizeof(o));
    (void)sizeof(Closed);
    return 0;
}
