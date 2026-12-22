#ifndef STRUCTS_JOINT_TURN_H
#define STRUCTS_JOINT_TURN_H

#include "structs/hero.h"

/* Turns a joint of a moby softly to a goal, the angles at 0x60 (update_joint_turn, set_joint_turn_cheat_scale). The
   goal is for one frame. */
typedef struct JointTurn {
    Manip manipulator; /* 0x00 */
    f32 rot[4]; /* 0x40 now */
    f32 velocity[4]; /* 0x50 */
    f32 roll; /* 0x60 the goal: around x */
    f32 pitch; /* 0x64 around y */
    f32 yaw; /* 0x68 around z */
    f32 pad_6C;
    f32 scale; /* 0x70 */
    s32 pad_74;
    struct Moby *moby; /* 0x78 */
    s32 pad_7C;
} JointTurn;

#endif /* STRUCTS_JOINT_TURN_H */
