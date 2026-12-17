#ifndef PVARS_HOVERBOARD_H
#define PVARS_HOVERBOARD_H

#include "common.h"
#include "structs/vector.h"

/* Variables of the hoverboard that the hero rides. The level gives the ones from 0x20 on, -1 for none. */
typedef struct HoverboardVars {
    Vec4 last_pos;       /* 0x00 the moby's position last frame */
    Vec4 home_pos;       /* 0x10 where the board returns when it is released */
    s32 race_path;       /* 0x20 path that counts the laps */
    s32 respawn_path;    /* 0x24 path with the points to come back at after a crash */
    s32 prize_giver;     /* 0x28 moby that gives the prize at the end of the race */
    s32 racers[5];       /* 0x2C mobys of the other racers */
    s32 racer_count;     /* 0x40 */
    s32 ring_group;      /* 0x44 group of mobys with the rings */
    s32 boost_pad_group; /* 0x48 */
    s32 rocket_group;    /* 0x4C rockets to pick up */
    s32 keep_place;      /* 0x50 nonzero keeps it from returning home */
} HoverboardVars;

/* Variables of the rings and the boost pads. */
typedef struct HoverboardBoostVars {
    s32 frames; /* 0x00 how long it boosts */
} HoverboardBoostVars;

#endif /* PVARS_HOVERBOARD_H */
