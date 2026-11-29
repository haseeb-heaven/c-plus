#include <stdio.h>
#include <pthread.h>
#include "cplus/cplus.h"
static void *shared_obj;
static void *w(void *p){ (void)p; cplus_release(shared_obj); return 0; }
int main(void){ pthread_t a,b; shared_obj = cplus_alloc(64); pthread_create(&a,0,w,0); pthread_create(&b,0,w,0); pthread_join(a,0); pthread_join(b,0); return 0; }
