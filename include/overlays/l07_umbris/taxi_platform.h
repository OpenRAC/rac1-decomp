#ifndef OVERLAYS_L07_UMBRIS_TAXI_PLATFORM_H
#define OVERLAYS_L07_UMBRIS_TAXI_PLATFORM_H

/* Functions defined in src/overlays/l07_umbris/taxi_platform.c. */

#include "common.h"
#include "structs/moby.h"
#include "pvars/snagglebeast.h"

extern void camera_shake_by_distance(Moby *);
extern void configure_timed_point_light(float, void *, void *, short, void *, short, unsigned int, int);
extern void draw_snagglebeast_sweep_beam(Moby *);
extern void *spawn_shock_wave(int, void *, int, float, float, float, float, float);
extern void *spawn_machinegun_turret_projectile(void *, void *, void *, int);
extern int throw_snagglebeast_glow_balls(void *, SnagglebeastVars *, float *);
extern void update_timed_point_light_color(SnagglebeastVars *);

#endif /* OVERLAYS_L07_UMBRIS_TAXI_PLATFORM_H */
