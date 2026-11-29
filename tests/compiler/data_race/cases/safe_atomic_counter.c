#include <stdio.h>
#include <pthread.h>
#include <stdatomic.h>
static atomic_int c;
static void *w(void *p){ (void)p; atomic_fetch_add(&c,1); return 0; }
int main(void){ pthread_t a,b; pthread_create(&a,0,w,0); pthread_create(&b,0,w,0); pthread_join(a,0); pthread_join(b,0); printf("%d\n",atomic_load(&c)); return 0; }
