/* C+_008_SafeFfi.cp - ADVANCED: safe FFI through the stdlib facade header
 * stdlib/gfx_nuklear.hp. The C+ side sees only a plain-C ABI (void* handle,
 * int*, float*, char* + capacity); the stub C backend below stands in for the
 * real SDL3/Nuklear backend. Build with CPATH=<repo>/stdlib/nuklear so the
 * facade's plain-C header resolves.
 * Expected stdout (exact): FFI frames=1 events=3 clicks=2 name=ok quit=0
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/gfx_nuklear.hp"

/* Plain-C ABI boundary: ordinary signatures, ordinary pointers, no C+ types. */
static int ffi_events = 3;

void *ng_init(void) {
    return (void *)&ffi_events;
}

int ng_poll(void *ctx, int *quit) {
    (void)ctx;
    *quit = 0;
    return 1;
}

void ng_ui(void *c, int f, int *clicks, float *value, int *check, char *name, int cap) {
    (void)c;
    (void)f;
    *clicks = 2;
    *value = 1.5f;
    *check = 1;
    snprintf(name, (size_t)cap, "%s", "ok");
}

void ng_render(void *ctx) {
    (void)ctx;
}

void ng_shot(void *ctx, const char *path) {
    (void)ctx;
    (void)path;
}

int ng_should_close(const void *ctx) {
    (void)ctx;
    return 0;
}

void ng_drop(void *ctx) {
    (void)ctx;
}

int ng_events_seen(const void *ctx) {
    (void)ctx;
    return ffi_events;
}

int main(void) {
    nuklear_gui gui = nuklear_gui();
    int quit = 1, clicks = 0, check = 0;
    char name[16] = {0};
    float value = 0.0f;
    if (!gui.open())
        return 1;
    gui.poll(&quit);
    gui.frame(0, &clicks, &value, &check, name, (int)sizeof(name));
    printf("FFI frames=%d events=%d clicks=%d name=%s quit=%d\n", gui.frame_count(),
           gui.event_count(), clicks, name, quit);
    gui.drop();
    return 0;
}
