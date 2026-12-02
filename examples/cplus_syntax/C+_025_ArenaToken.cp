/* C+ syntax 025: arena take_checked tokens; stale tokens and early rewinds
 * are refused until every tracked pointer is released.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   TOKEN valid=1 value=77 rewind_refused=1 stale=1 released=1 rewind=1 used=0
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/arena.hp"

int main(void) {
    error status = error();
    stdlib_arena region;
    unsigned long long tracked_token = 0;
    int valid_while_live = 0;
    int rewind_refused = 0;
    int released_ok = 0;
    int stale_after = 0;
    int rewind_ok = 0;
    int observed_value = 0;

    if (stdlib_arena_init(&region, 256u, &status) != STDLIB_OK)
        return 2;
    int *tracked_value =
        (int *)stdlib_arena_take_checked(&region, sizeof(int), 4u, &tracked_token, &status);
    if (tracked_value == (int *)0)
        return 3;
    *tracked_value = 77;
    observed_value = *tracked_value;

    valid_while_live = stdlib_view_validate(tracked_value, tracked_token) == 1;
    rewind_refused = stdlib_arena_rewind_checked(&region, &status) != STDLIB_OK;
    released_ok =
        stdlib_arena_release_checked(&region, tracked_value, tracked_token, &status) == STDLIB_OK;
    stale_after = stdlib_view_validate(tracked_value, tracked_token) == 0;
    rewind_ok = stdlib_arena_rewind_checked(&region, &status) == STDLIB_OK;

    printf("TOKEN valid=%d value=%d rewind_refused=%d stale=%d released=%d rewind=%d used=%zu\n",
           valid_while_live, observed_value, rewind_refused, stale_after, released_ok, rewind_ok,
           stdlib_arena_used(&region));
    stdlib_arena_destroy(&region, &status);
    return 0;
}
