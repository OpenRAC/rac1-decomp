#ifndef OVERLAYS_SHARED_GADGEBOT_CONTAINERS_AND_FROG_H
#define OVERLAYS_SHARED_GADGEBOT_CONTAINERS_AND_FROG_H

/* Functions defined in src/overlays/shared/gadgebot_containers_and_frog.c. */

#include "common.h"

struct Moby;

extern void infobot_appear(struct Moby *);
extern void select_hero_or_gadgebot_target(struct Moby *, struct Moby **, f32);

#endif /* OVERLAYS_SHARED_GADGEBOT_CONTAINERS_AND_FROG_H */
