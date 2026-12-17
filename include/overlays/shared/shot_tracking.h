#ifndef OVERLAYS_SHARED_SHOT_TRACKING_H
#define OVERLAYS_SHARED_SHOT_TRACKING_H

/* Functions defined in src/overlays/shared/shot_tracking.c. */

#include "common.h"

extern void hit_with_flame(void *, int, int);
extern void fire_flame(void *, void *, void *, float);
extern void init_moby_height_range(void *);
extern void reset_flame_shots(void *);

#endif /* OVERLAYS_SHARED_SHOT_TRACKING_H */
