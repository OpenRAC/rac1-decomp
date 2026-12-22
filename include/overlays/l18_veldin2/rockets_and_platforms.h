#ifndef OVERLAYS_L18_VELDIN2_ROCKETS_AND_PLATFORMS_H
#define OVERLAYS_L18_VELDIN2_ROCKETS_AND_PLATFORMS_H

/* Functions defined in src/overlays/l18_veldin2/rockets_and_platforms.c. */

#include "common.h"

extern int activate_drek_fight_missiles_in_group(void *, int, void *);
extern int get_camera_transition_phase(void *);
extern void *create_damage_ring(void *, void *, float);
extern void *create_class_29_moby(void *, void *, void *, int);
extern void *spawn_drek_boss_electric_ball(void *, void *, int);
extern void *create_rocket_moby(void *, void *, void *, float, float, int, int);
extern void lower_red_lock(void *);
extern void *find_nearest_thruster_pack_lock_green_moby_in_list(void *, int);
extern void *find_thruster_pack_lock_green_moby_with_largest_xy_angle_in_list(void *, void *, int);
extern float get_camera_transition_progress(void *);
extern void *launch_mine_568_moby_from_list(int, int, void *, void *, float, int);
extern void keep_green_lock_open(void *);
extern int poll_red_lock(void *);
extern void hold_or_throw_electric_ball(void *, void *, void *, int, float);
extern void refresh_damage_ring(void *, void *, float);
extern int sink_waiting_platform(void *);
extern void loosen_platform(void *, int, int);
extern void raise_red_lock(void *, int);
extern void open_green_locks(int);
extern void spawn_drek_boss_ring_projectile(void *, void *, int, float, float);
extern void start_camera_transition(void *, void *, void *, void *, void *, void *, int, int, int);

#endif /* OVERLAYS_L18_VELDIN2_ROCKETS_AND_PLATFORMS_H */
