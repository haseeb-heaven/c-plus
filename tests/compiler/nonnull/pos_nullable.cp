#include <cplus/cplus.h>
CPLUS_NULLABLE int *a = NULL;
int *cplus_nullable b = NULL;
static CPLUS_NULLABLE int *maybe_null(void) { return NULL; }
static void takes(CPLUS_NULLABLE int *p) { (void)p; }
int main(void) {
  CPLUS_NULLABLE int *c = NULL; (void)c;
  a = NULL;
  b = 0;
  takes(NULL);
  return maybe_null() == NULL;
}
