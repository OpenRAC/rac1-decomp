#ifndef PVARS_GEMLIK_H
#define PVARS_GEMLIK_H

/* Mobys of Gemlik Base (level 13) that several files of the level share. */

#include "structs/color_fade.h"
#include "structs/moby.h"
#include "structs/target_info.h"
#include "structs/vector.h"

/* Classes that enums/moby_class.h names for how the radar of the jet treats them, or does not have. The names say what
   they are in the code of this level. */
#define STARFIGHTER_CLASS MOBY_CLASS_UNMARKED_COUNTED_TARGET /* Qwark's starfighter, the boss */

/* The starfighter, its ten parts and its weak spot. */
#define IS_STARFIGHTER(c)                                                                                            \
    ((c) == 401 || (c) == 388 || (c) == 389 || (c) == 390 || (c) == 391 || (c) == 392 || (c) == 393 || (c) == 394 || \
     (c) == 395 || (c) == 396 || (c) == 399 || (c) == 400)

/* The hits that the starfighter and the attached rockets look for: a mask for MobyGetHitMessage. */
#define HIT_FROM_HERO_OR_MOBY (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC)

/* Moby.state of the jet that the hero flies (JetFighterUpdateL13) */
enum FighterJetState {
    JET_STARTS = 0,
    JET_STANDS = 1, /* the hero can get in */
    JET_FADES_TO_FLIGHT = 2,
    JET_STATE_3 = 3, /* nothing sets it */
    JET_FLIES = 4,
    JET_LANDS = 5, /* the flight is broken off: back to where it stood */
    JET_IS_SHOT_DOWN = 6,
    JET_WAITS_FOR_RESPAWN = 7,
    JET_ENDS_MISSION = 8, /* no targets are left, or the starfighter has exploded */
    JET_IS_DONE = 9,
    JET_STATE_10 = 10
};

/* Moby.command of the jet */
enum FighterJetCommand { JET_IS_FREE = 0, JET_IS_HELD = 1 /* by the tractor beam of the starfighter */ };

/* The jet (MOBY_CLASS_FIGHTER_JET_69) */
typedef struct FighterJetVars {
    Vec4A velocity; /* 0x00 per frame, only set when the flight starts; its shots get it on top of their own */
    Vec4A direction; /* 0x10 where it flies, 1 long */
    Vec4f camera_rot; /* 0x20 */
    Vec4f rot; /* 0x30 of its flight; Moby.rot leans more in turns */
    Vec4f start_pos; /* 0x40 */
    Vec4f start_rot; /* 0x50 */
    u8 view; /* 0x60 where the camera is: 0 behind it, 1 near it; only 0 is used */
    u8 gun_side; /* 0x61 */
    s16 respawn_timer; /* 0x62 */
    f32 speed; /* 0x64 per frame */
    s16 flight_frames; /* 0x68 since the start, counted up to 120 ticks: the stick works after 5 ticks, the speed
                         can be changed after 120 */
    s16 rocket_tube; /* 0x6A 0 to 3 */
    f32 turn_x; /* 0x6C the stick, smoothed */
    f32 turn_y; /* 0x70 */
    s32 pad_74;
    s32 pad_78;
    f32 fade; /* 0x7C 1: the picture is dark */
    s32 gun_timer; /* 0x80 */
    s32 rocket_timer; /* 0x84 */
    Moby *target; /* 0x88 of the rockets, 0 none */
    s32 target_timer; /* 0x8C starts at lock_ticks; from 500 ticks on down the target is locked */
    f32 turn_x_speed; /* 0x90 */
    f32 turn_y_speed; /* 0x94 */
    f32 roll_speed; /* 0x98 */
    s32 pad_9C;
    Vec3f camera_rot_speed; /* 0xA0 */
    f32 start_view_angle; /* 0xAC */
    f32 view_angle; /* 0xB0 */
    Vec3f camera_offset; /* 0xB4 */
    f32 view_angle_speed; /* 0xC0 */
    f32 boost; /* 0xC4 0 normal speed, 1 full speed */
    Vec3f camera_offset_speed; /* 0xC8 */
    u8 pad_D4[8];
    s32 crash_timer; /* 0xDC ticks until it can hit a moby again */
    s32 aim_x; /* 0xE0 of the sight, in pixels */
    s32 aim_y; /* 0xE4 */
    s32 targets_left; /* 0xE8 that must be shot down; at 0 the mission is done */
    Moby *locked_target; /* 0xEC */
    f32 hp_shown; /* 0xF0 */
    s32 hp_bar; /* 0xF4 length of the bar */
    s32 wait_timer; /* 0xF8 only written */
    s32 end_hero_cuboid; /* 0xFC where the hero stands after the mission */
    s32 end_cuboid; /* 0x100 and the jet, -1 where it started */
    s32 effect_texture; /* 0x104 the first of its pictures, counted from 40 on */
    s32 engine_sound; /* 0x108 -1 none */
    s32 boost_sound; /* 0x10C */
    s32 arena_cuboid; /* 0x110 it is steered back to its middle, -1: to the middle of the level */
    f32 arrow_wave; /* 0x114 for the arrow that points at a target outside of the picture */
    s32 lost_timer; /* 0x118 how long the target has been out of sight */
    s32 moby_group; /* 0x11C mobys that are only there while it flies */
    s32 hit_class; /* 0x120 of the rocket or mine of the starfighter that hit it in this frame, 0 none; 10000 more when
                      that shot it down */
    s32 target_class; /* 0x124 -1 none */
    s32 unk_128; /* 0x128 only set to -1 */
    s32 exit_cuboid; /* 0x12C where the hero stands after they broke off, -1 where the jet started */
    s32 entry_cuboid; /* 0x130 where the flight starts, -1 where it stands */
    s32 enter_cuboid; /* 0x134 the hero gets in by going there, -1 none */
    s32 lock_ticks; /* 0x138 the locking takes this less 500 */
    s32 moby_group_2; /* 0x13C as moby_group */
} FighterJetVars;
typedef char fighter_jet_vars_size[(sizeof(FighterJetVars) == 0x140) ? 1 : -1];

/* Moby.state of Qwark's starfighter (qwarks_starfighter_update) */
enum StarfighterState {
    STARFIGHTER_STARTS = 0,
    STARFIGHTER_WAITS = 1, /* hidden, until the hero flies */
    STARFIGHTER_ARRIVES = 2, /* along the first path */
    STARFIGHTER_FLIES = 3,
    STARFIGHTER_FLIES_AND_FIRES = 4, /* moves as in STARFIGHTER_FLIES */
    STARFIGHTER_PULLS = 5, /* holds the jet of the hero with its tractor beam */
    STARFIGHTER_HAS_WON = 6, /* the jet is gone */
    STARFIGHTER_FALLS = 7, /* beaten: spins along the last path */
    STARFIGHTER_EXPLODES = 8,
    STARFIGHTER_RESETS = 9 /* the flight was broken off */
};

/* Moby.command of the starfighter: the stage of the fight. Each takes a sixth of the health, but for the arrival and
   the one with the shield. The next one starts when that is gone, and a part breaks off. */
enum StarfighterStage {
    STAGE_ARRIVAL = 0,
    STAGE_ROCKETS = 1, /* 11 rockets, one every 60 ticks, then 300 ticks nothing */
    STAGE_ROCKETS_AND_MINES = 2,
    STAGE_BEAM_AND_ROCKETS = 3,
    STAGE_SHIELD = 4, /* nothing hurts it until eight fighters are shot down */
    STAGE_BEAM_AND_BOTH = 5,
    STAGE_BEAM_AND_BOTH_2 = 6,
    STAGE_LAST_MINES = 7, /* only mines, and weapons do half as much damage again */
    STAGE_BEATEN = 8
};

#define STARFIGHTER_PARTS 10
#define STARFIGHTER_HEALTH_PARTS 6
#define STARFIGHTER_PATHS 5
#define STARFIGHTER_MAX_FIGHTERS_FIRING 3 /* at the same time */

/* Lines of Qwark: numbers in l13_starfighter_voice_line_ids. queue_starfighter_voice_line picks one of several. */
enum StarfighterLine {
    LINE_STAGE_1 = 1, /* 2 of them */
    LINE_TAUNT = 3, /* 9, when he hit the jet */
    LINE_STAGE_2 = 12, /* 4; the lines before this one wait for taunt_timer, from this one to LINE_WON for line_timer */
    LINE_STAGE_3 = 16,
    LINE_STAGE_4 = 17,
    LINE_STAGE_6 = 19,
    LINE_ALMOST_BEATEN = 20, /* 2 */
    LINE_STAGE_7 = 22,
    LINE_BEAM_CAUGHT = 23, /* 4 */
    LINE_SHIELD_DOWN = 27, /* 2 */
    LINE_WON = 29, /* 4; from here on they are always said */
    LINE_BEATEN = 34, /* 34, 35 and 36, one after the other as he falls */
    LINE_BEATEN_2 = 35,
    LINE_BEATEN_3 = 36
};

/* StarfighterVars.lines_said: lines that he said in this stage */
enum StarfighterLinesSaid {
    SAID_STAGE_1 = 0x1, /* in the first stage */
    SAID_ALMOST_BEATEN = 0x1, /* in the last one */
    SAID_ALMOST_BEATEN_2 = 0x2, /* another of the two */
    SAID_BEAM_CAUGHT = 0x4
};

/* StarfighterVars.lines_used while he falls: lines that are still to come. All bits are set when the fall starts. */
#define BEATEN_2_IS_LEFT 0x80000000
#define BEATEN_3_IS_LEFT 0x40000000

/* Moby.state of his shield (qwarks_starfighter_shield_update) */
enum StarfighterShieldState {
    BUBBLE_STARTS = 0,
    BUBBLE_GROWS = 1,
    BUBBLE_STANDS = 2,
    BUBBLE_FADES = 3, /* set by the starfighter, or when that is gone */
    BUBBLE_ENDS = 4
};

/* Qwark's starfighter (STARFIGHTER_CLASS) */
typedef struct StarfighterVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Vec4A velocity; /* 0x70 per frame */
    Vec4A beam_end; /* 0x80 of the tractor beam; the jet is held there */
    u8 pad_90[12];
    s16 point; /* 0x9C of its path: the one it flies to */
    s16 last_point; /* 0x9E the one it comes from */
    s32 unk_A0; /* 0xA0 only cleared */
    f32 pitch_speed; /* 0xA4 */
    f32 yaw_speed; /* 0xA8 */
    f32 speed; /* 0xAC per frame */
    s32 paths[STARFIGHTER_PATHS]; /* 0xB0 in gemlik_paths: arrival, three for the fight, the fall */
    Moby *parts[STARFIGHTER_PARTS]; /* 0xC4 for each joint 0 to 9 a part of the hull, 0 when it is shot off */
    Moby *body; /* 0xEC itself: read as parts[10], so that hits on the hull count too */
    Moby *weak_spot; /* 0xF0 the mark on the part to shoot at, 0 none */
    s32 unk_F4; /* 0xF4 only cleared */
    s32 timer; /* 0xF8 until it fires again; in STARFIGHTER_FALLS until its last part breaks off, in
                  STARFIGHTER_EXPLODES until it is gone */
    u8 rocket_side; /* 0xFC */
    u8 shots; /* 0xFD left in this round; in STAGE_ROCKETS, fired in it */
    u8 fires_mines; /* 0xFE 1: this round is mines */
    u8 beam_has_jet; /* 0xFF */
    s32 beam_timer; /* 0x100 the beam ends when it is over, then it runs again until the next beam */
    s32 health_meter; /* 0x104 number of the hud element, -1 none */
    s32 meter_value; /* 0x108 health in 16ths; the low 4 bits fill the last part */
    s8 direction; /* 0x10C 1 or -1: which way it goes along its path */
    u8 unk_10D; /* 0x10D only cleared */
    u8 fighters_left; /* 0x10E to shoot down in STAGE_SHIELD */
    u8 fighters_firing; /* 0x10F in this frame */
    Moby *shield; /* 0x110 */
    s32 engine_sound; /* 0x114 */
    s32 shield_sound; /* 0x118 */
    s32 beam_sound; /* 0x11C */
    s32 light; /* 0x120 a point light behind it, -1 none */
    s32 rocket_timer; /* 0x124 runs after each rocket and mine: until it is over, no tractor beam and no change
                         between rockets and mines */
    s32 unk_128; /* 0x128 10 from the level data, nothing reads it */
    s32 end_camera; /* 0x12C the path camera that shows how it falls */
    s32 end_cuboid; /* 0x130 its direction is the first one of the fall */
    s32 jet; /* 0x134 the jet of the hero, in umbris_mobys */
    u16 lines_said; /* 0x138 bits, for lines that come once in a stage; in STARFIGHTER_HAS_WON how many */
    u8 line_waits; /* 0x13A a line is asked for but does not play yet */
    u8 path; /* 0x13B which of `paths` */
    s32 lines_used; /* 0x13C a bit for each line that was said: it does not come again. Only the lines
                       before LINE_STAGE_2 get free again. In STARFIGHTER_FALLS: bits 31 and 30, two lines
                       that are still to come */
    s32 unk_140; /* 0x140 -1 from the level data, nothing reads it */
    s16 taunt_timer; /* 0x144 */
    s16 line_timer; /* 0x146 */
    u8 stage_almost_over; /* 0x148 */
    u8 pad_149[7];
} StarfighterVars;
typedef char starfighter_vars_size[(sizeof(StarfighterVars) == 0x150) ? 1 : -1];

/* Moby.state of a part of the starfighter */
enum StarfighterPartState {
    PART_STARTS = 0,
    PART_IS_ON = 1, /* the starfighter moves it */
    PART_STATE_2 = 2, /* nothing sets it */
    PART_FLIES_OFF = 3,
    PART_EXPLODES = 4
};

/* A part of the starfighter, or its weak spot */
typedef struct StarfighterPartVars {
    u8 pad_00[16];
    Vec4A velocity; /* 0x10 per frame, once it is off */
    Vec4A unk_20; /* 0x20 only cleared */
    Vec3f spin; /* 0x30 angles per frame, once it is off */
    Moby *owner; /* 0x3C */
    s32 timer; /* 0x40 */
    s32 joint; /* 0x44 of the owner */
} StarfighterPartVars;

#endif /* PVARS_GEMLIK_H */
