#ifndef OVERLAYS_SHARED_HERO_UPDATE_GROUND_MATERIAL_H
#define OVERLAYS_SHARED_HERO_UPDATE_GROUND_MATERIAL_H

/* Functions defined in src/overlays/shared/hero_update_ground_material.c. */

#include "common.h"

extern void l01_update_hero_ground_contact_and_surface_slopes(void);
extern int l01_hero_check_damage(int);
extern void l01_steer_hero_planar_velocity(float);
extern void l01_clip_hero_velocity_against_probed_surfaces(int);
extern void l01_enter_hero_vehicle_mode(int, int, int);
extern void l01_exit_hero_vehicle_mode(void);
extern int l01_hero_idle_sequence(int);
extern void l01_update_hero_in_vehicle_mode(void);
extern void l01_update_hero_target_speed_from_stick(void);
extern void l01_set_hero_idle_state_for_vehicle_mode(void);
extern void l01_play_hero_footstep(int a0, int a1, int a2);
extern void l01_update_hero_locomotion_state(void);
extern int l01_probe_hero_ledge_edge(float *, float *);
extern void update_hero_blink_and_gold_weapon_tint(void);
extern void l01_apply_hero_ground_effects(void);
extern void l01_check_ledge_grab(void);

#endif /* OVERLAYS_SHARED_HERO_UPDATE_GROUND_MATERIAL_H */
