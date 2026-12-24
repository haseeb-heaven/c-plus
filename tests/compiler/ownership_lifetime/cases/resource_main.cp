#include "ops.hp"
void eat(Ops *o);
int main(void) {
    Ops o = { 5 };
    eat(&o);
    printf("after eat\n");
    return 0;
}
