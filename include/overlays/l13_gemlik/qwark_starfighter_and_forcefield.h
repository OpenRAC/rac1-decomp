#ifndef OVERLAYS_L13_GEMLIK_QWARK_STARFIGHTER_AND_FORCEFIELD_H
#define OVERLAYS_L13_GEMLIK_QWARK_STARFIGHTER_AND_FORCEFIELD_H

/* Functions defined in src/overlays/l13_gemlik/qwark_starfighter_and_forcefield.c. */

#include "common.h"
#include "structs/moby.h"

extern Moby *create_attached_rocket(Moby *owner, short joint);
extern void launch_attached_rocket(Moby *moby, void *velocity, Moby *target, float range);
extern Moby *spawn_gemlik_projectile(float range, float *pos, float *velocity, Moby *owner);
extern Moby *spawn_moby_joint_attachment(Moby *src, int joint, int oclass);

#endif /* OVERLAYS_L13_GEMLIK_QWARK_STARFIGHTER_AND_FORCEFIELD_H */
