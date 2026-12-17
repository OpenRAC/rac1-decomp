#ifndef OVERLAYS_SHARED_HERO_UPDATE_LEDGE_GRAB_H
#define OVERLAYS_SHARED_HERO_UPDATE_LEDGE_GRAB_H

/* Functions defined in src/overlays/shared/hero_update_ledge_grab.c. */

#include "common.h"

extern void l06_clip_hero_velocity_against_probed_surfaces(int);
extern float l06_predict_hero_trajectory_intercept_time(float a, float b, float c);
extern void l06_set_hero_idle_state_for_vehicle_mode(void);
extern int l06_hero_idle_sequence(int);
extern void l06_exit_hero_vehicle_mode(void);

#endif /* OVERLAYS_SHARED_HERO_UPDATE_LEDGE_GRAB_H */
