#ifndef OVERLAYS_L04_EUDORA_WALKER_RIG_GAIT_H
#define OVERLAYS_L04_EUDORA_WALKER_RIG_GAIT_H

/* Functions defined in src/overlays/l04_eudora/walker_rig_gait.c. */

#include "common.h"

struct Moby;
struct LegRig;

extern void initialize_leg_rig(struct Moby *, struct LegRig *);
extern void initialize_leg_rig_angle_defaults(struct Moby *, struct LegRig *);
extern int leg_walker_update(struct Moby *, struct LegRig *, float, float, float);
extern void reset_leg_rig_from_animation(struct Moby *, struct LegRig *);

#endif /* OVERLAYS_L04_EUDORA_WALKER_RIG_GAIT_H */
