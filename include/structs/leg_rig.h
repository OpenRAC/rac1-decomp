#ifndef STRUCTS_LEG_RIG_H
#define STRUCTS_LEG_RIG_H

#include "structs/manipulator.h"
#include "structs/vector.h"

/* The walk of a two-legged robot: its feet stay where they are on the ground, and the body goes with them. The leg rig
   chooses the animation too (walker_update_gait). The woodcut bot of Eudora walks with it. The Big Axebot has one that
   it never sets up. The functions are in src/overlays/l04_eudora/walker_rig_gait.c and
   src/overlays/shared/draw_buffers_and_walker_gait.c. */

/* Bits of LegRig.contact, and what walker_gait_mask and get_leg_rig_contact return: which of the six points stand
   still. */
enum LegRigContact {
    LEG_RIG_HEEL_0 = 0x1,
    LEG_RIG_TOE_0 = 0x2,
    LEG_RIG_HEEL_1 = 0x4,
    LEG_RIG_TOE_1 = 0x8,
    LEG_RIG_FEET = 0xF,
    LEG_RIG_BODY = 0x30 /* no foot is on the ground: the two body points carry it */
};

/* LegRig.gait: what walker_update_gait does now. */
enum LegRigGait {
    GAIT_STANDS = 0,
    GAIT_WALKS = 1,
    GAIT_STEPS_UP_1 = 2, /* the first step up. The number: the leg that comes down before it */
    GAIT_STEPS_UP_0 = 3,
    GAIT_CLIMBS = 4, /* one step up after the other */
    GAIT_ENDS_CLIMB_1 = 5,
    GAIT_ENDS_CLIMB_0 = 6,
    GAIT_STEPS_DOWN_1 = 7,
    GAIT_STEPS_DOWN_0 = 8,
    GAIT_DESCENDS = 9,
    GAIT_ENDS_DESCENT_1 = 10,
    GAIT_ENDS_DESCENT_0 = 11,
    GAIT_STOPS = 12,
    GAIT_RUNS = 13,
    GAIT_JUMPS_1 = 14,
    GAIT_JUMPS_0 = 15,
    GAIT_FLIES = 16,
    GAIT_LANDS_1 = 17,
    GAIT_LANDS_0 = 18,
    GAIT_LANDED_1 = 19, /* and runs on */
    GAIT_LANDED_0 = 20
};

/* Index in LegRig.anims. The number: the leg that starts it */
enum LegRigAnimIndex {
    LEG_RIG_WALK = 0,
    LEG_RIG_STEP_UP_1 = 1,
    LEG_RIG_STEP_UP_0 = 2,
    LEG_RIG_CLIMB = 3,
    LEG_RIG_STEP_DOWN_1 = 4,
    LEG_RIG_STEP_DOWN_0 = 5,
    LEG_RIG_DESCEND = 6,
    LEG_RIG_RUN = 7,
    LEG_RIG_ANIM_8 = 8, /* walker_update_gait does not play it */
    LEG_RIG_JUMP_1 = 9,
    LEG_RIG_LAND_1 = 10,
    LEG_RIG_JUMP_0 = 11,
    LEG_RIG_LAND_0 = 12,
    LEG_RIG_ANIMS = 13
};

/* LegRig.flags */
enum LegRigFlags {
    LEG_RIG_WANTS_JUMP = 0x1, /* it jumps at the next step */
    LEG_RIG_JUMPS = 0x2,
    LEG_RIG_IN_AIR = 0x4,
    LEG_RIG_GOES_DOWN = 0x8 /* down a step: it does not fall */
};

/* When the heels or the toes of the two legs are on the ground in an animation. All are frames. */
typedef struct LegRigPhase {
    f32 span[2]; /* 0x00 how many frames, of each leg; initialize_leg_rig works it out */
    f32 from[2]; /* 0x08 */
    f32 to[2]; /* 0x10 before `from`: it goes on over the end of the animation */
} LegRigPhase;

/* A walking animation. It is part of the data of the animation in the class (AnimSeq 0x14). */
typedef struct LegRigAnim {
    s32 id; /* 0x00 which animation */
    f32 stride; /* 0x04 how far it walks in one round, in metres */
    f32 speed; /* 0x08 the walking speed that goes with it, per frame; initialize_leg_rig works these three out */
    f32 start; /* 0x0C first frame */
    f32 length; /* 0x10 frames */
    s32 first_frame; /* 0x14 where it begins from standing */
    f32 body_free[2]; /* 0x18 for a frame from here on that body point does not carry it */
    LegRigPhase toe; /* 0x20 */
    LegRigPhase heel; /* 0x38 */
} LegRigAnim;
typedef char leg_rig_anim_size[(sizeof(LegRigAnim) == 0x50) ? 1 : -1];

/* One leg. `upper` and `lower` turn two joints of it so that the foot does not turn with the body. */
typedef struct LegRigLeg {
    u8 heel_joint; /* 0x00 */
    u8 toe_joint; /* 0x01 */
    u8 lower_joint; /* 0x02 */
    u8 upper_joint; /* 0x03 */
    u8 pad_4[4];
    f32 yaw; /* 0x08 where the foot points */
    f32 lower_turn; /* 0x0C */
    f32 lower_turn_velocity; /* 0x10 */
    f32 upper_turn; /* 0x14 */
    f32 upper_turn_velocity; /* 0x18 */
    f32 turn_min; /* 0x1C for both turns */
    f32 turn_max; /* 0x20 */
    u8 pad_24[12];
    Manip lower; /* 0x30 */
    Manip upper; /* 0x70 */
} LegRigLeg;

typedef struct LegRig {
    Vec4 points[6]; /* 0x00 where these joints are: heel and toe of leg 0, of leg 1, two of the body */
    Vec4 jump_target; /* 0x60 w is the way there */
    LegRigAnim *anims[LEG_RIG_ANIMS]; /* 0x70 */
    u8 pad_A4[12];
    u8 stand_anim; /* 0xB0 */
    u8 unk_B1; /* 0xB1 only written, 0 */
    u8 unk_B2; /* 0xB2 only written, 255 */
    u8 fly_anim; /* 0xB3 in the air of a jump */
    u8 body_joints[2]; /* 0xB4 */
    u8 contact; /* 0xB6 LegRigContact */
    u8 gait; /* 0xB7 LegRigGait */
    f32 tilt; /* 0xB8 as steep as the ground */
    f32 tilt_velocity; /* 0xBC */
    f32 speed; /* 0xC0 per frame */
    f32 max_acceleration; /* 0xC4 */
    f32 turn_velocity; /* 0xC8 */
    f32 turn_accel; /* 0xCC as the arguments of SpringTurn */
    f32 turn_damping; /* 0xD0 */
    f32 turn_max; /* 0xD4 */
    f32 rise_speed; /* 0xD8 */
    f32 gravity; /* 0xDC */
    f32 step_height; /* 0xE0 three quarters of it up or down count as a step */
    f32 next_ground; /* 0xE4 how high the ground is where the next step goes, 0 nothing there */
    f32 collision_lift; /* 0xE8 the ball for walls is lifted by this, for steps */
    s16 walk_wait; /* 0xEC it walks when it wants to for 4 frames */
    u16 flags; /* 0xEE LegRigFlags */
    LegRigLeg legs[2]; /* 0xF0 */
} LegRig;
typedef char leg_rig_size[(sizeof(LegRig) == 0x250) ? 1 : -1];

#endif /* STRUCTS_LEG_RIG_H */
