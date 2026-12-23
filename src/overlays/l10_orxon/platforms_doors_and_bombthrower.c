/* Orxon (level 10), the first of two files: who the player is here, Clank or Ratchet, the Magneboots (18), the
   doors and buttons (1015, 1282, 1031), the Bot-Ports (1301, 351), the force fields (794, 1067, 1073),
   platforms (1033, 1117), jets of fire and sparks (702, 947, 1090), the bomb-throwing plant (938, 939), blocked
   caves (1100), and two flying enemies, the Screamer (1196) and the darter (1199). The other file is
   toxic_crabs_and_gates.c. The page docs/game/orxon.md tells how they work together.
   Starts at 0x00296BD8 (was vendor_00296BD8.c).

   In this file, in order:
     Platforms: cycling_platform_update
     The Magneboots, and who the player is: magneboots_update
     The pad where Gadgebots and Clank come out: gadgebot_teleport_pad_update
     The gate that the gun opens: gate_update
     Jets of fire and force fields: fire_jet_update
     A shot with a height of its own: approach_moby_height
     The plant that throws bombs: spawn_bombthrower_grass_projectile
     Sparks on a wire: path_spark_emitter_update
     Doors and buttons: test_point_in_lab_door_local_xy_bounds
     The wall that the gun breaks: gun_target_wall_update
     The picture of a force field: force_field_picture_update
     A spark on a wire: spawn_path_spark_effect
     The blocked cave, and the wall that is broken: blocked_cave_update
     Screamers and darters: screamer_update */
#include "common.h"
#include "callees.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/fast_vector_math.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "data/level_10.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/music_track_requests.h"
#include "asm_functions/level_10.h"
#include "overlays/l10_orxon/toxic_crabs_and_gates.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "game/system/memcard.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/hero_state.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "enums/skill_point.h"
#include "enums/special_item.h"
#include "enums/game_mode.h"
#include "pvars/spawn_point.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/color_fade.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/path.h"
#include "structs/point_light.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "structs/gs_packet.h"
#include "enums/ground_type.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/draw_lists.h"

extern Hero g_hero;
extern u8 gSkillPoints[];
extern unsigned char level_moby_killed[];
extern char voice_pool[]; /* for VOICE_ROW */

/* ---- Platforms ---- */

/* Vars of the platform that goes up and down */
typedef struct CyclingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 not used */
    Vec4 low; /* 0xA0 its place when it is down */
    s32 wait_timer; /* 0xB0 frames */
} CyclingPlatformVars;

/* Moby.state of it */
enum CyclingPlatformState {
    CYCLING_STARTS = 0,
    CYCLING_RISES = 1,
    CYCLING_WAITS_UP = 2,
    CYCLING_DROPS = 3,
    CYCLING_WAITS_DOWN = 4
};

#define CYCLING_HEIGHT 1.5f
#define CYCLING_TIME 45.0f /* frames for the way */
#define CYCLING_WAIT 120

extern char cycling_platform_missing_pvars_message[];

/* A platform that goes up by 1.5 in 45 frames, waits two seconds, goes down again and waits
   (MOBY_CLASS_PLATFORM_1033). */
void cycling_platform_update(Moby *m) {
    CyclingPlatformVars *vars = (CyclingPlatformVars *)m->pvars;
    if (vars == 0) {
        STUB_printf(cycling_platform_missing_pvars_message, m->oclass, (s16)m->save_id);
        DeleteMoby(m);
        return;
    }
    switch (m->state) {
        case CYCLING_STARTS:
            vars->info.weight = 4;
            vars->info.flags = MOBY_INFO_LEDGE | 4;
            *(int *)&vars->info.health = 0;
            vars->info.max_health = 0;
            vars->low.q = *(VecQuad *)&m->pos;
            m->state = CYCLING_RISES;
            break;
        case CYCLING_RISES: {
            float high;
            m->pos.z = m->pos.z + CYCLING_HEIGHT / scale_frames(CYCLING_TIME);
            high = vars->low.f[2] + CYCLING_HEIGHT;
            if (high <= m->pos.z) {
                m->pos.z = high;
                m->state = CYCLING_WAITS_UP;
                vars->wait_timer = scale_ticks(CYCLING_WAIT);
            }
            break;
        }
        case CYCLING_WAITS_UP:
            if (fast_dec_timer(&vars->wait_timer)) {
                Moby_PlaySound(0, 0, m);
                m->state = CYCLING_DROPS;
            }
            break;
        case CYCLING_DROPS: {
            float low;
            m->pos.z = m->pos.z - CYCLING_HEIGHT / scale_frames(CYCLING_TIME);
            low = vars->low.f[2];
            if (m->pos.z <= low) {
                m->pos.z = low;
                m->state = CYCLING_WAITS_DOWN;
                vars->wait_timer = scale_ticks(CYCLING_WAIT);
            }
            break;
        }
        case CYCLING_WAITS_DOWN:
            if (fast_dec_timer(&vars->wait_timer)) {
                Moby_PlaySound(0, 0, m);
                m->state = CYCLING_RISES;
            }
            break;
    }
}

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;

extern float randf_sym(float lo, float hi);
extern int random_int_between(int, int);

/* Vars of the platform that sinks */
typedef struct SinkingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    f32 rest_z; /* 0xA0 its height with nobody on it */
    union {
        s32 i;
        f32 f;
    } speed; /* 0xA4 up, per frame; zeroed as an int */
    f32 bob_phase; /* 0xA8 */
    f32 bob_height; /* 0xAC what is in pos.z from the bobbing */
    f32 bob_step; /* 0xB0 per frame */
    f32 sway_phase; /* 0xB4 how much it leans, and to which side */
    f32 sway_direction; /* 0xB8 */
    s32 sound_timer; /* 0xBC frames until it may sound again */
} SinkingPlatformVars;

/* Moby.state of it */
enum SinkingPlatformState { SINKING_STARTS = 0, SINKING_BOBS = 1, SINKING_HAS_HERO = 2, SINKING_RETURNS = 3 };

/* A platform that floats (MOBY_CLASS_PLATFORM_1117). It bobs, sinks for as long as the hero stands on it, and comes
   back up after. It goes no faster than 2 per second, and brakes in time to stop at its height. */
void sinking_platform_update(Moby *moby) {
    SinkingPlatformVars *vars = (SinkingPlatformVars *)moby->pvars;
    Vec4 old_pos;
    Vec4 step;
    old_pos.q = *(VecQuad *)&moby->pos;
    if (is_hero_on_moby(moby)) {
        moby->state = SINKING_HAS_HERO;
    }
    fast_dec_timer(&vars->sound_timer);
    switch (moby->state) {
        case SINKING_STARTS:
            vars->info.weight = 4;
            vars->info.flags = MOBY_INFO_LEDGE | 4;
            *(int *)&vars->info.health = 0;
            vars->info.max_health = 0;
            vars->rest_z = moby->pos.z;
            vars->bob_phase = random_angle_radians();
            vars->sway_phase = random_angle_radians();
            {
                float direction = random_angle_radians();
                float most = g_frame_time * DEG(8);
                vars->sway_direction = direction;
                vars->bob_step = g_frame_time * DEG(90) + randf_sym(0.0f, most);
            }
            moby->state = SINKING_BOBS;
            /* fall through */
        case SINKING_BOBS:
            vars->speed.i = 0;
            bob_moby(0.1f, vars->bob_step, moby, &vars->bob_phase, &vars->bob_height);
            wobble_moby(moby, &vars->sway_phase, &vars->sway_direction, DEG(2.7), g_frame_time * DEG(20),
                        g_frame_time * DEG(30));
            break;
        case SINKING_HAS_HERO: {
            float speed = vars->speed.f - (g_frame_time_sq + g_frame_time_sq);
            float fastest = -(g_frame_time + g_frame_time);
            vars->speed.f = speed;
            if (speed < fastest) {
                vars->speed.f = fastest;
            }
            moby->pos.z += vars->speed.f;
            if (is_hero_on_moby(moby) == 0) {
                moby->state = SINKING_RETURNS;
            }
            if (vars->sound_timer <= 0) {
                Moby_PlaySound(0, 0, moby);
                vars->sound_timer = random_int_between(40, 60);
            }
            break;
        }
        case SINKING_RETURNS: {
            float speed = vars->speed.f;
            float gain = g_frame_time_sq;
            float way, speed_sq, gain_2;
            /* speed^2 / (2 * braking) is the way it needs to stop, at twice the braking of the gain. */
            if (speed < 0.0f || (gain_2 = gain + gain, way = vars->rest_z - moby->pos.z, speed_sq = speed * speed,
                                 speed_sq / (gain_2 + gain_2) < way)) {
                float faster = speed + gain;
                float fastest = g_frame_time + g_frame_time;
                vars->speed.f = faster;
                if (fastest < faster) {
                    vars->speed.f = fastest;
                }
            } else if (0.0f < way) {
                float slower = speed - speed_sq / (way + way);
                vars->speed.f = slower;
                if (slower < 0.0f) {
                    vars->speed.f = 0.0f;
                }
            }
            moby->pos.z += vars->speed.f;
            if (vars->rest_z <= moby->pos.z) {
                moby->pos.z = vars->rest_z;
                moby->state = SINKING_BOBS;
            }
            break;
        }
    }
    FastVecSub(&step, &moby->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &step, &moby->rot, &moby->rot);
}

/* ---- The Magneboots, and who the player is ---- */

extern unsigned char items_acquired_from_21[]; /* 21 after items_acquired */
#define ITEM_WAS_ACQUIRED(item) (*(items_acquired_from_21 + (item) - 21))
extern int orxon_game_mode MACRO_ADDR;
extern int orxon_banner_frames_left MACRO_ADDR;
extern Moby *orxon_mobys MACRO_ADDR;
/* KEPT: &mobys[place], but the code works out the place before the address. */
#define MOBY_AT(mobys, place) ((Moby *)((int)((place) * sizeof(Moby)) + (int)(mobys)))

/* Vars of the Magneboots */
typedef struct MagnetBootsVars {
    u8 pad_00[4];
    s32 checkpoint_moby; /* 0x04 the hero comes back at this one after they die: place in orxon_mobys, -1 none */
} MagnetBootsVars;

/* Moby.state of them */
enum MagnetBootsState { MAGNETBOOTS_START = 0, MAGNETBOOTS_TURN = 1, MAGNETBOOTS_IN_SCENE = 2, MAGNETBOOTS_TAKEN = 3 };

#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define MAGNETBOOTS_RANGE 3.0f
#else
#define MAGNETBOOTS_RANGE 5.0f
#endif
#define SCENE_MAGNETBOOTS 2 /* number for start_scene */

/* The Magneboots (MOBY_CLASS_MAGNETBOOTS). They turn until the hero is near them and at their height. Then a scene
   plays, the hero gets them, and the game is saved. For Clank they only show how small he is: he cannot wear them.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l10/gameplay/entities/00295a38.c, FUN_L10_00298668. */
void magneboots_update(Moby *m) {
    MagnetBootsVars *vars = (MagnetBootsVars *)m->pvars;
    m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(90));
    switch (m->state) {
        case MAGNETBOOTS_START:
            start_infobot_sparkles(m);
            if (ITEM_WAS_ACQUIRED(ITEM_MAGNEBOOTS) != 0) {
                DeleteMoby(m);
                return;
            }
            m->state = MAGNETBOOTS_TURN;
            m->pos.z = m->pos.z + 0.5f;
            m->scale = m->scale * 0.667f;
            break;
        case MAGNETBOOTS_TURN:
            draw_reward_lights(m);
            if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < MAGNETBOOTS_RANGE) {
                Hero *hero = &g_hero;
                if (absolute_float(m->pos.z - hero->motion.pos.f[2]) < 2.0f && hero->health.hp != 0) {
                    m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    start_scene(SCENE_MAGNETBOOTS);
                    m->state = MAGNETBOOTS_IN_SCENE;
                }
            }
            break;
        case MAGNETBOOTS_IN_SCENE:
            if (orxon_game_mode != GAME_MODE_CUTSCENE) {
                queue_dialogue_message(TEXT_FOUND_MAGNEBOOTS, -1);
                orxon_banner_frames_left = 180;
                grant_inventory_item(ITEM_MAGNEBOOTS, 1);
                if (vars->checkpoint_moby != -1) {
                    Moby *place = &orxon_mobys[vars->checkpoint_moby];
                    set_checkpoint(&place->pos, &place->rot);
                }
                memcard_Save(0, -1);
                m->state = MAGNETBOOTS_TAKEN;
            }
            break;
        case MAGNETBOOTS_TAKEN:
            DeleteMoby(m);
            break;
    }
}

/* Vars of the moby that makes the player Clank or Ratchet. Mobys are places in orxon_mobys, cuboids places in
   orxon_cuboids; -1 none. */
typedef struct RelocationTriggerVars {
    s32 clank; /* 0x00 the moby of Clank, whom the player becomes */
    s32 ratchet_cuboid; /* 0x04 where Ratchet starts */
    s32 clank_cuboid; /* 0x08 where Clank starts before the mission of this moby is done */
    u8 pad_0C[8];
    s32 later_cuboid; /* 0x14 and after it */
    s32 first_spawn_point; /* 0x18 the spawn point that works before the mission is done */
    s32 later_spawn_point; /* 0x1C and after it */
} RelocationTriggerVars;

extern CheckpointState orxon_checkpoint_level_state; /* checkpoint_level_state of the level */
extern MoveUsage usage_stats[];
extern unsigned char help_stats_base[] NOT_SDA;

extern int g_current_level_index MACRO_ADDR;
extern unsigned char hero_vehicle_mode NOT_SDA;
extern unsigned char saved_mission_state[];
extern unsigned char gHaveHeliPack[]; /* item_available[ITEM_HELI_PACK] */
#define HAS_O2_MASK (gHaveHeliPack[ITEM_O2_MASK - ITEM_HELI_PACK] != 0)
extern int gameplay_event_frame_count MACRO_ADDR;
extern LevelCuboid *orxon_cuboids MACRO_ADDR;
extern int orxon_relocation_reset_flag SDATA(orxon_relocation_reset_flag);

/* The word with the bit of a moby among those that are gone for good. */
#define KILLED_WORD(id) (*(int *)(level_moby_killed + ((((short)(id) >> 5) * 4) + (g_current_level_index << 8))))
#define IS_KILLED(id) (((KILLED_WORD(id) >> ((id) & 0x1F)) & 1) != 0)

/* Decides who the player is on Orxon, at the start of the level. Without the O2 Mask the player becomes Clank, who
   is put at one of two cuboids, and other music plays. As soon as the hero has the mask, Ratchet is the player and
   the moby is deleted. Until then a text says, for up to five seconds, that a mask is needed. */
void player_kind_switch_update(Moby *m) {
    RelocationTriggerVars *vars = (RelocationTriggerVars *)m->pvars;
    unsigned short id;
    m->update_dist = 255;
    if (orxon_relocation_reset_flag == 1) {
        /* KEPT: usage_stats[USAGE_O2_MASK_TEXT].count; its own name gives other code. */
        *(short *)(help_stats_base + 813) = 0;
        orxon_relocation_reset_flag = 0;
    }
    if (vars->first_spawn_point != -1) {
        int later = vars->later_spawn_point;
        if (later != -1) {
            if (orxon_mobys[vars->first_spawn_point].oclass == MOBY_CLASS_CHECKPOINT &&
                orxon_mobys[later].oclass == MOBY_CLASS_CHECKPOINT) {
                SpawnPointVars *first_vars = (SpawnPointVars *)orxon_mobys[vars->first_spawn_point].pvars;
                SpawnPointVars *later_vars = (SpawnPointVars *)orxon_mobys[later].pvars;
                if (saved_mission_state[m->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                    first_vars->flags |= SPAWN_POINT_OFF;
                    later_vars->flags &= ~SPAWN_POINT_OFF;
                } else {
                    first_vars->flags &= ~SPAWN_POINT_OFF;
                    later_vars->flags |= SPAWN_POINT_OFF;
                }
            }
        }
    }
    id = m->save_id;
    if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 || IS_KILLED(id)) {
        /* The player was put in the right place before, in this visit or in an earlier one. */
        if (HAS_O2_MASK) {
            Moby *mobys = orxon_mobys;
            mobys[vars->clank].flags |= MOBY_HIDDEN;
            mobys[vars->clank].flags |= MOBY_NO_UPDATE;
            mobys[vars->clank].collision = 0;
        } else {
            if (*(int *)&orxon_game_mode == GAME_MODE_PLAY) {
                MoveUsage *usage = usage_stats;
                unsigned short frames = usage[USAGE_O2_MASK_TEXT].count;
                int most = scale_ticks(300);
                if (frames < most) {
                    COUNT_USE(usage[USAGE_O2_MASK_TEXT]);
                    try_set_help_message(1, TEXT_O2_MASK_REQUIRED);
                    if (hero_vehicle_mode == HERO_AS_CLANK) {
                        return;
                    }
                } else {
                    if (hero_vehicle_mode == HERO_AS_CLANK) {
                        return;
                    }
                }
            } else {
                if (hero_vehicle_mode == HERO_AS_CLANK) {
                    return;
                }
            }
        }
    }
    KILLED_WORD(m->save_id) |= 1 << (m->save_id & 0x1F);
    orxon_session_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
    if (vars->clank_cuboid == -1 || vars->clank == -1) {
        return;
    }
    if (!HAS_O2_MASK) {
        Moby *clank = MOBY_AT(orxon_mobys, vars->clank);
        int level_row = g_current_level_index << 4;
        unsigned char mission;
        int cuboid;
        clank->collision = clank->pclass->collision;
        mission = saved_mission_state[m->mission + level_row];
        /* BUG: with no later_cuboid it takes that one, -1, and not clank_cuboid; the test wants && and != (assumed). */
        if (mission == MISSION_DONE || vars->later_cuboid == -1) {
            cuboid = vars->later_cuboid;
            place_hero(&orxon_cuboids[cuboid].pos, &orxon_cuboids[cuboid].rot, HERO_STATE_IDLE, 1);
        } else {
            cuboid = vars->clank_cuboid;
            place_hero(&orxon_cuboids[cuboid].pos, &orxon_cuboids[cuboid].rot, HERO_STATE_IDLE, 1);
        }
        enter_hero_vehicle_mode(HERO_AS_CLANK, HERO_STATE_CLANK_IDLE, &orxon_mobys[vars->clank]);
        request_music_track(2, 4);
    } else {
        Hero *hero = &g_hero;
        if (hero->vehicle_mode == HERO_AS_CLANK) {
            exit_hero_vehicle_mode();
            place_hero(&orxon_cuboids[vars->ratchet_cuboid].pos, &orxon_cuboids[vars->ratchet_cuboid].rot,
                       HERO_STATE_IDLE, 1);
            request_music_track(0, 5);
            {
                Moby *mobys = orxon_mobys;
                mobys[vars->clank].flags |= MOBY_HIDDEN;
                mobys[vars->clank].flags |= MOBY_NO_UPDATE;
                mobys[vars->clank].collision = 0;
            }
            hero->vent_updraft = 1;
            DeleteMoby(m);
        } else {
            hero->vent_updraft = 1;
            DeleteMoby(m);
        }
    }
}
/* ---- The pad where Gadgebots and Clank come out ---- */

/* Vars of a Bot-Port and of its pad */
typedef struct TelepotVars {
    s32 target; /* 0x00 of a Bot-Port: the pad it sends to, place in orxon_mobys; -1: this is a pad */
} TelepotVars;

#define ORXON_CAMERA ((CameraSystem *)orxon_player_camera)
extern int orxon_frame_count MACRO_ADDR;
/* The camera swings after the player was moved: for how many frames, for how many of them at the end its
   spring goes from 0.01 down to 0.002 (before that it is 0.002), and how many are left. */
extern int telepot_pad_effect_ticks SDATA(telepot_pad_effect_ticks);
extern int telepot_pad_fade_ticks SDATA(telepot_pad_fade_ticks);
extern int gadgebot_telepot_camera_effect_remaining_frames MACRO_ADDR;
extern int truncate_float_to_s32(float);

#define TELEPOT_COLOR_TIME 150 /* frames for its colour to go to and fro */

/* A Bot-Port: a place that sends Clank somewhere else (MOBY_CLASS_BOT_PORT), and the pad where he
   comes out (MOBY_CLASS_BOT_PORT_EXIT, which has no place to go to). Within 0.5 of the middle he is moved there,
   with coloured sparks at both places, and the camera follows more softly for a while. The colour of the Bot-Port goes
   to and fro in 2.5 seconds. */
void gadgebot_teleport_pad_update(Moby *m) {
    TelepotVars *vars = (TelepotVars *)m->pvars;
    float velocity[4]; /* and the place of a ripple */
    float place[4];
    float unused[4];
    float angle;
    float *unused_ptr;
    int i;
    Hero *hero;
    int life;
    if (m->state == MOBY_STARTS) {
        gadgebot_telepot_camera_effect_remaining_frames = 0;
        telepot_pad_fade_ticks = scale_ticks(telepot_pad_fade_ticks);
        telepot_pad_effect_ticks = scale_ticks(telepot_pad_effect_ticks);
        m->state = MOBY_RUNS;
    }
    hero = &g_hero;
    if (hero->vehicle_mode == HERO_AS_CLANK && vars->target != -1 &&
        vec_distance_xy(&m->pos, &hero->motion.pos) < 0.5f) {
        /* BUG: nothing sets `velocity` before it is scaled here, so these sparks fly to a side that is left over from
           other code. Those at the other place get a random one. */
        unused_ptr = unused;
        i = 9;
        do {
            float size, start_size;
            int red, green, blue, color, spin, green_alpha;
            i--;
            size = random_float_between(0.1f, 1.0f);
            red = random_int_between(64, 255);
            green = random_int_between(64, 255);
            blue = random_int_between(64, 255);
            place[0] = FastCos(random_angle_radians()) * random_float_between(0.0f, 0.5f);
            place[1] = FastSin(random_angle_radians()) * random_float_between(0.0f, 0.5f);
            place[2] = 0.0f;
            place[2] += random_float_between(0.0f, 0.5f);
            add_vectors(unused_ptr, place, &g_hero.motion.pos); /* the sum goes to `place` */
            vec_scale_to_length(velocity, velocity, random_float_between(0.0f, g_frame_time));
            velocity[2] = random_float_between(g_frame_time * 2.5f, g_frame_time * 5.0f);
            life = scale_ticks(random_int_between(15, 30));
            green_alpha = (green << 8) | 0x7F000000;
            color = (blue << 16) | green_alpha | red;
            start_size = size * 0.07f;
            size *= 0.7f;
            spin = random_integer_below(2) ? 1 : -1;
            spawn_flare_particle(place, life, start_size, size, color, 0, spin, velocity, g_frame_time_sq * 15.0f);
        } while (i >= 0);
        Moby_PlaySound(0, 0, m);
        {
            Moby *target = &orxon_mobys[vars->target];
            place_hero(&target->pos, &target->rot, HERO_STATE_CLANK_IDLE, 0);
        }
        {
            Camera *camera = ORXON_CAMERA->current;
            gadgebot_telepot_camera_effect_remaining_frames = telepot_pad_effect_ticks;
            if (camera->id == CAMERA_ID_BEHIND_HERO) {
                Camera *camera = ORXON_CAMERA->current;
                s16 *blend_frames = &((FollowCameraState *)camera->state_buf)->view.blend_frames;
                *blend_frames = scale_ticks(90);
                qcopy(camera->type_data, camera);
            }
        }
        i = 9;
        do {
            float size, start_size;
            int red, green, blue, color, spin, green_alpha;
            *(VecQuad *)place = 0;
            place[0] = random_float_between(-1.0f, 1.0f);
            i--;
            place[1] = random_float_between(-1.0f, 1.0f);
            *(VecQuad *)velocity = *(VecQuad *)place;
            size = random_float_between(0.1f, 1.0f);
            red = random_int_between(64, 255);
            green = random_int_between(64, 255);
            blue = random_int_between(64, 255);
            place[0] = FastCos(random_angle_radians()) * random_float_between(0.0f, 0.5f);
            place[1] = FastSin(random_angle_radians()) * random_float_between(0.0f, 0.5f);
            place[2] = 0.0f;
            place[2] += random_float_between(0.0f, 0.5f);
            add_vectors(unused_ptr, place, &orxon_mobys[vars->target].pos);
            vec_scale_to_length(velocity, velocity, random_float_between(0.0f, g_frame_time));
            velocity[2] = random_float_between(g_frame_time * 2.5f, g_frame_time * 5.0f);
            life = scale_ticks(random_int_between(15, 30));
            green_alpha = (green << 8) | 0x7F000000;
            color = (blue << 16) | green_alpha | red;
            start_size = size * 0.07f;
            size *= 0.7f;
            spin = random_integer_below(2) ? 1 : -1;
            spawn_flare_particle(place, life, start_size, size, color, 0, spin, velocity, g_frame_time_sq * 15.0f);
        } while (i >= 0);
    }
    if (orxon_frame_count % scale_ticks(60) == 0 && vars->target != -1) {
        /* Sixteen rings over a Bot-Port, each a little higher, which sink */
        for (i = 0; i < truncate_float_to_s32(16.0f); i++) {
            Particle *ring;
            *(VecQuad *)velocity = *(VecQuad *)&m->pos;
            velocity[2] += IntToFloat(i) * 0.1f * 0.0625f + 1.8f;
            ring = spawn_ripple_particle(velocity, 0, 0x1EFF7F40, 0.0f, g_frame_time * 315000.0f);
            if (ring != 0) {
                float *ring_velocity = (float *)ring->data;
                float speed = g_frame_time * -1.5f;
                ring_velocity[0] = 0.0f;
                ring_velocity[1] = 0.0f;
                ring_velocity[2] = speed;
            }
        }
    }
    {
        float part = (float)(orxon_frame_count % TELEPOT_COLOR_TIME) / 150.0f;
        part += part;
        angle = part * DEG(180);
    }
    if (DEG(180) < angle) {
        angle -= DEG(360);
    }
    m->glow_color = FastTweenColor(0x80464646, 0x80828282, (FastSin(angle) + 1.0f) * 0.5f);
    fast_dec_timer(&gadgebot_telepot_camera_effect_remaining_frames);
    if (gadgebot_telepot_camera_effect_remaining_frames != 0) {
        float stiffness;
        if (telepot_pad_fade_ticks < gadgebot_telepot_camera_effect_remaining_frames) {
            stiffness = 0.002f;
        } else {
            stiffness = IntToFloat(gadgebot_telepot_camera_effect_remaining_frames) /
                            IntToFloat(telepot_pad_fade_ticks) * 0.007999999f +
                        0.002f;
        }
        follow_camera_set_lateral_spring(stiffness, 0.2f);
        follow_camera_lock_stick();
        follow_camera_start_slide();
        follow_camera_set_keep_orbit(0);
    }
}

/* ---- The gate that the gun opens ---- */

/* Vars of the gate */
typedef struct GateVars {
    Vec4 closed; /* 0x00 its place when it is closed */
} GateVars;

/* Moby.state of it */
enum GateState { GATE_IS_CLOSED = 0, GATE_OPENS = 1, GATE_IS_OPEN = 2 };

#define GATE_WAY -3.75f /* along y */

extern CheckpointState orxon_current_level_state; /* current_level_state of the level */
extern unsigned char orxon_mission_state_at_load[];
extern unsigned char special_item_orxon_door_3_opened[] NOT_SDA; /* gSpecialItems, from row 79 on */

/* The gate to the Infobot for Pokitaru (MOBY_CLASS_GATE_353). The gun sets it to state 1: it slides 3.75 aside at
   1 per second. State 2 is open. On later visits it opens by itself at the start.
   0xFF held in the save-id variable: from PR #130. */
void gate_update(Moby *m) {
    GateVars *vars = (GateVars *)m->pvars;
    unsigned short id;
    int mission, row;
    switch (m->state) {
        case GATE_IS_CLOSED:
            vars->closed.q = *(VecQuad *)&m->pos;
            id = m->save_id;
            if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 || IS_KILLED(id)) {
                m->state = GATE_OPENS;
            }
            break;
        case GATE_OPENS: {
            float step = -g_frame_time;
            m->pos.y += step;
        }
            if (m->pos.y <= vars->closed.f[1] + GATE_WAY) {
                /* As if it were killed, so that it is open on the next visit. */
                orxon_current_level_state.mobys.killed[*(short *)&m->save_id] = m->mission + 2;
                id = MISSION_DONE;
                mission = m->mission;
                row = (unsigned char)mission;
                if (mission == id || (orxon_mission_state_at_load[row] != id &&
                                      saved_mission_state[row + (g_current_level_index << 4)] == id)) {
                    orxon_checkpoint_level_state.mobys.killed[*(short *)&m->save_id] = mission + 2;
                }
                m->state = GATE_IS_OPEN;
                if (g_current_level_index == LEVEL_ORXON) {
                    special_item_orxon_door_3_opened[SPECIAL_ITEM_ORXON_GATE_OPEN - 79] = 1;
                }
            }
            break;
        case GATE_IS_OPEN:
            m->pos.y = vars->closed.f[1] + GATE_WAY;
            break;
    }
}

/* ---- Jets of fire and force fields ---- */

/* Vars of a jet of fire that goes on and off */
typedef struct TimedEmitterVars {
    f32 length; /* 0x00 */
    s32 time_on; /* 0x04 frames */
    s32 time_off; /* 0x08 */
    s32 timer; /* 0x0C */
    s32 voice; /* 0x10 -1 none */
} TimedEmitterVars;

/* Moby.state of it */
enum TimedEmitterState { EMITTER_IS_OFF = 0, EMITTER_IS_ON = 1 };

#define FIRE_SOUND_CLASS 1305
#define BREATH_STANDS 64 /* flag of spawn_fire_breath_particle: its hits have no speed */

/* A jet of fire: on for one time and off for another, two and three seconds here (measured). Each frame it makes
   three flames along its axis. */
void fire_jet_update(Moby *moby) {
    TimedEmitterVars *vars = (TimedEmitterVars *)moby->pvars;
    float matrix[4][4];
    Vec4 place;
    Vec4 velocity;
    Vec4 third;
    switch (moby->state) {
        case EMITTER_IS_OFF:
            vars->voice = -1;
            if (fast_dec_timer(&vars->timer)) {
                vars->timer = vars->time_on;
                moby->state = EMITTER_IS_ON;
            }
            break;
        case EMITTER_IS_ON:
            qcopy(&place, &moby->pos);
            euler_to_matrix(matrix, &moby->rot);
            clear_vector(&velocity);
            velocity.f[2] = vars->length * 3.0f * g_frame_time;
            transform_vector(&velocity, &velocity, matrix);
            FastVecScale(&third, &velocity, 0.33f);
            spawn_fire_breath_particle(&place, &velocity, BREATH_STANDS, (int)moby);
            FastVecAdd(&place, &place, &third);
            spawn_fire_breath_particle(&place, &velocity, BREATH_STANDS, (int)moby);
            FastVecAdd(&place, &place, &third);
            spawn_fire_breath_particle(&place, &velocity, BREATH_STANDS, (int)moby);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Sound_PlayClassSound(0, 4, moby, FIRE_SOUND_CLASS);
            }
            if (fast_dec_timer(&vars->timer)) {
                int voice;
                vars->timer = vars->time_off;
                moby->state = EMITTER_IS_OFF;
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
            }
            break;
    }
}

/* A moby that keeps a force field on for as long as it is there */
typedef struct ForceFieldSource {
    s32 moby; /* 0x00 place in orxon_mobys, -1 none */
    s16 oclass; /* 0x04 its class: another moby in the same place does not count */
    s8 off_state; /* 0x06 it does not count while its Moby.state is this, -1 for no such state */
    u8 pad_07;
} ForceFieldSource;

#define FORCE_FIELD_SOURCES 5

/* Vars of a force field: its box, its picture, and the mobys that keep it on */
typedef struct ForceFieldVars {
    f32 width; /* 0x00 of the box, along the moby's x */
    f32 height; /* 0x04 along its z; the larger of the two gives Moby.scale */
    u32 flags; /* 0x08 enum ForceFieldFlags */
    s32 fade_time; /* 0x0C frames */
    s32 picture; /* 0x10 the moby that draws it, place in orxon_mobys, -1 none */
    s16 picture_class; /* 0x14 */
    s8 picture_off_state; /* 0x16 the Moby.state that the picture gets when the field goes off, -1 none */
    s8 picture_gone_state; /* 0x17 the field is deleted when the picture gets to this state, -1 none */
    ForceFieldSource sources[FORCE_FIELD_SOURCES]; /* 0x18 */
    s32 fade_timer; /* 0x40 */
    f32 picture_alpha; /* 0x44 Moby.alpha of the picture at the start */
    f32 margin_x; /* 0x48 how far beside the box it still hits */
    f32 margin_z; /* 0x4C */
    f32 damage; /* 0x50 */
} ForceFieldVars;

enum ForceFieldFlags {
    FIELD_KEEPS_PICTURE = 0x1, /* does not delete it */
    FIELD_NO_FADE = 0x2,
    FIELD_IGNORES_PICTURE_STATE = 0x4, /* picture_gone_state is not looked at */
    FIELD_NO_TIMER = 0x8, /* fade_time is not looked at */
    FIELD_GOES_TO_PICTURE = 0x10, /* at the start: takes the place of the picture */
    FIELD_TURNS_AS_PICTURE = 0x20,
    FIELD_BRINGS_PICTURE = 0x40, /* or the other way round */
    FIELD_TURNS_PICTURE = 0x80,
    FIELD_NO_HITS = 0x100
};

/* Moby.state of it */
enum ForceFieldState {
    FIELD_STARTS = 0,
    FIELD_IS_ON = 1,
    FIELD_FADES = 2,
    FIELD_ENDS = 3,
    FIELD_RESTS = 4 /* nothing sets it here */
};

extern Moby *orxon_coll_sphere_moby_hits[];
extern void *libc_memcpy(void *, const void *, u32);
extern void post_hit_message_without_push(Moby *target, Moby *source, int flags, void *place, float damage);

/* Hits every moby that touches the box of a force field: takes the mobys in a sphere around the box, moves the place of
   each one into the box, and hits it when a small sphere at that point still finds it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l10/gameplay/entities/00295a38.c, FUN_L10_002c9958. */
void hit_mobys_in_force_field(Moby *moby, ForceFieldVars *field) {
    Vec4 axes[3];
    Vec4 center;
    Vec4 delta;
    Vec4 local;
    Vec4 to_local[4];
    Vec4 point;
    f32 radius;
    s32 count;
    s32 i;
    s32 j;
    s32 n;

    if (field->flags & FIELD_NO_HITS) {
        return;
    }
    euler_rotation_basis(axes, &moby->rot);
    if (field->width > field->height) {
        radius = field->width * 0.5f;
    } else {
        radius = field->height * 0.5f;
    }
    qzero(&center);
    center.f[2] = radius;
    transform_vector_by_basis(&center, &center, axes);
    FastVecAdd(&center, &center, &moby->pos);
    count = coll_sphere_mobys(&center, radius, COLL_BOTH_SIDES, moby, 0);
    if (count != 0) {
        Moby *found[count];

        libc_memcpy(found, orxon_coll_sphere_moby_hits, count * sizeof(Moby *));
        for (i = 0; i < count; i++) {
            Moby *other = found[i];

            if (other == 0 || other->state == MOBY_FREE || other->state == MOBY_DELETED) {
                continue;
            }
            FastVecSub(&delta, &other->pos, &moby->pos);
            matrix_from_basis_rows(to_local, axes);
            transform_vector(&local, &delta, to_local);
            qcopy(&point, &local);
            /* BUG: the moby is at the lower edge of the box, but here z counts from the middle: for what is in the
               upper half the test is at half the height, so it is only hit when it reaches down to there. */
            if (point.f[0] < -(field->width * 0.5f + field->margin_x)) {
                point.f[0] = -field->width * 0.5f;
            } else if (field->width * 0.5f + field->margin_x < point.f[0]) {
                point.f[0] = field->width * 0.5f;
            }
            if (point.f[2] < -(field->height * 0.5f + field->margin_z)) {
                point.f[2] = -field->height * 0.5f;
            } else if (field->height * 0.5f + field->margin_z < point.f[2]) {
                point.f[2] = field->height * 0.5f;
            }
            point.f[1] = 0.0f;
            transform_vector_by_basis(&point, &point, axes);
            FastVecAdd(&point, &point, &moby->pos);
            n = coll_sphere_mobys(&point, field->margin_x, COLL_BOTH_SIDES, moby, 0);
            for (j = 0; j < n; j++) {
                if (orxon_coll_sphere_moby_hits[j] == other) {
                    post_hit_message_without_push(other, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, &point, field->damage);
                }
            }
        }
    }
}

extern char orxon_force_field_no_picture_msg[];
extern char orxon_force_field_trigger_msg[];
extern char orxon_force_field_no_trigger_msg[];

/* A force field that hurts who touches it. It stays on while one of the mobys in its vars is left, here the energy
   spheres (measured). Then the picture fades out in half a second, and both are deleted.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l10/gameplay/entities/00295a38.c, FUN_L10_002c9c70. */
void force_field_update_l10(Moby *moby) {
    ForceFieldVars *vars = (ForceFieldVars *)moby->pvars;
    int sources_left = 0;
    Moby *picture = 0;
    ForceFieldSource *sources = vars->sources;
    unsigned char state;

    if (vars->picture != -1) {
        picture = &orxon_mobys[vars->picture];
    }
    if ((moby->mission == MISSION_NONE ||
         saved_mission_state[moby->mission + (g_current_level_index << 4)] != MISSION_DONE) &&
        moby->state != FIELD_STARTS) {
        int i;
        for (i = 0; i < FORCE_FIELD_SOURCES; i++) {
            ForceFieldSource *source = &sources[i];
            int place = source->moby;
            if (place != -1) {
                Moby *other = &orxon_mobys[place];
                if (other != 0 && other->oclass == source->oclass && other->state != MOBY_FREE &&
                    other->state != MOBY_DELETED) {
                    unsigned short id = other->save_id;
                    if (((KILLED_WORD(id) >> (id & 0x1F)) ^ 1) & 1) { /* KEPT: !IS_KILLED(id) */
                        if (source->off_state == -1 || other->state != source->off_state) {
                            sources_left++;
                        }
                    }
                }
            }
        }
    }
    switch (state = moby->state) {
        case FIELD_STARTS:
            if (picture != 0) {
                vars->picture_class = picture->oclass;
                vars->picture_alpha = IntToFloat(picture->alpha);
                if ((vars->flags & FIELD_GOES_TO_PICTURE) != 0) {
                    qcopy(&moby->pos, &picture->pos);
                } else if ((vars->flags & FIELD_BRINGS_PICTURE) != 0) {
                    qcopy(&picture->pos, &moby->pos);
                }
                if ((vars->flags & FIELD_TURNS_AS_PICTURE) != 0) {
                    qcopy_nc(&moby->rot, &picture->rot);
                } else if ((vars->flags & FIELD_TURNS_PICTURE) != 0) {
                    qcopy_nc(&picture->rot, &moby->rot);
                }
            } else {
                STUB_printf(orxon_force_field_no_picture_msg);
            }
            {
                ForceFieldSource *source = sources;
                int i;
                for (i = 0; i < FORCE_FIELD_SOURCES; i++, source++) {
                    int place = source->moby;
                    if (place != -1) {
                        Moby *mobys = orxon_mobys;
                        unsigned short oclass = MOBY_AT(mobys, place)->oclass;
                        source->oclass = oclass;
                        STUB_printf(orxon_force_field_trigger_msg, moby - mobys, i, place, (short)oclass);
                    } else {
                        STUB_printf(orxon_force_field_no_trigger_msg, moby - orxon_mobys, i);
                    }
                }
            }
            {
                float height = vars->height;
                float width = vars->width;
                float scale = moby->pclass->scale;
                float size = (width < height ? height * scale : width * scale);
                moby->state = FIELD_IS_ON;
                moby->scale = size;
            }
            break;
        case FIELD_IS_ON:
            if (sources_left == 0) {
                if (picture != 0 && vars->picture_off_state != -1) {
                    picture->state = *(unsigned char *)&vars->picture_off_state;
                }
                vars->fade_timer = vars->fade_time;
                moby->state = FIELD_FADES;
            }
            hit_mobys_in_force_field(moby, vars);
            return;
        case FIELD_FADES:
            if (picture != 0) {
                if ((vars->flags & FIELD_NO_FADE) == 0) {
                    float left = IntToFloat(vars->fade_timer);
                    float whole = IntToFloat(vars->fade_time);
                    picture->alpha = truncate_float_to_s32(vars->picture_alpha * left / whole);
                }
            }
            if ((vars->flags & FIELD_IGNORES_PICTURE_STATE) == 0 && picture != 0 && vars->picture_gone_state != -1 &&
                picture->state == vars->picture_gone_state) {
                moby->state = FIELD_ENDS;
            }
            if ((vars->flags & FIELD_NO_TIMER) == 0 && fast_dec_timer(&vars->fade_timer) != 0) {
                moby->state = FIELD_ENDS;
            }
            hit_mobys_in_force_field(moby, vars);
            return;
        case FIELD_ENDS:
            if (picture != 0 && (vars->flags & FIELD_KEEPS_PICTURE) == 0) {
                DeleteMoby(picture);
            }
            DeleteMoby(moby);
            break;
        case FIELD_RESTS:
            break;
    }
}

LINKER_REMNANT("asm/overlays", func_L10_002CF310);
/* ---- A shot with a height of its own ---- */

/* HeightShotVars.mode: which height it keeps */
enum HeightShotMode {
    SHOT_FLIES_FREE = 0,
    SHOT_AT_HEIGHT = 1, /* `height` in the level */
    SHOT_OVER_GROUND = 2,
    SHOT_OVER_TARGET = 3,
    SHOT_FLIES_FREE_2 = 4
};

/* Vars of the shot */
typedef struct HeightShotVars {
    Vec4A velocity; /* 0x00 per frame */
    s16 timer; /* 0x10 frames it has left */
    s16 mode; /* 0x12 enum HeightShotMode */
    char *hero_was_hit; /* 0x14 becomes 1 when it hits the hero, 0 for nobody to tell */
    f32 damage; /* 0x18 */
    f32 height; /* 0x1C */
    Moby *owner; /* 0x20 */
} HeightShotVars;

#define HEIGHT_STEP 0.1f /* most that approach_moby_height moves */

/* Moves the height of a moby toward `target` by at most 0.1. */
void approach_moby_height(Moby *moby, float target) {
    float now = moby->pos.z;
    float diff = target - now;
    float step = HEIGHT_STEP;
    if (step < diff) {
        moby->pos.z = now + step;
    } else if (diff < -HEIGHT_STEP) {
        moby->pos.z = now - step;
    } else {
        moby->pos.z = target;
    }
}
INCLUDE_ASM("asm/overlays", func_L10_002D8F08);
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L10_002D8F34);

extern int FindNearestTargetMoby(void *moby, void *lock, float nearest);
extern void make_hit_descriptor(void *hit, void *source, int flags, float damage, void *push);

#define GROUND_HIT ((CollisionHit *)orxon_coll_hit)

extern char orxon_coll_hit_normal[]; /* GROUND_HIT->normal */
extern VecQuad orxon_camera_pos;

/* A shot that can keep a height of its own, above the ground or above its target, by the mode in its vars. It hits
   what it meets, but flies through Gadgebots, and ends in five sparks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l10/gameplay/entities/00295a38.c, FUN_L10_002d7b80. */
void height_adjusted_projectile_update(Moby *moby) {
    HeightShotVars *vars = (HeightShotVars *)moby->pvars;
    Vec4 old_pos;
    TargetLock target;
    Vec4 above; /* and the push of its hit */
    Vec4 below;
    HitInfo hit;
    Vec4 way;
    int i;

    qcopy(&old_pos, &moby->pos);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    FindNearestTargetMoby(moby, &target, 20.0f);
    switch (vars->mode) {
        case SHOT_FLIES_FREE:
            break;
        case SHOT_AT_HEIGHT:
            approach_moby_height(moby, vars->height);
            break;
        case SHOT_OVER_GROUND:
            qcopy(&above, &moby->pos);
            qcopy(&below, &moby->pos);
            above.f[2] += 0.1f;
            below.f[2] -= vars->height + vars->height;
            if (coll_line(&above, &below, COLL_NO_SHAPES, moby, 0)) {
                approach_moby_height(moby, GROUND_HIT->point.f[2] + vars->height);
            } else {
                approach_moby_height(moby, moby->pos.z - HEIGHT_STEP);
            }
            break;
        case SHOT_OVER_TARGET:
            if (target.moby != 0) {
                approach_moby_height(moby, target.pos.f[2] + vars->height);
            }
            break;
        case SHOT_FLIES_FREE_2:
            break;
    }
    qcopy(&above, &vars->velocity);
    above.f[2] = 0.0f;
    vec_set_length_xy(&above, &above, 1.0f);
    above.f[2] = 1.0f;
    make_hit_descriptor(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, vars->damage, &above);
    if (FastDecTimer(&vars->timer)) {
        DeleteMoby(moby);
        return;
    }
    if (coll_line(&old_pos, &moby->pos, 0, *(int *)&vars->owner, &hit)) {
        CollisionHit *collision = GROUND_HIT;
        Moby *other = *(Moby **)&collision->moby;
        if (other == 0 || other->oclass != MOBY_CLASS_GADGEBOT_857) {
            qcopy(&moby->pos, &collision->point);
            if (vars->hero_was_hit != 0) {
                if (other != 0) {
                    if (other == g_hero.moby && vars->owner != 0 && vars->owner->state != MOBY_FREE &&
                        vars->owner->state != MOBY_DELETED) {
                        *vars->hero_was_hit = 1;
                    }
                }
            }
            for (i = 0; i < 5; i++) {
                /* The way it bounces off, and half as much to a random side */
                way.q = 0;
                way.f[0] = random_float_between(-1.0f, 1.0f);
                way.f[1] = random_float_between(-1.0f, 1.0f);
                way.f[2] = random_float_between(-1.0f, 1.0f);
                below.q = way.q;
                reflect_vector(&way, &vars->velocity, orxon_coll_hit_normal);
                vec_scale_to_length(&below, &below, FastVecLength(&way) * 0.5f);
                FastVecAdd(&below, &way, &below);
                vec_scale_to_length(&below, &below, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                spawn_fading_particle(&moby->pos, &below, 0x7f2f4f6f,
                                      random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
            }
            DeleteMoby(moby);
            return;
        }
    }
    if (moby->pos.x < 2.0f || moby->pos.y < 2.0f || moby->pos.z < 2.0f || moby->pos.x > 510.0f ||
        moby->pos.y > 510.0f || moby->pos.z > 510.0f || vec_distance_xy(&moby->pos, &orxon_camera_pos) > 80.0f) {
        DeleteMoby(moby);
    }
}

/* ---- The plant that throws bombs ---- */

/* Vars of a bomb (MOBY_CLASS_BOMB_938) */
typedef struct BombVars {
    Vec4A velocity; /* 0x00 per frame */
    Moby *owner; /* 0x10 the plant */
    s16 timer; /* 0x14 frames: until it can bounce, or until it explodes */
    s16 unk_16; /* 0x16 only set to 0 */
    f32 turn_x; /* 0x18 per frame; nothing here reads the two */
    f32 turn_y; /* 0x1C */
} BombVars;

/* Moby.state of a bomb */
enum BombState {
    BOMB_FLIES = 0,
    BOMB_LIES = 1,
    BOMB_WAS_HIT = 2, /* on its way after a hit */
    BOMB_EXPLODES = 3
};

/* What resolve_bouncing_projectile_collision returns */
enum BounceResult {
    BOUNCE_NONE = 0,
    BOUNCE_OFF_MOBY = 1,
    BOUNCE_OFF_LEVEL = 2,
    BOUNCE_ENDS = 3 /* it lies still */
};

#define BOMB_MAX_TURN DEG(3) /* per frame, to lie flat on what it met */
#define BOMB_FUSE 240 /* frames that it lies */

/* How far Moby.pos of a bomb is over its lowest point, where it is tested against the ground */
extern float bomb_middle_height SDATA(orxon_bomb_middle_height);

/* Makes a bomb for the plant `owner`, thrown with `velocity`. */
Moby *spawn_bombthrower_grass_projectile(Moby *owner, void *pos, void *velocity) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_BOMB_938);
    if (moby != 0) {
        BombVars *vars = (BombVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 127;
        moby->visible = 1;
        moby->state = BOMB_FLIES;
        vars->owner = owner;
        vars->unk_16 = 0;
        qcopy(&moby->pos, pos);
        moby->pos.z = moby->pos.z + bomb_middle_height;
        qcopy(&vars->velocity, velocity);
        vars->turn_x = random_float_between(g_frame_time * DEG(60), g_frame_time * DEG(180));
        vars->turn_y = random_float_between(g_frame_time * DEG(60), g_frame_time * DEG(180));
        vars->timer = scale_ticks(60);
        moby_build_matrix(moby);
    }
    return moby;
}

/* Lets a bomb bounce off what it met on the way from its last place, and turns it flat to the surface. Returns
   BOUNCE_*. For the first second of its flight, while vars->timer runs, it does nothing. */
int resolve_bouncing_projectile_collision(Moby *m, BombVars *vars, void *old_pos) {
    Vec4 from;
    Vec4 up;
    Vec4 out;
    Vec4 normal;
    Vec4 local; /* the normal, turned by the yaw of the bomb */
    CollisionHit *hit;
    int other;
    float cosine, sine, ground, side, yaw;

    float one = 1.0f;
    float most;

    from.q = *(VecQuad *)old_pos;
    up.q = 0;
    up.f[2] = one;
    if (vars->timer == 0) {
        if (coll_line(&from, &m->pos, COLL_BOTH_SIDES, m, 0)) {
            hit = GROUND_HIT;
            other = hit->moby;
            if (other != 0) {
                /* Off another moby: away from its middle, with a third of the speed */
                FastVecSub(&hit->normal, &m->pos, &((Moby *)other)->pos);
                qcopy(&m->pos, &hit->point);
                vec_scale_to_length(&out, &hit->normal, g_frame_time_sq * 9.7f);
                FastVecAdd(&m->pos, &m->pos, &out);
                reflect_vector(&vars->velocity, &vars->velocity, &hit->normal);
                FastVecScale(&vars->velocity, &vars->velocity, 0.35f);
                vec_scale_to_length(&out, &hit->normal, one);
                FastVecDot(&out, &up);
                qcopy(&normal, &hit->normal);
                most = BOMB_MAX_TURN;
                cosine = FastCos(m->rot.z);
                sine = FastSin(m->rot.z);
                local.f[0] = normal.f[0] * cosine + normal.f[1] * sine;
                most = BOMB_MAX_TURN;
                cosine = FastCos(m->rot.z);
                sine = FastSin(m->rot.z);
                local.f[2] = normal.f[2];
                local.f[1] = normal.f[1] * cosine - normal.f[0] * sine;
                ground = square_root(local.f[0] * local.f[0] + local.f[2] * local.f[2]);
                side = fast_atan2(ground, local.f[1]);
                m->rot.x = step_rotation_toward_target(m->rot.x, -side, most);
                yaw = fast_atan2(local.f[2], local.f[0]);
                m->rot.y = step_rotation_toward_target(m->rot.y, yaw, most);
                Moby_PlaySound(1, 0, m);
                return BOUNCE_OFF_MOBY;
            }
            if (hit->surface > 0) {
                /* Off the level, with half the speed */
                qcopy(&m->pos, &hit->point);
                vec_scale_to_length(&out, &hit->normal, g_frame_time_sq * 9.7f);
                FastVecAdd(&m->pos, &m->pos, &out);
                reflect_vector(&vars->velocity, &vars->velocity, &hit->normal);
                FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
                vec_scale_to_length(&out, &hit->normal, one);
                if (0.707f < FastVecDot(&out, &up)) {
                    /* Less steep than 45 degrees: it can come to rest. */
                    ground = probe_ground_height(&m->pos, 0, 0.5f);
                    if (m->pos.z < ground) {
                        m->pos.z = ground;
                    }
                    if (vars->velocity.z < 0.0f) {
                        vars->velocity.z = vars->velocity.z * -0.4f;
                    }
                    if (FastVecLength(&vars->velocity) < g_frame_time) {
                        clear_vector(&vars->velocity);
                        return BOUNCE_ENDS;
                    }
                }
                qcopy(&normal, orxon_coll_hit_normal);
                most = BOMB_MAX_TURN;
                cosine = FastCos(m->rot.z);
                sine = FastSin(m->rot.z);
                local.f[0] = normal.f[0] * cosine + normal.f[1] * sine;
                most = BOMB_MAX_TURN;
                cosine = FastCos(m->rot.z);
                sine = FastSin(m->rot.z);
                local.f[2] = normal.f[2];
                local.f[1] = normal.f[1] * cosine - normal.f[0] * sine;
                ground = square_root(local.f[0] * local.f[0] + local.f[2] * local.f[2]);
                side = fast_atan2(ground, local.f[1]);
                m->rot.x = step_rotation_toward_target(m->rot.x, -side, most);
                yaw = fast_atan2(local.f[2], local.f[0]);
                m->rot.y = step_rotation_toward_target(m->rot.y, yaw, most);
                Moby_PlaySound(1, 0, m);
                return BOUNCE_OFF_LEVEL;
            }
        }
    }
    return BOUNCE_NONE;
}

extern HitMessage *MobyGetHitMessage(void *, int, int);
extern void split_hit_push(void *push, float *yaw, void *speed, void *rise_speed);
extern void SendRadialMessageToMobys(void *, void *, void *, int, int, int, int, int, float, float, float);
extern void spawn_small_explosion(void *, void *, int, float, float);

/* The edge of the level: a moby past it is deleted. */
#define IS_OUT_OF_LEVEL(m)                                                                                        \
    ((m)->pos.x < 1.0f || 511.0f < (m)->pos.x || (m)->pos.y < 1.0f || 511.0f < (m)->pos.y || (m)->pos.z < 1.0f || \
     511.0f < (m)->pos.z)

/* The bomb of the plant (MOBY_CLASS_BOMB_938). It bounces until it lies still, turns red for four seconds and
   explodes. A hit of the hero with a wrench or something like it (kind 0) sends it away from them, and then it explodes
   where it lands; any other hit of the hero explodes it at once. */
void bomb_938_update(Moby *m) {
    BombVars *vars;
    HitMessage *message;
    int state;
    int lands;
    Vec4 old_pos;
    Vec4 push; /* and where it explodes */
    HitInfo hit;
    float yaw, speed, rise_speed;
    int red, green, blue;
    float yaw_2, speed_2, rise_speed_2;
    int fuse, fuse_2;

    vars = (BombVars *)m->pvars;
    if (IS_OUT_OF_LEVEL(m)) {
        DeleteMoby(m);
        return;
    }
    m->pos.z = m->pos.z - bomb_middle_height;
    qcopy(&old_pos, &m->pos);
    state = m->state;
    switch (state) {
        case BOMB_FLIES:
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            vars->velocity.z = vars->velocity.z - g_frame_time_sq * 9.8f;
            message = MobyGetHitMessage(m, HIT_FROM_HERO, 0);
            if (message != 0 && message->source != 0 && ((Moby *)message->source)->oclass != m->oclass) {
                if (message->kind == HIT_KIND_WRENCH) {
                    yaw = fast_atan2(m->pos.x - g_hero.motion.pos.f[0], m->pos.y - g_hero.motion.pos.f[1]);
                    push.q = message->push.q;
                    rise_speed = speed = g_frame_time * 10.0f;
                    split_hit_push(&push, &yaw, &speed, &rise_speed);
                    vars->velocity.x = FastCos(yaw) * speed;
                    vars->velocity.y = FastSin(yaw) * speed;
                    vars->velocity.z = 0.0f;
                    vars->velocity.z = rise_speed;
                    vars->timer = scale_ticks(15);
                    m->state = BOMB_WAS_HIT;
                } else {
                    m->state = BOMB_EXPLODES;
                }
            }
            m->hit_slot = MOBY_NO_HIT;
            if (FastDecTimer(&vars->timer) != 0 &&
                resolve_bouncing_projectile_collision(m, vars, &old_pos) == BOUNCE_ENDS) {
                vars->timer = scale_ticks(BOMB_FUSE);
                m->state = BOMB_LIES;
            } else if (m->pos.z < 2.0f) {
                m->state = BOMB_EXPLODES;
            }
            break;
        case BOMB_LIES:
            get_moby_color(m, &red, &green, &blue);
            fuse = scale_ticks(BOMB_FUSE);
            fuse_2 = scale_ticks(BOMB_FUSE);
            set_moby_color(m, ((fuse - vars->timer) * 127) / fuse_2, green, blue);
            if (FastDecTimer(&vars->timer) != 0) {
                m->state = BOMB_EXPLODES;
                break;
            }
            message = MobyGetHitMessage(m, HIT_FROM_HERO, 0);
            if (message != 0 && message->source != 0 && ((Moby *)message->source)->oclass != m->oclass) {
                if (message->kind == HIT_KIND_WRENCH) {
                    yaw_2 = fast_atan2(m->pos.x - g_hero.motion.pos.f[0], m->pos.y - g_hero.motion.pos.f[1]);
                    push.q = message->push.q;
                    rise_speed_2 = speed_2 = g_frame_time * 10.0f;
                    split_hit_push(&push, &yaw_2, &speed_2, &rise_speed_2);
                    vars->velocity.x = FastCos(yaw_2) * speed_2;
                    vars->velocity.y = FastSin(yaw_2) * speed_2;
                    vars->velocity.z = 0.0f;
                    vars->velocity.z = rise_speed_2;
                    vars->timer = scale_ticks(15);
                    m->state = BOMB_WAS_HIT;
                } else {
                    m->state = BOMB_EXPLODES;
                }
            }
            m->hit_slot = MOBY_NO_HIT;
            break;
        case BOMB_WAS_HIT:
            get_moby_color(m, &red, &green, &blue);
            set_moby_color(m, 255, green, blue);
            /* BUG: nobody gets this hit, so the bomb does not hurt what it touches before it explodes. */
            hit.source = m;
            hit.flags = HIT_FROM_HERO;
            hit.damage = 1.0f;
            hit.has_push = 1;
            qcopy(&hit.push, &vars->velocity);
            vec_set_length_xy(&hit.push, &hit.push, 1.0f);
            lands = 0;
            hit.push.f[2] = 1.0f;
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.kind = state;
            hit.strength = 1;
            hit.source_class = (unsigned short)m->oclass;
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            vars->velocity.z = vars->velocity.z - g_frame_time_sq * 9.8f;
            if ((FastDecTimer(&vars->timer) != 0 &&
                 resolve_bouncing_projectile_collision(m, vars, &old_pos) != BOUNCE_NONE) ||
                m->pos.z < 2.0f) {
                lands = 1;
            }
            if (lands) {
                m->state = BOMB_EXPLODES;
            }
            break;
        case BOMB_EXPLODES:
            fuse = coll_sphere_mobys(&m->pos, 1.5f, COLL_BOTH_SIDES, m, 0);
            push.q = *(VecQuad *)&m->pos;
            SendRadialMessageToMobys(m, &push, orxon_coll_sphere_moby_hits, fuse, 0, HIT_FROM_BLAST | HIT_HURTS_HERO, 2,
                                     1, 1.0f, 1.0f, 1.0f);
            spawn_small_explosion(m, &m->pos, 0, 0.5f, 13.0f);
            DeleteMoby(m);
            return;
    }
    m->pos.z = m->pos.z + bomb_middle_height;
    if (IS_OUT_OF_LEVEL(m)) {
        DeleteMoby(m);
    }
}

/* Vars of the plant */
typedef struct BombthrowerVars {
    s32 wait_timer; /* 0x00 frames until the next bomb */
} BombthrowerVars;

/* How it throws: the time between two bombs (frames), and to where (degrees) and how fast (per second) */
extern int l10_bombthrower_grass_launch_delay_min_frames SDATA(l10_bombthrower_grass_launch_delay_min_frames);
extern int l10_bombthrower_grass_launch_delay_max_frames SDATA(l10_bombthrower_grass_launch_delay_max_frames);
extern float bombthrower_grass_yaw_spread SDATA(bombthrower_grass_yaw_spread);
extern float bombthrower_grass_pitch_min SDATA(bombthrower_grass_pitch_min);
extern float bombthrower_grass_pitch_max SDATA(bombthrower_grass_pitch_max);
extern float bombthrower_grass_speed_min SDATA(bombthrower_grass_speed_min);
extern float bombthrower_grass_speed_max SDATA(bombthrower_grass_speed_max);

/* The plant that throws bombs (MOBY_CLASS_BOMBTHROWER_GRASS_939): one every 4 to 10 seconds, forward and up, a
   little to the side. */
void bombthrower_grass_update(Moby *moby) {
    BombthrowerVars *vars = (BombthrowerVars *)moby->pvars;
    Vec4 velocity;
    Vec4 place;
    if (moby->state == MOBY_STARTS) {
        vars->wait_timer = scale_ticks(random_int_between(l10_bombthrower_grass_launch_delay_min_frames,
                                                          l10_bombthrower_grass_launch_delay_max_frames));
        moby->state = MOBY_RUNS;
    }
    if (fast_dec_timer(&vars->wait_timer)) {
        float spread = bombthrower_grass_yaw_spread;
        float turn = random_float_between(-spread, spread) * DEG_TO_RAD;
        float yaw = FastAddRots(moby->rot.z, turn);
        float pitch = random_float_between(bombthrower_grass_pitch_min, bombthrower_grass_pitch_max) * DEG_TO_RAD;
        BuildSphericalOffset(
            &velocity, random_float_between(bombthrower_grass_speed_min, bombthrower_grass_speed_max) * g_frame_time,
            yaw, pitch);
        FastVecAdd(&place, &moby->pos, &velocity);
        spawn_bombthrower_grass_projectile(moby, &place, &velocity);
        Moby_PlaySound(0, 0, moby);
        vars->wait_timer = scale_ticks(random_int_between(l10_bombthrower_grass_launch_delay_min_frames,
                                                          l10_bombthrower_grass_launch_delay_max_frames));
    }
}

/* ---- Sparks on a wire ---- */

/* Vars of the place where the sparks come from (947) */
typedef struct SparkSourceVars {
    s32 path; /* 0x00 the wire: place in orxon_paths, -1 none */
    f32 distance; /* 0x04 along it */
    s32 wait_timer; /* 0x08 frames */
    s32 light; /* 0x0C number of its point light, -1 none */
    s32 voice; /* 0x10 -1 none */
} SparkSourceVars;

/* Moby.state of it */
enum SparkSourceState { SPARKS_WAIT = 0, SPARKS_RUN = 1 };

#define SPARK_SPEED 5.0f /* per second */
#define SPARK_CLASS 1090

extern Moby *spawn_path_spark_effect(Moby *source, void *pos, LevelPath *path, float distance, float speed,
                                     float first_length);
extern LevelPath *orxon_paths[];
extern char path_spark_missing_path_message[];
extern PointLight orxon_point_lights[];

/* Sparks on a wire: they run along a path at speed 5 with a light and a buzz, and start again two seconds after they
   reach its end. */
void path_spark_emitter_update(Moby *m) {
    SparkSourceVars *vars = (SparkSourceVars *)m->pvars;
    LevelPath *path;
    Vec4 pos;
    int piece;
    float part;
    float first_length;
    if (vars->path == -1) {
        STUB_printf(path_spark_missing_path_message, (short)m->save_id);
        DeleteMoby(m);
        return;
    }
    path = orxon_paths[vars->path];
    m->update_dist = 255;
    switch (m->state) {
        case SPARKS_WAIT:
            if (vars->light != -1) {
                release_point_light_slot(vars->light);
                vars->light = -1;
            }
            if (vars->voice != -1) {
                VoicePoolRow *row = VOICE_ROW(vars->voice);
                if (row->owner == m && row->state != VOICE_FREE) {
                    Sound_StopSlot(vars->voice);
                }
            }
            vars->voice = -1;
            if (fast_dec_timer(&vars->wait_timer) != 0) {
                m->state = SPARKS_RUN;
                vars->distance = 0.0f;
            }
            break;
        case SPARKS_RUN:
            first_length = fast_vec_dist(&path->points[0], &path->points[1]);
            vars->distance += g_frame_time * SPARK_SPEED;
            path_sample_at_distance(vars->distance, first_length, path, &piece, &part, &pos);
            if (vars->light == -1) {
                vars->light = allocate_float_color_point_light_slot(&pos, 3.0f, 0.0f, 1.0f, 1.0f, 0.5f);
            } else {
                PointLight *light = &orxon_point_lights[vars->light];
                qcopy(&light->pos, &pos);
                light->red = 1.0f;
                light->pos.w = 3.0f;
                light->green = 1.0f;
                light->blue = 0.5f;
                *(int *)&light->pad0C = 0;
            }
            if (random_integer_below(2) != 0) {
                return;
            }
            if (orxon_frame_count & 1) {
                spawn_path_spark_effect(m, &pos, path, vars->distance, g_frame_time * SPARK_SPEED, first_length);
            }
            if (voice_is_playing(m, vars->voice) == 0) {
                int voice = Sound_PlayClassSound(0, VOICE_LOOPS | VOICE_STAYS, m, SPARK_CLASS);
                vars->voice = voice;
                if (voice != -1) {
                    *(VecQuad *)&VOICE_ROW(voice)->position = pos.q;
                }
            } else {
                *(VecQuad *)&VOICE_ROW(vars->voice)->position = pos.q;
            }
            if (piece == path->count - 1) {
                m->state = SPARKS_WAIT;
                vars->wait_timer = scale_ticks(120);
            }
            break;
    }
}

/* ---- Doors and buttons ---- */

extern float lab_door_half_width SDATA(lab_door_half_width);
extern float lab_door_half_depth SDATA(lab_door_half_depth);

/* Whether a point is in the doorway of a lab door: less than 1.75 to each side, and 0.5 before or behind it. */
int test_point_in_lab_door_local_xy_bounds(Moby *door, void *point) {
    Vec4 pos;
    Vec4 to_local[4];
    Vec4 local;
    Vec4 delta;
    pos.q = *(VecQuad *)point;
    matrix_from_basis_rows(to_local, &door->rot_row0);
    FastVecSub(&delta, &pos, &door->pos);
    local.q = delta.q;
    transform_vector(&local, &local, to_local);
    if (absolute_float(local.f[0]) < lab_door_half_width) {
        return absolute_float(local.f[1]) < lab_door_half_depth;
    }
    return 0;
}

/* Vars of a lab door */
typedef struct LabDoorVars {
    Vec4 closed; /* 0x00 its place when it is shut */
    s32 group; /* 0x10 it does not close on the mobys of this group, -1 none */
    s32 number; /* 0x14 counted from SPECIAL_ITEM_ORXON_DOOR_OPENED, -1: not kept that it was opened */
} LabDoorVars;

/* Moby.state of it. The button sets DOOR_CLOSES and DOOR_OPENS. */
enum LabDoorState { DOOR_STARTS = 0, DOOR_CLOSES = 1, DOOR_IS_SHUT = 2, DOOR_OPENS = 3, DOOR_IS_OPEN = 4 };

#define DOOR_HEIGHT 4.0f
#define DOOR_TIME 20.0f /* frames for the whole way */

extern char lab_door_no_vars_fmt[];
extern VecQuad hero_pos;
extern char gSpecialItems[];

/* A lab door (MOBY_CLASS_LAB_DOOR) or the flame door (1282): it opens upward by 4 in a third of a second. It does
   not close on the hero, the camera or a moby of the group in its vars. A door with a number sets its row of
   gSpecialItems when it opens. */
void lab_door_update(Moby *m) {
    LabDoorVars *vars = (LabDoorVars *)m->pvars;
    Vec4 point[2];
    Moby *member;
    int in_the_way;
    int opens_again;
    if (vars == 0) {
        STUB_printf(lab_door_no_vars_fmt, m->oclass, (short)m->save_id);
        DeleteMoby(m);
        return;
    }
    switch (m->state) {
        case DOOR_STARTS:
            vars->closed.q = *(VecQuad *)&m->pos;
            m->state = DOOR_IS_SHUT;
            break;
        case DOOR_CLOSES:
            in_the_way = 0;
            {
                float z = m->pos.z - DOOR_HEIGHT / scale_frames(DOOR_TIME);
                m->pos.z = z;
                if (z <= vars->closed.f[2]) {
                    m->pos.z = vars->closed.f[2];
                    m->state = DOOR_IS_SHUT;
                }
            }
            if (vars->group != -1) {
                if (get_first_moby_in_group(&member, vars->group, 0, 0)) {
                    do {
                        point[0].q = *(VecQuad *)&member->pos;
                        if (test_point_in_lab_door_local_xy_bounds(m, &point[0])) {
                            in_the_way = 1;
                            break;
                        }
                    } while (get_next_moby_in_group(&member, member, 0, 0));
                }
            }
            opens_again = 0;
            if (in_the_way == 0) {
                point[0].q = orxon_camera_pos;
                if (test_point_in_lab_door_local_xy_bounds(m, &point[0]) == 0) {
                    point[1].q = hero_pos;
                    if (test_point_in_lab_door_local_xy_bounds(m, &point[1]) == 0) {
                        goto tested;
                    }
                }
            }
            opens_again = 1;
        tested:
            if (opens_again) {
                m->state = DOOR_OPENS;
            }
            break;
        case DOOR_IS_SHUT:
            break;
        case DOOR_OPENS: {
            float step = DOOR_HEIGHT / scale_frames(DOOR_TIME);
            float z = m->pos.z + step;
            float open;
            m->pos.z = z;
            open = vars->closed.f[2] + DOOR_HEIGHT;
            if (open <= z) {
                m->pos.z = open;
                m->state = DOOR_IS_OPEN;
                if (vars->number != -1) {
                    gSpecialItems[vars->number + SPECIAL_ITEM_ORXON_DOOR_OPENED] = 1;
                }
            }
            break;
        }
        case DOOR_IS_OPEN:
            break;
    }
}

/* Vars of a button in the floor */
typedef struct DoorButtonVars {
    s32 door; /* 0x00 place in orxon_mobys, -1 none */
    s32 other_button; /* 0x04 a second button for the same door, -1 none */
    u8 pad_08[4];
    s32 other_is_pressed; /* 0x0C set by the other button */
    s32 sound_timer; /* 0x10 frames until the door may sound again */
} DoorButtonVars;

/* A button in the floor (MOBY_CLASS_BUTTON_1031). A door is open while anything stands on it, or on the second
   button of the same door. After its mission it counts as pressed. */
void button_1031_update(Moby *moby) {
    DoorButtonVars *vars = (DoorButtonVars *)moby->pvars;
    Moby *door;
    s32 pressed = 0;
    s32 nearby;
    Moby **list;
    CollisionHit *ground;

    if (vars->door == -1) {
        set_moby_color(moby, 8, 8, 8);
        return;
    }
    door = orxon_mobys + vars->door;
    nearby = coll_sphere_mobys(&moby->pos, 1.0f, 0, moby, 0);
    if (nearby != 0) {
        if (nearby > 0) {
            int left;
            list = orxon_coll_sphere_moby_hits;
            ground = GROUND_HIT;
            left = nearby;
            do {
                f32 ground_height = probe_ground_height(&(*list)->pos, 0, 0.5f);
                if (*(Moby **)&ground->moby == moby) {
                    if (absolute_float(ground_height - (*list)->pos.z) < 0.1f) {
                        if ((*list)->oclass != MOBY_CLASS_CAMERA_OBJECT) {
                            pressed = 1;
                        }
                    }
                }
                --left;
                ++list;
            } while (left);
        }
    }
    fast_dec_timer(&vars->sound_timer);
    if (saved_mission_state[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
        pressed = 1;
    }
    if (!pressed) {
        if (vars->other_is_pressed == 0) {
            goto closes;
        }
        vars->other_is_pressed = 0;
    } else {
        if (vars->other_button != -1) {
            ((DoorButtonVars *)orxon_mobys[vars->other_button].pvars)->other_is_pressed = 1;
        } else {
            vars->other_is_pressed = 0;
        }
    }
    if (door->state >= DOOR_CLOSES && door->state <= DOOR_IS_SHUT) {
        door->state = DOOR_OPENS;
        if (vars->sound_timer == 0) {
            Moby_PlaySound(0, 0, door);
            Moby_PlaySound(0, 0, moby);
            vars->sound_timer = scale_ticks(30);
        }
    }
    set_moby_color(moby, 127, 127, 127);
    return;
closes:
    if (door->state == DOOR_IS_OPEN) {
        door->state = DOOR_CLOSES;
        if (vars->sound_timer == 0) {
            Moby_PlaySound(1, 0, door);
            Moby_PlaySound(0, 0, moby);
            vars->sound_timer = scale_ticks(30);
        }
    }
    set_moby_color(moby, 8, 8, 8);
}

/* ---- The wall that the gun breaks ---- */

#define WALL_PIECES 30
#define WALL_PIECE_CLASS_A 1806 /* the only one that comes: random_integer_below(1) is always 0 */
#define WALL_PIECE_CLASS_B 1807
/* Keeps that a moby is gone: for later visits, and for this one. */
#define MARK_KILLED(m) (KILLED_WORD((m)->save_id) |= 1 << ((m)->save_id & 0x1F))
#define MARK_KILLED_NOW(m) (orxon_session_moby_killed[(short)(m)->save_id >> 5] |= 1 << ((m)->save_id & 0x1F))

extern Moby *spawn_fixed_height_destruction_moby(Moby *wall);
extern void spawn_explosion(void *, void *, void *, float, float, int, int, int, float, float, float, float, int, float,
                            int, int, int, int);
extern void spawn_debris_moby(void *, void *, unsigned int, float, int, float, float, float, int);

/* The wall that the gun shoots down: an explosion, 30 pieces, and two mobys that are the broken wall. On a later
   visit those stand there from the start. */
void gun_target_wall_update(Moby *moby) {
    Vec4 none, place, velocity, unused;
    unsigned short id = moby->save_id;
    int left;
    int piece_class;
    int life;
    int bounces;
    float size, gravity;

    if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 || IS_KILLED(id)) {
        spawn_fixed_height_destruction_moby(moby);
        spawn_destruction_replacement_moby(moby);
        DeleteMoby(moby);
        return;
    }
    if (MobyGetHitMessage(moby, HIT_FROM_GUN, 0)) {
        void *axes = &moby->rot_row0;
        none.q = 0;
        spawn_explosion(moby, &none, &moby->pos, 0.0f, 0.0f, 5, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, -1, 15.0f, 1, 1, -1,
                        0);
        Sound_PlayClassSound(0, 0, moby, MOBY_CLASS_GOLD_DEVASTATOR_MISSILE);
        left = WALL_PIECES - 1;
        do {
            piece_class = WALL_PIECE_CLASS_B;
            velocity.q = 0;
            velocity.f[0] = -1.0f;
            velocity.f[1] = random_float_between(-3.0f, 3.0f);
            velocity.f[2] = random_float_between(-3.0f, 3.0f);
            left--;
            place.q = velocity.q;
            transform_vector_by_basis(&place, &place, axes);
            vec_scale_to_length(&velocity, &place, random_float_between(5.0f, 10.0f) * g_frame_time);
            add_vectors(&unused, &place, &moby->pos); /* the sum goes to `place` */
            if (random_integer_below(1) == 0) {
                piece_class = WALL_PIECE_CLASS_A;
            }
            size = random_float_between(0.5f, 1.0f);
            life = random_int_between(60, 120);
            gravity = random_float_between(2.0f, 3.0f);
            bounces = random_integer_below(4);
            spawn_debris_moby(&place, &velocity, piece_class, size, life, gravity, 1.0f, 3.0f, bounces == 0);
        } while (left >= 0);
        place.q = 0;
        place.f[0] = 2.86f;
        place.f[1] = 1.57f;
        place.f[2] = 1.831f;
        transform_vector_by_basis(&place, &place, axes);
        /* BUG: the second explosion misses the wall: moby->pos is not added to its place. */
        spawn_explosion(moby, &none, &place, 0.0f, 0.0f, 5, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, -1, 15.0f, 1, 1, -1, 0);
        spawn_fixed_height_destruction_moby(moby);
        spawn_destruction_replacement_moby(moby);
        MARK_KILLED(moby);
        MARK_KILLED_NOW(moby);
        DeleteMoby(moby);
    }
}

/* ---- The picture of a force field ---- */

/* The lightning of all force fields, worked out in one place: groups of strands, and each strand is a row of points
   along y. */
#define LIGHTNING_GROUPS 4
#define LIGHTNING_POINTS 20 /* of a strand */
#define LIGHTNING_STRANDS 10 /* of a group that are used; there is room for 20 */

/* Vars of the moby with the lightning (1073). The text of an error message of the game calls it "dataProcessor". */
typedef struct LightningVars {
    Vec4 pos[LIGHTNING_GROUPS][30][20]; /* 0x00000 [group][point][strand] */
    Vec4 velocity[LIGHTNING_GROUPS][30][20]; /* 0x09600 */
    s32 timers[LIGHTNING_GROUPS][30]; /* 0x12C00 [group][strand] frames until it starts again */
    f32 scroll; /* 0x12DE0 where the texture is, 0 to 1 */
} LightningVars;

/* Vars of the picture of a force field (1067) */
typedef struct FieldPictureVars {
    f32 width; /* 0x00 */
    s32 strands; /* 0x04 how many, one above the other */
    f32 spacing; /* 0x08 between two */
    s32 lightning; /* 0x0C the moby with the lightning, place in orxon_mobys */
    u8 order[32]; /* 0x10 which strand of the lightning each one shows */
    s32 voice; /* 0x30 -1 none */
    s32 fade_timer; /* 0x34 frames */
} FieldPictureVars;

/* Moby.state of it */
enum FieldPictureState {
    PICTURE_STARTS = 0,
    PICTURE_IS_ON = 1,
    PICTURE_FADES = 2 /* set by the force field, see ForceFieldVars.picture_off_state */
};

#define PICTURE_DISTANCE 80.0f /* it is not drawn farther from the camera */
#define PICTURE_FADE_START 48.0f

extern char orxon_force_field_missing_processor_link_msg[];
extern char orxon_force_field_deleted_instance_msg[];
extern char orxon_force_field_strip_order[]; /* 0 to 9 */
extern void draw_force_field_l10(Moby *moby);
extern float orxon_force_field_fade_seconds SDATA(orxon_force_field_fade_seconds);

/* The picture of a force field: strips of lightning, one above the other, in a random order. It hums. When the field
   goes off it fades out. It is not there for Clank. */
void force_field_picture_update(Moby *moby) {
    FieldPictureVars *vars = (FieldPictureVars *)moby->pvars;
    union {
        unsigned char order[LIGHTNING_STRANDS];
        float bounds[4];
    } scratch;
    float bounds[4]; /* its middle, and in w how far it reaches */
    int pass, i, place;

    if (vars->lightning == -1) {
        STUB_printf(orxon_force_field_missing_processor_link_msg);
        STUB_printf(orxon_force_field_deleted_instance_msg, *(short *)&moby->save_id);
        DeleteMoby(moby);
    }
    switch (moby->state) {
        case PICTURE_STARTS:
            if (g_current_level_index == LEVEL_ORXON && hero_vehicle_mode == HERO_AS_CLANK) {
                DeleteMoby(moby);
                break;
            }
            __builtin_memcpy(scratch.order, orxon_force_field_strip_order, LIGHTNING_STRANDS);
            for (pass = 0; pass < 10; pass++) {
                for (i = 0; i < random_integer_below(LIGHTNING_STRANDS - 1); i++) {
                    unsigned char other = scratch.order[i + 1];
                    scratch.order[i + 1] = scratch.order[i];
                    scratch.order[i] = other;
                }
            }
            place = 0;
            if (vars->strands > 0) {
                char *order = (char *)vars->order;
                do {
                    order[place] = scratch.order[place];
                    place++;
                } while (place < vars->strands);
            }
            {
                float fade_time;
                float yaw = FastAddRots(moby->rot.z, DEG(90));
                moby->update_dist = 96;
                moby->state = PICTURE_IS_ON;
                fade_time = (orxon_force_field_fade_seconds) * 60.0f;
                moby->rot.z = yaw;
                vars->voice = -1;
                vars->fade_timer = scale_ticks(truncate_float_to_s32(fade_time));
            }
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            break;
        case PICTURE_IS_ON: {
            float half_height, half_width, height_sq;
            half_height = (float)vars->strands * vars->spacing * 0.5f;
            half_width = vars->width * 0.5f;
            *(VecQuad *)bounds = *(VecQuad *)&moby->pos;
            height_sq = half_height * half_height;
            bounds[2] += half_height;
            bounds[3] = square_root(height_sq + half_width * half_width);
            if (fast_vec_dist(&moby->pos, &orxon_camera_pos) < PICTURE_DISTANCE &&
                0.0f <= (float)FastBSphereCheck(bounds, PICTURE_DISTANCE)) {
                add_late_draw_callback((void *)draw_force_field_l10, moby);
            }
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            break;
        }
        case PICTURE_FADES: {
            int voice;
            float half_height, half_width, height_sq;
            fast_dec_timer(&vars->fade_timer);
            voice = vars->voice;
            if (voice != -1) {
                VoicePoolRow *row = VOICE_ROW(voice);
                if (row->owner == moby && row->state != VOICE_FREE) {
                    Sound_StopSlot(voice);
                }
            }
            vars->voice = -1;
            half_height = (float)vars->strands * vars->spacing * 0.5f;
            half_width = vars->width * 0.5f;
            *(VecQuad *)scratch.bounds = *(VecQuad *)&moby->pos;
            height_sq = half_height * half_height;
            scratch.bounds[2] += half_height;
            scratch.bounds[3] = square_root(height_sq + half_width * half_width);
            if (fast_vec_dist(&moby->pos, &orxon_camera_pos) < PICTURE_DISTANCE &&
                0.0f <= (float)FastBSphereCheck(scratch.bounds, PICTURE_DISTANCE)) {
                add_late_draw_callback((void *)draw_force_field_l10, moby);
            }
            break;
        }
    }
}

extern f32 orxon_force_field_row_uv_phase_step MACRO_ADDR; /* along the texture from point to point */
extern s32 force_field_strand_life_ticks MACRO_ADDR;
extern s32 force_field_strand_fade_out_ticks MACRO_ADDR;
extern f32 orxon_force_field_base_uvs[][2];
extern f32 orxon_force_field_quad_vertex_offsets[][4];
/* The four selectors of GS_REG_ALPHA, and the two colours between which a strand goes. KEPT: they are ints, but as
   shorts with a cast they are addressed as here. */
extern short orxon_force_field_blend_minuend_selector;
extern short orxon_force_field_blend_subtrahend_selector;
extern short orxon_force_field_blend_alpha_factor_selector;
extern short orxon_force_field_blend_addend_selector;
extern short force_field_lightning_color;
extern short force_field_lightning_color_ends;
#define GP_INT(name) (*(s32 *)&(name))
#define GP_FLOAT(name) (*(f32 *)&(name))
/* KEPT: fast_vec_dist and others by a cast, so that they take a float back. */
#define VEC_DIST(a, b) (((f32 (*)(void *, void *))fast_vec_dist)(a, b))
#define INT_TO_FLOAT(i) (((f32 (*)(s32))IntToFloat)(i))
#define FLOAT_TO_INT(f) (((s32 (*)(f32))truncate_float_to_s32)(f))
#define TICKS(f) (((f32 (*)(f32))scale_frames)(f))

/* Draws the strips of a force field, with the lightning that jitter_strand_grid_update works out. It fades out between
   48 and 80 from the camera. */
void draw_force_field_l10(Moby *moby) {
    FieldPictureVars *vars = (FieldPictureVars *)moby->pvars;
    LightningVars *lightning = (LightningVars *)MOBY_AT(orxon_mobys, vars->lightning)->pvars;
    Vec4 matrices[(unsigned int)vars->strands][4];
    struct {
        WorldQuad unused; /* made like the other one, but not drawn */
        WorldQuad quad;
        Vec4 scale[4];
    } buffers __attribute__((aligned(16)));
    int i, j, group, point, corner;
    float near, scroll;
    unsigned char *order;
    /* KEPT: lightning->timers[group][], lightning->pos[group][] and the uv of the quads in steps, for the same places
       on the stack. */
    int group_timers;
    char *lightning_end;
    char *timers;
    int group_points;
    f32 *unused_u;
    int next_group, next_point;
    f32 *u, *unused_v, *v; /* of the corners, two floats apart */

    {
        float distance = VEC_DIST(&moby->pos, &orxon_camera_pos);
        if (distance > PICTURE_FADE_START) {
            near = (PICTURE_DISTANCE - distance) * (1.0f / 32.0f);
        } else {
            near = 1.0f;
        }
    }
    set_scale_matrix(buffers.scale, vars->width * 0.5f);
    unused_u = buffers.unused.uv[0];
    u = buffers.quad.uv[0];
    unused_v = unused_u + 1;
    v = u + 1;
    {
        int n;
        for (n = 0; n < vars->strands; n++) {
            euler_to_matrix(matrices[n], &moby->rot);
            multiply_matrix(matrices[n], matrices[n], buffers.scale);
            matrices[n][3].q = *(VecQuad *)&moby->pos;
            matrices[n][3].f[2] += INT_TO_FLOAT(n + 1) * vars->spacing;
        }
    }
    {
        u64 texture = GetEffectTex(14);
        u64 blend = ((u64)GP_INT(orxon_force_field_blend_minuend_selector)) |
                    ((u64)GP_INT(orxon_force_field_blend_subtrahend_selector) << 2) |
                    ((u64)GP_INT(orxon_force_field_blend_alpha_factor_selector) << 4) |
                    ((u64)GP_INT(orxon_force_field_blend_addend_selector) << 6) | 0x8000000000ULL;
        buffers.quad.tex0 = texture;
        buffers.unused.tex0 = texture;
        buffers.quad.tex1 = GS_TEX1_SMOOTH;
        buffers.unused.tex1 = GS_TEX1_SMOOTH;
        buffers.quad.clamp = GS_CLAMP_REPEAT;
        buffers.unused.clamp = GS_CLAMP_REPEAT;
        buffers.quad.alpha = blend;
        buffers.unused.alpha = blend;
    }
    {
        int k;
        for (k = 0; k < 4; k++) {
            unused_v[k * 2] = v[k * 2] = orxon_force_field_base_uvs[k][1];
        }
    }
    group = 0;
    do {
        next_group = group + 1;
        scroll = 0.0f;
        point = 0;
        do {
            int next;
            scroll += orxon_force_field_row_uv_phase_step;
            if (scroll > 1.0f) {
                scroll -= 1.0f;
            }
            next_point = point + 1;
            for (j = 0; j < 4; j++) {
                unused_u[j * 2] = u[j * 2] = orxon_force_field_base_uvs[j][0] + scroll + lightning->scroll;
            }
            for (i = 0; i < vars->strands; i = next) {
                int offset;
                int left;
                float part;
                unsigned int color;
                order = vars->order;
                group_timers = group * sizeof(lightning->timers[0]);
                lightning_end = (char *)lightning + 0x10000;
                timers = lightning_end + (sizeof(lightning->pos) * 2 - 0x10000);
                left = *(int *)(timers + (order[i] * 4 + group_timers));
                group_points = group * sizeof(lightning->pos[0]);
                if (left > force_field_strand_fade_out_ticks) {
                    part = INT_TO_FLOAT(left - force_field_strand_fade_out_ticks) /
                           INT_TO_FLOAT(force_field_strand_life_ticks - force_field_strand_fade_out_ticks);
                } else {
                    part = 1.0f - INT_TO_FLOAT(left) / INT_TO_FLOAT(force_field_strand_fade_out_ticks);
                }
                color =
                    FastTweenColor(GP_INT(force_field_lightning_color), GP_INT(force_field_lightning_color_ends), part);
                color = (color & 0xffffff) + (FLOAT_TO_INT(near * near * INT_TO_FLOAT((int)color >> 24)) << 24);
                if (moby->state == PICTURE_FADES) {
                    float timer = INT_TO_FLOAT(vars->fade_timer);
                    float whole = TICKS(GP_FLOAT(orxon_force_field_fade_seconds) * 60.0f);
                    color = (FLOAT_TO_INT(timer * 255.0f / whole) << 24) | 0xffffff;
                }
                corner = 0;
                offset = i * sizeof(matrices[0]);
                next = i + 1;
                buffers.quad.color[3] = color;
                buffers.quad.color[2] = color;
                buffers.quad.color[1] = color;
                buffers.quad.color[0] = color;
                for (; corner < 4; corner++) {
                    FastVecAdd(buffers.quad.corner[corner], orxon_force_field_quad_vertex_offsets[corner],
                               (char *)lightning + group_points +
                                   (point + (corner >> 1)) * sizeof(lightning->pos[0][0]) + order[i] * sizeof(Vec4));
                }
                draw_world_quad(&buffers.quad, (char *)matrices + offset, 0);
            }
            point = next_point;
        } while (point < LIGHTNING_POINTS - 1);
        group = next_group;
    } while (group < LIGHTNING_GROUPS);
}

extern void random_vector(void *, float, float);

extern float force_field_strand_drift_speed SDATA(force_field_strand_drift_speed);
extern float force_field_strand_y_span SDATA(force_field_strand_y_span);
extern float force_field_strand_scroll_rate SDATA(force_field_strand_scroll_rate);

/* Moby.state of the moby with the lightning */
enum LightningState { LIGHTNING_STARTS = 0, LIGHTNING_RUNS = 1 };

/* The lightning in the force fields; all of them share it. There are 4 groups of 10 strands of 20 points. A strand
   starts straight, its points drift apart in random directions, and after 45 frames it starts again; the groups take
   turns. It is not there for Clank.
   Adapted from Lombyte's draft of FUN_L10_002dcc58 (GPL-3.0), with PAL symbols. */
void jitter_strand_grid_update(Moby *moby) {
    LightningVars *vars = ((LightningVars *)moby->pvars);
    Vec4 drift[LIGHTNING_POINTS][LIGHTNING_STRANDS];

    switch (moby->state) {
        case LIGHTNING_STARTS:
            if (g_current_level_index == LEVEL_ORXON && hero_vehicle_mode == HERO_AS_CLANK) {
                DeleteMoby(moby);
                break;
            }
            force_field_strand_fade_out_ticks = 22;
            force_field_strand_life_ticks = 45;
            {
                int i;
                for (i = 0; i < LIGHTNING_STRANDS; i++) {
                    int start = i * force_field_strand_life_ticks / LIGHTNING_STRANDS;
                    vars->timers[0][i] = start;
                    vars->timers[1][i] = start + 11;
                    vars->timers[2][i] = start + 23;
                    vars->timers[3][i] = start + 34;
                }
            }
            moby->state = LIGHTNING_RUNS;
            break;
        case LIGHTNING_RUNS: {
            int group, strand, point;

            vars->scroll += force_field_strand_scroll_rate * g_frame_time;
            if (vars->scroll > 1.0f) {
                vars->scroll -= 1.0f;
            }
            for (group = 0; group < LIGHTNING_GROUPS; group++) {
                for (strand = 0; strand < LIGHTNING_STRANDS; strand++) {
                    if (fast_dec_timer(&vars->timers[group][strand])) {
                        for (point = 0; point < LIGHTNING_POINTS; point++) {
                            clear_vector(&vars->pos[group][point][strand]);
                            vars->pos[group][point][strand].f[1] =
                                point * (force_field_strand_y_span / 20.0f) - force_field_strand_y_span * 0.5f;
                            vars->pos[group][point][strand].f[3] = 1.0f;
                            random_vector(&drift[point][strand], 0.0f, force_field_strand_drift_speed * g_frame_time);
                        }
                        /* Each point drifts like the mean of itself and its two neighbours; the ends stay. */
                        for (point = 1; point < LIGHTNING_POINTS - 1; point++) {
                            FastVecAdd(&vars->velocity[group][point][strand], &drift[point - 1][strand],
                                       &drift[point][strand]);
                            FastVecAdd(&vars->velocity[group][point][strand], &vars->velocity[group][point][strand],
                                       &drift[point + 1][strand]);
                            FastVecScale(&vars->velocity[group][point][strand], &vars->velocity[group][point][strand],
                                         0.333f);
                        }
                        vars->timers[group][strand] = force_field_strand_life_ticks;
                    } else {
                        int k;
                        for (k = 1; k < LIGHTNING_POINTS - 1; k++) {
                            int point = k;
                            FastVecAdd(&vars->pos[group][point][strand], &vars->pos[group][point][strand],
                                       &vars->velocity[group][point][strand]);
                        }
                    }
                }
            }
            break;
        }
    }
}

/* ---- A spark on a wire ---- */

/* Vars of one spark (1090) */
typedef struct SparkVars {
    LevelPath *path; /* 0x00 the wire */
    f32 distance; /* 0x04 along it */
    f32 speed; /* 0x08 per frame */
    f32 first_length; /* 0x0C of the first piece of the path */
    Moby *source; /* 0x10 where it came from */
    s32 timer; /* 0x14 frames it has left */
    f32 slowdown; /* 0x18 what is left of the speed after a frame */
} SparkVars;

#define SPARK_LIFE (10.0f / (g_frame_time * SPARK_SPEED)) /* frames: the time for a way of 10 */

/* Makes one spark on a wire. The distance is where on the path it starts, and first_length the length of the first
   piece of the path. Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l10/gameplay/entities/00295a38.c, FUN_L10_002dd270. */
Moby *spawn_path_spark_effect(Moby *source, void *pos, LevelPath *path, float distance, float speed,
                              float first_length) {
    Moby *moby = CreateMoby(SPARK_CLASS);
    SparkVars *vars;
    float life;
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->alpha = 64;
        moby->state = 0;
        vars = ((SparkVars *)moby->pvars);
        *(VecQuad *)(&moby->pos) = *(VecQuad *)pos;
        set_moby_color(moby, 127, 64, 0);
        life = SPARK_LIFE;
        vars->path = path;
        vars->distance = distance;
        vars->speed = speed;
        vars->first_length = first_length;
        vars->source = source;
        vars->timer = truncate_float_to_s32(life);
        vars->slowdown = random_float_between(0.999f, 0.97f);
        spawn_glow_on_moby_particle(126000.008f, moby, 0x1F4F7F7F, truncate_float_to_s32(SPARK_LIFE), -1);
    }
    return moby;
}

extern float frame_scale MACRO_ADDR;

/* One spark on a wire: it runs along, slows down, grows and shrinks, and hits who is within 0.15. */
void path_spark_effect_update(Moby *m) {
    Vec4 old_pos, pos;
    float piece, part;
    SparkVars *vars = (SparkVars *)m->pvars;
    old_pos.q = *(VecQuad *)&m->pos;
    vars->distance += vars->speed;
    vars->speed *= (vars->slowdown - 1.0f) * frame_scale + 1.0f;
    path_sample_at_distance(vars->distance, vars->first_length, (void *)(*(int *)&vars->path), &piece, &part, &m->pos);
    m->rot.x = random_angle_radians();
    m->rot.y = random_angle_radians();
    m->rot.z = random_angle_radians();
    if (fast_dec_timer(&vars->timer)) {
        DeleteMoby(m);
        return;
    }
    if (vars->timer < truncate_float_to_s32(SPARK_LIFE) / 2) {
        float left = IntToFloat(vars->timer);
        m->scale = m->pclass->scale * left / IntToFloat(truncate_float_to_s32(SPARK_LIFE) / 2) * 0.5f;
    } else if ((truncate_float_to_s32(SPARK_LIFE) / 4) * 3 < vars->timer) {
        float gone = IntToFloat(truncate_float_to_s32(SPARK_LIFE) - vars->timer);
        m->scale = m->pclass->scale * gone / IntToFloat(truncate_float_to_s32(SPARK_LIFE) / 4) * 0.5f;
    }
    if (m->pclass->scale * 0.25f < m->scale) {
        int count = coll_sphere_mobys(&m->pos, 0.15f, COLL_BOTH_SIDES, vars->source, 0);
        pos.q = *(VecQuad *)&m->pos;
        SendRadialMessageToMobys(vars->source, &pos, orxon_coll_sphere_moby_hits, count, 0,
                                 HIT_FROM_BLAST | HIT_HURTS_HERO, 2, 1, 2.0f, 1.0f, 1.0f);
    }
}

/* ---- The blocked cave, and the wall that is broken ---- */

extern HitMessage orxon_moby_hits[]; /* moby_hits: the hits of this frame */

/* A blocked cave (MOBY_CLASS_BLOCK_CAVE). Only a missile of the Visibomb or of the gold Devastator that comes from
   the side of its -x axis opens it, for good. */
void blocked_cave_update(Moby *moby) {
    int i;
    HitMessage *message;
    Vec4 to_local[4];
    Vec4 way;
    unsigned short id = moby->save_id;
    if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 || IS_KILLED(id)) {
        DeleteMoby(moby);
        return;
    }
    moby->draw_dist = 128;
    message = orxon_moby_hits;
    for (i = 0; i < 64; i++, message++) {
        if ((Moby *)message->target == moby) {
            if (message->flags & HIT_BREAKS_METAL) {
                Moby *missile = (Moby *)message->source;
                if (missile->oclass == MOBY_CLASS_VISIBOMB_MISSILE ||
                    missile->oclass == MOBY_CLASS_GOLD_DEVASTATOR_MISSILE) {
                    FastVecSub(&way, &moby->pos, &missile->pos);
                    matrix_from_basis_rows(to_local, &moby->rot_row0);
                    transform_vector(&way, &way, to_local);
                    if (way.f[0] > 0.25f) {
                        MARK_KILLED(moby);
                        MARK_KILLED_NOW(moby);
                        DeleteMoby(moby);
                        return;
                    }
                    message->target = 0; /* this hit does nothing */
                } else {
                    message->target = 0;
                }
            }
        }
    }
}

#define BROKEN_WALL_CLASS 1122

/* Puts the lower part of the broken wall in the place of the one that the gun destroyed, at height 59. */
Moby *spawn_fixed_height_destruction_moby(Moby *wall) {
    Moby *moby = (Moby *)CreateMoby(BROKEN_WALL_CLASS);
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        *(int *)&moby->rot.x = 0;
        *(int *)&moby->rot.y = 0;
        moby->rot.z = wall->rot.z;
        moby->light = wall->light;
        qcopy(&moby->pos, &wall->pos);
        moby->pos.z = 59.0f;
        moby_build_matrix(moby);
    }
    return moby;
}

/* ---- Screamers and darters ---- */

/* Vars of a Screamer and of a darter */
typedef struct FlyerVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    Knockback knock; /* 0x060 */
    TargetLock lock; /* 0x0C0 */
    ColorFade color_fade; /* 0x110 */
    Vec4A velocity; /* 0x120 per frame */
    Vec4A home; /* 0x130 */
    Vec4A goal; /* 0x140 */
    s32 path; /* 0x150 of a Screamer: the one it flies, place in orxon_paths */
    u8 pad_154[4];
    s32 path_point; /* 0x158 the point it flies to */
    u8 pad_15C[4];
    s32 sleepers[4]; /* 0x160 of a Screamer: mobys whose groups it wakes, places in orxon_mobys. w of a path point is
                        the number of one, from 1 on. */
    f32 turn_velocity; /* 0x170 */
    s32 sort; /* 0x174 enum FlyerSort */
    f32 sight; /* 0x178 how far from its home it goes for a target */
    s32 area_path; /* 0x17C it only sees a target inside this path, -1 none */
    f32 sight_now; /* 0x180 */
    s32 taunted_timer; /* 0x184 frames for which it sees farther, after a Taunter */
    f32 sleep_sight; /* 0x188 the same two while Moby.state is 1 */
    s32 sleep_area_path; /* 0x18C */
    f32 side; /* 0x190 a darter dives this far beside its target (angle) */
    s32 cuboid; /* 0x194 of FLYER_IN_CUBOID: where it flies and sees, place in orxon_cuboids */
    s32 hover_timer; /* 0x198 frames */
    union {
        s32 timer; /* of a Screamer: frames until it flies to another place */
        f32 bob_phase; /* of a darter */
    } wait; /* 0x19C */
    f32 below; /* 0x1A0 how far it flies below the middle of its cuboid */
    s32 below_timer; /* 0x1A4 frames until that is another number */
    u8 pad_1A8[200];
    Manip manip; /* 0x270 */
} FlyerVars;

/* FlyerVars.sort */
enum FlyerSort {
    FLYER_NEAR_HOME = 0,
    FLYER_ONE = 1, /* the only sort of a Screamer; a darter of this sort is deleted */
    FLYER_IN_CUBOID = 2 /* flies up to 1.5 below the middle of its cuboid, and attacks at the height of the middle */
};

/* Moby.state of a Screamer */
enum ScreamerState {
    SCREAMER_STARTS = 0,
    SCREAMER_SLEEPS = 1,
    SCREAMER_WAKES = 2,
    SCREAMER_RESTS = 3, /* nothing sets this one, 7 or 8 (the last is the way home of the darter) */
    SCREAMER_RISES = 4,
    SCREAMER_FLIES = 5, /* its path */
    SCREAMER_SCREAMS = 6,
    SCREAMER_IS_HOME = 7,
    SCREAMER_FLIES_HOME = 8,
    SCREAMER_HOVERS = 9,
    SCREAMER_FLIES_ABOUT = 10,
    SCREAMER_DIES = 11
};

/* Its animations */
enum ScreamerAnim { SCREAMER_ANIM_WAKE = 1, SCREAMER_ANIM_SCREAM = 3, SCREAMER_ANIM_FLY = 4, SCREAMER_ANIM_DIE = 5 };

/* Moby.state of a darter */
enum DarterState {
    DARTER_STARTS = 0,
    DARTER_RESTS = 1, /* nothing sets it here */
    DARTER_RISES = 2, /* its group was woken */
    DARTER_FLIES = 3,
    DARTER_HOVERS = 4,
    DARTER_FLIES_HOME = 5,
    DARTER_AIMS = 6,
    DARTER_DIVES = 7,
    DARTER_BITES = 8,
    /* and of FLYER_IN_CUBOID */
    DARTER_CIRCLES = 9,
    DARTER_COMES_NEAR = 10,
    DARTER_ATTACKS = 11,
    DARTER_GOES_BACK = 12,

    DARTER_DIES = 13
};

/* Its animations */
enum DarterAnim { DARTER_ANIM_AIM = 1, DARTER_ANIM_BITE = 2, DARTER_ANIM_FLY = 3, DARTER_ANIM_DIE = 4 };

#define FLYER_HEIGHT 2.0f /* above its home */
#define BLEND_TO(moby, anim, frame, ticks)                                   \
    if ((moby)->next_seq != (anim)) {                                        \
        MobyBlendAnimation((void *)(moby), anim, frame, scale_ticks(ticks)); \
    }

extern void set_ground_height_band(void *);
extern float SteerAngleWithVelocity(float *, float, float *, float, float, float);
extern void ClampVectorLength(void *, float);
extern int move_moby_with_collision_integer_radius(void *, void *, float, int, float, int);
extern float step_angle_toward_target(float *, int, float, float);
extern void MobySpringTurn(void *moby, float goal, float *velocity, float accel, float damping, float max);
extern int step_moby_motion(void *, void *);
extern void spawn_small_gold_explosion(void *, void *, int, float, float);
extern Vec4 orxon_coll_hit_point; /* GROUND_HIT->point */

extern void activate_waiting_moby_group_members(Moby *m);
extern void update_screamer_hit_reactions_and_targeting(Moby *moby);

/* A Screamer (MOBY_CLASS_SCREAMER). It rises when the hero is near and flies along a path. At some points of the
   path it screams, which wakes the group of a moby, sleeping crabs here (measured). At the end of the path it stays
   there and flies about. It does not attack. */
void screamer_update(Moby *m) {
    Vec4 to;
    float way;
    float speed;
    FlyerVars *vars = (FlyerVars *)m->pvars;
    Moby *target;

    update_screamer_hit_reactions_and_targeting(m);
    target = vars->lock.moby;
    apply_big_head_cheat((void *)m, 0, &vars->manip, 2.5f);
    if (m->visible != 0 && fast_vec_dist(&m->pos, &orxon_camera_pos) < 29.0f) {
        set_ground_height_band(m);
        m->shadow_range = 23;
    }
    m->anim_speed = 1.0f;
    switch (m->state) {
        case SCREAMER_STARTS:
            vars->info.aim_height = 0.5f;
            vars->info.health = 1.0f;
            vars->info.max_health = 1;
            vars->info.weight = 0;
            vars->info.wrench_sound = 1;
            m->flags |= MOBY_IS_TARGET;
            qcopy(&vars->home, &m->pos);
            qcopy(&vars->goal, &vars->home);
            if (vars->sort != FLYER_ONE) {
                DeleteMoby(m);
            } else {
                m->state = SCREAMER_SLEEPS;
            }
            break;
        case SCREAMER_SLEEPS:
            if (vars->lock.result == LOCK_NONE && vars->sort != FLYER_NEAR_HOME) {
                break;
            }
            m->state = SCREAMER_WAKES;
            BLEND_TO(m, SCREAMER_ANIM_WAKE, 0, 10);
            break;
        case SCREAMER_WAKES:
            if ((m->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                break;
            }
            m->state = SCREAMER_RISES;
            clear_vector(&vars->velocity);
            BLEND_TO(m, SCREAMER_ANIM_FLY, 0, 10);
            break;
        case SCREAMER_RESTS:
            break;
        case SCREAMER_RISES:
            m->anim_speed = 4.0f;
            if (ApproachWithVelocity(&m->pos.z, vars->home.z + FLYER_HEIGHT, &vars->velocity.z, g_frame_time_sq * 18.0f,
                                     g_frame_time_sq * 18.0f, g_frame_time * 6.0f) == 0.0f) {
                m->state = SCREAMER_FLIES;
            }
            break;
        case SCREAMER_FLIES: {
            float distance;
            m->anim_speed = 4.0f;
            qcopy(&to, &orxon_paths[vars->path]->points[vars->path_point]);
            speed = FastVecLength(&vars->velocity);
            distance = fast_vec_dist(&to, &m->pos);
            *(int *)&way = 0;
            SteerAngleWithVelocity(&m->rot.z, fast_atan2(to.f[0] - m->pos.x, to.f[1] - m->pos.y), &vars->turn_velocity,
                                   g_frame_time_sq * DEG(1440), g_frame_time_sq * DEG(1440), g_frame_time * DEG(2880));
            if (FastDiffRots(fast_atan2(to.f[0] - m->pos.x, to.f[1] - m->pos.y), m->rot.z) < DEG(45)) {
                ApproachWithVelocity(&way, distance, &speed, g_frame_time_sq * 20.0f, g_frame_time_sq * 20.0f,
                                     g_frame_time * 20.0f);
                FastVecSub(&vars->velocity, &to, &m->pos);
                ClampVectorLength(&vars->velocity, speed);
            } else {
                clear_vector(&vars->velocity);
            }
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, 0.0f, 0);
            if (!(distance < 1.0f)) {
                break;
            }
            {
                int point = vars->path_point++;
                if (0.0f < orxon_paths[vars->path]->points[point].w) {
                    m->state = SCREAMER_SCREAMS;
                    BLEND_TO(m, SCREAMER_ANIM_SCREAM, 0, 10);
                } else {
                    if (point + 1 != orxon_paths[vars->path]->count) {
                        break;
                    }
                    /* The end of the path: from now on it lives here. */
                    m->state = SCREAMER_FLIES_ABOUT;
                    BLEND_TO(m, SCREAMER_ANIM_FLY, 0, 10);
                    probe_ground_height(&m->pos, 0, 0.5f);
                    qcopy(&vars->home, &orxon_coll_hit_point);
                    qcopy(&vars->goal, &m->pos);
                }
            }
            break;
        }
        case SCREAMER_SCREAMS:
            SteerAngleWithVelocity(&m->rot.z, fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(1440), g_frame_time_sq * DEG(1440),
                                   g_frame_time * DEG(2880));
            if ((m->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                break;
            }
            {
                Moby *sleeper =
                    &orxon_mobys[vars->sleepers[truncate_float_to_s32(
                                                    orxon_paths[vars->path]->points[vars->path_point - 1].w) -
                                                1]];
                if (sleeper != 0) {
                    activate_waiting_moby_group_members(sleeper);
                }
            }
            if (vars->path_point == orxon_paths[vars->path]->count) {
                m->state = SCREAMER_FLIES_ABOUT;
                BLEND_TO(m, SCREAMER_ANIM_FLY, 0, 10);
                probe_ground_height(&m->pos, 0, 0.5f);
                qcopy(&vars->home, &orxon_coll_hit_point);
                qcopy(&vars->goal, &m->pos);
            } else {
                m->state = SCREAMER_FLIES;
                BLEND_TO(m, SCREAMER_ANIM_FLY, 0, 10);
            }
            break;
        case SCREAMER_IS_HOME:
            break;
        case SCREAMER_FLIES_HOME: {
            float zero = 0.0f;
            float rise;
            step_angle_toward_target(&m->rot.y, 0, zero, g_frame_time * DEG(720));
            MobySpringTurn(m, fast_atan2(vars->home.x - m->pos.x, vars->home.y - m->pos.y), &vars->turn_velocity, 0.02f,
                           0.3f, g_frame_time * DEG(360));
            vars->velocity.x = FastCos(m->rot.z) * (g_frame_time * 6.0f);
            vars->velocity.y = FastSin(m->rot.z) * (g_frame_time * 6.0f);
            vars->velocity.z = zero;
            rise = vars->home.z + FLYER_HEIGHT - m->pos.z;
            if (g_frame_time * 6.0f < rise) {
                rise = g_frame_time * 6.0f;
            } else if (rise < g_frame_time * -6.0f) {
                rise = g_frame_time * -6.0f;
            }
            vars->velocity.z = rise;
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, 0.0f, 0);
            if (vec_distance_xy(&m->pos, &vars->home) < 2.0f) {
                m->state = SCREAMER_IS_HOME;
            }
            break;
        }
        case SCREAMER_HOVERS: {
            float radius;
            float angle;
            float zero;
            if (!fast_dec_timer(&vars->wait.timer)) {
                break;
            }
            zero = 0.0f;
            vars->wait.timer = scale_ticks(120);
            radius = random_float_between(zero, 3.0f);
            angle = random_angle_radians();
            to.f[0] = FastCos(angle) * radius;
            to.f[1] = FastSin(angle) * radius;
            to.f[2] = zero;
            to.f[2] = random_float_between(5.0f, 7.0f);
            FastVecAdd(&vars->goal, &to, &vars->home);
            m->state = SCREAMER_FLIES_ABOUT;
            break;
        }
        case SCREAMER_FLIES_ABOUT:
            MobySpringTurn(m, fast_atan2(vars->goal.x - m->pos.x, vars->goal.y - m->pos.y), &vars->turn_velocity, 0.05f,
                           0.3f, 0.2f);
            /* It moves by info.velocity, so that missiles aim ahead of it. */
            FastVecSub(&vars->info.velocity, &vars->goal, &m->pos);
            ClampVectorLength(&vars->info.velocity, g_frame_time * 4.0f);
            FastVecAdd(&to, &vars->info.velocity, &m->pos);
            if (coll_sphere(&to, 0.4f, 0, m)) {
                clear_vector(&vars->info.velocity);
                m->state = SCREAMER_HOVERS;
            } else {
                qcopy(&m->pos, &to);
            }
            if (FastVecLength(&vars->info.velocity) == 0.0f) {
                m->state = SCREAMER_HOVERS;
            }
            break;
        case SCREAMER_DIES:
            if ((step_moby_motion(m, &vars->knock) & KNOCK_HIT_GROUND) == 0) {
                break;
            }
            SetDeathBits(m, 512, -1);
            spawn_small_gold_explosion(m, &m->pos, -1, 0.5f, 10.0f);
            DeleteMoby(m);
            break;
    }
}

extern int hero_at_screamer_skill_point MACRO_ADDR; /* cuboid 71, see help_hints_update_l10 */

extern int ComputeHitResponse(void *, void *, void *, int, int *, float *, int, int);
extern void InitKnockback(void *, void *, float, int, int, int);
extern void StartColorFade(void *, void *);
extern void StepColorFade(void *, void *);
extern int FindNearestEligibleMoby(float, void *, void *, int, int, void *, int);

/* Takes the hits on a Screamer, which dies of the first (1 health), and picks its target. A kill while the hero
   stands in the cuboid of the hints gives skill point 16 (Sniper). */
void update_screamer_hit_reactions_and_targeting(Moby *moby) {
    FlyerVars *vars = (FlyerVars *)moby->pvars;
    HitMessage *hit;
    Vec4 way;
    Vec4 local;
    int hit_result;
    int lock;
    float yaw;
    unsigned char *skill_points;

    if (vars->info.taunter != 0) {
        vars->taunted_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->taunted_timer);
    if (moby->state != SCREAMER_DIES) {
        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        ComputeHitResponse(moby, hit, &vars->info, 5, &hit_result, 0, 0, HIT_AGAIN_STRONG_FIRE_MOVES);
        if (hit != 0) {
            if (vars->info.health <= hit->damage) {
                if (hero_at_screamer_skill_point != 0 &&
                    (skill_points = gSkillPoints, skill_points[SKILL_POINT_ORXON_SCREAMER]) == 0) {
                    skill_points[SKILL_POINT_ORXON_SCREAMER] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
                vars->info.health = 0.0f;
                moby->flags &= ~MOBY_IS_TARGET;
                BLEND_TO(moby, SCREAMER_ANIM_DIE, 0, 10);
                moby->state = SCREAMER_DIES;
                vars->knock.gravity = g_frame_time_sq * 26.0f;
                vars->knock.unk_3D = 3;
                vars->knock.drag = 0.0005f;
                vars->knock.flags = 9;
                vars->knock.speed = g_frame_time * 7.0f;
                vars->knock.rise_speed = g_frame_time * 10.0f;
                if (hit->has_push & 1) {
                    yaw = fast_atan2(hit->push.f[0], hit->push.f[1]);
                } else {
                    yaw = fast_atan2(moby->pos.x - hit->place.f[0], moby->pos.y - hit->place.f[1]);
                }
                InitKnockback(moby, &vars->knock, yaw, SCREAMER_ANIM_DIE, 1, 0);
                vars->color_fade.color[0] = 120;
                StartColorFade(moby, &vars->color_fade);
                spawn_randomized_bolt_drop(moby, 1, 3, 0, -1);
            } else {
                vars->info.health = vars->info.health - hit->damage;
                vars->color_fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->color_fade);
            }
            moby->hit_slot = MOBY_NO_HIT;
        }
    }
    StepColorFade(moby, &vars->color_fade);
    if (vars->sort == FLYER_IN_CUBOID) {
        vars->sight_now = 42.0f;
    } else if (vars->taunted_timer != 0) {
        vars->sight_now = vars->sight + 6.0f;
    } else if (moby->state == SCREAMER_SLEEPS) {
        vars->sight_now = vars->sleep_sight;
    } else {
        vars->sight_now = vars->sight;
    }

    if (vars->sort == FLYER_IN_CUBOID) {
        lock = FindNearestTargetMoby(moby, &vars->lock, vars->sight_now);
        if (lock != LOCK_NONE) {
            LevelCuboid *cuboid = &orxon_cuboids[vars->cuboid];
            FastVecSub(&way, &g_hero.motion.pos, &cuboid->pos);
            way.f[3] = 0.0f;
            transform_vector_by_basis(&local, &way, cuboid->inverse);
            /* BUG: 0 where the darter has 1, so only half of the cuboid counts. A Screamer of this sort is deleted. */
            if (local.f[0] <= -1.0f || 0.0f <= local.f[0] || local.f[1] <= -1.0f || 1.0f <= local.f[1] ||
                local.f[2] <= -1.0f || 1.0f <= local.f[2]) {
                vars->lock.result = LOCK_NONE;
            }
        }
    } else if (moby->state == SCREAMER_SLEEPS && vars->sleep_area_path >= 0) {
        lock = FindNearestEligibleMoby(vars->sight_now, moby, &vars->lock, 0, 0,
                                       orxon_paths[vars->sleep_area_path]->points,
                                       orxon_paths[vars->sleep_area_path]->count);
    } else if (moby->state != SCREAMER_SLEEPS && vars->area_path >= 0) {
        lock = FindNearestEligibleMoby(vars->sight_now, moby, &vars->lock, 0, 0, orxon_paths[vars->area_path]->points,
                                       orxon_paths[vars->area_path]->count);
    } else {
        lock = FindNearestTargetMoby(moby, &vars->lock, vars->sight_now);
    }
    if (lock != LOCK_NONE) {
        if (vars->sight_now < vec_distance_xy(&vars->home, &vars->lock)) {
            vars->lock.result = LOCK_NONE;
        } else if (moby->visible == 0) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}

/* A group is a list of places in orxon_mobys; the last one has the top bit set. */
#define GROUP_MOBY(entry) ((entry) & 0x7FFF)

/* Moby.state of a member of such a group: SCREAMER_SLEEPS and SCREAMER_WAKES, or DARTER_RESTS and DARTER_RISES */
#define GROUP_MEMBER_SLEEPS 1
#define GROUP_MEMBER_WAKES 2

/* Wakes each one that sleeps in the group of a moby. */
void activate_waiting_moby_group_members(Moby *m) {
    short *entry;
    if (m->group != MOBY_NO_GROUP) {
        entry = orxon_moby_groups[m->group];
        if (entry != 0) {
            do {
                Moby *mobys = orxon_mobys;
                Moby *member = MOBY_AT(mobys, GROUP_MOBY(*(unsigned short *)entry));
                if (member->state == GROUP_MEMBER_SLEEPS) {
                    member->state = GROUP_MEMBER_WAKES;
                }
            } while (*entry++ >= 0);
        }
    }
}
/* Distances, times and angles of the darter */
extern float l10_darter_attack_distance SDATA(l10_darter_attack_distance);
extern float l10_darter_min_wander_height_offset SDATA(l10_darter_min_wander_height_offset);
extern float l10_darter_max_wander_height_offset SDATA(l10_darter_max_wander_height_offset);
extern float l10_darter_bob_amplitude SDATA(l10_darter_bob_amplitude);
extern float l10_darter_bob_period_seconds SDATA(l10_darter_bob_period_seconds);
extern float l10_darter_max_depth SDATA(l10_darter_max_depth);
extern float l10_darter_height_change_interval_seconds SDATA(l10_darter_height_change_interval_seconds);
/* For MobyTargetInfo: from how near the hero looks at it, and how far above its place */
extern float darter_look_range SDATA(darter_look_range);
extern float darter_look_height SDATA(darter_look_height);
void update_darter_hit_reactions_and_targeting(Moby *moby);
void set_moby_group_command_frames(Moby *moby);

/* Another height below the middle of the cuboid, and the time until the next one */
#define CHANGE_HEIGHT(vars, zero)                                                                                 \
    (vars)->below = random_float_between(zero, l10_darter_max_depth);                                             \
    (vars)->below_timer = truncate_float_to_s32(scale_frames(l10_darter_height_change_interval_seconds * 60.0f) * \
                                                random_float_between(0.75f, 1.25f))

/* A darter (1199), a small flyer that comes in swarms. One sort lives near its home: it flies about, and when the hero
   comes in reach it aims, dives and bites. The other sort (FLYER_IN_CUBOID) flies up to 1.5 below the middle of a
   cuboid, and comes to a hero in the cuboid at the height of the middle. It keeps the others of its group back for a
   moment when it attacks. After an attack it flies home. It bobs all the time: what the bobbing adds to its height is
   taken off first and added again at the end. */
void darter_update(Moby *m) {
    Vec4 point; /* and other places */
    union {
        Vec4 unused;
        HitInfo attack;
        struct {
            Vec4 unused;
            HitInfo hit;
        } bite;
    } u; /* KEPT: one place on the stack for three uses */
    FlyerVars *vars = (FlyerVars *)m->pvars;
    Moby *target;

    update_darter_hit_reactions_and_targeting(m);
    target = vars->lock.moby;
    apply_big_head_cheat((void *)m, 1, &vars->manip, 2.5f);
    if (m->visible != 0 && fast_vec_dist(&m->pos, &orxon_camera_pos) < 29.0f) {
        set_ground_height_band(m);
        m->shadow_range = 23;
    }
    m->anim_speed = 1.0f;
    if (m->state != DARTER_STARTS && m->state != DARTER_DIES) {
        m->pos.z = m->pos.z - l10_darter_bob_amplitude * FastCos(vars->wait.bob_phase);
    }
    switch (m->state) {
        /* Once: its values, and the state and the height for its sort. */
        case DARTER_STARTS:
            vars->info.aim_height = 0.25f;
            vars->info.health = 1.0f;
            vars->info.max_health = 1;
            vars->info.weight = 0;
            vars->info.wrench_sound = 1;
            m->flags |= MOBY_IS_TARGET;
            qcopy(&vars->home, &m->pos);
            qcopy(&vars->goal, &vars->home);
            vars->wait.bob_phase = random_angle_radians();
            vars->turn_velocity = 0.0f;
            vars->info.look_range = truncate_float_to_s32(darter_look_range);
            vars->info.look_height = truncate_float_to_s32(darter_look_height * 8.0f);
            switch (vars->sort) {
                case FLYER_NEAR_HOME:
                    m->state = DARTER_FLIES;
                    m->pos.z = m->pos.z + FLYER_HEIGHT;
                    BLEND_TO(m, DARTER_ANIM_FLY, 0, 10);
                    break;
                case FLYER_ONE:
                    DeleteMoby(m);
                    return;
                case FLYER_IN_CUBOID:
                    point.f[0] = FastCos(random_angle_radians()) * 10.0f;
                    point.f[1] = FastSin(random_angle_radians()) * 10.0f;
                    m->state = DARTER_CIRCLES;
                    point.f[2] = 0.0f;
                    m->pos.z = orxon_cuboids[vars->cuboid].pos.f[2];
                    add_vectors(&u.unused, &m->pos, &point); /* the sum goes to m->pos */
                    CHANGE_HEIGHT(vars, 0.0f);
                    BLEND_TO(m, DARTER_ANIM_FLY, 0, 10);
                    break;
            }
            break;
        case DARTER_RESTS:
            break;
        /* Rises to its height above its home, then flies about. */
        case DARTER_RISES:
            m->anim_speed = 4.0f;
            if (ApproachWithVelocity(&m->pos.z, vars->home.z + FLYER_HEIGHT, &vars->velocity.z, g_frame_time_sq * 18.0f,
                                     g_frame_time_sq * 18.0f, g_frame_time * 6.0f) == 0.0f) {
                m->state = DARTER_FLIES;
            }
            break;
        /* Flies to `goal` and hovers there; at a wall it takes another one. Aims at a hero more than 3 away when the
           others leave it the time (Moby.command). */
        case DARTER_FLIES: {
            float distance;
            float way;
            float speed;
            float zero;
            m->anim_speed = 4.0f;
            speed = FastVecLength(&vars->velocity);
            distance = fast_vec_dist(&vars->goal, &m->pos);
            way = 0.0f;
            SteerAngleWithVelocity(&m->rot.z, fast_atan2(vars->goal.x - m->pos.x, vars->goal.y - m->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(1440), g_frame_time_sq * DEG(1440),
                                   g_frame_time * DEG(2880));
            if (FastDiffRots(fast_atan2(vars->goal.x - m->pos.x, vars->goal.y - m->pos.y), m->rot.z) < DEG(45)) {
                ApproachWithVelocity(&way, distance, &speed, g_frame_time_sq * 20.0f, g_frame_time_sq * 20.0f,
                                     g_frame_time * 20.0f);
                FastVecSub(&vars->velocity, &vars->goal, &m->pos);
                ClampVectorLength(&vars->velocity, speed);
            } else {
                clear_vector(&vars->velocity);
            }
            zero = 0.0f;
            if (move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, zero, 0) == 1) {
                float radius = random_float_between(4.0f, 6.0f);
                float angle = random_angle_radians();
                point.f[0] = FastCos(angle) * radius;
                point.f[1] = FastSin(angle) * radius;
                point.f[2] = zero;
                point.f[2] =
                    random_float_between(l10_darter_min_wander_height_offset, l10_darter_max_wander_height_offset);
                FastVecAdd(&vars->goal, &point, &vars->home);
            } else if (distance < 0.1f) {
                m->state = DARTER_HOVERS;
                vars->hover_timer = scale_ticks(truncate_float_to_s32(random_float_between(30.0f, 90.0f)));
            }
            if (vars->lock.result == LOCK_NONE) {
                break;
            }
            if (!(3.0f < vec_distance_xy(&m->pos, &target->pos))) {
                break;
            }
            if (fast_dec_byte_timer(&m->command) == 0) {
                break;
            }
            if (m->group != MOBY_NO_GROUP) {
                set_moby_group_command_frames(m);
            }
            m->state = DARTER_AIMS;
            BLEND_TO(m, DARTER_ANIM_AIM, 0, 10);
            break;
        }
        /* Stands in the air for 30 to 90 ticks, then flies to another goal. Aims as in DARTER_FLIES. */
        case DARTER_HOVERS:
            m->anim_speed = 4.0f;
            if (vars->lock.result != LOCK_NONE && 3.0f < vec_distance_xy(&m->pos, &target->pos) &&
                fast_dec_byte_timer(&m->command) != 0) {
                if (m->group != MOBY_NO_GROUP) {
                    set_moby_group_command_frames(m);
                }
                m->state = DARTER_AIMS;
                BLEND_TO(m, DARTER_ANIM_AIM, 0, 10);
                break;
            }
            if (fast_dec_timer(&vars->hover_timer) == 0) {
                break;
            }
            {
                float radius = random_float_between(4.0f, 6.0f);
                float angle = random_angle_radians();
                point.f[0] = FastCos(angle) * radius;
                point.f[1] = FastSin(angle) * radius;
                point.f[2] = 0.0f;
                point.f[2] =
                    random_float_between(l10_darter_min_wander_height_offset, l10_darter_max_wander_height_offset);
                FastVecAdd(&vars->goal, &point, &vars->home);
                m->state = DARTER_FLIES;
            }
            break;
        /* Turns to the target for one round of the animation, then dives, 15 degrees to the left or the right. */
        case DARTER_AIMS:
            MobySpringTurn(m, fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), &vars->turn_velocity,
                           0.02f, 0.3f, g_frame_time * DEG(360));
            if ((m->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                break;
            }
            m->state = DARTER_DIVES;
            BLEND_TO(m, DARTER_ANIM_FLY, 0, 10);
            if (random_integer_below(255) & 1) {
                vars->side = DEG(15);
            } else {
                vars->side = -DEG(15);
            }
            break;
        /* Flies down at the target. Bites when it is near enough, or flies home when that is much higher or lower or
           the target is lost. */
        case DARTER_DIVES: {
            float ground;
            MobySpringTurn(m, FastAddRots(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), vars->side),
                           &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(360));
            ground = probe_ground_height(&m->pos, 0, 0.5f);
            qcopy(&point, &target->pos);
            if (point.f[2] < m->pos.z) {
                point.f[2] = point.f[2] - (m->pos.z - point.f[2]) * 4.0f;
            } else {
                point.f[2] = m->pos.z;
            }
            point.f[2] = point.f[2] + 0.5f;
            if (point.f[2] < ground) {
                point.f[2] = ground;
            }
            FastVecSub(&vars->velocity, &point, &m->pos);
            vec_scale_to_length(&vars->velocity, &vars->velocity, g_frame_time * 10.0f);
            vars->velocity.x = FastCos(m->rot.z) * vector_length_xy(&vars->velocity);
            vars->velocity.y = FastSin(m->rot.z) * vector_length_xy(&vars->velocity);
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, 0.0f, 0);
            step_angle_toward_target(&m->rot.y, 0, -fast_atan2(vector_length_xy(&vars->velocity), vars->velocity.z),
                                     g_frame_time * DEG(360));
            if (vec_distance_xy(&m->pos, &target->pos) < l10_darter_attack_distance) {
                if (absolute_float(m->pos.z - g_hero.motion.pos.f[2]) < 2.0f) {
                    Moby_PlaySound(0, 0, m);
                    m->state = DARTER_BITES;
                    clear_vector(&vars->velocity);
                    BLEND_TO(m, DARTER_ANIM_BITE, 4, 5);
                    break;
                }
            } else if (vars->lock.result != LOCK_NONE) {
                break;
            }
            BLEND_TO(m, DARTER_ANIM_FLY, 0, 20);
            m->state = DARTER_FLIES_HOME;
            break;
        }
        /* Bites at frame 20 and flies home after the animation. */
        case DARTER_BITES:
            MobySpringTurn(m, fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), &vars->turn_velocity,
                           0.02f, 0.3f, g_frame_time * DEG(360));
            step_angle_toward_target(&m->rot.y, 0,
                                     -fast_atan2(vec_distance_xy(&m->pos, &vars->lock.ground_point),
                                                 vars->lock.ground_point.f[2] - m->pos.z),
                                     g_frame_time * DEG(720));
            if (moby_anim_passes_frame(m, 20.0f)) {
                float one = 1.0f;
                u.bite.hit.flags = HIT_HURTS_HERO;
                u.bite.hit.has_push = 1;
                u.bite.hit.source = m;
                u.bite.hit.damage = one;
                u.bite.hit.push.f[0] = FastCos(m->rot.z);
                u.bite.hit.push.f[1] = FastSin(m->rot.z);
                u.bite.hit.strength = 1;
                u.bite.hit.push.f[2] = one;
                u.bite.hit.push.f[3] = HIT_PUSH_MARK;
                u.bite.hit.source_class = m->oclass;
                u.bite.hit.kind = HIT_KIND_WRENCH;
                moby_point_position(m, 0, &point);
                coll_sphere_mobys(&point, 0.4f, 0, m, &u.bite.hit);
                coll_line(&m->pos, &point, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, m, &u.bite.hit);
            }
            if (vars->lock.result != LOCK_NONE && (m->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                break;
            }
            BLEND_TO(m, DARTER_ANIM_FLY, 0, 20);
            m->state = DARTER_FLIES_HOME;
            break;
        /* Flies home, then flies about. */
        case DARTER_FLIES_HOME: {
            float zero = 0.0f;
            float rise;
            step_angle_toward_target(&m->rot.y, 0, zero, g_frame_time * DEG(720));
            MobySpringTurn(m, fast_atan2(vars->home.x - m->pos.x, vars->home.y - m->pos.y), &vars->turn_velocity, 0.02f,
                           0.3f, g_frame_time * DEG(360));
            vars->velocity.x = FastCos(m->rot.z) * (g_frame_time * 6.0f);
            vars->velocity.y = FastSin(m->rot.z) * (g_frame_time * 6.0f);
            vars->velocity.z = zero;
            rise = vars->home.z + FLYER_HEIGHT - m->pos.z;
            if (g_frame_time * 6.0f < rise) {
                rise = g_frame_time * 6.0f;
            } else if (rise < g_frame_time * -6.0f) {
                rise = g_frame_time * -6.0f;
            }
            vars->velocity.z = rise;
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, 0.0f, 0);
            if (vec_distance_xy(&m->pos, &vars->home) < 2.0f) {
                m->state = DARTER_FLIES;
            }
            break;
        }
        /* Flies round its home, and changes its height from time to time. Comes near when it has a target and the
           others leave it the time. */
        case DARTER_CIRCLES: {
            float distance = fast_vec_dist(&m->pos, &target->pos);
            float rise;
            MobySpringTurn(m, fast_atan2(vars->home.x - m->pos.x, vars->home.y - m->pos.y), &vars->turn_velocity, 0.02f,
                           0.3f, g_frame_time * DEG(45));
            vars->velocity.x = FastCos(m->rot.z) * (g_frame_time * 4.0f);
            vars->velocity.y = FastSin(m->rot.z) * (g_frame_time * 4.0f);
            vars->velocity.z = 0.0f;
            if (fast_dec_timer(&vars->below_timer)) {
                CHANGE_HEIGHT(vars, 0.0f);
            }
            rise = orxon_cuboids[vars->cuboid].pos.f[2] - m->pos.z - vars->below;
            if (g_frame_time + g_frame_time < rise) {
                rise = g_frame_time + g_frame_time;
            } else if (rise < g_frame_time * -2.0f) {
                rise = g_frame_time * -2.0f;
            }
            vars->velocity.z = rise;
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, 0.0f, 0);
            if (vars->lock.result == LOCK_NONE) {
                break;
            }
            if (fast_dec_byte_timer(&m->command) == 0) {
                break;
            }
            if (!(l10_darter_attack_distance < distance)) {
                break;
            }
            if (m->group != MOBY_NO_GROUP) {
                set_moby_group_command_frames(m);
            }
            m->state = DARTER_COMES_NEAR;
            BLEND_TO(m, DARTER_ANIM_FLY, 0, 10);
            break;
        }
        /* Flies to the target at the height of the middle of its cuboid. Attacks when it is near. */
        case DARTER_COMES_NEAR: {
            float distance = fast_vec_dist(&m->pos, &target->pos);
            float rise;
            if (m->group != MOBY_NO_GROUP) {
                set_moby_group_command_frames(m);
            }
            MobySpringTurn(m, fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), &vars->turn_velocity,
                           0.02f, 0.3f, g_frame_time * DEG(90));
            vars->velocity.x = FastCos(m->rot.z) * (g_frame_time * 4.0f);
            vars->velocity.y = FastSin(m->rot.z) * (g_frame_time * 4.0f);
            vars->velocity.z = 0.0f;
            rise = orxon_cuboids[vars->cuboid].pos.f[2] - m->pos.z;
            if (g_frame_time * 4.0f < rise) {
                rise = g_frame_time * 4.0f;
            } else if (rise < g_frame_time * -4.0f) {
                rise = g_frame_time * -4.0f;
            }
            vars->velocity.z = rise;
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, 0.0f, 0);
            if (distance < l10_darter_attack_distance &&
                absolute_float(orxon_cuboids[vars->cuboid].pos.f[2] - m->pos.z) < 1.0f) {
                Moby_PlaySound(0, 0, m);
                m->state = DARTER_ATTACKS;
                BLEND_TO(m, DARTER_ANIM_BITE, 0, 2);
                break;
            }
            if (vars->lock.result != LOCK_NONE) {
                break;
            }
            m->state = DARTER_CIRCLES;
            CHANGE_HEIGHT(vars, 0.0f);
            break;
        }
        /* Flies on and hurts what it touches with its joint 0. Goes back when it hurt the hero or the animation is
           over. */
        case DARTER_ATTACKS: {
            float rise;
            float zero;
            float one;
            if (m->group != MOBY_NO_GROUP) {
                set_moby_group_command_frames(m);
            }
            MobySpringTurn(m, fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), &vars->turn_velocity,
                           0.02f, 0.3f, g_frame_time * DEG(360));
            vars->velocity.x = FastCos(m->rot.z) * (g_frame_time * 6.0f);
            vars->velocity.y = FastSin(m->rot.z) * (g_frame_time * 6.0f);
            vars->velocity.z = 0.0f;
            rise = orxon_cuboids[vars->cuboid].pos.f[2] - m->pos.z;
            if (g_frame_time * 3.0f < rise) {
                rise = g_frame_time * 3.0f;
            } else if (rise < g_frame_time * -3.0f) {
                rise = g_frame_time * -3.0f;
            }
            vars->velocity.z = rise;
            zero = 0.0f;
            move_moby_with_collision_integer_radius(m, &vars->velocity, 0.5f, 512, zero, 0);
            one = 1.0f;
            /* BUG: the kind, strength and source class of this hit are not set. */
            u.attack.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
            u.attack.has_push = 1;
            u.attack.source = m;
            u.attack.damage = one;
            clear_vector(&u.attack.push);
            moby_point_position(m, 0, &point);
            coll_sphere_mobys(&point, 0.2f, 0, m, &u.attack);
            if (fast_vec_dist(&m->pos, &target->pos) < one || g_hero.state.control_mode == HERO_MODE_HURT ||
                (m->anim_flags & MOBY_ANIM_LOOPED)) {
                m->state = DARTER_GOES_BACK;
                BLEND_TO(m, DARTER_ANIM_FLY, 0, 2);
                break;
            }
            if (vars->lock.result != LOCK_NONE) {
                break;
            }
            m->state = DARTER_CIRCLES;
            CHANGE_HEIGHT(vars, zero);
            break;
        }
        /* Flies home. The next attack comes 120 ticks later at the earliest. */
        case DARTER_GOES_BACK: {
            float rise;
            MobySpringTurn(m, fast_atan2(vars->home.x - m->pos.x, vars->home.y - m->pos.y), &vars->turn_velocity, 0.02f,
                           0.3f, g_frame_time * DEG(60));
            vars->velocity.x = FastCos(m->rot.z) * (g_frame_time * 4.0f);
            vars->velocity.y = FastSin(m->rot.z) * (g_frame_time * 4.0f);
            vars->velocity.z = 0.0f;
            rise = orxon_cuboids[vars->cuboid].pos.f[2] - m->pos.z;
            if (g_frame_time * 3.0f < rise) {
                rise = g_frame_time * 3.0f;
            } else if (rise < g_frame_time * -3.0f) {
                rise = g_frame_time * -3.0f;
            }
            vars->velocity.z = rise;
            add_vectors(&point, &m->pos, &vars->velocity); /* the sum goes to m->pos */
            if (vec_distance_xy(&m->pos, &vars->home) < 2.0f) {
                m->state = DARTER_CIRCLES;
                m->command = scale_ticks(120);
                CHANGE_HEIGHT(vars, 0.0f);
            }
            break;
        }
        /* Thrown by the last hit. It explodes when it hits the ground. */
        case DARTER_DIES:
            if ((step_moby_motion(m, &vars->knock) & KNOCK_HIT_GROUND) == 0) {
                break;
            }
            SetDeathBits(m, 512, -1);
            spawn_small_gold_explosion(m, &m->pos, -1, 0.5f, 10.0f);
            DeleteMoby(m);
            return;
    }
    if (m->state != DARTER_STARTS && m->state != DARTER_DIES) {
        vars->wait.bob_phase = FastAddRots(
            vars->wait.bob_phase,
            360.0f / (float)truncate_float_to_s32(scale_frames(l10_darter_bob_period_seconds * 60.0f)) * DEG_TO_RAD);
        m->pos.z = m->pos.z + l10_darter_bob_amplitude * FastCos(vars->wait.bob_phase);
    }
}

/* Takes the hits on a darter, which dies of the first one that is not from another darter (1 health), and picks its
   target. */
void update_darter_hit_reactions_and_targeting(Moby *moby) {
    FlyerVars *vars = (FlyerVars *)moby->pvars;
    Vec4 way;
    Vec4 local;
    int hit_result;
    float yaw;
    HitMessage *hit;
    int lock;

    if (vars->info.taunter != 0) {
        vars->taunted_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->taunted_timer);
    if (moby->state != DARTER_DIES) {
        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        ComputeHitResponse(moby, hit, &vars->info.health, 5, &hit_result, 0, 0, HIT_AGAIN_STRONG_FIRE_MOVES);
        if (hit != 0 && ((Moby *)hit->source)->oclass != moby->oclass) {
            if (vars->info.health <= hit->damage) {
                vars->info.health = 0.0f;
                moby->flags &= ~MOBY_IS_TARGET;
                BLEND_TO(moby, DARTER_ANIM_DIE, 0, 10);
                moby->state = DARTER_DIES;
                vars->knock.gravity = g_frame_time_sq * 26.0f;
                vars->knock.unk_3D = 3;
                vars->knock.flags = 9;
                vars->knock.drag = 0.0005f;
                vars->knock.speed = g_frame_time * 7.0f;
                vars->knock.rise_speed = g_frame_time * 10.0f;
                Moby_PlaySound(2, 0, moby);
                if (hit->has_push & 1) {
                    yaw = fast_atan2(hit->push.f[0], hit->push.f[1]);
                } else {
                    yaw = fast_atan2(moby->pos.x - hit->place.f[0], moby->pos.y - hit->place.f[1]);
                }
                way.q = hit->push.q;
                split_hit_push(&way, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, DARTER_ANIM_DIE, 1, 0);
                vars->color_fade.color[0] = 120;
                StartColorFade(moby, &vars->color_fade);
                spawn_randomized_bolt_drop(moby, 1, 3, 0, -1);
            } else {
                vars->info.health = vars->info.health - hit->damage;
                vars->color_fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->color_fade);
            }
        }
        moby->hit_slot = MOBY_NO_HIT;
    }
    StepColorFade(moby, &vars->color_fade);
    if (vars->sort == FLYER_IN_CUBOID) {
        vars->sight_now = 42.0f;
    } else if (vars->taunted_timer != 0) {
        vars->sight_now = vars->sight + 6.0f;
    } else if (moby->state == DARTER_RESTS) {
        vars->sight_now = vars->sleep_sight;
    } else {
        vars->sight_now = vars->sight;
    }
    if (vars->sort == FLYER_IN_CUBOID) {
        lock = FindNearestTargetMoby(moby, &vars->lock, vars->sight_now);
        if (lock != LOCK_NONE) {
            LevelCuboid *cuboid = &orxon_cuboids[vars->cuboid];
            FastVecSub(&way, &g_hero.motion.pos, &cuboid->pos);
            way.f[3] = 0.0f;
            transform_vector_by_basis(&local, &way, cuboid->inverse);
            if (local.f[0] <= -1.0f || 1.0f <= local.f[0] || local.f[1] <= -1.0f || 1.0f <= local.f[1] ||
                local.f[2] <= -1.0f || 1.0f <= local.f[2]) {
                vars->lock.result = LOCK_NONE;
            }
        }
    } else if (moby->state == DARTER_RESTS && vars->sleep_area_path >= 0) {
        lock = FindNearestEligibleMoby(vars->sight_now, moby, &vars->lock, 0, 0,
                                       orxon_paths[vars->sleep_area_path]->points,
                                       orxon_paths[vars->sleep_area_path]->count);
    } else if (moby->state != DARTER_RESTS && vars->area_path >= 0) {
        lock = FindNearestEligibleMoby(vars->sight_now, moby, &vars->lock, 0, 0, orxon_paths[vars->area_path]->points,
                                       orxon_paths[vars->area_path]->count);
    } else {
        lock = FindNearestTargetMoby(moby, &vars->lock, vars->sight_now);
    }
    if (lock != LOCK_NONE) {
        if (vars->sight_now < vec_distance_xy(&vars->home, &vars->lock)) {
            vars->lock.result = LOCK_NONE;
        } else if (moby->visible == 0) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}
extern int orxon_group_command_ticks SDATA(orxon_group_command_ticks);

/* Keeps the group of a darter back: none of them may attack in the next 5 frames. */
void set_moby_group_command_frames(Moby *moby) {
    short *entry;
    if (moby->group != MOBY_NO_GROUP) {
        entry = orxon_moby_groups[moby->group];
        if (entry != 0) {
            do {
                int place = GROUP_MOBY(*(unsigned short *)entry);
                orxon_mobys[place].command = scale_ticks(orxon_group_command_ticks);
            } while (*entry++ >= 0);
        }
    }
}
