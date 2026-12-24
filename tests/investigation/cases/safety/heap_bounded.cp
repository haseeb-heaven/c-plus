#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  const size_t chunk = 4u * 1024u * 1024u;
  int rounds = 0;
  for (int i = 0; i < 8; i++) {
    unsigned char *p = (unsigned char *)malloc(chunk);
    if (p == NULL) {
      break;
    }
    memset(p, (int)(i + 1), chunk);
    rounds++;
    free(p);
  }
  printf("rounds=%d chunk=%zu\n", rounds, chunk);
  return 0;
}
