#ifndef PVARS_ELECTRIC_BEAM_H
#define PVARS_ELECTRIC_BEAM_H

#include "common.h"
#include "structs/vector.h"

#define BEAM_POINTS 32
#define BEAM_BRANCHES 4
#define BEAM_BRANCH_POINTS 4

/* The electric beam of Oltanis. It is a line of points through a cuboid of the level, with four short branches. */
typedef struct ElectricBeamVars {
    s32 cuboid; /* 0x00 */
    u8 pad_4[14];
    s16 pulse; /* 0x12 frames left of this pulse */
    s32 color; /* 0x14 */
    u8 branch_at[4]; /* 0x18 the point where each branch starts */
    u8 pad_1C[4];
    Vec4 point[BEAM_POINTS]; /* 0x020 */
    Vec4 velocity[BEAM_POINTS]; /* 0x220 of the points, per frame */
    Vec4 branch[BEAM_BRANCH_POINTS][BEAM_BRANCHES]; /* 0x420 */
    Vec4 branch_velocity[BEAM_BRANCH_POINTS][BEAM_BRANCHES]; /* 0x520 */
    s32 full_pulse; /* 0x620 */
    f32 radius; /* 0x624 of all of it, to see if it is on the screen */
} ElectricBeamVars;

#endif /* PVARS_ELECTRIC_BEAM_H */
