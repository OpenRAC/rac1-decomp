#ifndef PVARS_HOVERBOARD_H
#define PVARS_HOVERBOARD_H

#include "common.h"
#include "structs/moby.h"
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

/* Moby.state of the hoverboard */
enum HoverboardState {
    HOVERBOARD_WAITS = 0, /* for the hero to come near */
    HOVERBOARD_RIDDEN = 1,
    HOVERBOARD_STATE_2 = 2 /* the board of another racer, who moves it (spawn_racer_hoverboard) */
};

/* Moby.command of the hoverboard. The hero's movement sets it each frame; the board takes it back to 0. */
enum HoverboardCommand {
    HOVERBOARD_GLIDES = 0,
    HOVERBOARD_BOOSTS = 1, /* a bigger exhaust */
    HOVERBOARD_CRASHED = 2 /* or fell into water: no exhaust */
};

/* Moby.command of the moby that gives the prize of a race (HoverboardVars.prize_giver): the race girl of Rilgar and the
   CEO of Kalebo III */
enum RaceCommand {
    RACE_WON = 1, /* and no prize yet (update_hero_hoverboard_race_progress) */
    RACE_ENDED = 2, /* nothing found sends it */
    RACE_AGAIN = 3 /* chosen in the box after a race (freeze.c) */
};

/* Variables of the rings and the boost pads. Their Moby.command counts down the frames until they work again for the
   hero; the other racers have their own timer. */
typedef struct HoverboardBoostVars {
    s32 frames; /* 0x00 how long it boosts */
} HoverboardBoostVars;

/* Moby.state of a ring */
enum HoverboardRingState { HOVERBOARD_RING_STARTS = 0, HOVERBOARD_RING_GLITTERS = 1 };

/* Variables of another racer (SkidMcMarxUpdate), as far as the rings and the pads use them. */
typedef struct HoverboardRacerBoost {
    u8 pad_000[512];
    Vec4 pos; /* 0x200 of its board */
    u8 pad_210[74];
    s16 boost_timer; /* 0x25A it is faster while this runs */
    u8 pad_25C[8];
    s32 boost_cooldown; /* 0x264 frames until a ring or a pad works again for it */
} HoverboardRacerBoost;

/* Variables of the rocket that the hero fires in a race (class ROCKET_1475, race_rocket_update). */
typedef struct RaceRocketVars {
    Moby *owner; /* 0x00 the launcher; it cannot hit this moby */
    s16 life; /* 0x04 frames left */
    s16 age; /* 0x06 it steers to the target only after some frames */
    Moby *target; /* 0x08 the racer it follows, 0 none */
    u8 pad_0C[4];
    f32 speed; /* 0x10 per frame */
    f32 yaw_velocity; /* 0x14 */
    f32 pitch_velocity; /* 0x18 */
} RaceRocketVars;

#endif /* PVARS_HOVERBOARD_H */
