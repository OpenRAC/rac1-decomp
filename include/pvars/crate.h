#ifndef PVARS_CRATE_H
#define PVARS_CRATE_H

#include "structs/moby.h"
#include "structs/moby_ride.h"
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
#define CRATE_PLACED 1 /* settle_crate_on_ground put it on the ground or on the crate below it */
#define CRATE_FROZEN 2 /* it does not fall; nothing sets it */
#define CRATE_FALLS 4 /* look for the ground below it in the next frame */
#define CRATE_RIDES 8 /* it stands on a moby that may move, so it looks every frame */
#define CRATE_SETTLED 0x10 /* only written */

/* ammo_item when it does not matter which weapon the ammo is for */
#define CRATE_ANY_AMMO 100

/* The MobyTargetInfo of a crate, which has only the first part. */
typedef struct CrateInfo {
    u8 pad00[30];
    u16 flags; /* 0x1E MOBY_INFO_* */
} CrateInfo;

/* CrateVars.ammo_kind (crate_drop_bolts) */
enum CrateAmmoKind {
    CRATE_AMMO_CHOSEN = 0, /* for a weapon that is short of it (ChooseDropItem) */
    CRATE_AMMO_BOMB_GLOVE = 1,
    CRATE_AMMO_PYROCITOR = 2,
    CRATE_AMMO_BLASTER = 3,
    CRATE_AMMO_GLOVE_OF_DOOM = 4,
    CRATE_AMMO_MINE_GLOVE = 5,
    CRATE_AMMO_DEVASTATOR = 6,
    CRATE_AMMO_DRONE_DEVICE = 7,
    CRATE_AMMO_VISIBOMB = 8,
    CRATE_AMMO_DECOY_GLOVE = 9,
    CRATE_AMMO_TESLA_CLAW = 10,
    CRATE_AMMO_RYNO = 11
};

/* Crate: falls, stacks on other crates and rides on moving platforms */
typedef struct CrateVars {
    u8 pad00[32]; /* 0x00 pointers to the blocks, as in MobyBlocks */
    CrateInfo info; /* 0x20 */
    Vec4A motion; /* 0x40 per frame; w is the fall speed of one that a moby carries, z that of the others */
    u8 pad50[16];
    MobyRide ride; /* 0x60 for what stands on it */
    Moby *above; /* 0xA0 the crate on top of this one */
    Moby *below; /* 0xA4 the crate that it stands on */
    s32 unk_A8; /* 0xA8 only set to 0 */
    s32 flags; /* 0xAC CRATE_* */
    f32 height; /* 0xB0 always 1 */
    s32 last_frame; /* 0xB4 level_frame_counter when it last moved */
    u64 light; /* 0xB8 its colour before it began to blink */
    s32 path; /* 0xC0 what it drops stays inside of this path of the level, -1 none */
    s16 start_pose_key; /* 0xC4 low half of Moby.pose_key at the start; goes to its ammo, which does not read it */
    s16 ammo_item; /* 0xC6 not 0: it drops ammo or a nanotech ball, not bolts; always CRATE_ANY_AMMO */
    u8 comes_back; /* 0xC8 after it broke */
    u8 wait_frames; /* 0xC9 until it may come back */
    u8 blast_frames; /* 0xCA Oom-oom box: how long the blast is going on */
    u8 ammo_kind; /* 0xCB enum CrateAmmoKind: which weapon its ammo is for */
    s32 unk_CC; /* 0xCC the whole stack has the same; only written */
    Vec4A attach_pos; /* 0xD0 in the moby that carries it */
    Vec4A attach_rot; /* 0xE0 */
    Moby *attach_moby; /* 0xF0 that moby, 0 none */
    f32 attach_lift; /* 0xF4 how far above attach_pos it is: 1 for each crate below it, more while it falls */
    s32 needs_deaths; /* 0xF8 nanotech crate: it is there when the hero died this often in its mission */
    s32 update_frame; /* 0xFC level_frame_counter of the last update */
} CrateVars;

#endif /* PVARS_CRATE_H */
