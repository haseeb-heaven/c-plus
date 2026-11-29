/* Issue #252 additive: existing auto inference.
 * auto lowers to __typeof__ for an integer literal (.len), a pointer and
 * a struct compound literal; no new inference rule is introduced here.
 */
#include <stdio.h>

struct Count { int n; };

int main(void) {
  int values[] = {4, 5, 6};
  auto n = values.len;
  auto p = &values[0];
  auto sum = values[0] + values[1] + values[2];
  auto c = (struct Count){7};
  printf("N=%d SUM=%d C=%d\n", n, sum, c.n);
  return *p == 4 ? 0 : 1;
}
