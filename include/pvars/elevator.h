#ifndef PVARS_ELEVATOR_H
#define PVARS_ELEVATOR_H

#include "common.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"

/* Moby.command of a lift that goes along a path (novalis_elevator_update, PathPlatformL09_Update) */
enum ElevatorCommand { ELEVATOR_AT_END = 0, ELEVATOR_AT_START = 1, ELEVATOR_MOVES = 2 };

/* Its vars. The level gives start_command, travel_time, path, hero_can_jump and the boxes. */
typedef struct ElevatorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s8 start_command; /* 0xA0 ElevatorCommand */
    u8 pad_A1[3];
    f32 progress; /* 0xA4 along the path, 0 to 1 */
    union {
        f32 f;
        s32 i;
    } step; /* 0xA8 what progress gains in a frame; zeroed as an int */
    f32 max_step; /* 0xAC */
    f32 travel_time; /* 0xB0 seconds */
    s32 path; /* 0xB4 -1 none */
    s16 hero_left; /* 0xB8 the hero was away from it, so it may go when they come back */
    s16 wait_timer; /* 0xBA */
    union {
        f32 f;
        s32 i;
    } rise; /* 0xBC how far up it went in the last frame */
    s32 start_volume; /* 0xC0 it works when the hero was in this box, -1 always */
    s32 sound; /* 0xC4 the voice that plays it, -1 none */
    s32 hero_can_jump; /* 0xC8 0: the hero stands still on it while it moves */
    s32 show_volume; /* 0xCC of the lift of Novalis: it is not there until the hero is in this box, -1 always there */
} ElevatorVars;

#endif /* PVARS_ELEVATOR_H */
