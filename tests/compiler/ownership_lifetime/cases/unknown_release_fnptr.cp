#include <cplus/cplus.h>
extern void *saved;
typedef void (*rel_t)(void *);
int main(void) { rel_t rel = cplus_release; rel(saved); return 0; }
