#include <pthread.h>
#include <stdio.h>
static void *work(void *a) { (void)a; return a; }
int main(void) {
  pthread_t t;
  if (pthread_create(&t, NULL, work, NULL) != 0) return 2;
  pthread_join(t, NULL);
  return 0;
}
