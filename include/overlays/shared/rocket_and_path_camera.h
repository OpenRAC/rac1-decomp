#ifndef OVERLAYS_SHARED_ROCKET_AND_PATH_CAMERA_H
#define OVERLAYS_SHARED_ROCKET_AND_PATH_CAMERA_H

/* Functions defined in src/overlays/shared/rocket_and_path_camera.c. */

#include "common.h"

extern void start_path_camera(int);
extern int is_hero_in_path_camera_place(void *);
extern void *spawn_rocket_with_target(void *, float, void *, int, int, int);
extern void draw_reward_lights(void *);
extern void spawn_ground_puff_near_moby(char *moby);

#endif /* OVERLAYS_SHARED_ROCKET_AND_PATH_CAMERA_H */
