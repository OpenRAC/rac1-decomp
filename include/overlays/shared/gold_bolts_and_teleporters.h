#ifndef OVERLAYS_SHARED_GOLD_BOLTS_AND_TELEPORTERS_H
#define OVERLAYS_SHARED_GOLD_BOLTS_AND_TELEPORTERS_H

/* Functions defined in src/overlays/shared/gold_bolts_and_teleporters.c. */

#include "common.h"

extern void attach_cutscene_fixed_scale_manipulator(void);
extern void draw_burning_piece_glow(Moby *);
extern void render_level_water_grids_l01(void);
extern void set_pose_camera_ease_slopes(float, float);
extern struct Moby *spawn_debris_moby(Vec4f *, Vec4f *, s32, s32, s32, f32, f32, f32, f32);
extern char *spawn_sandmouse_projectile(char *, char *, float, float, float, float);
extern void place_teleporter_parts(struct Moby *);

#endif /* OVERLAYS_SHARED_GOLD_BOLTS_AND_TELEPORTERS_H */
