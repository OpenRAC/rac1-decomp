/* The waves of the water pools, the sand mouse of the Sonic Summoner, the amoeboids, what moves along smooth paths, and
   some smaller things of the levels: elevators, bolt cranks, gold weapon cases, buried bolts. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/vector.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/vuchain.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "asm_functions/shared_levels.h"
#include "data/level_01.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "structs/collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "game/audio/sound.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "game/render/partupd.h"
#include "game/render/framebuf.h"
#include "overlays/shared/gold_bolts_and_teleporters.h"
#include "overlays/l01_novalis/hero_idle_and_items.h"
#include "asm_functions/level_01.h"
#include "overlays/shared/moby_context_table.h"
#include "overlays/shared/rig_probe_setup.h"
#include "overlays/shared/vendor_screen_init.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/pad.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "enums/hero_anim.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/view.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "pvars/path_follower.h"
#include "pvars/sand_mouse.h"

extern Hero g_hero;
extern Vec4 hero_pos;
extern char hero_globals_base[];
extern Vec4 g_hero_body_center;
extern int level_moby_killed[][64];
extern unsigned char help_stats_base[] NOT_SDA;
extern char voice_pool[];
#define VOICE_ROW(number) ((VoicePoolRow *)(voice_pool + (number) * sizeof(SoundVoice)))
extern unsigned char saved_mission_state[][16];
extern unsigned char gCheats[] MACRO_ADDR;
extern unsigned char menu_item_enabled_0 NOT_SDA;
extern unsigned char g_menu_item_enabled_1 NOT_SDA;
extern unsigned char gHaveHeliPack[] NOT_SDA;
extern unsigned char item_available_5 NOT_SDA;
extern int g_current_level_index MACRO_ADDR;
extern s32 gBolts MACRO_ADDR;
extern s32 challenge_mode_count SDATA(challenge_mode_count);
extern float frame_scale MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern const float g_frame_time_c __asm__("D_0015EE6C") MACRO_ADDR;

extern CheckpointState novalis_checkpoint_level_state;
extern Moby *novalis_mobys MACRO_ADDR;
extern Moby *novalis_moby_list MACRO_ADDR;
extern LevelCuboid *camera_points MACRO_ADDR;
extern CollisionHit novalis_coll_hit;
extern Vec4 novalis_coll_hit_point;
extern float novalis_coll_hit_point_z;
extern Moby *novalis_coll_hit_moby;
extern int novalis_camera_moby;
extern int novalis_game_mode SDATA(novalis_game_mode);
extern s32 novalis_game_mode_r __asm__("D_L01_0015F6A8") MACRO_ADDR;
extern s32 novalis_frame_count MACRO_ADDR;
extern float novalis_zero_vec[] MACRO_ADDR;

extern s32 truncate_float_to_s32(f32);
/* The headers have these with other types or another order. */
extern int FastTweenColor_r(f32, s32, s32) __asm__("func_001FA8A8");
extern int Moby_PlaySound_r(int, int, void *) __asm__("func_0022ED80");
extern int moby_anim_passes_frame_r(float, void *) __asm__("func_00215B18");
extern void PostHitMessage_v(float, void *, void *, int, void *, void *) __asm__("func_L00_0025AC00");
extern void PostHitMessage_r(void *, void *, int, void *, void *, float) __asm__("func_L00_0025AC00");
extern float step_angle_toward_target_v(float *, float, int, float) __asm__("func_L00_0025CC58");
extern void MobySpringTurn_r(void *moby, float target, float *vel, float k, float d,
                             float max) __asm__("func_L00_002592B0");
extern s32 move_moby_with_collision_integer_radius_r(void *, void *, s32, s32, f32, f32) __asm__("func_L00_00259B08");
extern int follow_path_r(int *, int, int, float, void *, void *, void *) __asm__("func_L01_00277FD8");
extern int process_moby_suck_cannon_suction_r(void *, void *, void *) __asm__("func_L00_002DCDA8");
extern void pool_splash_r(float, float, float, float, void *, int, int) __asm__("func_L00_002A5158");
extern void spawn_flare_particle(float *pos, int a, int col, int mode, int b, float *vel, float f0, float f1, float f2);

/* A moby was killed (or used up) in this level, and the game saved that. */
#define SAVED_AS_KILLED(id) ((level_moby_killed[g_current_level_index][(short)(id) >> 5] >> ((id) & 0x1F)) & 1)

/* ---- Pools */

#define POOL_TEXTURE_POINTS 46 /* each is a u and a v */
extern float pool_uv_pairs[];
extern float pool_uv_pairs_r[] __asm__("D_L01_001CB0E0");
extern float pool_base_uv_pairs[]; /* before they scroll */
extern int ripple_uv_layer_flags[]; /* for each point: 0 of the first texture, else of the second one */
extern float pool_layout[]; /* PoolLayout */
extern int pool_wave_source_slot_index SDATA(pool_wave_source_slot_index);
extern int pool_wave_next_source_slot_index SDATA(pool_wave_next_source_slot_index);
extern int ripple_draw_buffer SDATA(ripple_draw_buffer);
extern float pool_wave_step_accumulator SDATA(pool_wave_step_accumulator);
extern PoolTile *pool_draw_tiles MACRO_ADDR;
extern void step_pool_wave_simulation_r(PoolTile *, int) __asm__("func_L01_002B90E8");

/* PoolTile.height: the waves between two steps. */
#define POOL_HEIGHT_TO_DRAW 2

/* The points of a tile in the scratchpad: the heights, with the edges of the tiles next to it, and the places. */
#define POOL_PAD_HEIGHTS ((float *)(SCRATCHPAD + 0x10))
#define POOL_PAD_ROW 24 /* floats in a row of them */
#define POOL_PAD_PLACES ((float *)(SCRATCHPAD + 0x2000)) /* x, y and z */
#define POOL_PAD_POINTS 17 /* in a row and in a column */

/* is_vector_outside_clip for four corners, one byte for each: all of them are outside of the same side. */
#define ALL_OUTSIDE(bits, side) (((bits) & ((side) * 0x01010101)) == ((side) * 0x01010101))

#define ANY_CLIP_SIDE 0x2F2F2F2F /* a corner is outside of any side */

/* The programs of VU1 that draw a block of a tile (ripple_emit_sub_block). */
#define WATER_PROGRAM 12
#define WATER_PROGRAM_CLIPS 14

/* A packet for VU1 or the GS: four words for each quadword. */
struct DmaTag {
    u32 tag;
    u32 addr;
    u32 vif0;
    u32 vif1;
};
union PacketCursor {
    struct DmaTag *tag;
    u32 *words;
    u8 *bytes;
};
extern union PacketCursor l01_packet MACRO_ADDR;

#define FONT_STATE_WATER 7
extern int novalis_font_vu_state MACRO_ADDR; /* the program that VU1 has now */
extern unsigned short font_vu_program_tag NOT_SDA;
extern char font_vu_program[];
extern char water_setup_dma_block[];
/* What the last tile had, so that the packet only has the changes. */
extern unsigned cached_water_alpha_1_fix_gp SDATA(cached_water_alpha_1_fix_gp);
extern unsigned cached_water_texture_id_gp SDATA(cached_water_texture_id_gp);
extern unsigned cached_water_second_texture_id_gp SDATA(cached_water_second_texture_id_gp);
extern unsigned water_last_alpha2 SDATA(water_last_alpha2);
#define NO_WATER_STATE 0xFFFFFFFFu

extern char l01_water_render_camera_state[]; /* ViewParams */

/* The matrices before camera_pos, for places taken from the camera and times 1024. */
#define VIEW_TO_SCREEN (camera_pos - 256)
#define VIEW_TO_FAR_CLIP (camera_pos - 128) /* the GS clips nothing inside of this one */
#define VIEW_TO_CLIP (camera_pos - 64)

/* ---- The elevator of Novalis */

/* Moby.command of the elevator */
enum ElevatorCommand { ELEVATOR_AT_END = 0, ELEVATOR_AT_START = 1, ELEVATOR_MOVES = 2 };

typedef struct NovalisElevatorVars {
    u8 pad_00[32];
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
    s32 hero_can_jump; /* 0xC8 */
    s32 show_volume; /* 0xCC it is not there until the hero is in this box, -1 always there */
} NovalisElevatorVars;

/* ---- A thing that always looks at the camera and hits what it meets */

enum BillboardState { BILLBOARD_STILL = 0, BILLBOARD_FLIES = 1, BILLBOARD_FADES = 2 };

typedef struct BillboardVars {
    s32 timer; /* 0x00 */
    u8 pad_04[8];
    f32 roll_speed; /* 0x0C */
    s32 unk10;
    u8 pad_14[4];
    s32 no_hit_moby; /* 0x18 the moby that it goes through */
    u8 pad_1C[4];
    Vec4 velocity; /* 0x20 */
} BillboardVars;
extern s32 moby_motion_particle_random_sign_base_gp SDATA(moby_motion_particle_random_sign_base_gp);
extern f32 moby_motion_collision_radius_gp SDATA(moby_motion_collision_radius_gp);

/* ---- Bolt crank */

enum BoltCrankState {
    CRANK_STARTS = 0,
    CRANK_WAITS = 1,
    CRANK_OFF = 2,
    CRANK_TURNS = 3, /* the hero pushes it */
    CRANK_SINKS = 4,
    CRANK_DONE = 5
};

/* Animations of the hero at the crank */
enum CrankHeroAnim { CRANK_HERO_STANDS = 63, CRANK_HERO_WALKS = 64, CRANK_HERO_RUNS = 65, CRANK_HERO_GRABS = 68 };

typedef struct BoltCrankVars {
    f32 progress; /* 0x00 0 to 1; stays after the hero dies */
    u8 pad_04[16];
    s32 idle_frames; /* 0x14 since the hero let it go */
    f32 angle; /* 0x18 how far it was turned */
    f32 speed; /* 0x1C of the hero, per frame */
    s32 camera_cuboid; /* 0x20 */
    union {
        f32 f;
        s32 i;
    } fall_speed; /* 0x24 of the hero; zeroed as an int */
    f32 camera_accel_y; /* 0x28 */
    f32 camera_accel_z; /* 0x2C */
    f32 turns; /* 0x30 how many whole turns it needs */
    s32 checkpoint; /* 0x34 cuboid where the hero starts again, -1 none */
    s32 hero_may_stay; /* 0x38 not 0: the crank goes on as CRANK_WAITS when it is done */
    f32 top; /* 0x3C its height at the start */
} BoltCrankVars;
extern float bolt_crank_radial_correction_step_gp SDATA(bolt_crank_radial_correction_step_gp);

/* ---- Gold weapon case */

enum GoldCaseState {
    GOLD_CASE_STARTS = 0,
    GOLD_CASE_SELLS = 1,
    GOLD_CASE_IS_WEAPON = 2, /* it is the weapon in the case: it goes when that is sold */
    GOLD_CASE_SOLD = 3,
    GOLD_CASE_SAVES = 4 /* the game, when the vendor screen is closed */
};

typedef struct ItemPrice {
    u8 pad_00[20];
    u16 bolts; /* 0x14 */
    u8 pad_16[2];
} ItemPrice;

typedef struct GoldCaseVars {
    u8 pad_00[4];
    s16 answer; /* 0x04 2: the player buys it */
    u8 pad_06[6];
    f32 talk_distance; /* 0x0C */
    u8 pad_10[48];
    s32 slot; /* 0x40 in gold_weapon_case_item_ids_by_slot, -1 none. The even ones are only there in challenge mode. */
} GoldCaseVars;
extern s32 gold_weapon_case_item_ids_by_slot[];
extern u8 gold_weapon_purchased[];
extern ItemPrice l01_gold_weapon_case_item_prices[];

/* ---- Sand mouse */

enum SandMouseState {
    SAND_MOUSE_STARTS = 0,
    SAND_MOUSE_HIDES = 1, /* in its house, until the hero calls it */
    SAND_MOUSE_WAITS_FOR_DOOR = 2,
    SAND_MOUSE_COMES = 3, /* to the hero */
    SAND_MOUSE_ARRIVES = 4,
    SAND_MOUSE_FOLLOWS = 5, /* and shoots */
    SAND_MOUSE_FADES = 6,
    SAND_MOUSE_FALLS = 19, /* in front of its house */
    SAND_MOUSE_GOES_IN = 20,
    SAND_MOUSE_OFF = 21
};

enum SandMouseAnim {
    SAND_MOUSE_ANIM_STAND = 0, /* 0 to 2, at random */
    SAND_MOUSE_ANIM_RUN = 3,
    SAND_MOUSE_ANIM_FLY = 5
};
#define SAND_MOUSE_STAND_ANIMS 3
#define RANDOM_STAND_ANIM (func_001160D8() % SAND_MOUSE_STAND_ANIMS)

/* Moby.command of a sand mouse that follows the hero */
enum SandMouseCommand { SAND_MOUSE_STAYS = 0, SAND_MOUSE_FLIES = 2, SAND_MOUSE_FLIES_3 = 3 };

typedef struct SandMouseVars {
    Vec4 target; /* 0x00 the place it goes to */
    Vec4 velocity; /* 0x10 per frame */
    Vec4 start; /* 0x20 */
    Vec4 home; /* 0x30 */
    s32 call_volume; /* 0x40 the hero can call it inside this box */
    u8 pad_44[4];
    u8 unk48; /* 0xFF when it has come */
    u8 pad_49;
    s16 stuck_frames; /* 0x4A */
    s16 timer; /* 0x4C */
    s16 fire_timer; /* 0x4E until the next shot */
    s32 house; /* 0x50 number of the moby, -1 none */
    u8 pad_54[12];
    s32 follow_timer; /* 0x60 */
    s32 shots; /* 0x64 fired */
    Moby *enemy; /* 0x68 what it shoots at, 0 none */
} SandMouseVars;
extern SandMouseWalk sand_mouse_move_ctl;
extern float sand_mouse_move_ctl_turn_vel[];
extern float sand_mouse_follow_ground_probe_up_distance;
extern char sand_mouse_already_completed_message[];
extern char sand_mouse_missing_start_house_message[];
extern float sand_mouse_spawn_target_range_gp SDATA(sand_mouse_spawn_target_range_gp);
extern float sand_mouse_spawn_target_yaw_limit_degrees_gp SDATA(sand_mouse_spawn_target_yaw_limit_degrees_gp);
extern float sand_mouse_spawn_target_pitch_limit_degrees_gp SDATA(sand_mouse_spawn_target_pitch_limit_degrees_gp);
extern float sand_mouse_spawn_offset_toward_target_distance_gp SDATA(sand_mouse_spawn_offset_toward_target_distance_gp);
extern float sand_mouse_spawn_and_fallback_aim_height_offset_gp
    SDATA(sand_mouse_spawn_and_fallback_aim_height_offset_gp);
extern int sand_mouse_projectile_spawn_interval_frames_gp SDATA(sand_mouse_projectile_spawn_interval_frames_gp);
extern float hover_target_yaw_spring_strength_degrees_gp SDATA(hover_target_yaw_spring_strength_degrees_gp);
extern float hover_target_yaw_damping_degrees_gp SDATA(hover_target_yaw_damping_degrees_gp);
extern float hover_target_yaw_turn_rate_limit_degrees_gp SDATA(hover_target_yaw_turn_rate_limit_degrees_gp);
extern float hover_ground_animation_height_threshold_gp SDATA(hover_ground_animation_height_threshold_gp);
extern int sand_mouse_follow_duration_frames_gp SDATA(sand_mouse_follow_duration_frames_gp);
extern int sand_mouse_follow_projectile_count_limit_gp SDATA(sand_mouse_follow_projectile_count_limit_gp);
extern int sand_mouse_fade_duration_frames_gp SDATA(sand_mouse_fade_duration_frames_gp);
extern int sand_mouse_fade_particle_random_integer_min_gp SDATA(sand_mouse_fade_particle_random_integer_min_gp);
extern int sand_mouse_fade_particle_random_integer_max_gp SDATA(sand_mouse_fade_particle_random_integer_max_gp);
extern float sand_mouse_fade_particle_position_jitter_gp SDATA(sand_mouse_fade_particle_position_jitter_gp);
extern float sand_mouse_fade_particle_random_float_range_start_gp
    SDATA(sand_mouse_fade_particle_random_float_range_start_gp);
extern float sand_mouse_fade_particle_random_float_range_end_gp
    SDATA(sand_mouse_fade_particle_random_float_range_end_gp);
extern int sand_mouse_fade_particle_color_alpha_gp SDATA(sand_mouse_fade_particle_color_alpha_gp);
extern float sand_mouse_fade_particle_time_squared_coefficient_gp
    SDATA(sand_mouse_fade_particle_time_squared_coefficient_gp);

/* State of the house of the sand mouse; its animations have the numbers of these comments. */
enum SandMouseHouseState {
    HOUSE_STARTS = 0,
    HOUSE_CLOSED = 1, /* 0 */
    HOUSE_WINDOW_OPENS = 2, /* 1 */
    HOUSE_WINDOW_OPEN = 3, /* 2 */
    HOUSE_DOOR_OPENS = 4, /* 3 */
    HOUSE_DOOR_OPEN = 5, /* 4 */
    HOUSE_DOOR_CLOSES = 6, /* 5 */
    HOUSE_WINDOW_CLOSES = 7, /* 6 */
    HOUSE_OFF = 8
};

/* Moby.command of the house (assumed: what it shows; the mouse gives 1, 3 and 5) */
enum SandMouseHouseCommand {
    HOUSE_CLOSE = 1,
    HOUSE_LOOK_OUT = 3,
    HOUSE_OPEN_4 = 4,
    HOUSE_OPEN = 5,
    HOUSE_CLOSE_DOOR = 6,
    HOUSE_CLOSE_7 = 7
};

typedef struct SandMouseHouseVars {
    f32 yaw; /* 0x00 it turns to this: to the hero, or to the mouse */
    f32 turn_velocity; /* 0x04 */
} SandMouseHouseVars;
extern int extermibot_strike_flags_selector; /* ItemId of the gadget in use (assumed) */

/* ---- Burning debris */

enum DebrisState { DEBRIS_FLIES = 1, DEBRIS_BURSTS = 2 };

typedef struct BurningDebrisVars {
    f32 vel_x; /* 0x00 */
    f32 vel_y; /* 0x04 */
    union {
        f32 f;
        s32 i;
    } vel_z; /* 0x08: written as a float and zeroed as an int */
    u8 pad_0C[4]; /* 0x0C */
    s32 ignored_moby; /* 0x10: it goes through this one */
    s32 countdown; /* 0x14: frames left, ticked by fast_dec_timer */
    f32 floor_offset; /* 0x18: height kept above the ground */
} BurningDebrisVars;

/* ---- Amoeboids */

enum AmoeboidState {
    AMOEBOID_STARTS = 0,
    AMOEBOID_STANDS = 1, /* decides what to do */
    AMOEBOID_WANDERS = 2, /* near its home */
    AMOEBOID_NOTICES = 3,
    AMOEBOID_CHASES = 4,
    AMOEBOID_GOES_HOME = 5,
    AMOEBOID_JUMPS_AT_TARGET = 6,
    AMOEBOID_RESTS_AFTER_JUMP = 7,
    AMOEBOID_THROWN = 8,
    AMOEBOID_LANDS = 9,
    AMOEBOID_10 = 10, /* nothing starts these two; hits do not count in them */
    AMOEBOID_11 = 11,
    AMOEBOID_SPARE = 12, /* not there yet: a larger one that is hit turns into two of these */
    AMOEBOID_WAITS_FOR_HERO = 13,
    AMOEBOID_IN_SUCK_CANNON = 14,
    AMOEBOID_ANSWERS_TAUNT = 15, /* walks straight to the target */
    AMOEBOID_STOPS_AT_EDGE = 16 /* of its path, until the taunt is over */
};

enum AmoeboidAnim {
    AMOEBOID_ANIM_STAND = 0,
    AMOEBOID_ANIM_WALK = 1,
    AMOEBOID_ANIM_JUMP = 2,
    AMOEBOID_ANIM_REST = 3,
    AMOEBOID_ANIM_FLY = 4,
    AMOEBOID_ANIM_LAND = 5
};

/* An amoeboid. It comes in three sizes; a hit turns a large one into two medium ones, and one of those into two small
   ones. */
typedef struct AmoeboidVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    Knockback knock; /* 0x60 */
    SuckRecord suck; /* 0xC0 */
    MobyWalk walk; /* 0x170 */
    TargetLock lock; /* 0x1C0 */
    Vec4 home; /* 0x210 */
    f32 turn_velocity; /* 0x220 */
    f32 sight; /* 0x224 how far it sees */
    f32 sight_now; /* 0x228 more after a Taunter called it */
    s32 taunt_timer; /* 0x22C */
    s32 starts_awake; /* 0x230 */
    f32 wander_angle; /* 0x234 it goes a bit beside its way */
    u8 pad_238[4];
    f32 speed; /* 0x23C per second */
    s32 edge_path; /* 0x240 it does not cross this one */
    s32 walk_path; /* 0x244 the points it goes along when the edge is between it and its target */
    s32 prey_group; /* 0x248 group of Extermibots that it hunts, below 0 none */
    s32 target_path; /* 0x24C it only sees what is inside of this one */
    f32 size; /* 0x250 1 the large one */
    f32 glow_angle; /* 0x254 */
    s32 pool_tile; /* 0x258 it bursts below the water of this one, 0 none */
    s32 wake_volume; /* 0x25C it waits until the hero is in this box, -1 does not */
    s32 gate_moby; /* 0x260 it sees nothing until this one has a command, 0 none */
    u8 pad_264[12];
    Manip scale; /* 0x270 */
} AmoeboidVars;
extern char amoeboid_pvar130_data; /* suck.anims */
extern char small_amoeboid_pvar130_data;
extern float large_amoeboid_path_lunge_distance_threshold_gp SDATA(large_amoeboid_path_lunge_distance_threshold_gp);
extern int amoeboid_color_cycle_start_gp SDATA(amoeboid_color_cycle_start_gp);
extern int amoeboid_color_cycle_end_gp SDATA(amoeboid_color_cycle_end_gp);
extern const float D_L01_00161A30_c SDATA(D_L01_00161A30);
extern const float D_L01_00161A34_c SDATA(D_L01_00161A34);
/* The mobys of each group: their numbers, the last one with the highest bit. */
extern short *moby_lists_by_group[] __asm__("D_L01_001ABFC0");
#define MOBY_LIST_INDEX 0x7FFF
extern Moby *novalis_mobys_gp SDATA(D_L01_00160058);

/* The blobs that an amoeboid leaves on its way: two kinds. */
extern s32 amoeboid_first_movement_particle_spawn_gate_modulus_plus_one_gp
    SDATA(amoeboid_first_movement_particle_spawn_gate_modulus_plus_one_gp);
extern s32 amoeboid_second_movement_particle_spawn_gate_modulus_plus_one_gp
    SDATA(amoeboid_second_movement_particle_spawn_gate_modulus_plus_one_gp);
extern f32 amoeboid_movement_particle_max_spawn_radius_gp SDATA(amoeboid_movement_particle_max_spawn_radius_gp);
extern f32 amoeboid_first_movement_particle_base_scale_max_gp SDATA(amoeboid_first_movement_particle_base_scale_max_gp);
extern f32 amoeboid_first_movement_particle_secondary_sample_max_gp
    SDATA(amoeboid_first_movement_particle_secondary_sample_max_gp);
extern s32 amoeboid_first_movement_particle_lifetime_max_gp SDATA(amoeboid_first_movement_particle_lifetime_max_gp);
extern s32 amoeboid_first_movement_particle_lifetime_min_gp SDATA(amoeboid_first_movement_particle_lifetime_min_gp);
extern s32 amoeboid_first_movement_particle_header_and_data_value_gp
    SDATA(amoeboid_first_movement_particle_header_and_data_value_gp);
extern s32 amoeboid_first_movement_particle_data_value_gp SDATA(amoeboid_first_movement_particle_data_value_gp);
extern f32 amoeboid_second_movement_particle_base_scale_max_gp
    SDATA(amoeboid_second_movement_particle_base_scale_max_gp);
extern f32 amoeboid_second_movement_particle_secondary_sample_max_gp
    SDATA(amoeboid_second_movement_particle_secondary_sample_max_gp);
extern s32 amoeboid_second_movement_particle_lifetime_max_gp SDATA(amoeboid_second_movement_particle_lifetime_max_gp);
extern s32 amoeboid_second_movement_particle_lifetime_min_gp SDATA(amoeboid_second_movement_particle_lifetime_min_gp);
extern s32 amoeboid_second_movement_particle_header_and_data_value_gp
    SDATA(amoeboid_second_movement_particle_header_and_data_value_gp);
extern s32 amoeboid_second_movement_particle_data_value_gp SDATA(amoeboid_second_movement_particle_data_value_gp);

/* And what flies off when it is hit. */
extern s32 amoeboid_burst_group_count_gp SDATA(amoeboid_burst_group_count_gp);
extern s32 amoeboid_burst_sparks_per_group_gp SDATA(amoeboid_burst_sparks_per_group_gp);
extern f32 amoeboid_burst_group_position_jitter_bound_gp SDATA(amoeboid_burst_group_position_jitter_bound_gp);
extern f32 amoeboid_burst_spark_position_jitter_bound_gp SDATA(amoeboid_burst_spark_position_jitter_bound_gp);
extern f32 amoeboid_burst_spark_velocity_jitter_bound_gp SDATA(amoeboid_burst_spark_velocity_jitter_bound_gp);
extern f32 amoeboid_burst_radial_speed_min_gp SDATA(amoeboid_burst_radial_speed_min_gp);
extern f32 amoeboid_burst_radial_speed_max_gp SDATA(amoeboid_burst_radial_speed_max_gp);
extern f32 amoeboid_burst_vertical_speed_min_gp SDATA(amoeboid_burst_vertical_speed_min_gp);
extern f32 amoeboid_burst_vertical_speed_max_gp SDATA(amoeboid_burst_vertical_speed_max_gp);
extern f32 amoeboid_burst_downward_velocity_adjustment_factor_gp
    SDATA(amoeboid_burst_downward_velocity_adjustment_factor_gp);
extern f32 amoeboid_spark_start_w SDATA(amoeboid_spark_start_w);
extern f32 amoeboid_spark_end_w SDATA(amoeboid_spark_end_w);
extern s32 amoeboid_burst_spark_spawn_color_randomization_start_gp
    SDATA(amoeboid_burst_spark_spawn_color_randomization_start_gp);
extern s32 amoeboid_burst_spark_secondary_color_randomization_start_gp
    SDATA(amoeboid_burst_spark_secondary_color_randomization_start_gp);
extern s32 amoeboid_burst_spark_spawn_color_randomization_end_gp
    SDATA(amoeboid_burst_spark_spawn_color_randomization_end_gp);
extern s32 amoeboid_burst_spark_secondary_color_randomization_end_gp
    SDATA(amoeboid_burst_spark_secondary_color_randomization_end_gp);
extern s32 amoeboid_burst_spark_header_frame_count_gp SDATA(amoeboid_burst_spark_header_frame_count_gp);
extern s32 amoeboid_burst_downward_velocity_adjustment_frames_gp
    SDATA(amoeboid_burst_downward_velocity_adjustment_frames_gp);
extern s32 amoeboid_burst_spark_duration_base_gp SDATA(amoeboid_burst_spark_duration_base_gp);
extern f32 amoeboid_burst_input_motion_scale_max_gp SDATA(amoeboid_burst_input_motion_scale_max_gp);

/* ---- Buried bolts */

typedef struct BuriedBoltsVars {
    Vec4 home; /* 0x00 */
    union {
        struct {
            s32 path; /* -1, or the path round the place */
            s32 volume; /* -1, or the box of the place */
        } s;
        s64 both; /* -1: the place does not matter */
    } area;
    s32 count; /* bolts that are left */
} BuriedBoltsVars;
#define BURIED_BOLTS_PER_STEP \
    5 /* buried_bolt_states counts the bolts that are gone by this many, 4 bits for each moby */
/* KEPT: this is a word, but the code only matches when it is read through a short. */
extern short area_moby_init_index SDATA(area_moby_init_index);
#define AREA_MOBY_INIT_INDEX (*(s32 *)&area_moby_init_index)
extern u8 buried_bolt_states[];

/* ---- What moves along smooth paths */

/* What hangs on one: the start of its variables. */
typedef struct AttachedMobyVars {
    u8 pad0[112];
    s32 flags; /* 0x70 */
    u8 pad74[12];
    Vec4 direction; /* 0x80 */
} AttachedMobyVars;
#define ATTACHED_MOBY_MOVES 0x1000

extern s32 smooth_paths_stopped SDATA(smooth_paths_stopped);
extern char smooth_path_missing_warning[];
extern void *smooth_path_update MACRO_ADDR;

void spawn_amoeboid_burst_sparks(unsigned char *moby, f32 *push);
void spawn_amoeboid_movement_particles(Moby *moby);
char *activate_smaller_amoeboid(void *arg);
void process_amoeboid_hits_and_update_targeting(Moby *moby);
char *find_nearest_extermibot_moby_in_list(char *self, int idx);

/* Novalis elevator: rides its path while the hero stands on it. */

/* Amoeboid: wanders, tracks the target, splits into smaller ones and spawns sparks. */

/* Gunship path helper: two angle offsets. */

/* Makes the textures of the pools larger or smaller: `s` is the u at the first point of the second row.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002b7ef0.c, FUN_L01_002b7ef0. */
void pool_set_scale(float s) {
    unsigned int i;
    float k = s / pool_uv_pairs_r[16];
    for (i = 0; i < POOL_TEXTURE_POINTS * 2; i++) {
        pool_uv_pairs_r[i] = pool_uv_pairs_r[i] * k;
    }
}

/* Does one step of the waves of each tile. Then the heights that were new are the old ones. */
void step_pool_wave_simulation(PoolTile *tiles, int count) {
    int i;
    for (i = 0; i < count; i++) {
        PoolTile *tile = &tiles[i];
        if (tile->blocks != 0) {
            ripple_heights_to_scratchpad((char *)SCRATCHPAD, tile->height[pool_wave_source_slot_index]);
            ripple_patch_step((char *)SCRATCHPAD, i, pool_wave_next_source_slot_index, tiles);
        }
    }
    {
        int a = pool_wave_source_slot_index;
        int b = pool_wave_next_source_slot_index;
        pool_wave_next_source_slot_index = a;
        pool_wave_source_slot_index = b;
    }
}

/* Moves the waves of all tiles on by a frame: a whole step when it is time for one, else the picture gets heights
   between the last two steps. */
void pool_flush(PoolTile *tiles, int count) {
    if (1.0f - pool_layout[POOL_WAVE_RATE] <= pool_wave_step_accumulator) {
        pool_wave_step_accumulator = pool_layout[POOL_WAVE_RATE];
        step_pool_wave_simulation_r(tiles, count);
        ripple_draw_buffer = pool_wave_next_source_slot_index;
    } else {
        ripple_draw_buffer = POOL_HEIGHT_TO_DRAW;
        if (count > 0) {
            PoolTile *tile = tiles;
            int left = count;
            do {
                if (tile->blocks != 0) {
                    ripple_lerp_buffers(tile->height[ripple_draw_buffer],
                                        tile->height[pool_wave_next_source_slot_index],
                                        tile->height[pool_wave_source_slot_index], pool_wave_step_accumulator);
                }
                left--;
                tile++;
            } while (left != 0);
        }
    }
    pool_wave_step_accumulator = pool_wave_step_accumulator + pool_layout[POOL_WAVE_RATE];
}

/* Moves the two textures of a tile, and works out the texture places of its points. */
void scroll_pool_texture(PoolTile *tile) {
    int i;
    float u0, v0, u1, v1;
    float scroll;
    scroll = tile->scroll[0] + tile->scroll_speed[0];
    tile->scroll[0] = scroll;
    if (1.0f < scroll) {
        tile->scroll[0] = scroll - 1.0f;
    }
    if (tile->scroll[0] < 0.0f) {
        tile->scroll[0] = tile->scroll[0] + 1.0f;
    }
    scroll = tile->scroll[1] + tile->scroll_speed[1];
    tile->scroll[1] = scroll;
    if (1.0f < scroll) {
        tile->scroll[1] = scroll - 1.0f;
    }
    if (tile->scroll[1] < 0.0f) {
        tile->scroll[1] = tile->scroll[1] + 1.0f;
    }
    tile->wobble_angle[0] = FastAddRots(tile->wobble_angle[0], tile->wobble_speed[0]);
    tile->wobble_angle[1] = FastAddRots(tile->wobble_angle[1], tile->wobble_speed[1]);
    u0 = tile->scroll[0] + FastCos(tile->wobble_angle[0]) * tile->wobble;
    v0 = tile->scroll[1] + FastSin(tile->wobble_angle[0]) * tile->wobble;
    u1 = tile->scroll[0] + FastCos(tile->wobble_angle[1]) * tile->wobble;
    v1 = tile->scroll[1] + FastSin(tile->wobble_angle[1]) * tile->wobble;
    for (i = 0; i < POOL_TEXTURE_POINTS * 2; i += 2) {
        if (ripple_uv_layer_flags[i >> 1] == 0) {
            pool_uv_pairs[i] = pool_base_uv_pairs[i] + u0;
            pool_uv_pairs[i + 1] = pool_base_uv_pairs[i + 1] + v0;
        } else {
            pool_uv_pairs[i] = pool_base_uv_pairs[i] + u1;
            pool_uv_pairs[i + 1] = pool_base_uv_pairs[i + 1] + v1;
        }
    }
}

/* Makes a round wave at x, y in all tiles of a pool (pool_splash), only where the water is not already higher.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002b7ef0.c, FUN_L01_002b8288. */
void pool_ripple(float x, float y, float radius, float amount, void *tiles, int count) {
    pool_splash_r(x, y, radius, amount, tiles, count, 0);
}

/* Puts the places of the points of a tile in the scratchpad, from the heights that are there already. */
void build_pool_tile_vertices(PoolTile *tile) {
    float *out = POOL_PAD_PLACES;
    float y = tile->y + pool_layout[POOL_FIRST_Y];
    int row, column;
    for (row = 0; row < POOL_PAD_POINTS; row++) {
        float x = tile->x + pool_layout[POOL_FIRST_X];
        float *heights = POOL_PAD_HEIGHTS + (row + 1) * POOL_PAD_ROW;
        for (column = 0; column < POOL_PAD_POINTS; column++) {
            *out++ = x;
            *out++ = y;
            *out++ = heights[column] + tile->z;
            x += pool_layout[POOL_STEP_X];
        }
        y += pool_layout[POOL_STEP_Y];
    }
}

/* Draws one of the 16 blocks of a tile. `clip`: 0 the whole tile is in the picture, 1 a part of it needs the program
   that clips, 2 a part of it is outside, but not far enough for that. Blocks outside of the picture are left out.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002b8cb0. */
void draw_pool_tile_block(PoolTile *tile, s32 block, s32 clip) {
    f32 corners[4][4];
    f32 near_clip[4];
    f32 far_clip[4];
    f32 offsets[4][4];
    f32 left, top, right, bottom;
    f32 block_x, block_y;
    f32 x, y;
    u32 near_bits, far_bits;
    s32 i, first_point, row, column;

    if (clip != 0) {
        row = block >> 2;
        column = block & 3;
        block_x = 0.5f * -pool_layout[POOL_FIRST_X];
        block_y = 0.5f * -pool_layout[POOL_FIRST_Y];
        left = block_x * (f32)column;
        top = block_y * (f32)row;
        bottom = top + block_y;
        right = left + block_x;
        offsets[0][1] = top;
        offsets[0][0] = left;
        offsets[1][1] = top;
        offsets[1][0] = right;
        offsets[2][0] = left;
        offsets[2][1] = bottom;
        offsets[3][0] = right;
        offsets[3][1] = bottom;
        x = tile->x + pool_layout[POOL_FIRST_X];
        y = tile->y + pool_layout[POOL_FIRST_Y];
        corners[0][0] = x + offsets[2][0];
        corners[0][1] = y + offsets[0][1];
        corners[0][2] = tile->z;
        corners[0][3] = 1.0f;
        corners[1][0] = x + offsets[1][0];
        corners[1][1] = y + offsets[1][1];
        corners[1][2] = tile->z;
        corners[1][3] = 1.0f;
        corners[2][0] = corners[0][0];
        corners[2][1] = y + offsets[2][1];
        corners[2][2] = tile->z;
        corners[2][3] = 1.0f;
        corners[3][0] = corners[1][0];
        corners[3][1] = corners[2][1];
        corners[3][2] = tile->z;
        corners[3][3] = 1.0f;
        near_bits = 0;
        far_bits = 0;
        for (i = 0; i < 4; i++) {
            FastVecSub(near_clip, corners[i], camera_pos);
            FastVecScale(far_clip, near_clip, 1024.0f);
            FastVecScale(near_clip, near_clip, 1024.0f);
            transform_vector(far_clip, far_clip, VIEW_TO_FAR_CLIP);
            transform_vector(near_clip, near_clip, VIEW_TO_CLIP);
            far_bits = (far_bits << 8) | is_vector_outside_clip(far_clip);
            near_bits = (near_bits << 8) | is_vector_outside_clip(near_clip);
        }
        if (clip == 1) {
            if (ALL_OUTSIDE(near_bits, 1))
                return;
            if (ALL_OUTSIDE(near_bits, 2))
                return;
            if (ALL_OUTSIDE(near_bits, 4))
                return;
            if (ALL_OUTSIDE(near_bits, 8))
                return;
            if (far_bits == 0)
                clip = 0;
            if (ALL_OUTSIDE(near_bits, 32))
                return;
        } else {
            if (ALL_OUTSIDE(near_bits, 1))
                return;
            if (ALL_OUTSIDE(near_bits, 2))
                return;
            if (ALL_OUTSIDE(near_bits, 4))
                return;
            if (ALL_OUTSIDE(near_bits, 8))
                return;
            if (ALL_OUTSIDE(near_bits, 32))
                return;
            clip = 0;
        }
    }
    first_point = (block & 3) * 4 + (block >> 2) * (4 * POOL_PAD_POINTS);
    if (clip != 0) {
        clip = WATER_PROGRAM_CLIPS;
    } else {
        clip = WATER_PROGRAM;
    }
    ripple_emit_sub_block(clip, first_point);
}

/* Starts the packet that draws water: the program of VU1, its matrices and the fog. */
void build_water_render_setup_packet(void) {
    f32 to_camera[4][4];
    struct DmaTag *base;
    u8 *cursor;
    ViewParams *view;

    set_scale_matrix(to_camera, 1024.0f);
    FastVecScale(to_camera[3], camera_pos, -1024.0f);
    to_camera[3][3] = 1.0f;
    if (novalis_font_vu_state != FONT_STATE_WATER) {
        VU1_addDataRef(font_vu_program, font_vu_program_tag);
        novalis_font_vu_state = FONT_STATE_WATER;
    }
    l01_packet.tag->tag = DMA_CNT(0); /* gets its length at the end */
    l01_packet.tag->addr = 0;
    l01_packet.tag->vif0 = VIF_FLUSH;
    l01_packet.tag->vif1 = VIF_STCYCL(4, 4);
    base = l01_packet.tag;
    base[1].tag = 0;
    base[1].addr = 0;
    base[1].vif0 = 0;
    base[1].vif1 = VIF_UNPACK_V4_32(12, 932);
    multiply_matrix(base + 2, VIEW_TO_SCREEN, to_camera);
    multiply_matrix(base + 6, VIEW_TO_FAR_CLIP, to_camera);
    /* the GIF tag that the program puts before its triangles */
    base[10].tag = 0x8000;
    base[10].addr = 0x303EC000;
    base[10].vif0 = 0x412;
    view = (ViewParams *)l01_water_render_camera_state;
    *(f32 *)&base[10].vif1 = view->fog_scale;
    cursor = (u8 *)(base + 11);
    qcopy(cursor, &view->scale);
    cursor = (u8 *)(base + 12);
    qcopy(cursor, &view->offset);
    *(f32 *)&base[13].tag = view->fog_far_intensity;
    *(f32 *)&base[13].addr = view->fog_near_intensity;
    base[13].vif0 = 0;
    base[13].vif1 = 0;
    base[14].addr = VIF_OFFSET(466);
    base[14].vif0 = VIF_MSCALF(0);
    base[14].tag = VIF_BASE(0);
    base[14].vif1 = 0;
    cursor = (u8 *)(base + 15);
    l01_packet.tag->tag |= ((cursor - (u8 *)l01_packet.tag) >> 4) - 1;
    l01_packet.bytes = cursor;
    AA_BlurPass();
    l01_packet.tag->tag = DMA_REF(7);
    l01_packet.tag->addr = (u32)water_setup_dma_block;
    l01_packet.tag->vif0 = 0;
    l01_packet.tag->vif1 = VIF_DIRECT(7);
    cached_water_texture_id_gp = NO_WATER_STATE;
    cached_water_second_texture_id_gp = NO_WATER_STATE;
    water_last_alpha2 = NO_WATER_STATE;
    cached_water_alpha_1_fix_gp = NO_WATER_STATE;
    l01_packet.tag++;
}

/* Draws the tiles of a pool.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002b91c8. */
void render_water_grids(PoolTile *tile, s32 count) {
    f32 corners[4][4];
    f32 near_clip[4];
    f32 far_clip[4];
    f32 left, top, right, bottom, z;
    u32 near_bits, far_bits;
    s32 blocks;
    s32 i, j, clip;
    s32 height_index, block;
    f32 *height;
    u32 *start;
    u64 *data;

    build_water_render_setup_packet();
    i = 0;
    if (count > 0)
        do {
            PoolTile *next_tile = tile + 1;
            u16 active = tile->blocks;
            if (active == 0)
                goto next_entity;
            left = tile->x + pool_layout[POOL_FIRST_X];
            right = tile->x - pool_layout[POOL_FIRST_X];
            corners[0][0] = left;
            top = tile->y + pool_layout[POOL_FIRST_Y];
            bottom = tile->y - pool_layout[POOL_FIRST_Y];
            corners[0][1] = top;
            z = tile->z;
            corners[0][2] = z;
            corners[0][3] = 1.0f;
            corners[1][0] = right;
            corners[1][1] = top;
            corners[1][2] = z;
            corners[1][3] = 1.0f;
            corners[2][0] = left;
            corners[2][1] = bottom;
            corners[2][2] = z;
            corners[2][3] = 1.0f;
            corners[3][0] = right;
            corners[3][1] = bottom;
            corners[3][2] = z;
            corners[3][3] = 1.0f;
            near_bits = 0;
            far_bits = 0;
            for (j = 0; j < 4; j++) {
                FastVecSub(near_clip, corners[j], camera_pos);
                FastVecScale(far_clip, near_clip, 1024.0f);
                FastVecScale(near_clip, near_clip, 1024.0f);
                transform_vector(far_clip, far_clip, VIEW_TO_FAR_CLIP);
                transform_vector(near_clip, near_clip, VIEW_TO_CLIP);
                far_bits = (far_bits << 8) | is_vector_outside_clip(far_clip);
                near_bits = (near_bits << 8) | is_vector_outside_clip(near_clip);
            }
            if (ALL_OUTSIDE(near_bits, 1))
                goto next_entity;
            if (ALL_OUTSIDE(near_bits, 2))
                goto next_entity;
            if (ALL_OUTSIDE(near_bits, 4))
                goto next_entity;
            if (ALL_OUTSIDE(near_bits, 8))
                goto next_entity;
            if (ALL_OUTSIDE(near_bits, 32))
                goto next_entity;

            ripple_heights_to_scratchpad((void *)SCRATCHPAD, tile->height[ripple_draw_buffer]);
            ripple_shade_vertices(tile);
            build_pool_tile_vertices(tile);
            scroll_pool_texture(tile);
            if (tile->flat_edges & POOL_FLAT_FIRST_ROW) {
                height = &POOL_PAD_PLACES[2];
                for (height_index = 16; height_index >= 0; height_index--, height += 3)
                    *height = tile->z;
            }
            if (tile->flat_edges & POOL_FLAT_LAST_COLUMN) {
                height = &POOL_PAD_PLACES[16 * 3 + 2];
                for (height_index = 16; height_index >= 0; height_index--, height += POOL_PAD_POINTS * 3)
                    *height = tile->z;
            }
            if (tile->flat_edges & POOL_FLAT_LAST_ROW) {
                height = &POOL_PAD_PLACES[16 * POOL_PAD_POINTS * 3 + 2];
                for (height_index = 16; height_index >= 0; height_index--, height += 3)
                    *height = tile->z;
            }
            if (tile->flat_edges & POOL_FLAT_FIRST_COLUMN) {
                height = &POOL_PAD_PLACES[2];
                for (height_index = 16; height_index >= 0; height_index--, height += POOL_PAD_POINTS * 3)
                    *height = tile->z;
            }
            clip = (far_bits & ANY_CLIP_SIDE) != 0;
            if (!clip) {
                clip = 2;
                if (!(near_bits & ANY_CLIP_SIDE))
                    clip = 0;
            }
            blocks = tile->blocks;
            if (tile->texture != cached_water_texture_id_gp ||
                tile->second_texture != cached_water_second_texture_id_gp || tile->second_alpha != water_last_alpha2 ||
                tile->alpha != cached_water_alpha_1_fix_gp) {
                l01_packet.words[0] = DMA_CNT(5);
                l01_packet.words[1] = 0;
                l01_packet.words[2] = VIF_FLUSH;
                l01_packet.words[3] = VIF_DIRECT(5);
                start = l01_packet.words;
                l01_packet.words += 4;
                data = (u64 *)(start + 4);
                data[0] = 0x4000000000008001ULL; /* GIF tag: four registers with their numbers */
                data[1] = 0xeeee;
                data[2] = ((u64)tile->alpha << 32) | GS_BLEND_MIX_FIXED;
                data[3] = GS_REG_ALPHA;
                data[4] = ((u64)tile->second_alpha << 32) | GS_BLEND_MIX_FIXED;
                data[5] = GS_REG_ALPHA_2;
                data[6] = GetEffectTex(tile->second_texture);
                data[7] = GS_REG_TEX0;
                data[8] = GetEffectTex(tile->texture);
                data[9] = GS_REG_TEX0_2;
                l01_packet.words = start + 24;
                {
                    u32 texture_id = tile->texture;
                    u32 second_texture_id = tile->second_texture;
                    cached_water_texture_id_gp = texture_id;
                    cached_water_second_texture_id_gp = second_texture_id;
                }
                water_last_alpha2 = tile->second_alpha;
                cached_water_alpha_1_fix_gp = tile->alpha;
            }
            for (block = 0; block < 16; block++, blocks = (s32)blocks >> 1) {
                if (blocks & 1)
                    draw_pool_tile_block(tile, block, clip);
            }
        next_entity:
            i++;
            tile = next_tile;
        } while (i < count);
    l01_packet.words[0] = DMA_CNT(0);
    l01_packet.words[1] = 0;
    l01_packet.words[2] = VIF_FLUSHA;
    l01_packet.words[3] = 0;
    l01_packet.words += 4;
}

/* Takes the hero along a path and back: it starts when they get on it, or when they are nearer to the other end.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002b8c08.c, FUN_L01_002b9eb0. */
void novalis_elevator_update(Moby *moby) {
    NovalisElevatorVars *vars = (NovalisElevatorVars *)moby->pvars;
    char *hero;
    LevelPath *path;
    float old_pos[4], delta[4], tmp[4];
    int works = 0;
    if (vars->path == -1) {
        return;
    }
    path = (LevelPath *)novalis_paths[vars->path];
    if (vars->show_volume != -1) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->show_volume) == 0) {
            moby->update_dist = 255;
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            return;
        }
        if (vars->show_volume != -1 && is_point_in_cuboid(&g_hero.motion.pos, vars->show_volume)) {
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            moby->collision = moby->pclass->collision;
            vars->show_volume = -1;
        }
    }
    if (vars->start_volume != -1) {
        unsigned short id;
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->start_volume) ||
            novalis_checkpoint_level_state.mobys.killed[(short)(id = moby->save_id)] != 0 || SAVED_AS_KILLED(id)) {
            if (vars->start_volume != -1) {
                level_moby_killed[g_current_level_index][(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
                moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
                vars->start_volume = -1;
            }
            works = 1;
        }
    } else {
        works = 1;
    }
    qcopy(old_pos, &moby->pos);
    FastDecTimer(&vars->wait_timer);
    if (moby->state == 0) {
        float at_end;
        Vec4A *first;
        vars->info.weight = 4;
        vars->info.flags = MOBY_INFO_LEDGE | 4;
        *(int *)&vars->info.health = 0;
        vars->info.kind = 0;
        at_end = 0.0f;
        if ((moby->command = vars->start_command) == ELEVATOR_AT_END) {
            at_end = 1.0f;
        }
        vars->progress = at_end;
        first = path->points;
        qcopy(&moby->pos,
              truncate_float_to_s32(at_end) ? (char *)first + (path->count - 1) * sizeof(path->points[0]) : first);
        vars->wait_timer = 0;
        vars->step.i = 0;
        vars->rise.i = 0;
        moby->state = 1;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        vars->sound = -1;
    }
    switch (moby->command) {
        case ELEVATOR_AT_END:
            if (works) {
                float to_end;
                if ((vars->hero_left != 0 && is_hero_on_moby(moby)) ||
                    (to_end = fast_vec_dist(&g_hero.motion.pos, &path->points[path->count - 1]),
                     fast_vec_dist(&g_hero.motion.pos, path->points) < to_end)) {
                    moby->command = ELEVATOR_MOVES;
                    vars->max_step = -1.0f / multiply_global_factor(vars->travel_time * 60.0f);
                    vars->hero_left = 0;
                }
            }
            break;
        case ELEVATOR_AT_START:
            if (works) {
                float to_start;
                if ((vars->hero_left != 0 && is_hero_on_moby(moby)) ||
                    (to_start = fast_vec_dist(&g_hero.motion.pos, path->points),
                     fast_vec_dist(&g_hero.motion.pos, &path->points[path->count - 1]) < to_start)) {
                    moby->command = ELEVATOR_MOVES;
                    vars->max_step = 1.0f / multiply_global_factor(vars->travel_time * 60.0f);
                    vars->hero_left = 0;
                }
            }
            break;
        case ELEVATOR_MOVES:
            if (vars->hero_can_jump == 0 && is_hero_on_moby(moby)) {
                Hero *hero_ = &g_hero;
                hero_->jump_lock_timer = 4;
                hero_->carried_timer = 4;
            }
            if (vars->wait_timer != 0 ||
                (vars->rise.f < 0.0f && vec_distance_xy(&moby->pos, hero = (char *)&g_hero.motion.pos) < 2.83f &&
                 absolute_float(((Hero *)(hero -= 128))->motion.pos.f[2] - moby->pos.z) < 4.0f &&
                 moby->pos.z - ((Hero *)hero)->motion.pos.f[2] > 0.9f)) {
                int voice;
                if (vars->wait_timer == 0) {
                    vars->wait_timer = scale_ticks(30);
                }
                voice = vars->sound;
                vars->step.i = 0;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != 0) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->sound = -1;
            } else {
                int point;
                float along, whole;
                Vec4A *from;
                if (!voice_is_playing(moby, vars->sound)) {
                    vars->sound = Moby_PlaySound_r(0, 4, moby);
                }
                vars->step.f += vars->max_step * g_frame_time;
                if (absolute_float(vars->step.f) > absolute_float(vars->max_step)) {
                    vars->step.f = vars->max_step;
                }
                vars->progress = vars->progress + vars->step.f;
                if (0.5f < absolute_float(vars->progress - 0.5f)) {
                    int voice;
                    if (0.0f < vars->max_step) {
                        moby->command = ELEVATOR_AT_END;
                        vars->progress = 1.0f;
                    } else {
                        moby->command = ELEVATOR_AT_START;
                        vars->progress = 0.0f;
                    }
                    vars->step.i = 0;
                    vars->wait_timer = scale_ticks(15);
                    voice = vars->sound;
                    if (voice != -1) {
                        VoicePoolRow *row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != 0) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->sound = -1;
                }
                along = IntToFloat(path->count - 1);
                point = truncate_float_to_s32(along * vars->progress);
                along = IntToFloat(path->count - 1);
                whole = IntToFloat(point);
                along *= vars->progress;
                along -= whole;
                if (point == path->count - 1) {
                    qcopy(&moby->pos, &path->points[point]);
                } else {
                    from = &path->points[point];
                    FastVecSub(tmp, &path->points[point + 1], from);
                    FastVecScale(tmp, tmp, along);
                    FastVecAdd(&moby->pos, tmp, from);
                }
                vars->rise.f = moby->pos.z - old_pos[2];
            }
            break;
    }
    FastVecSub(delta, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, delta, &moby->rot, &moby->rot);
    if (!is_hero_on_moby(moby)) {
        if (2.0f < vec_distance_xy(&moby->pos, &g_hero.motion.pos)) {
            if (vars->wait_timer == 0) {
                vars->hero_left = 1;
            }
        }
    }
}

LINKER_REMNANT("asm/overlays", func_L01_002C05B8);

/* Sparks at the place of the last collision, thrown back to the camera. */
void spawn_collision_particle_bursts(void) {
    float direction[4];
    float pos[4];
    float pitch;
    int i;
    FastVecSub(direction, camera_pos, &novalis_coll_hit_point);
    pitch = -fast_atan2(vector_length_xy(direction), direction[2]);
    fast_atan2(direction[0], direction[1]); /* not used */
    for (i = 19; i >= 0; i--) {
        float angle_x, angle_y;
        angle_x = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        angle_y = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        BuildSphericalOffset(direction, 0.2f, angle_y, angle_x);
        FastVecScale(pos, direction, random_float_between(1.0f, 3.0f));
        FastVecAdd(pos, pos, &novalis_coll_hit_point);
        spawn_streak_particle((char *)pos, (char *)direction);
    }
    for (i = 9; i >= 0; i--) {
        float angle_x, angle_y;
        pos[0] = novalis_coll_hit.point.f[0] + randf_sym(0.0f, 0.1f);
        pos[1] = novalis_coll_hit.point.f[1] + randf_sym(0.0f, 0.1f);
        pos[2] = novalis_coll_hit.point.f[2] + randf_sym(0.0f, 0.1f);
        angle_x = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        angle_y = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        BuildSphericalOffset(direction, 0.05f, angle_y, angle_x);
        spawn_spark_particle(pos, direction, 0x4F007FFF, 0x1FFFFFFF,
                             random_int_between(scale_ticks(10), scale_ticks(20)), 1, 20000.0f);
    }
}

/* A thing that always shows its front to the camera. It flies until it hits something or its time is over, and then
   fades.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002c7530. */
void billboard_projectile_update(Moby *moby) {
    BillboardVars *vars = (BillboardVars *)moby->pvars;
    char *camera = camera_pos;
    HitInfo hit;
    float normal[4];
    float distance;

    distance = vec_distance_xy(camera, &moby->pos);
    camera -= 320; /* KEPT: from the start of the camera, for the registers */
    moby->rot.y = -fast_atan2(distance, ((Vec4 *)(camera + 320))->f[2] - moby->pos.z);
    moby->rot.z =
        fast_atan2(((Vec4 *)(camera + 320))->f[0] - moby->pos.x, ((Vec4 *)(camera + 320))->f[1] - moby->pos.y);
    moby->rot.x = FastAddRots(moby->rot.x, vars->roll_speed);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    switch (moby->state) {
        case BILLBOARD_FLIES:
            spawn_attached_particle(moby_motion_particle_random_sign_base_gp, moby);
            vec_scale_to_length(normal, &vars->velocity, 1.0f);
            make_hit_descriptor(&hit, moby, 0, 0.0f, normal);
            if (coll_sphere_mobys(moby_motion_collision_radius_gp, &moby->pos, 0x10, (void *)vars->no_hit_moby, &hit) &&
                !noop_callback_l(moby)) {
                CollisionHit *contact = &novalis_coll_hit;
                if (contact->moby != 0)
                    PostHitMessage_v(1.0f, (Moby *)contact->moby, moby, HIT_FROM_MOBY | 1, &contact->point, normal);
                ((void (*)(void *))spawn_collision_particle_bursts)(moby);
                goto remove;
            }
            if (fast_dec_timer(&vars->timer)) {
                vars->timer = scale_ticks(30);
                moby->state = BILLBOARD_FADES;
                if (vars->unk10 != 0)
                    vars->unk10 = 0;
            }
            break;
        case BILLBOARD_STILL:
            break;
        case BILLBOARD_FADES:
            if (fast_dec_timer(&vars->timer)) {
            remove:
                DeleteMoby(moby);
            } else {
                int duration = scale_ticks(30);
                moby->alpha = truncate_float_to_s32((float)vars->timer * (127.0f / (float)duration));
            }
            break;
    }
}

/* Two bolt cranks of Novalis open a place in the menu (the two bytes menu_item_enabled_0 and 1, assumed) when they
   are done. */
void set_novalis_bolt_crank_completion_flags(Moby *moby) {
    int level = g_current_level_index;
    if (level != LEVEL_NOVALIS)
        return;
    if ((short)moby->save_id == 52 && moby->oclass == MOBY_CLASS_BOLT_CRANK && moby->state == CRANK_DONE) {
        menu_item_enabled_0 = level;
    }
    level = g_current_level_index;
    if (level == LEVEL_NOVALIS && (short)moby->save_id == 53 && moby->oclass == MOBY_CLASS_BOLT_CRANK &&
        moby->state == CRANK_DONE) {
        g_menu_item_enabled_1 = level;
    }
}

/* As level_moby_killed[g_current_level_index][id >> 5], in the order that the code needs. */
#define KILLED_BITS(id) \
    (*(int *)(VIA_BASE(level_moby_killed) + (((short)(id) >> 5) * 4 + (g_current_level_index << 8))))

/* KEPT: the address of the hero has to go through a register here. */
static inline Hero *the_hero(void) {
    return (Hero *)VIA_BASE(g_hero);
}

/* A bolt crank: the hero grabs it and walks round it with the stick, until it is turned all the way. Then it sinks in
   the ground, and what belongs to it is on (Moby.save_id, or a mission that ends). When the hero lets it go before,
   it turns back by itself. */
void bolt_crank_update(Moby *moby) {
    BoltCrankVars *vars = (BoltCrankVars *)moby->pvars;
    float camera_matrix[16];
    float stick[4], step[4], forward[4];
    Vec4 camera_rot, place;
    float to_place[4], gap;
    float distance, turn_error, yaw, new_yaw, old_yaw, height, max_speed, hero_z;
    int save_id, no_enemy_near;
    Moby *other;

    if (vars == 0) {
        moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(360));
        return;
    }

    if (the_hero()->state.current != HERO_STATE_CRANK) {
        if (moby->state == CRANK_TURNS) {
            moby->state = CRANK_WAITS;
            if (novalis_camera_moby == 0) {
                return;
            }
            jet_end_mount(4);
            return;
        }
    }
    switch (moby->state) {
        case CRANK_STARTS:
            vars->top = moby->pos.z;
            moby->state = CRANK_WAITS;
            goto done;
        case CRANK_WAITS: {
            save_id = moby->save_id;
            if (novalis_checkpoint_level_state.mobys.killed[(short)save_id] != 0 ||
                ((KILLED_BITS(save_id) >> (save_id & 0x1F)) & 1)) {
                moby->pos.z = moby->pos.z - 0.5f;
                moby->state = CRANK_DONE;
                vars->progress = 1.0f;
                goto done;
            }
            distance = vec_distance_xy(&moby->pos, VIA_BASE(hero_pos));
            if (distance < 1.75f) {
                if (the_hero()->vehicle_mode == 0) {
                    yaw = fast_atan2(moby->pos.x - the_hero()->motion.pos.f[0],
                                     moby->pos.y - the_hero()->motion.pos.f[1]);
                    turn_error = FastDiffRots(the_hero()->motion.rot.f[2], yaw);
                    if (turn_error < DEG(90)) {
                        height = absolute_float((the_hero()->motion.pos.f[2] - 0.3f) - moby->pos.z);
                        if (height < 0.2f && the_hero()->items[0].item_id == ITEM_WRENCH &&
                            the_hero()->items[0].moby != 0) {
                            int r = pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0);
                            if (r != 0 && (unsigned int)scale_ticks(30) < (unsigned int)vars->idle_frames &&
                                moby->pos.z == vars->top) {
                                if (vars->progress < 1.0f) {
                                    no_enemy_near = 1;
                                    vars->idle_frames = 0;
                                    bolt_crank_radial_correction_step_gp = 0.0f;
                                    for (other = novalis_moby_list; other != 0; other = other->next) {
                                        if (other->flags & MOBY_IS_TARGET) {
                                            if (vec_distance_xy(&moby->pos, &other->pos) < 3.25f) {
                                                no_enemy_near = 0;
                                                break;
                                            }
                                        }
                                    }
                                    if (no_enemy_near == 0) {
                                        goto done;
                                    }
                                    l01_hero_set_state(HERO_STATE_CRANK, 1);
                                    jet_mount(camera_pos, camera_pos + 0x10, 3, scale_ticks(180), 0);
                                    set_camera_rotation(&camera_points[vars->camera_cuboid].rot);
                                    set_camera_position(&camera_points[vars->camera_cuboid].pos);
                                    set_camera_5_track_acceleration_yz(vars->camera_accel_y, vars->camera_accel_z);
                                    moby->state = CRANK_TURNS;
                                    vars->fall_speed.i = 0;
                                    vars->angle = vars->progress * (vars->turns * DEG(360));
                                    goto done;
                                }
                            }
                        }
                    }
                }
            }
            if (vars->progress < 1.0f) {
                vars->idle_frames = vars->idle_frames + 1;
                ApproachValue(&vars->progress, 0.0f, 1.0f / (float)scale_ticks(60));
                if (0.0f < vars->progress) {
                    moby->rot.z = FastSubRots(moby->rot.z, vars->turns * DEG(360) / (float)scale_ticks(60));
                }
                moby->pos.z = moby->pos.z + g_frame_time * 0.5f;
                if (vars->top <= moby->pos.z) {
                    moby->pos.z = vars->top;
                }
            } else {
                if (vars->hero_may_stay == 0) {
                    goto done;
                }
                if (vars->checkpoint != -1 &&
                    ((unsigned char *)saved_mission_state)[moby->mission + (g_current_level_index << 4)] != 255) {
                    record_moby_context_bytes(vars, 4, moby, 2, novalis_saved_moby_bytes);
                    jet_clear_persistent(moby->mission);
                    if (vars->checkpoint != -1) {
                        LevelCuboid *start = &camera_points[vars->checkpoint];
                        set_checkpoint(&start->pos, &start->rot);
                    }
                }
                moby->pos.z = moby->pos.z - g_frame_time * 0.5f;
                {
                    float g2 = vars->top - 0.5f;
                    if (moby->pos.z <= g2) {
                        moby->pos.z = g2;
                    }
                }
            }
            goto done;
        }
        case CRANK_OFF:
            goto done;
        case CRANK_TURNS:
            place.q = 0;
            place.f[2] = novalis_player_camera_yaw;
            camera_rot = place;
            old_yaw = fast_atan2(the_hero()->motion.pos.f[0] - moby->pos.x, the_hero()->motion.pos.f[1] - moby->pos.y);
            {
                if ((pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0) != 0 &&
                     scale_ticks(60) < the_hero()->state_timer) ||
                    vars->progress == 1.0f) {
                    l01_hero_set_state(HERO_STATE_IDLE, 1);
                    if (vars->hero_may_stay != 0) {
                        moby->state = CRANK_WAITS;
                    } else if (vars->progress == 1.0f) {
                        record_moby_context_bytes(vars, 4, moby, 2, novalis_saved_moby_bytes);
                        moby->state = CRANK_SINKS;
                        KILLED_BITS(moby->save_id) |= 1 << (moby->save_id & 0x1F);
                        moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
                        Moby_PlaySound_r(0, 0, moby);
                        if (vars->checkpoint != -1 &&
                            ((unsigned char *)saved_mission_state)[moby->mission + (g_current_level_index << 4)] !=
                                255) {
                            record_moby_context_bytes(vars, 4, moby, 2, novalis_saved_moby_bytes);
                            jet_clear_persistent(moby->mission);
                            if (vars->checkpoint != -1) {
                                LevelCuboid *start = &camera_points[vars->checkpoint];
                                set_checkpoint(&start->pos, &start->rot);
                            }
                        }
                    }
                    jet_end_mount(4);
                    return;
                }
            }
            stick[1] = -the_hero()->stick_x;
            stick[0] = -the_hero()->stick_y;
            distance = vector_length_xy(stick);
            if (1.0f < distance) {
                divide_vector_xyz(stick, stick, distance);
            }
            euler_to_matrix(camera_matrix, &camera_rot);
            transform_vector(stick, stick, camera_matrix);
            forward[0] = FastCos(the_hero()->moby->rot.z);
            forward[1] = FastSin(the_hero()->moby->rot.z);
            forward[2] = 0.0f;
            distance = FastVecDot(forward, stick);
            {
                float c = g_frame_time_sq * 5.5f;
                float t = distance - vars->speed;
                if (c < t)
                    t = c;
                if (t < -c)
                    t = -c;
                max_speed = g_frame_time * 3.7f;
                vars->speed = vars->speed + t;
            }
            if (max_speed < vars->speed)
                vars->speed = max_speed;
            if (vars->speed < 0.0f)
                vars->speed = 0.0f;
            if (absolute_float(vars->speed) < g_frame_time_sq * 5.5f * 0.25f)
                vars->speed = 0.0f;
            vec_scale_to_length(step, forward, vars->speed);

            if (the_hero()->anim_flags & MOBY_ANIM_LOOPED) {
                if (the_hero()->moby->next_seq == HERO_ANIM_CRANK) {
                    set_hero_animation(CRANK_HERO_STANDS, 0, (float)scale_ticks(7));
                }
            }
            if (the_hero()->moby->next_seq != HERO_ANIM_CRANK) {
                if (the_hero()->anim_changing == 0) {
                    if (the_hero()->moby->seq == CRANK_HERO_WALKS && absolute_float(vars->speed) == 0.0f) {
                        set_hero_animation(CRANK_HERO_STANDS, 0, (float)scale_ticks(14));
                    } else {
                        if (the_hero()->moby->seq == CRANK_HERO_STANDS) {
                            if (0.0f < vars->speed) {
                                set_hero_animation(CRANK_HERO_WALKS, 0, (float)scale_ticks(14));
                            }
                        } else if (the_hero()->moby->seq == CRANK_HERO_WALKS &&
                                   g_frame_time * 3.7f * 0.6f < vars->speed) {
                            set_hero_animation(CRANK_HERO_RUNS, 0, (float)scale_ticks(14));
                        } else if (the_hero()->moby->seq == CRANK_HERO_RUNS &&
                                   vars->speed < g_frame_time * 3.7f * 0.4f) {
                            set_hero_animation(CRANK_HERO_WALKS, 0, (float)scale_ticks(16));
                        }
                    }
                }
            }

            {
                Hero *hero = the_hero();
                hero_z = hero->motion.pos.f[2];
                FastVecAdd(&hero->motion.pos, &hero->motion.pos, step);
                new_yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
                step[0] = FastCos(new_yaw) * 1.05f;
                step[1] = FastSin(new_yaw) * 1.05f;
                step[2] = 0.0f;
                FastVecAdd(&place, &moby->pos, step);
                FastVecSub(to_place, &place, &hero->motion.pos);
                to_place[2] = 0.0f;
                distance = vector_length_xy(to_place);
                gap = -distance;
                Spring(&gap, &bolt_crank_radial_correction_step_gp, 0.0f, g_frame_scale_sq * 0.015f,
                       g_frame_scale_sq * 0.3f, g_frame_time * 7.0f);
                vec_scale_to_length(to_place, to_place, bolt_crank_radial_correction_step_gp);
                FastVecAdd(&hero->motion.pos, &hero->motion.pos, to_place);
                hero->motion.pos.f[2] = hero_z;
                if (gCheats[CHEAT_MIRRORED_HERO]) {
                    hero->motion.move_yaw = FastAddRots(-DEG(90), new_yaw);
                } else {
                    hero->motion.move_yaw = FastAddRots(DEG(90), new_yaw);
                }
            }
            step_angle_toward_target_v(&((Hero *)VIA_BASE(g_hero))->motion.rot.f[2], the_hero()->motion.move_yaw, 0,
                                       g_frame_time * DEG(360));
            vars->fall_speed.f = vars->fall_speed.f + g_frame_time_sq * 9.8f;
            the_hero()->motion.pos.f[2] = the_hero()->motion.pos.f[2] - (vars->fall_speed.f - 2.0f);
            height = probe_ground_height(VIA_BASE(hero_pos), 0, 0.5f);
            the_hero()->motion.pos.f[2] = the_hero()->motion.pos.f[2] - 2.0f;
            if (the_hero()->motion.pos.f[2] < height) {
                the_hero()->motion.pos.f[2] = height;
                vars->fall_speed.i = 0;
            }
            if (the_hero()->moby->next_seq != HERO_ANIM_CRANK) {
                float hi = DEG(60);
                float lo = FastAddRots(DEG(15), new_yaw);
                step_angle_toward_target_v(&moby->rot.z, lo, 0, g_frame_time * DEG(180));
                if (hi < FastSubRots(moby->rot.z, lo)) {
                    moby->rot.z = FastSubRots(moby->rot.z, hi);
                } else if (FastSubRots(moby->rot.z, lo) < -DEG(60)) {
                    moby->rot.z = FastAddRots(moby->rot.z, hi);
                }
            }
            yaw = FastDiffRots(new_yaw, old_yaw);
            vars->angle = vars->angle + yaw;
            vars->progress = vars->angle / (vars->turns * DEG(360));
            if (1.0f < vars->progress)
                vars->progress = 1.0f;
            if (vars->progress < 0.0f)
                vars->progress = 0.0f;
            FastMemZero16(&((Hero *)VIA_BASE(g_hero))->motion.velocity, 144);
            goto done;
        case CRANK_SINKS:
            moby->pos.z = moby->pos.z - g_frame_time * 0.5f;
            {
                float g2 = vars->top - 0.5f;
                if (moby->pos.z <= g2) {
                    moby->pos.z = g2;
                    moby->state = CRANK_DONE;
                    vars->progress = 1.0f;
                }
            }
            goto done;
        case CRANK_DONE:
            vars->progress = 1.0f;
            goto done;
    }
done:
    set_novalis_bolt_crank_completion_flags(moby);
}

/* A case that sells a gold weapon, and the weapon in it: the hero talks to it like to a person.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002e1ac0. */
void gold_weapon_case_update(Moby *moby) {
    GoldCaseVars *vars = (GoldCaseVars *)moby->pvars;
    s32 item;
    ItemPrice *price;

    if (vars != 0 && vars->slot != -1 && ((vars->slot ^ 1) & 1) && challenge_mode_count == 0) {
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case GOLD_CASE_STARTS:
            if (moby->oclass != MOBY_CLASS_GOLD_WEAPON_CASE) {
                moby->state = GOLD_CASE_IS_WEAPON;
            } else if (gold_weapon_purchased[gold_weapon_case_item_ids_by_slot[vars->slot]] != 0 ||
                       DialogRequest_Init(moby, vars) == -1) {
                moby->state = GOLD_CASE_SOLD;
            } else {
                moby->state = GOLD_CASE_SELLS;
            }
            break;
        case GOLD_CASE_SELLS:
            vars->talk_distance = 1.9f;
            Npc_TryStartDialog(moby, vars);
            if (vars->answer == 2) {
                gold_weapon_purchased[gold_weapon_case_item_ids_by_slot[vars->slot]] = 1;
                moby->state = GOLD_CASE_SAVES;
                item = gold_weapon_case_item_ids_by_slot[vars->slot];
                price = &l01_gold_weapon_case_item_prices[item];
                gBolts -= price->bolts;
                initialize_vendor_screen(moby, item, price);
            }
            break;
        case GOLD_CASE_SOLD:
            break;
        case GOLD_CASE_SAVES:
            if (novalis_game_mode_r == 0) {
                memcard_Save(0, -1);
                moby->state = GOLD_CASE_SOLD;
            }
            break;
        case GOLD_CASE_IS_WEAPON:
            if (gold_weapon_purchased[gold_weapon_case_item_ids_by_slot[vars->slot]] != 0) {
                DeleteMoby(moby);
            }
            break;
    }
}

/* Where the sand mouse goes when the hero calls it: one unit beside the hero. */
void compute_sand_mouse_approach_target(int unused, void *out) {
    Vec4 side;
    Hero *hero = &g_hero;
    vec_scale_to_length(&side, &hero->moby->rot_row1, 1.0f);
    FastVecAdd(out, &side, &hero->motion.pos);
}

/* Where it flies while it follows the hero: beside and above them. When it has an enemy it goes 1 higher, else it goes
   near the ground. */
void compute_sand_mouse_follow_target(Moby *moby, SandMouseVars *vars) {
    Vec4 side;
    Vec4 up;
    Hero *hero = &g_hero;
    vec_scale_to_length(&side, &hero->moby->rot_row1, 1.1f);
    vec_scale_to_length(&up, &hero->moby->rot_row2, 1.0f);
    FastVecAdd(&vars->target, &side, &up);
    FastVecAdd(&vars->target, &vars->target, &hero->motion);
    if (*(int *)&vars->enemy == 0) {
        if (probe_vertical_ground_collision(&vars->target, (int)moby, 0, sand_mouse_follow_ground_probe_up_distance,
                                            2.0f)) {
            vars->target.f[2] = novalis_coll_hit_point_z;
        }
    } else {
        vars->target.f[2] = vars->target.f[2] + 1.0f;
    }
}

/* A frame of SAND_MOUSE_FALLS. BUG: it makes the x and y of its place smaller, where its velocity was meant (assumed).

   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002e3208. */
s32 update_sand_mouse_fall_motion(Moby *moby, SandMouseVars *vars) {
    f32 slower;

    vars->velocity.f[2] -= g_frame_time_sq * 29.7f;
    slower = frame_scale * -0.050000012f + 1.0f;
    vars->velocity.f[0] *= slower;
    vars->velocity.f[1] *= slower;
    return move_moby_with_collision_integer_radius_r(moby, &vars->velocity, sand_mouse_move_ctl.walk.radius, 0, 0.3f,
                                                     sand_mouse_move_ctl.walk.pos_height);
}

/* The creature that the sand mouse shoots at: the one with the smallest angle from the way it looks, times its
   distance. `yaw_limit` and `pitch_limit` are how far from there it may be, or the two near ones when it is nearer
   than `near`. Nothing may be between them, but for the hero and other creatures. */
void *select_sand_mouse_spawn_target(void *shooter, void *muzzle, void *aim_rot, float yaw_limit, float pitch_limit,
                                     float range, float near, float near_yaw_limit, float near_pitch_limit) {
    float place[4];
    Moby *best = 0;
    float best_score = 1.0e9f;
    Moby *moby;
    for (moby = novalis_moby_list; moby != 0; moby = moby->next) {
        CollisionHit *hit = &novalis_coll_hit;
        Hero *hero = &g_hero;
        float *health;
        int type;
        float distance, score, pitch;
        if (moby->draw_dist == 0)
            continue;
        health = (float *)get_moby_target_info_lvl(moby);
        if (!(moby->flags & MOBY_IS_TARGET) || moby == 0 || moby->pclass == 0)
            continue;
        type = moby->pclass->type;
        if (type != MOBY_TYPE_CREATURE || health == 0 || !(0.0f < *health))
            continue;
        distance = fast_vec_dist(muzzle, &moby->pos);
        if (!(distance < range))
            continue;
        qcopy(place, &moby->pos);
        place[2] += 0.4f;
        score = FastDiffRots(((float *)aim_rot)[2],
                             fast_atan2(place[0] - ((float *)muzzle)[0], place[1] - ((float *)muzzle)[1]));
        score = score * score;
        if (!(score < yaw_limit * yaw_limit)) {
            if (!(distance < near) || !(score < near_yaw_limit * near_yaw_limit))
                continue;
        }
        pitch = FastDiffRots(((float *)aim_rot)[1], fast_atan2(distance, place[2] - ((float *)muzzle)[2]));
        pitch = pitch * pitch;
        if (!(pitch < pitch_limit * pitch_limit)) {
            if (!(distance < near) || !(pitch < near_pitch_limit * near_pitch_limit))
                continue;
        }
        score *= pitch;
        score *= square_root(fast_vec_dist(muzzle, place));
        if (!(score < best_score))
            continue;
        if (coll_line(muzzle, place, 0, (int)shooter, 0)) {
            Moby *between = (Moby *)hit->moby;
            if (between == 0 || between == hero->moby || between == 0 || between->pclass == 0 ||
                between->pclass->type != type) {
                continue;
            }
        }
        best_score = score;
        best = moby;
    }
    return best;
}

/* The sand mouse aims at a creature and shoots at it when it flies high enough.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002b8c08.c, FUN_L01_002e35a8. */
void update_sand_mouse_targeted_spawning(Moby *moby, SandMouseVars *vars) {
    Vec4 muzzle;
    Vec4 aim;
    Vec4 toward;
    Moby *enemy;
    float yaw, pitch, end_yaw, end_pitch, enemy_yaw, distance;

    if (FastDecTimer(&vars->fire_timer) == 0)
        return;
    qzero(&muzzle);
    FastVecAdd(&muzzle, &muzzle, &moby->pos);
    muzzle.f[2] = muzzle.f[2] + sand_mouse_spawn_and_fallback_aim_height_offset_gp;
    enemy = select_sand_mouse_spawn_target(moby, &muzzle, &moby->rot,
                                           sand_mouse_spawn_target_yaw_limit_degrees_gp * DEG_TO_RAD,
                                           sand_mouse_spawn_target_pitch_limit_degrees_gp * DEG_TO_RAD,
                                           sand_mouse_spawn_target_range_gp, 2.0f, DEG(180), DEG(180));
    if (enemy != 0) {
        vars->enemy = enemy;
        if (hero_pos.f[2] + 1.1f < moby->pos.z) {
            enemy_yaw = fast_atan2(enemy->pos.x - moby->pos.x, enemy->pos.y - moby->pos.y);
            if (FastDiffRots(moby->rot.z, enemy_yaw) < DEG(30)) {
                if (novalis_game_mode != GAME_MODE_CUTSCENE) {
                    MobyTargetInfo *info;
                    qcopy(&aim, &enemy->pos);
                    info = get_moby_target_info_lvl(enemy);
                    if (info != 0)
                        aim.f[2] = aim.f[2] + info->aim_height;
                    else
                        aim.f[2] = aim.f[2] + sand_mouse_spawn_and_fallback_aim_height_offset_gp;
                    FastVecSub(&toward, &aim, &muzzle);
                    vec_scale_to_length(&toward, &toward, sand_mouse_spawn_offset_toward_target_distance_gp);
                    FastVecAdd(&muzzle, &muzzle, &toward);
                    yaw = fast_atan2(aim.f[0] - muzzle.f[0], aim.f[1] - muzzle.f[1]);
                    distance = vec_distance_xy(&muzzle, &aim);
                    pitch = -fast_atan2(distance, aim.f[2] - muzzle.f[2]);
                    end_yaw = fast_atan2(aim.f[0] - muzzle.f[0], aim.f[1] - muzzle.f[1]);
                    distance = vec_distance_xy(&muzzle, &aim);
                    end_pitch = -fast_atan2(distance, aim.f[2] - muzzle.f[2]);
                    spawn_sandmouse_projectile(moby, &muzzle, yaw, pitch, end_yaw, end_pitch);
                    vars->fire_timer = scale_ticks(sand_mouse_projectile_spawn_interval_frames_gp);
                    vars->shots = vars->shots + 1;
                }
            }
        }
    } else {
        *(int *)&vars->enemy = 0;
    }
}

/* Moves the sand mouse to its target, turns it to the enemy or the way it flies, and picks its animation. It stays
   away from the hero, and when it is stuck out of sight it jumps to its target. */
void update_sand_mouse_hover(Moby *moby, SandMouseVars *vars) {
    float step[4];
    float hero_distance, yaw, speed, ground, too_near;
    int touched;
    short stuck;
    Moby *enemy;

    FastVecSub(step, &vars->target, &moby->pos);
    if (moby->state == SAND_MOUSE_FADES)
        hero_distance = vec_distance_xy(&moby->pos, &vars->home);
    else
        hero_distance = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
    vec_distance_xy(&moby->pos, &vars->target);

    switch (moby->command) {
        case SAND_MOUSE_STAYS:
            yaw = fast_atan2(vars->target.f[0] - moby->pos.x, vars->target.f[1] - moby->pos.y);
            MobySpringTurn_r(moby, yaw, sand_mouse_move_ctl_turn_vel, g_frame_time_sq * DEG(660),
                             g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->anim_speed = 1.0f;
                if (moby->next_seq != RANDOM_STAND_ANIM) {
                    int anim = RANDOM_STAND_ANIM;
                    MobyBlendAnimation(moby, anim, 0, scale_ticks(20));
                }
            }
            if (1.3f < hero_distance) {
                if (moby->next_seq != SAND_MOUSE_ANIM_FLY)
                    MobyBlendAnimation(moby, SAND_MOUSE_ANIM_FLY, 0, scale_ticks(10));
                moby->command = SAND_MOUSE_FLIES;
            }
            return;
        case SAND_MOUSE_FLIES:
        case SAND_MOUSE_FLIES_3:
            break;
        default:
            goto stay;
    }

    enemy = vars->enemy;
    if (enemy == 0) {
        yaw = fast_atan2(vars->target.f[0] - moby->pos.x, vars->target.f[1] - moby->pos.y);
        MobySpringTurn_r(moby, yaw, sand_mouse_move_ctl_turn_vel, g_frame_time_sq * DEG(660),
                         g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
    } else {
        yaw = fast_atan2(enemy->pos.x - moby->pos.x, enemy->pos.y - moby->pos.y);
        MobySpringTurn_r(moby, yaw, sand_mouse_move_ctl_turn_vel,
                         hover_target_yaw_spring_strength_degrees_gp * DEG_TO_RAD * g_frame_time_sq,
                         hover_target_yaw_damping_degrees_gp * DEG_TO_RAD * g_frame_time_sq,
                         hover_target_yaw_turn_rate_limit_degrees_gp * DEG_TO_RAD * g_frame_time);
    }
    FastVecScale(step, step, frame_scale * 0.04f);
    FastVecSub(step, step, &vars->velocity);
    if (1.3f < hero_distance) {
        FastVecScale(step, step, g_frame_scale_sq * 0.13f);
    } else {
        FastVecScale(step, step, g_frame_scale_sq * 0.25f);
    }
    step[2] *= frame_scale * -0.100000024f + 1.0f;
    FastVecAdd(&vars->velocity, &vars->velocity, step);
    if (moby->state == SAND_MOUSE_FADES)
        clamp_vec_length(&vars->velocity, &vars->velocity, g_frame_time * 2.7f);
    touched = move_moby_with_collision_integer_radius_r(moby, &vars->velocity, sand_mouse_move_ctl.walk.radius, 0, 1.0f,
                                                        sand_mouse_move_ctl.walk.pos_height);
    speed = FastVecLength(&vars->velocity);
    if (touched != 0) {
        if (speed < 0.005f) {
            stuck = ++vars->stuck_frames;
            if (scale_ticks(20) < stuck && moby->visible == 0) {
                qcopy(&moby->pos, &vars->target);
                vars->stuck_frames = 0;
            }
        }
        ground = probe_ground_height(&moby->pos, 0, 0.5f);
        if ((touched & 2) || moby->pos.z - ground < hover_ground_animation_height_threshold_gp) {
            if (speed < 0.005f) {
                if (moby->next_seq >= SAND_MOUSE_STAND_ANIMS && moby->next_seq != RANDOM_STAND_ANIM) {
                    int anim = RANDOM_STAND_ANIM;
                    MobyBlendAnimation(moby, anim, 0, scale_ticks(10));
                }
            } else {
                goto run;
            }
        } else {
            if (moby->next_seq != SAND_MOUSE_ANIM_FLY)
                MobyBlendAnimation(moby, SAND_MOUSE_ANIM_FLY, 0, scale_ticks(7));
        }
    } else {
        ground = probe_ground_height(&moby->pos, 0, 0.5f);
        if (moby->pos.z - ground < hover_ground_animation_height_threshold_gp) {
        run:
            if (moby->next_seq != SAND_MOUSE_ANIM_RUN)
                MobyBlendAnimation(moby, SAND_MOUSE_ANIM_RUN, 0, scale_ticks(11));
        } else {
            if (moby->next_seq != SAND_MOUSE_ANIM_FLY)
                MobyBlendAnimation(moby, SAND_MOUSE_ANIM_FLY, 0, scale_ticks(7));
            vars->stuck_frames = 0;
        }
    }
    if (moby->state == SAND_MOUSE_FADES || !(hero_distance < 1.1f))
        return;
    too_near = 1.1f - hero_distance;
    yaw = fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
    vars->velocity.f[0] -= too_near * FastCos(yaw) * (g_frame_scale_sq * 0.1f);
    vars->velocity.f[1] -= too_near * FastSin(yaw) * (g_frame_scale_sq * 0.1f);
    return;
stay:
    moby->command = SAND_MOUSE_STAYS;
    if (1.3f < hero_distance)
        moby->command = SAND_MOUSE_FLIES;
}

/* The sand mouse of the Sonic Summoner. It waits in its house until the hero calls it near there, comes to them,
   follows them and shoots at creatures. After some time or enough shots it fades, and appears in front of its house
   again. */
void sand_mouse_update(Moby *moby) {
    SandMouseVars *vars;
    float place[4];
    float goal[4];
    float yaw;

    if (moby == 0) {
        return;
    }
    vars = (SandMouseVars *)moby->pvars;
    if (vars == 0) {
        return;
    }
    /* the house looks at it, or at the hero */
    if (vars->house != -1) {
        if (moby->state >= SAND_MOUSE_FOLLOWS) {
            ((SandMouseHouseVars *)novalis_mobys[vars->house].pvars)->yaw = fast_atan2(
                moby->pos.x - novalis_mobys[vars->house].pos.x, moby->pos.y - novalis_mobys[vars->house].pos.y);
        } else {
            ((SandMouseHouseVars *)novalis_mobys[vars->house].pvars)->yaw =
                fast_atan2(g_hero.motion.pos.f[0] - novalis_mobys[vars->house].pos.x,
                           g_hero.motion.pos.f[1] - novalis_mobys[vars->house].pos.y);
        }
        if (vars->house != -1) {
            novalis_mobys[vars->house].collision = 0;
        }
    }
    switch (moby->state) {
        case SAND_MOUSE_STARTS:
            qzero(&vars->target);
            qzero(&vars->velocity);
            vars->stuck_frames = 0;
            vars->timer = 0;
            if (moby->next_seq != SAND_MOUSE_ANIM_STAND) {
                MobyBlendAnimation(moby, SAND_MOUSE_ANIM_STAND, 0, scale_ticks(10));
            }
            moby->update_dist = 255;
            moby->draw_dist = 255;
            if (vars->house != -1) {
                unsigned short save_id;
                qcopy(&moby->pos, &novalis_mobys[vars->house].pos);
                moby->pos.z = moby->pos.z + 0.02f;
                if (novalis_checkpoint_level_state.mobys.killed[(short)(save_id = moby->save_id)] != 0 ||
                    SAVED_AS_KILLED(save_id)) {
                    STUB_printf(sand_mouse_already_completed_message);
                    DeleteMoby(moby);
                    return;
                }
            } else {
                STUB_printf(sand_mouse_missing_start_house_message);
                DeleteMoby(moby);
                return;
            }
            qcopy(&vars->start, &moby->pos);
            qcopy(&vars->home, &moby->pos);
            MoveCtl_Init(&sand_mouse_move_ctl);
            {
                int joint;
                float radius;
                int flag;
                rig_probe_setup(moby, 0, &joint, place, &radius, &flag);
                sand_mouse_move_ctl.walk.turn_velocity = frame_scale * 0.4f;
                sand_mouse_move_ctl.walk.max_step_down = 0.15f;
                sand_mouse_move_ctl.walk.max_step_up = 0.15f;
                sand_mouse_move_ctl.walk.speed = frame_scale * 0.01f;
                sand_mouse_move_ctl.walk.max_speed = g_frame_time * 2.7f;
                sand_mouse_move_ctl.walk.acceleration = frame_scale * 0.01f;
                sand_mouse_move_ctl.walk.radius = truncate_float_to_s32(radius * 1024.0f) + 1;
                sand_mouse_move_ctl.walk.flags |= 8;
                sand_mouse_move_ctl.walk.height = 0.3f;
                sand_mouse_move_ctl.walk.pos_height = 0.005f;
                sand_mouse_move_ctl.walk.turn_accel = g_frame_time_sq * DEG(660);
                sand_mouse_move_ctl.walk.turn_damping = g_frame_time_sq * DEG(180);
                sand_mouse_move_ctl.walk.turn_max = g_frame_time * DEG(660);
                sand_mouse_move_ctl.walk.walk_timer = scale_ticks(4);
                sand_mouse_move_ctl.walk.walk_angle = DEG(180);
            }
            moby->state = SAND_MOUSE_HIDES;
            moby->draw_dist = 0;
            break;
        case SAND_MOUSE_HIDES:
            if (gHaveHeliPack[ITEM_SONIC_SUMMONER - ITEM_HELI_PACK] != 0 &&
                g_hero.items[2].item_id == ITEM_SONIC_SUMMONER) {
                vars->shots = 0;
                vars->follow_timer = scale_ticks(sand_mouse_follow_duration_frames_gp);
                if (moby->visible != 0 && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    if (moby->next_seq != RANDOM_STAND_ANIM) {
                        MobyBlendAnimation(moby, RANDOM_STAND_ANIM, 0, scale_ticks(10));
                    }
                }
                if (vars->house != -1) {
                    if (is_point_in_cuboid(g_hero.motion.pos.f, vars->call_volume)) {
                        novalis_mobys[vars->house].command = HOUSE_LOOK_OUT;
                    } else {
                        novalis_mobys[vars->house].command = HOUSE_CLOSE;
                    }
                }
                if (g_hero.items[2].moby != 0 && g_hero.items[2].item_id == ITEM_SONIC_SUMMONER) {
                    yaw = fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
                    MobySpringTurn_r(moby, yaw, &sand_mouse_move_ctl.walk.turn_velocity, g_frame_time_sq * DEG(660),
                                     g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
                    qcopy(place, &novalis_mobys[vars->house].pos);
                    place[2] = place[2] + 0.5f;
                    qcopy(goal, g_hero.motion.pos.f);
                    goal[2] = goal[2] + 0.2f;
                    if (is_point_in_cuboid(g_hero.motion.pos.f, vars->call_volume)) {
                        if (!coll_line(place, goal, 0, (int)moby, 0) || novalis_coll_hit_moby == g_hero.moby) {
                            compute_sand_mouse_approach_target((int)moby, &vars->target);
                            if (g_hero.items[2].moby != 0 &&
                                g_hero.items[2].moby->oclass == MOBY_CLASS_SONIC_SUMMONER &&
                                g_hero.items[2].moby->state != MOBY_FREE &&
                                g_hero.items[2].moby->state != MOBY_DELETED) {
                                g_hero.items[2].moby->state = 1;
                            }
                            sand_mouse_move_ctl.moby = moby;
                            l01_hero_set_state(HERO_STATE_STAND_STILL_31, 0);
                            set_hero_animation(0, 0, (float)scale_ticks(6));
                            if (vars->house != -1) {
                                novalis_mobys[vars->house].command = HOUSE_OPEN;
                                moby->state = SAND_MOUSE_WAITS_FOR_DOOR;
                            } else {
                                moby->draw_dist = 255;
                                moby->state = SAND_MOUSE_COMES;
                            }
                        }
                    }
                }
            }
            break;
        case SAND_MOUSE_WAITS_FOR_DOOR:
            if (vars->house != -1) {
                if (novalis_mobys[vars->house].state == HOUSE_DOOR_OPEN) {
                    moby->state = SAND_MOUSE_COMES;
                    vars->timer = 0;
                    moby->draw_dist = 255;
                }
            } else {
                vars->timer = 0;
                moby->draw_dist = 255;
                moby->state = SAND_MOUSE_COMES;
            }
            break;
        case SAND_MOUSE_COMES:
            compute_sand_mouse_approach_target((int)moby, &vars->target);
            yaw = fast_atan2(vars->target.f[0] - moby->pos.x, vars->target.f[1] - moby->pos.y);
            MobySpringTurn_r(moby, yaw, &sand_mouse_move_ctl.walk.turn_velocity, g_frame_time_sq * DEG(660),
                             g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
            if ((ClassifyTargetInCone(moby, &sand_mouse_move_ctl, &vars->target, &vars->velocity) & 6) ||
                vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < 1.0f) {
                qzero(&vars->velocity);
                moby->state = SAND_MOUSE_ARRIVES;
                vars->timer = scale_ticks(120);
            }
            if (vec_distance_xy(&moby->pos, &vars->home) > 0.4f && vars->timer == 0) {
                sand_mouse_move_ctl.walk.height = 0.7f;
                if (moby->next_seq != SAND_MOUSE_ANIM_RUN) {
                    MobyBlendAnimation(moby, SAND_MOUSE_ANIM_RUN, 0, scale_ticks(3));
                }
            }
            break;
        case SAND_MOUSE_ARRIVES:
            l01_hero_set_state(HERO_STATE_IDLE, 1);
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            if (vars->house != -1) {
                novalis_mobys[vars->house].flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            moby->state = SAND_MOUSE_FOLLOWS;
            if (g_hero.items[2].moby != 0 && g_hero.items[2].moby->oclass == MOBY_CLASS_SONIC_SUMMONER &&
                g_hero.items[2].moby->state != MOBY_FREE && g_hero.items[2].moby->state != MOBY_DELETED) {
                vars->unk48 = 255;
                g_hero.items[2].moby->state = 2;
            }
            break;
        case SAND_MOUSE_FOLLOWS:
            if (g_hero.items[2].moby != 0 && g_hero.items[2].item_id == ITEM_SONIC_SUMMONER &&
                g_hero.state.control_mode != HERO_MODE_HOVERBOARD && g_hero.state.control_mode != HERO_MODE_DYING &&
                g_hero.vehicle_mode == 0 && !fast_dec_timer(&vars->follow_timer) &&
                vars->shots < sand_mouse_follow_projectile_count_limit_gp) {
                compute_sand_mouse_follow_target(moby, vars);
                update_sand_mouse_hover(moby, vars);
            } else {
                if (moby->next_seq != SAND_MOUSE_ANIM_FLY) {
                    MobyBlendAnimation(moby, SAND_MOUSE_ANIM_FLY, 0, scale_ticks(10));
                }
                qzero(&vars->velocity);
                vars->timer = sand_mouse_fade_duration_frames_gp;
                moby->state = SAND_MOUSE_FADES;
                if (vars->house != -1) {
                    novalis_mobys[vars->house].command = HOUSE_OPEN;
                }
            }
            update_sand_mouse_targeted_spawning(moby, vars);
            break;
        case SAND_MOUSE_FADES:
            if (FastDecTimer(&vars->timer)) {
                moby->alpha = 128;
                qcopy(&moby->pos, &vars->home);
                qcopy(&vars->target, &vars->home);
                qzero(&vars->velocity);
                moby->state = SAND_MOUSE_FALLS;
                moby->flags &= ~MOBY_FADES;
            } else {
                int red;
                int green;
                int blue;
                int color;
                int spin;
                int life;
                float size;
                *(VecQuad *)goal = 0;
                qcopy(place, &moby->pos);
                add_random_offset_to_vector_xyz(place, sand_mouse_fade_particle_position_jitter_gp);
                red = (func_001160D8() + 0x30) & 0x3F;
                green = (func_001160D8() + 0x20) & 0x3F;
                blue = func_001160D8() & 0x2F;
                color = red | (green << 8) | (blue << 16) | (sand_mouse_fade_particle_color_alpha_gp << 24);
                spin = func_001160D8() % 2;
                if (vars->timer & 1) {
                    spin = -spin;
                }
                life = random_int_between(sand_mouse_fade_particle_random_integer_min_gp,
                                          sand_mouse_fade_particle_random_integer_max_gp);
                size = random_float_between(sand_mouse_fade_particle_random_float_range_start_gp,
                                            sand_mouse_fade_particle_random_float_range_end_gp);
                spawn_flare_particle(place, life, color, 2, spin, goal, size, 0.001f,
                                     sand_mouse_fade_particle_time_squared_coefficient_gp * g_frame_time_sq);
                moby->flags |= MOBY_FADES;
                moby->alpha -= 128 / sand_mouse_fade_duration_frames_gp;
                moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(1440));
            }
            break;
        case SAND_MOUSE_FALLS: {
            float slower = frame_scale * -0.050000012f + 1.0f;
            vars->velocity.f[0] = vars->velocity.f[0] * slower;
            vars->velocity.f[1] = vars->velocity.f[1] * slower;
        }
            if (update_sand_mouse_fall_motion(moby, vars) & 2) {
                qzero(&vars->velocity);
                qcopy(&vars->target, &novalis_mobys[vars->house].pos);
                moby->state = SAND_MOUSE_GOES_IN;
            }
            break;
        case SAND_MOUSE_GOES_IN: {
            float z;
            int result;
            sand_mouse_move_ctl.moby = 0;
            yaw = fast_atan2(vars->target.f[0] - moby->pos.x, vars->target.f[1] - moby->pos.y);
            MobySpringTurn_r(moby, yaw, &sand_mouse_move_ctl.walk.turn_velocity, g_frame_time_sq * DEG(660),
                             g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
            z = moby->pos.z;
            result = ClassifyTargetInCone(moby, &sand_mouse_move_ctl, &vars->target, &vars->velocity);
            moby->pos.z = z;
            if (result & 4) {
                if (moby->next_seq != SAND_MOUSE_ANIM_STAND) {
                    MobyBlendAnimation(moby, SAND_MOUSE_ANIM_STAND, 0, scale_ticks(6));
                }
                novalis_mobys[vars->house].command = HOUSE_CLOSE;
                moby->state = SAND_MOUSE_HIDES;
                moby->draw_dist = 0;
            }
        } break;
        case SAND_MOUSE_OFF:
            break;
    }
    add_ground_shadow(moby, 0.3f);
    if (vars->house != -1) {
        novalis_mobys[vars->house].collision = novalis_mobys[vars->house].pclass->collision;
    }
}

/* Burning debris: flies with its velocity and leaves two sorts of sparks, stays above the ground, and hurts what it
   hits. */
void smoke_trail_projectile_update(Moby *moby_) {
    Moby *moby = moby_;
    BurningDebrisVars *vars = (BurningDebrisVars *)moby->pvars;
    float old_pos[4];
    float no_velocity[4];
    HitInfo hit;
    float height;
    switch (moby->state) {
        case DEBRIS_FLIES:
            qcopy(old_pos, &moby->pos);
            FastVecAdd(&moby->pos, &moby->pos, vars);
            moby->rot.z = fast_atan2(vars->vel_x, vars->vel_y);
            clear_u64_value(no_velocity);
            spawn_growing_spark_particle(&moby->pos, no_velocity, 0x6F00AFFF, 255,
                                         scale_ticks(random_int_between(15, 22)), 40, random_int_between(20, 35), 1);
            spawn_growing_spark_particle(&moby->pos, no_velocity, 0x1FFFFFFF, 0x4F4F4F,
                                         scale_ticks(random_int_between(30, 60)), 40, random_int_between(50, 75), 0);
            height = moby->pos.z - probe_ground_height(&moby->pos, 0, 0.5f);
            if (height < vars->floor_offset) {
                moby->pos.z = moby->pos.z + (vars->floor_offset - height);
                vars->vel_z.i = 0;
            } else if (moby->pos.z < g_hero.ground_point.f[2] + vars->floor_offset) {
                vars->vel_z.i = 0;
            } else {
                vars->vel_z.f -= g_frame_time_sq * 10.8f;
            }
            if (coll_line(&moby->pos, old_pos, 0, vars->ignored_moby, 0) != 0) {
                CollisionHit *touched = &novalis_coll_hit;
                if (touched->moby != 0) {
                    make_hit_descriptor(&hit, moby_, HIT_FROM_MOBY | 1, 1.0f, vars);
                    vec_set_length_xy(&hit, &hit, 1.0f);
                    hit.push.f[2] = 1.0f;
                    hit.push.f[3] = HIT_PUSH_MARK;
                    hit.strength = 1;
                    hit.source_class = moby->oclass;
                    hit.kind = HIT_KIND_WRENCH;
                    record_moby_hit((Moby *)touched->moby, &hit);
                }
                moby->state = DEBRIS_BURSTS;
            }
            if (fast_dec_timer(&vars->countdown) != 0)
                moby->state = DEBRIS_BURSTS;
            break;
        case DEBRIS_BURSTS:
            spawn_small_explosion(moby_, &moby->pos, -1, 0.25f, 13.0f);
            DeleteMoby(moby_);
            break;
    }
}

/* An amoeboid of any size. It wanders near its home until it sees the hero or an Extermibot, goes after them along
   its path and jumps at them.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002edca0. */
void large_amoeboid_update(Moby *moby) {
    AmoeboidVars *vars = (AmoeboidVars *)moby->pvars;
    Moby *target;
    char *target_position;
    float move[4];
    float hit[4];
    float angle;
    float distance;
    int path_hit;
    int blocked;
    int result;

    if (moby->state == AMOEBOID_SPARE) {
        moby->flags |= MOBY_HIDDEN;
        return;
    }
    Manipulator_ApplyScale(2.9f, (int)moby, 0, &vars->scale);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    process_amoeboid_hits_and_update_targeting(moby);
    target = vars->lock.moby;
    switch (moby->state) {
        case AMOEBOID_STARTS:
            qcopy(&vars->home, &moby->pos);
            switch (moby->oclass) {
                case MOBY_CLASS_LARGE_AMOEBOID:
                    vars->info.look_range = truncate_float_to_s32(14.0f);
                    vars->info.look_height = truncate_float_to_s32(10.4f);
                    vars->size = 1.0f;
                    break;
                case MOBY_CLASS_MEDIUM_AMOEBOID:
                    vars->info.look_range = truncate_float_to_s32(14.0f);
                    vars->info.look_height = truncate_float_to_s32(5.6f);
                    vars->size = 0.7f;
                    break;
                case MOBY_CLASS_SMALL_AMOEBOID:
                    vars->info.look_range = truncate_float_to_s32(14.0f);
                    vars->info.look_height = truncate_float_to_s32(4.0f);
                    vars->size = 0.49f;
                    break;
            }
            vars->info.aim_height = vars->size;
            vars->glow_angle = random_angle_radians();
            if (moby->oclass == MOBY_CLASS_SMALL_AMOEBOID)
                vars->suck.anims = &small_amoeboid_pvar130_data;
            else
                vars->suck.anims = &amoeboid_pvar130_data;
            vars->info.wrench_sound = 1;
            if (vars->pool_tile != 0) {
                vars->info.health = 1.0f;
                vars->starts_awake = 1;
            } else {
                vars->info.health = 3.0f;
            }
            if (vars->sight == 0.0f)
                vars->sight = 15.0f;
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            result = truncate_float_to_s32(vars->size * 0.8f * 1024.0f);
            angle = vars->speed * g_frame_time;
            vars->walk.radius = result;
            vars->walk.max_speed = angle;
            if (vars->starts_awake != 0) {
                moby->state = AMOEBOID_STANDS;
                moby->flags |= MOBY_IS_TARGET;
            } else {
                if (vars->wake_volume == -1)
                    moby->state = AMOEBOID_SPARE;
                else
                    moby->state = AMOEBOID_WAITS_FOR_HERO;
                moby->collision = 0;
                *(int *)&moby->anim_speed = 0;
                moby->visible = 0;
                distance = moby->pos.z - 20.0f;
                moby->flags = (moby->flags & ~MOBY_IS_TARGET) | MOBY_HIDDEN;
                moby->pos.z = distance;
            }
            break;
        case AMOEBOID_STANDS:
            if (vars->lock.result != LOCK_NONE) {
                if (random_integer_below(4) == 0) {
                    path_hit = follow_path_r(&vars->edge_path, 1, vars->walk_path, vars->size * 0.8f, &moby->pos,
                                             &target->pos, move);
                    if (path_hit != 0) {
                        moby->state = AMOEBOID_CHASES;
                        if (moby->next_seq != AMOEBOID_ANIM_WALK)
                            MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, scale_ticks(10));
                        clear_u64_value(&vars->info.velocity);
                        vars->wander_angle = random_float_between(-DEG(20), DEG(20));
                    } else {
                        vars->lock.result = LOCK_NONE;
                    }
                }
            }
            if (vars->taunt_timer != 0 && vars->lock.result == LOCK_NONE) {
                moby->state = AMOEBOID_ANSWERS_TAUNT;
                if (moby->next_seq != AMOEBOID_ANIM_WALK)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, 5);
                return;
            }
            vars->walk.max_speed = vars->speed * 0.5f * g_frame_time;
            if (moby->next_seq != AMOEBOID_ANIM_WALK)
                MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, 5);
            moby->state = AMOEBOID_WANDERS;
            break;
        case AMOEBOID_WANDERS:
            angle = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);
            SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, angle, g_frame_time_sq * DEG(60),
                                   g_frame_time_sq * DEG(60), g_frame_time * DEG(180));
            move[0] = FastCos(moby->rot.z);
            move[1] = FastSin(moby->rot.z);
            move[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, move, &vars->info.velocity, 1.0f);
            result = vars->lock.result;
            if (result != LOCK_NONE && random_integer_below(4) == 0) {
                path_hit = follow_path_r(&vars->edge_path, 1, vars->walk_path, vars->size * 0.8f, &moby->pos,
                                         &target->pos, hit);
                if (path_hit != 0) {
                    moby->state = AMOEBOID_NOTICES;
                    if (moby->next_seq != AMOEBOID_ANIM_STAND)
                        MobyBlendAnimation(moby, AMOEBOID_ANIM_STAND, 0, scale_ticks(10));
                    clear_u64_value(&vars->info.velocity);
                    angle = random_float_between(-DEG(20), DEG(20));
                    distance = vars->speed * g_frame_time;
                    vars->wander_angle = angle;
                    vars->walk.max_speed = distance;
                } else {
                    vars->lock.result = LOCK_NONE;
                }
            }
            if (vars->taunt_timer != 0 && vars->lock.result == LOCK_NONE) {
                moby->state = AMOEBOID_ANSWERS_TAUNT;
                if (moby->next_seq != AMOEBOID_ANIM_WALK)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, 5);
            }
            spawn_amoeboid_movement_particles(moby);
            return;
        case AMOEBOID_ANSWERS_TAUNT:
            blocked = 0;
            angle = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, angle, g_frame_time_sq * DEG(60),
                                   g_frame_time_sq * DEG(60), g_frame_time * DEG(180));
            move[0] = FastCos(moby->rot.z);
            move[1] = FastSin(moby->rot.z);
            move[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, move, &vars->info.velocity, 1.0f);
            if (path_8808(vars->edge_path, &moby->pos, &target->pos, hit) != 0 && fast_vec_dist(&moby->pos, hit) < 1.5f)
                blocked = 1;
            if (vars->taunt_timer == 0) {
                moby->state = AMOEBOID_GOES_HOME;
            } else if (blocked) {
                moby->state = AMOEBOID_STOPS_AT_EDGE;
                if (moby->next_seq != AMOEBOID_ANIM_STAND)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_STAND, 0, scale_ticks(10));
            } else if (vec_distance_xy(&moby->pos, &target->pos) < 2.0f) {
                moby->state = AMOEBOID_JUMPS_AT_TARGET;
                if (moby->next_seq != AMOEBOID_ANIM_JUMP)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_JUMP, 5, scale_ticks(10));
                return;
            }
            break;
        case AMOEBOID_STOPS_AT_EDGE:
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED) || vars->taunt_timer != 0)
                return;
            moby->state = AMOEBOID_GOES_HOME;
            if (moby->next_seq != AMOEBOID_ANIM_WALK)
                MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, scale_ticks(20));
            return;
        case AMOEBOID_CHASES: {
            char *target_position;
            unsigned char path_hit;
            target_position = (char *)&target->pos;
            distance = vec_distance_xy(&moby->pos, target_position);
            if (distance < large_amoeboid_path_lunge_distance_threshold_gp) {
                moby->state = AMOEBOID_JUMPS_AT_TARGET;
                vars->walk.max_speed = (vars->speed + vars->speed) * g_frame_time;
                if (moby->next_seq != AMOEBOID_ANIM_JUMP)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_JUMP, 0, scale_ticks(10));
                return;
            } else {
                if (follow_path_r(&vars->edge_path, 1, vars->walk_path, vars->size * 0.8f, &moby->pos, target_position,
                                  hit) != 0)
                    path_hit = 1;
                else
                    path_hit = follow_path_r(&vars->edge_path, 1, vars->walk_path, 0.0f, &moby->pos, target_position,
                                             hit) != 0;
                if (path_hit != 0) {
                    angle = fast_atan2(hit[0] - moby->pos.x, hit[1] - moby->pos.y);
                    angle = FastAddRots(angle, vars->wander_angle);
                    SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                           g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
                    move[0] = FastCos(moby->rot.z);
                    move[0] += move[0];
                    move[1] = FastSin(moby->rot.z);
                    move[1] += move[1];
                    move[2] = 0.0f;
                    MobySteerToward(moby, &vars->walk, move, &vars->info.velocity, 1.0f);
                } else {
                    vars->lock.result = LOCK_NONE;
                }
                if (vars->lock.result == LOCK_NONE)
                    moby->state = AMOEBOID_GOES_HOME;
                spawn_amoeboid_movement_particles(moby);
                return;
            }
        }
            /* fall through */
        case AMOEBOID_JUMPS_AT_TARGET: {
            char *target_position;
            float *rotation = &moby->rot.z;
            angle = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            SteerAngleWithVelocity(rotation, &vars->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
            distance = get_moby_anim_frame(moby);
            if (moby->seq == moby->next_seq && 10.0f <= distance && distance <= 16.0f) {
                move[0] = FastCos(*rotation);
                move[0] += move[0];
                move[1] = FastSin(*rotation);
                move[1] += move[1];
                move[2] = 0.0f;
                MobySteerToward(moby, &vars->walk, move, &vars->info.velocity, 1.0f);
            }
            if (moby_anim_passes_frame_r(15.5f, moby) != 0 &&
                vec_distance_xy(&moby->pos, (target_position = (char *)&target->pos)) < 2.0f &&
                absolute_float(target->pos.z - moby->pos.z) < vars->size + vars->size) {
                move[0] = FastCos(moby->rot.z);
                move[1] = FastSin(moby->rot.z);
                move[2] = 0.0f;
                move[3] = HIT_PUSH_MARK;
                qcopy(hit, target_position);
                hit[2] += 0.75f;
                PostHitMessage_r(target, moby, HIT_FROM_MOBY | 1, hit, move, 1.0f);
                return;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = AMOEBOID_RESTS_AFTER_JUMP;
                if (moby->next_seq != AMOEBOID_ANIM_REST)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_REST, 0, scale_ticks(10));
                vars->walk.max_speed = vars->speed * g_frame_time;
            }
            break;
        }
        case AMOEBOID_NOTICES:
        case AMOEBOID_RESTS_AFTER_JUMP:
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED))
                return;
            moby->state = AMOEBOID_CHASES;
            if (moby->next_seq != AMOEBOID_ANIM_WALK)
                MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, scale_ticks(10));
            return;
        case AMOEBOID_GOES_HOME: {
            int blocked = 0;
            char *target_position;
            distance = vec_distance_xy(&moby->pos, (target_position = (char *)&vars->home));
            if (distance < 1.0f) {
                moby->state = AMOEBOID_STANDS;
            } else {
                if (follow_path_r(&vars->edge_path, 1, vars->walk_path, vars->size * 0.8f, &moby->pos, target_position,
                                  hit) != 0)
                    blocked = 1;
                else
                    blocked = follow_path_r(&vars->edge_path, 1, vars->walk_path, 0.0f, target_position,
                                            target_position, hit) != 0;
            }
            if (blocked != 0) {
                angle = fast_atan2(hit[0] - moby->pos.x, hit[1] - moby->pos.y);
                angle = FastAddRots(angle, vars->wander_angle);
                SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                       g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
                move[0] = FastCos(moby->rot.z);
                move[0] += move[0];
                move[1] = FastSin(moby->rot.z);
                move[1] += move[1];
                move[2] = 0.0f;
                MobySteerToward(moby, &vars->walk, move, &vars->info.velocity, 1.0f);
            }
            if (vars->lock.result != LOCK_NONE && (moby->state = AMOEBOID_CHASES, moby->next_seq != AMOEBOID_ANIM_WALK))
                MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, scale_ticks(3));
            spawn_amoeboid_movement_particles(moby);
            return;
        }
        case AMOEBOID_THROWN:
            result = step_moby_motion(moby, &vars->knock);
            if (result & KNOCK_HIT_GROUND) {
                path_hit = follow_path_r(&vars->edge_path, 1, vars->walk_path, vars->size * 0.8f, &moby->pos,
                                         &vars->home, move);
                if (path_hit != 0) {
                    Moby_PlaySound(4, 0, moby);
                    vars->walk.max_speed = vars->speed * g_frame_time;
                    moby->state = AMOEBOID_LANDS;
                    if (moby->next_seq != AMOEBOID_ANIM_LAND)
                        MobyBlendAnimation(moby, AMOEBOID_ANIM_LAND, 4, scale_ticks(10));
                    qcopy(&vars->home, &moby->pos);
                    return;
                }
                spawn_amoeboid_burst_sparks(moby, novalis_zero_vec);
                SetDeathBits(moby, 0, -1);
            } else if (!(result & (KNOCK_LOST | 0x20))) {
                return;
            }
            DeleteMoby(moby);
            return;
        case AMOEBOID_LANDS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = AMOEBOID_CHASES;
                if (moby->next_seq != AMOEBOID_ANIM_WALK)
                    MobyBlendAnimation(moby, AMOEBOID_ANIM_WALK, 0, scale_ticks(10));
                clear_u64_value(&vars->info.velocity);
                angle = random_float_between(-DEG(20), DEG(20));
                distance = vars->speed * g_frame_time;
                vars->wander_angle = angle;
                vars->walk.max_speed = distance;
            }
            break;
        case AMOEBOID_WAITS_FOR_HERO:
            moby->flags |= MOBY_HIDDEN;
            if (is_point_in_cuboid(&g_hero_body_center, vars->wake_volume) != 0) {
                u16 flags;
                float distance;
                int result;
                distance = moby->pos.z + 20.0f;
                flags = moby->flags | MOBY_IS_TARGET;
                moby->state = AMOEBOID_STANDS;
                moby->flags = flags;
                moby->anim_speed = 1.0f;
                moby->pos.z = distance;
                result = moby->pclass->collision;
                moby->collision = result;
                moby->flags = flags & ~MOBY_HIDDEN;
                moby->visible = 1;
            }
            return;
        case AMOEBOID_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knock)) {
                moby->state = AMOEBOID_STANDS;
                *(u16 *)&vars->suck.state = SUCK_FREE;
            }
            break;
    }
}

/* The hits that an amoeboid gets, and what it sees. A hit turns it into two smaller ones that fly to the left and to
   the right; a small one is gone. */
void process_amoeboid_hits_and_update_targeting(Moby *moby) {
    Vec4 place;
    Vec4 source;
    int result;
    float damage;
    float left_yaw;
    float right_yaw;
    AmoeboidVars *vars;
    HitMessage *hit;
    Moby *sender;
    MobyClass *sender_class;
    LevelPath *points;
    Moby *part;
    AmoeboidVars *part_vars;
    Moby *prey;
    VecQuad *source_p;
    int group;
    Moby *by;
    MobyClass *by_class;
    TargetLock *lock;
    int tile;
    int gate;
    float radius;
    float gravity;
    float ball_unit;
    float one;
    float distance;
    float angle;
    float frame_time;
    float top_time;

    damage = 0.0f;
    vars = (AmoeboidVars *)moby->pvars;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0) {
        qcopy(&place, &moby->pos);
        place.f[2] = place.f[2] + 0.5f;
        sender = (Moby *)hit->source;
        if (sender != 0) {
            short cls = sender->oclass;
            if (cls == MOBY_CLASS_WRENCH) {
                qcopy(&source, &g_hero.motion.body_center);
                source_p = &source.q;
            } else {
                sender_class = sender->pclass;
                if ((sender_class != 0 && sender_class->type == MOBY_TYPE_CREATURE) || cls == MOBY_CLASS_DOOM_BOT) {
                    qcopy(&source, &place);
                    source_p = &source.q;
                } else {
                    qcopy(&source, &sender->pos);
                    source_p = &source.q;
                }
            }
        } else {
            qcopy(&source, &hit->place);
            source_p = &source.q;
        }
        if (fast_vec_dist(&place, source_p) < 24.0f) {
            if (coll_line(&place, source_p, 2, (int)moby, 0) != 0) {
                hit = 0;
            }
        }
    }
    ComputeHitResponse(moby, hit, &vars->info.health, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && damage != 0.0f && moby->state != AMOEBOID_11 && moby->state != AMOEBOID_10 &&
        moby->state != AMOEBOID_THROWN) {
        radius = 0.8f;
        Moby_PlaySound(0, 0, (int)moby);
        one = 1.0f;
        ball_unit = 1024.0f;
        gravity = 0.008f;
        vars->info.health = vars->info.health - one;
        vars->knock.unk_3D = 0;
        vars->knock.gravity = gravity;
        vars->knock.flags = 8;
        vars->knock.radius = truncate_float_to_s32(vars->size * radius * ball_unit);
        vars->knock.height = vars->size * radius;
        spawn_amoeboid_burst_sparks((unsigned char *)moby, hit->push.f);
        if (0.0f < vars->info.health) {
            part = (Moby *)activate_smaller_amoeboid(moby);
            if (part != 0) {
                part_vars = (AmoeboidVars *)part->pvars;
                part_vars->knock.unk_3D = 3;
                part_vars->knock.gravity = gravity;
                part_vars->knock.flags = 8;
                part_vars->knock.radius = truncate_float_to_s32(vars->size * radius * ball_unit);
                frame_time = g_frame_time_c;
                top_time = 7.0f;
                part_vars->knock.height = vars->size * radius;
                part_vars->knock.speed = D_L01_00161A30_c * frame_time;
                part_vars->knock.rise_speed = D_L01_00161A34_c * frame_time;
                part_vars->knock.flags = part_vars->knock.flags | KNOCK_NO_TURN;
                part_vars->knock.top_anim_time = top_time;
                part_vars->knock.land_anim_time = 13.0f;
                place.q = hit->push.q;
                split_hit_push(&place, &left_yaw, &part_vars->knock.speed, &part_vars->knock.rise_speed);
                left_yaw = FastSubRots(left_yaw, DEG(45));
                InitKnockback(part, &part_vars->knock, left_yaw, AMOEBOID_ANIM_FLY, 8, 0);
                part->state = AMOEBOID_THROWN;
                part->anim_speed = one;
            }
            part = (Moby *)activate_smaller_amoeboid(moby);
            if (part != 0) {
                part_vars = (AmoeboidVars *)part->pvars;
                part_vars->knock.gravity = gravity;
                part_vars->knock.unk_3D = 3;
                part_vars->knock.flags = 8;
                part_vars->knock.radius = truncate_float_to_s32(vars->size * radius * ball_unit);
                frame_time = g_frame_time_c;
                top_time = 7.0f;
                part_vars->knock.height = vars->size * radius;
                part_vars->knock.speed = D_L01_00161A30_c * frame_time;
                part_vars->knock.rise_speed = D_L01_00161A34_c * frame_time;
                part_vars->knock.flags = part_vars->knock.flags | KNOCK_NO_TURN;
                part_vars->knock.top_anim_time = top_time;
                part_vars->knock.land_anim_time = 13.0f;
                place.q = hit->push.q;
                split_hit_push(&place, &right_yaw, &part_vars->knock.speed, &part_vars->knock.rise_speed);
                right_yaw = FastAddRots(right_yaw, DEG(45));
                InitKnockback(part, &part_vars->knock, right_yaw, AMOEBOID_ANIM_FLY, 8, 0);
                part->state = AMOEBOID_THROWN;
                part->anim_speed = one;
            }
            by = (Moby *)hit->source;
            if (by != 0 && (by_class = by->pclass) != 0 && by_class->type == MOBY_TYPE_CREATURE) {
                SetDeathBits(moby, 0x800, -1);
            } else {
                SetDeathBits(moby, 0, -1);
            }
            DeleteMoby(moby);
            return;
        }
        moby->flags = moby->flags & ~MOBY_IS_TARGET;
        DeleteMoby(moby);
        return;
    }
    moby->hit_slot = 255;
    tile = vars->pool_tile;
    if (tile != 0 && moby->state != 0 && moby->pos.z < pool_draw_tiles[tile].z) {
        clear_u64_value(&place);
        spawn_amoeboid_burst_sparks((unsigned char *)moby, (float *)&place);
        DeleteMoby(moby);
        return;
    }
    if (*(int *)&vars->info.taunter != 0) {
        vars->taunt_timer = scale_ticks(240);
        *(int *)&vars->info.taunter = 0;
    }
    if (fast_dec_timer(&vars->taunt_timer) != 0) {
        vars->sight_now = vars->sight;
    } else {
        vars->sight_now = vars->sight + 20.0f;
    }
    gate = vars->gate_moby;
    if (gate <= 0 || novalis_mobys[gate].command != 0) {
        points = (LevelPath *)novalis_paths[vars->target_path];
        lock = &vars->lock;
        if (FindNearestEligibleMoby(vars->sight_now, moby, lock, 0, 0, points->points, points->count) != LOCK_NONE) {
            if (vars->sight_now < vec_distance_xy(&vars->home, lock) ||
                3.0f < absolute_float(moby->pos.z - vars->lock.pos.f[2])) {
                vars->lock.result = LOCK_NONE;
            }
        }
    }
    group = vars->prey_group;
    if (group >= 0) {
        prey = find_nearest_extermibot_moby_in_list(moby, group);
        if (prey != 0) {
            distance = vec_distance_xy(&moby->pos, &prey->pos);
            if (distance < vars->sight_now) {
                if (vars->lock.result == LOCK_NONE || distance < vec_distance_xy(&moby->pos, &vars->lock.moby->pos)) {
                    vars->lock.moby = prey;
                    vars->lock.result = LOCK_DECOY;
                }
            }
        }
    }
    if (*(int *)&vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
    angle = FastAddRots(vars->glow_angle, g_frame_time * DEG(540));
    vars->glow_angle = angle;
    moby->glow_color =
        FastTweenColor_r((FastSin(angle) + 1.0f) * 0.5f, amoeboid_color_cycle_start_gp, amoeboid_color_cycle_end_gp);
}

/* Puts a spare amoeboid of the next smaller size in the place of this one, and returns it; 0 when there is none in its
   group, or this one is small. KEPT: the order of the two ways to return 0, for the registers. */
char *activate_smaller_amoeboid(void *arg) {
    Moby *moby = arg;
    short *list;
    Moby *mobys;
    int entry;
    int oclass = -1;
    if (moby->oclass == MOBY_CLASS_LARGE_AMOEBOID) {
        oclass = MOBY_CLASS_MEDIUM_AMOEBOID;
    } else if (moby->oclass == MOBY_CLASS_MEDIUM_AMOEBOID) {
        oclass = MOBY_CLASS_SMALL_AMOEBOID;
    }
    list = *(short **)(moby_lists_by_group + moby->group);
    if (list != 0) {
        mobys = novalis_mobys_gp;
        goto scan;
    }
none:
    return 0;
    do {
        Moby *other;
        int index;
    advance:
        if ((short)entry < 0)
            goto none;
        list++;
    scan:
        index = *(unsigned short *)list;
        entry = index;
        index &= MOBY_LIST_INDEX;
        other = &mobys[index];
        if (other->state != AMOEBOID_SPARE || other->oclass != oclass)
            goto advance;
        {
            /* FAKEMATCH: volatile: nops stay in the delay slots (28/296 bytes differ without it). */
            u8 *other_data = *(u8 *volatile *)&other->pvars;
            /* FAKEMATCH: volatile: nops stay in the delay slots (28/296 bytes differ without it). */
            u8 update_dist = ((volatile Moby *)moby)->update_dist;
            AmoeboidVars *vars = (AmoeboidVars *)moby->pvars;
            other->update_dist = update_dist;
            *(u16 *)&other->draw_dist = *(u16 *)&moby->draw_dist;
            {
                u64 spawn_frame = moby->spawn_frame;
                other->visible = 1;
                other->spawn_frame = spawn_frame;
            }
            other->collision = other->pclass->collision;
            other->flags = moby->flags;
            qcopy(&other->pos, &moby->pos);
            qcopy(&other->rot, &moby->rot);
            ((AmoeboidVars *)other_data)->info.health = vars->info.health;
            ((AmoeboidVars *)other_data)->sight = vars->sight;
            moby_build_matrix(other);
            return (char *)other;
        }
    } while (1);
    return 0;
}

/* The nearest living Extermibot of a group, within 120; 0 when there is none. */
char *find_nearest_extermibot_moby_in_list(char *self, int group) {
    short *list = (short *)l01_moby_index_lists_by_group[group];
    float nearest = 120.0f;
    char *found = 0;
    if (list == 0) {
        return 0;
    }
    for (;;) {
        int index = *(unsigned short *)list & MOBY_LIST_INDEX;
        Moby *moby = (Moby *)((index << 8) + (int)novalis_mobys);
        if (moby->flags & MOBY_IS_TARGET) {
            if (moby->oclass == MOBY_CLASS_EXTERMIBOT) {
                if (moby->state < 127) {
                    float distance = fast_vec_dist(&moby->pos, &((Moby *)self)->pos);
                    if (distance < nearest) {
                        nearest = distance;
                        found = (char *)&novalis_mobys[index];
                    }
                }
            }
        }
        if (*list++ < 0) {
            return found;
        }
    }
}

/* Leaves blobs on the ground now and then, of two kinds that grow (spawn_tween_particle). */
void spawn_amoeboid_movement_particles(Moby *moby) {
    AmoeboidVars *vars;
    float pos[3];
    vars = (AmoeboidVars *)moby->pvars;
    if (moby->visible != 0) {
        if (random_integer_below(amoeboid_first_movement_particle_spawn_gate_modulus_plus_one_gp - 1) == 0) {
            float angle = random_angle_radians();
            float zero = 0.0f;
            float distance = random_float_between(zero, amoeboid_movement_particle_max_spawn_radius_gp);
            float start_size =
                random_float_between(zero, amoeboid_first_movement_particle_base_scale_max_gp) * vars->size;
            float end_size = random_float_between(amoeboid_first_movement_particle_base_scale_max_gp,
                                                  amoeboid_first_movement_particle_secondary_sample_max_gp) *
                             vars->size;
            int ticks =
                truncate_float_to_s32(random_float_between((float)amoeboid_first_movement_particle_lifetime_min_gp,
                                                           (float)amoeboid_first_movement_particle_lifetime_max_gp));
            pos[0] = FastCos(angle) * distance;
            pos[1] = FastSin(angle) * distance;
            pos[2] = zero;
            FastVecAdd(pos, pos, &moby->pos);
            spawn_tween_particle(pos, start_size, end_size, amoeboid_first_movement_particle_header_and_data_value_gp,
                                 amoeboid_first_movement_particle_data_value_gp, scale_ticks(ticks));
        }
        if (random_integer_below(amoeboid_second_movement_particle_spawn_gate_modulus_plus_one_gp - 1) == 0) {
            float angle = random_angle_radians();
            float zero = 0.0f;
            float distance = random_float_between(zero, amoeboid_movement_particle_max_spawn_radius_gp);
            float start_size =
                random_float_between(zero, amoeboid_second_movement_particle_base_scale_max_gp) * vars->size;
            float end_size = random_float_between(amoeboid_second_movement_particle_base_scale_max_gp,
                                                  amoeboid_second_movement_particle_secondary_sample_max_gp) *
                             vars->size;
            int ticks =
                truncate_float_to_s32(random_float_between((float)amoeboid_second_movement_particle_lifetime_min_gp,
                                                           (float)amoeboid_second_movement_particle_lifetime_max_gp));
            pos[0] = FastCos(angle) * distance;
            pos[1] = FastSin(angle) * distance;
            pos[2] = zero;
            FastVecAdd(pos, pos, &moby->pos);
            spawn_tween_particle(pos, start_size, end_size, amoeboid_second_movement_particle_header_and_data_value_gp,
                                 amoeboid_second_movement_particle_data_value_gp, scale_ticks(ticks));
        }
    }
}

/* What flies off an amoeboid when it is hit: groups of sparks that begin at one place and fly nearly the same way.
   `push` is the velocity of the hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/002b8c08.c,
   FUN_L01_002ef770. */
void spawn_amoeboid_burst_sparks(unsigned char *moby, f32 *push) {
    AmoeboidVars *vars = (AmoeboidVars *)((Moby *)moby)->pvars;
    f32 pos[4], velocity[4], end_velocity[4];
    VecQuad *pos_q;
    f32 *velocity_p;
    VecQuad *moby_pos;
    f32 angle, radius, push_part, up_speed, cosine, scaled_radius, scaled_up;
    s32 i, next, k, lower, upper, ticks_a, ticks_b, duration;

    i = 0;
    if (amoeboid_burst_group_count_gp > 0) {
        moby_pos = (VecQuad *)&((Moby *)moby)->pos;
        pos_q = (VecQuad *)pos;
        velocity_p = velocity;
        do {
            qcopy_nc(pos_q, moby_pos);
            add_random_offset_to_vector_xyz(pos_q, amoeboid_burst_group_position_jitter_bound_gp * vars->size);
            pos[2] += 1.0f;
            angle = random_angle_radians();
            radius = random_float_between(amoeboid_burst_radial_speed_min_gp, amoeboid_burst_radial_speed_max_gp);
            up_speed = random_float_between(amoeboid_burst_vertical_speed_min_gp, amoeboid_burst_vertical_speed_max_gp);
            push_part = random_float_between(0.0f, amoeboid_burst_input_motion_scale_max_gp);
            FastVecScale(velocity_p, push, push_part * g_frame_time);
            cosine = FastCos(angle);
            velocity[0] += cosine * (radius * g_frame_time);
            cosine = FastSin(angle);
            scaled_radius = radius * g_frame_time;
            velocity[1] += cosine * scaled_radius;
            scaled_up = up_speed * g_frame_time;
            velocity[2] += scaled_up;
            qcopy(end_velocity, velocity_p);
            next = i + 1;
            end_velocity[2] -= amoeboid_burst_downward_velocity_adjustment_factor_gp * g_frame_time_sq *
                               (f32)scale_ticks(amoeboid_burst_downward_velocity_adjustment_frames_gp);
            for (k = 0; k < amoeboid_burst_sparks_per_group_gp; k++) {
                cosine = random_float_between(0.5f, 1.5f);
                velocity[3] = cosine * amoeboid_spark_start_w;
                end_velocity[3] = cosine * amoeboid_spark_end_w;
                add_random_offset_to_vector_xyz(pos, amoeboid_burst_spark_position_jitter_bound_gp);
                add_random_offset_to_vector_xyz(end_velocity,
                                                amoeboid_burst_spark_velocity_jitter_bound_gp * g_frame_time);
                lower = FastTweenColor_r(random_float_between(0.0f, 1.0f),
                                         amoeboid_burst_spark_spawn_color_randomization_start_gp,
                                         amoeboid_burst_spark_spawn_color_randomization_end_gp);
                upper = FastTweenColor_r(random_float_between(0.0f, 1.0f),
                                         amoeboid_burst_spark_secondary_color_randomization_start_gp,
                                         amoeboid_burst_spark_secondary_color_randomization_end_gp);
                ticks_a = scale_ticks(amoeboid_burst_spark_header_frame_count_gp);
                ticks_b = scale_ticks(amoeboid_burst_downward_velocity_adjustment_frames_gp);
                duration = truncate_float_to_s32(
                    multiply_global_factor(random_float_between((f32)amoeboid_burst_spark_duration_base_gp * 0.5f,
                                                                (f32)amoeboid_burst_spark_duration_base_gp * 2.5f)));
                PartType02Spawn(pos, velocity_p, end_velocity, lower, upper, ticks_a, ticks_b, duration, -1);
            }
            i = next;
        } while (i < amoeboid_burst_group_count_gp);
    }
}

/* The Suck Cannon pulls at an amoeboid: it only takes small ones that do not fly. Returns a SuckState. */
int process_amoeboid_suck_cannon_suction(Moby *moby, void *pos, void *cannon) {
    int state = process_moby_suck_cannon_suction_r(moby, pos, cannon);
    if (state != 0) {
        if (moby->oclass != MOBY_CLASS_SMALL_AMOEBOID) {
            return 0;
        } else if (moby->state == AMOEBOID_THROWN) {
            return 0;
        } else {
            moby->state = AMOEBOID_IN_SUCK_CANNON;
        }
    } else if (moby->state == AMOEBOID_IN_SUCK_CANNON) {
        moby->state = AMOEBOID_STANDS;
    }
    return state;
}

/* The Suck Cannon stores an amoeboid. KEPT: the four arguments go on as they came; the code touches none of them. */
int store_amoeboid_in_suck_cannon(Moby *moby, void *pos, Moby *target, float height) {
    int state = store_moby_in_suck_cannon(moby, pos, target, height);
    if (state == 0) {
        if (moby->state == AMOEBOID_IN_SUCK_CANNON)
            moby->state = AMOEBOID_STANDS;
    } else {
        moby->state = AMOEBOID_IN_SUCK_CANNON;
    }
    return state;
}

/* The Suck Cannon lets an amoeboid go. */
int cancel_amoeboid_suck_cannon_suction(Moby *moby) {
    int result = cancel_suck_cannon_suction(moby);
    moby->state = AMOEBOID_IN_SUCK_CANNON;
    return result;
}

/* The SuckRecord of a large (572) or small (866) amoeboid, 0 when it has none. */
u8 *get_amoeboid_suck_record(Moby *moby) {
    if (moby != 0) {
        if (moby->pvars != 0)
            return moby->pvars + 0xC0; /* AmoeboidVars.suck */
        return 0;
    }
    return 0;
}

/* Looks for a slot whose frame is over, from the last one on, and takes it for the next `offset` frames. Returns its
   number, or -1.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002efbf8. */
s32 reserve_expired_frame_slot(s32 *end_frames, s32 count, s32 frames) {
    s32 index = (s32)((u32)count - 1);
    if (index >= 0) {
        for (; index >= 0; index--) {
            if (end_frames[index] < novalis_frame_count) {
                end_frames[index] = (s32)((u32)novalis_frame_count + (u32)frames);
                break;
            }
        }
    }
    return index;
}

#define STATE_IN_SUCK_CANNON 7

/* Hooks of the Suck Cannon for classes whose state 7 is "in the cannon" and whose state 1 is the normal one: it stores
   one. KEPT: the four arguments go on as they came. */
int store_moby_in_suck_cannon_state_7(Moby *moby, void *pos, void *target, float height) {
    int state = process_moby_suck_cannon_suction(moby, pos, target, height);
    if (state == 0) {
        if (moby->state == STATE_IN_SUCK_CANNON)
            moby->state = 1;
    } else {
        moby->state = STATE_IN_SUCK_CANNON;
    }
    return state;
}

/* It fires one. One that begins to roll makes its sound 2. */
int fire_moby_from_suck_cannon_state_7(Moby *moby, int velocity, int target, float height) {
    SuckRecord *record = get_moby_suck_cannon_record(moby);
    int state = launch_suck_cannon_projectile(moby, (float *)velocity, (Moby *)target, height);
    if (state != 0) {
        moby->state = STATE_IN_SUCK_CANNON;
    } else if (moby->state == STATE_IN_SUCK_CANNON) {
        moby->state = 1;
    }
    if (record != 0) {
        if (record->state == SUCK_ROLLS) {
            Moby_PlaySound(2, 0, (int)moby);
        }
    }
    return state;
}

/* It lets one go. */
int cancel_suck_cannon_suction_state_7(Moby *moby) {
    int result = cancel_suck_cannon_suction(moby);
    moby->state = STATE_IN_SUCK_CANNON;
    return result;
}

/* The SuckRecord of a peckbot, scoutbot, Robosquawker, mine, chomper, robot dog, sand shark, frog, puffoid and two
   more classes, 0 when it has none. */
u8 *get_suck_record_at_0x60(struct Moby *moby) {
    if (moby != 0) {
        if (moby->pvars != 0)
            return moby->pvars + 0x60;
        return 0;
    }
    return 0;
}

/* The house of the sand mouse. It shows what Moby.command wants: closed, the window open, or the door open, with an
   animation for each step. It turns to the hero while they have the Sonic Summoner in the hand.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002b8c08.c, FUN_L01_002f2b68. */
void sandmouse_house_update(Moby *moby) {
    SandMouseHouseVars *vars;
    if (moby == 0)
        return;
    vars = (SandMouseHouseVars *)moby->pvars;
    if (vars != 0) {
        if (moby->state != 0) {
            if (item_available_5 != 0) {
                if (extermibot_strike_flags_selector == ITEM_SONIC_SUMMONER) {
                    float time_sq = g_frame_time_sq;
                    moby->rot.z = SpringTurn(&vars->turn_velocity, moby->rot.z, vars->yaw, time_sq * DEG(360),
                                             time_sq * DEG(330), 0.0f);
                }
            }
        }
    }
    switch (moby->state) {
        case HOUSE_STARTS:
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, scale_ticks(0));
            }
            moby->state = HOUSE_CLOSED;
            vars->yaw = moby->rot.z;
            break;
        case HOUSE_CLOSED:
            if (moby->command >= HOUSE_LOOK_OUT && moby->command <= HOUSE_OPEN) {
                if (moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(10));
                }
                moby->state = HOUSE_WINDOW_OPENS;
            }
            break;
        case HOUSE_WINDOW_OPENS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_ticks(3));
                }
                moby->state = HOUSE_WINDOW_OPEN;
            }
            break;
        case HOUSE_WINDOW_OPEN:
            if (moby->command == HOUSE_OPEN_4 || moby->command == HOUSE_OPEN) {
                if (moby->next_seq != 3) {
                    MobyBlendAnimation(moby, 3, 0, scale_ticks(3));
                }
                moby->state = HOUSE_DOOR_OPENS;
            } else if (moby->command == HOUSE_CLOSE_7 || moby->command == HOUSE_CLOSE) {
                if (moby->next_seq != 6) {
                    MobyBlendAnimation(moby, 6, 0, scale_ticks(3));
                }
                moby->state = HOUSE_WINDOW_CLOSES;
            }
            break;
        case HOUSE_DOOR_OPENS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != 4) {
                    MobyBlendAnimation(moby, 4, 0, scale_ticks(3));
                }
                moby->state = HOUSE_DOOR_OPEN;
            }
            break;
        case HOUSE_DOOR_OPEN:
            if (moby->command == HOUSE_LOOK_OUT || moby->command == HOUSE_CLOSE_DOOR ||
                moby->command == HOUSE_CLOSE_7 || moby->command == HOUSE_CLOSE) {
                if (moby->next_seq != 5) {
                    MobyBlendAnimation(moby, 5, 0, scale_ticks(3));
                }
                moby->state = HOUSE_DOOR_CLOSES;
            }
            break;
        case HOUSE_DOOR_CLOSES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->command == HOUSE_CLOSE_7 || moby->command == HOUSE_CLOSE) {
                    if (moby->next_seq != 6) {
                        MobyBlendAnimation(moby, 6, 0, scale_ticks(3));
                    }
                    moby->state = HOUSE_WINDOW_CLOSES;
                } else {
                    if (moby->next_seq != 2) {
                        MobyBlendAnimation(moby, 2, 0, scale_ticks(3));
                    }
                    moby->state = HOUSE_WINDOW_OPEN;
                }
            }
            break;
        case HOUSE_WINDOW_CLOSES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                }
                moby->state = HOUSE_CLOSED;
            }
            break;
        case HOUSE_OFF:
            break;
    }
}

/* Bolts in the ground: the Metal Detector finds the nearest ones while the hero is at their place. Those that were
   dug up before are gone.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b8c08.c, FUN_L01_002f2eb8. */
void buried_bolts_update(Moby *moby) {
    BuriedBoltsVars *vars = (BuriedBoltsVars *)moby->pvars;
    Vec4 target;
    s32 gone;
    LevelPath *path;
    f32 distance;

    if (moby->state == 0) {
        if (vars == 0) {
            DeleteMoby(moby);
            return;
        }
        moby->update_dist = 255;
        qcopy(&vars->home, &moby->pos);
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        moby->state = 1;
        if (moby->command == 0 && g_current_level_index < 20) {
            gone = buried_bolt_states[AREA_MOBY_INIT_INDEX / 2 + g_current_level_index * 16];
            if (AREA_MOBY_INIT_INDEX & 1) {
                gone &= 0xF;
            } else {
                gone = (gone >> 4) & 0xF;
            }
            AREA_MOBY_INIT_INDEX++;
            moby->command = AREA_MOBY_INIT_INDEX;
            gone *= BURIED_BOLTS_PER_STEP;
            vars->count -= gone;
            if (vars->count <= 0) {
                DeleteMoby(moby);
                return;
            }
        }
    } else {
        AREA_MOBY_INIT_INDEX = 0;
    }
    if (g_hero.items[0].moby != 0 && g_hero.items[0].item_id == ITEM_METAL_DETECTOR) {
        qcopy(&target, g_hero.items[0].moby->pvars + 16);
    } else {
        qcopy(&target, &g_hero.motion.pos);
    }
    if (vars->area.s.path != -1) {
        path = (LevelPath *)novalis_paths[vars->area.s.path];
        gone = point_in_path_xy(&target, path->points, path->count);
        if (gone) {
            goto in_range;
        }
    }
    if (vars->area.s.volume != -1 && is_point_in_cuboid(&target, vars->area.s.volume)) {
        goto in_range;
    }
    if (vars->area.both != -1) {
        return;
    }
in_range:
    distance = vec_distance_xy(&moby->pos, &target);
    if (distance < g_hero.detector_target_dist) {
        g_hero.metal_detector_target = moby;
        g_hero.detector_target_dist = distance;
        if (distance < 20.0f) {
            g_hero.nearby_moby_close = 1;
        }
    }
}

/* Moves a place to the side and up, as the variables of the moby say and as it is turned. */
void add_smooth_path_offsets(Moby *moby, float *pos) {
    float x_axis[4] __attribute__((aligned(16)));
    float forward[4] __attribute__((aligned(16)));
    float side[4] __attribute__((aligned(16)));
    float up[4] __attribute__((aligned(16)));
    float lower[4] __attribute__((aligned(16)));
    float matrix[16] __attribute__((aligned(16)));
    PathFollowerVars *vars;
    *(VecQuad *)x_axis = 0;
    x_axis[0] = 1.0f;
    vars = (PathFollowerVars *)moby->pvars;
    if (vars->side_offset != 0.0f || vars->up_offset != 0.0f) {
        euler_to_matrix(matrix, &moby->rot.x);
        transform_vector(forward, x_axis, matrix);
        *(VecQuad *)lower = *(VecQuad *)forward;
        lower[2] = lower[2] - 1.0f;
        FastVecCross(side, forward, lower);
        FastVecCross(up, forward, side);
        FastVecScale(side, side, vars->side_offset);
        FastVecScale(up, up, vars->up_offset);
        FastVecAdd(pos, pos, side);
        FastVecAdd(pos, pos, up);
    }
}

#define HIT_HURTS_TRAFFIC 0x210000

/* Moves something along a smooth path: it looks the way it goes, rolls in turns, may carry other mobys and leave
   sparks, sounds its horn, and can be shot down in Kerwan and Gaspar. The last one that ran is in smooth_path_update. */
void follow_smooth_path(Moby *moby) {
    Vec4 moved;
    Vec4 zero;
    Vec4 old_rot;
    Vec4 old_pos;
    Vec4 point[4];
    Vec4 direction;
    Moby *other;
    PathFollowerVars *vars;
    PathWalk *walk;
    s32 far_away;
    s32 i;
    s32 never = 0;
    f32 speed;
    f32 step;

    zero.q = 0;
    far_away = 0;
    vars = (PathFollowerVars *)moby->pvars;
    if (moby->oclass != MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
        far_away = check_scaled_vector_bsphere(moby, IntToFloat(moby->draw_dist)) == -1;
    }
    if (vars == 0 || smooth_paths_stopped != 0) {
        return;
    }
    walk = &vars->walk;
    if (moby->group != 255 && moby->state != PATH_FOLLOWER_STARTS && moby->state != PATH_FOLLOWER_WAITS) {
        s32 ends = 0;
        get_first_moby_in_group(&other, moby->group, 0, 0);
        if (other == moby) {
            goto check;
            do {
                get_next_moby_in_group(&other, other, 0, 0);
            check:
                if (other == 0)
                    goto done;
            } while (check_scaled_vector_bsphere(other, IntToFloat(other->draw_dist)) == -1);
            ends = 1;
        done:
            if (ends == 0) {
                get_first_moby_in_group(&other, moby->group, 0, 0);
                while (other != 0) {
                    PathFollowerVars *other_vars = (PathFollowerVars *)other->pvars;
                    ends = 3;
                    other->state = ends;
                    other_vars->start_timer = scale_ticks(5);
                    get_next_moby_in_group(&other, other, 0, 0);
                }
            }
        }
    }
    if ((moby->oclass == 51 || moby->oclass == MOBY_CLASS_COMMANDO || moby->oclass == MOBY_CLASS_HOVERBOARD_RING ||
         moby->oclass == MOBY_CLASS_HOVERBOARD_BOOST_PAD) &&
        (novalis_frame_count & 7) == (((s32)moby >> 8) & 7) && vars->gone_timer <= 0 &&
        moby->state != PATH_FOLLOWER_STARTS && voice_is_playing(moby, vars->sound) == 0) {
        vars->sound = Moby_PlaySound_r(0, 4, moby);
    }
    switch (moby->oclass) {
        case 51:
        case 60:
        case MOBY_CLASS_MINE_74:
            if (vars->horn_timer != -1) {
                if (!FastDecTimer(&vars->horn_timer))
                    break;
                if (fast_vec_dist(&moby->pos, camera_pos) < 30.0f)
                    Moby_PlaySound(1, 0, (int)moby);
            }
            vars->horn_timer =
                scale_ticks(random_int_between(vars->horn_wait, vars->horn_wait + vars->horn_random_wait));
            break;
        case 64:
        case 68:
            /* FAKEMATCH: duplicating the reset preserves retail's voice-call argument scheduling. */
            if (vars->horn_timer != -1) {
                if (!FastDecTimer(&vars->horn_timer))
                    break;
                Moby_PlaySound((random_integer_below(100) & 1) ? 1 : 2, 0, (int)moby);
                vars->horn_timer =
                    scale_ticks(random_int_between(vars->horn_wait, vars->horn_wait + vars->horn_random_wait));
            } else {
                vars->horn_timer =
                    scale_ticks(random_int_between(vars->horn_wait, vars->horn_wait + vars->horn_random_wait));
            }
            break;
    }

    switch (moby->state) {
        case PATH_FOLLOWER_STARTS:
            if (walk->path_number != -1) {
                LevelPath *path = (LevelPath *)novalis_paths[walk->path_number];
                if (fast_vec_dist(&path->points[0], &path->points[path->count - 1]) < 0.5f)
                    path->count--;
            } else {
                STUB_printf(smooth_path_missing_warning, moby->oclass,
                            truncate_float_to_s32((f32)(moby - novalis_mobys)));
            }
            moby->update_dist = 255;
            vars->sound = -1;
            if (500.0f < vars->side_offset)
                vars->side_offset = random_float_between(-1.0f, 1.0f) * vars->side_offset / 1000.0f;
            if (500.0f < vars->up_offset)
                vars->up_offset = random_float_between(-1.0f, 1.0f) * vars->up_offset / 1000.0f;
            if (walk->path_number == -1) {
                moby->state = PATH_FOLLOWER_HAS_NO_PATH;
                return;
            }
            vars->spark_timer = (moby - novalis_mobys) / 2 % 7;
            initialize_path_descriptor(walk);
            if (walk->started == 0) {
                if (walk->point <= 0) {
                    s32 nearest = select_point_index_by_distance(&moby->pos, walk->path, 0.0f);
                    walk->point = nearest;
                    if ((walk->state >= 0 && nearest == walk->path->count - 1) || (walk->state < 0 && nearest == 0))
                        walk->point = 0;
                }
                walk->distance = fast_vec_dist(&moby->pos, &walk->path->points[walk->point]);
                walk->yaw = fast_atan2(walk->path->points[walk->point].x - moby->pos.x,
                                       walk->path->points[walk->point].y - moby->pos.y);
                walk->started = 2;
                walk->unk8 = 0;
                walk->unk1C = 0;
            }
            vars->pos.q = ((Vec4 *)(walk->path->points + walk->point))->q;
            vars->progress = 1.0f;
            compute_path_node_tangent(&vars->to_tangent, walk, 0, vars->tension, vars->bias);
            vars->from.q = vars->to.q = ((Vec4 *)(walk->path->points + walk->point))->q;
            *(s32 *)&moby->rot.x = 0;
            moby->rot.y = -fast_atan2(vector_length_xy(&vars->to_tangent), vars->to_tangent.f[2]);
            moby->rot.z = fast_atan2(vars->to_tangent.f[0] - zero.f[0], vars->to_tangent.f[1] - zero.f[1]);
            vars->roll_velocity = 0;
            vars->pitch_velocity = 0;
            *(VecQuad *)&moby->pos = vars->pos.q;
            add_smooth_path_offsets((char *)moby, (float *)&moby->pos);
            vars->spark_timer = 7;
            if (DEG(360) < vars->speed_wave_angle) {
                vars->speed_wave_angle = vars->speed_wave_angle * DEG_TO_RAD;
            } else if (vars->speed_wave != 0.0f && vars->speed_wave_angle == -1.0f) {
                vars->speed_wave_angle = random_angle_radians();
            }
            vars->next_pos.q = vars->to.q;
            compute_sampled_spline_path_lengths(vars->tension, vars->bias, walk, vars->flags & 0x20, moby);
            if ((vars->flags & PATH_FOLLOWER_HAS_MOBYS) && !(vars->flags & PATH_FOLLOWER_LEAVES_SPARKS)) {
                s32 i;
                for (i = 0; i < 4; i++) {
                    Moby *attached;
                    AttachedMobyVars *attached_vars;
                    if (!(vars->flags & (2 << i)) || vars->attached[i] == -1)
                        continue;
                    attached = &novalis_mobys[vars->attached[i]];
                    if (attached == 0 || (attached_vars = (AttachedMobyVars *)attached->pvars) == 0)
                        continue;
                    attached_vars->flags |= ATTACHED_MOBY_MOVES;
                    moby_point_position(moby, i, &point[i]);
                    FastVecSub(&direction, &point[i], &moby->pos);
                    vec_scale_to_length(&direction, &direction, 1.0f);
                    *(VecQuad *)&attached->pos = point[i].q;
                    attached_vars->direction.q = direction.q;
                }
            }
            if (vars->start_timer > 0) {
                moby->state = PATH_FOLLOWER_WAITS;
                return;
            }
            if (g_current_level_index == LEVEL_KERWAN || g_current_level_index == LEVEL_GASPAR)
                vars->gone_timer = 0;
            moby->state = PATH_FOLLOWER_MOVES;
            return;

        case PATH_FOLLOWER_HAS_NO_PATH:
            if (walk->path_number == -1)
                return;
            moby->state = PATH_FOLLOWER_STARTS;
            if (vars->sound != -1) {
                VoicePoolRow *row = VOICE_ROW(vars->sound);
                if (row->owner == moby && row->state != 0)
                    Sound_StopSlot(vars->sound);
            }
            vars->sound = -1;
            return;

        case PATH_FOLLOWER_WAITS:
            if (FastDecTimer(&vars->start_timer)) {
                vars->start_timer = 0;
                moby->state = PATH_FOLLOWER_MOVES;
            }
            return;

        case PATH_FOLLOWER_MOVES:
            break;

        default:
            return;
    }

    old_rot.q = *(VecQuad *)&moby->rot;
    old_pos.q = *(VecQuad *)&moby->pos;
    if (1.0f <= vars->progress) {
        s32 number;
        vars->progress -= 1.0f;
        number = advance_path_node_index(walk);
        vars->from_tangent.q = vars->to_tangent.q;
        compute_path_node_tangent(&vars->to_tangent, walk, 1, vars->tension, vars->bias);
        vars->from.q = vars->to.q;
        vars->to.q = ((Vec4 *)(walk->path->points + resolve_path_node_index(walk, number + 1)))->q;
    }
    {
        f32 wave = FastSin(vars->speed_wave_angle);
        speed = vars->speed + vars->speed_wave * frame_scale * wave * frame_scale;
        step = speed / vars->from.f[3];
        vars->speed_wave_angle = FastAddRots(vars->speed_wave_angle, vars->speed_wave_rate * frame_scale * DEG_TO_RAD);
    }
    vars->pos.q = vars->next_pos.q;
    evaluate_cubic_hermite_segment(vars->progress + step, &vars->next_pos, &vars->from, &vars->to, &vars->from_tangent,
                                   &vars->to_tangent);
    if (!(vars->flags & PATH_FOLLOWER_ANY_SPEED)) {
        f32 length = fast_vec_dist(&vars->pos, &vars->next_pos);
        if (length != 0.0f) {
            step = step * (speed / length);
            evaluate_cubic_hermite_segment(vars->progress + step, &vars->next_pos, &vars->from, &vars->to,
                                           &vars->from_tangent, &vars->to_tangent);
        }
    }
    if (!far_away) {
        f32 k = DEG(1);
        f32 angle;
        f32 turn;
        f32 yaw_offset = (f32)vars->yaw_offset * k;
        FastSubRots(moby->rot.z, yaw_offset);
        angle = fast_atan2(vars->next_pos.f[0] - vars->pos.f[0], vars->next_pos.f[1] - vars->pos.f[1]);
        angle = FastAddRots(angle, yaw_offset);
        angle = FastSubRots(angle, moby->rot.z);
        turn = angle * (1.0f / vars->turn_frames * frame_scale);
        moby->rot.z = FastAddRots(turn, moby->rot.z);
        FastVecSub(&moved, &vars->next_pos, &vars->pos);
        angle = -fast_atan2(vector_length_xy(&moved), moved.f[2]);
        moby->rot.y =
            SpringTurn(&vars->pitch_velocity, moby->rot.y, angle, vars->pitch_rate * 10.0f * k * g_frame_time_sq,
                       vars->pitch_rate * 5.0f * k * g_frame_time_sq, vars->pitch_rate * k * g_frame_time);
        angle = normalize_angle(turn * vars->bank);
        angle = FastSubRots(moby->rot.x, angle);
        angle = normalize_angle(angle * vars->roll_back);
        moby->rot.x =
            SpringTurn(&vars->roll_velocity, moby->rot.x, angle, vars->roll_rate * 10.0f * k * g_frame_time_sq,
                       vars->roll_rate * 5.0f * k * g_frame_time_sq, vars->roll_rate * k * g_frame_time);
    } else {
        clear_u64_value(&moby->rot);
        moby->rot.z = fast_atan2(vars->next_pos.f[0] - vars->pos.f[0], vars->next_pos.f[1] - vars->pos.f[1]);
    }
    vars->progress += step;
    *(VecQuad *)&moby->pos = vars->pos.q;
    if (!far_away)
        add_smooth_path_offsets((char *)moby, (float *)&moby->pos);
    if (vars->flags & (PATH_FOLLOWER_LEAVES_SPARKS | PATH_FOLLOWER_HAS_MOBYS)) {
        s32 number = 0;
        s32 i;
        for (i = 0; i < 5; i++) {
            if (!((vars->flags >> i) & 1))
                continue;
            moby_point_position(moby, number, &point[0]);
            number++;
            FastVecSub(&point[1], &point[0], &moby->pos);
            if (!(vars->flags & PATH_FOLLOWER_LEAVES_SPARKS)) {
                Moby *attached;
                AttachedMobyVars *attached_vars;
                if (vars->attached[i - 1] == -1)
                    continue;
                attached = &novalis_mobys[vars->attached[i - 1]];
                if (attached == 0 || (attached_vars = (AttachedMobyVars *)attached->pvars) == 0)
                    continue;
                vec_scale_to_length(&point[1], &point[1], 1.0f);
                attached_vars->flags |= ATTACHED_MOBY_MOVES;
                *(VecQuad *)&attached->pos = point[0].q;
                attached_vars->direction.q = point[1].q;
            } else if (vars->spark_timer == 0) {
                vec_scale_to_length(&point[1], &point[1], random_float_between(0.016f, 0.031f) * frame_scale);
                spawn_blue_shift_particle(&point[0], &point[1]);
                vec_scale_to_length(&point[1], &point[1], random_float_between(0.016f, 0.031f) * frame_scale);
                spawn_blue_shift_particle(&point[0], &point[1]);
            }
        }
        if (vars->spark_timer == 0)
            vars->spark_timer = scale_ticks(7);
        vars->spark_timer--;
    }
    if (g_current_level_index != LEVEL_KERWAN && g_current_level_index != LEVEL_GASPAR)
        return;
    {
        HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_TRAFFIC, 0);
        if (hit != 0 && *(u16 *)&hit->kind != (HIT_KIND_BOMB | 1 << 8)) {
            Vec4 *current_pos;
            s32 k;
            Vec4 *dir;
            clear_u64_value(&point[0]);
            if (moby->oclass == 51) {
                point[0].f[0] = FastCos(moby->rot.z) * -2.7470f;
                point[0].f[1] = FastSin(moby->rot.z) * -2.7470f;
                *(s32 *)&point[0].f[2] = 0;
            }
            current_pos = (Vec4 *)&moby->pos;
            FastVecSub(&point[2], current_pos, &old_pos);
            point[1].q = point[2].q;
            FastVecScale(&point[1], &point[1], 0.5f);
            FastVecAdd(&point[0], &point[0], current_pos);
            vars->gone_timer = scale_ticks(600);
            dir = &point[1];
            /* FAKEMATCH: the never-taken call keeps gcse from propagating &point[1] into the call, so dir
               gets a1 before the class tests and &point[1] gets s0, as in retail. */
            if (never)
                dir = (Vec4 *)scale_ticks(0);
            k = -1;
            if (moby->oclass == 1330 || moby->oclass == 1339 || moby->oclass == 1340)
                k = 1;
            spawn_explosion(moby, dir, &point[0], 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, k, 15.0f, 1, 1, -1,
                            0);
        }
    }
    smooth_path_update = (void *)follow_smooth_path;
    moby->hit_slot = 255;
    if (vars->gone_timer == 0)
        return;
    if (FastDecTimer(&vars->gone_timer) && far_away) {
        moby->collision = moby->pclass->collision;
        moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
        return;
    }
    moby->collision = 0;
    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    if (vars->sound != -1) {
        VoicePoolRow *row = VOICE_ROW(vars->sound);
        if (row->owner == moby && row->state != 0)
            Sound_StopSlot(vars->sound);
    }
    vars->sound = -1;
    moby->flags &= ~MOBY_IS_TARGET;
}
