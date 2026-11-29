#include <stdio.h>
#include <pthread.h>
#include <stdint.h>
#include "cplus/cplus.h"
struct scratch { int top; int data[8]; };
static void *w(void *p){ struct scratch *s = (struct scratch *)(uintptr_t)p; int i; for(i=0;i<8;i++) s->data[s->top++] = i; return 0; }
int main(void){ pthread_t a,b; void *sa=cplus_alloc(sizeof(struct scratch)); void *sb=cplus_alloc(sizeof(struct scratch)); pthread_create(&a,0,w,(void*)(uintptr_t)sa); pthread_create(&b,0,w,(void*)(uintptr_t)sb); pthread_join(a,0); pthread_join(b,0); cplus_release(sa); cplus_release(sb); return 0; }
