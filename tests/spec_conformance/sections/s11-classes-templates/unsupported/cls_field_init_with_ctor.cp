/* spec: CLS-3, DIV -- a field initializer is silently dropped when the class
 * has a constructor (issue #336). Recorded, not required to pass. */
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
