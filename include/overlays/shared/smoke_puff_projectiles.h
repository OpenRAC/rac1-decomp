#ifndef OVERLAYS_SHARED_SMOKE_PUFF_PROJECTILES_H
#define OVERLAYS_SHARED_SMOKE_PUFF_PROJECTILES_H

/* Functions defined in src/overlays/shared/smoke_puff_projectiles.c. */

#include "common.h"

extern void *spawn_blarg_trooper_projectile(void *, void *, void *, int);
extern void *spawn_gun(void *, void *);
extern void spawn_puffs_along_edges(void *);

#endif /* OVERLAYS_SHARED_SMOKE_PUFF_PROJECTILES_H */
