/* ADVERSARIAL mutation (RACE-PREVENTION): volatile does not synchronise. */
#include <pthread.h>
static volatile int counter;
static void *worker(void *arg) { (void)arg; counter++; return 0; }
int main(void) { pthread_t a, b; pthread_create(&a, 0, worker, 0); pthread_create(&b, 0, worker, 0); pthread_join(a, 0); pthread_join(b, 0); return counter; }
