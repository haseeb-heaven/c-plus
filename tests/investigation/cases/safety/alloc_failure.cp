#include <stdio.h>
#include <stdlib.h>

int main(void) {
  void *p = malloc((size_t)-1 / 2);
  printf("%s\n", p == NULL ? "alloc-failed" : "unexpected");
  if (p != NULL) {
    free(p);
  }
  return 0;
}
