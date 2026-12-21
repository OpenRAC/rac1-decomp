#ifndef PVARS_LAMPS_H
#define PVARS_LAMPS_H

#include "common.h"
#include "structs/manipulator.h"
#include "structs/target_info.h"

/* Variables of a searchlight (class SEARCHLIGHT) */
typedef struct SearchlightVars {
    Manip tilt; /* 0x00 tilts its first joint */
    f32 base_yaw; /* 0x40 it swings to both sides of this */
    f32 yaw_phase; /* 0x44 angles of the two swings */
    f32 tilt_phase; /* 0x48 */
    f32 yaw_step; /* 0x4C what they gain in a frame */
    f32 tilt_step; /* 0x50 */
} SearchlightVars;

/* Moby.state */
enum SearchlightState { SEARCHLIGHT_STARTS = 0, SEARCHLIGHT_SWINGS = 1 };

/* Variables of a breakable street lamp (class LAMP_1511) */
typedef struct BreakableLampVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 alpha; /* 0x60 of the light around it: 0 to max_alpha, less when the camera is far */
    u8 red; /* 0x64 of the model */
    u8 green;
    u8 blue;
    u8 flickers; /* 0x67 0 for all lamps that are placed */
    s32 light_color; /* 0x68 the three below in one word */
    u8 light_red; /* 0x6C of the light around it */
    u8 light_green;
    u8 light_blue;
    u8 max_alpha; /* 0x6F */
    f32 light_size; /* 0x70 half its side */
} BreakableLampVars;

/* The classes of its pieces */
#define LAMP_HEAD_PIECE 1517 /* falls straight down */
#define LAMP_SIDE_PIECE 1518 /* two of them fly to both sides */

#endif /* PVARS_LAMPS_H */
