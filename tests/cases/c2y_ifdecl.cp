#include "cplus/cplus.h"
int main(void) {
    if (int x = 5; x > 3) {
        println("big", x);
    } else {
        println("small", x);
    }
    return 0;
}
