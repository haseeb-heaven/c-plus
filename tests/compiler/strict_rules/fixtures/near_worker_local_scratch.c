/* ADVERSARIAL near-miss (WORKER-DATASTACK): one heap-backed scratch bump stack per worker. */
#include <pthread.h>
#include <stdint.h>
#include "cplus/cplus.h"
struct scratch { int top; int data[8]; };
static void *worker(void *arg) { struct scratch *s = (struct scratch *)(uintptr_t)arg; int i; for (i = 0; i < 8; i++) s->data[s->top++] = i; return 0; }
int main(void) { pthread_t a, b; void *sa = cplus_alloc(sizeof(struct scratch)); void *sb = cplus_alloc(sizeof(struct scratch)); if (pthread_create(&a, 0, worker, (void *)(uintptr_t)sa) != 0) { cplus_release(sa); cplus_release(sb); return 1; } if (pthread_create(&b, 0, worker, (void *)(uintptr_t)sb) != 0) { pthread_join(a, 0); cplus_release(sa); cplus_release(sb); return 1; } pthread_join(a, 0); pthread_join(b, 0); cplus_release(sa); cplus_release(sb); return 0; }
