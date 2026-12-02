/* SafeLibs 005: checked file I/O (fopen_s / fwrite_s / fread_s / fgets_s / fclose_s).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/safelibs/example_005_file_io_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/ex_s5 && /tmp/ex_s5
 */
#include "stdlib/safe/safe_io.h"
#include "stdlib/io.hp"

int main(void) {
    const char *path = "/tmp/cplus_safelib_io.txt";
    const char *msg = "SafeLibs file I/O ok\n";
    FILE *wf = fopen_s(path, "w");
    if (wf == NULL) return 1;

    fwrite_s(msg, 64, 1, strlen(msg), wf);
    fclose_s(wf);

    FILE *rf = fopen_s(path, "r");
    if (rf == NULL) return 1;
    char line[64] = {0};
    if (fgets_s(line, (int)sizeof(line), rf) != NULL) {
        print("Read: {}", line);
    }
    fclose_s(rf);
    remove(path);
    return 0;
}
