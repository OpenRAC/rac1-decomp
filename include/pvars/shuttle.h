#ifndef PVARS_SHUTTLE_H
#define PVARS_SHUTTLE_H

#include "common.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"

/* Moby.state of the shuttle of Gaspar (MOBY_CLASS_SHUTTLE_1766) */
enum ShuttleState {
    SHUTTLE_SETS_UP = 0,
    SHUTTLE_WAITS = 1, /* for the hero to step on, or to come to the other end */
    SHUTTLE_ARRIVED = 2, /* until the hero has left it */
    SHUTTLE_FLIES = 3
};

#define SHUTTLE_FORWARD 1 /* ShuttleVars.direction: to the last point of the path */
#define SHUTTLE_BACK (-1)

/* Its vars. The level gives flies, path and the cuboids. */
typedef struct ShuttleVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    Manip rotor; /* 0x60 turns joint 0 by spin */
    s32 flies; /* 0xA0 0: it only stands there */
    s32 pad_A4; /* 0xA4 */
    f32 speed; /* 0xA8 per frame */
    s32 path; /* 0xAC number in gaspar_paths */
    s32 start_cuboid; /* 0xB0 around the first point of the path, -1 none: calls it when it is at the other end */
    s32 end_cuboid; /* 0xB4 around the last point */
    s16 direction; /* 0xB8 SHUTTLE_FORWARD or SHUTTLE_BACK */
    s16 point; /* 0xBA of the path, that it flies to */
    f32 yaw_offset; /* 0xBC from the way it flies to where it looks: 180 degrees while it flies backward */
    f32 spin; /* 0xC0 */
    s32 voice; /* 0xC4 of its engine, -1 none */
    s32 was_used; /* 0xC8 the hero has stepped on it once */
    f32 sway; /* 0xCC 0 to 1: how much it bobs. It grows at rest and shrinks in flight, where it slows the turns */
    f32 tilt_phase; /* 0xD0 angles of the bobbing: both for the tilt */
    f32 tilt_direction; /* 0xD4 */
    f32 bob_phase; /* 0xD8 */
    f32 bob_height; /* 0xDC what is in pos.z from the bobbing */
} ShuttleVars;
typedef char shuttle_vars_size[(sizeof(ShuttleVars) == 0xE0) ? 1 : -1];

#endif /* PVARS_SHUTTLE_H */
