#include <stdio.h>
#include <stdlib.h>
#include <time.h>
int main(void) {
  int *p = (int *)malloc(4 * sizeof(int));
  if (!p) return 2;
  p[0] = 11; p[1] = 22; p[2] = 33; p[3] = 44;
  printf("p0=%d p3=%d\n", p[0], p[3]);
  free(p);
  void *q = calloc(16, 1);
  printf("calloc=%s\n", q ? "ok" : "fail");
  free(q);
  const char *e = getenv("CPLUS_WASM_UNSET_VAR");
  printf("env=%s\n", e ? e : "(unset)");
  time_t t = time(NULL);
  printf("time_ok=%d\n", t >= 0 ? 1 : 0);
  int *r = (int *)malloc((size_t)-1);
  printf("huge=%s\n", r ? "allocated" : "null");
  return 0;
}
