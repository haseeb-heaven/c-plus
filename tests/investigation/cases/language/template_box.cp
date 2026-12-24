#include <stdio.h>

template <typename T>
struct Box {
  T value;
  T get(void) { return this->value; }
};

template <typename T>
T add(T a, T b) { return a + b; }

int main(void) {
  Box<int> box;
  box.value = 41;
  Box<double> real;
  real.value = 2.5;
  printf("int=%d double=%.1f add=%d %.1f size=%zu\n", box.get(), real.get(), add(20, 22), add(1.5, 2.5), sizeof(Box<int>));
  return 0;
}
