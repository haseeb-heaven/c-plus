/* C+ TUI app: a full-screen terminal calculator.
 *
 * Uses ANSI escape sequences for a fixed layout, colored title, expression
 * prompt and result panel. Input is line-based so it works in any terminal
 * (and in a pipe for automated checks). Type `q` or `quit` to exit.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/apps/calculator/calculator_tui.cp -o /tmp/cplus-calc-tui
 *   printf "2 + 3 * (4 - 1)\n10 / 4\nq\n" | /tmp/cplus-calc-tui
 */
#include <stdio.h>
#include <stdlib.h>
#include "stdlib/io.hp"
#include "stdlib/string.hp"
#include "calculator_engine.hp"

static void tui_draw(const char *expression, double result, int has_result,
                     int failed) {
    print("\033[2J\033[H");
    print("\033[1;36m");
    println("+--------------------------------------------------+");
    println("|              C+ TUI CALCULATOR                   |");
    println("+--------------------------------------------------+");
    print("\033[0m");
    println("");
    println("  Operators: +  -  *  /  (  )   decimals: 2.5");
    println("  Commands : q / quit");
    println("");
    print("\033[1;33m  Expression:\033[0m ");
    println("{}", expression);
    print("\033[1;32m  Result    :\033[0m ");
    if (failed)
        println("invalid expression");
    else if (has_result)
        println("{}", result);
    else
        println("(waiting)");
    println("");
    print("> ");
}

int main(void) {
    Calculator calc = Calculator();
    char line[256];
    error err = error();
    double result = 0.0;
    int has_result = 0;
    int failed = 0;

    if (getenv("CPLUS_PROOF") != (char *)0) {
        double product = 0.0;
        double quotient = 0.0;
        int ok = 0;
        if (calc.evaluate("2+3*4", &product) && product == 14.0)
            ok++;
        if (calc.evaluate("10/4", &quotient) && quotient == 2.5)
            ok++;
        tui_draw("2+3*4", product, 1, 0);
        print("CALCULATOR_TUI expr=2+3*4 result=", product, " div=", quotient,
              " ok=", ok);
        return ok == 2 ? 0 : 1;
    }

    for (;;) {
        tui_draw("", result, has_result, failed);
        if (read_line(line, sizeof(line), &err) != STDLIB_OK)
            break;
        string text = string(line);
        text.trim();
        if (text.equals("q") || text.equals("quit")) {
            text.drop();
            break;
        }
        if (text.len() == 0u) {
            text.drop();
            continue;
        }
        has_result = calc.evaluate(text.c_str(), &result);
        failed = !has_result;
        text.drop();
    }

    print("\033[2J\033[H");
    println("C+ TUI calculator closed.");
    return 0;
}
