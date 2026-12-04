typedef int *IntPtr;
typedef IntPtr IntPtr2;
void process(IntPtr2 value) {}
int main(void) { process((int*)0); return 0; }
