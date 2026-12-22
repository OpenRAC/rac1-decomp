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
    s16 hurt_timer; /* 0x06 frames left of the flash of a hit; while it runs, a birdbot, a peckbot and a toxic crab
                       ignore some hits */
    u8 weight; /* 0x08 0 light to 3 heavy: how much hits push it (structs/hit_response.h). Some platforms
                  have 4, which is past the tables */
    u8 wrench_sound; /* 0x09 1: the wrench makes another sound when it hits it */
    u8 radius; /* 0x0A */
    u8 no_aim_ahead; /* 0x0B 1: missiles aim at where it is, not at where it will be */
    u8 missile_speed; /* 0x0C of missiles that aim at it, per second; 0 the normal one */
    /* 0x0D not 0: FollowCameraControl.mode is 1 while the hero is within 15 of it (structs/camera.h) */
    u8 steers_camera;
    u8 morph; /* 0x0E 1: a Morph-o-Ray writes 2 here instead of deleting it, and it does so itself */
    u8 pad_F;
    f32 aim_height; /* 0x10 how far above Moby.pos to aim */
    s16 last_hit; /* 0x14 HitInfo.source_class of the last hit */
    s16 hit_now; /* 0x16 the same for this frame, -1 none */
    struct Moby *taunter; /* 0x18 the Taunter that calls it, 0 none */
    s16 hit_timer; /* 0x1C while it runs, last_hit does not hurt it again */
    u16 flags; /* 0x1E MOBY_INFO_* */
    Vec4f velocity; /* 0x20 per frame */
    f32 unk_30; /* 0x30 only written; 0, 6 or 8 in the level data */
    f32 unk_34; /* 0x34 the same; 0, 2.5 or 4 */
    u8 look_range; /* 0x38 the hero looks at it from this close */
    u8 look_priority; /* 0x39 the highest one wins */
    u8 look_height; /* 0x3A how far above Moby.pos to look, in eighths */
    u8 pad_3B;
    u8 look_anim; /* 0x3C which animation the hero plays while looking at it, 0 the normal one */
} MobyTargetInfo;

#define MOBY_INFO_LEDGE 1 /* the hero can hang from its edge */
#define MOBY_INFO_HARD 2 /* the wrench bounces off */
/* 4 is set too, on platforms; nothing in C reads it. */
#define MOBY_INFO_NO_WALK_GROUND 8 /* counts as on_no_walk_moby, as mobies of class 500 to 540 do */
#define MOBY_INFO_MISSILE_COMES 0x80 /* a missile was fired at it; nothing in C reads it */

/* Moby.flags: its pvars start with pointers to the blocks that other code may read. 0: it has none of that kind. */
#define MOBY_HAS_BLOCKS 0x20

typedef struct MobyBlocks {
    MobyTargetInfo *info; /* 0x00 */
    void *unk_04; /* 0x04 a block that nothing here reads */
    struct MobyRide *ride; /* 0x08 */
    u8 *color; /* 0x0C the colour of its light is at 4, 5 and 6 */
    struct Knockback *knockback; /* 0x10 */
    void *suck_record; /* 0x14 SuckRecord */
    struct MobyWalk *walk; /* 0x18 */
    void *unk_1C; /* 0x1C no moby of the levels has it, and nothing reads it */
} MobyBlocks;

#endif /* STRUCTS_TARGET_INFO_H */
