/* Bug: storing a local VLA address into a global leaves a dangling pointer. */
#include <stddef.h>

int *saved;
void vla_global_escape(size_t n) {
  int buf[n];
  saved = buf;
}

int main(void) { return 0; }
