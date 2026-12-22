#ifndef OVERLAYS_SHARED_PLASMABOT_H
#define OVERLAYS_SHARED_PLASMABOT_H

/* Functions defined in src/overlays/shared/plasmabot.c. */

#include "common.h"

extern void spawn_minebot_jet(void *);
extern void minebot_start_path(void *);
extern void let_minebot_mine_go(void *);
extern char *spawn_minebot_mine(void *, void *);
extern void *spawn_burning_debris(void *, void *, int);
extern void *spawn_plasmabot_death_debris(void *, void *);
extern void minebot_carry_mine(void *);

#endif /* OVERLAYS_SHARED_PLASMABOT_H */
