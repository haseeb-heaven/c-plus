#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  for (int i = 0; i < 2; i++) {
    unsigned char *p = (unsigned char *)malloc(16);
    if (p == NULL) {
      return 1;
    }
    memset(p, (int)(i + 1), 16);
    printf("%d\n", p[15]);
    free(p);
  }
  return 0;
}
