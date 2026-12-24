#include <stdio.h>
#include <stdlib.h>

int main(void) {
    const char *names[] = {
        "LD_PRELOAD", "CPLUS_CLANG", "CPLUS_RUNTIME_LIB", "CPLUS_CONTRACT_PATH",
        "CPLUS_KEEP_TEMP", "CPLUS_API_KEYS", "CPLUS_API_EXECUTION", "INJECTED",
    };
    int count = (int)(sizeof(names) / sizeof(names[0]));
    for (int i = 0; i < count; i++) {
        printf("%s=%s\n", names[i], getenv(names[i]) == NULL ? "unset" : "set");
    }
    return 0;
}
