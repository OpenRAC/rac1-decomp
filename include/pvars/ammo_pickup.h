#ifndef PVARS_AMMO_PICKUP_H
#define PVARS_AMMO_PICKUP_H

#include "structs/vector.h"

/* Moby.state of ammo that lies around */
enum AmmoPickupState {
    AMMO_STARTS = 0,
    AMMO_LIES = 1,
    AMMO_TAKEN = 2, /* flies to the hero */
    AMMO_NOT_NEEDED = 3, /* the hero stands in it with full ammo: it is faint */
    AMMO_GROWS = 4
};

typedef struct AmmoPickupVars {
    s32 amount; /* 0x00 */
    s16 crate_pose_key; /* 0x04 only written: CrateVars.start_pose_key of the crate that it was in */
    s16 recovery_timer; /* 0x06 only written: 60 ticks when AMMO_NOT_NEEDED begins */
    s32 weapon; /* 0x08 ItemId */
    f32 unk_0C; /* 0x0C an argument of the function that makes it, always 0; not read */
    Vec4f velocity; /* 0x10 per frame */
    s32 timer; /* 0x20 frames until it can be taken */
    f32 rise_speed; /* 0x24 */
    f32 resting_height; /* 0x28 the hero gets it when it falls far below this */
} AmmoPickupVars;

#endif /* PVARS_AMMO_PICKUP_H */
