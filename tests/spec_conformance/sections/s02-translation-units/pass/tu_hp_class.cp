/* spec: TU-4 -- a class declared in a .hp header keeps its methods and
 * constructor sugar in the including unit. */
#include <stdio.h>
#include "tu_class_helper.hp"

int main(void) {
    Counter c = Counter(7);
    printf("counter %d\n", c.get());
    return 0;
}
