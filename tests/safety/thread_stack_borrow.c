#include <pthread.h>
static void *worker(void *arg) { (void)arg; return NULL; }
int main(void) {
  int local = 1;
  pthread_t t;
  if (pthread_create(&t, NULL, worker, &local) != 0) return 1;
  pthread_join(t, NULL);
  return local;
}
