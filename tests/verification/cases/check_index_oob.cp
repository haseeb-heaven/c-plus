/* Direct call to the modelled index guard with index == count.
 * Expected: an Eva alarm on the model's index < count assertion. */
#include <stddef.h>
extern size_t cplus_check_index(size_t index, size_t count,
                                const char *file, int line,
                                const char *expr);
int main(void) {
    return (int)cplus_check_index(4, 4, "index.cp", 1, "a[i]");
}
