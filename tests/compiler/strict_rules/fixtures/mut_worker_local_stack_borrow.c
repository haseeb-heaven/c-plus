/* ADVERSARIAL mutation (WORKER-DATASTACK): a stack scratch buffer handed to a worker. */
#include <pthread.h>
struct scratch { int top; int data[8]; };
static void *worker(void *arg) { struct scratch *s = (struct scratch *)arg; s->data[s->top++] = 1; return 0; }
int main(void) { struct scratch local = {0}; pthread_t t; pthread_create(&t, 0, worker, &local); pthread_join(t, 0); return 0; }
