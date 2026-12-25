#include <stdio.h>
#include "stdlib/ctl/string.hp"
int main(void) {
  string<arena> s;
  s.append("hello");
  s.append(" world");
  printf("[%s] len=%zu\n", s.c_str(), s.size());
  return 0;
}
