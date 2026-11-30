#include <stdio.h>

typedef struct Color3 {
    int r;
    int g;
    int b;
} Color3;

static int pick_val(Color3 c, int scale) {
    return (c.r + c.g + c.b) * scale;
}

int main(void) {
    const int scale = 3;
    int out = pick_val((Color3){1, 2, 3}, scale);
    printf("out=%d\n", out);
    return 0;
}
