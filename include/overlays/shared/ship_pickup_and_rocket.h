#ifndef OVERLAYS_SHARED_SHIP_PICKUP_AND_ROCKET_H
#define OVERLAYS_SHARED_SHIP_PICKUP_AND_ROCKET_H

/* Functions defined in src/overlays/shared/ship_pickup_and_rocket.c. */

#include "common.h"

extern void draw_turned_shape_2d(void *, int, int, long, float, float, float, float);
extern void end_path_camera(int);
extern float ease_between(int, int, float, float, float, float, float);
extern struct Moby *spawn_ship_pickup(void *position, int moby_class);
extern int spawn_fighter_jet_rocket(void *, void *, float, int, void *, int);

#endif /* OVERLAYS_SHARED_SHIP_PICKUP_AND_ROCKET_H */
