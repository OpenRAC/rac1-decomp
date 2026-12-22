#ifndef PVARS_UMBRIS_H
#define PVARS_UMBRIS_H

/* Mobys of Umbris (level 7) that taxi_platform.c and snagglebeast.c share. */

#include "structs/color_fade.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"
#include "structs/vector.h"

/* Classes that enums/moby_class.h does not have. The names say what they look like in the code. */
#define SHOCK_WAVE_CLASS 1046
#define GLOW_BALL_CLASS 1049
#define BRIDGE_PLATE_CLASS 1069

#define HIT_HURTS_MINES_AND_TURRETS (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC) /* a mask for MobyGetHitMessage */

/* Moby.state of a diving mine (diving_mine_update) */
enum DivingMineState {
    DIVING_MINE_STARTS = 0,
    DIVING_MINE_CIRCLES = 1, /* its group moves its goal along a path */
    DIVING_MINE_DIVES = 2,
    DIVING_MINE_EXPLODES = 3, /* set only by mine_group_update, when the group is destroyed */
    DIVING_MINE_STATE_4 = 4 /* does nothing */
};

/* A diving mine (MOBY_CLASS_MINE_1112) */
typedef struct DivingMineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Vec4 velocity; /* 0x60 per frame */
    Vec4 home; /* 0x70 where it started */
    Vec4 goal; /* 0x80 its place on the path: its group moves it on, also while the mine is dead */
    s32 path_point; /* 0x90 the point of the path before that place */
    s32 next_path_point; /* 0x94 only written */
    s32 life_timer; /* 0x98 linger_time when it dies; the group counts it down, but only while the mine is dead */
    f32 dive_speed; /* 0x9C only written, by the mine */
    struct Moby *mine_group; /* 0xA0 */
    f32 turn_speed; /* 0xA4 */
    f32 pitch_speed; /* 0xA8 */
    s32 bob_timer; /* 0xAC */
} DivingMineVars;

/* What leads a group of diving mines (MOBY_CLASS_MINE_GROUP, mine_group_update). All four of the level cannot be seen
   or hit. */
typedef struct MineGroupVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    s32 path; /* 0x70 in umbris_paths, -1 none */
    s32 mines; /* 0x74 the group of mobys that the mines are in */
    s32 mine_count; /* 0x78 */
    f32 speed; /* 0x7C per second */
    f32 spacing; /* 0x80 along the path from one mine to the next */
    s32 linger_time; /* 0x84 ticks until a dead mine comes back: what life_timer starts from; -1 never */
    f32 view_angle; /* 0x88 of the mines: degrees to each side */
    f32 view_range; /* 0x8C */
    s32 start_point; /* 0x90 the point of the path that is nearest to it: dead mines come back there */
    u8 can_be_hit; /* 0x94 */
    u8 is_visible; /* 0x95 */
    u8 pad_96[10];
} MineGroupVars;

/* Moby.state of a plate of a bridge */
enum BridgePlateState {
    PLATE_STARTS = 0,
    PLATE_RESTS = 1,
    PLATE_SHAKES = 2,
    PLATE_FALLS = 3,
    PLATE_WAITS_BELOW = 4, /* until the boss has climbed out, or its unk_EF is 2 */
    PLATE_FLOATS = 5
};

/* Moby.command of a plate of a bridge */
enum BridgePlateCommand {
    PLATE_NO_COMMAND = 0,
    PLATE_IS_LOADED = 1, /* the boss is on it; from update_snagglebeast_chase_movement in snagglebeast.c */
    PLATE_MUST_FALL = 2, /* from the middle plate, to all of its bridge */
    PLATE_IS_FALLING = 3
};

/* A plate of a bridge (BRIDGE_PLATE_CLASS, bridge_plate_update) */
typedef struct BridgePlateVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s32 boss; /* 0xA0 the Snagglebeast in umbris_mobys, -1 none */
    f32 start_rot_x; /* 0xA4 Moby.rot.x and y before it shook */
    f32 start_rot_y; /* 0xA8 */
    s32 timer; /* 0xAC ticks until it falls; when it floats, how long the hero still counts as on it */
    f32 speed; /* 0xB0 up, per frame */
    f32 gravity; /* 0xB4 per second, each second */
    f32 float_z; /* 0xB8 the height where it floats on the liquid of the pit, 1 below its place in the bridge */
    u8 floats; /* 0xBC 1: it stays there; 0: it sinks */
    u8 delay; /* 0xBD ticks until it falls, after its bridge got the command */
    u8 is_middle; /* 0xBE of its bridge: the boss falls with it */
    u8 pit; /* 0xBF number of the pit */
    f32 wave_x; /* 0xC0 for the turn about each axis as it floats */
    f32 wave_y; /* 0xC4 */
    s32 splash_timer; /* 0xC8 */
    f32 last_z; /* 0xCC */
} BridgePlateVars;

#endif /* PVARS_UMBRIS_H */
