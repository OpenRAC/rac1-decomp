#ifndef STRUCTS_WALKER_RIG_H
#define STRUCTS_WALKER_RIG_H

#include "structs/manipulator.h"
#include "structs/vector.h"

/* How the big robot of Eudora with two legs walks (walker_update_gait, walker_rig_gait.c). Each leg has two points that
   touch the ground; what touches it does not slide. */
#define WALKER_LEGS 2

/* WalkerRig.touches: what is on the ground */
#define WALKER_LEG_0 0x1
#define WALKER_LEG_0_FRONT 0x2 /* its other point (which of the two is in front is assumed) */
#define WALKER_LEG_1 0x4
#define WALKER_LEG_1_FRONT 0x8
#define WALKER_LEFT_GROUND_0 0x10 /* nothing is, and the frame is not lift_frame[0] */
#define WALKER_LEFT_GROUND_1 0x20

/* The time in an animation in which one point of each leg is on the ground. In frames; `from` can be after `to`. */
typedef struct WalkContact {
    f32 span[WALKER_LEGS]; /* 0x00: how long */
    f32 from[WALKER_LEGS]; /* 0x08 */
    f32 to[WALKER_LEGS]; /* 0x10 */
} WalkContact;

/* An animation of the walker */
typedef struct WalkAnim {
    s32 id; /* 0x00: the sequence */
    f32 stride; /* 0x04: how far it goes in one loop, two steps */
    f32 speed; /* 0x08: per frame, from that */
    f32 start; /* 0x0C: its first frame */
    f32 length; /* 0x10: in frames */
    s32 entry_frame; /* 0x14: where it starts from standing */
    f32 lift_frame[WALKER_LEGS]; /* 0x18: for one frame from here on it counts as in the air (LegRigAnim.body_free) */
    WalkContact front; /* 0x20: of the front points */
    WalkContact back; /* 0x38: of the others */
} WalkAnim;

typedef struct WalkerLeg {
    u8 joints[2]; /* 0x00: of its two points */
    u8 lower_joint; /* 0x02: for lower_manip (lower and upper: assumed) */
    u8 upper_joint; /* 0x03 */
    u8 pad04[4];
    f32 yaw; /* 0x08 */
    s32 lower_turn; /* 0x0C: a float */
    f32 lower_turn_speed; /* 0x10 */
    s32 upper_turn; /* 0x14: a float */
    f32 upper_turn_speed; /* 0x18 */
    f32 angle_min; /* 0x1C */
    f32 angle_max; /* 0x20 */
    u8 pad24[12];
    Manip lower_manip; /* 0x30 */
    Manip upper_manip; /* 0x70 */
} WalkerLeg;

/* WalkerRig.flags */
#define WALKER_SHALL_JUMP 0x1
#define WALKER_JUMPS 0x2
#define WALKER_IN_AIR 0x4
#define WALKER_STEPS_DOWN 0x8

#define WALKER_ANIMS 13

typedef struct WalkerRig {
    Vec4 points[6]; /* 0x00: where the points of the legs are, and two more */
    Vec4 jump_target; /* 0x60: w: the yaw to it */
    WalkAnim *anims[WALKER_ANIMS]; /* 0x70: WALKER_ANIM_* */
    u8 padA4[12];
    u8 stand_seq; /* 0xB0 */
    u8 unk_B1; /* 0xB1: not used here; LegRig (structs/leg_rig.h) has 0 and 255 in these two */
    u8 unk_B2; /* 0xB2 */
    u8 air_seq; /* 0xB3: for a long jump, between take-off and landing */
    u8 body_joints[2]; /* 0xB4: of points 4 and 5 */
    u8 touches; /* 0xB6 */
    u8 gait; /* 0xB7: WALKER_* */
    f32 tilt; /* 0xB8: of the ground */
    f32 tilt_speed; /* 0xBC */
    f32 speed; /* 0xC0: per frame */
    f32 max_acceleration; /* 0xC4 */
    f32 turn_velocity; /* 0xC8 */
    f32 turn_accel; /* 0xCC */
    f32 turn_damping; /* 0xD0 */
    f32 turn_max; /* 0xD4 */
    f32 rise_speed; /* 0xD8 */
    f32 gravity; /* 0xDC */
    f32 step_height; /* 0xE0: three quarters of it up or down count as a step */
    f32 ground_ahead; /* 0xE4: the height of the ground where the next foot goes */
    f32 lift; /* 0xE8: the ball that keeps it out of walls is so much higher, for steps */
    s16 walk_frames; /* 0xEC: how many frames it was told to walk while it still stands */
    u16 flags; /* 0xEE */
    WalkerLeg legs[WALKER_LEGS]; /* 0xF0 */
} WalkerRig;
typedef char walker_rig_size[(sizeof(WalkerRig) == 592) ? 1 : -1];

/* WalkerRig.anims. `0` and `1`: the leg that starts it */
enum WalkerAnim {
    WALKER_ANIM_WALK = 0,
    WALKER_ANIM_STEP_UP_1 = 1,
    WALKER_ANIM_STEP_UP_0 = 2,
    WALKER_ANIM_STAIRS_UP = 3,
    WALKER_ANIM_STEP_DOWN_1 = 4,
    WALKER_ANIM_STEP_DOWN_0 = 5,
    WALKER_ANIM_STAIRS_DOWN = 6,
    WALKER_ANIM_RUN = 7,
    WALKER_ANIM_JUMP_1 = 9,
    WALKER_ANIM_LAND_1 = 10,
    WALKER_ANIM_JUMP_0 = 11,
    WALKER_ANIM_LAND_0 = 12
};

/* WalkerRig.gait */
enum WalkerGait {
    WALKER_STANDS = 0,
    WALKER_WALKS = 1,
    WALKER_STEP_UP_1 = 2, /* the first step up, or the only one */
    WALKER_STEP_UP_0 = 3,
    WALKER_STAIRS_UP = 4,
    WALKER_LAST_UP_1 = 5, /* it goes on on flat ground */
    WALKER_LAST_UP_0 = 6,
    WALKER_STEP_DOWN_1 = 7,
    WALKER_STEP_DOWN_0 = 8,
    WALKER_STAIRS_DOWN = 9,
    WALKER_LAST_DOWN_1 = 10,
    WALKER_LAST_DOWN_0 = 11,
    WALKER_STOPS = 12,
    WALKER_RUNS = 13,
    WALKER_JUMPS_OFF_1 = 14,
    WALKER_JUMPS_OFF_0 = 15,
    WALKER_FLIES = 16,
    WALKER_LANDS_1 = 17,
    WALKER_LANDS_0 = 18,
    WALKER_LANDED_1 = 19, /* waits until the next foot comes down, and runs on */
    WALKER_LANDED_0 = 20
};

#endif /* STRUCTS_WALKER_RIG_H */
