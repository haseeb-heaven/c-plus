/* spec: OWN-4 -- owned requires a resource type. */
#include <stdio.h>

int main(void) {
    owned int x = 5;
    printf("%d\n", x);
    return 0;
}
