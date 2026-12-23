/* spec: EXC-5 -- with --auto-runtime a checked violation inside a live try
 * frame is catchable and carries the violation's exit code. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(int argc, char **argv) {
    int values[4];
    try {
        values[argc + 6] = 1;
    } catch (Exception e) {
        printf("caught %d\n", e.code);
    }
    return 0;
}
