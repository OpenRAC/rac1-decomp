#ifndef PVARS_FLEET_H
#define PVARS_FLEET_H

#include "structs/color_fade.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/moby.h"
#include "structs/moby_ride.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"

/* Variables of the objects of Drek's Fleet (level 17) that more than one file reads. */

/* RobotDogVars.sight */
enum RobotDogSight {
    DOG_SEES_NOTHING = 0,
    DOG_COULD_SEE = 1, /* no wall between them, but it looks another way */
    DOG_SEES_HERO = 2
};

/* Moby.state of a robot dog */
enum RobotDogState {
    DOG_STARTS = 0,
    DOG_IDLE = 1,
    DOG_NOTICES = 2,
    DOG_CALMS_DOWN = 3,
    DOG_FALLS = 4, /* nothing found that sets it */
    DOG_WATCHES = 5, /* turns with the hero */
    DOG_GREETS = 6, /* the hero wore the Hologuise when it started */
    DOG_THREATENS = 7,
    DOG_GETS_READY = 8,
    DOG_RUNS = 9, /* to its target */
    DOG_BITES = 10,
    DOG_GOES_HOME = 11,
    DOG_IN_CANNON = 12, /* the Suck Cannon has it */
    DOG_STATE_13 = 13, /* nothing sets this one or the next */
    DOG_STATE_14 = 14,
    DOG_THROWN = 15 /* a hit: it flies away and explodes */
};

/* Its animations */
enum RobotDogAnim {
    DOG_ANIM_IDLE = 0,
    DOG_ANIM_NOTICE = 1,
    DOG_ANIM_LOOKS = 2, /* when it sees the hero; the code gives DOG_SEES_HERO, the same number */
    DOG_ANIM_STAND = 3,
    DOG_ANIM_TURN_RIGHT = 4,
    DOG_ANIM_TURN_LEFT = 5,
    DOG_ANIM_GREET = 7,
    DOG_ANIM_THREATEN = 8,
    DOG_ANIM_RUN = 9,
    DOG_ANIM_BITE = 10
};

/* Variables of a robot dog (MOBY_CLASS_ROBOT_DOG_1382). The level gives the path and the boxes. */
typedef struct RobotDogVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    SuckRecord suck; /* 0x060 */
    ColorFade fade; /* 0x110 of a hit */
    Knockback knockback; /* 0x120 */
    TargetLock target; /* 0x180 */
    s32 area; /* 0x1D0 number of the path round the place that it guards */
    f32 taunted_timer; /* 0x1D4 it attacks while this runs */
    f32 speed; /* 0x1D8 */
    f32 turn_velocity; /* 0x1DC */
    s16 calm_timer; /* 0x1E0 at 0 it would calm down. BUG: only set, it never counts down */
    s16 watch_timer; /* 0x1E2 how long it watches a hero in the Hologuise */
    u8 sight; /* 0x1E4 DOG_* */
    u8 pad_1E5[3]; /* 0x1E5 */
    s32 unk_1E8; /* 0x1E8 number of a path, `area` if the level gives none; not used */
    f32 run_speed; /* 0x1EC */
    Vec4 home; /* 0x1F0 */
    Vec4A glow_pos[3]; /* 0x200 of its three lights */
    JointTurn head; /* 0x230 */
    s32 room; /* 0x2B0 cuboids: it is only there while the camera is in one of these two; -1 none */
    s32 other_room; /* 0x2B4 */
    s32 hide_room; /* 0x2B8 the same the other way round, if there is no `room`. BUG: this one is not tested */
    s32 other_hide_room; /* 0x2BC */
} RobotDogVars;
typedef char robot_dog_vars_size[(sizeof(RobotDogVars) == 0x2C0) ? 1 : -1];

/* How fast each of the two layers slides, along both sides of the picture */
typedef struct LayerSpeed {
    f32 v[2];
} LayerSpeed;

#endif /* PVARS_FLEET_H */
