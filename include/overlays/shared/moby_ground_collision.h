#ifndef OVERLAYS_SHARED_MOBY_GROUND_COLLISION_H
#define OVERLAYS_SHARED_MOBY_GROUND_COLLISION_H

/* Functions defined in src/overlays/shared/moby_ground_collision.c. */

#include "common.h"

/* What MoveMobyWithCollision returns, added together */
#define MOVE_TOUCHED 1
#define MOVE_ON_GROUND 2
#define MOVE_GROUND_STEEP 4 /* the ground under it: more than 0.5 (29 degrees) */

extern void ClampVectorLength(void *, float);
extern int walk_moby_to_place(void *, void *, void *, void *);
extern int ComputeHitResponse(void *, void *, void *, int, void *, void *, int, int);
extern int FindNearestEligibleMoby(float, void *, void *, int, int, void *, int);
extern int FindNearestTargetMoby(void *, float, void *);
extern void InitKnockback(void *, void *, float, int, int, int);
extern void *MobyGetHitMessage(void *, int, int);
extern int MobySphereHitDirectional(int, float, void *, int, float, float, int, int, int);
extern void MobySpringTurn(void *, float, void *, float, float, float);
extern int MobySteerToward(void *, void *, void *, void *, float);
extern void MoveMobyWithCollision(int, int, float, float, float, int);
extern int PackColorRGBA(float, float, float, float);
extern void PostHitMessage(void *, int, int, void *, void *, float);
extern int RotateWithMoby(void *, void *, void *, void *, void *, void *);
extern void SendRadialMessageToMobys(void *, void *, void *, int, int, int, int, int, float, float, float);
extern float Spring(void *, float, void *, float, float, float);
extern float SpringTurn(float, float, void *, float, float, float);
extern void StartColorFade(void *, void *);
extern float SteerAngleWithVelocity(void *, float, void *, float, float, float);
extern void StepColorFade(void *, void *);
extern void add_ground_shadow(void *, float);
extern void add_random_offset_to_vector_xyz(void *, float);
extern void build_quaternion_from_axis_rotations(void *, void *);
extern void clip_negative_segment_endpoint_xyz(void *, void *);
extern float compute_directed_angle_delta(int, float, float);
extern float way_part_in_matrix_space(void *, void *, void *, int);
extern void copy_hero_light(void *);
extern int count_down_top_byte(void *, int);
extern float cubic_hermite_scalar(float, float, float, float, float);
extern int find_homing_missile_by_target(void *);
extern int find_nearest_path_point(void *, void *, void *, void *, void *, int, float, float, float);
extern int get_first_moby_in_group(void *, int, int, int);
extern float get_jump_rise_speed(void *, void *, void *, float, float);
extern void *get_moby_ride(void *);
extern void get_moby_ride_from_poses(void *, void *, void *, void *);
extern void *get_moby_target_info_lvl(void *);
extern float get_nearest_point_on_path_piece(void *, void *, void *, void *, float);
extern void grant_inventory_item(int, int);
extern void hit_mobys_around_moby_point(void *, float, float, float, int, int, int, int, int);
extern void initialize_hit_descriptor(float, void *, void *, int);
extern float interpolate_angle(float, float, float);
extern float lerp_float(float, float, float);
extern void interpolate_vector_xyz_cosine_eased(void *, void *, void *, float);
extern float interpolate_wrapped_angle_cosine_eased(float, float, float);
extern void interpolate_wrapped_rotations_cosine_eased(void *, void *, void *, float);
extern int is_ammo_moby(void *);
extern int is_crate_moby(int);
extern int is_not_breakable_crate(void *);
extern int is_point_in_cylinder(void *, int);
extern int is_point_in_sphere(void *, int);
extern void make_hit_descriptor(void *, void *, int, float, void *);
extern void moby_index_list_add(void *, void *, int);
extern void moby_index_list_remove(void *, void *);
extern int move_moby_with_collision_integer_radius(void *, void *, float, int, float, int);
extern int move_moby_xy_with_collision_constraints(void *, void *, void *, float, float, float, float, int);
extern float normalize_angle(float);
extern int offset_path_index(void *, int, int, int);
extern int point_in_path_xy(void *, void *, int);
extern int pose_from_moby_space(int, void *, void *, void *, void *, void *);
extern int pose_to_moby_space(void *, void *, void *, void *, void *, void *);
extern void post_hit_message_without_push(float, void *, void *, int, void *);
extern float predict_fall_height(float *a, float *b, int *out, float f);
extern void predict_position_with_vertical_drop(void *, void *, void *, int, float);
extern float probe_ground_height_under_water(void *);
extern int probe_vertical_ground_collision(void *, int, int, float, float);
extern float randf_sym(float lo, float hi);
extern int random_int_between(int, int);
extern void random_vector(void *, float, float);
extern void record_moby_hit(void *, void *);
extern int sample_path(void *, void *, void *, void *, int, float);
/* KEPT: sample_path with the distance before the loop flag. The code of many callers has it in this order. */
extern int sample_path_dist_first(void *, void *, int *, float *, float, int) __asm__("func_L00_0025E860");
extern void set_ground_height_band(void *);
extern s32 solve_quadratic_equation(f32 *, f32 *, f32, f32, f32);
extern void spawn_explosion(void *, void *, void *, float, float, int, int, int, float, float, float, float, int, float,
                            int, int, int, int);
extern void spawn_burning_moby_flames(void *, void *, int);
extern void spawn_small_explosion(void *, void *, int, float, float);
extern void spawn_small_gold_explosion(void *, void *, int, float, float);
extern void split_hit_push(void *, void *, void *, void *);
extern float spring_angle(void *, float, void *, int, float, float, float);
extern float step_angle_toward_target(void *, int, float, float);
/* KEPT: step_angle_toward_target with the goal before the direction. The code of some callers has it in this order. */
extern float step_angle_goal_first(float *, float, int, float) __asm__("func_L00_0025CC58");
extern int step_moby_motion(void *, void *);
extern void remove_vector_along_axis(void *, void *, void *, float);
extern void swap_color_channel_words(int *, int *, int *, int);
extern unsigned int swap_packed_color_channels(unsigned int, int);
extern int sweep_line_hits(void *, void *, void *, void *, void *, void *, int);
extern int moby_has_collision_triangles(void *);
extern void unlock_planet(int);
extern int update_arc_motion(void *, void *);

#endif /* OVERLAYS_SHARED_MOBY_GROUND_COLLISION_H */
