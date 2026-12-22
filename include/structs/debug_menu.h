#ifndef STRUCTS_DEBUG_MENU_H
#define STRUCTS_DEBUG_MENU_H

#include "common.h"

/* The columns of the debug menu: three at the top, and one below each of them. */
enum DebugMenuColumn {
    DEBUG_COLUMN_UPDATE = 0, /* DebugRunFlags */
    DEBUG_COLUMN_MODE = 1, /* DebugModeRow */
    DEBUG_COLUMN_DRAW = 2, /* DebugDrawFlags */
    DEBUG_COLUMN_AMMO = 3,
    DEBUG_COLUMN_FOG = 4, /* DebugFogRow */
    DEBUG_COLUMN_MISC = 5, /* DebugMiscRow */
    DEBUG_COLUMN_COUNT = 6
};

/* How many modes the profiler, the occlusion and the collision of the menu have */
#define DEBUG_PROFILER_MODES 8
#define DEBUG_OCCLUSION_MODES 3
#define DEBUG_COLLISION_MODES 3

/* What still runs each frame. DEBUG_RUN_STEPS: all of it, but only in frames in which L3 is pressed. */
enum DebugRunFlags {
    DEBUG_RUN_HERO = 0x1,
    DEBUG_RUN_MOBYS = 0x2,
    DEBUG_RUN_PARTS = 0x4,
    DEBUG_RUN_CAMERA = 0x8,
    DEBUG_RUN_ALL = 0xF,
    DEBUG_RUN_STEPS = 0x10
};

enum DebugModeRow {
    DEBUG_MODE_CONTROL = 0,
    DEBUG_MODE_PROFILER = 1,
    DEBUG_MODE_OCCLUSION = 2,
    DEBUG_MODE_BOOKMARK = 3,
    DEBUG_MODE_INVINCIBLE = 4,
    DEBUG_MODE_DRAW_DISTANCE = 5,
    DEBUG_MODE_COLLISION = 6,
    DEBUG_MODE_TELEVISION = 7,
    DEBUG_MODE_SCREEN = 8,
    DEBUG_MODE_SCENE = 9,
    DEBUG_MODE_SEGMENT = 10
};

/* DebugMenu.control: what the pad moves. */
enum DebugControl {
    DEBUG_CONTROL_HERO = 0,
    DEBUG_CONTROL_CAMERA = 1, /* and all else stands still */
    DEBUG_CONTROL_CAMERA_WITH_HERO = 2, /* the hero stays where they are on the screen */
    DEBUG_CONTROL_CAMERA_LIVE = 3, /* the mobys and parts go on */
    DEBUG_CONTROL_COUNT = 4
};

enum DebugDrawFlags {
    DEBUG_DRAW_DARKEN = 0x1,
    DEBUG_DRAW_LEVEL_COLLISION = 0x2,
    DEBUG_DRAW_MOBY_COLLISION = 0x4,
    DEBUG_DRAW_HERO_COLLISION = 0x8,
    DEBUG_DRAW_SPHERES = 0x10,
    DEBUG_DRAW_CAMERAS = 0x20,
    DEBUG_DRAW_CUBOIDS = 0x40,
    DEBUG_DRAW_SAMPLES = 0x80,
    DEBUG_DRAW_TEXT = 0x100
};

enum DebugFogRow {
    DEBUG_FOG_NEAR_DISTANCE = 0,
    DEBUG_FOG_NEAR_INTENSITY = 1,
    DEBUG_FOG_FAR_DISTANCE = 2,
    DEBUG_FOG_FAR_INTENSITY = 3,
    DEBUG_FOG_RED = 4,
    DEBUG_FOG_GREEN = 5,
    DEBUG_FOG_BLUE = 6
};

enum DebugMiscRow {
    DEBUG_MISC_BATTLE_CAMERA = 0,
    DEBUG_MISC_ACTUATOR = 1,
    DEBUG_MISC_SAVE_SAMPLE = 2, /* writes the place of the camera to a file of the occlusion tool */
    DEBUG_MISC_SAVE_START = 3 /* the same as a start point */
};

/* Does this part of the game run in this frame? The menu can stop it, or let it go on step by step. */
#define RUNS_IN(menu, part, pressed) \
    (((menu).run_flags & (part)) || (((menu).run_flags & DEBUG_RUN_STEPS) && ((pressed) & PAD_L3)))

/* The debug menu and its camera (debug_menu_state in the main program, gDebugFreeCamLvl in the levels). */
typedef struct DebugMenu {
    s32 pad_00; /* 0x00 */
    s32 draw_flags; /* 0x04: DebugDrawFlags */
    s32 run_flags; /* 0x08: DebugRunFlags */
    s32 column; /* 0x0C: DebugMenuColumn */
    s32 row; /* 0x10 */
    s32 control; /* 0x14: DebugControl; when not 0 the camera code stops writing gCamera's view */
    s32 profiler_mode; /* 0x18 */
    s32 occlusion_mode; /* 0x1C: cleared on a level load */
    s32 no_bookmark; /* 0x20 */
    s32 invincible; /* 0x24 */
    s32 draw_near; /* 0x28: short draw distances */
    s32 collision_mode; /* 0x2C */
    s32 television_mode; /* 0x30: starts as pal_mode */
    s32 small_screen; /* 0x34 */
    s32 scene; /* 0x38: the scene to play when the menu closes, -1 none */
    s32 segment; /* 0x3C: the mission that Circle sets or clears */
    u8 pad40[48];
    f32 move_speed; /* 0x70: of the camera */
    f32 lift_speed; /* 0x74 */
    f32 roll_speed; /* 0x78 */
    f32 pitch_speed; /* 0x7C */
    f32 yaw_speed; /* 0x80 */
    f32 hero_yaw; /* 0x84: the hero as seen from the camera, for DEBUG_CONTROL_CAMERA_WITH_HERO */
    f32 hero_angle; /* 0x88 */
    f32 hero_distance; /* 0x8C */
    f32 hero_height; /* 0x90 */
    s32 camera_cell[3]; /* 0x94: the camera when the menu closed, in units of 4 */
    s32 step_held; /* 0xA0: the buttons held in the last step, without L3 */
    s32 next_mode; /* 0xA4: the game mode after the menu */
    u8 padA8[68];
    s32 step_delay; /* 0xEC: frames until the game starts to go in steps */
    s32 no_battle_camera; /* 0xF0 */
    s32 actuator; /* 0xF4: the pad may shake (it never does in this game) */
    u8 start_saved; /* 0xF8: 'y' or 'n', shown in the menu */
    u8 sample_saved; /* 0xF9 */
} DebugMenu;

#endif /* STRUCTS_DEBUG_MENU_H */
