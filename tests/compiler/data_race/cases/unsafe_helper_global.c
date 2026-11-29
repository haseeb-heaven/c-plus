#include <stdio.h>
#include <pthread.h>
static int g;
static void inc(void){ g++; }
static void *w(void *p){ (void)p; inc(); return 0; }
int main(void){ pthread_t a,b; pthread_create(&a,0,w,0); pthread_create(&b,0,w,0); pthread_join(a,0); pthread_join(b,0); printf("%d\n",g); return 0; }
