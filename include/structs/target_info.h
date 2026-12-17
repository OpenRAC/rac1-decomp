#ifndef STRUCTS_TARGET_INFO_H
#define STRUCTS_TARGET_INFO_H

#include "common.h"

struct Moby;

/* What other code may know about a moby that can be hit, aimed at, looked at or stood on. It is the first block that the
   pvars of such a moby point to; get_moby_target_info_lvl returns it. Each field is named for what its readers do with it. */
typedef struct MobyTargetInfo {
    f32 health; /* 0x00 alive while above 0 */
    s16 kind; /* 0x04 */
    u8 pad_6[3];
    u8 wrench_sound; /* 0x09 1: the wrench makes another sound when it hits it */
    u8 radius; /* 0x0A */
    u8 no_aim_ahead; /* 0x0B 1: missiles aim at where it is, not at where it will be */
    u8 missile_speed; /* 0x0C of missiles that aim at it, per second; 0 the normal one */
    u8 pad_D;
    u8 unk_E; /* 0x0E */
    u8 pad_F;
    f32 aim_height; /* 0x10 how far above Moby.pos to aim */
    s16 last_hit; /* 0x14 HitInfo.source_class of the last hit */
    u8 pad_16[2];
    struct Moby *taunter; /* 0x18 the Taunter that calls it, 0 none */
    s16 hit_count; /* 0x1C */
    u16 flags; /* 0x1E MOBY_INFO_* */
    u8 pad_20[24];
    u8 look_range; /* 0x38 the hero looks at it from this close */
    u8 look_priority; /* 0x39 the highest one wins */
    u8 look_height; /* 0x3A how far above Moby.pos to look, in eighths */
    u8 pad_3B;
    u8 look_anim; /* 0x3C which animation the hero plays while looking at it, 0 the normal one */
} MobyTargetInfo;

#define MOBY_INFO_LEDGE 1 /* the hero can hang from its edge */
#define MOBY_INFO_HARD 2 /* the wrench bounces off */
#define MOBY_INFO_NO_WALK_GROUND 8 /* counts as on_flagged_ground_moby, as mobies of class 500 to 540 do */
#define MOBY_INFO_MISSILE_COMES 0x80 /* a missile was fired at it */

/* Moby.flags: its pvars start with pointers to the blocks that other code may read. 0: it has none of that kind. */
#define MOBY_HAS_BLOCKS 0x20

typedef struct MobyBlocks {
    MobyTargetInfo *info; /* 0x00 */
    void *unk04;
    void *unk08;
    u8 *color; /* 0x0C the colour of its light is at 4, 5 and 6 */
    void *turn; /* 0x10 how it turns while the Suck Cannon has it (assumed) */
    void *suck_record; /* 0x14 SuckRecord */
    void *unk18[2];
} MobyBlocks;

#endif /* STRUCTS_TARGET_INFO_H */
