/* C+ GUI app: a real Nuklear calculator.
 *
 * Demonstrates the first-party GUI + SFX libraries:
 *   stdlib/gui.hp    - Nuklear immediate-mode GUI (vendored third_party/nuklear)
 *   stdlib/input.hp  - SDL3 mouse/keyboard state
 *   stdlib/audio.hp  - miniaudio click/error sound effects
 *   calculator_engine.hp - the same parser as the CLI/TUI front ends
 *
 * Click the Nuklear buttons or type an expression.  Enter evaluates,
 * Backspace deletes, Escape (or the window close button) exits.
 *
 * Build & run (from repo root):
 *   sh examples/apps/build.sh calculator_gui
 *   ./examples/apps/out/calculator_gui
 *
 * Deterministic screenshot mode (no display required):
 *   GUI_PROOF=1 SDL_VIDEODRIVER=dummy ./examples/apps/out/calculator_gui
 */
#include <stdio.h>
#include <string.h>
#include "stdlib/gui.hp"
#include "stdlib/gfx_sdl3.hp"
#include "../gui_common.hp"
#include "calculator_engine.hp"

#define WIN_W 420
#define WIN_H 600

static const char *button_labels[20] = {
    "C", "(", ")", "/",
    "7", "8", "9", "*",
    "4", "5", "6", "-",
    "1", "2", "3", "+",
    "0", ".", "<-", "=",
};

static int is_expression_char(char c) {
    return (c >= '0' && c <= '9') || c == '.' || c == '+' || c == '-' ||
           c == '*' || c == '/' || c == '(' || c == ')';
}

static void expression_append(char *expr, int *len, char c) {
    if (*len >= 120)
        return;
    expr[*len] = c;
    *len = *len + 1;
    expr[*len] = '\0';
}

static void expression_backspace(char *expr, int *len) {
    if (*len <= 0)
        return;
    *len = *len - 1;
    expr[*len] = '\0';
}

static int evaluate_expression(const char *expr, double *out) {
    Calculator calc = Calculator();
    return calc.evaluate(expr, out);
}

int main(void) {
    const int proof = gui_proof_mode();
    error err = error();
    char expr[128] = "";
    char result_text[64] = "0";
    int expr_len = 0;
    int frames = 0;
    int running = 1;
    int have_result = 0;
    int failed = 0;
    double result = 0.0;

    audio_context actx = audio_context(proof ? 1 : 0, &err);
    audio_engine engine = audio_engine(actx.native(), &err);
    gui_write_tone("/tmp/cplus_calc_click.wav", 880u, 45u);
    gui_write_tone("/tmp/cplus_calc_error.wav", 180u, 140u);
    audio_sound click_sound = engine.load("/tmp/cplus_calc_click.wav", &err);
    audio_sound error_sound = engine.load("/tmp/cplus_calc_error.wav", &err);

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        print("CALCULATOR_GUI no-sdl");
        return 1;
    }
    SDL_Window *window =
        SDL_CreateWindow("C+ Nuklear Calculator", WIN_W, WIN_H, 0);
    if (window == (SDL_Window *)0) {
        print("CALCULATOR_GUI no-window");
        SDL_Quit();
        return 1;
    }
    SDL_Renderer *renderer = SDL_CreateRenderer(window, (const char *)0);
    if (renderer == (SDL_Renderer *)0) {
        print("CALCULATOR_GUI no-renderer");
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    gui ui = gui(window, renderer, &err);
    if (!ui.valid()) {
        print("CALCULATOR_GUI no-gui");
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_StartTextInput(window);

    if (proof) {
        const char *seed = "2+3*4";
        int i;
        for (i = 0; seed[i] != '\0'; i++)
            expression_append(expr, &expr_len, seed[i]);
        have_result = evaluate_expression(expr, &result);
        failed = !have_result;
        if (have_result)
            snprintf(result_text, sizeof(result_text), "%.6g", result);
        else
            snprintf(result_text, sizeof(result_text), "error");
    }

    while (running) {
        SDL_Event ev;
        float mx = 0.0f;
        float my = 0.0f;
        unsigned int mask;
        int i;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = 0;
            } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                SDL_Scancode key = ev.key.scancode;
                if (key == SDL_SCANCODE_ESCAPE) {
                    running = 0;
                } else if (key == SDL_SCANCODE_RETURN ||
                           key == SDL_SCANCODE_KP_ENTER) {
                    have_result = evaluate_expression(expr, &result);
                    failed = !have_result;
                    if (have_result) {
                        snprintf(result_text, sizeof(result_text), "%.6g",
                                 result);
                        click_sound.play(&err);
                    } else {
                        snprintf(result_text, sizeof(result_text), "error");
                        error_sound.play(&err);
                    }
                } else if (key == SDL_SCANCODE_BACKSPACE) {
                    expression_backspace(expr, &expr_len);
                }
            } else if (ev.type == SDL_EVENT_TEXT_INPUT) {
                char c = ev.text.text != (char *)0 ? ev.text.text[0] : '\0';
                if (is_expression_char(c))
                    expression_append(expr, &expr_len, c);
            }
        }

        mask = mouse_state(&mx, &my);
        ui.input_begin();
        ui.input_motion((int)mx, (int)my);
        ui.input_button(mouse_button_left(mask) ? 1 : 0);
        ui.input_end();

        if (ui.window_begin("C+ Calculator", 0, 0, WIN_W, WIN_H, 0)) {
            ui.layout_row_dynamic(34, 1);
            ui.style_text_color(160, 170, 195);
            ui.label("EXPRESSION");
            ui.layout_row_dynamic(40, 1);
            ui.style_text_color(235, 240, 255);
            ui.label(expr_len > 0 ? expr : "0");
            ui.layout_row_dynamic(46, 1);
            ui.style_text_color(failed ? 240 : 110, failed ? 110 : 225,
                                failed ? 120 : 150);
            ui.label(result_text);
            ui.layout_row_dynamic(10, 1);
            ui.label("");

            for (i = 0; i < 20; i++) {
                if (i % 4 == 0)
                    ui.layout_row_dynamic(62, 4);
                if (ui.button(button_labels[i])) {
                    if (i == 0) {
                        expr[0] = '\0';
                        expr_len = 0;
                        have_result = 0;
                        failed = 0;
                        snprintf(result_text, sizeof(result_text), "0");
                        click_sound.play(&err);
                    } else if (i == 18) {
                        expression_backspace(expr, &expr_len);
                        click_sound.play(&err);
                    } else if (i == 19) {
                        have_result = evaluate_expression(expr, &result);
                        failed = !have_result;
                        if (have_result) {
                            snprintf(result_text, sizeof(result_text), "%.6g",
                                     result);
                            click_sound.play(&err);
                        } else {
                            snprintf(result_text, sizeof(result_text), "error");
                            error_sound.play(&err);
                        }
                    } else {
                        expression_append(expr, &expr_len, button_labels[i][0]);
                        click_sound.play(&err);
                    }
                }
            }
            ui.window_end();
        }
        ui.render(1);
        frames++;
        if (proof && frames >= 6) {
            cplus_gfx_window capture = {window, renderer};
            cplus_gfx_screenshot(&capture, "examples/apps/out/calculator_gui.bmp");
            break;
        }
        SDL_Delay(16);
    }

    print("CALCULATOR_GUI frames=", frames, " expr=", expr,
          " result=", result_text, " audio=", engine.valid() ? 1 : 0);
    SDL_StopTextInput(window);
    ui.drop();
    click_sound.drop();
    error_sound.drop();
    engine.drop();
    actx.drop();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return frames > 0 ? 0 : 1;
}
