/* VLA lifetime escape reproducer (bugcat6): returning the array pointer. */
#include <stddef.h>
int *return_vla(size_t n) {
  int row[n];
  row[0] = 1;
  return row;
}
int main(void) { return 0; }
