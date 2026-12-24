/* VLA runtime lengths, sizeof(a)/sizeof a, comma declarators and a VLA type
 * name in sizeof must all agree with C99 behaviour. */
#include <stdio.h>

int main(void) {
  int ns[4] = {1, 3, 5, 7};
  for (int k = 0; k < 4; k++) {
    int n = ns[k];
    int a[n];
    for (int i = 0; i < n; i++) a[i] = i + 1;
    printf("%d %zu %zu %d %d\n", n, sizeof a, sizeof(a), a[0], a[n - 1]);
  }
  int n = 5, b[n];
  for (int i = 0; i < n; i++) b[i] = i + 1;
  printf("%zu %zu %d\n", sizeof b, sizeof(b), b[4]);
  printf("%zu\n", sizeof(int[n]));
  return 0;
}
