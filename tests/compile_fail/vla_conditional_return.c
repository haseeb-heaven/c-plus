#include <stddef.h>
int *vla_conditional_return(size_t n, int c) {
  int buf[n];
  return c ? buf : 0;
}
int main(void) { return 0; }
