#ifndef OVERLAYS_SHARED_DRAW_BUFFERS_AND_WALKER_GAIT_H
#define OVERLAYS_SHARED_DRAW_BUFFERS_AND_WALKER_GAIT_H

/* Functions defined in src/overlays/shared/draw_buffers_and_walker_gait.c. */

#include "common.h"

extern void walker_update_gait(void *, void *, float, float, float, int);
extern void append_restore_screen_picture(int, int, int);
extern void reset_walker_leg_turns(void *);
extern void save_screen_picture(int, int, int);
extern int walker_gait_mask(void *, float);

#endif /* OVERLAYS_SHARED_DRAW_BUFFERS_AND_WALKER_GAIT_H */
