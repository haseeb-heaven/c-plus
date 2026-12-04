typedef int *IntPtr;
void process(IntPtr value) { (void)value; }
int main(void) { process((int *)0); return 0; }
