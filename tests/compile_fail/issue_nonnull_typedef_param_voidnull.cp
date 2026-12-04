typedef void *VoidPtr;
void process(VoidPtr value) {}
int main(void) { process((void*)0); return 0; }
