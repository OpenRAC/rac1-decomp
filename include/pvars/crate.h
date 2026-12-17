#ifndef PVARS_CRATE_H
#define PVARS_CRATE_H

#include "structs/moby.h"
#include "structs/target_info.h"
#include "structs/vector.h"

/* Moby.state of a crate. */
enum CrateState {
    CRATE_STARTS = 0,
    CRATE_WHOLE = 1,
    CRATE_DENTED = 2, /* a metal crate took a hit: for a moment it takes no other */
    CRATE_BROKEN = 3,
    CRATE_HIDDEN = 4, /* for Moby.command frames */
    CRATE_TICKS = 5, /* an Oom-oom box, about to go off */
    CRATE_WAITS = 6 /* comes back later, where nobody looks */
};

/* CrateVars.flags */
#define CRATE_ON_GROUND 1 /* it was not put on the ground at the start (assumed) */
#define CRATE_FROZEN 2
#define CRATE_FALLS 4 /* or is pushed */
#define CRATE_SETTLED 0x10

/* The MobyTargetInfo of a crate, which has only the first part. */
typedef struct CrateInfo {
    u8 pad00[30];
    u16 flags; /* 0x1E MOBY_INFO_* */
} CrateInfo;

/* Crate: falls, stacks on other crates and rides on moving platforms */
typedef struct CrateVars {
    u8 pad00[32]; /* 0x00 pointers to the blocks, as in MobyBlocks */
    CrateInfo info; /* 0x20 */
    Vec4A motion; /* 0x40 per frame; w is the speed up and down */
    u8 pad50[16];
    u8 matrix[64]; /* 0x60 */
    Moby *above; /* 0xA0 the crate on top of this one */
    Moby *below; /* 0xA4 the crate that it stands on */
    s32 unkA8; /* 0xA8 */
    s32 flags; /* 0xAC CRATE_* */
    f32 height; /* 0xB0 */
    s32 last_frame; /* 0xB4 level_frame_counter when it last moved */
    u64 light; /* 0xB8 its colour before it began to blink */
    s32 bolt_count; /* 0xC0 */
    s16 unkC4; /* 0xC4 */
    s16 ammo_item; /* 0xC6 ammo crate: what is in it; 100 not known yet (assumed) */
    u8 comes_back; /* 0xC8 */
    u8 wait_frames; /* 0xC9 until it may come back */
    u8 blast_frames; /* 0xCA Oom-oom box: how long the blast is going on */
    u8 unkCB; /* 0xCB */
    u8 padCC[4];
    Vec4A attach_pos; /* 0xD0 */
    Vec4A attach_rot; /* 0xE0 */
    Moby *attach_moby; /* 0xF0 the moby that carries it */
    f32 attach_lift; /* 0xF4 */
    u8 padF8[4];
    s32 update_frame; /* 0xFC level_frame_counter of the last update */
} CrateVars;

#endif /* PVARS_CRATE_H */
