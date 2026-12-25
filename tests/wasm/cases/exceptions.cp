#include <stdio.h>
#include "cplus/cplus.h"
static int get_code(void) { return 7; }
int main(void) {
  try {
    throw get_code();
  } catch (Exception e) {
    printf("caught %d\n", e.code);
  }
  try {
    throw 3;
  } catch (Exception e) {
    printf("plain %d\n", e.code);
  }
  return 0;
}
