#include <stdio.h>
#include <stdlib.h>

int main(void) {
  const size_t chunk = 4u * 1024u * 1024u;
  int rounds = 0;
  for (int i = 0; i < 8; i++) {
    unsigned char *p = (unsigned char *)malloc(chunk);
    if (p == NULL) {
      break;
    }
    for (size_t j = 0; j < chunk; j++) {
      p[j] = (unsigned char)(i + 1);
    }
    rounds++;
    free(p);
  }
  printf("rounds=%d chunk=%zu\n", rounds, chunk);
  return 0;
}
