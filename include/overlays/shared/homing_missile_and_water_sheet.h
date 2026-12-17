#ifndef OVERLAYS_SHARED_HOMING_MISSILE_AND_WATER_SHEET_H
#define OVERLAYS_SHARED_HOMING_MISSILE_AND_WATER_SHEET_H

/* Functions defined in src/overlays/shared/homing_missile_and_water_sheet.c. */

#include "common.h"
#include "structs/moby.h"

struct JetVars;

/* Moby.state of a lock that the hero opens by pulling it out or slamming it down. */
enum ThrusterPackLockState { LOCK_STARTS = 0, LOCK_CLOSED = 1, LOCK_PRESSED = 2 };

extern void Group_CopyZToTableSlots(Moby *);
extern void append_rotated_textured_screen_quad(float, float, float, float, float, int, int, long, int, int, int, int,
                                                int);
extern void append_scaled_screen_triangle_strip(void *, int, float, float, unsigned int, unsigned long, float);
extern void draw_quarter_turn_textured_quads(float, float, float, float, unsigned char, unsigned char, unsigned char,
                                             unsigned char);
extern void emit_type_74_particles_from_moby_joints(Moby *, struct JetVars *);
extern void project_world_point_to_screen_pixels(void *, int *, int *, int);
extern void queue_oil_tanker_front_texture_2b_batches(int);
extern Moby *select_homing_missile_target(float *, float *, float, float, float);
extern Moby *spawn_blarg_ship_shot(Moby *, float *, float *, float, float, float);
extern Moby *spawn_fighter_jet_missile(Moby *, float *, float *, float, float);
extern int is_pack_lock_pressed(Moby *);
extern void update_moby_hit_stats_and_state(Moby *);
extern void update_moby_path_transform(Moby *);
extern void update_moby_trail_points(Moby *);

#endif /* OVERLAYS_SHARED_HOMING_MISSILE_AND_WATER_SHEET_H */
