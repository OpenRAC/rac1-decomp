#ifndef STRUCTS_SPACE_FLIGHT_H
#define STRUCTS_SPACE_FLIGHT_H

#include "common.h"
#include "structs/moby.h"
#include "structs/vector.h"

/* SpaceFlight.stage */
enum SpaceFlightStage {
    SPACE_FLIGHT_BOARDS = 0, /* the scene in which the hero gets in; then the menu of the levels opens */
    SPACE_FLIGHT_STAGE_1 = 1, /* this one, 2, 5 and 6 do nothing; no C sets them */
    SPACE_FLIGHT_STAGE_2 = 2,
    SPACE_FLIGHT_LEAVES = 3, /* it flies away from the level along a path */
    SPACE_FLIGHT_IN_SPACE = 4, /* on the way to the next level, while that loads */
    SPACE_FLIGHT_STAGE_5 = 5,
    SPACE_FLIGHT_STAGE_6 = 6,
    SPACE_FLIGHT_SHIP_STANDS = 7, /* it waits in the level */
    SPACE_FLIGHT_LANDS = 8 /* the scene in which the ship lands and the hero gets out */
};

/* SpaceFlight.scene: 0 to 3 are parts of the way, picked at random until the next level is loaded; then comes this
   one. */
#define SPACE_SCENE_ARRIVES 4

/* SpaceFlight.ship_model: the ships that the hero gets one after the other. */
enum ShipModel { SHIP_MODEL_GREEN = 0, SHIP_MODEL_RED = 1, SHIP_MODEL_PURPLE = 2 };

/* Points in the trail of each engine. */
#define SPACE_TRAIL_POINTS 32

/* The ship of the hero and its way from one level to the next (level_render_state). */
typedef struct SpaceFlight {
    Moby *ship; /* 0x00 */
    u8 pad04[4];
    Moby *mask; /* 0x08 the O2 Mask in the scene, on Orxon and Gemlik */
    u8 pad0C[4];
    Moby *ratchet; /* 0x10 the ones that sit in it when it leaves */
    Moby *clank; /* 0x14 */
    u8 pad18[8];
    s32 stage; /* 0x20 enum SpaceFlightStage */
    s16 timer; /* 0x24 frames in this stage, from 0 */
    s16 ship_model; /* 0x26 which ship the hero has: enum ShipModel */
    s16 skip; /* 0x28 1: goes near the end of the scene at once */
    s16 from_title; /* 0x2A set by the title screen; the first level that starts clears it */
    s16 keeps_hero_place; /* 0x2C 1: do not put the hero at hero_pos after a landing. 1 from the start of a level, 0 once
                             the hero got into the ship */
    u8 pad2E[2];
    s32 path; /* 0x30 of space_flight_paths, below 0 for none */
    s32 camera_from; /* 0x34 cuboids between which the camera moves, below 0 for none */
    s32 camera_to; /* 0x38 */
    f32 path_progress; /* 0x3C in points */
    f32 speed; /* 0x40 */
    f32 first_leg; /* 0x44 length of the first piece of the path, taken for all of them */
    f32 camera_blend; /* 0x48 0 to 1 */
    f32 camera_blend_velocity; /* 0x4C */
    s32 trail_newest; /* 0x50 */
    s32 trail_count; /* 0x54 */
    s32 scene; /* 0x58 */
    s32 scenes_done; /* 0x5C 0: pick one of the first four, 1: the next one is SPACE_SCENE_ARRIVES, 2: that one plays */
    Vec4 hero_pos; /* 0x60 */
    Vec4 hero_rot; /* 0x70 */
    Vec4 start_pos; /* 0x80 where the ship stood when it left */
    Vec4 path_pos; /* 0x90 the first point of the path: it goes there in the first two seconds */
    Vec4 start_rot; /* 0xA0 */
    Vec4f path_rot; /* 0xB0 only y and z are used */
    Vec4 trail[2][SPACE_TRAIL_POINTS]; /* 0xC0 where each engine was in the last frames */
} SpaceFlight;
typedef char space_flight_size[(sizeof(SpaceFlight) == 0x4C0) ? 1 : -1];

#endif /* STRUCTS_SPACE_FLIGHT_H */
