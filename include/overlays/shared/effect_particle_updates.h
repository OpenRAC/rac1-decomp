#ifndef OVERLAYS_SHARED_EFFECT_PARTICLE_UPDATES_H
#define OVERLAYS_SHARED_EFFECT_PARTICLE_UPDATES_H

/* Functions defined in src/overlays/shared/effect_particle_updates.c. */

#include "common.h"

extern int spawn_bubble_particle(void *, void *, float, float);
extern void *spawn_debris_particle(void *, void *, int, int, float, int, int);
extern void *spawn_drifting_glow_particle(void *, float, float, float, int, void *, float, int);
extern void spawn_drop_particle(void *, void *, int, int);
extern void *spawn_fading_particle(void *, void *, int, int, float);
extern void *spawn_falling_spark_particle(void *, void *, int, int, float, int, int, int, int);
extern void *spawn_fire_breath_particle(void *, void *, unsigned char, int);
extern void spawn_fire_particle(void *, void *, int, int, float, int, int, int, int, float);
extern void *spawn_flame_particle(void *, void *, unsigned long, float);
extern void spawn_flash_particle(void *, unsigned char, unsigned char, unsigned char, float, float, int);
extern void *spawn_glow_on_moby_particle(void *, int, int, int, float);
extern void spawn_growing_particle(void *, void *, int, int, float, int);
extern void spawn_growing_spark_particle(void *, void *, int, int, int, int, int, int);
extern void *spawn_moby_heat_particle(void *);
extern void spawn_sinking_dust_particle(void *, void *);
extern void spawn_small_cloud_particle(float, void *, int);
extern void spawn_smoke_particle(void *pos, void *vel, int color, int tag, int life, float size);
extern void *spawn_spark_particle(void *, void *, int, int, int, int, float);
extern void spawn_sticking_spark_particle(void *, void *, int);
extern void spawn_streak_particle(void *, void *);
extern unsigned char *spawn_twinkle_particle(void *pos, int spin, int col, float range, float f1, float f2, float f3,
                                             float scale);

#endif /* OVERLAYS_SHARED_EFFECT_PARTICLE_UPDATES_H */
