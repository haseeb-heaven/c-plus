/* C+_040_GfxMicrouiFacade.cp - ADVANCED: the stdlib/gfx_microui.hp facade
 * exposes a safe RAII boundary over the plain-C microui backend. Local stubs
 * stand in for SDL3; CPATH must include stdlib/microui.
 * Build: CPATH=<repo>/stdlib/microui c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact): MICROUI frames=2 events=6 calc=42 quit=0
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/gfx_microui.hp"

static int backend_events = 6;

void *mi_init(void) {
    static int backend_context;
    return &backend_context;
}

int mi_poll(void *context, int *quit) {
    (void)context;
    *quit = 0;
    return 1;
}

void mi_frame(void *context, int proof) {
    (void)context;
    (void)proof;
}

void mi_shot(void *context, const char *path) {
    (void)context;
    (void)path;
}

int mi_frames(const void *context) {
    (void)context;
    return 2;
}

int mi_events(const void *context) {
    (void)context;
    return backend_events;
}

const char *mi_calc_display(void) {
    return "42";
}

void mi_drop(void *context) {
    (void)context;
}

int main(void) {
    microui_gui frontend_gui = microui_gui();
    int quit = 1;
    if (!frontend_gui.open())
        return 1;
    frontend_gui.poll(&quit);
    frontend_gui.frame(0);
    frontend_gui.frame(1);
    printf("MICROUI frames=%d events=%d calc=%s quit=%d\n", frontend_gui.frame_count(),
           frontend_gui.event_count(), frontend_gui.calculator(), quit);
    frontend_gui.capture("/tmp/microui-040.cp.png");
    frontend_gui.drop();
    return 0;
}
