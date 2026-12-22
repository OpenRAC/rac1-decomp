#ifndef OVERLAYS_SHARED_CRATES_AND_VELDIN_SHIP_H
#define OVERLAYS_SHARED_CRATES_AND_VELDIN_SHIP_H

/* Functions defined in src/overlays/shared/crates_and_veldin_ship.c. */

#include "common.h"

extern void break_crate(void *, int, int);
extern void settle_crate_on_ground(void *);
extern void start_infobot_sparkles(void *);
struct FlashLight;
struct Moby;

extern struct Moby *spawn_flash_light(struct FlashLight *, void *, void *, void *);
extern void *spawn_burst_moby(void *, float);
extern void update_crate_stack_motion(void *);

#endif /* OVERLAYS_SHARED_CRATES_AND_VELDIN_SHIP_H */
