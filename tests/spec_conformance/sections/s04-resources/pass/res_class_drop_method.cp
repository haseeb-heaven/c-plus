/* spec: RES-2 -- a class destructor may be written as a drop(void) method. */
#include <stdio.h>

class Tracker {
    int id;

    Tracker(int start) { this->id = start; }
    void drop(void) { printf("drop %d\n", this->id); }
};

int main(void) {
    Tracker t = Tracker(5);
    printf("body\n");
    return 0;
}
