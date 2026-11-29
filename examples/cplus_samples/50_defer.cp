// C+ RAII scope-guard demo - issue #251.
// Demonstrates stack-only scope_exit and file_closer cleanup with no heap.

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "cplus/cplus.h"
#include "stdlib/advanced_defer.hp"

static int descriptor_is_open(int descriptor) {
    return fcntl(descriptor, F_GETFD) >= 0 ? 1 : 0;
}

int main(void) {
    int live_descriptor = open("/dev/null", O_RDONLY);
    println("OPEN ", live_descriptor >= 0);

    {
        scope_exit bookkeeping = scope_exit(1);
        println("GUARD_ARMED ", bookkeeping.is_armed());
        println("STILL_OPEN ", descriptor_is_open(live_descriptor));
    }

    {
        file_closer closer = file_closer(live_descriptor);
        println("CLOSER_ARMED ", closer.is_armed());
        println("IN_SCOPE_OPEN ", descriptor_is_open(live_descriptor));
    }

    println("AFTER_SCOPE_OPEN ", descriptor_is_open(live_descriptor));

    {
        int fresh_descriptor = open("/dev/null", O_RDONLY);
        file_closer disarmed = file_closer(fresh_descriptor);
        disarmed.disarm();
        println("DISARMED ", disarmed.is_armed());
        println("MANUAL_OPEN ", descriptor_is_open(fresh_descriptor));
        close(fresh_descriptor);
        println("MANUAL_CLOSED ", descriptor_is_open(fresh_descriptor));
    }

    println("END ", sizeof(scope_exit), " ", sizeof(file_closer));
    return 0;
}
