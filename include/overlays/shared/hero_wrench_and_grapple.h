#ifndef OVERLAYS_SHARED_HERO_WRENCH_AND_GRAPPLE_H
#define OVERLAYS_SHARED_HERO_WRENCH_AND_GRAPPLE_H

/* Functions defined in src/overlays/shared/hero_wrench_and_grapple.c. */

#include "common.h"

extern void l02_hero_move_state_velocity(void);
extern int l02_process_hero_equipped_item_input(void);
extern void l02_update_hero_target_speed_from_stick(void);

#endif /* OVERLAYS_SHARED_HERO_WRENCH_AND_GRAPPLE_H */
