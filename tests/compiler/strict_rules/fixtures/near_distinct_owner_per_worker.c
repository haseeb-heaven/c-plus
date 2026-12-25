/* ADVERSARIAL near-miss (THREAD-OWNERSHIP): each worker owns and releases its own block. */
#include <pthread.h>
#include "cplus/cplus.h"
static void *worker(void *arg) { (void)arg; void *q = cplus_alloc(64); if (q != 0) cplus_release(q); return 0; }
int main(void) { pthread_t a, b; if (pthread_create(&a, 0, worker, 0) != 0) return 1; if (pthread_create(&b, 0, worker, 0) != 0) return 1; pthread_join(a, 0); pthread_join(b, 0); return 0; }
