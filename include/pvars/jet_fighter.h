#ifndef PVARS_JET_FIGHTER_H
#define PVARS_JET_FIGHTER_H

#include "common.h"
#include "structs/vector.h"

struct Moby;

/* Moby.state of the jet that the hero flies on Pokitaru (MOBY_CLASS_JET_FIGHTER) */
enum JetFighterState {
    JET_STARTS = 0,
    JET_WAITS = 1, /* for the hero to get in */
    JET_BOARDS = 2, /* the picture fades out */
    JET_STATE_3 = 3, /* nothing sets this one, 6 or 10 */
    JET_FLIES = 4,
    JET_LEFT = 5, /* the player chose to stop: back to where it stood */
    JET_STATE_6 = 6,
    JET_CRASHED = 7,
    JET_WINS = 8, /* all tankers are gone: it flies on for a while, then the picture fades out */
    JET_IS_PARKED = 9, /* the mission is done */
    JET_STATE_10 = 10
};

/* The jet. Its angles are in the order roll, pitch, yaw. */
typedef struct JetFighterVars {
    Vec4 shot_velocity; /* 0x000 added to that of its shots; nothing is known to write it */
    Vec4 heading; /* 0x010 where it flies to, length 1 */
    Vec4f camera_rot; /* 0x020 without the player's look around */
    Vec4f flight_rot; /* 0x030 its own, without the tilt that only the model shows */
    Vec4 stand_pos; /* 0x040 where it stood when the level started */
    Vec4 stand_rot; /* 0x050 */
    u8 view; /* 0x060 which of the two places of the camera; only the first two versions have the second */
    u8 shot_muzzle; /* 0x061 which of the two guns fires next */
    s16 unk_062; /* 0x062 180 after it was shot down; not read here */
    f32 speed; /* 0x064 per frame */
    s16 launch_frames; /* 0x068 since the start; stops soon after ship_launch_frames */
    u16 rocket_muzzle; /* 0x06A which of the four launchers fired last */
    f32 stick_x; /* 0x06C the left stick, made smooth */
    f32 stick_y; /* 0x070 */
    u8 pad_074[12];
    s32 shot_cooldown; /* 0x080 */
    s32 rocket_cooldown; /* 0x084 */
    struct Moby *target; /* 0x088 that the rockets follow */
    s32 lock_timer; /* 0x08C runs from lock_hold_frames + lock_fade_frames; at lock_hold_frames it has locked */
    f32 stick_velocity[2]; /* 0x090 */
    f32 roll_velocity; /* 0x098 */
    u8 pad_09C[4];
    f32 camera_rot_velocity[3]; /* 0x0A0 */
    f32 level_view_angle; /* 0x0AC of the camera before the flight; not read here */
    f32 view_angle; /* 0x0B0 wider with the boost */
    f32 camera_offset[3]; /* 0x0B4 from the jet, as seen from it */
    f32 view_angle_velocity; /* 0x0C0 */
    f32 boost; /* 0x0C4 how far the speed is above the normal one, 0 to 1 */
    f32 camera_offset_velocity[3]; /* 0x0C8 */
    f32 look_yaw; /* 0x0D4 always 0 here */
    f32 look_pitch; /* 0x0D8 always 0 here */
    s32 bump_cooldown; /* 0x0DC while it runs, flying into a moby does not hurt */
    s32 reticle_x; /* 0x0E0 on the screen */
    s32 reticle_y; /* 0x0E4 */
    s16 targets_left; /* 0x0E8 tankers */
    s16 targets_visible; /* 0x0EA */
    struct Moby *locked_target; /* 0x0EC the target once it has locked; only written */
    f32 shown_hp; /* 0x0F0 moves to Hero.ship_hp */
    s32 shown_bar; /* 0x0F4 the same as an entry of the palette of the bar, 2 to 253 */
    s32 timer; /* 0x0F8 */
    s32 hero_cuboid; /* 0x0FC where the hero is put after the flight */
    s32 park_cuboid; /* 0x100 where the jet goes after the mission, hidden */
    s32 bounds_cuboid; /* 0x104 the space it may fly in: a round one */
    s16 target_group; /* 0x108 the tankers */
    u8 pad_10A[2];
    s32 hunter_group; /* 0x10C the Blarg ships that hunt the hero */
    s32 unk_110; /* 0x110 42 from the level data, nothing reads it */
    s32 hunter_timer; /* 0x114 until the next of them comes */
    s32 unk_118; /* 0x118 only set to -1 */
    s32 low_hp_frames; /* 0x11C */
    s32 ammo_hint_timer; /* 0x120 */
    u8 pad_124[4];
    s32 no_missile_frames; /* 0x128 flown while no missile has hit a ship; after 3600 ticks a hint comes */
    s16 engine_voice; /* 0x12C -1 none */
    s16 other_voice; /* 0x12E stopped with the engine; nothing starts it */
    f32 fade; /* 0x130 of the picture: 1 is black */
} JetFighterVars;

#endif /* PVARS_JET_FIGHTER_H */
