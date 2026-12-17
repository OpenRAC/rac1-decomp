#ifndef OVERLAYS_L08_BATALIA_OFFSET_EFFECTS_H
#define OVERLAYS_L08_BATALIA_OFFSET_EFFECTS_H

/* Functions defined in src/overlays/l08_batalia/offset_effects.c. */

#include "common.h"

extern void *spawn_rising_cloud_particle(void *, float, void *, void *, short, unsigned char, unsigned char,
                                         unsigned char, unsigned char);
extern void spawn_faint_smoke_particle(void *, void *, int, float);
extern int spawn_animated_particle_on_moby(void *);

#endif /* OVERLAYS_L08_BATALIA_OFFSET_EFFECTS_H */
