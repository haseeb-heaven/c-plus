#include <stdio.h>
#include <stddef.h>

int main(void) {
  int value = 7;
  int *p = &value;
  if (p == NULL) {
    return 1;
  }
  if (p != 0) {
    printf("%d\n", *p);
  }
  return 0;
}
