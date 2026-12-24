#include <stdio.h>

int main(void) {
  int a[4] = {1, 2, 3, 4};
  int i = 0;
  if (scanf("%d", &i) != 1) {
    return 1;
  }
  printf("%d\n", a[i]);
  return 0;
}
