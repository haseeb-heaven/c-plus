/* ADVERSARIAL mutation (THREAD-OWNERSHIP): two workers release the same owner. */
#include <pthread.h>
#include "cplus/cplus.h"
static void *shared_obj;
static void *worker(void *arg) { (void)arg; cplus_release(shared_obj); return 0; }
int main(void) { pthread_t a, b; shared_obj = cplus_alloc(64); pthread_create(&a, 0, worker, 0); pthread_create(&b, 0, worker, 0); pthread_join(a, 0); pthread_join(b, 0); return 0; }
