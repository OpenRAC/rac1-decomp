#ifndef STRUCTS_MANIPULATOR_H
#define STRUCTS_MANIPULATOR_H

#include "common.h"
#include "structs/vector.h"

/* Turns, stretches or moves one joint of a moby after its animation (eval_marked_moby_joints does it).
   AttachManipulator puts it into the list at Moby.manips. */
typedef struct Manip {
    u8 joint; /* 0x00 */
    u8 attached; /* 0x01 */
    u8 unk_02; /* 0x02 only set to 1, by the flying car of Oltanis */
    u8 absolute; /* 0x03 0: on top of the pose of the animation; else instead of it, as far as blend says */
    s32 matrix; /* 0x04 where the joint is in the scratchpad: first its pose (turn, scale, place), then its matrix */
    struct Manip *next; /* 0x08 */
    f32 blend; /* 0x0C only with absolute: 0 is the pose of the animation, 1 all of this one */
    Vec4 quat; /* 0x10 */
    Vec4 scale; /* 0x20 */
    Vec4 translation; /* 0x30 */
} Manip;
typedef char manip_size[(sizeof(Manip) == 0x40) ? 1 : -1];

#endif /* STRUCTS_MANIPULATOR_H */
