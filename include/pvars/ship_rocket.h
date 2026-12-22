#ifndef PVARS_SHIP_ROCKET_H
#define PVARS_SHIP_ROCKET_H

#include "structs/moby.h"
#include "structs/vector.h"

/* A rocket that follows a moby: that of a fighter jet (MOBY_CLASS_ROCKET_295) and that of the ship of Pokitaru
   (MOBY_CLASS_ROCKET_1034), whose update does not use what comes after yaw_velocity. */
typedef struct ShipRocketVars {
    Vec4A velocity; /* 0x00 per frame */
    Vec4A target_pos; /* 0x10 in the last frame */
    Moby *owner; /* 0x20 it cannot hit this moby */
    Moby *target; /* 0x24 0 none */
    s32 life; /* 0x28 frames left */
    f32 speed; /* 0x2C */
    f32 yaw_velocity; /* 0x30 */
    f32 pitch_velocity; /* 0x34 */
    u8 pad_38[4];
    s32 target_class; /* 0x3C Moby.oclass of the target */
} ShipRocketVars;

#endif /* PVARS_SHIP_ROCKET_H */
