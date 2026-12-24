#include <stdio.h>
#include <stdatomic.h>

static _Atomic int counter = 0;

int main(void) {
  atomic_store(&counter, 10);
  atomic_fetch_add(&counter, 32);
  printf("%d\n", atomic_load(&counter));
  return 0;
}
