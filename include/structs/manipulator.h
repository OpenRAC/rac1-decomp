#ifndef STRUCTS_MANIPULATOR_H
#define STRUCTS_MANIPULATOR_H

#include "common.h"
#include "structs/vector.h"

/* Turns, stretches or moves one joint of a moby, on top of its animation. AttachManipulator puts it into the list at
   Moby.manips. */
typedef struct Manip {
    u8 joint; /* 0x00 */
    u8 attached; /* 0x01 */
    u8 unk02;
    u8 absolute; /* 0x03 */
    s32 matrix; /* 0x04 where the matrix of the joint is in the scratchpad */
    struct Manip *next; /* 0x08 */
    f32 blend; /* 0x0C */
    Vec4 quat; /* 0x10 */
    Vec4 scale; /* 0x20 */
    Vec4 translation; /* 0x30 */
} Manip;
typedef char manip_size[(sizeof(Manip) == 0x40) ? 1 : -1];

#endif /* STRUCTS_MANIPULATOR_H */
