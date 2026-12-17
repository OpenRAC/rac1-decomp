#ifndef OVERLAYS_SHARED_ELECTRIC_WATER_H
#define OVERLAYS_SHARED_ELECTRIC_WATER_H

/* Functions defined in src/overlays/shared/electric_water.c. */

#include "common.h"
#include "structs/moby.h"

extern void draw_water_bolt(Moby *);
extern char *spawn_sentrybot_projectile(char *, float *, char *);

#endif /* OVERLAYS_SHARED_ELECTRIC_WATER_H */
