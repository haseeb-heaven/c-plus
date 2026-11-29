/* CTL set: typed ordered set (upstream rurban/ctl, MIT, vendored). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define POD
#define T int
#include <ctl/set.h>
static int cmp_int(int *a, int *b) { return (*a > *b) - (*a < *b); }
#undef T
#undef POD
#define CTL_SET_MULTI
#define POD
#define T long
#include <ctl/set.h>
static int less_long(long *a, long *b) { return *a < *b; }
int main(void){
    set_int s = set_int_init(cmp_int);
    for (int i = 0; i < 10; ++i) set_int_insert(&s, i);
    set_int_insert(&s, 5);          /* duplicate ignored */
    assert(s.size == 10);
    assert(set_int_contains(&s, 3));
    set_int_erase(&s, 3);
    assert(!set_int_contains(&s, 3));
    assert(s.size == 9);
    set_int_clear(&s);
    assert(s.size == 0);
    set_int_free(&s);
    set_long multi = set_long_init(less_long);
    set_long_insert_multi(&multi, 2);
    set_long_it found = set_long_find(&multi, 2);
    long *stable = found.ref;
    set_long_insert_multi(&multi, 1);
    set_long_insert_multi(&multi, 2);
    set_long_insert_multi(&multi, 3);
    assert(multi.size == 4);
    found = set_long_find(&multi, 2);
    assert(found.ref == stable);
    assert(set_long_contains(&multi, 2));
    assert(set_long_erase_key(&multi, 2) == 2);
    assert(multi.size == 2);
    found = set_long_begin(&multi);
    assert(*found.ref == 1);
    set_long_free(&multi);
    printf("ctl_set: ok\n");
    return 0;
}
