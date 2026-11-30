#include <stdio.h>
#include <stdlib.h>

typedef struct Entry {
  int value;
} Entry;

typedef struct Pair {
  int a;
  int b;
} Pair;

int main(void) {
  Entry **buckets = (Entry **)calloc(2, sizeof(*buckets));
  if (!buckets)
    return 1;
  Entry item;
  item.value = 21;
  buckets[0] = &item;

  Pair x[2], y[2];
  x[0].a = 2;
  y[1].b = 3;

  int scale = 2;
  int *ptr = &item.value;
  int mul = scale * *ptr;

  printf("b=%d sum=%d mul=%d\n", buckets[0]->value, x[0].a + y[1].b, mul);
  free(buckets);
  return 0;
}
