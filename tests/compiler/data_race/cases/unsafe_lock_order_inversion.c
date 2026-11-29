#include <stdio.h>
#include <pthread.h>
static pthread_mutex_t a=PTHREAD_MUTEX_INITIALIZER, b=PTHREAD_MUTEX_INITIALIZER;
static void *w1(void*p){ (void)p; pthread_mutex_lock(&a); pthread_mutex_lock(&b); pthread_mutex_unlock(&b); pthread_mutex_unlock(&a); return 0; }
static void *w2(void*p){ (void)p; pthread_mutex_lock(&b); pthread_mutex_lock(&a); pthread_mutex_unlock(&a); pthread_mutex_unlock(&b); return 0; }
int main(void){ pthread_t t; pthread_create(&t,0,w1,0); pthread_join(t,0); pthread_create(&t,0,w2,0); pthread_join(t,0); return 0; }
