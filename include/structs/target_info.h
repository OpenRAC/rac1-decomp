#ifndef STRUCTS_TARGET_INFO_H
#define STRUCTS_TARGET_INFO_H

#include "common.h"
#include "structs/vector.h"

struct Moby;
struct Knockback;
struct MobyRide;
struct MobyWalk;

/* What other code may know about a moby that can be hit, aimed at, looked at or stood on. It is the first block that
   the
   pvars of such a moby point to; get_moby_target_info_lvl returns it. Each field is named for what its readers do with
   it. */
typedef struct MobyTargetInfo {
    f32 health; /* 0x00 alive while above 0 */
    s16 max_health; /* 0x04 the health it was placed with */
    s16 unk_6; /* 0x06 only written, with a time in ticks when a hit makes the moby flash; no reader is known */
    u8 weight; /* 0x08 0 light to 3 heavy: how much hits push it (structs/hit_response.h) */
    u8 wrench_sound; /* 0x09 1: the wrench makes another sound when it hits it */
    u8 radius; /* 0x0A */
    u8 no_aim_ahead; /* 0x0B 1: missiles aim at where it is, not at where it will be */
    u8 missile_speed; /* 0x0C of missiles that aim at it, per second; 0 the normal one */
    u8 pad_D;
    u8 unk_E; /* 0x0E */
    u8 pad_F;
    f32 aim_height; /* 0x10 how far above Moby.pos to aim */
    s16 last_hit; /* 0x14 HitInfo.source_class of the last hit */
    s16 hit_now; /* 0x16 the same for this frame, -1 none */
    struct Moby *taunter; /* 0x18 the Taunter that calls it, 0 none */
    s16 hit_timer; /* 0x1C while it runs, last_hit does not hurt it again */
    u16 flags; /* 0x1E MOBY_INFO_* */
    Vec4f velocity; /* 0x20 per frame */
    f32 unk_30; /* 0x30 */
    f32 unk_34; /* 0x34 */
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
    struct MobyRide *ride; /* 0x08 */
    u8 *color; /* 0x0C the colour of its light is at 4, 5 and 6 */
    struct Knockback *knockback; /* 0x10 */
    void *suck_record; /* 0x14 SuckRecord */
    struct MobyWalk *walk; /* 0x18 */
    void *unk1C;
} MobyBlocks;

#endif /* STRUCTS_TARGET_INFO_H */
