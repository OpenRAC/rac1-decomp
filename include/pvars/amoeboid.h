#ifndef PVARS_AMOEBOID_H
#define PVARS_AMOEBOID_H

#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"

enum AmoeboidState {
    AMOEBOID_STARTS = 0,
    AMOEBOID_STANDS = 1, /* decides what to do */
    AMOEBOID_WANDERS = 2, /* near its home */
    AMOEBOID_NOTICES = 3,
    AMOEBOID_CHASES = 4,
    AMOEBOID_GOES_HOME = 5,
    AMOEBOID_JUMPS_AT_TARGET = 6,
    AMOEBOID_RESTS_AFTER_JUMP = 7,
    AMOEBOID_THROWN = 8,
    AMOEBOID_LANDS = 9,
    AMOEBOID_10 = 10, /* nothing starts these two; hits do not count in them */
    AMOEBOID_11 = 11,
    AMOEBOID_SPARE = 12, /* not there yet: a larger one that is hit turns into two of these */
    AMOEBOID_WAITS_FOR_HERO = 13,
    AMOEBOID_IN_SUCK_CANNON = 14,
    AMOEBOID_ANSWERS_TAUNT = 15, /* walks straight to the target */
    AMOEBOID_STOPS_AT_EDGE = 16 /* of its path, until the taunt is over */
};

/* An amoeboid. It comes in three sizes; a hit turns a large one into two medium ones, and one of those into two small
   ones. Those that start in a pool (pool_tile) are gone at the first hit. */
typedef struct AmoeboidVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    Knockback knock; /* 0x60 */
    SuckRecord suck; /* 0xC0 */
    MobyWalk walk; /* 0x170 */
    TargetLock lock; /* 0x1C0 */
    Vec4 home; /* 0x210 */
    f32 turn_velocity; /* 0x220 */
    f32 sight; /* 0x224 how far it sees */
    f32 sight_now; /* 0x228 more after a Taunter called it */
    s32 taunt_timer; /* 0x22C */
    s32 starts_awake; /* 0x230 */
    f32 wander_angle; /* 0x234 it goes a bit beside its way */
    u8 pad_238[4];
    f32 speed; /* 0x23C per second */
    s32 edge_path; /* 0x240 it does not cross this one */
    s32 walk_path; /* 0x244 the points it goes along when the edge is between it and its target */
    s32 prey_group; /* 0x248 group of Extermibots that it hunts, below 0 none */
    s32 target_path; /* 0x24C it only sees what is inside of this one */
    f32 size; /* 0x250 1 the large one */
    f32 glow_angle; /* 0x254 */
    s32 pool_tile; /* 0x258 it bursts below the water of this one, 0 none */
    s32 wake_volume; /* 0x25C it waits until the hero is in this box. -1 and not starts_awake: a spare one, which
                        comes as the half of a larger one */
    s32 gate_moby; /* 0x260 it sees nothing until this one has a command, 0 none */
    u8 pad_264[12];
    Manip scale; /* 0x270 */
} AmoeboidVars;

#endif /* PVARS_AMOEBOID_H */
