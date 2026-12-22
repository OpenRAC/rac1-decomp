#ifndef OVERLAYS_SHARED_TRESPASSER_AND_THROWING_GLOVES_H
#define OVERLAYS_SHARED_TRESPASSER_AND_THROWING_GLOVES_H

/* Functions defined in src/overlays/shared/trespasser_and_throwing_gloves.c. */

#include "common.h"
#include "structs/moby.h"
#include "structs/vector.h"

extern void aim_throw_arc(float *, float *, float *, float, float, float);
extern void compute_glove_of_doom_launch_velocity(float *, float *, float *, float, float, float);
extern void throw_decoy(float *, Moby *, Vec4 *);
extern Moby *spawn_decoy(Moby *, Vec4 *, Vec4 *);
extern void spawn_moby_collision_particles(Moby *);
extern Moby *spawn_ammo_pickup(void *, int, int, int);
extern int try_collect_ammo_pickup(Moby *);

#endif /* OVERLAYS_SHARED_TRESPASSER_AND_THROWING_GLOVES_H */
