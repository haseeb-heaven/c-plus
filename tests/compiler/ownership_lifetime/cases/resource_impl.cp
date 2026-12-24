#include "ops.hp"
void Ops_drop(Ops *self) { printf("drop %d\n", self->v); }
void eat(Ops *o) { printf("eat %d\n", o->v); }
