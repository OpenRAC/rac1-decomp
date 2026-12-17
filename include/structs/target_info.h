#ifndef STRUCTS_TARGET_INFO_H
#define STRUCTS_TARGET_INFO_H

#include "common.h"

/* What other code may know about a moby that can be hit, aimed at, looked at or stood on. It is the first block that the
   pvars of such a moby point to; get_moby_target_info_lvl returns it. Each field is named for what its readers do with it. */
typedef struct MobyTargetInfo {
    f32 health; /* 0x00 alive while above 0 */
    s16 kind; /* 0x04 */
    u8 pad_6[4];
    u8 radius; /* 0x0A */
    u8 pad_B[3];
    u8 unk_E; /* 0x0E */
    u8 pad_F;
    f32 aim_height; /* 0x10 how far above Moby.pos to aim */
    u8 pad_14[10];
    u16 flags; /* 0x1E MOBY_INFO_* */
    u8 pad_20[24];
    u8 look_range; /* 0x38 the hero looks at it from this close */
    u8 look_priority; /* 0x39 the highest one wins */
    u8 look_height; /* 0x3A how far above Moby.pos to look, in eighths */
    u8 pad_3B;
    u8 look_anim; /* 0x3C which animation the hero plays while looking at it, 0 the normal one */
} MobyTargetInfo;

#define MOBY_INFO_LEDGE 1 /* the hero can hang from its edge */
#define MOBY_INFO_NO_WALK_GROUND 8 /* counts as on_flagged_ground_moby, as mobies of class 500 to 540 do */

#endif /* STRUCTS_TARGET_INFO_H */
