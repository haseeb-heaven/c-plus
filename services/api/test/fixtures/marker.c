#include <stdio.h>
int main(void) {
  FILE *f = fopen("@MARKER@", "w");
  if (f) { fputs("executed", f); fclose(f); }
  return 0;
}
