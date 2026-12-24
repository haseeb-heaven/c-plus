#include <stdio.h>

/* The b == 0 guard is evaluated before the remainder, but the token-level
 * arithmetic analysis does not treat it as a proof and warns anyway. */
static int gcd(int a, int b) { return b == 0 ? a : gcd(b, a % b); }

int main(void) {
  printf("gcd=%d\n", gcd(1071, 462));
  return 0;
}
