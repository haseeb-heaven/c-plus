/* C+_011_OwnershipTransfer.cp - ADVANCED: cplus_transfer_ownership /
 * stdlib_transfer_ownership moves a block and invalidates earlier borrows.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact): OWNER stale=1 value=31 source_empty=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/lifetime_adapt.hp"

int main(void) {
    error status = error();
    lifetime_owner source_owner = {0};
    lifetime_owner target_owner = {0};
    lifetime_borrow original_borrow = {0};
    lifetime_borrow fresh_borrow = {0};
    int stored_value = 31;
    int read_back = 0;

    lifetime_owner_init(&source_owner, sizeof(int), &status);
    lifetime_borrow_from(&original_borrow, &source_owner, &status);
    lifetime_write(&original_borrow, 0, &stored_value, sizeof(int), &status);

    int stale_read = lifetime_transfer(&target_owner, &source_owner, &status);
    int read_after_stale = lifetime_read(&original_borrow, 0, &read_back,
                                        sizeof(int), &status);
    lifetime_borrow_from(&fresh_borrow, &target_owner, &status);
    lifetime_read(&fresh_borrow, 0, &read_back, sizeof(int), &status);

    printf("OWNER stale=%d value=%d source_empty=%d\n",
           stale_read == 0 && read_after_stale != 0, read_back,
           source_owner.ptr == (void *)0);
    lifetime_owner_release(&target_owner, &status);
    return 0;
}
