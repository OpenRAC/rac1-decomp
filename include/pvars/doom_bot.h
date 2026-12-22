#ifndef PVARS_DOOM_BOT_H
#define PVARS_DOOM_BOT_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.state of a Doom Bot, the small robots of the Glove of Doom */
enum DoomBotState {
    DOOM_BOT_STARTS = 0,
    DOOM_BOT_WAITS = 1, /* for its animation */
    DOOM_BOT_STANDS = 2,
    DOOM_BOT_STATE_3 = 3, /* as STANDS; nothing sets it */
    DOOM_BOT_RUNS = 4, /* after its target */
    DOOM_BOT_WALKS = 5,
    DOOM_BOT_TURNS = 6, /* before a hop */
    DOOM_BOT_HOPS = 7,
    DOOM_BOT_FLUNG = 8, /* bumped into something */
    DOOM_BOT_STATE_9 = 9, /* as WAITS; nothing sets this one and the next */
    DOOM_BOT_STATE_10 = 10,
    DOOM_BOT_EXPLODES = 11,
    DOOM_BOT_NOTICES = 12, /* found a target; then it runs. It never gets here: the test for it cannot be true */
    DOOM_BOT_OFF = 13, /* does nothing as long as its owner is there */
    DOOM_BOT_FALLS = 14, /* out of the ball of the glove */
    DOOM_BOT_STATE_15 = 15 /* starts again; nothing sets it */
};

/* Doom Bot. Parts of it go to Hero.bot_walk and Hero.bot_hop and back, for the functions that move it. */
typedef struct DoomBotVars {
    Vec4 goal; /* 0x00 where it wants to go */
    Vec4 velocity; /* 0x10 per frame */
    Vec4 last_pos; /* 0x20 */
    s32 trouble; /* 0x30 goes up by 500 when it gets stuck and down by 1 per frame; at 4000 it explodes */
    s32 age; /* 0x34 frames; it explodes after a minute */
    Moby *target; /* 0x38 */
    Moby *last_target; /* 0x3C one that it could not get to */
    f32 speed; /* 0x40 */
    f32 turn_velocity; /* 0x44 */
    f32 fall_speed; /* 0x48 */
    s32 walk_timer; /* 0x4C */
    f32 hop_rise_speed; /* 0x50 */
    f32 hop_speed; /* 0x54 */
    f32 hop_yaw; /* 0x58 */
    f32 max_speed; /* 0x5C */
    Moby *owner; /* 0x60 */
    f32 yaw; /* 0x64 the way it walks */
    u8 hop_state; /* 0x68 */
} DoomBotVars;

#endif /* PVARS_DOOM_BOT_H */
