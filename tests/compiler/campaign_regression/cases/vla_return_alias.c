/* VLA lifetime escape through an alias. */
#include <stddef.h>
int *alias_vla(size_t n) {
  int buf[n];
  buf[0] = 1;
  int *p = buf;
  return p;
}
int main(void) { return 0; }
