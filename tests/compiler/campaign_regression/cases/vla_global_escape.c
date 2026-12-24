/* VLA lifetime escape by storing the pointer in a global. */
#include <stddef.h>
int *g;
void escape_vla(size_t n) {
  int buf[n];
  buf[0] = 1;
  g = buf;
}
int main(void) { return 0; }
