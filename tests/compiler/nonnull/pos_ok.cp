#include <stddef.h>
static int value = 7;
static int *valid(void) { return &value; }
static void takes(int *p) { (void)p; }
int main(void) {
  int *p = &value;
  p = valid();
  takes(p);
  return *p - 7;
}
