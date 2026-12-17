#ifndef PVARS_MORPHORAY_H
#define PVARS_MORPHORAY_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Morph-o-Ray (item). The Deplanetizer uses the same beam. */
typedef struct MorphorayVars {
    Vec4 start; /* 0x00 of the beam */
    Moby *target; /* 0x10 */
    f32 full_health; /* 0x14 of the target */
    f32 health_left; /* 0x18 at 0 it becomes a chicken */
    s16 shot_timer; /* 0x1C */
    s16 counted; /* 0x1E this use is counted */
    u8 pad_20[20];
    s32 meter; /* 0x34 the HUD item, -1 none */
    u8 pad_38[12];
    s32 target_wait; /* 0x44 frames until it can take another target */
    f32 yaw; /* 0x48 where the beam goes */
    f32 pitch; /* 0x4C */
} MorphorayVars;

#endif /* PVARS_MORPHORAY_H */
