#ifndef PVARS_ELECTRIC_BEAM_H
#define PVARS_ELECTRIC_BEAM_H

#include "common.h"
#include "structs/vector.h"

#define BEAM_POINTS 32
#define BEAM_BRANCHES 4
#define BEAM_BRANCH_POINTS 4

/* The electric beam of Oltanis, Quartu and the fleet. It is a line of points through a cuboid of the level, with four
   short branches. */
typedef struct ElectricBeamVars {
    s32 cuboid; /* 0x00 */
    s16 on_ticks; /* 0x04: at 60 a second, as the next two */
    s16 off_ticks; /* 0x06: 0: it is never off */
    s16 trace_up; /* 0x08: 1: end[0] is not worked out yet */
    s16 trace_down; /* 0x0A: end[1] */
    s32 first_off_ticks; /* 0x0C: before it starts */
    s16 timer; /* 0x10: until it goes on or off */
    s16 pulse; /* 0x12 frames left of this pulse */
    s32 color; /* 0x14 */
    u8 branch_at[4]; /* 0x18 the point where each branch starts */
    f32 damage_radius; /* 0x1C: 0: it does not hurt */
    Vec4 point[BEAM_POINTS]; /* 0x020 */
    Vec4 velocity[BEAM_POINTS]; /* 0x220 of the points, per frame */
    Vec4 branch[BEAM_BRANCH_POINTS][BEAM_BRANCHES]; /* 0x420 */
    Vec4 branch_velocity[BEAM_BRANCH_POINTS][BEAM_BRANCHES]; /* 0x520 */
    s32 full_pulse; /* 0x620 */
    f32 radius; /* 0x624 of all of it, to see if it is on the screen */
    u8 pad_628[8];
    Vec4 end[2]; /* 0x630: where it hits a wall */
} ElectricBeamVars;

#endif /* PVARS_ELECTRIC_BEAM_H */
