#include <stddef.h>
int *vla_alias_return(size_t n) {
  int buf[n];
  int *p = buf;
  return p;
}
int main(void) { return 0; }
