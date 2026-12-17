#ifndef OVERLAYS_SHARED_SENTRYBOT_H
#define OVERLAYS_SHARED_SENTRYBOT_H

/* Functions defined in src/overlays/shared/sentrybot.c. */

#include "common.h"
#include "structs/moby.h"

extern int hero_is_near_ground(void);
extern void spawn_rocket_trail(Moby *);

#endif /* OVERLAYS_SHARED_SENTRYBOT_H */
