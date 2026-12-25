#include <stdio.h>
#include "cplus/cplus.h"
class Buffer {
  int v;
public:
  Buffer(int x) { this->v = x; }
  void drop(void) { printf("drop %d\n", this->v); }
};
int main(void) {
  { Buffer b = Buffer(5); }
  defer { printf("defer ran\n"); }
  printf("after\n");
  return 0;
}
