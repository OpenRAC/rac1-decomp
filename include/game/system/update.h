#ifndef GAME_SYSTEM_UPDATE_H
#define GAME_SYSTEM_UPDATE_H

/* Functions defined in src/game/system/update.c. */

#include "common.h"
#include "structs/vector.h"

extern void noop_graphics_callback(void);
extern void project_graphics_bounds(Vec4 a, Vec4 b, int *w, int *h, int *x, int *y);
extern void project_graphics_bounds_float(Vec4 a, Vec4 b, float *w, float *h, float *x, float *y);
extern void set_scrolling_status_message(void *);

#endif /* GAME_SYSTEM_UPDATE_H */
