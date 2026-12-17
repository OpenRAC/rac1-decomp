#ifndef OVERLAYS_SHARED_MINE_BOMB_AND_DEBRIS_H
#define OVERLAYS_SHARED_MINE_BOMB_AND_DEBRIS_H

/* Functions defined in src/overlays/shared/mine_bomb_and_debris.c. */

#include "common.h"
#include "structs/moby.h"

extern char *SpawnFallingSpark(char *, char *, int, int, int);
extern float calculate_eased_step_sum(int);
extern void draw_bomb_landing_marker(Moby *);
extern void emit_object_offset_particle_burst(Moby *);
extern void emit_object_offset_particles(Moby *);
extern void launch_bomb(float *, Moby *, float *);
extern char *spawn_bomb(int, void *);
extern unsigned char *spawn_crate_debris(Moby *, void *, void *, void *, int, int, float, float);
extern unsigned char *spawn_devastator_missile(Moby *, Vec4 *, Moby *, float, float, float, float, float);
extern char *spawn_glow_particle(void *, void *, void *, float, int, unsigned char, unsigned char, unsigned char,
                                 unsigned char);

#endif /* OVERLAYS_SHARED_MINE_BOMB_AND_DEBRIS_H */
