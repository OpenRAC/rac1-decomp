#ifndef STRUCTS_SUCK_RECORD_H
#define STRUCTS_SUCK_RECORD_H

#include "structs/moby.h"
#include "structs/vector.h"

/* SuckRecord.state */
enum SuckState {
    SUCK_FREE = 0,
    SUCK_TURNS = 1, /* the beam reached it: it turns its back to the cannon */
    SUCK_RISES = 2,
    SUCK_FLIES_IN = 3,
    SUCK_STORED = 4,
    SUCK_SHOT = 5,
    SUCK_ROLLS = 6, /* shot, and it touched something */
    SUCK_FALLS = 7, /* the cannon let it go */
    SUCK_NEVER = 8, /* the Suck Cannon cannot take it */
    SUCK_STATE_9 = 9 /* as NEVER; nothing sets it */
};

/* Index in SuckRecord.anims */
enum SuckAnim {
    SUCK_ANIM_TURN = 1,
    SUCK_ANIM_RISE = 2,
    SUCK_ANIM_FLY_IN = 3,
    SUCK_ANIM_STORED = 4,
    SUCK_ANIM_SHOT = 5,
    SUCK_ANIM_ROLL = 6,
    SUCK_ANIM_FALL = 7
};

/* What a moby needs to be taken in and fired by the Suck Cannon. get_moby_suck_cannon_record finds it. */
typedef struct SuckRecord {
    Vec4 pull_pos; /* 0x00 of the cannon; w is 1 while it pulls, and goes down by 1 each frame after that */
    Vec4 velocity; /* 0x10 of the shot */
    Vec4 start_turn; /* 0x20 how it was turned before it flew in: a quaternion */
    Vec4 old_pos; /* 0x30 */
    Vec4 target_pos; /* 0x40 where the target was a frame ago, with aim_height */
    Vec4 way_to_touched; /* 0x50 from its middle to the point it touched; straight up while it rolls */
    Moby *cannon; /* 0x60 */
    f32 start_dist; /* 0x64 how far away it was when it began to fly in */
    s16 state; /* 0x68 SuckState */
    s16 slot; /* 0x6A index in Hero.suction_mobys, -1 none */
    f32 progress; /* 0x6C of SUCK_RISES and SUCK_FLIES_IN, 0 to 1 */
    u8 *anims; /* 0x70 the animations it plays, see SuckAnim */
    Moby *target; /* 0x74 of the shot, 0 none */
    f32 fall_anim_speed; /* 0x78 of SUCK_ANIM_FALL when it has ended once */
    f32 growth; /* 0x7C how fast it gets back to its size after the shot */
    f32 radius; /* 0x80 of the shot */
    s32 end_collision_disable; /* 0x84 goes to Moby.collision_disable when the shot is over */
    s32 shot_collision_disable; /* 0x88 and while it rolls */
    f32 fall_radius; /* 0x8C */
    f32 aim_height; /* 0x90 how far above the place of the target to aim */
    s32 life; /* 0x94 frames left of the shot */
    f32 pull_speed; /* 0x98 */
    s16 fire_sound; /* 0x9C -1 none */
    s16 hit_sound; /* 0x9E -1 none */
    s32 unk_A0; /* 0xA0 only set to -1, as the next three */
    s32 unk_A4; /* 0xA4 */
    s32 unk_A8; /* 0xA8 */
    s32 unk_AC; /* 0xAC */
} SuckRecord;
typedef char suck_record_size[(sizeof(SuckRecord) == 176) ? 1 : -1];

/* MobyClass.callbacks of a moby that the Suck Cannon can take. Without `pull` or `get_record` it is not taken, without
   `end` it is deleted after the shot; for the others nothing happens. */
typedef struct SuckHooks {
    s32 (*pull)(
        Moby *, void *,
        Moby
            *); /* 0x00 gets the place of the muzzle and the cannon; gives 0 no, 1 not yet, 2 it may fly in, 3 stored */
    s32 (*store)(Moby *, void *); /* 0x04 */
    void (*fire)(Moby *, void *, Moby *, f32); /* 0x08 gets the velocity, the target and its aim_height */
    s32 (*cancel)(Moby *); /* 0x0C */
    SuckRecord *(*get_record)(Moby *); /* 0x10 */
    void (*end)(Moby *); /* 0x14 the shot is over */
} SuckHooks;

#define SUCK_HOOKS(moby) ((SuckHooks *)(moby)->pclass->callbacks)

#endif /* STRUCTS_SUCK_RECORD_H */
