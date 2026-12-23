#ifndef OVERLAYS_SHARED_MOBY_PATH_AND_MANIPULATORS_H
#define OVERLAYS_SHARED_MOBY_PATH_AND_MANIPULATORS_H

/* Functions defined in src/overlays/shared/moby_path_and_manipulators.c. */

#include "common.h"

extern void AddSphericalOffset(void *, void *, float, float, float);
extern void apply_big_head_cheat(void *, int, void *, float);
extern void SetUpdateModeTiming(int);
extern void *SpawnBreakFragment(void *, int, void *, void *, int, int, float, void *, void *, void *);
extern void end_moby_trail(void *);
extern void turn_moby_by_angles(void *, float, float, float);
extern void add_moby_trail_copy(void *, int, int);
extern void spawn_infobot_glow(int);
extern void draw_glow_facing_camera(void *, int, float, float);
extern void spawn_engine_flame(void *, void *, void *, float, float);
extern float ground_height_at(void *);
extern void start_moby_trail(int, void *);
extern void set_joint_turn_cheat_scale(void *, float);
extern int find_path_crossing(int, void *, void *, void *);
extern void path_sample_at_distance(float, float, void *, void *, void *, void *);
extern void queue_dialogue_message(int, int);
extern void queue_formatted_dialogue_message(int, int, int);
extern void queue_planet_unlock_message(int);
extern int push_point_out_of_path_by_gravity(int, void *, void *, float);
extern void push_point_out_of_path(int, float, void *, void *);
extern void *select_auto_aim_target_moby(void *, void *, void *, void *, void *, void *, float);
extern void spawn_rain_splash(void *);
extern void spawn_moby_break_fragments(void *, int, int, int, int, int, int);
extern void spawn_randomized_bolt_drop(void *, int, int, int, int);
extern int line_crosses_path(int, void *, void *);
extern void update_joint_turn(void *, void *, int, float, float);
extern void wobble_moby(void *, void *, void *, float, float, float);
extern void update_moby_trail(void *, int);
extern void bob_moby(float, float, void *, void *, void *);
extern void update_object_wander_movement(char *moby, char *d, float a, float b);
extern void update_timed_help_message(void);

#endif /* OVERLAYS_SHARED_MOBY_PATH_AND_MANIPULATORS_H */
