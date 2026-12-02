/* StdLibs: C+ I/O via stdlib/io.hp (print, println, scan, read_int, read_line).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/io_print_scan.cp -o /tmp/io_print_scan
 *   printf "42\nhello world\n" | /tmp/io_print_scan
 */
#include "stdlib/io.hp"

int main(void) {
    int n = 0;
    print("Enter an integer: ");
    scan(n);
    println("You entered: {}", n);

    error err;
    char line[64] = {0};
    /* Consume trailing newline from scan() before reading a line. */
    read_line(line, sizeof(line), &err);
    if (read_line(line, sizeof(line), &err) == STDLIB_OK) {
        println("Line: {}", line);
    }
    return 0;
}
