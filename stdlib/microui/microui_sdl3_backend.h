#ifndef MICROUI_API_H
#define MICROUI_API_H
#ifdef __cplusplus
extern "C" {
#endif
void *mi_init(void);
/* The mu_Context owned by the backend, for applications that draw their own
 * UI with mu_begin()/mu_end() and then call mi_present(). */
void *mi_context(void *ctx);
/* Resize the backend window (e.g. a standalone app that owns the whole view). */
void mi_window_size(void *ctx, int w, int h);
int mi_poll(void *ctx, int *quit);
void mi_frame(void *ctx, int proof);
/* Render and present the current microui frame without drawing the demo UI.
 * Use after an application has issued its own mu_begin()/mu_end() pair. */
void mi_present(void *ctx);
void mi_shot(void *ctx, const char *path);
int mi_frames(const void *ctx);
int mi_events(const void *ctx);
const char *mi_calc_display(void);
void mi_drop(void *ctx);
#ifdef __cplusplus
}
#endif
#endif
