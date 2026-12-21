#ifndef OVERLAYS_L06_BLARG_HANGAR_DOOR_AND_GAS_VENTS_H
#define OVERLAYS_L06_BLARG_HANGAR_DOOR_AND_GAS_VENTS_H

/* Functions defined in src/overlays/l06_blarg/hangar_door_and_gas_vents.c. */

#include "common.h"
#include "structs/moby.h"

extern int func_L06_002EB140(Moby *moby, void *pos);
extern void frogs_wait_for_spawner(int group);
extern int func_L06_002EB2D0(int group);
extern void gas_vents_turn_on(int group);
extern void gas_vents_turn_off(int group);
extern void iris_door_open(Moby *moby);
extern void iris_door_close(Moby *moby);
extern void moby_group_sleep(int group);
extern void moby_group_wake(int group);
extern void split_door_open(Moby *moby);

#endif /* OVERLAYS_L06_BLARG_HANGAR_DOOR_AND_GAS_VENTS_H */
