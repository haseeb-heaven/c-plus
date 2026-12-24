#include <stddef.h>

typedef struct Pair Pair;
struct Pair {
  int a;
  int b;
};
typedef Pair *PairPtr;

static void use(PairPtr p) { (void)p; }

int main(void) {
  PairPtr p = NULL;
  use(NULL);
  (void)p;
  return 0;
}
