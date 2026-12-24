/* VLA lifetime escape reproducer (bugcat4): returning an element address. */
#include <stddef.h>
int *escape_vla_element(size_t n) {
  int buf[n];
  buf[0] = 1;
  return &buf[0];
}
int main(void) { return 0; }
