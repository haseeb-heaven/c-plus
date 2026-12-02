/* Inspired by the immediate-mode to-do UI sample in the upstream Goose suite.
 * Original C+ code. A headless gate has no window or font, so this models the
 * part that belongs to the program, not to Nuklear: task state, filtering and
 * a scripted sequence of immediate-mode "events". Each event produces one
 * deterministic frame transcript; the README explains the scope of the proof.
 */
#include "gs.hp"
#include <stdio.h>

#define UI_MAX 8
#define UI_CAP 40
#define UI_TEXT_BYTES (UI_MAX * UI_CAP)
#define UI_W 34

#define UI_ALL 0
#define UI_TODO 1
#define UI_DONE 2

#define UI_ADD 1
#define UI_TOGGLE 2
#define UI_REMOVE 3
#define UI_TICK_ALL 4
#define UI_CLEAR_DONE 5
#define UI_FILTER 6
#define UI_SCALE 7

static char ui_text[UI_TEXT_BYTES];
static int ui_len[UI_MAX];
static int ui_done[UI_MAX];
static int ui_count;
static int ui_filter = UI_ALL;
static double ui_scale = 1.0;
static int ui_bg[3] = {46, 61, 77};

#define UI_PUSH(LIT, DONE)                                                                         \
    do {                                                                                           \
        int ui_k_ = 0;                                                                             \
        if (ui_count < UI_MAX) {                                                                   \
            while ((LIT)[ui_k_] != '\0' && ui_k_ < UI_CAP - 1) {                                   \
                ui_text[ui_count * UI_CAP + ui_k_] = (LIT)[ui_k_];                                 \
                ui_k_++;                                                                           \
            }                                                                                      \
            ui_text[ui_count * UI_CAP + ui_k_] = '\0';                                             \
            ui_len[ui_count] = ui_k_;                                                              \
            ui_done[ui_count] = (DONE);                                                            \
            ui_count++;                                                                            \
        }                                                                                          \
    } while (0)

static const char *ui_event_name(int ev) {
    if (ev == UI_ADD)
        return "add";
    if (ev == UI_TOGGLE)
        return "toggle";
    if (ev == UI_REMOVE)
        return "remove";
    if (ev == UI_TICK_ALL)
        return "tick-all";
    if (ev == UI_CLEAR_DONE)
        return "clear-done";
    if (ev == UI_FILTER)
        return "filter";
    if (ev == UI_SCALE)
        return "scale";
    return "unknown";
}

static const char *ui_filter_name(int f) {
    if (f == UI_TODO)
        return "todo";
    if (f == UI_DONE)
        return "done";
    return "all";
}

static void ui_frame(int index, int ev) {
    int i;
    int shown = 0;
    int rows = 0;
    int finished = 0;
    for (i = 0; i < ui_count; i++)
        if (ui_done[i])
            finished++;
    printf("ui_todo frame %d event %s filter %s scale %.2f bg %d/%d/%d\n", index, ui_event_name(ev),
           ui_filter_name(ui_filter), ui_scale, ui_bg[0], ui_bg[1], ui_bg[2]);
    printf("ui_todo +------------------------------+\n");
    for (i = 0; i < ui_count; i++) {
        if (ui_filter == UI_TODO && ui_done[i])
            continue;
        if (ui_filter == UI_DONE && !ui_done[i])
            continue;
        rows++;
        printf("ui_todo | [%c] ", ui_done[i] ? 'x' : ' ');
        for (shown = 0; shown < ui_len[i] && shown < UI_W - 6; shown++)
            putchar(ui_text[i * UI_CAP + shown]);
        for (; shown < UI_W - 6; shown++)
            putchar(' ');
        printf("|\n");
    }
    if (rows == 0)
        printf("ui_todo | (no matching tasks)             |\n");
    printf("ui_todo +------------------------------+\n");
    printf("ui_todo %d of %d done\n", finished, ui_count);
}

int main(void) {
    static const int events[] = {UI_ADD,    UI_TOGGLE,   UI_FILTER, UI_ADD,
                                 UI_TOGGLE, UI_TICK_ALL, UI_FILTER, UI_CLEAR_DONE,
                                 UI_REMOVE, UI_SCALE,    UI_FILTER, UI_ADD};
    uint32_t sum = 2166136261u;
    int finished = 0;
    int i;
    int k;
    int e;

    UI_PUSH("Water the plants", 1);
    UI_PUSH("Read the manual", 0);
    UI_PUSH("Draw a window", 0);
    ui_frame(0, -1);
    for (e = 0; e < (int)(sizeof(events) / sizeof(events[0])); e++) {
        switch (events[e]) {
        case UI_ADD:
            if (ui_count < UI_MAX)
                UI_PUSH("Ship the build", ui_count % 2);
            break;
        case UI_TOGGLE:
            if (ui_count > 0)
                ui_done[0] = !ui_done[0];
            break;
        case UI_REMOVE:
            if (ui_count > 0) {
                for (i = 0; i < ui_count - 1; i++) {
                    for (k = 0; k < UI_CAP; k++)
                        ui_text[i * UI_CAP + k] = ui_text[(i + 1) * UI_CAP + k];
                    ui_len[i] = ui_len[i + 1];
                    ui_done[i] = ui_done[i + 1];
                }
                ui_count--;
            }
            break;
        case UI_TICK_ALL:
            for (i = 0; i < ui_count; i++)
                ui_done[i] = 1;
            break;
        case UI_CLEAR_DONE:
            for (i = ui_count - 1; i >= 0; i--) {
                if (!ui_done[i])
                    continue;
                for (k = i; k < ui_count - 1; k++) {
                    int m;
                    for (m = 0; m < UI_CAP; m++)
                        ui_text[k * UI_CAP + m] = ui_text[(k + 1) * UI_CAP + m];
                    ui_len[k] = ui_len[k + 1];
                    ui_done[k] = ui_done[k + 1];
                }
                ui_count--;
            }
            break;
        case UI_FILTER:
            ui_filter = (ui_filter + 1) % 3;
            break;
        case UI_SCALE:
            ui_scale += 0.25;
            if (ui_scale > 1.5)
                ui_scale = 1.0;
            ui_bg[0] += 10;
            ui_bg[1] -= 5;
            ui_bg[2] += 3;
            break;
        default:
            break;
        }
        ui_frame(e + 1, events[e]);
    }
    for (i = 0; i < ui_count; i++) {
        for (k = 0; k < ui_len[i]; k++) {
            sum ^= (uint32_t)(unsigned char)ui_text[i * UI_CAP + k];
            sum *= 16777619u;
        }
        sum ^= (uint32_t)ui_done[i];
        sum *= 16777619u;
        if (ui_done[i])
            finished++;
    }
    printf("ui_todo final tasks %d done %d filter %s scale %.2f state-fnv1a %08x\n", ui_count,
           finished, ui_filter_name(ui_filter), ui_scale, (unsigned int)sum);
    return 0;
}
