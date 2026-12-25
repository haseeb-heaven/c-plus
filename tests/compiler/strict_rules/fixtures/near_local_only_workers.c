/* ADVERSARIAL near-miss (RACE-PREVENTION): each worker touches only its own stack. */
#include <pthread.h>
static void *worker(void *arg) { (void)arg; int local = 0; local++; return 0; }
int main(void) { pthread_t a, b; if (pthread_create(&a, 0, worker, 0) != 0) return 1; if (pthread_create(&b, 0, worker, 0) != 0) return 1; pthread_join(a, 0); pthread_join(b, 0); return 0; }
