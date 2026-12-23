/* spec: CLS-3 -- in-class field initializers apply even when the class also
 * declares a constructor (issue #336). */
#include <stdio.h>

class Config {
    int width = 5;
    int height = 6;

    Config(void) { }

    int area(void) { return this->width * this->height; }
};

int main(void) {
    Config c;
    printf("area %d\n", c.area());
    return 0;
}
