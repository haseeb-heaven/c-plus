#include <stdio.h>
#include <pthread.h>
static pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER; static int g;
static void *w(void *p){ pthread_mutex_lock(&m); if(p){ pthread_mutex_unlock(&m); return 0; } g++; pthread_mutex_unlock(&m); return 0; }
int main(void){ pthread_t t; pthread_create(&t,0,w,0); pthread_join(t,0); return 0; }
