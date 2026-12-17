#ifndef OVERLAYS_SHARED_MORPHORAY_CHICKEN_AND_DRONES_H
#define OVERLAYS_SHARED_MORPHORAY_CHICKEN_AND_DRONES_H

/* Functions defined in src/overlays/shared/morphoray_chicken_and_drones.c. */

#include "common.h"
#include "structs/moby.h"
#include "structs/vector.h"

extern void release_glove_of_doom_held_moby(Vec4 *, Moby *, Vec4 *);
extern void replenish_hero_drones(void);
extern char *spawn_feather_moby(void *, void *, float *);
extern char *spawn_homing_shot(Moby *, float, float, float, float, void *, Moby *);
extern char *spawn_morphoray_chicken(Moby *);

#endif /* OVERLAYS_SHARED_MORPHORAY_CHICKEN_AND_DRONES_H */
