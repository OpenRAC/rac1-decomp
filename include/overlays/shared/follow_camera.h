#ifndef OVERLAYS_SHARED_FOLLOW_CAMERA_H
#define OVERLAYS_SHARED_FOLLOW_CAMERA_H

/* Functions defined in src/overlays/shared/follow_camera.c. */

#include "common.h"

extern int can_use_hydrodisplacer_pad(void *);
extern void clear_follow_camera_volume_if_current(void *);
extern void draw_active_beam_slots(void);
extern void emit_hydrodisplacer_effect(void *);
extern void end_hydrodisplacer_interaction(void *);
extern void follow_camera_apply_overrides(void *);
extern void follow_camera_approach(void *);
extern void follow_camera_set_distance(float, float, int);
extern void follow_camera_set_height(float x, float y);
extern void follow_camera_set_lateral_spring(float, float);
/* The function after it does the same for the spring that follows the hero up and down (up_stiffness, up_damping). They
   differ only in these offsets, so the project counts them as one function and gives them one symbol. This name says
   where the game calls the second one; the byte check cannot tell them apart. */
#define follow_camera_set_up_spring follow_camera_set_lateral_spring
extern void follow_camera_set_look_height(int, float, float);
extern void follow_camera_springs(void *);
extern void follow_camera_start_slide(void);
extern int register_beam_slot(void *, int, int);
extern void release_beam_slot(int);
extern int release_beam_slot_by_id(void *);
extern void reset_follow_camera_state_from_position(void *);
extern int set_beam_origin_transform_and_endpoint(void *, void *, void *);
extern void follow_camera_set_auto_pitch(float);
extern void set_follow_camera_angle_blend_from_direction(void *, float, float);
extern void set_follow_camera_angle_blend_from_position(int, float, float);
extern void follow_camera_lock_stick(void);
extern void follow_camera_no_pull_back(void);
extern void follow_camera_set_pull_back_distance(float);
extern void follow_camera_set_keep_orbit(int);
extern int try_select_follow_camera_volume(void *);
extern float update_follow_camera_angle_blend_from_direction(void *, void *, float);
extern void update_follow_camera_pose(void *);
extern void update_beam_slot(int, int);

#endif /* OVERLAYS_SHARED_FOLLOW_CAMERA_H */
