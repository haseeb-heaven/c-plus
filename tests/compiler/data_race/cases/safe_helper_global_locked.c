#include <stdio.h>
#include <pthread.h>
static int g; static pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;
static void inc(void){ pthread_mutex_lock(&m); g++; pthread_mutex_unlock(&m); }
static void *w(void *p){ (void)p; inc(); return 0; }
int main(void){ pthread_t a,b; pthread_create(&a,0,w,0); pthread_create(&b,0,w,0); pthread_join(a,0); pthread_join(b,0); printf("%d\n",g); return 0; }
