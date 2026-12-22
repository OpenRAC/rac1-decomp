#ifndef PVARS_PATH_FOLLOWER_H
#define PVARS_PATH_FOLLOWER_H

#include "structs/moby.h"
#include "structs/path.h"
#include "structs/vector.h"

/* Moby.state of what follow_smooth_path moves */
enum PathFollowerState {
    PATH_FOLLOWER_STARTS = 0,
    PATH_FOLLOWER_MOVES = 1,
    PATH_FOLLOWER_HAS_NO_PATH = 2,
    PATH_FOLLOWER_WAITS = 3 /* until start_timer ends */
};

/* PathFollowerVars.flags */
#define PATH_FOLLOWER_LEAVES_SPARKS 0x1 /* at its first attachment points, one for each bit from 0x1 to 0x10 */
#define PATH_FOLLOWER_HAS_MOBYS 0x1E /* one bit for each of `attached`, which stays at that attachment point */
#define PATH_FOLLOWER_ANY_SPEED 0x40 /* its speed does not have to be the same everywhere */

/* Something that flies or drives along a smooth path: traffic, trains, taxis, ships (follow_smooth_path). */
typedef struct PathFollowerVars {
    u8 pad_00[96];
    PathWalk walk; /* 0x60 */
    Vec4 pad_80; /* 0x80 */
    Vec4 from_tangent; /* 0x90 */
    Vec4 to_tangent; /* 0xA0 */
    Vec4 from; /* 0xB0 the point it comes from; w is the length of the piece */
    Vec4 to; /* 0xC0 */
    Vec4 next_pos; /* 0xD0 in the next frame */
    Vec4 pos; /* 0xE0 without the offsets */
    f32 progress; /* 0xF0 from one point to the next, 0 to 1 */
    f32 tension; /* 0xF4 of the curve */
    f32 bias; /* 0xF8 */
    f32 speed; /* 0xFC per frame */
    f32 roll_rate; /* 0x100 the most it rolls, degrees per second */
    f32 roll_velocity; /* 0x104 */
    f32 pitch_rate; /* 0x108 */
    f32 pitch_velocity; /* 0x10C */
    f32 turn_frames; /* 0x110 the larger, the later it turns with the path */
    f32 bank; /* 0x114 how much it rolls in a turn */
    f32 roll_back; /* 0x118 how much of its roll it keeps: below 1 it gets level again */
    s16 start_timer; /* 0x11C */
    s16 sound; /* 0x11E the voice that plays its engine, -1 none */
    u8 flags; /* 0x120 PATH_FOLLOWER_* */
    u8 spark_timer; /* 0x121 */
    s16 yaw_offset; /* 0x122 degrees from the way it moves to the way it looks */
    f32 speed_wave; /* 0x124 its speed goes up and down by this */
    f32 speed_wave_rate; /* 0x128 degrees per frame */
    f32 speed_wave_angle; /* 0x12C in the level data in degrees, -1 a random one */
    f32 side_offset; /* 0x130 how far beside the path it stays; above 500 a random part of a thousandth of it */
    f32 up_offset; /* 0x134 the same above the path */
    s16 horn_timer; /* 0x138 */
    s16 gone_timer; /* 0x13A after it was shot down */
    s16 horn_wait; /* 0x13C */
    s16 horn_random_wait; /* 0x13E up to so many more */
    s32 attached[4]; /* 0x140 numbers of mobys, -1 none */
} PathFollowerVars;

#endif /* PVARS_PATH_FOLLOWER_H */
