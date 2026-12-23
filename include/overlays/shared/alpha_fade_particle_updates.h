#ifndef OVERLAYS_SHARED_ALPHA_FADE_PARTICLE_UPDATES_H
#define OVERLAYS_SHARED_ALPHA_FADE_PARTICLE_UPDATES_H

/* Functions defined in src/overlays/shared/alpha_fade_particle_updates.c. */

#include "common.h"

extern void load_misc_animations_into_stash(void);
extern void *spawn_cloud_particle(void *, void *, int, int, int, int, float, float, float, float, float);
extern void *spawn_dot_particle(void *, int, int);
extern int spawn_ember_particle(void *, void *, int, float, float, float, int, int, int);
extern void *spawn_fading_glow_particle(void *, void *, int, unsigned char, unsigned char, int, float);
extern void *spawn_flare_particle(void *, int, float, float, int, int, int, void *, float);
extern char *spawn_flicker_particle(void *, void *, int, void *);
extern void spawn_footprint_particle(void *, float, int);
extern void spawn_glow_around_moby_particle(void *, int, int, int, int, void *, void *, float, float);
extern unsigned char *spawn_gray_smoke_particle(void *, void *, float);
extern void *spawn_ground_fire_particle(void *, unsigned char, unsigned char, unsigned char, unsigned char,
                                        unsigned char, void *, float, float);
extern int spawn_joint_tail_particle(void *, int, float, float, unsigned int, unsigned int);
extern void *spawn_morph_spark_particle(void *, void *, int, float);
extern void *spawn_orbit_trail_particle(float, float, int, void *, int, int, int, void *);
extern void *spawn_ripple_particle(void *, int, int, float, float);
extern void *spawn_splash_particle(void *, void *, void *, float, float);
extern void spawn_splat_particle(void *, int, float, float);
extern void *spawn_timed_sprite_particle(void *, int, unsigned char, int, int, int, int, float);

#endif /* OVERLAYS_SHARED_ALPHA_FADE_PARTICLE_UPDATES_H */
