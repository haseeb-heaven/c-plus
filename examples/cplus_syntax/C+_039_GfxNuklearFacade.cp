/* C+_039_GfxNuklearFacade.cp - ADVANCED: the stdlib/gfx_nuklear.hp facade
 * keeps third-party UI headers out of the C+ analyser. Local plain-C stubs
 * stand in for the backend; CPATH must include stdlib/nuklear.
 * Build: CPATH=<repo>/stdlib/nuklear c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   NUKLEAR frames=2 events=5 clicks=4 label=nuklear-ok quit=0
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/gfx_nuklear.hp"

static int backend_events = 5;

void *ng_init(void) {
    static int backend_context;
    return &backend_context;
}

int ng_poll(void *context, int *quit) {
    (void)context;
    *quit = 0;
    return 1;
}

void ng_ui(void *context, int frame, int *clicks, float *level, int *check, char *name,
           int capacity) {
    (void)context;
    (void)frame;
    *clicks = 4;
    *level = 2.5f;
    *check = 0;
    snprintf(name, (size_t)capacity, "%s", "nuklear-ok");
}

void ng_render(void *context) {
    (void)context;
}

void ng_shot(void *context, const char *path) {
    (void)context;
    (void)path;
}

void ng_drop(void *context) {
    (void)context;
}

int ng_events_seen(const void *context) {
    (void)context;
    return backend_events;
}

int main(void) {
    nuklear_gui frontend_gui = nuklear_gui();
    int quit = 1, clicks = 0, toggle_value = 1;
    char label[24] = {0};
    float level = 0.0f;
    if (!frontend_gui.open())
        return 1;
    frontend_gui.poll(&quit);
    frontend_gui.frame(0, &clicks, &level, &toggle_value, label, (int)sizeof(label));
    frontend_gui.frame(1, &clicks, &level, &toggle_value, label, (int)sizeof(label));
    printf("NUKLEAR frames=%d events=%d clicks=%d label=%s quit=%d\n", frontend_gui.frame_count(),
           frontend_gui.event_count(), clicks, label, quit);
    frontend_gui.capture("/tmp/nuklear-039.cp.png");
    frontend_gui.drop();
    return 0;
}
