#include <pthread.h>
struct S { int value; };
static struct S obj;
static struct S *g = &obj;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static void lockit(void) { pthread_mutex_lock(&m); }
static void unlockit(void) { pthread_mutex_unlock(&m); }
static void *w(void *p) { (void)p; lockit(); g->value++; unlockit(); return p; }
int main(void) { pthread_t a = 0, b = 0; pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0); pthread_join(a, 0); pthread_join(b, 0); return 0; }
