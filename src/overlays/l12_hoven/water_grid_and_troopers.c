/* Mobys of Hoven (level 12): the squares of water, the anklebiters, the floating platforms, the miner and Edwina, the
   Blarg troopers, the Blarg helicopters, the small helicopters in the background, and the crane arms.
   docs/game/hoven.md tells how they belong together. Each update function is called by the moby's class, once a frame.
   Starts at 0x002C0310 (was vendor_002C0310.c).

   In this file, in order:
     Water: hoven_water_tile_update
     Anklebiters: process_hoven_anklebiter_suck_cannon_suction
     Flying platforms: emit_platform_exhaust_effects
     The miner: miner_update
     The trigger for the reflecting surfaces: effects_draw_trigger_update
     Blarg troopers: spawn_blarg_trooper_death_effects
     The Blarg helicopters: blarg_helicopter_326_update
     Edwina: edwina_update
     The small helicopters: process_helicopter_hits_and_reactivation
     The crane arms: crane_arm_update */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/blarg_commander.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/smoke_puff_projectiles.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/shared_levels.h"
#include "data/level_12.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/ripple_patches.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/system/memcard.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "game/render/partupd.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "overlays/l12_hoven/moby_heading_moves.h"
#include "overlays/l12_hoven/reservoir_turret_planetbuster.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/hero_state.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/camera.h"
#include "structs/cuboid.h"
#include "structs/dialog.h"
#include "structs/map.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/color_fade.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/water_look.h"
#include "structs/water_pool.h"
#include "enums/game_mode.h"
#include "via_base.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/draw_lists.h"
extern Hero g_hero;

extern char gSkillPoints[];
extern char gSpecialItems[];
extern char global_map_points[];
extern char hero_globals_base[];
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int hoven_frame_count MACRO_ADDR;
extern char hoven_camera_pos[];
extern int truncate_float_to_s32(float);

/* An animation that does not play yet starts, blended in */
#define BLEND_TO(moby, anim, frames)               \
    if ((moby)->next_seq != (anim)) {              \
        MobyBlendAnimation(moby, anim, 0, frames); \
    }

/* ---- Water ---- */

#define HOVEN_WATER_TILES 17 /* the level has 16 */

/* Vars of one square of water (class 19) */
typedef struct HovenWaterVars {
    s32 texture; /* 0x00 counted from effect texture 40 */
    s32 second_texture; /* 0x04 */
    f32 speed; /* 0x08 of the water that rises */
    s32 tile; /* 0x0C its number in hoven_ripple_patches */
    f32 goal_z; /* 0x10 */
    s32 rises; /* 0x14 1: it goes to goal_z */
    s32 cuboid; /* 0x18 it is only drawn while the camera is in there, -1 always */
} HovenWaterVars;

enum HovenWaterState { WATER_STARTS = 0, WATER_LOOKS_FOR_NEIGHBORS = 1, WATER_IS_READY = 2 };

/* Moby.command of a tile, set by the Hydrodisplacer: the water rises by 5 metres. The tile writes 1 back. */
#define WATER_RISES 4

extern char water_tile_limit_message[];
extern int hoven_water_tile_slot_count SDATA(hoven_water_tile_slot_count); /* while the tiles start: the next number */
extern int hoven_pool_tile_places[][4]; /* the places of the tiles in whole numbers (pool_bind_tile) */
extern WaterLook hoven_water_render_params;
extern char hoven_directional_lights[];
extern PoolTile *hoven_pool_draw_tiles MACRO_ADDR;
extern int (*hoven_pool_draw_places)[4] MACRO_ADDR;
extern int hoven_pool_draw_count MACRO_ADDR;
extern float hoven_water_fog_far_dist MACRO_ADDR;
extern float hoven_water_fog_near_intensity MACRO_ADDR;
extern float hoven_water_fog_far_intensity MACRO_ADDR;
extern int hoven_water_fog_near_dist MACRO_ADDR;
extern PoolTile hoven_ripple_patches[];

extern void link_hoven_water_tiles(int);
extern void render_level_12_water_grids(void);

/* One square of water: each takes the next free tile. The one with tile 0 also sets up how the water looks, and moves
   and draws all tiles. The other levels have near-copies of this (water_tile_update of Pokitaru). */
void hoven_water_tile_update(Moby *moby) {
    HovenWaterVars *vars;
    PoolTile *tile;
    Hero *hero;
    char *light;
    WaterLook *look;
    float one;
    float splash_x;
    float angle;
    float scale;
    float dist_x;
    float dist_y;
    float dx;
    float dy;
    float is_seen;
    float light_length;
    int state;
    int n;
    int k;
    int hit;

    state = moby->state;
    vars = (HovenWaterVars *)moby->pvars;
    switch (state) {
        case WATER_STARTS: {
            n = hoven_water_tile_slot_count;
            vars->tile = n;
            hoven_water_tile_slot_count = n + 1;
            if (n + 1 > 127) {
                STUB_printf(water_tile_limit_message);
            }
            scale = moby->pclass->scale;
            moby->scale = scale + scale;
            vars->texture = 3;
            moby->update_dist = 255;
            moby->flags = moby->flags | MOBY_HIDDEN;
            if (vars->tile == 0) {
                for (k = HOVEN_WATER_TILES - 1; k >= 0; k--) {
                    hoven_ripple_patches[k].blocks = 0;
                }
                one = 1.0f;
                pool_init_tiles(hoven_ripple_patches, HOVEN_WATER_TILES);
                light_length = 0.57735f;
                pool_set_scale(one);
                look = &hoven_water_render_params;
                hoven_water_render_params.tile_width = WATER_TILE_SIZE;
                look->tile_height = WATER_TILE_SIZE;
                look->first_x = -8.0f;
                look->first_y = -8.0f;
                look->step_x = 1.0f;
                look->step_y = 1.0f;
                look->mirror_scale = 0.9f;
                look->wave_rate = 0.1f;
                angle = fast_atan2(*(float *)((light = hoven_directional_lights) + 16), *(float *)(light + 20));
                look->light_x = FastCos(angle) * light_length;
                look->light_y = FastSin(angle) * light_length;
                look->light_z = -0.57735f;
                look->texture = vars->texture + 40;
                look->second_texture = vars->second_texture + 40;
                look->second_alpha = 28;
                look->alpha = 64;
                hoven_pool_draw_tiles = hoven_ripple_patches;
                hoven_pool_draw_places = hoven_pool_tile_places;
                hoven_pool_draw_count = HOVEN_WATER_TILES;
                hoven_water_fog_far_dist = 32768.0f;
                hoven_water_fog_near_intensity = 255.0f;
                hoven_water_fog_far_intensity = 48.0f;
                hoven_water_fog_near_dist = 0;
            }
            hoven_ripple_patches[vars->tile].x = moby->pos.x;
            hoven_ripple_patches[vars->tile].y = moby->pos.y;
            hoven_ripple_patches[vars->tile].z = moby->pos.z;
            hoven_ripple_patches[vars->tile].texture = vars->texture + 40;
            hoven_ripple_patches[vars->tile].second_texture = vars->second_texture + 40;
            hoven_ripple_patches[vars->tile].second_alpha = 28;
            hoven_ripple_patches[vars->tile].alpha = 68;
            hoven_ripple_patches[vars->tile].blocks = 0xFFFF;
            pool_bind_tile(&hoven_ripple_patches[vars->tile], hoven_pool_tile_places[vars->tile]);
            moby->state = WATER_LOOKS_FOR_NEIGHBORS;
            break;
        }
        case WATER_LOOKS_FOR_NEIGHBORS: {
            int number = vars->tile;
            hoven_water_tile_slot_count = 0;
            link_hoven_water_tiles(number);
        }
            moby->state = WATER_IS_READY;
            vars->goal_z = moby->pos.z;
            break;
        case WATER_IS_READY: {
            if (moby->command & WATER_RISES) {
                vars->goal_z = vars->goal_z + 5.0f;
                vars->rises = 1;
            }
            moby->command = 1;
            if (vars->rises != 0) {
                ApproachWithVelocity(&moby->pos.z, vars->goal_z, &vars->speed, g_frame_time_sq * 4.0f,
                                     g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
                Group_CopyZToTableSlots(moby);
            }
            /* BUG: it should be both x and y (assumed): so also a hero who is only in the same row or column of
               squares gets the height of this water. */
            hero = &g_hero;
            dist_x = absolute_float(hero->motion.pos.f[0] - moby->pos.x);
            if (dist_x <= 8.0f) {
                hero->water_surface_z = moby->pos.z;
            } else {
                dist_y = absolute_float(hero->motion.pos.f[1] - moby->pos.y);
                if (dist_y <= 8.0f) {
                    hero->water_surface_z = moby->pos.z;
                }
            }
            /* a small splash somewhere, now and then */
            if (random_integer_below(200) == 0) {
                dx = random_float_between(-4.0f, 4.0f);
                splash_x = hoven_ripple_patches[vars->tile].x + dx;
                dy = random_float_between(-4.0f, 4.0f);
                tile = &hoven_ripple_patches[vars->tile];
                pool_splash(tile, 1, 1, splash_x, tile->y + dy, 1.0f, -0.05f);
            }
            break;
        }
    }

    if (vars->tile >= 0) {
        /* A tile that the camera cannot see has no blocks, so nothing is done for it. */
        hit = check_scaled_vector_bsphere(moby, 64.0f);
        is_seen = 0.0f;
        if (hit != -1) {
            is_seen = 1.0f;
        }
        if (vars->cuboid != -1 && is_point_in_cuboid(hoven_camera_pos, vars->cuboid) == 0) {
            is_seen = 0.0f;
        }
        if (is_seen == 0.0f) {
            hoven_ripple_patches[vars->tile].blocks = 0;
        } else {
            hoven_ripple_patches[vars->tile].blocks = 0xFFFF;
        }
        if (vars->tile == 0) {
            pool_flush(hoven_ripple_patches, HOVEN_WATER_TILES);
            AddDrawCallback((void *)render_level_12_water_grids, moby);
        }
    }
}

/* Draws all the water. */
void render_level_12_water_grids(void) {
    render_water_grids(hoven_ripple_patches, HOVEN_WATER_TILES);
}

/* Writes into a tile which tiles lie round it, so that the waves go on over the edges. */
void link_hoven_water_tiles(int number) {
    int i;
    PoolTile *tile = &hoven_ripple_patches[number];
    tile->neighbor[POOL_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_ROW_AFTER] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_COLUMN_AFTER] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_AFTER] = POOL_NO_NEIGHBOR;
    for (i = 0; i < HOVEN_WATER_TILES; i++) {
        PoolTile *tiles = hoven_ripple_patches;
        if (number != i) {
            PoolTile *self = &tiles[number];
            float x = self->x - tiles[i].x;
            float y = self->y - tiles[i].y;
            if (absolute_float(x) < 0.1f) {
                if (absolute_float(y - WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_ROW_BEFORE] = i;
                if (absolute_float(y + WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_ROW_AFTER] = i;
            } else if (absolute_float(y) < 0.1f) {
                if (absolute_float(x - WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_COLUMN_BEFORE] = i;
                if (absolute_float(x + WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_COLUMN_AFTER] = i;
            } else {
                if (absolute_float(x + WATER_TILE_SIZE) < 0.1f) {
                    if (absolute_float(y - WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_ROW_BEFORE] = i;
                    if (absolute_float(y + WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_AFTER] = i;
                } else if (absolute_float(x - WATER_TILE_SIZE) < 0.1f) {
                    if (absolute_float(y - WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_BEFORE] = i;
                    if (absolute_float(y + WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_COLUMN_BEFORE] = i;
                }
            }
        }
    }
}

/* ---- Anklebiters ---- */

/* How a moby walks about near its home (update_object_wander_movement). Speeds are per frame. */
typedef struct WanderState {
    Vec4f home; /* 0x00 */
    f32 radius; /* 0x10 how far it stays from walls */
    f32 speed; /* 0x14 */
    f32 turn_rate; /* 0x18 */
    f32 max_distance; /* 0x1C from its home */
    f32 hero_distance; /* 0x20 nearer than this it walks away from the hero */
    f32 heading; /* 0x24 */
    s16 is_walking; /* 0x28 */
    s16 timer; /* 0x2A until it takes another way */
    s16 min_ticks; /* 0x2C for that timer */
    s16 max_ticks; /* 0x2E */
} WanderState;

/* An animal on two short legs (class 238). What differs from one to the next comes from the level. */
typedef struct AnklebiterVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    SuckRecord suck; /* 0x060 */
    ColorFade fade; /* 0x110 */
    Knockback knock; /* 0x120 also for its fall when it drops in */
    MobyWalk walk; /* 0x180 */
    WanderState wander; /* 0x1D0 */
    JointTurn head; /* 0x200 */
    Vec4f home; /* 0x280 w not 0: it waits out of sight above this place, and drops in */
    u8 pad_290[16];
    f32 turn_velocity; /* 0x2A0 */
    f32 weave; /* 0x2A4 it runs this much to one side of its target, and changes the side */
    f32 weave_degrees; /* 0x2A8 */
    f32 range; /* 0x2AC how far it sees */
    u8 pad_2B0[8];
    s32 unk_2B8; /* 0x2B8 only written */
    s32 is_buried; /* 0x2BC 1: it hides in the snow until it comes out */
    s32 weave_timer; /* 0x2C0 */
    s32 taunt_timer; /* 0x2C4 */
    s16 dig_timer; /* 0x2C8 so those of a group do not all come out at once */
    s16 pad_2CA;
    s16 idle_timer; /* 0x2CC nothing counts it down */
    s16 pad_2CE;
    s32 area_path; /* 0x2D0 of hoven_paths, all round its place; -1 none */
    s32 stuck_ticks; /* 0x2D4 at the edge of its area */
    s32 home_ticks; /* 0x2D8 since it went home */
    s32 is_limited; /* 0x2DC 1: only MAX_ANKLEBITERS_OUT of its group are out at the same time */
    s32 *out_count; /* 0x2E0 how many that are: one number for the whole group */
    s32 count_frame; /* 0x2E4 when it was counted */
    s16 gives_up; /* 0x2E8 1: after 15 seconds it may die when it is out of sight */
    s16 age; /* 0x2EA for that: frames since it is up */
} AnklebiterVars;

enum AnklebiterState {
    BITER_STARTS = 0,
    BITER_WANDERS = 1, /* near its home */
    BITER_NOTICES = 3, /* turns to the target */
    BITER_CHASES = 4,
    BITER_BITES = 5,
    BITER_GOES_HOME = 6,
    BITER_IS_HIT = 7,
    BITER_IN_CANNON = 8,
    BITER_IS_BURIED = 9,
    BITER_GETS_UP = 10,
    BITER_WAITS_ABOVE = 11,
    BITER_DROPS_IN = 12,
    BITER_DIGS_OUT = 13,
    BITER_LANDS = 14,
    BITER_BURSTS = 15,
    BITER_DIES = 99
};

enum AnklebiterAnim {
    BITER_ANIM_STAND = 0,
    BITER_ANIM_NOTICE = 2,
    BITER_ANIM_RUN = 3,
    BITER_ANIM_BITE = 4,
    BITER_ANIM_DIE = 6,
    BITER_ANIM_DIG_OUT = 7,
    BITER_ANIM_DROP = 8,
    BITER_ANIM_LAND = 9,
    BITER_ANIM_BURIED = 12,
    BITER_ANIM_GET_UP = 13,
    BITER_ANIM_HIT = 14,
    BITER_ANIM_RUN_2 = 15, /* slower, when it wanders */
    BITER_ANIM_RUN_3 = 16,
    BITER_ANIM_TURN = 17
};

/* Moby.command of an anklebiter, set for its whole group by set_group_command */
#define BITER_TARGET_IS_NEAR 1
#define BITER_DROP_NOW 2
#define BITER_WAS_HIT 7

#define MAX_ANKLEBITERS_OUT 6
#define ANKLEBITER_LOWEST_Z 26.0f

#define ALERT_GROUP(moby, what)                 \
    if ((moby)->group != MOBY_NO_GROUP) {       \
        set_group_command((moby)->group, what); \
    }

/* A random side to weave to first */
#define START_WEAVE                                 \
    if (random_integer_below(256) & 1)              \
        vars->weave_degrees = -vars->weave_degrees; \
    vars->weave = vars->weave_degrees * DEG_TO_RAD; \
    vars->weave_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));

extern int process_moby_suck_cannon_suction(void *, void *, void *);

/* SuckHooks.pull of an anklebiter. The cannon cannot take one that is hidden. */
int process_hoven_anklebiter_suck_cannon_suction(Moby *moby, void *muzzle, void *cannon) {
    int suck_state;
    if (moby->state == BITER_IS_BURIED || moby->state == BITER_WAITS_ABOVE || moby->state == BITER_DIGS_OUT)
        return SUCK_FREE;
    suck_state = process_moby_suck_cannon_suction(moby, muzzle, cannon);
    if (suck_state) {
        ALERT_GROUP(moby, BITER_TARGET_IS_NEAR)
        moby->state = BITER_IN_CANNON;
    } else if (moby->state == BITER_IN_CANNON) {
        moby->state = BITER_WANDERS;
    }
    return suck_state;
}

extern int store_moby_in_suck_cannon(void *, void *, void *, float);

/* SuckHooks.store of an anklebiter. SuckHooks.fire has the same code but calls the function that fires it; the
   decompilation counts such copies as one function. So the arguments go on as they came, although storing needs only
   the first two. Returns 0 when the cannon could not take it (or, for the fire, could not fire it). */
int store_hoven_anklebiter_in_suck_cannon(Moby *moby, void *velocity, void *target, float height) {
    int done = store_moby_in_suck_cannon(moby, velocity, target, height);
    if (done == 0) {
        if (moby->state == BITER_IN_CANNON)
            moby->state = BITER_WANDERS;
    } else {
        moby->state = BITER_IN_CANNON;
    }
    return done;
}

extern int cancel_suck_cannon_suction(Moby *);

/* SuckHooks.cancel: the cannon lets it go, and it falls; BITER_IN_CANNON goes on until it lies on the ground. */
int cancel_hoven_anklebiter_suck_cannon_suction(Moby *moby) {
    int result = cancel_suck_cannon_suction(moby);
    if (moby->state == BITER_IS_BURIED || moby->state == BITER_WAITS_ABOVE) {
        return 0;
    }
    moby->state = BITER_IN_CANNON;
    return result;
}

extern void process_hoven_anklebiter_damage_and_alerts(struct Moby *moby);

/* Moves an anklebiter towards the height of the ground under it. */
void ease_hoven_anklebiter_height_to_ground(Moby *moby) {
    Vec4f probe;
    float ground;
    qcopy(&probe, &moby->pos);
    probe.z += 0.5f;
    ground = probe_ground_height(&probe, 0, 0.5f);
    ApproachValue(&moby->pos.z, ground, g_frame_time_sq * 27.0f);
}

/* One of the animations for running. BUG: the number is 0 or 1, so the third one is never chosen. */
void select_hoven_anklebiter_pursuit_animation(Moby *moby) {
    switch (random_integer_below(2)) {
        case 0:
            BLEND_TO(moby, BITER_ANIM_RUN, scale_ticks(8))
            break;
        case 1:
            BLEND_TO(moby, BITER_ANIM_RUN_2, scale_ticks(8))
            break;
        default:
            BLEND_TO(moby, BITER_ANIM_RUN_3, scale_ticks(8))
            break;
    }
}

/* The snow that flies when one digs itself out: speeds per second, w is the size, and the three times of a particle of
   type 2 */
extern float anklebiter_snow_start_rise_speed_min SDATA(anklebiter_snow_start_rise_speed_min);
extern float anklebiter_snow_start_rise_speed_max SDATA(anklebiter_snow_start_rise_speed_max);
extern float anklebiter_snow_end_rise_speed_min SDATA(anklebiter_snow_end_rise_speed_min);
extern float anklebiter_snow_end_rise_speed_max SDATA(anklebiter_snow_end_rise_speed_max);
extern float anklebiter_snow_end_side_speed_min SDATA(anklebiter_snow_end_side_speed_min);
extern float anklebiter_snow_end_side_speed_max SDATA(anklebiter_snow_end_side_speed_max);
extern float anklebiter_snow_start_size SDATA(anklebiter_snow_start_size);
extern float anklebiter_snow_end_size SDATA(anklebiter_snow_end_size);
extern int anklebiter_snow_in_ticks_min SDATA(anklebiter_snow_in_ticks_min);
extern int anklebiter_snow_in_ticks_max SDATA(anklebiter_snow_in_ticks_max);
extern int anklebiter_snow_mid_ticks_min SDATA(anklebiter_snow_mid_ticks_min);
extern int anklebiter_snow_mid_ticks_max SDATA(anklebiter_snow_mid_ticks_max);
extern int anklebiter_snow_out_ticks_min SDATA(anklebiter_snow_out_ticks_min);
extern int anklebiter_snow_out_ticks_max SDATA(anklebiter_snow_out_ticks_max);
extern int anklebiter_snow_start_color SDATA(anklebiter_snow_start_color); /* nearly white */
extern int anklebiter_snow_end_color SDATA(anklebiter_snow_end_color);
extern int anklebiter_snow_texture SDATA(anklebiter_snow_texture);

/* Throws up snow round a place: 27 pieces that fly up at first and then fall outwards. */
void spawn_anklebiter_snow_spray(void *pos) {
    float middle[4];
    float start[4];
    float velocity[4];
    float end_velocity[4];
    float angle;
    int i;
    int ticks1, ticks2, ticks3;
    *(VecQuad *)middle = *(VecQuad *)pos;
    i = 26;
    do {
        angle = random_angle_radians();
        qcopy(start, middle);
        start[2] = start[2] + random_float_between(-0.25f, -0.75f);
        start[0] = start[0] + random_float_between(-0.25f, 0.25f);
        start[1] = start[1] + random_float_between(-0.25f, 0.25f);
        clear_vector(velocity);
        end_velocity[0] = FastCos(angle) * (random_float_between(anklebiter_snow_end_side_speed_min,
                                                                 anklebiter_snow_end_side_speed_max) *
                                            g_frame_time);
        end_velocity[1] = FastSin(angle) * (random_float_between(anklebiter_snow_end_side_speed_min,
                                                                 anklebiter_snow_end_side_speed_max) *
                                            g_frame_time);
        *(int *)&end_velocity[2] = 0;
        velocity[2] = random_float_between(anklebiter_snow_start_rise_speed_min, anklebiter_snow_start_rise_speed_max) *
                      g_frame_time;
        end_velocity[2] =
            random_float_between(anklebiter_snow_end_rise_speed_min, anklebiter_snow_end_rise_speed_max) * g_frame_time;
        velocity[3] = anklebiter_snow_start_size;
        end_velocity[3] = anklebiter_snow_end_size;
        ticks1 = truncate_float_to_s32(
            random_float_between((float)anklebiter_snow_in_ticks_min, (float)anklebiter_snow_in_ticks_max));
        ticks2 = truncate_float_to_s32(
            random_float_between((float)anklebiter_snow_mid_ticks_min, (float)anklebiter_snow_mid_ticks_max));
        ticks3 = truncate_float_to_s32(
            random_float_between((float)anklebiter_snow_out_ticks_min, (float)anklebiter_snow_out_ticks_max));
        PartType02Spawn(start, velocity, end_velocity, anklebiter_snow_start_color, anklebiter_snow_end_color, ticks1,
                        ticks2, ticks3, anklebiter_snow_texture);
    } while (--i >= 0);
}

extern float anklebiter_drop_speed SDATA(anklebiter_drop_speed); /* 7 metres per second: to where it drops */
extern float anklebiter_drop_gravity SDATA(anklebiter_drop_gravity); /* 28: gravity while it drops */
extern u8 anklebiter_suck_anims SDATA(anklebiter_suck_anims); /* its animations in the Suck Cannon (SuckRecord.anims) */

extern int move_hoven_anklebiter_toward_heading(Moby *moby, float yaw);
extern int CarriedMobyUpdate(void *, void *);
extern void spawn_hoven_anklebiter_death_sparks(struct Moby *);

/* Two vectors to work with, or the target */
typedef union BiterScratch {
    struct {
        float a[4];
        float b[4];
    } v;
    TargetLock lock;
} BiterScratch;

/* An anklebiter. It wanders near its home until the hero comes near, or a decoy; then runs there from side to side,
   and bites. It goes home when the target is too far away. Many wait buried in the snow and dig themselves out, a few
   wait above and drop in. One that sees or feels something tells its whole group through Moby.command.
   With no life left it dies and bursts. */
void hoven_anklebiter_update(Moby *m) {
    BiterScratch work;
    Moby *other;
    float flight_time;
    AnklebiterVars *vars = (AnklebiterVars *)m->pvars;
    Moby *target;
    float angle;
    int n, first, blocked, motion;
    process_hoven_anklebiter_damage_and_alerts(m);
    set_joint_turn_cheat_scale(&vars->head, 2.2f);
    FindNearestTargetMoby(m, vars->range, &work.lock);
    target = work.lock.moby;
    if (!target)
        target = g_hero.moby;
    if (m->pos.z < ANKLEBITER_LOWEST_Z) {
        DeleteMoby(m);
        return;
    }
    switch (m->state) {
        /* Once: it is buried, waits above when its data have a home, or wanders. */
        case BITER_STARTS:
            if (vars->is_buried) {
                qcopy(&vars->home, &m->pos);
                m->state = BITER_IS_BURIED;
                BLEND_TO(m, BITER_ANIM_BURIED, 3)
                m->collision = 0;
                m->flags = (m->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF ^ MOBY_IS_TARGET);
            } else if (vars->home.w != 0.0f) {
                m->state = BITER_WAITS_ABOVE;
                m->draw_dist = 0;
                m->flags &= ~MOBY_IS_TARGET;
                m->collision = 0;
            } else {
                qcopy(&vars->home, &m->pos);
                m->state = BITER_WANDERS;
                BLEND_TO(m, BITER_ANIM_STAND, 3)
            }
            {
                int weight = 1; /* KEPT: a variable, set before the others, for the same code */
                vars->taunt_timer = 0;
                vars->unk_2B8 = 0;
                vars->knock.height = 0.5f;
                vars->info.health = 2.0f;
                vars->info.look_range = 8;
                vars->info.look_height = 5;
                vars->info.wrench_sound = weight;
                vars->knock.radius = 512;
                MoveCtl_Init(&vars->walk);
                vars->walk.radius = 909;
                vars->walk.flags |= WALK_INTO_WATER;
                vars->walk.max_speed = g_frame_time * 5.5f;
                vars->walk.max_step_up = 0.5f;
                vars->walk.max_step_down = 0.5f;
                if (vars->is_limited) {
                    first = scale_ticks(20);
                    vars->dig_timer = random_int_between(first, scale_ticks(170));
                }
                qcopy(&vars->wander.home, &m->pos);
                first = scale_ticks(120);
                vars->idle_timer = random_int_between(first, scale_ticks(700));
                qcopy(work.v.a, &m->pos);
                work.v.a[2] += 0.8f;
                m->pos.z = probe_ground_height(work.v.a, 0, 0.5f);
                if (rand() & 1)
                    m->flags |= MOBY_MIRRORED;
                vars->suck.anims = &anklebiter_suck_anims;
            }
            break;
        /* Near its home. Notices a target within its range, or goes along with its group. */
        case BITER_WANDERS: {
            float distance, yaw, off;
            distance = fast_vec_dist(&target->pos, &vars->home);
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            off = FastDiffRots(m->rot.z, yaw);
            if (distance < vars->range && absolute_float(m->pos.z - target->pos.z) < 4.0f) {
                m->state = BITER_NOTICES;
                if (off < DEG(55)) {
                    BLEND_TO(m, BITER_ANIM_NOTICE, scale_ticks(5))
                    m->anim_speed = 1.55f;
                } else
                    BLEND_TO(m, BITER_ANIM_TURN, scale_ticks(5))
            } else if (((m->command & BITER_TARGET_IS_NEAR) && random_integer_below(19) == 0) ||
                       m->command == BITER_WAS_HIT) {
                START_WEAVE
                m->state = BITER_NOTICES;
                BLEND_TO(m, BITER_ANIM_NOTICE, scale_ticks(7))
                m->command = 0;
            } else {
                BLEND_TO(m, BITER_ANIM_RUN_2, scale_ticks(14))
                n = vars->idle_timer;
                if (n > scale_ticks(20))
                    ApproachValue(&vars->wander.speed, g_frame_time * 2.5f, g_frame_time_sq * 7.0f);
                else
                    ApproachValue(&vars->wander.speed, 0.0f, g_frame_time_sq * 7.0f);
                m->anim_speed = 0.8f;
                update_object_wander_movement((char *)m, (char *)&vars->wander, 0.35f, 0.25f);
            }
            break;
        }
        /* Digs itself out when a target is near, or some time after its group was told. One with is_limited stays
           when the hero is right above it or MAX_ANKLEBITERS_OUT of the group are out. */
        case BITER_IS_BURIED:
            if (vars->is_limited) {
                if (vec_distance_xy(&m->pos, &target->pos) < 2.0f)
                    break;
                if (vars->count_frame < hoven_frame_count) {
                    vars->count_frame = hoven_frame_count;
                    n = 0;
                    get_first_moby_in_group((int *)&other, m->group, 0, 0);
                    while (other) {
                        if ((s8)other->state >= 0 && other->state != BITER_IS_BURIED)
                            n++;
                        get_next_moby_in_group((int *)&other, other, 0, 0);
                    }
                    *vars->out_count = n;
                }
                if (*vars->out_count >= MAX_ANKLEBITERS_OUT)
                    break;
            }
            FastVecSub(work.v.a, &target->pos, &m->pos);
            if (FastVecLength(work.v.a) < vars->range && absolute_float(m->pos.z - target->pos.z) < 8.0f &&
                random_integer_below(19) == 0) {
                ALERT_GROUP(m, BITER_TARGET_IS_NEAR)
            } else if (!((m->command & BITER_TARGET_IS_NEAR) && FastDecTimer(&vars->dig_timer)) &&
                       m->command != BITER_WAS_HIT)
                break;
            m->state = BITER_DIGS_OUT;
            BLEND_TO(m, BITER_ANIM_DIG_OUT, 1)
            m->flags |= MOBY_IS_TARGET;
            *(long long *)work.v.b = *(long long *)&m->pos;
            spawn_anklebiter_snow_spray(work.v.b);
            break;
        /* Then it chases. */
        case BITER_DIGS_OUT: {
            int collision = m->pclass->collision;
            m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            m->collision = collision;
            angle = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, angle, &vars->turn_velocity, 0.03f, 0.3f, g_frame_time * DEG(360));
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                START_WEAVE
                m->state = BITER_CHASES;
                vars->stuck_ticks = 0;
                select_hoven_anklebiter_pursuit_animation(m);
                m->command = 0;
            }
            break;
        }
        /* Turns to its home. Jumps down there when a target is near, and tells the group to do the same. */
        case BITER_WAITS_ABOVE:
            angle = fast_atan2(vars->home.x - m->pos.x, vars->home.y - m->pos.y);
            MobySpringTurn(m, angle, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            FastVecSub(work.v.a, &target->pos, &vars->home);
            if ((FastVecLength(work.v.a) < vars->range && absolute_float(vars->home.z - target->pos.z) < 8.0f) ||
                m->command == BITER_DROP_NOW) {
                ALERT_GROUP(m, BITER_DROP_NOW)
                m->draw_dist = 64;
                vars->knock.drag = 0.0f;
                vars->knock.gravity = anklebiter_drop_gravity * g_frame_time_sq;
                vars->knock.speed = anklebiter_drop_speed * g_frame_time;
                /* BUG: gravity per second with a speed per frame */
                vars->knock.rise_speed = get_jump_rise_speed(&m->pos, &vars->home, &flight_time, vars->knock.speed,
                                                             -anklebiter_drop_gravity);
                vars->knock.flags = KNOCK_NO_TURN | 1;
                vars->knock.unk_3D = 0;
                InitKnockback(m, &vars->knock, m->rot.z, BITER_ANIM_DROP, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                m->state = BITER_DROPS_IN;
                m->flags |= MOBY_IS_TARGET;
                m->collision = m->pclass->collision;
            }
            break;
        /* Until it lands. */
        case BITER_DROPS_IN:
            if (step_moby_motion(m, &vars->knock) & KNOCK_HIT_GROUND) {
                m->state = BITER_LANDS;
                if (m->next_seq != BITER_ANIM_LAND)
                    MobyBlendAnimation(m, BITER_ANIM_LAND, 8, scale_ticks(7));
                return;
            }
            if (m->pos.z < 0.0f) {
                DeleteMoby(m);
                return;
            }
            break;
        /* Then it chases. */
        case BITER_LANDS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = BITER_CHASES;
                vars->stuck_ticks = 0;
                START_WEAVE
                select_hoven_anklebiter_pursuit_animation(m);
            }
            break;
        /* Turns to the target, then chases. */
        case BITER_NOTICES:
            angle = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, angle, &vars->turn_velocity, 0.03f, 0.3f, g_frame_time * DEG(360));
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = BITER_CHASES;
                vars->stuck_ticks = 0;
                select_hoven_anklebiter_pursuit_animation(m);
            }
            break;
        /* Runs to the target from side to side. Bites within 1.5. Goes home when the way is blocked, or when the
           target is too far from its home and the group has nothing. */
        case BITER_CHASES: {
            float yaw, look, limit;
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            look = FastSubRots(yaw, m->rot.z);
            limit = DEG(40);
            if (look > limit || (limit = -DEG(40), look < limit))
                look = limit;
            vars->head.yaw = look;
            if (move_hoven_anklebiter_toward_heading(m, FastAddRots(yaw, vars->weave)) == WALK_BLOCKED) {
                m->state = BITER_GOES_HOME;
                vars->home_ticks = 0;
            } else {
                if (fast_dec_timer(&vars->weave_timer)) {
                    vars->weave_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                    vars->weave = -vars->weave;
                }
                FastVecSub(work.v.a, &target->pos, &vars->home);
                if (vec_distance_xy(&m->pos, &target->pos) < 1.5f) {
                    m->state = BITER_BITES;
                    BLEND_TO(m, BITER_ANIM_BITE, scale_ticks(5))
                } else if (FastVecLength(work.v.a) < vars->range + 5.5f &&
                           absolute_float(m->pos.z - target->pos.z) < 4.4f) {
                    ALERT_GROUP(m, BITER_TARGET_IS_NEAR)
                } else if (m->command != BITER_TARGET_IS_NEAR && random_integer_below(9) == 0) {
                    m->state = BITER_GOES_HOME;
                    vars->home_ticks = 0;
                }
            }
            m->command = 0;
            break;
        }
        /* Hurts at frame 13. Chases again when the target is 2 away or more. */
        case BITER_BITES:
            /* BUG: this makes the animation of the hero faster, not its own (assumed). */
            g_hero.moby->anim_speed = 1.3f;
            angle = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, angle, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            if (m->seq == m->next_seq && moby_anim_passes_frame(m, 13.0f) &&
                absolute_float(m->pos.z - target->pos.z) < 0.5f && vec_distance_xy(&m->pos, &target->pos) < 2.0f &&
                FastDiffRots(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), m->rot.z) < DEG(15)) {
                work.v.a[0] = FastCos(m->rot.z) * 0.2f;
                work.v.a[1] = FastSin(m->rot.z) * 0.2f;
                work.v.a[2] = 0.0f;
                qcopy(work.v.b, &target->pos);
                work.v.b[2] += 0.75f;
                PostHitMessage(target, (int)m, HIT_HURTS_HERO, work.v.b, work.v.a, 1.0f);
            }
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && vec_distance_xy(&m->pos, &target->pos) >= 2.0f) {
                m->state = BITER_CHASES;
                vars->stuck_ticks = 0;
                select_hoven_anklebiter_pursuit_animation(m);
            }
            break;
        /* Runs home. Chases again when the target is in range after a while, or when the group is told, but only
           while the hero is in its area. */
        case BITER_GOES_HOME: {
            float distance;
            move_hoven_anklebiter_toward_heading(m, fast_atan2(vars->home.x - m->pos.x, vars->home.y - m->pos.y));
            if (vec_distance_xy(&m->pos, &vars->home) < 2.0f) {
                m->state = BITER_WANDERS;
                BLEND_TO(m, BITER_ANIM_STAND, scale_ticks(7))
            }
            distance = fast_vec_dist(&target->pos, &vars->home);
            vars->home_ticks++;
            blocked = 0;
            if (vars->area_path != -1) {
                LevelPath *path = hoven_paths[vars->area_path];
                blocked = point_in_path_xy(&g_hero.motion.pos, path->points, path->count) == 0;
            }
            if (!blocked) {
                if (distance < vars->range) {
                    if (vars->home_ticks > scale_ticks(70)) {
                        ALERT_GROUP(m, BITER_TARGET_IS_NEAR)
                        m->state = BITER_CHASES;
                        vars->stuck_ticks = 0;
                        select_hoven_anklebiter_pursuit_animation(m);
                    }
                } else if (m->command == BITER_TARGET_IS_NEAR) {
                    m->state = BITER_CHASES;
                    vars->stuck_ticks = 0;
                    select_hoven_anklebiter_pursuit_animation(m);
                }
            }
            m->command = 0;
            break;
        }
        /* Thrown by a hit. Gets up when it lands. */
        case BITER_IS_HIT:
            ALERT_GROUP(m, BITER_TARGET_IS_NEAR)
            if (step_moby_motion(m, &vars->knock) & KNOCK_HIT_GROUND) {
                m->state = BITER_GETS_UP;
                if (m->next_seq != BITER_ANIM_GET_UP)
                    MobyBlendAnimation(m, BITER_ANIM_GET_UP, 8, scale_ticks(8));
                return;
            }
            if (m->pos.z < 27.0f) {
                DeleteMoby(m);
                return;
            }
            break;
        /* The Suck Cannon has it. When that is over it goes home. */
        case BITER_IN_CANNON:
            if (CarriedMobyUpdate(m, &vars->knock)) {
                m->state = BITER_GOES_HOME;
                vars->home_ticks = 0;
                vars->suck.state = SUCK_FREE;
            }
            break;
        /* After frame 29 it chases. */
        case BITER_GETS_UP:
            if (get_moby_anim_frame(m) > 29.0f) {
                m->state = BITER_CHASES;
                vars->stuck_ticks = 0;
                select_hoven_anklebiter_pursuit_animation(m);
                return;
            }
            break;
        /* Thrown by the last hit. Gives its bolts, then bursts. */
        case BITER_DIES:
            motion = step_moby_motion(m, &vars->knock);
            if ((motion & KNOCK_ANIM_ENDED) || (get_moby_anim_frame(m) > 37.0f && m->seq == m->next_seq)) {
                m->anim_speed = 0.0f;
                SetDeathBits(m, 0, -1);
                m->state = BITER_BURSTS;
                m->flags |= MOBY_SEE_THROUGH;
            } else if (m->pos.z < 10.0f) {
                SetDeathBits(m, 0, -1);
                {
                    DeleteMoby(m);
                    return;
                }
            } else if (motion & KNOCK_HIT_GROUND)
                spawn_ground_puff_near_moby((char *)m);
            break;
        /* One frame: snow, sparks, and it is gone. */
        case BITER_BURSTS:
            spawn_ground_puff_near_moby((char *)m);
            spawn_hoven_anklebiter_death_sparks(m);
            spawn_hoven_anklebiter_death_sparks(m);
            {
                DeleteMoby(m);
                return;
            }
    }
    if (m->visible && m->state != BITER_IS_BURIED && m->state != BITER_IN_CANNON) {
        update_joint_turn(m, &vars->head, 0, g_frame_scale_sq * 0.018f, g_frame_scale_sq * 0.3f);
        if (m->visible && fast_vec_dist(&m->pos, hoven_camera_pos) < 28.0f) {
            set_ground_height_band(m);
            m->shadow_range = 22;
        }
    }
    return;
}

/* Turns an anklebiter and lets it run on. At the edge of its area it is put on the edge; after 10 ticks of hardly
   moving there it counts as blocked. Returns WALK_*. */
int move_hoven_anklebiter_toward_heading(Moby *moby, float yaw) {
    float old_pos[4];
    float ahead[4];
    float step[4];
    float edge[4];
    float back = 0.05f;
    float from[4];
    float way[4];
    AnklebiterVars *vars;
    int result;
    vars = (AnklebiterVars *)moby->pvars;
    *(VecQuad *)old_pos = *(VecQuad *)&moby->pos;
    ease_hoven_anklebiter_height_to_ground(moby);
    MobySpringTurn(moby, yaw, &vars->turn_velocity, back, 0.3f, 0.2f);
    ahead[0] = FastCos(moby->rot.z) * 2;
    ahead[1] = FastSin(moby->rot.z) * 2;
    ahead[2] = 0;
    result = MobySteerToward(moby, &vars->walk, ahead, (char *)step, 1.0f);
    if (vars->area_path != -1) {
        float *p_way = way;
        FastVecSub(p_way, old_pos, &moby->pos);
        vec_scale_to_length(p_way, p_way, back);
        FastVecAdd(from, old_pos, p_way);
        if (find_path_crossing(vars->area_path, &moby->pos, from, edge)) {
            LevelPath *path = hoven_paths[vars->area_path];
            if (point_in_path_xy(&moby->pos, path->points, path->count) == 0) {
                *(VecQuad *)&moby->pos = *(VecQuad *)edge;
            }
            if (fast_vec_dist(&moby->pos, old_pos) < g_frame_time * 0.5f) {
                vars->stuck_ticks = vars->stuck_ticks + 1;
                if (scale_ticks(10) < vars->stuck_ticks)
                    result = WALK_BLOCKED;
            } else {
                vars->stuck_ticks = 0;
            }
        }
    }
    return result;
}

/* The bits that fly from a hit anklebiter: so many bursts with so many bits each, how far apart, speeds per second,
   sizes, colours and times */
extern int l12_anklebiter_spark_burst_count SDATA(l12_anklebiter_spark_burst_count);
extern int l12_anklebiter_sparks_per_burst SDATA(l12_anklebiter_sparks_per_burst);
extern float l12_anklebiter_spark_burst_origin_jitter SDATA(l12_anklebiter_spark_burst_origin_jitter);
extern float l12_anklebiter_spark_position_jitter SDATA(l12_anklebiter_spark_position_jitter);
extern float l12_anklebiter_spark_velocity_jitter_scale SDATA(l12_anklebiter_spark_velocity_jitter_scale);
extern float l12_anklebiter_spark_horizontal_speed_range_start SDATA(l12_anklebiter_spark_horizontal_speed_range_start);
extern float l12_anklebiter_spark_horizontal_speed_range_end SDATA(l12_anklebiter_spark_horizontal_speed_range_end);
extern float l12_anklebiter_spark_vertical_speed_range_start SDATA(l12_anklebiter_spark_vertical_speed_range_start);
extern float l12_anklebiter_spark_vertical_speed_range_end SDATA(l12_anklebiter_spark_vertical_speed_range_end);
extern float l12_anklebiter_spark_downward_velocity_scale SDATA(l12_anklebiter_spark_downward_velocity_scale);
extern float l12_anklebiter_spark_start_size SDATA(l12_anklebiter_spark_start_size);
extern float l12_anklebiter_spark_end_size SDATA(l12_anklebiter_spark_end_size);
extern int l12_anklebiter_spark_start_color_range_start SDATA(l12_anklebiter_spark_start_color_range_start);
extern int l12_anklebiter_spark_end_color_range_start SDATA(l12_anklebiter_spark_end_color_range_start);
extern int l12_anklebiter_spark_start_color_range_end SDATA(l12_anklebiter_spark_start_color_range_end);
extern int l12_anklebiter_spark_end_color_range_end SDATA(l12_anklebiter_spark_end_color_range_end);
extern int l12_anklebiter_spark_in_ticks SDATA(l12_anklebiter_spark_in_ticks);
extern int l12_anklebiter_spark_mid_ticks SDATA(l12_anklebiter_spark_mid_ticks);
extern int l12_anklebiter_spark_out_ticks_base SDATA(l12_anklebiter_spark_out_ticks_base);

/* Bits fly from an anklebiter that was hit, or that bursts: then half as many again, lower and slower. */
void spawn_hoven_anklebiter_death_sparks(struct Moby *mp) {
    Moby *moby = mp;
    float start[4];
    float velocity[4];
    float end_velocity[4];
    float carried[4];
    AnklebiterVars *vars;
    float speed;
    float rise;
    float angle;
    float r;
    int n = l12_anklebiter_spark_burst_count;
    int i;
    int j;
    int fade_ticks;
    int ticks2, ticks1, end_color, color, ticks3;
    vars = (AnklebiterVars *)moby->pvars;
    if (moby->state == BITER_BURSTS) {
        n = truncate_float_to_s32((float)n * 1.5f);
    }
    for (i = 0; i < n; i++) {
        {
            float *p_start = start;
            char *pos = &moby->pos;
            float *to = p_start;
            qcopy_nc(to, pos);
        }
        add_random_offset_to_vector_xyz(start, (l12_anklebiter_spark_burst_origin_jitter));
        start[2] = start[2] + 0.55f;
        angle = random_angle_radians();
        speed = random_float_between((l12_anklebiter_spark_horizontal_speed_range_start),
                                     (l12_anklebiter_spark_horizontal_speed_range_end));
        rise = random_float_between((l12_anklebiter_spark_vertical_speed_range_start),
                                    (l12_anklebiter_spark_vertical_speed_range_end));
        if (moby->state == BITER_BURSTS) {
            speed = speed * 0.55f;
            rise = rise * 0.55f;
            start[2] = start[2] - 0.2f;
        }
        r = FastCos(angle);
        velocity[0] = r * (speed * g_frame_time);
        r = FastSin(angle);
        velocity[1] = r * (speed * g_frame_time);
        velocity[2] = (rise * g_frame_time) + 0.0f;
        FastVecScale(carried, &vars->knock.velocity, 0.5f);
        carried[2] = 0.0f;
        FastVecAdd(velocity, velocity, carried);
        qcopy(end_velocity, velocity);
        fade_ticks = scale_ticks((l12_anklebiter_spark_mid_ticks));
        end_velocity[2] =
            end_velocity[2] - ((l12_anklebiter_spark_downward_velocity_scale)*g_frame_time_sq) * (float)fade_ticks;
        for (j = 0; j < (l12_anklebiter_sparks_per_burst); j++) {
            r = random_float_between(0.5f, 1.5f);
            velocity[3] = r * l12_anklebiter_spark_start_size;
            end_velocity[3] = r * l12_anklebiter_spark_end_size;
            add_random_offset_to_vector_xyz(start, (l12_anklebiter_spark_position_jitter));
            add_random_offset_to_vector_xyz(end_velocity, (l12_anklebiter_spark_velocity_jitter_scale)*g_frame_time);
            r = random_float_between(0.0f, 1.0f);
            color = FastTweenColor((l12_anklebiter_spark_start_color_range_start),
                                   (l12_anklebiter_spark_start_color_range_end), r);
            r = random_float_between(0.0f, 1.0f);
            end_color = FastTweenColor((l12_anklebiter_spark_end_color_range_start),
                                       (l12_anklebiter_spark_end_color_range_end), r);
            ticks1 = scale_ticks((l12_anklebiter_spark_in_ticks));
            ticks2 = scale_ticks((l12_anklebiter_spark_mid_ticks));
            r = random_float_between((float)(l12_anklebiter_spark_out_ticks_base) * 0.5f,
                                     (float)(l12_anklebiter_spark_out_ticks_base) * 2.5f);
            r = scale_frames(r);
            ticks3 = truncate_float_to_s32(r);
            PartType02Spawn(start, velocity, end_velocity, color, end_color, ticks1, ticks2, ticks3, -1);
        }
    }
}

extern f32 anklebiter_hit_rise_speed SDATA(anklebiter_hit_rise_speed); /* 7.5 metres per second: up, after a hit */
extern f32 anklebiter_hit_speed SDATA(anklebiter_hit_speed); /* 3.8: away */
extern s32 g_hero_moby;

/* The part of an anklebiter's frame that is the same in all states: a Taunter lets it see 20 metres far instead of 12
   for four seconds, unless it is still hidden; one with gives_up that has been up for 15 seconds hits itself now and
   then while it is out of sight, so that a group with 4 or more left gets smaller; and hits, which throw it away or
   kill it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/entities/002bf140.c, FUN_L12_002e3528. */
void process_hoven_anklebiter_damage_and_alerts(struct Moby *moby) {
    AnklebiterVars *vars = (AnklebiterVars *)moby->pvars;
    Vec4 v;
    s32 result;
    f32 damage;
    f32 death_yaw;
    f32 yaw;
    HitMessage *hit;

    if (vars->info.taunter != 0) {
        vars->info.taunter = 0;
        vars->taunt_timer = scale_ticks(240);
    }
    if (moby->state != BITER_IS_BURIED && moby->state != BITER_WAITS_ABOVE && moby->state != BITER_STARTS) {
        if (fast_dec_timer(&vars->taunt_timer)) {
            vars->range = 12.0f;
        } else {
            vars->range = 20.0f;
        }
    }
    if (vars->gives_up != 0 && moby->state != BITER_IS_BURIED) {
        s16 n = ++vars->age;
        if (scale_ticks(60) * 15 < n && moby->visible == 0 && moby->group < 255 &&
            count_active_moby_group_members(moby->group, -1) >= 4 && random_integer_below(69) == 0) {
            v.f[0] = FastCos(FastAddRots(moby->rot.z, DEG(180)));
            v.f[1] = FastSin(FastAddRots(moby->rot.z, DEG(180)));
            v.f[2] = 0.0f;
            PostHitMessage(moby, g_hero_moby, HIT_FROM_MOBY, &moby->pos, v.f, 1.0f);
        }
    }
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    damage = 0.0f;
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (hit != 0 && moby->state != BITER_DIES && moby->state != BITER_IN_CANNON) {
        ALERT_GROUP(moby, BITER_WAS_HIT)
        if (damage != 0.0f) {
            vars->info.health -= damage;
            vars->knock.gravity = 0.008f;
            vars->knock.drag = 0.0005f;
            vars->knock.speed = anklebiter_hit_speed * g_frame_time;
            vars->knock.rise_speed = anklebiter_hit_rise_speed * g_frame_time;
            vars->knock.unk_3D = 0;
            vars->knock.flags = 9;
            vars->knock.bounce = 1.0f;
            vars->knock.unk_34 = 1.0f;
            vars->knock.unk_38 = 1.0f;
            if (vars->info.health <= 0.0f) {
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.speed = g_frame_time * 8.0f;
                vars->knock.rise_speed = g_frame_time * 10.0f;
                v.q = hit->push.q;
                split_hit_push(&v, &death_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, death_yaw, BITER_ANIM_DIE, 1, 0);
                vars->knock.top_anim_time = 11.0f;
                vars->knock.land_anim_time = 18.0f;
                moby->state = BITER_DIES;
                vars->fade.color[0] = 120;
                StartColorFade(moby, &vars->fade);
            } else {
                v.q = hit->push.q;
                split_hit_push(&v, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, BITER_ANIM_HIT, 1, 0);
                vars->knock.land_anim_time = vars->knock.top_anim_time = -1.0f;
                moby->state = BITER_IS_HIT;
                vars->fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->fade);
            }
            spawn_hoven_anklebiter_death_sparks(moby);
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
}

/* ---- Flying platforms ---- */

/* A platform that the hero can ride (class 240) */
typedef struct FlyingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its velocity is that of the platform */
    MobyRide ride; /* 0x60 */
    PathWalk walk; /* 0xA0 its state is a FlyingPlatformWay; of PLATFORM_GOES_ROUND the points it goes on at a time */
    f32 unk_C0[4]; /* 0xC0 0.02, 0.01, 0.035, 0 in all, as behind the PathWalk of other mobys; nothing reads them */
    f32 max_speed; /* 0xD0 per second; 0 in the level: the normal one of its kind */
    f32 acceleration; /* 0xD4 per second */
    f32 swing; /* 0xD8 an angle: how far it is between the two points */
    s32 enemies; /* 0xDC it does nothing until this group of mobys is dead, -1 none */
    s32 wait_ticks; /* 0xE0 */
    s32 kind; /* 0xE4 */
    f32 roll_step; /* 0xE8 while it falls */
    f32 pitch_step; /* 0xEC */
    s32 water_tile; /* 0xF0 of hoven_mobys: the water that it floats on */
    s32 unk_F4; /* 0xF4 120, 20 or 0 in the level; nothing reads it */
    f32 yaw_velocity; /* 0xF8 */
    s32 blocker; /* 0xFC of hoven_mobys: it does nothing until this one is gone, -1 none */
} FlyingPlatformVars;

/* PathWalk.state of a swinging platform. The end of a wait turns it over; nothing starts a wait here. */
enum FlyingPlatformWay { PLATFORM_WAY_OUT = 1, PLATFORM_WAY_BACK = 2 };

enum FlyingPlatformKind {
    PLATFORM_GOES_ROUND = 0, /* a path */
    PLATFORM_SWINGS = 1, /* between two points; most are like this */
    PLATFORM_SWINGS_UPRIGHT = 2, /* the same, standing on its edge */
    PLATFORM_HIDDEN = 3,
    PLATFORM_FLOATS_ON_WATER = 4
};

/* Nothing in this file sets the states 3, 5, 6 and 8. */
enum FlyingPlatformState {
    PLATFORM_STARTS = 0,
    PLATFORM_IS_HIDDEN = 1,
    PLATFORM_SWINGING = 2,
    PLATFORM_WAITS = 3, /* wait_ticks, then PLATFORM_SWINGING */
    PLATFORM_SWINGING_UPRIGHT = 4,
    PLATFORM_WAITS_UPRIGHT = 5,
    PLATFORM_FLIES_UP = 6, /* and is deleted out of sight */
    PLATFORM_GOING_ROUND = 7,
    PLATFORM_FALLS = 8, /* to its path, or until it bursts on something */
    PLATFORM_FLOATS = 9
};

extern Moby *hoven_mobys MACRO_ADDR;
extern Vec4f platform_exhaust_local_offset
    SDATA(platform_exhaust_local_offset); /* the left nozzle; the right one is its mirror image */
extern float platform_tilt_approach_divisor SDATA(platform_tilt_approach_divisor); /* 15 */
extern float platform_tilt_offset_divisor SDATA(platform_tilt_offset_divisor); /* 8 */

/* Fire and smoke from the two nozzles of a platform. */
void emit_platform_exhaust_effects(char *m) {
    Moby *moby = (Moby *)m;
    float fire_velocity[4];
    float smoke_velocity[4];
    float left[4];
    float right[4];
    float unused[4];
    if (moby->visible == 0)
        return;
    clear_vector(unused);
    fire_velocity[0] = -random_float_between(0.0f, g_frame_time * 5.0f);
    fire_velocity[1] = random_float_between(-(g_frame_time * 2.0f), g_frame_time * 2.0f);
    fire_velocity[2] = random_float_between(-(g_frame_time * 2.0f), g_frame_time * 2.0f);
    transform_vector_by_basis(fire_velocity, fire_velocity, &moby->rot_row0);
    transform_vector_by_basis(left, &platform_exhaust_local_offset, &moby->rot_row0);
    FastVecAdd(left, left, &moby->pos);
    smoke_velocity[0] = -random_float_between(0.0f, g_frame_time);
    smoke_velocity[1] = random_float_between(-g_frame_time, g_frame_time);
    smoke_velocity[2] = random_float_between(-g_frame_time, g_frame_time);
    transform_vector_by_basis(smoke_velocity, smoke_velocity, &moby->rot_row0);
    qcopy(right, &platform_exhaust_local_offset);
    right[1] = -right[1];
    transform_vector_by_basis(right, right, &moby->rot_row0);
    FastVecAdd(right, right, &moby->pos);
    spawn_spark_particle(left, fire_velocity, 0x4F007FFF, 0x1FFFFFFF,
                         random_int_between(scale_ticks(8), scale_ticks(17)), 1, 10000.0f);
    spawn_drifting_glow_particle(left, 0.05f, 1.01f, 1.03f, 6, smoke_velocity, 30000.0f, 0x404040);
    spawn_spark_particle(right, fire_velocity, 0x4F007FFF, 0x1FFFFFFF,
                         random_int_between(scale_ticks(8), scale_ticks(17)), 1, 10000.0f);
    spawn_drifting_glow_particle(right, 0.05f, 1.01f, 1.03f, 6, smoke_velocity, 30000.0f, 0x404040);
}

/* Moves a platform towards `target`, and turns it to the angles `rot`. With `brakes` it slows down in time to stop
   there.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/entities/002bf140.c, FUN_L12_002e3c08. */
void steer_platform_toward_target(Moby *m, float *rot, void *target, int unused, int brakes) {
    FlyingPlatformVars *vars = (FlyingPlatformVars *)m->pvars;
    float way[4];
    float distance;
    float speed;
    float step;
    float max_turn = DEG(110);
    FastVecSub(way, target, &m->pos);
    distance = FastVecLength(way);
    speed = FastVecLength(&vars->info.velocity);
    if (brakes) {
        if (speed == 0.0f)
            speed = g_frame_time * 0.01f;
        step = vars->acceleration * g_frame_time_sq;
        if (step < speed * speed / (distance + distance))
            speed -= step;
        else if (speed < vars->max_speed * g_frame_time)
            speed += step;
    } else {
        if (speed < vars->max_speed * g_frame_time)
            speed += vars->acceleration * g_frame_time_sq;
        else if (vars->max_speed * g_frame_time < speed)
            speed -= vars->acceleration * g_frame_time_sq;
    }
    vec_scale_to_length(&vars->info.velocity, way, speed);
    ApproachValue(&m->rot.x, rot[0], FastDiffRots(rot[0], m->rot.x) / (platform_tilt_approach_divisor));
    ApproachValue(&m->rot.y, rot[1], FastDiffRots(rot[1], m->rot.y) / (platform_tilt_approach_divisor));
    spring_angle(&m->rot.z, rot[2], &vars->yaw_velocity, 0, g_frame_scale_sq * 0.005f, g_frame_scale_sq * 0.3f,
                 g_frame_time * max_turn);
    FastVecAdd(&m->pos, &m->pos, &vars->info.velocity);
}

/* The angles rot[0] and rot[1] of a platform: it leans to the side where the hero stands, or is level when nobody is on
   it. */
void compute_platform_target_tilt(char *m, float *rot, int hero_is_on) {
    Moby *moby = (Moby *)m;
    float turn[4];
    float offset[4];
    float matrix[16];
    float divisor;
    if (hero_is_on) {
        FastVecSub(offset, &g_hero.motion.pos, &moby->pos);
        clear_vector(turn);
        turn[2] = -moby->rot.z;
        euler_to_matrix(matrix, turn);
        transform_vector(offset, offset, matrix);
        divisor = platform_tilt_offset_divisor;
        rot[1] = offset[0] / divisor;
        rot[0] = -offset[1] / divisor;
    } else {
        rot[0] = 0;
        rot[1] = 0;
    }
}

/* Steers a platform to `target`, leaning to the hero when they stand on it. */
#define STEER_PLATFORM(rot_, target, brakes)                         \
    if (is_hero_on_moby(moby)) {                                     \
        compute_platform_target_tilt((char *)moby, rot_, 1);         \
        steer_platform_toward_target(moby, rot_, target, 1, brakes); \
    } else {                                                         \
        compute_platform_target_tilt((char *)moby, rot_, 0);         \
        steer_platform_toward_target(moby, rot_, target, 0, brakes); \
    }

/* How far a swinging platform is between its two points, 0 to 1, from the angle vars->swing */
#define PLATFORM_SWING(t)                                           \
    vars->swing = FastAddRots(vars->swing, g_frame_time * DEG(70)); \
    t = FastSin(vars->swing);                                       \
    if (vars->swing > DEG(90) && vars->swing < DEG(180))            \
        t = 2.0f - t;                                               \
    if (vars->swing > -DEG(180) && vars->swing < -DEG(90))          \
        t = 2.0f - t;                                               \
    t = t * 0.5f;                                                   \
    t = t + 0.5f;                                                   \
    if (t > 1.0f)                                                   \
        t = t - 2.0f;                                               \
    t = absolute_float(t);

#define TURN_BACK(walk_)                     \
    if ((walk_).state == PLATFORM_WAY_OUT) { \
        (walk_).state = PLATFORM_WAY_BACK;   \
    } else {                                 \
        (walk_).state = PLATFORM_WAY_OUT;    \
    }

/* A flying platform. What it does depends on its kind, from the level. */
void HovenPlatformUpdate(Moby *moby) {
    float old_pos[4];
    float old_rot[4];
    float step[4];
    float a[4]; /* the angles it goes to, or a place */
    float b[4];
    float way[4];
    FlyingPlatformVars *vars;

    vars = (FlyingPlatformVars *)moby->pvars;
    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    if (moby->state != PLATFORM_STARTS && vars->blocker != -1 && (s8)hoven_mobys[vars->blocker].state >= 0) {
        emit_platform_exhaust_effects((char *)moby);
        return;
    }
    if (moby->state != PLATFORM_STARTS && vars->enemies != -1 &&
        count_active_moby_group_members(vars->enemies, -1) != 0) {
        emit_platform_exhaust_effects((char *)moby);
        return;
    }
    switch (moby->state) {
        case PLATFORM_STARTS:
            switch (vars->kind) {
                case PLATFORM_GOES_ROUND:
                    moby->collision = moby->pclass->collision;
                    vars->walk.path = hoven_paths[vars->walk.path_number];
                    vars->walk.point = 0;
                    vars->walk.state = 1;
                    if (vars->max_speed == 0.0f)
                        vars->max_speed = 6.0f;
                    if (vars->acceleration == 0.0f)
                        vars->acceleration = 6.0f;
                    vars->info.flags |= MOBY_INFO_LEDGE | MOBY_INFO_NO_WALK_GROUND;
                    clear_vector(&vars->info.velocity);
                    moby->state = PLATFORM_GOING_ROUND;
                    break;
                case PLATFORM_SWINGS:
                    moby->collision = moby->pclass->collision;
                    vars->walk.path = hoven_paths[vars->walk.path_number];
                    vars->walk.point = 0;
                    vars->walk.state = PLATFORM_WAY_OUT;
                    if (vars->acceleration == 0.0f)
                        vars->acceleration = 2.0f;
                    if (vars->max_speed == 0.0f)
                        vars->max_speed = 4.0f;
                    vars->swing = random_angle_radians();
                    vars->info.flags |= MOBY_INFO_LEDGE | MOBY_INFO_NO_WALK_GROUND;
                    clear_vector(&vars->info.velocity);
                    moby->state = PLATFORM_SWINGING;
                    break;
                case PLATFORM_SWINGS_UPRIGHT:
                    moby->collision = moby->pclass->collision;
                    moby->rot.y = -DEG(90);
                    moby->rot.z = moby->rot.z + DEG(180);
                    vars->walk.path = hoven_paths[vars->walk.path_number];
                    vars->walk.point = 0;
                    vars->walk.state = PLATFORM_WAY_OUT;
                    if (vars->acceleration == 0.0f)
                        vars->acceleration = 8.0f;
                    if (vars->max_speed == 0.0f)
                        vars->max_speed = 8.0f;
                    clear_vector(&vars->info.velocity);
                    moby->state = PLATFORM_SWINGING_UPRIGHT;
                    break;
                case PLATFORM_HIDDEN:
                    moby->draw_dist = 0;
                    moby->state = PLATFORM_IS_HIDDEN;
                    moby->collision = 0;
                    break;
                case PLATFORM_FLOATS_ON_WATER:
                    moby->state = PLATFORM_FLOATS;
                    vars->acceleration = 4.0f;
                    vars->max_speed = 4.0f;
                    vars->info.flags &= 0xFFFF ^ MOBY_INFO_LEDGE;
                    break;
            }
            break;
        case PLATFORM_GOING_ROUND: {
            PathWalk *walk = &vars->walk;
            LevelPath *path;
            int next;
            emit_platform_exhaust_effects((char *)moby);
            path = walk->path;
            next = (walk->point + path->count + walk->state) % path->count;
            qcopy(b, &path->points[next]);
            if (fast_vec_dist(&moby->pos, &path->points[next]) < 0.5f) {
                vars->walk.point = next;
                if (vars->walk.path->points[next].w != -1.0f) {
                    vars->max_speed = vars->walk.path->points[next].w;
                }
            }
            FastVecSub(way, b, &moby->pos);
            a[2] = fast_atan2(way[0], way[1]);
            STEER_PLATFORM(a, b, 0)
            break;
        }
        case PLATFORM_SWINGING: {
            LevelPath *path = vars->walk.path;
            float t;
            vars->acceleration = 0.0f;
            PLATFORM_SWING(t)
            *(VecQuad *)a = *(VecQuad *)&path->points[0];
            *(VecQuad *)b = *(VecQuad *)&path->points[1];
            interpolate_vector(&moby->pos, a, b, t);
            a[2] = moby->rot.z;
            STEER_PLATFORM(a, &moby->pos, 1)
            break;
        }
        case PLATFORM_SWINGING_UPRIGHT: {
            LevelPath *path = vars->walk.path;
            float t;
            PLATFORM_SWING(t)
            *(VecQuad *)a = *(VecQuad *)&path->points[0];
            *(VecQuad *)b = *(VecQuad *)&path->points[1];
            interpolate_vector(&moby->pos, a, b, t);
            moby->rot.y = -DEG(90);
            break;
        }
        case PLATFORM_WAITS:
            a[2] = moby->rot.z;
            if (fast_dec_timer(&vars->wait_ticks)) {
                TURN_BACK(vars->walk)
                moby->state = PLATFORM_SWINGING;
            }
            STEER_PLATFORM(a, &moby->pos, 1)
            break;
        case PLATFORM_WAITS_UPRIGHT:
            if (fast_dec_timer(&vars->wait_ticks)) {
                TURN_BACK(vars->walk)
                moby->state = PLATFORM_SWINGING_UPRIGHT;
            }
            if (vars->walk.state == PLATFORM_WAY_BACK) {
                emit_platform_exhaust_effects((char *)moby);
            }
            qcopy(a, &moby->rot);
            steer_platform_toward_target(moby, a, &moby->pos, 0, 1);
            break;
        case PLATFORM_FLIES_UP:
            if (FastVecLength(&vars->info.velocity) < g_frame_time * 6.0f) {
                vars->info.velocity.z = vars->info.velocity.z + g_frame_time_sq * 6.0f;
            }
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            if (moby->visible == 0) {
                DeleteMoby(moby);
            }
            break;
        case PLATFORM_FALLS:
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            if (coll_point_query_stub(&moby->pos, 1536, 0, moby, 0) && vars->walk.path == 0) {
                spawn_explosion(moby, &vars->info.velocity, 0, 2.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f,
                                1, 1, -1, 0);
                DeleteMoby(moby);
                return;
            }
            vars->info.velocity.z = vars->info.velocity.z - g_frame_time_sq * 7.0f;
            moby->rot.x = FastAddRots(vars->roll_step, moby->rot.x);
            moby->rot.y = FastAddRots(vars->pitch_step, moby->rot.y);
            if (vars->walk.path != 0 && vec_distance_xy(&moby->pos, &vars->walk.path->points[0]) < 0.5f) {
                moby->state = PLATFORM_STARTS;
            }
            if (moby->pos.z < 0.0f) {
                DeleteMoby(moby);
            }
            break;
        case PLATFORM_FLOATS: {
            Moby *water = (Moby *)((char *)hoven_mobys + vars->water_tile * sizeof(Moby));
            qcopy(a, &moby->pos);
            a[2] = water->pos.z;
            clear_vector(b);
            b[2] = moby->rot.z;
            if (is_hero_on_moby(moby)) {
                a[2] = a[2] + 0.2f;
                compute_platform_target_tilt((char *)moby, b, 1);
                steer_platform_toward_target(moby, b, a, 1, 1);
            } else {
                a[2] = a[2] + 0.4f;
                compute_platform_target_tilt((char *)moby, b, 0);
                steer_platform_toward_target(moby, b, a, 0, 1);
            }
            break;
        }
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

/* ---- The miner ---- */

#define RARITANIUM 1 /* of gSpecialItems */
/* RARITANIUM + 96 is SPECIAL_ITEM_GOT_RARITANIUM of enums/special_item.h: it stays when the hero trades it away. */
#define GOT_SPECIAL_ITEM 96
#define HAS_RARITANIUM ((u8 *)gSpecialItems)[RARITANIUM]

/* Vars of the miner */
typedef struct MinerVars {
    MobyBlocks blocks; /* 0x000 */
    DialogState dialog; /* 0x020 */
    JointTurn head; /* 0x060 */
    JointTurn body; /* 0x0E0 */
    f32 idle_target[4]; /* 0x160 what they look at when nothing else is there */
    s32 checkpoint; /* 0x170 of hoven_cuboids: a cuboid; -1 none */
    s32 pad_174;
    s32 look_at_hero_timer; /* 0x178 goes on after the hero stands still */
    s32 idle_look_timer; /* 0x17C until they look at another place */
    struct Moby *drill; /* 0x180 */
} MinerVars;

/* Moby.state of the miner, and of Edwina */
enum HovenTalkerState { TALKER_STARTS = 0, TALKER_WAITS = 1, TALKER_TALKS = 2 };

extern unsigned char gCheats[] MACRO_ADDR;
extern int hoven_game_mode MACRO_ADDR; /* the game mode */
extern LevelCuboid *hoven_cuboids MACRO_ADDR; /* the cuboids of the level */

/* The miner. The first talk gives the hero the Raritanium; when the hero already has it, they are not there at all.
   They look at the hero while the hero moves near them, or around, as Bob on Pokitaru does (bob_update). */
void miner_update(Moby *m) {
    struct {
        float target[4];
        float eye[4];
        float delta[4];
    } look; /* KEPT: together, for the same places on the stack */
    MinerVars *vars = (MinerVars *)m->pvars;
    float rate;
    float damping;
    int looks;
    apply_npc_big_head_cheat(m);
    switch (m->state) {
        case TALKER_STARTS:
            if (HAS_RARITANIUM != 0) {
                DeleteMoby(m);
                return;
            }
            m->state = TALKER_WAITS;
            DialogRequest_Init(m, &vars->dialog);
            init_moby_height_range(m);
            break;
        case TALKER_WAITS:
            if (HAS_RARITANIUM == 0 && Npc_TryStartDialog(m, &vars->dialog)) {
                set_hero_in_front_of_moby_after_scene(2.5f, m);
                m->anim_speed = 0.0f;
                m->state = TALKER_TALKS;
            }
            break;
        case TALKER_TALKS:
            if (hoven_game_mode != GAME_MODE_CUTSCENE) {
                char *items = gSpecialItems;
                m->anim_speed = 1.0f;
                items[RARITANIUM] = 1;
                queue_dialogue_message(TEXT_GOT_RARITANIUM, scale_ticks(300));
                items[GOT_SPECIAL_ITEM + RARITANIUM] = 1;
                mission_set_done(m->mission);
                if (vars->checkpoint != -1) {
                    LevelCuboid *place = hoven_cuboids + vars->checkpoint;
                    set_checkpoint(&place->pos, &place->rot);
                }
                memcard_Save(0, -1);
                m->state = TALKER_WAITS;
            }
            break;
    }
    rate = 0.02f;
    damping = 0.3f;
    looks = 0;
    if (m->next_seq == 0) {
        char *hero_pos = &g_hero.motion.pos;
        looks = 1;
        if (vec_distance_xy(&m->pos, hero_pos) < 8.0f &&
            FastDiffRots(m->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - m->pos.x,
                                              g_hero.motion.body_center.f[1] - m->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f)
                vars->look_at_hero_timer = scale_ticks(120);
            else
                fast_dec_timer(&vars->look_at_hero_timer);
        } else if (vars->look_at_hero_timer) {
            vars->look_at_hero_timer = 0;
            qcopy(vars->idle_target, &g_hero.motion.body_center);
        }
        /* A new place in front of them, every 3 to 5 seconds. */
        if (fast_dec_timer(&vars->idle_look_timer)) {
            float yaw;
            vars->idle_look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            yaw = FastAddRots(m->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(vars->idle_target, 6.0f, yaw, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(vars->idle_target, vars->idle_target, &m->pos);
        }
        if (vars->look_at_hero_timer) {
            qcopy(look.target, &g_hero.motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(look.target, vars->idle_target);
        }
    }
    if (looks) {
        float yaw;
        float pitch;
        qcopy(look.eye, &m->pos);
        look.eye[2] += 1.0f;
        FastVecSub(look.delta, look.target, look.eye);
        yaw = FastSubRots(fast_atan2(look.delta[0], look.delta[1]), m->rot.z);
        pitch = -fast_atan2(vector_length_xy(look.delta), look.delta[2]);
        if (yaw > DEG(90))
            yaw = DEG(90);
        else if (yaw < -DEG(90))
            yaw = -DEG(90);
        if (pitch > DEG(30))
            pitch = DEG(30);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.3f;
        vars->body.yaw = yaw * 0.7f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS])
        vars->head.scale = 2.75f;
    update_joint_turn(m, &vars->head, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->body, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    if (vars->drill == 0) {
        vars->drill = CreateMoby(MOBY_CLASS_MINER_DRILL);
        if (vars->drill != 0) {
            Moby *drill;
            vars->drill->draw_dist = m->draw_dist;
            vars->drill->visible = 1;
            drill = vars->drill;
            qcopy(&drill->pos, &m->pos);
            qcopy(&drill->rot, &m->rot);
            moby_build_matrix(m);
        }
    } else {
        update_moby_bone_attachment((unsigned char *)m, (unsigned char *)vars->drill, 2);
    }
}

/* ---- The trigger for the reflecting surfaces ---- */

/* Vars of the moby that has them drawn (class 293) */
typedef struct EffectsTriggerVars {
    u8 pad_00[12];
    s32 cuboid; /* 0x0C only while the camera is in there; -1 always */
} EffectsTriggerVars;

enum EffectsTriggerState { EFFECTS_START = 0, EFFECTS_WORK = 1 };

/* Has draw_level_12_effects called in every frame in which the camera is near enough. */
void effects_draw_trigger_update(Moby *moby) {
    EffectsTriggerVars *vars = (EffectsTriggerVars *)moby->pvars;
    switch (moby->state) {
        case EFFECTS_START:
            moby->state = EFFECTS_WORK;
            moby->update_dist = 255;
            break;
        case EFFECTS_WORK: {
            int cuboid = vars->cuboid;
            if (cuboid == -1 || is_point_in_cuboid(hoven_camera_pos, cuboid)) {
                add_draw_callback_before_shrubs((void *)draw_level_12_effects, moby);
            }
        } break;
    }
}

/* ---- Blarg troopers ---- */

/* The explosion of a trooper. */
void spawn_blarg_trooper_death_effects(void *moby, void *pos) {
    spawn_small_gold_explosion(moby, pos, -1, 1.0f, 10.0f);
}

/* A Blarg trooper (MOBY_CLASS_BLARG_TROOPER_294). The numbers that differ from one to the next come from the level. */
typedef struct TrooperVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    JointTurn head; /* 0x120 */
    JointTurn chest; /* 0x1A0 with the arms and the gun */
    Vec4f home; /* 0x220 */
    f32 range; /* 0x230 how far it sees */
    u8 pad_234[8];
    f32 turn_velocity; /* 0x23C */
    s16 taunt_timer; /* 0x240 */
    u8 stands_still; /* 0x242 1: it cannot get on, and only turns from now on */
    u8 stuck_ticks; /* 0x243 at the edge of its area */
    f32 weave; /* 0x244 it runs this much to one side of its target; degrees in the level, 0: another for each */
    struct Moby *gun; /* 0x248 */
    s32 *group_mirror; /* 0x24C one number for the whole group: every other one is MOBY_MIRRORED */
    s32 *group_weave; /* 0x250 the same: 15, -15, 5, -5 and so on (from the first number in the level) */
    s32 path; /* 0x254 of hoven_paths: it comes along this one first, -1 none */
    s32 path_wait; /* 0x258 ticks before that */
    s32 wake_cuboid; /* 0x25C it also wakes when its target is in there, -1 none */
    s32 path_point; /* 0x260 */
    f32 leave_path_distance; /* 0x264 from the target */
    u8 is_ambush; /* 0x268 1 or 2: hidden until it wakes; 1: it also breaks the crates in its way */
    u8 goes_after_teleport; /* 0x269 1: it is deleted when a teleporter puts the hero down within 30 metres */
    u8 pad_26A[2];
    s32 area_path; /* 0x26C of hoven_paths, all round its place; -1 none */
    s32 camera_cuboid; /* 0x270 it is only there while the camera is in there; -1 always */
    s32 gives_up; /* 0x274 1: after a while it dies by itself when many others are there */
    s32 other_groups[4]; /* 0x278 the groups of these others, -1 none */
    s32 age; /* 0x288 for that */
    f32 normal_range; /* 0x28C */
    s32 end_cuboid; /* 0x290 it is deleted when the hero goes in there, -1 none */
    u8 pad_294[12];
} TrooperVars;

enum TrooperState {
    TROOPER_STARTS = 0,
    TROOPER_FOLLOWS_PATH = 1,
    TROOPER_WAITS = 2,
    TROOPER_CHASES = 3,
    TROOPER_IS_HIT = 4,
    TROOPER_AIMS = 5,
    TROOPER_SHOOTS = 6,
    TROOPER_RESTS = 7, /* after a shot */
    TROOPER_GOES_HOME = 8, /* nothing sets it (assumed: a leftover) */
    TROOPER_DIES = 9
};

enum TrooperAnim {
    TROOPER_ANIM_STAND = 0,
    TROOPER_ANIM_AIM = 2,
    TROOPER_ANIM_GUN_DOWN = 5,
    TROOPER_ANIM_HIT = 6,
    TROOPER_ANIM_RUN = 8,
    TROOPER_ANIM_DIE = 9,
    TROOPER_ANIM_SHOOT = 10
};

/* MobyTargetInfo.morph: 1 lets the Morph-o-Ray change the moby, which sets it to 2 and leaves the rest to the moby. */
#define MORPH_ALLOWED 1
#define MORPH_DONE 2

#define TROOPER_WAKE_UP 1 /* Moby.command, for the whole group */
#define TROOPER_SHOT_SPEED 15.0f /* metres per second */
#define TROOPER_SHOT_REACH 18.0f /* metres */

extern float hoven_zero_vec[] MACRO_ADDR;
extern char *hoven_coll_sphere_moby_hits[];

extern void process_blarg_trooper_damage_and_alerts(char *moby);
extern void steer_blarg_trooper_toward_point(struct Moby *moby, float *target, float weave, float max_speed);
extern void set_blarg_trooper_aim_yaw_offsets(char *moby, float *pos);
extern void ease_blarg_trooper_height_to_ground(char *moby);
extern void remove_blarg_trooper_and_attachment();
extern void update_blarg_trooper_attachment(unsigned char *moby);

/* A moby and what belongs to it, `with`, are drawn and animated, or not. */
#define SHOW_BOTH(moby_, with)                                                     \
    (moby_)->flags = (moby_)->flags & (0xFFFF ^ (MOBY_HIDDEN | MOBY_NO_ANIM));     \
    {                                                                              \
        Moby *other = with;                                                        \
        if (other != 0) {                                                          \
            other->flags = other->flags & (0xFFFF ^ (MOBY_HIDDEN | MOBY_NO_ANIM)); \
        }                                                                          \
    }
#define HIDE_BOTH(moby_, with)                                          \
    (moby_)->flags = (moby_)->flags | (MOBY_HIDDEN | MOBY_NO_ANIM);     \
    {                                                                   \
        Moby *other = with;                                             \
        if (other != 0) {                                               \
            other->flags = other->flags | (MOBY_HIDDEN | MOBY_NO_ANIM); \
        }                                                               \
    }

/* Another animation starts, when the one now is not still blended in. */
#define TROOPER_BLEND_TO(anim, frames)                                  \
    if (moby->next_seq != (anim) && moby->seq == moby->next_seq) {      \
        blend_moby_animation_ex(moby, anim, 0, scale_ticks(frames), 5); \
    }

/* The way from the trooper to its target */
#define YAW_TO_TARGET fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)

/* A Blarg trooper. It waits until its target is near, tells its group, and comes, some along a path first. From 5.5
   metres it stands, aims, shoots and rests, and comes after its target again when that goes away. Some are hidden until
   then: such a trooper is deleted when the camera would see it appear. */
void blarg_trooper_294_update(char *m) {
    Moby *moby = (Moby *)m;
    TrooperVars *vars;
    Moby *target;
    LevelPath *path;
    int *number;
    TargetLock lock;
    float v[4];
    float way[4];
    float body_yaw;
    float shot_yaw;
    float f;
    float pitch;
    int n;
    int r;
    int i;
    char **near;

    vars = (TrooperVars *)moby->pvars;
    set_joint_turn_cheat_scale(&vars->head, 3.0f);

    if (hoven_game_mode == GAME_MODE_CUTSCENE) {
        goto hide;
    }
    /* What takes it away: a scene, a teleporter that puts the hero down near it, a camera out of its cuboid, and the
       Morph-o-Ray. */
    if (moby->state >= TROOPER_CHASES) {
        SHOW_BOTH(moby, vars->gun)
    }
    if (vars->goes_after_teleport != 0) {
        Hero *hero = (Hero *)VIA_BASE(g_hero);
        if (hero->state.current == HERO_STATE_IDLE && hero->state.prev == HERO_STATE_AT_TARGET_POSE) {
            if (vec_distance_xy(&moby->pos, &hero->motion.pos) < 30.0f) {
                goto remove;
            }
        }
    }
    if (vars->camera_cuboid != -1) {
        if (is_point_in_cuboid(hoven_camera_pos, vars->camera_cuboid) == 0) {
        hide:
            HIDE_BOTH(moby, vars->gun)
            return;
        }
        SHOW_BOTH(moby, vars->gun)
    }
    if (vars->info.morph == MORPH_DONE) {
        goto remove;
    }

    process_blarg_trooper_damage_and_alerts((char *)moby);
    FindNearestTargetMoby(moby, vars->range, &lock);
    target = lock.moby;
    if (target == 0) {
        Hero *hero = (Hero *)VIA_BASE(g_hero);
        target = hero->moby;
        qcopy(&lock.ground_point, &hero->motion.body_center);
    }

    switch (moby->state) {
        /* Once: its values, and which way it weaves. */
        case TROOPER_STARTS:
            f = vars->range;
            vars->info.wrench_sound = 1;
            vars->info.look_range = 8;
            vars->info.health = 2.0f;
            vars->info.max_health = 2;
            vars->info.look_height = 8;
            vars->normal_range = f;
            vars->knock.radius = 512;
            vars->knock.height = 0.5f;
            vars->info.morph = MORPH_ALLOWED;
            MoveCtl_Init(&vars->walk);
            {
                float speed = g_frame_time * 5.5f;
                vars->walk.max_step_up = 1.0f;
                vars->walk.radius = 909;
                vars->walk.max_step_down = 1.0f;
                vars->walk.flags = WALK_INTO_WATER | WALK_OVER_EDGES;
                vars->walk.max_speed = speed;
            }
            qcopy(&vars->home, &moby->pos);
            if (moby->group != MOBY_NO_GROUP) {
                if (*vars->group_mirror == 1) {
                    moby->flags = moby->flags | MOBY_MIRRORED;
                }
                *vars->group_mirror = (*vars->group_mirror == 0);
            } else {
                if (rand() & 1) {
                    moby->flags = moby->flags | MOBY_MIRRORED;
                }
            }
            if (vars->gives_up != 0) {
                r = random_int_between(0, 300);
                vars->age = scale_ticks(r);
            }
            moby->rot.x = 0.0f;
            moby->rot.y = 0.0f;
            if (vars->weave == moby->rot.x) {
                if (moby->group != MOBY_NO_GROUP) {
                    number = vars->group_weave;
                    vars->weave = (float)*number;
                    r = *number;
                    if (r > 0) {
                        *number = -r;
                    } else {
                        *number = r + 20;
                    }
                } else {
                    vars->weave = randf_sym(15.0f, 35.0f);
                }
            }
            vars->weave = vars->weave * DEG_TO_RAD;
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            if (vars->is_ambush != 0) {
                HIDE_BOTH(moby, vars->gun)
            }
            moby->state = TROOPER_WAITS;
            break;

        /* Waits for its target or for a command of its group. Then it tells the group and comes, along its path if
           it has one. */
        case TROOPER_WAITS:
            if (fast_vec_dist(&moby->pos, VIA_BASE(hero_pos)) > 64.0f) {
                return;
            }
            if (moby->next_seq != TROOPER_ANIM_STAND) {
                if (moby->seq == moby->next_seq) {
                    blend_moby_animation_ex(moby, TROOPER_ANIM_STAND, 0, scale_ticks(8), 5);
                }
            }
            r = test_point_within_moby_limits((char *)moby, (float *)&target->pos, vars->range, 3.0f, 0.0f);
            if (r == 0) {
                if (vars->wake_cuboid != -1) {
                    if (is_point_in_cuboid(&target->pos, vars->wake_cuboid) == 0) {
                        if (moby->command == 0) {
                            goto end;
                        }
                    }
                } else if (moby->command == 0) {
                    goto end;
                }
            }
            if (moby->flags & MOBY_HIDDEN) {
                qcopy(v, &moby->pos);
                v[2] = v[2] + 0.5f;
                if (coll_line(v, hoven_camera_pos, COLL_NO_SHAPES, moby, 0) != 0) {
                    SHOW_BOTH(moby, vars->gun)
                } else {
                    Moby *gun = vars->gun;
                    if (gun != 0) {
                        DeleteMoby(gun);
                    }
                    DeleteMoby(moby);
                    return;
                }
            }
            if (moby->group != MOBY_NO_GROUP) {
                set_group_command(moby->group, TROOPER_WAKE_UP);
            }
            if (vars->path == -1) {
                moby->state = TROOPER_CHASES;
                break;
            }
            vars->path_point = select_point_index_by_distance(&moby->pos, hoven_paths[vars->path], 0.0f);
            moby->state = TROOPER_FOLLOWS_PATH;
            break;

        /* Runs from point to point of its path. Chases at the end of it, or when the target is near enough. */
        case TROOPER_FOLLOWS_PATH:
            if (fast_dec_timer(&vars->path_wait) == 0) {
                break;
            }
            TROOPER_BLEND_TO(TROOPER_ANIM_RUN, 11)
            path = hoven_paths[vars->path];
            if (vec_distance_xy(&moby->pos, &path->points[vars->path_point]) < 3.0f) {
                vars->path_point = vars->path_point + 1;
            }
            {
                int last = path->count - 1;
                if (last < vars->path_point) {
                    vars->path_point = last;
                }
            }
            steer_blarg_trooper_toward_point(moby, (float *)&path->points[vars->path_point], 0.0f, g_frame_time * 8.0f);
            if (vars->path_point == path->count - 1) {
                moby->state = TROOPER_CHASES;
                break;
            }
            if (vec_distance_xy(&moby->pos, &target->pos) < vars->leave_path_distance) {
                moby->state = TROOPER_CHASES;
            }
            break;

        /* Runs to the target, a bit to one side. Aims within 5.5, or when it cannot get on. An ambush breaks the
           crates in its way. */
        case TROOPER_CHASES:
            if (vars->is_ambush == 1) {
                qcopy(v, &moby->pos);
                v[0] = v[0] + FastCos(moby->rot.z);
                v[1] = v[1] + FastSin(moby->rot.z);
                n = coll_sphere_mobys(v, 1.5f, 0, moby, 0);
                if (n != 0) {
                    qcopy(way, hoven_zero_vec);
                    if (n > 0) {
                        Hero *hero;
                        near = hoven_coll_sphere_moby_hits;
                        hero = (Hero *)VIA_BASE(g_hero);
                        i = n;
                        do {
                            if (is_crate_moby(*near) != 0) {
                                f = absolute_float(moby->pos.z - ((Moby *)*near)->pos.z);
                                if (f < 0.7f) {
                                    PostHitMessage(*near, *(int *)&hero->moby, HIT_FROM_MOBY, &moby->pos, way, 1.0f);
                                }
                            }
                            near++;
                        } while (--i);
                    }
                }
            }
            {
                float yaw = FastSubRots(YAW_TO_TARGET, moby->rot.z);
                if (yaw > DEG(55)) {
                    yaw = DEG(55);
                } else if (yaw < -DEG(55)) {
                    yaw = -DEG(55);
                }
                {
                    float half = yaw * 0.5f;
                    vars->head.yaw = half;
                    vars->chest.yaw = half;
                }
            }
            steer_blarg_trooper_toward_point(moby, (float *)&target->pos, vars->weave, 0.0f);
            if (vec_distance_xy(&moby->pos, &target->pos) < 5.5f || vars->stands_still != 0) {
                f = FastDiffRots(moby->rot.z, YAW_TO_TARGET);
                if (f < DEG(5)) {
                    moby->state = TROOPER_AIMS;
                    break;
                }
            }
            TROOPER_BLEND_TO(TROOPER_ANIM_RUN, 11)
            goto end;

        /* Raises its gun, then shoots. */
        case TROOPER_AIMS:
            if (vars->normal_range < 8.0f) {
                vars->normal_range = 8.0f;
            }
            set_blarg_trooper_aim_yaw_offsets((char *)moby, (float *)&target->pos);
            ease_blarg_trooper_height_to_ground((char *)moby);
            TROOPER_BLEND_TO(TROOPER_ANIM_AIM, 8)
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                TROOPER_BLEND_TO(TROOPER_ANIM_SHOOT, 5)
                moby->state = TROOPER_SHOOTS;
            }
            break;

        /* The shot leaves at the start of the animation. */
        case TROOPER_SHOOTS:
            set_blarg_trooper_aim_yaw_offsets((char *)moby, (float *)&target->pos);
            ease_blarg_trooper_height_to_ground((char *)moby);
            if (vars->gun != 0) {
                if (moby_anim_passes_frame(moby, 0.0f) != 0) {
                    /* at the target, or straight ahead when that is more than 13 degrees to the side */
                    moby_point_position(vars->gun, 0, v);
                    FastVecSub(way, &lock.ground_point, v);
                    shot_yaw = fast_atan2(way[0], way[1]);
                    body_yaw = FastAddRots(moby->rot.z, vars->chest.yaw);
                    shot_yaw = (FastDiffRots(shot_yaw, body_yaw) > DEG(13)) ? body_yaw : shot_yaw;
                    pitch = vector_length_xy(way);
                    pitch = fast_atan2(pitch, way[2]);
                    BuildSphericalOffset(way, g_frame_time * TROOPER_SHOT_SPEED, shot_yaw, pitch);
                    Moby_PlaySound(0, 0, moby);
                    n = truncate_float_to_s32(TROOPER_SHOT_REACH / (g_frame_time * TROOPER_SHOT_SPEED));
                    spawn_blarg_trooper_projectile(moby, v, way, n);
                }
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                TROOPER_BLEND_TO(TROOPER_ANIM_GUN_DOWN, 8)
                moby->state = TROOPER_RESTS;
            }
            break;

        /* Rests. By chance it aims again; it chases when the target is more than 10.5 away or too far to the side. */
        case TROOPER_RESTS:
            set_blarg_trooper_aim_yaw_offsets((char *)moby, (float *)&target->pos);
            ease_blarg_trooper_height_to_ground((char *)moby);
            if (moby->next_seq != TROOPER_ANIM_GUN_DOWN || (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                TROOPER_BLEND_TO(TROOPER_ANIM_STAND, 8)
            }
            if (random_integer_below(9) == 0) {
                moby->state = TROOPER_AIMS;
                break;
            }
            if (vec_distance_xy(&moby->pos, &target->pos) > 10.5f && vars->stands_still == 0) {
                moby->state = TROOPER_CHASES;
                break;
            }
            f = FastDiffRots(moby->rot.z, YAW_TO_TARGET);
            if (f > DEG(28)) {
                moby->state = TROOPER_CHASES;
            }
            break;

        /* Runs home and waits there. */
        case TROOPER_GOES_HOME:
            steer_blarg_trooper_toward_point(moby, (float *)&vars->home, 0.0f, 0.0f);
            f = vars->turn_velocity * 30.0f;
            if (f > DEG(45)) {
                f = DEG(45);
            } else if (f < -DEG(45)) {
                f = -DEG(45);
            }
            vars->head.yaw = f * 0.7f;
            vars->chest.yaw = f * 0.4f;
            if (vec_distance_xy(&moby->pos, &vars->home) < 1.0f) {
                moby->state = TROOPER_WAITS;
            }
            goto end;

        /* Thrown by a hit. Aims when the target is near and before it, else chases. Out of the level it is deleted. */
        case TROOPER_IS_HIT:
            moby->flags = moby->flags & (0xFFFF ^ (MOBY_HIDDEN | MOBY_NO_ANIM));
            r = step_moby_motion(moby, &vars->knock);
            if (r & (KNOCK_ANIM_ENDED | KNOCK_NEVER)) {
                if (vec_distance_xy(&moby->pos, &target->pos) < 6.0f || vars->stands_still != 0) {
                    f = FastDiffRots(moby->rot.z, YAW_TO_TARGET);
                    if (f < DEG(7)) {
                        moby->state = TROOPER_AIMS;
                        break;
                    }
                }
                moby->state = TROOPER_CHASES;
                break;
            }
            if (!(moby->pos.z < 2.0f)) {
                goto end;
            }
            goto remove;

        /* Thrown by the last hit. Gives its bolts and bursts. */
        case TROOPER_DIES:
            r = step_moby_motion(moby, &vars->knock);
            if (r & (KNOCK_ANIM_ENDED | KNOCK_NEVER)) {
                SetDeathBits(moby, 0, -1);
                spawn_blarg_trooper_death_effects(moby, &moby->pos);
                goto remove;
            }
            if (moby->pos.z < 2.0f) {
                SetDeathBits(moby, 0, -1);
            remove:
                remove_blarg_trooper_and_attachment(moby);
                return;
            }
            break;
    }

end:
    if (moby->visible == 0) {
        Moby *gun = vars->gun;
        if (gun == 0) {
            return;
        }
        if (gun->visible == 0) {
            return;
        }
    }
    update_blarg_trooper_attachment((unsigned char *)moby);
    if (moby->flags & MOBY_MIRRORED) {
        vars->head.yaw = -vars->head.yaw;
        vars->chest.yaw = -vars->chest.yaw;
    }
    update_joint_turn(moby, &vars->head, 5, g_frame_scale_sq * 0.018f, g_frame_scale_sq * 0.3f);
    update_joint_turn(moby, &vars->chest, 6, g_frame_scale_sq * 0.024f, g_frame_scale_sq * 0.3f);
    return;
}

/* The part of a trooper's frame that is the same in all states: a Taunter lets it see 20 metres far for four seconds;
   one with gives_up hits itself now and then 12 to 17 seconds after it came, when 9 or more others are there that do
   not wait any more; and hits, which throw
   it away or kill it. The shots of other troopers do nothing to it. */
void process_blarg_trooper_damage_and_alerts(char *m) {
    Moby *moby = (Moby *)m;
    TrooperVars *vars = (TrooperVars *)moby->pvars;
    Vec4 push;
    s32 result;
    f32 damage;
    f32 death_yaw;
    f32 hit_yaw;
    HitMessage *hit;
    f32 half_turn;
    f32 yaw;
    f32 health;
    f32 gravity;
    s32 r;
    s32 others;
    s32 age;

    if (vars->info.taunter != 0) {
        vars->info.taunter = 0;
        vars->taunt_timer = scale_ticks(240);
    }
    if (moby->state != TROOPER_STARTS) {
        r = FastDecTimer(&vars->taunt_timer);
        vars->range = (r != 0) ? vars->normal_range : 20.0f;
    }
    if (vars->gives_up != 0 && moby->state != TROOPER_WAITS) {
        age = vars->age + 1;
        vars->age = age;
        r = scale_ticks(60);
        if (r * 17 < vars->age) {
            others = 0;
            if (vars->other_groups[0] != -1)
                others = count_active_moby_group_members(vars->other_groups[0], TROOPER_WAITS);
            if (vars->other_groups[1] != -1)
                others += count_active_moby_group_members(vars->other_groups[1], TROOPER_WAITS);
            if (vars->other_groups[2] != -1)
                others += count_active_moby_group_members(vars->other_groups[2], TROOPER_WAITS);
            if (vars->other_groups[3] != -1)
                others += count_active_moby_group_members(vars->other_groups[3], TROOPER_WAITS);
            if (others >= 9 && random_integer_below(39) == 0) {
                half_turn = DEG(180);
                push.f[0] = FastCos(FastAddRots(moby->rot.z, half_turn));
                yaw = FastAddRots(moby->rot.z, half_turn);
                push.f[1] = FastSin(yaw);
                push.f[2] = 0.0f;
                PostHitMessage(moby, *(int *)&g_hero.moby, HIT_FROM_MOBY, &moby->pos, push.f, 1.0f);
            }
        }
    }
    if (vars->end_cuboid != -1) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->end_cuboid) != 0) {
            remove_blarg_trooper_and_attachment(moby);
            return;
        }
    }

    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    damage = 0.0f;
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (hit != 0) {
        if (((Moby *)hit->source)->oclass != moby->oclass && ((Moby *)hit->source)->oclass != MOBY_CLASS_BLARG_SHOT &&
            moby->state != TROOPER_DIES && damage != 0.0f) {
            ALERT_GROUP(moby, TROOPER_WAKE_UP)
            health = vars->info.health - damage;
            gravity = g_frame_time_sq * 30.0f;
            vars->knock.unk_3D = 0;
            vars->info.health = health;
            vars->knock.gravity = gravity;
            vars->knock.flags = 9;
            vars->knock.bounce = 1.0f;
            vars->knock.unk_34 = 1.0f;
            vars->knock.unk_38 = 1.0f;
            if (health <= 0.0f) {
                float frame = g_frame_time;
                float speed = frame * 12.0f;
                float rise_speed = frame * 9.0f;
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.speed = speed;
                vars->knock.rise_speed = rise_speed;
                push.q = hit->push.q;
                split_hit_push(push.f, &death_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, death_yaw, TROOPER_ANIM_DIE, 1, 0);
                vars->knock.top_anim_time = 10.0f;
                vars->knock.land_anim_time = 19.0f;
                moby->state = TROOPER_DIES;
                vars->fade.color[0] = 120;
                StartColorFade(moby, &vars->fade);
            } else {
                float frame = g_frame_time;
                float speed = frame * 4.7f;
                float rise_speed = frame * 7.7f;
                vars->knock.speed = speed;
                vars->knock.rise_speed = rise_speed;
                push.q = hit->push.q;
                split_hit_push(push.f, &hit_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, hit_yaw, TROOPER_ANIM_HIT, 1, 0);
                vars->knock.top_anim_time = 4.0f;
                vars->knock.land_anim_time = 8.0f;
                moby->state = TROOPER_IS_HIT;
                vars->fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->fade);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
}

/* Turns the body and the gun of a trooper towards `pos`, for up to 70 degrees; the trooper itself stays as it is. */
void set_blarg_trooper_aim_yaw_offsets(char *m, float *pos) {
    Moby *moby = (Moby *)m;
    TrooperVars *vars = (TrooperVars *)moby->pvars;
    float target_yaw = fast_atan2(pos[0] - moby->pos.x, pos[1] - moby->pos.y);
    float yaw = FastSubRots(target_yaw, moby->rot.z);
    if (yaw > DEG(70)) {
        yaw = DEG(70);
    } else if (yaw < -DEG(70)) {
        yaw = -DEG(70);
    }
    vars->head.yaw = yaw * 0.35f;
    vars->chest.yaw = yaw * 0.8f;
}

/* Deletes a trooper and its gun. It counts as dead, but leaves no bolts. */
void remove_blarg_trooper_and_attachment(Moby *moby) {
    moby->bolts = 0;
    SetDeathBits(moby, 0, -1);
    if (((TrooperVars *)moby->pvars)->gun != 0) {
        DeleteMoby(((TrooperVars *)moby->pvars)->gun);
    }
    DeleteMoby(moby);
}

/* Holds the gun of a trooper in its hand, or makes it. */
void update_blarg_trooper_attachment(unsigned char *m) {
    Moby *moby = (Moby *)m;
    TrooperVars *vars = (TrooperVars *)moby->pvars;
    Moby *gun = vars->gun;
    if (gun != 0) {
        Moby *same;
        update_moby_bone_attachment(m, (unsigned char *)gun, 1);
        same = vars->gun;
        if (moby->flags & MOBY_HIDDEN) {
            same->flags |= (MOBY_HIDDEN | MOBY_NO_ANIM);
        } else {
            same->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        }
    } else {
        float hand[4];
        moby_point_position(moby, 1, hand);
        vars->gun = spawn_gun(moby, hand);
    }
}

/* Moves a trooper towards the height of the ground under it. */
void ease_blarg_trooper_height_to_ground(char *m) {
    Moby *moby = (Moby *)m;
    float ground = probe_ground_height(&moby->pos, 0, 0.5f);
    ApproachValue(&moby->pos.z, ground, 27.0f * g_frame_time_sq);
}

#define TROOPER_TURN_TO(goal)                                                                                        \
    SteerAngleWithVelocity(turned, goal, &vars->turn_velocity, g_frame_time_sq *DEG(900), g_frame_time_sq *DEG(720), \
                           g_frame_time *DEG(1440));

/* Turns a trooper to `target`, or `weave` to the side of it while it is farther than 6.5 metres, and lets it run on.
   Without `max_speed` it runs when the target is ahead and more than 6 metres away, and creeps otherwise. At the edge
   of its area it is put on the edge; after 15 ticks of hardly moving there it stands still for good.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/entities/002bf140.c, FUN_L12_002e8808. */
void steer_blarg_trooper_toward_point(struct Moby *moby, float *target, float weave, float max_speed) {
    TrooperVars *vars = (TrooperVars *)moby->pvars;
    float distance;
    float yaw;
    float old_pos[4];
    float edge[4];
    float from[4];
    float way[4];
    int ticks;

    if (vars->stands_still) {
        float *turned = &moby->rot.z;
        yaw = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
        TROOPER_TURN_TO(yaw)
        return;
    }
    distance = vec_distance_xy(&moby->pos, target);
    if (distance > 6.5f && weave != 0.0f) {
        yaw = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
        yaw = FastAddRots(yaw, weave);
        SteerAngleWithVelocity(&moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(900),
                               g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
    } else {
        float *turned = &moby->rot.z;
        yaw = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
        TROOPER_TURN_TO(yaw)
    }
    if (max_speed != 0.0f) {
        ApproachValue(&vars->walk.max_speed, max_speed, g_frame_time_sq * 7.0f);
    } else {
        yaw = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
        if (FastDiffRots(moby->rot.z, yaw) < DEG(90) && 6.0f < distance) {
            ApproachValue(&vars->walk.max_speed, g_frame_time * 7.0f, g_frame_time_sq * 7.0f);
        } else {
            ApproachValue(&vars->walk.max_speed, g_frame_time, g_frame_time_sq * 7.0f);
        }
    }
    *(VecQuad *)old_pos = *(VecQuad *)&moby->pos;
    move_moby_along_heading(moby, &vars->walk);
    if (vars->area_path != -1) {
        FastVecSub(way, old_pos, &moby->pos);
        vec_scale_to_length(way, way, 0.05f);
        FastVecAdd(from, old_pos, way);
        if (find_path_crossing(vars->area_path, &moby->pos, from, edge)) {
            LevelPath *path = hoven_paths[vars->area_path];
            if (!point_in_path_xy(&moby->pos, path->points, path->count))
                *(VecQuad *)&moby->pos = *(VecQuad *)edge;
            if (fast_vec_dist(&moby->pos, old_pos) < g_frame_time * 0.5f) {
                ++vars->stuck_ticks;
                ticks = vars->stuck_ticks;
                if (scale_ticks(15) < ticks)
                    vars->stands_still = 1;
            } else {
                vars->stuck_ticks = 0;
            }
        }
    }
}

/* ---- The Blarg helicopters ---- */

/* A helicopter that shoots at the hero (MOBY_CLASS_BLARG_HELICOPTER_326) */
typedef struct GunshipVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    Vec4f velocity; /* 0x070 */
    s32 cuboid; /* 0x080 it comes when the hero is in there, -1 none */
    s32 pad_084;
    f32 yaw_velocity; /* 0x088 */
    s16 shot_timer; /* 0x08C */
    s16 push_timer; /* 0x08E while a hit pushes it back */
    f32 bob; /* 0x090 an angle: it goes up and down a little */
    f32 speed; /* 0x094 */
    f32 roll_velocity; /* 0x098 */
    f32 pitch_velocity; /* 0x09C */
    s32 path; /* 0x0A0 of hoven_paths: it comes along this one */
    s32 fight_path; /* 0x0A4 then it goes from one end of this one to the other, -1 none */
    s32 pad_0A8;
    struct Moby *pilot; /* 0x0AC */
    s32 voice; /* 0x0B0 of its sound, -1 none */
    s32 path_point; /* 0x0B4 */
    s32 gun; /* 0x0B8 0 or 1: the two shoot in turn */
    s16 shots; /* 0x0BC since it came to this end */
    s16 is_at_end; /* 0x0BE 1: it goes to the first point of fight_path next, 0: to the last one */
    s32 is_for_turret; /* 0x0C0 1: it comes while the hero is in the turret, again and again */
    s32 return_timer; /* 0x0C4 for that */
    u8 pad_0C8[8];
    Manip pilot_head; /* 0x0D0 for the cheat with big heads */
} GunshipVars;

enum GunshipState {
    GUNSHIP_STARTS = 0,
    GUNSHIP_WAITS = 1,
    GUNSHIP_COMES = 2,
    GUNSHIP_SHOOTS = 3,
    GUNSHIP_CHANGES_PLACE = 4,
    GUNSHIP_IS_PUSHED = 5, /* by a hit, then it goes back to the state in Moby.command */
    GUNSHIP_BURSTS = 6
};

enum GunshipSound { GUNSHIP_SHOT_SOUND = 0, GUNSHIP_HIT_SOUND = 1, GUNSHIP_BURST_SOUND = 2, GUNSHIP_FLY_SOUND = 3 };

#define GUNSHIP_SPEED 10.0f /* metres per second */
#define HAS_DEVASTATOR gHaveHeliPack[ITEM_DEVASTATOR - ITEM_HELI_PACK]
#define HAS_HYDRO_PACK gHaveHeliPack[ITEM_HYDRO_PACK - ITEM_HELI_PACK]

/* The helicopter that fights the hero: the follow camera turns to it too, faster the longer it does. */
#define CAMERA_ENEMY(camera) ((camera)->follow.look_moby)

extern int hoven_turret_manned MACRO_ADDR; /* 1: the hero is in the turret */
extern int hoven_turret_attempts MACRO_ADDR; /* how often the hero got into it */
extern int planetbuster_death_cam_active MACRO_ADDR;
extern CameraSystem l12_camera;
extern unsigned char gHaveHeliPack[] NOT_SDA;
extern unsigned char help_stats_base[];
extern int g_current_level_index MACRO_ADDR;

extern void process_blarg_helicopter_hits(char *);
extern int follow_blarg_helicopter_path(struct Moby *, int);
extern void update_blarg_helicopter_motion_tilt(char *);

/* The sound of a helicopter stops, when the voice still belongs to it. */
#define STOP_GUNSHIP_SOUND                                                                                             \
    {                                                                                                                  \
        int voice = vars->voice;                                                                                       \
        if (voice != -1) {                                                                                             \
            char *row = VIA_BASE(voice_pool) + voice * sizeof(SoundVoice);                                             \
            if (((SoundVoices *)row)->voices[0].moby == moby && ((SoundVoices *)row)->voices[0].state != VOICE_FREE) { \
                Sound_StopSlot(voice);                                                                                 \
            }                                                                                                          \
        }                                                                                                              \
        vars->voice = -1;                                                                                              \
    }

#define DELETE_GUNSHIP             \
    {                              \
        Moby *pilot = vars->pilot; \
        if (pilot != 0) {          \
            DeleteMoby(pilot);     \
            vars->pilot = 0;       \
        }                          \
        DeleteMoby(moby);          \
        return;                    \
    }

/* A Blarg helicopter with a pilot. It comes along its path when the hero is in its cuboid, shoots four times, goes to
   the other end of its second path, and shoots again. The ones with is_for_turret come while the hero is in the turret,
   and come back after they burst; the more often the hero has tried, the later they come the first time and the less
   they shoot. All of those are deleted when the Planetbuster is destroyed, and only their pilots fall.
   Quartu has a near-copy: src/overlays/l15_quartu/gates_helicopters_ultramechs.c. */
void blarg_helicopter_326_update(char *m) {
    Moby *moby = (Moby *)m;
    GunshipVars *vars;
    TargetLock lock;
    float gun[4];
    float way[4];
    float aim[4];
    float spark_velocity[4];
    int is_for_turret;
    int level;

    vars = (GunshipVars *)moby->pvars;
    if (hoven_game_mode == GAME_MODE_CUTSCENE) {
        return;
    }
    FindNearestTargetMoby(moby, 70.0f, &lock);
    {
        Moby *pilot = vars->pilot;
        if (pilot != 0 && (s8)pilot->state >= 0) {
            apply_big_head_cheat((void *)pilot, 0, &vars->pilot_head, 2.7f);
        }
    }
    process_blarg_helicopter_hits((char *)moby);

    /* KEPT: g_hero.vehicle_mode through hero_globals_base, for the same code */
    if ((unsigned char)hero_globals_base[0xE1D + 0x20A4] == HERO_AS_GIANT_CLANK) {
        Moby *pilot;
        moby->scale = moby->pclass->scale * 0.5f;
        pilot = vars->pilot;
        if (pilot != 0) {
            pilot->scale = pilot->pclass->scale * 0.5f;
        }
    } else {
        Moby *pilot;
        moby->scale = moby->pclass->scale;
        pilot = vars->pilot;
        if (pilot != 0) {
            pilot->scale = pilot->pclass->scale;
        }
    }

    if (moby->state >= GUNSHIP_COMES && moby->state <= GUNSHIP_IS_PUSHED) {
        if (vars->voice == -1) {
            vars->voice = Moby_PlaySound(GUNSHIP_FLY_SOUND, 4, moby);
        }
    } else
        STOP_GUNSHIP_SOUND

    level = g_current_level_index;
    is_for_turret = vars->is_for_turret;
    if (level == LEVEL_HOVEN && hoven_turret_manned != 0) {
        if (is_for_turret == 0) {
            CameraSystem *camera = &l12_camera;
            if (CAMERA_ENEMY(camera) == moby) {
                camera->follow.look_moby = 0;
            }
            if (moby->visible == 0)
                DELETE_GUNSHIP
            is_for_turret = vars->is_for_turret;
        }
    }
    if (is_for_turret != 0) {
        if ((VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE)
            DELETE_GUNSHIP
    }
    if (is_for_turret != 0) {
        if (planetbuster_death_cam_active != 0) {
            Moby *pilot = vars->pilot;
            if (pilot != 0) {
                start_blarg_commander_knockback(moby, pilot);
                vars->pilot = 0;
            }
            DeleteMoby(moby);
            return;
        }
    }

    switch (moby->state) {
        /* Once, and again after a burst: its values, the pilot, and the start of its path. */
        case GUNSHIP_STARTS:
            vars->info.max_health = 6;
            vars->info.health = 6.0f;
            vars->info.weight = 2;
            vars->info.wrench_sound = 0;
            vars->speed = 0.0f;
            vars->roll_velocity = 0.0f;
            vars->pitch_velocity = 0.0f;
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF ^ MOBY_IS_TARGET);
            cache_consecutive_point_distances(vars->path);
            cache_consecutive_point_distances(vars->path);
            cache_consecutive_point_distances(vars->fight_path);
            if (moby->draw_dist < 128) {
                moby->draw_dist = 128;
            }
            if (vars->pilot == 0) {
                Moby *pilot = spawn_blarg_commander(moby);
                Moby *same;
                vars->pilot = pilot;
                pilot->update_dist = 0;
                same = vars->pilot;
                same->flags = same->flags | (MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            qcopy(&moby->pos, hoven_paths[vars->path]->points);
            if (vars->is_for_turret != 0 && vars->return_timer == 0) {
                int first, last, later;
                first = scale_ticks(240);
                last = scale_ticks(400);
                vars->return_timer = random_int_between(first, last);
                later = hoven_turret_attempts - 1;
                if (later >= 11) {
                    later = 10;
                }
                if (later <= -1) {
                    later = 0;
                }
                later = later * scale_ticks(35);
                vars->return_timer = vars->return_timer + later;
            }
            vars->path_point = 0;
            moby->state = GUNSHIP_WAITS;
            break;

        /* Hidden until the hero is in its cuboid. One for the turret comes when its time is over and the hero is in
           the turret. */
        case GUNSHIP_WAITS: {
            int comes = 0;
            int cuboid;
            if (vars->is_for_turret != 0) {
                if (hoven_turret_manned != 0) {
                    comes = (fast_dec_timer(&vars->return_timer) != 0);
                }
            }
            cuboid = vars->cuboid;
            if (cuboid == -1 || is_point_in_cuboid(&((struct Hero *)VIA_BASE(g_hero))->motion.pos, cuboid) == 0) {
                if (comes == 0) {
                    break;
                }
            }
            vars->info.look_range = 22;
            vars->info.look_priority = 1;
            vars->info.look_height = 7;
            moby->hit_slot = MOBY_NO_HIT;
            SHOW_BOTH(moby, vars->pilot)
            moby->flags = moby->flags | MOBY_IS_TARGET;
            moby->collision = moby->pclass->collision;
            moby->state = GUNSHIP_COMES;
            break;
        }

        /* Flies along its path, and shoots when it stands at the end. */
        case GUNSHIP_COMES:
            if (vars->is_for_turret == 0) {
                CameraSystem *camera = &l12_camera;
                if (CAMERA_ENEMY(camera) == 0) {
                    CAMERA_ENEMY(camera) = moby;
                    camera->follow.look_frames = 0;
                }
            }
            if (vars->is_for_turret != 0) {
                int later, timer;
                later = hoven_turret_attempts - 3;
                if (later >= 6) {
                    later = 5;
                }
                if (later <= -1) {
                    later = 0;
                }
                timer = vars->shot_timer;
                if (timer < later * scale_ticks(15)) {
                    vars->shot_timer = (short)(later * scale_ticks(15));
                }
            }
            if (follow_blarg_helicopter_path(moby, vars->path) != 0) {
                moby->state = GUNSHIP_SHOOTS;
            }
            break;

        /* Turns to its target and fires, from its two guns in turn. After four shots it changes its place; at the
           turret it takes three after some attempts. */
        case GUNSHIP_SHOOTS: {
            char *hero_pos;
            float yaw;
            float distance;
            if (g_current_level_index == LEVEL_HOVEN && HAS_DEVASTATOR == 0 &&
                ((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_NEED_DEVASTATOR_HELICOPTER].count == 0) {
                help_request(HELP_NEED_DEVASTATOR_HELICOPTER, HELP_RECORD_NEED_DEVASTATOR_HELICOPTER);
            }
            hero_pos = &((struct Hero *)VIA_BASE(g_hero))->motion.pos;
            distance = vec_distance_xy(&moby->pos, hero_pos);
            if (vars->is_for_turret == 0) {
                if (distance < 21.0f && moby->pos.z - ((Vec4f *)hero_pos)->z > 1.0f) {
                    CameraSystem *camera = &l12_camera;
                    if (CAMERA_ENEMY(camera) == 0) {
                        CAMERA_ENEMY(camera) = moby;
                        camera->follow.look_frames = 0;
                    }
                } else {
                    CameraSystem *camera = &l12_camera;
                    if (CAMERA_ENEMY(camera) == moby) {
                        camera->follow.look_moby = 0;
                    }
                }
            }
            distance = vec_distance_xy(&moby->pos, &lock);
            if ((distance < 40.0f && moby->pos.z - lock.pos.f[2] > -2.0f) || vars->is_for_turret != 0) {
                float flat;
                yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
                moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->yaw_velocity, 0.004f, 0.3f, g_frame_time * DEG(45));
                flat = vec_distance_xy(&lock, &moby->pos);
                yaw = fast_atan2(flat, moby->pos.z - lock.pos.f[2]);
                moby->rot.y = SpringTurn(moby->rot.y, yaw, &vars->pitch_velocity, 0.004f, 0.3f, g_frame_time * DEG(45));
                clear_vector(&vars->velocity);
                update_blarg_helicopter_motion_tilt((char *)moby);
                if (FastDecTimer(&vars->shot_timer) != 0) {
                    int i, ticks, shots;
                    vars->shots = vars->shots + 1;
                    moby_point_position(moby, vars->gun, gun);
                    vars->gun = (vars->gun == 0);
                    qcopy(aim, &lock.ground_point);
                    if (vars->is_for_turret != 0) {
                        qcopy(aim, hoven_camera_pos);
                        aim[2] = aim[2] + random_float_between(-0.5f, 0.1f);
                        aim[0] = aim[0] + randf_sym(0.0f, 0.4f);
                    }
                    FastVecSub(way, aim, gun);
                    if (vars->is_for_turret != 0) {
                        vec_scale_to_length(way, way, g_frame_time * 22.0f);
                    } else {
                        vec_scale_to_length(way, way, g_frame_time * 15.0f);
                    }
                    yaw = fast_atan2(way[0], way[1]);
                    ticks = scale_ticks(130);
                    SpawnHovenShot(way, gun, moby, ticks, yaw, g_frame_time * 15.0f, 0.0f);
                    Moby_PlaySound(GUNSHIP_SHOT_SOUND, 0, moby);
                    vec_scale_to_length(way, way, 0.5f);
                    FastVecAdd(gun, gun, way);
                    for (i = 24; i >= 0; i--) {
                        int blue, color;
                        int life, size;
                        spark_velocity[0] = randf_sym(0.0f, g_frame_time * 1.3f);
                        spark_velocity[1] = randf_sym(0.0f, g_frame_time * 1.3f);
                        spark_velocity[2] = randf_sym(0.0f, g_frame_time * 1.3f);
                        blue = random_int_between(170, 240);
                        size = random_int_between(110, 180);
                        {
                            int red_and_alpha = blue | 0x7F000000;
                            color = (size << 8) | red_and_alpha;
                        }
                        life = random_int_between(30, 70);
                        life = scale_ticks(life);
                        size = random_int_between(120, 170);
                        spawn_growing_spark_particle(gun, spark_velocity, color, 255, life, 30, size, 1);
                    }
                    shots = 4;
                    if (vars->is_for_turret != 0) {
                        int attempts = hoven_turret_attempts;
                        if (attempts >= 11) {
                            shots = 2; /* BUG: the next line makes it 3 again */
                        }
                        if (attempts >= 7) {
                            shots = 3;
                        }
                    }
                    if (vars->shots >= shots && vars->fight_path != -1) {
                        vars->shots = 0;
                        moby->state = GUNSHIP_CHANGES_PLACE;
                        break;
                    }
                    vars->shot_timer = (short)scale_ticks(40);
                }
            }
            break;
        }

        /* Flies to the other end of its second path and shoots there. */
        case GUNSHIP_CHANGES_PLACE: {
            LevelPath *path;
            float yaw;
            yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
            moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->yaw_velocity, 0.004f, 0.3f, g_frame_time * DEG(45));
            path = hoven_paths[vars->fight_path];
            if (vars->is_at_end != 0) {
                FastVecSub(gun, path->points, &moby->pos);
            } else {
                FastVecSub(gun, &path->points[path->count - 1], &moby->pos);
            }
            if (5.5f < FastVecLength(gun)) {
                ApproachValue(&vars->speed, g_frame_time * GUNSHIP_SPEED, g_frame_time_sq * 7.0f);
            } else {
                ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 9.0f);
                if (vars->speed == 0.0f) {
                    vars->shot_timer = (short)scale_ticks(50);
                    vars->is_at_end = (vars->is_at_end == 0);
                    moby->state = GUNSHIP_SHOOTS;
                    break;
                }
            }
            vec_scale_to_length(&vars->velocity, gun, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            update_blarg_helicopter_motion_tilt((char *)moby);
            break;
        }

        /* Pushed back by a hit. */
        case GUNSHIP_IS_PUSHED: {
            float f;
            if (FastDecTimer(&vars->push_timer) != 0) {
                moby->state = moby->command;
                break;
            }
            f = vars->speed - g_frame_time_sq * 4.0f;
            vars->speed = f;
            if (f < 0.0f) {
                vars->speed = 0.0f;
            }
            gun[0] = FastCos(moby->rot.z) * -vars->speed;
            f = FastSin(moby->rot.z);
            gun[1] = f * -vars->speed;
            gun[2] = 0.0f;
            FastVecAdd(&moby->pos, &moby->pos, gun);
            break;
        }

        /* The pilot falls out and it explodes. One for the turret comes back after a while. */
        case GUNSHIP_BURSTS: {
            {
                CameraSystem *camera = &l12_camera;
                if (CAMERA_ENEMY(camera) == moby) {
                    camera->follow.look_moby = 0;
                }
            }
            {
                Moby *pilot = vars->pilot;
                if (pilot != 0) {
                    start_blarg_commander_knockback(moby, pilot);
                    vars->pilot = 0;
                }
            }
            spawn_explosion(moby, hoven_zero_vec, &moby->pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, 2,
                            15.0f, 1, 1, -1, 0);
            if (vars->is_for_turret == 0) {
                SetDeathBits(moby, 0, -1);
            }
            STOP_GUNSHIP_SOUND
            if (vars->is_for_turret == 0) {
                DeleteMoby(moby);
                return;
            }
            {
                int first, last;
                first = scale_ticks(240);
                last = scale_ticks(400);
                vars->return_timer = random_int_between(first, last);
            }
            moby->collision = 0;
            moby->state = GUNSHIP_STARTS;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF ^ MOBY_IS_TARGET);
            break;
        }
    }

    {
        /* up and down by 17 centimetres in two seconds */
        float height = 0.17f;
        float f;
        f = FastCos(vars->bob);
        moby->pos.z = moby->pos.z - f * height;
        vars->bob = FastAddRots(vars->bob, DEG(360) / (float)scale_ticks(120));
        f = FastCos(vars->bob);
        moby->pos.z = moby->pos.z + f * height;
    }
    /* The pilot sits in it. */
    if (vars->pilot != 0) {
        Moby *pilot = vars->pilot;
        *(VecQuad *)&pilot->pos = *(VecQuad *)&moby->pos;
        pilot = vars->pilot;
        *(VecQuad *)&pilot->rot = *(VecQuad *)&moby->rot;
        MobyAnimAdvance(vars->pilot);
        moby_build_matrix(vars->pilot);
        pilot = vars->pilot;
        pilot->flags = pilot->flags | (MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
    }
    if (vars->is_for_turret != 0) {
        return;
    }
    if (moby->state < GUNSHIP_COMES) {
        return;
    }
    if (moby->visible == 0) {
        return;
    }
    if (fast_vec_dist(&moby->pos, hoven_camera_pos) < 30.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 24;
    }
}

/* Leans a helicopter to where it flies: up to 13 degrees at its full speed. */
void update_blarg_helicopter_motion_tilt(char *m) {
    Moby *moby = (Moby *)m;
    GunshipVars *vars = (GunshipVars *)moby->pvars;
    float angle = FastSubRots(fast_atan2(vars->velocity.x, vars->velocity.y), moby->rot.z);
    float goal_pitch = vars->speed * DEG(13) * FastCos(angle) / (g_frame_time * GUNSHIP_SPEED);
    float goal_roll = vars->speed * -DEG(13) * FastSin(angle) / (g_frame_time * GUNSHIP_SPEED);
    float pitch, pitch_pull, pitch_damping, pitch_max, roll_pull, roll_damping, roll_max;
    pitch_pull = g_frame_time_sq * DEG(30);
    pitch_damping = g_frame_time_sq * DEG(60);
    pitch_max = g_frame_time * DEG(45);
    pitch = SpringTurn(moby->rot.y, goal_pitch, &vars->pitch_velocity, pitch_pull, pitch_damping, pitch_max);
    roll_pull = g_frame_time_sq * DEG(60);
    roll_damping = g_frame_time_sq * DEG(120);
    roll_max = g_frame_time * DEG(70);
    moby->rot.y = pitch;
    moby->rot.x = SpringTurn(moby->rot.x, goal_roll, &vars->roll_velocity, roll_pull, roll_damping, roll_max);
}

/* Flies a helicopter along a path. In the last 5 metres it turns to its target and slows down; returns 1 when it
   stands.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/entities/002bf140.c, FUN_L12_002eaf68. */
int follow_blarg_helicopter_path(struct Moby *moby, int number) {
    LevelPath *path = hoven_paths[number];
    GunshipVars *vars = (GunshipVars *)moby->pvars;
    float left = 0.0f;
    TargetLock lock; /* KEPT: also the way to the next point, for the same places on the stack */
    int i;
    float yaw;
    for (i = vars->path_point; i < path->count - 1; i++)
        left += path->points[i].w;
    if (left > 5.0f) {
        yaw =
            fast_atan2(path->points[vars->path_point].x - moby->pos.x, path->points[vars->path_point].y - moby->pos.y);
        moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->yaw_velocity, 0.004f, 0.3f, g_frame_time * DEG(45));
        ApproachValue(&vars->speed, g_frame_time * GUNSHIP_SPEED, g_frame_time_sq * 7.0f);
    } else {
        FindNearestTargetMoby(moby, 48.0f, &lock);
        yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
        moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->yaw_velocity, 0.004f, 0.3f, g_frame_time * DEG(45));
        ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 9.0f);
        left = vars->speed;
        if (left == 0.0f)
            return 1;
    }
    FastVecSub(&lock, &path->points[vars->path_point], &moby->pos);
    vec_scale_to_length(&vars->velocity, &lock, vars->speed);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    if (fast_vec_dist(&moby->pos, &path->points[vars->path_point]) < 2.0f) {
        (vars->path_point)++;
        if (path->count - 1 < vars->path_point)
            vars->path_point = path->count - 1;
    }
    update_blarg_helicopter_motion_tilt(moby);
    return 0;
}

/* Hits on a helicopter. The Devastator, other blasts and the shells of the turret always destroy it; other hits push it
   back for a second. The shots of the Blarg do nothing to it. */
void process_blarg_helicopter_hits(char *m) {
    Moby *moby = (Moby *)m;
    GunshipVars *vars;
    int result;
    float damage;
    int response;
    HitMessage *hit;
    float hit_yaw, side, pitch, roll;
    vars = (GunshipVars *)moby->pvars;
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != GUNSHIP_BURSTS &&
        ((Moby *)hit->source)->oclass != MOBY_CLASS_BLARG_SHOT &&
        ((Moby *)hit->source)->oclass != MOBY_CLASS_ROCKET_409) {
        float health;
        if (((Moby *)hit->source)->oclass == MOBY_CLASS_TURRET_SHELL)
            damage = 10.0f;
        health = vars->info.health - damage;
        vars->info.health = health;
        if (response == HIT_KILLS || health <= 0.0f) {
            Moby_PlaySound(GUNSHIP_BURST_SOUND, 0, moby);
            moby->state = GUNSHIP_BURSTS;
        } else if (response != HIT_IGNORED) {
            vars->fade.color[0] = 180;
            StartColorFade(moby, &vars->fade);
            if (hit->push.f[3] == HIT_PUSH_MARK && moby->state != GUNSHIP_IS_PUSHED) {
                hit_yaw = fast_atan2(moby->pos.x - hit->place.f[0], moby->pos.y - hit->place.f[1]);
                side = FastSubRots(hit_yaw, moby->rot.z);
                pitch = FastCos(side) * DEG(5);
                roll = FastSin(side) * -DEG(20);
                if (absolute_float(moby->rot.x) < absolute_float(roll)) {
                    moby->rot.x = roll;
                    vars->roll_velocity = 0.0f;
                }
                if (absolute_float(moby->rot.y) < absolute_float(pitch)) {
                    moby->rot.y = pitch;
                    vars->pitch_velocity = 0.0f;
                }
                vars->speed = g_frame_time * 4.0f;
                vars->push_timer = scale_ticks(60);
                moby->command = moby->state;
                moby->state = GUNSHIP_IS_PUSHED;
                Moby_PlaySound(GUNSHIP_HIT_SOUND, 0, moby);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
}

/* ---- Edwina ---- */

#define EDWINA_TALK 70 /* row of global_map_points */
#define EDWINA_BACK_CLASS 1217 /* the two things that are with her until the first talk; what they are is not known */
#define EDWINA_PLATE_CLASS 406
#define EDWINA_STEP_SELLS_PACK 2 /* DialogState.last_step */

/* Vars of Edwina */
typedef struct EdwinaVars {
    MobyBlocks blocks; /* 0x000 */
    DialogState dialog; /* 0x020 */
    JointTurn head; /* 0x060 */
    JointTurn body; /* 0x0E0 */
    s32 checkpoint; /* 0x160 of hoven_cuboids: a cuboid; -1 none */
    struct Moby *thing; /* 0x164 EDWINA_BACK_CLASS */
    struct Moby *plate; /* 0x168 EDWINA_PLATE_CLASS */
    s32 pad_16C;
    f32 idle_target[4]; /* 0x170 what they look at when nothing else is there */
    s32 pad_180;
    s32 look_at_hero_timer; /* 0x184 goes on after the hero stands still */
    s32 idle_look_timer; /* 0x188 until they look at another place */
} EdwinaVars;

enum EdwinaAnim { EDWINA_ANIM_STAND = 0, EDWINA_ANIM_BEFORE_TALK = 1 };

#define HIDE_THING(moby_)          \
    (moby_)->flags |= MOBY_HIDDEN; \
    (moby_)->visible = 0;
#define SHOW_THING(moby_)           \
    (moby_)->flags &= ~MOBY_HIDDEN; \
    (moby_)->visible = 1;

/* Edwina, who sells the Hydro-Pack. Until the first talk they do something with two things; later they stand, and look
   at the hero or around, as the miner does. */
void edwina_update(Moby *moby) {
    EdwinaVars *vars = (EdwinaVars *)moby->pvars;
    attach_shared_manipulator_to_matching_class_moby(moby);
    {
        MapPoint *talks = (MapPoint *)global_map_points;
        if (talks[EDWINA_TALK].state == MAP_POINT_NOTHING_YET) {
            BLEND_TO(moby, EDWINA_ANIM_BEFORE_TALK, 2)
        } else {
            BLEND_TO(moby, EDWINA_ANIM_STAND, 2)
        }
    }
    switch (moby->state) {
        case TALKER_STARTS:
            moby->state = TALKER_WAITS;
            DialogRequest_Init(moby, &vars->dialog);
            vars->dialog.range = 1.7f;
            init_moby_height_range(moby);
            if (HAS_HYDRO_PACK != 0)
                vars->dialog.step = -1;
            break;
        case TALKER_WAITS:
            if (HAS_HYDRO_PACK == 0 && Npc_TryStartDialog(moby, &vars->dialog) != 0) {
                set_hero_in_front_of_moby_after_scene(2.52f, moby);
                moby->anim_speed = 0.0f;
                moby->state = TALKER_TALKS;
            }
            break;
        case TALKER_TALKS:
            if (hoven_game_mode != GAME_MODE_CUTSCENE) {
                moby->anim_speed = 1.0f;
                mission_set_done(moby->mission);
                if (vars->checkpoint != -1) {
                    LevelCuboid *place = hoven_cuboids + vars->checkpoint;
                    set_checkpoint(&place->pos, &place->rot);
                }
                moby->state = TALKER_WAITS;
                if (vars->dialog.last_step == EDWINA_STEP_SELLS_PACK) {
                    grant_inventory_item(ITEM_HYDRO_PACK, 0);
                    queue_dialogue_message(TEXT_BOUGHT_HYDRO_PACK, -1);
                    if (vars->checkpoint != -1) {
                        LevelCuboid *place = hoven_cuboids + vars->checkpoint;
                        set_checkpoint(&place->pos, &place->rot);
                    }
                    memcard_Save(0, -1);
                }
            }
            break;
    }
    {
        float target[4];
        float rate = 0.02f;
        float damping = 0.3f;
        int looks = 0;
        if (moby->next_seq == EDWINA_ANIM_STAND) {
            char *hero_pos = &g_hero.motion.pos;
            looks = 1;
            if (vec_distance_xy(&moby->pos, hero_pos) < 8.0f &&
                FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                     g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(&g_hero.motion.displacement)) {
                    vars->look_at_hero_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->look_at_hero_timer);
                }
            } else if (vars->look_at_hero_timer != 0) {
                vars->look_at_hero_timer = 0;
                qcopy(vars->idle_target, &g_hero.motion.body_center);
            }
            /* A new place in front of them, every 3 to 5 seconds. */
            if (fast_dec_timer(&vars->idle_look_timer) != 0) {
                float yaw;
                float pitch;
                float ticks = random_float_between(180.0f, 300.0f);
                vars->idle_look_timer = truncate_float_to_s32(scale_frames(ticks));
                yaw = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(vars->idle_target, 6.0f, yaw, pitch);
                FastVecAdd(vars->idle_target, vars->idle_target, &moby->pos);
            }
            if (vars->look_at_hero_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                damping = 0.3f;
            } else {
                qcopy(target, vars->idle_target);
            }
        }
        {
            MapPoint *talks = (MapPoint *)global_map_points;
            if (talks[EDWINA_TALK].state == MAP_POINT_NOTHING_YET) {
                if (vars->thing == 0) {
                    vars->thing = CreateMoby(EDWINA_BACK_CLASS);
                    if (vars->thing != 0) {
                        Moby *thing;
                        vars->thing->draw_dist = moby->draw_dist;
                        vars->thing->visible = 1;
                        thing = vars->thing;
                        qcopy(&thing->pos, &moby->pos);
                        qcopy(&thing->rot, &moby->rot);
                        moby_build_matrix(thing);
                        vars->thing->flags = 0;
                        MobyBlendAnimation(vars->thing, 1, 0, 2);
                    }
                } else if (hoven_game_mode == GAME_MODE_CUTSCENE) {
                    HIDE_THING(vars->thing)
                } else {
                    SHOW_THING(vars->thing)
                }
                if (vars->plate == 0) {
                    vars->plate = CreateMoby(EDWINA_PLATE_CLASS);
                    if (vars->plate != 0) {
                        Moby *plate;
                        vars->plate->draw_dist = moby->draw_dist;
                        vars->plate->visible = 1;
                        plate = vars->plate;
                        qcopy(&plate->pos, &moby->pos);
                        qcopy(&plate->rot, &moby->rot);
                        moby_build_matrix(plate);
                    }
                } else if (hoven_game_mode == GAME_MODE_CUTSCENE) {
                    /* the first one again: it was not there when CreateMoby had no room for it, so this is a BUG
                       then */
                    HIDE_THING(vars->thing)
                    HIDE_THING(vars->plate)
                } else {
                    SHOW_THING(vars->thing)
                    SHOW_THING(vars->plate)
                }
            } else {
                if (vars->plate != 0) {
                    DeleteMoby(vars->plate);
                    vars->plate = 0;
                }
                if (vars->thing != 0) {
                    DeleteMoby(vars->thing);
                    vars->thing = 0;
                }
            }
        }
        if (looks != 0) {
            float eye[4];
            float delta[4];
            float yaw;
            float pitch;
            qcopy(eye, &moby->pos);
            eye[2] = eye[2] + 1.0f;
            FastVecSub(delta, target, eye);
            yaw = FastSubRots(fast_atan2(delta[0], delta[1]), moby->rot.z);
            pitch = -fast_atan2(vector_length_xy(delta), delta[2]);
            if (yaw > DEG(90))
                yaw = DEG(90);
            else if (yaw < -DEG(90))
                yaw = -DEG(90);
            if (pitch > DEG(30))
                pitch = DEG(30);
            else if (pitch < -DEG(30))
                pitch = -DEG(30);
            vars->head.pitch = pitch;
            vars->head.yaw = yaw * 0.5f;
            vars->body.yaw = yaw * 0.5f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
            vars->head.scale = 2.75f;
        update_joint_turn(moby, &vars->head, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
        update_joint_turn(moby, &vars->body, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    }
}

/* ---- The small helicopters ---- */

/* Vars of a helicopter that only flies round and round (MOBY_CLASS_HELICOPTER_336) */
typedef struct CopterVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    PathWalk walk; /* 0x60 */
    u8 pad_80[32];
    s32 start_point; /* 0xA0 of the path */
    s32 gone_timer; /* 0xA4 after it was shot down */
} CopterVars;

enum CopterState { COPTER_STARTS = 0, COPTER_FLIES = 1 };

#define COPTER_SKILL_POINT 21 /* of gSkillPoints */
#define COPTERS_FOR_SKILL_POINT 5

extern int helicopter_hit_count SDATA(helicopter_hit_count);
extern int planetbuster_engaged SDATA(planetbuster_engaged); /* 1: the fight with the Planetbuster goes on */
extern float helicopter_path_speed SDATA(helicopter_path_speed); /* 30 metres per second */
extern float helicopter_path_bank_scale SDATA(helicopter_path_bank_scale); /* 20 */
extern float helicopter_rotation_smoothing_divisor SDATA(helicopter_rotation_smoothing_divisor); /* 20 */

#define HIDE_COPTER      \
    moby->collision = 0; \
    moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF ^ MOBY_IS_TARGET);

/* Any hit makes such a helicopter burst; after 500 ticks it is back, but not where the camera sees it. Five of them
   shot down on foot give a skill point. During the fight with the Planetbuster those that the camera does not see are
   gone. */
void process_helicopter_hits_and_reactivation(char *m, int is_out_of_sight) {
    Moby *moby = (Moby *)m;
    CopterVars *vars = (CopterVars *)moby->pvars;
    float pos[4];
    float velocity[4];
    unsigned char *skill_points;
    if (MobyGetHitMessage(moby, HIT_FROM_HERO | HIT_ELECTRIC, 0) != 0) {
        if (g_hero.state.current != HERO_STATE_RIDE) {
            helicopter_hit_count += 1;
            if (helicopter_hit_count >= COPTERS_FOR_SKILL_POINT) {
                skill_points = (unsigned char *)gSkillPoints;
                if (skill_points[COPTER_SKILL_POINT] == 0) {
                    skill_points[COPTER_SKILL_POINT] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
        }
        qcopy(pos, &moby->pos);
        clear_vector(velocity);
        spawn_randomized_bolt_drop(moby, 31, 74, 2, -1);
        vars->gone_timer = scale_ticks(500);
        spawn_explosion(moby, velocity, pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, -1, 15.0f, 1, 1, -1, 0);
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (planetbuster_engaged != 0 && is_out_of_sight != 0) {
        HIDE_COPTER
    }
    if (vars->gone_timer == 0 && (moby->flags & MOBY_HIDDEN) == 0)
        return;
    if (fast_dec_timer(&vars->gone_timer) != 0 && is_out_of_sight != 0 && planetbuster_engaged == 0) {
        moby->collision = moby->pclass->collision;
        moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
    } else {
        HIDE_COPTER
    }
}

/* A small helicopter: it flies along its path from start_point on, leaning into the curves. At the last point it is put
   back to the first one. It is only something to look at, or to shoot. */
void helicopter_336_update(Moby *moby) {
    CopterVars *vars = (CopterVars *)moby->pvars;
    float from[4]; /* then the piece before the point */
    float here[4]; /* then the piece after it */
    float to[4];
    float step[4];
    if (vars != 0) {
        int seen = check_scaled_vector_bsphere(&moby->bsphere, IntToFloat(moby->draw_dist));
        process_helicopter_hits_and_reactivation((char *)moby, seen == -1);
        switch (moby->state) {
            case COPTER_STARTS:
                if (vars->walk.path_number != -1) {
                    LevelPath *path;
                    int point;
                    int last;
                    initialize_path_descriptor(&vars->walk);
                    path = hoven_paths[vars->walk.path_number];
                    vars->walk.path = path;
                    point = vars->start_point;
                    last = path->count - 1;
                    if (last < point)
                        point = last;
                    qcopy(&moby->pos, &path->points[point]);
                    vars->info.radius = 16;
                    vars->info.weight = 2;
                    vars->info.missile_speed = 44;
                    vars->info.aim_height = 1.4f;
                    vars->info.no_aim_ahead = 1;
                    vars->walk.point = point;
                    moby->state = COPTER_FLIES;
                    moby->draw_dist = 170;
                    moby->flags |= MOBY_IS_TARGET;
                }
                break;
            case COPTER_FLIES: {
                PathWalk *walk = &vars->walk;
                int point = walk->point;
                LevelPath *path = walk->path;
                int step_way = walk->state;
                int count = path->count;
                int before = (point + count - step_way) % count;
                int next = (point + count + step_way) % count;
                float turn;
                float bend;
                qcopy(from, &path->points[before]);
                qcopy(here, &path->points[point]);
                qcopy(to, &path->points[next]);
                FastVecSub(from, here, from);
                FastVecSub(here, to, here);
                turn = fast_atan2(from[0], from[1]);
                turn = FastSubRots(turn, fast_atan2(here[0], here[1]));
                bend = turn / FastVecLength(from);
                moby->rot.x = FastAddRots(moby->rot.x, FastSubRots(bend * helicopter_path_bank_scale, moby->rot.x) /
                                                           helicopter_rotation_smoothing_divisor);
                if (fast_vec_dist(&moby->pos, to) < helicopter_path_speed * g_frame_time) {
                    LevelPath *same;
                    vars->walk.point = next;
                    same = walk->path;
                    if (next == same->count - 1) {
                        qcopy(&moby->pos, same->points);
                    }
                }
                FastVecSub(step, to, &moby->pos);
                vec_scale_to_length(step, step, helicopter_path_speed * g_frame_time);
                FastVecAdd(&moby->pos, &moby->pos, step);
                moby->rot.z = FastAddRots(moby->rot.z, FastSubRots(fast_atan2(step[0], step[1]), moby->rot.z) /
                                                           helicopter_rotation_smoothing_divisor);
                moby->rot.y = DEG(30);
                break;
            }
        }
    }
}

/* ---- The crane arms ---- */

enum CraneState { CRANE_STARTS = 0, CRANE_WAITS = 1, CRANE_MOVES = 2 };

/* It rests in one of three ways, and each has an animation that leads to it from the first one and one back. */
enum CraneAnim {
    CRANE_ANIM_REST = 0,
    CRANE_ANIM_REST_B = 1,
    CRANE_ANIM_REST_C = 2,
    CRANE_ANIM_TO_B = 3,
    CRANE_ANIM_FROM_B = 4,
    CRANE_ANIM_TO_C = 5,
    CRANE_ANIM_FROM_C = 6
};

/* A crane arm, only something to look at. Now and then it goes from its rest to one of two other poses, or back. While
   the hero is near it goes back at once and stays at rest. Moby.command is the timer. */
void crane_arm_update(Moby *moby) {
    float distance = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
    switch (moby->state) {
        case CRANE_STARTS:
            BLEND_TO(moby, CRANE_ANIM_REST, 0)
            moby->state = CRANE_WAITS;
            moby->command = random_integer_below(scale_ticks(180));
            break;
        case CRANE_WAITS:
            if (moby->seq == CRANE_ANIM_REST && distance < 9.0f && moby->command < 2)
                moby->command = 2;
            if (distance < 12.0f && moby->seq == moby->next_seq && moby->seq != CRANE_ANIM_REST)
                moby->command = 0;
            if (fast_dec_byte_timer(&moby->command)) {
                switch (moby->seq) {
                    case CRANE_ANIM_REST:
                        if (random_integer_below(256) & 1) {
                            BLEND_TO(moby, CRANE_ANIM_TO_B, 0)
                        } else {
                            BLEND_TO(moby, CRANE_ANIM_TO_C, 0)
                        }
                        break;
                    case CRANE_ANIM_REST_B:
                        BLEND_TO(moby, CRANE_ANIM_FROM_B, 0)
                        break;
                    case CRANE_ANIM_REST_C:
                        BLEND_TO(moby, CRANE_ANIM_FROM_C, 0)
                        break;
                }
                moby->state = CRANE_MOVES;
            }
            break;
        case CRANE_MOVES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                switch (moby->seq) {
                    case CRANE_ANIM_TO_B:
                        BLEND_TO(moby, CRANE_ANIM_REST_B, 0)
                        break;
                    case CRANE_ANIM_FROM_B:
                    case CRANE_ANIM_FROM_C:
                        BLEND_TO(moby, CRANE_ANIM_REST, 0)
                        break;
                    case CRANE_ANIM_TO_C:
                        BLEND_TO(moby, CRANE_ANIM_REST_C, 0)
                        break;
                }
                moby->state = CRANE_WAITS;
                moby->command = random_integer_below(scale_ticks(180));
            }
            break;
    }
}
