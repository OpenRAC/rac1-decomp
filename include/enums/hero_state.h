#ifndef HERO_STATE_H
#define HERO_STATE_H

/*
 * Hero state IDs (HeroState.current) and the hero's vehicle and gravity mode selectors.
 *
 * From the NTSC decomp (Lombyte's project, GPL-3.0): include/rnc/gameplay/hero_state.h
 * at 4e1f255e. Enumerations only: no layout, no code. See THIRD_PARTY_NOTICES.md.
 */

/* Hero state IDs and the separate mode selectors used by hero code.
 * Each state ID has one canonical member shared by its consumers.
 * Entry, movement and transition handlers may implement different parts of it.
 * Fields and function parameters keep their original integer types.
 * 0x08, 0x11, 0x35 and 0x81 are named here from the code that enters them; the NTSC decomp calls them LAND,
 * REPEATABLE_JUMP, SWIM_WITH_CROUCH_INPUT and DELAYED_JUMP_OR_R1_REPEAT_EXIT_WAIT. */

enum HeroStateId {
    HERO_STATE_IDLE = 0x0,
    HERO_STATE_LOOK = 0x1, /* L1/L2 held */
    HERO_STATE_RUN = 0x2,
    HERO_STATE_STOP = 0x3,
    HERO_STATE_CROUCH = 0x4,
    HERO_STATE_FALL = 0x6,
    HERO_STATE_JUMP = 0x7,
    HERO_STATE_PACK_GLIDE = 0x8, /* Cross held in the air with the Heli-Pack or Thruster-Pack: a slow fall */
    HERO_STATE_RUN_JUMP = 0x9,
    HERO_STATE_PACK_JUMP = 0xA,
    HERO_STATE_HIGH_JUMP = 0xB,
    HERO_STATE_JUMP_12 = 0xC, /* nothing starts it */
    HERO_STATE_THRUSTER_JUMP =
        0xD, /* R1/R2 and Cross with the Thruster-Pack on, standing still (hero_handle_jump_press) */
    HERO_STATE_DOUBLE_JUMP = 0xE,
    HERO_STATE_HELI_JUMP = 0xF, /* the same with the Heli-Pack */
    HERO_STATE_PACK_LONG_JUMP = 0x10,
    HERO_STATE_WALL_JUMP = 0x11, /* Cross while wall_jump_window is open, from a jump, a glide or another wall jump */
    HERO_STATE_WATER_JUMP = 0x12, /* Cross at the surface of the water */
    HERO_STATE_WRENCH_COMBO = 0x13,
    HERO_STATE_WRENCH_SLAM = 0x14,
    HERO_STATE_CROUCH_SWING = 0x15,
    HERO_STATE_HURT = 0x16,
    HERO_STATE_ITEM_BUTTON_RELEASE_WAIT = 0x17,
    HERO_STATE_LEDGE_HANG_ENTRY = 0x18,
    HERO_STATE_LEDGE_HANG = 0x19,
    HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW = 0x1A,
    HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW = 0x1B,
    HERO_STATE_LEDGE_JUMP = 0x1C,
    HERO_STATE_VISIBOMB = 0x1D, /* stands still while the missile flies */
    HERO_STATE_LOOK_RELEASE_WAIT = 0x1E,
    HERO_STATE_STAND_STILL_31 = 0x1F, /* a sand mouse comes to the Sonic Summoner */
    HERO_STATE_HELD_ITEM_ATTACK = 0x20,
    HERO_STATE_ATTACK_BOUNCE = 0x21, /* the wrench hit something hard */
    HERO_STATE_RISE_THEN_FALL_WITH_AIRBORNE_HIT_QUERY = 0x22,
    HERO_STATE_THROW = 0x23, /* a glove throws; a jump ends it early */
    HERO_STATE_GRAPPLE_TARGET_ENTRY = 0x24,
    HERO_STATE_APPROACH_TARGET_MOBY = 0x25,
    HERO_STATE_CONSTRAIN_TO_TARGET_RADIUS = 0x26,
    HERO_STATE_ITEM_RELEASE_WAIT_39 = 0x27, /* nothing starts it */
    HERO_STATE_GRIND = 0x28,
    HERO_STATE_GRIND_JUMP = 0x29,
    HERO_STATE_GRIND_RAIL_TRANSFER = 0x2A,
    HERO_STATE_GRIND_ATTACK = 0x2B,
    HERO_STATE_GRAPPLE_SWING_ENTRY = 0x2C,
    HERO_STATE_ITEM_RELEASE_FALL = 0x2D,
    HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT = 0x2E,
    HERO_STATE_ICE_RUN = 0x2F,
    HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE = 0x30,
    HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT = 0x31,
    HERO_STATE_RIDE = 0x32, /* in a turret or a ship */
    HERO_STATE_SWIM = 0x33,
    HERO_STATE_SWIM_IDLE = 0x34,
    HERO_STATE_HYDRO_PACK_DASH = 0x35, /* R1 or R2 held while swimming, once the Hydro-Pack is owned */
    HERO_STATE_WATER_SURFACE_MOVE = 0x36,
    HERO_STATE_WATER_SURFACE_ENTRY = 0x37,
    HERO_STATE_HYDRODISPLACER_START = 0x38,
    HERO_STATE_HYDRODISPLACER_USE = 0x39, /* fills or empties the tank */
    HERO_STATE_HYDRODISPLACER_END = 0x3A,
    HERO_STATE_CRANK = 0x3B,
    HERO_STATE_SINK_JUMP = 0x3C, /* jumps up, hurt, out of what they sink in */
    HERO_STATE_DYING = 0x3D,
    HERO_STATE_HOVERBOARD_62 = 0x3E, /* a second way to ride, only on Kalebo III; nothing starts it */
    HERO_STATE_MAGNET_RUN = 0x3F,
    HERO_STATE_FIDGET = 0x40,
    HERO_STATE_FIDGET_ALT = 0x41,
    HERO_STATE_GRIND_COLLISION_RECOVERY = 0x42,
    HERO_STATE_CLANK_IDLE = 0x43, /* the player is Clank */
    HERO_STATE_CLANK_RUN = 0x44,
    HERO_STATE_CLANK_FALL = 0x45,
    HERO_STATE_CLANK_HURT = 0x46,
    HERO_STATE_CLANK_DYING = 0x47,
    HERO_STATE_CLANK_JUMP = 0x49,
    HERO_STATE_CLANK_LEDGE_HANG_ENTRY = 0x4A,
    HERO_STATE_CLANK_LEDGE_HANG = 0x4B,
    HERO_STATE_CLANK_LEDGE_JUMP = 0x4C,
    HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90 = 0x4D,
    HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90 = 0x4E,
    HERO_STATE_CLANK_LAND = 0x4F,
    HERO_STATE_CLANK_ATTACK = 0x51,
    HERO_STATE_CLANK_SLIP = 0x52,
    HERO_STATE_HOLOGUISE_IDLE = 0x53, /* the player wears the Hologuise */
    HERO_STATE_HOLOGUISE_RUN = 0x54,
    HERO_STATE_HOLOGUISE_FALL = 0x55,
    HERO_STATE_HOLOGUISE_HURT = 0x56,
    HERO_STATE_HOLOGUISE_DYING = 0x57,
    HERO_STATE_HOLOGUISE_SLIP = 0x58,
    HERO_STATE_HOLOGUISE_GESTURE = 0x59, /* Circle held */
    HERO_STATE_GIANT_CLANK_IDLE = 0x5A, /* the player is Giant Clank */
    HERO_STATE_GIANT_CLANK_RUN = 0x5B,
    HERO_STATE_GIANT_CLANK_FALL = 0x5C,
    HERO_STATE_GIANT_CLANK_HURT = 0x5D,
    HERO_STATE_GIANT_CLANK_JUMP = 0x5E,
    HERO_STATE_GIANT_CLANK_CIRCLE_ATTACK = 0x5F, /* Circle held */
    HERO_STATE_GIANT_CLANK_PUNCH = 0x60, /* Square; three in a row */
    HERO_STATE_GIANT_CLANK_TRIANGLE_ATTACK = 0x61,
    HERO_STATE_GIANT_CLANK_DYING = 0x62,
    HERO_STATE_CUTSCENE_99 = 0x63, /* nothing starts it */
    HERO_STATE_CUTSCENE = 0x64, /* also while the vendor is open */
    HERO_STATE_APPROACH_TARGET_POSE = 0x65,
    HERO_STATE_BRAKE_AT_TARGET_POSITION = 0x66,
    HERO_STATE_AT_TARGET_POSE = 0x67,
    HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN = 0x68,
    HERO_STATE_JUMP_FROM_RESPAWN_WAIT = 0x69,
    HERO_STATE_DROWN = 0x6A,
    HERO_STATE_HOVERBOARD = 0x6B,
    HERO_STATE_HOVERBOARD_JUMP = 0x6C,
    HERO_STATE_HOVERBOARD_CRASH = 0x6D,
    HERO_STATE_HOVERBOARD_SPLASH = 0x6E,
    HERO_STATE_HOVERBOARD_WALL_HIT = 0x6F,
    HERO_STATE_MAGNET_ATTACK = 0x70,
    HERO_STATE_MAGNET_JUMP = 0x71, /* Cross with the Magneboots on; the hero stays on the ground (assumed) */
    HERO_STATE_STAND_STILL = 0x72, /* while a camera shows something */
    HERO_STATE_WADE = 0x73, /* runs through shallow water */
    HERO_STATE_FOLLOW_PATH = 0x74,
    HERO_STATE_WATER_SURFACE_HURT = 0x75,
    HERO_STATE_SWIM_HURT = 0x76,
    HERO_STATE_FATAL_FALL = 0x77,
    HERO_STATE_CLEAR_VELOCITY = 0x78,
    HERO_STATE_SLIP = 0x79,
    HERO_STATE_WALL_BONK = 0x7A,
    HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT = 0x7B,
    HERO_STATE_DEATH_DESCENT = 0x7C,
    HERO_STATE_CLANK_SINK_DEATH = 0x7D,
    HERO_STATE_RUN_126 = 0x7E, /* handled like RUN; nothing starts it */
    HERO_STATE_SINK = 0x7F,
    HERO_STATE_DYING_SPEED_LIMITED = 0x80,
    HERO_STATE_THRUSTER_HOVER = 0x81, /* R1 double tap with the Thruster-Pack: floats 0.17 above the ground */
    HERO_STATE_DYING_ZERO_HEALTH = 0x82
};

enum HeroVehicleMode {
    HERO_VEHICLE_MODE_ON_FOOT = 0x0,
    HERO_VEHICLE_MODE_CLANK = 0x1,
    HERO_VEHICLE_MODE_GIANT_CLANK = 0x2
};

enum HeroGravityMode {
    HERO_GRAVITY_WORLD_DOWN = 0x0,
    HERO_GRAVITY_OPPOSITE_GROUND_NORMAL = 0x1,
    HERO_GRAVITY_TOWARD_REFERENCE_POINT = 0x2
};

/* Where the stick points, seen from the hero (stick_direction_vs_facing; Hero.high_jump_dir). Our names. */
enum StickDirection { STICK_LEFT = 0, STICK_RIGHT = 1, STICK_FORWARD = 2, STICK_BACK = 3 };

/* Hero.camera_id: the camera (Camera.id) that the state asks for. Our names. */
enum HeroCameraId {
    HERO_CAMERA_FOLLOW = 0,
    HERO_CAMERA_RAIL = 3,
    HERO_CAMERA_LOOK = 4,
    HERO_CAMERA_SWINGSHOT = 7,
    HERO_CAMERA_HOVERBOARD = 8,
    HERO_CAMERA_SWIM = 11,
    HERO_CAMERA_LEDGE = 13,
    HERO_CAMERA_JUMP = 80,
    HERO_CAMERA_LOOK_END = 81
};

/* Values of HeroState.control_mode. Our names, read from the states HeroEnterMoveState pairs with each value.
 * 0x0B and 0x10 stay numbers: what they are for is not clear yet. */
enum HeroControlMode {
    HERO_MODE_IDLE = 0x0,
    HERO_MODE_RUN = 0x1,
    HERO_MODE_FALL = 0x2,
    HERO_MODE_LEDGE = 0x3,
    HERO_MODE_JUMP = 0x4,
    HERO_MODE_LAND = 0x5,
    HERO_MODE_ATTACK = 0x6,
    HERO_MODE_HURT = 0x7,
    HERO_MODE_ITEM_RELEASE_WAIT = 0x8,
    HERO_MODE_NO_CONTROL = 0x9, /* something else moves the hero, or they stand still */
    HERO_MODE_PUSHBACK = 0xA,
    HERO_MODE_CROUCH = 0xC,
    HERO_MODE_GRAPPLE = 0xD,
    HERO_MODE_GRAPPLE_SWING = 0xE,
    HERO_MODE_GRIND = 0xF,
    HERO_MODE_SWIM = 0x11,
    HERO_MODE_WATER_SURFACE = 0x12,
    HERO_MODE_HYDRODISPLACER = 0x13,
    HERO_MODE_DYING = 0x14,
    HERO_MODE_HOVERBOARD_21 = 0x15, /* HERO_STATE_HOVERBOARD_62 */
    HERO_MODE_HOVERBOARD = 0x16,
    HERO_MODE_CUTSCENE = 0x18,
    HERO_MODE_RESPAWN_WAIT = 0x19,
    HERO_MODE_FOLLOW_PATH = 0x1A
};

#endif /* HERO_STATE_H */
