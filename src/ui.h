#ifndef UI_H
#define UI_H

#include "system_state.h"

/* Set up the console UI. Takes each sensor's sample interval (seconds). */
void ui_init(int mem_sec, int cpu_sec, int proc_sec);

/* Called on exit. */
void ui_restore(void);

/* Redraw the whole screen from a snapshot. */
void ui_draw(const SystemState *state, int refresh_interval_sec);

/* Wait up to timeout_ms for input. Returns the first char, or 0 on timeout. */
int ui_wait_key(int timeout_ms);

#endif // UI_H
