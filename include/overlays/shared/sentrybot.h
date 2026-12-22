#ifndef OVERLAYS_SHARED_SENTRYBOT_H
#define OVERLAYS_SHARED_SENTRYBOT_H

/* Functions defined in src/overlays/shared/sentrybot.c. */

#include "common.h"
#include "structs/moby.h"

extern int is_hero_in_water_or_at_water_ledge(void);
extern void spawn_rocket_trail(Moby *);

#endif /* OVERLAYS_SHARED_SENTRYBOT_H */
