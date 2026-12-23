/* The taxi platforms, scenes, projectiles, water and enemies of Umbris (level 7), with the attacks and the bridges of
   the fight against the Snagglebeast, whose own code is in snagglebeast.c. docs/game/umbris.md describes them.
   Starts at 0x002CE470 (was vendor_002CE470.c).
   KEPT marks a form that looks odd but stays, because the plain one compiles to other code than the retail game.

   In this file, in order:
     Taxi platforms: taxi_platform_update
     Scenes: umbris_scene_progression_update
     Small helpers: InitEnvMappedMoby
     Mine group: mine_group_update
     Shots of the machine-gun turret: spawn_machinegun_turret_projectile
     Bombs of the Bombomatic: spawn_bombomatic_projectile
     Water: WaterPlateUpdate
     Sliding doors: sliding_door_wing_update
     Ocean: ocean_umbris_update
     Bombomatic: bombomatic_update
     Shock wave: spawn_shock_wave
     Glow balls of the Snagglebeast: spawn_glow_ball
     Sharkigator: start_sharkigator_death_knockback
     Bridges over the pits: bridge_plate_update
     Falling boards: falling_board_update
     Attacks of the Snagglebeast: configure_timed_point_light */
#include "common.h"
#include "structs/hit_message.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/executable.h"
#include "data/level_07.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/system/memcard.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "game/audio/music.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "game/system/space.h"
#include "overlays/shared/ripple_patches.h"
#include "asm_functions/level_07.h"
#include "overlays/shared/projectile_expiry_particles.h"
#include "overlays/l07_umbris/menu_cache_entry.h"
#include "overlays/l07_umbris/moby_group_first.h"
#include "overlays/shared/pivot_reorientation.h"
#include "core/libc/printf_rand.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/textured_grid.h"
#include "enums/ground_type.h"
#include "structs/moby_anim.h"
#include "pvars/snagglebeast.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "pvars/umbris.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/point_light.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "structs/water_look.h"
extern Hero g_hero;
extern u8 gSpecialItems[];
extern char voice_pool[];
extern float g_frame_time MACRO_ADDR;

extern int truncate_float_to_s32(float);

/* ---- Taxi platforms ---- */

/* Moby.state of a taxi platform: only 0 means something, that it was not set up. */
#define TAXI_NOT_SET_UP 0
#define TAXI_SET_UP 1

/* Moby.command of a taxi platform: what it does now */
enum TaxiPlatformCommand {
    TAXI_SHRINKS = 0, /* then it is back at the start of its path, in full size */
    TAXI_WAITS = 1, /* at the start, for the hero */
    TAXI_TRAVELS = 2,
    TAXI_WAITS_TO_SHRINK = 3 /* until the hero has left; only mission_gated_taxi_platform_update has it */
};

#define TAXI_SOUND 0 /* of its class, while it travels */
#define MISSION_WAS_DONE 255 /* in umbris_mission_state_at_load */
#define WEIGHT_OF_PLATFORM 4 /* one more than ComputeHitResponse knows, but no hit gets there for these mobys */

/* A taxi platform (MOBY_CLASS_TAXI_PLATFORM_38, MOBY_CLASS_TAXI_PLATFORM_1474). Umbris has one of each. */
typedef struct TaxiPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s8 first_command; /* 0xA0 TAXI_WAITS in both; with TAXI_SHRINKS it starts at the end of its path */
    u8 pad_A1[3];
    f32 progress; /* 0xA4 0 to 1 along the path */
    f32 speed; /* 0xA8 of progress, per frame */
    f32 max_speed; /* 0xAC */
    f32 duration; /* 0xB0 of a trip, in seconds */
    s32 path; /* 0xB4 in umbris_paths, -1 none */
    s16 hero_was_away; /* 0xB8 1: it starts when they come back */
    s16 wait_timer; /* 0xBA */
    f32 rise; /* 0xBC how far it went up in this frame */
    u8 pad_C0[4];
    s32 voice; /* 0xC4 -1 none */
    s32 hero_moves; /* 0xC8 0: they have to stand still on the way; both have 1 */
} TaxiPlatformVars;

/* Takes the hero along a path. When it is there it shrinks, and is at the start again; they have to step off and come
   back before it starts another trip. It stops while it goes down on them. */
void taxi_platform_update(Moby *moby) {
    TaxiPlatformVars *vars = (TaxiPlatformVars *)moby->pvars;
    LevelPath *path;
    Vec4A old_pos, step, offset;
    if (vars->path == -1) {
        return;
    }
    path = (LevelPath *)umbris_paths[vars->path];
    qcopy(&old_pos, &moby->pos);
    FastDecTimer(&vars->wait_timer);
    if (moby->state == TAXI_NOT_SET_UP) {
        float progress;
        Vec4A *points;
        vars->info.weight = WEIGHT_OF_PLATFORM;
        vars->info.flags = MOBY_INFO_LEDGE | 4;
        *(s32 *)&vars->info.health = 0; /* KEPT: as a float it is stored in another place */
        vars->info.max_health = 0;
        progress = 0.0f;
        if ((moby->command = vars->first_command) == TAXI_SHRINKS) {
            progress = 1.0f;
        }
        vars->progress = progress;
        points = path->points;
        /* KEPT: points + (path->count - 1) changes the code */
        qcopy(&moby->pos, truncate_float_to_s32(progress) ? (char *)points + (path->count - 1) * 16 : (char *)points);
        vars->wait_timer = 0;
        vars->speed = 0;
        vars->rise = 0;
        moby->state = TAXI_SET_UP;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        vars->voice = -1;
    }
    switch (moby->command) {
        case TAXI_SHRINKS: {
            struct MobyClass *pclass = moby->pclass;
            float scale = moby->scale - pclass->scale / 60.0f;
            moby->scale = scale;
            if (scale < 0.0f) {
                moby->scale = pclass->scale;
                qcopy(&moby->pos, path->points);
                moby->command = TAXI_WAITS;
                vars->progress = 0.0f;
            }
            break;
        }
        case TAXI_WAITS:
            if (vars->hero_was_away != 0) {
                if (is_hero_on_moby(moby)) {
                    if (vars->hero_moves == 0) {
                        if (is_hero_on_moby(moby)) {
                            HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
                        }
                    }
                    moby->command = TAXI_TRAVELS;
                    vars->max_speed = 1.0f / scale_frames(vars->duration * 60.0f);
                    vars->hero_was_away = 0;
                }
            }
            break;
        case TAXI_TRAVELS:
            if (vars->wait_timer != 0 || (vars->rise < 0.0f && vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 2.0f &&
                                          absolute_float(g_hero.motion.pos.f[2] - moby->pos.z) < 4.0f &&
                                          moby->pos.z - g_hero.motion.pos.f[2] > 1.0f)) {
                int voice;
                if (vars->wait_timer == 0) {
                    vars->wait_timer = scale_ticks(30);
                }
                voice = vars->voice;
                vars->speed = 0;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
            } else {
                int point;
                float part, whole;
                Vec4A *from;
                if (!voice_is_playing(moby, vars->voice)) {
                    vars->voice = Moby_PlaySound(TAXI_SOUND, VOICE_LOOPS, moby);
                }
                /* it needs a second to get to its full speed */
                vars->speed += vars->max_speed * g_frame_time;
                if (absolute_float(vars->speed) > absolute_float(vars->max_speed)) {
                    vars->speed = vars->max_speed;
                }
                vars->progress = vars->progress + vars->speed;
                if (0.5f < absolute_float(vars->progress - 0.5f)) {
                    int voice;
                    if (vars->hero_moves == 0 && is_hero_on_moby(moby)) {
                        set_hero_idle_state_for_vehicle_mode();
                    }
                    if (0.0f < vars->max_speed) {
                        moby->command = TAXI_SHRINKS;
                        vars->progress = 1.0f;
                    } else { /* not used: max_speed is never below 0 */
                        moby->command = TAXI_WAITS;
                        vars->progress = 0.0f;
                    }
                    vars->speed = 0;
                    vars->wait_timer = scale_ticks(15);
                    voice = vars->voice;
                    if (voice != -1) {
                        VoicePoolRow *row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != VOICE_FREE) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->voice = -1;
                }
                part = IntToFloat(path->count - 1);
                point = truncate_float_to_s32(part * vars->progress);
                part = IntToFloat(path->count - 1);
                whole = IntToFloat(point);
                part *= vars->progress;
                part -= whole;
                if (point == path->count - 1) {
                    qcopy(&moby->pos, &path->points[point]);
                } else {
                    from = &path->points[point];
                    FastVecSub(&offset, &path->points[point + 1], from);
                    FastVecScale(&offset, &offset, part);
                    FastVecAdd(&moby->pos, &offset, from);
                }
                vars->rise = moby->pos.z - old_pos.z;
            }
            break;
    }
    FastVecSub(&step, &moby->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &step, &moby->rot, &moby->rot);
    if (!is_hero_on_moby(moby)) {
        if (2.0f < vec_distance_xy(&moby->pos, &g_hero.motion.pos)) {
            if (vars->wait_timer == 0) {
                vars->hero_was_away = 1;
            }
        }
    }
}

/* By mission: a copy of saved_mission_state for this level, made when the level is loaded. A mission that is done now
   counts here only on the next visit. */
extern unsigned char umbris_mission_state_at_load[] MACRO_ADDR;

/* As taxi_platform_update, for a platform that is only there when its mission was done before the level was loaded. At
   the end of its path it shrinks only when the hero has left it. */
void mission_gated_taxi_platform_update(Moby *moby) {
    TaxiPlatformVars *vars = (TaxiPlatformVars *)moby->pvars;
    LevelPath *path;
    Vec4A old_pos, step, offset;
    if (umbris_mission_state_at_load[moby->mission] != MISSION_WAS_DONE) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    if (vars->path == -1) {
        return;
    }
    path = (LevelPath *)umbris_paths[vars->path];
    qcopy(&old_pos, &moby->pos);
    FastDecTimer(&vars->wait_timer);
    if (moby->state == TAXI_NOT_SET_UP) {
        float progress;
        Vec4A *points;
        vars->info.weight = WEIGHT_OF_PLATFORM;
        vars->info.flags = MOBY_INFO_LEDGE | 4;
        *(s32 *)&vars->info.health = 0; /* KEPT: as a float it is stored in another place */
        vars->info.max_health = 0;
        progress = 0.0f;
        if ((moby->command = vars->first_command) == TAXI_SHRINKS) {
            progress = 1.0f;
        }
        vars->progress = progress;
        points = path->points;
        /* KEPT: points + (path->count - 1) changes the code */
        qcopy(&moby->pos, truncate_float_to_s32(progress) ? (char *)points + (path->count - 1) * 16 : (char *)points);
        vars->wait_timer = 0;
        vars->speed = 0;
        vars->rise = 0;
        moby->state = TAXI_SET_UP;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        vars->voice = -1;
        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        moby->collision = moby->pclass->collision;
    }
    switch (moby->command) {
        case TAXI_SHRINKS: {
            struct MobyClass *pclass = moby->pclass;
            float scale = moby->scale - pclass->scale / 60.0f;
            moby->scale = scale;
            if (scale < 0.0f) {
                moby->scale = pclass->scale;
                qcopy(&moby->pos, path->points);
                moby->command = TAXI_WAITS;
                vars->progress = 0.0f;
            }
            break;
        }
        case TAXI_WAITS:
            if (vars->hero_was_away != 0) {
                if (is_hero_on_moby(moby)) {
                    if (vars->hero_moves == 0) {
                        if (is_hero_on_moby(moby)) {
                            HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
                        }
                    }
                    moby->command = TAXI_TRAVELS;
                    vars->max_speed = 1.0f / scale_frames(vars->duration * 60.0f);
                    vars->hero_was_away = 0;
                }
            }
            break;
        case TAXI_TRAVELS:
            if (vars->wait_timer != 0 || (vars->rise < 0.0f && vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 2.0f &&
                                          absolute_float(g_hero.motion.pos.f[2] - moby->pos.z) < 4.0f &&
                                          moby->pos.z - g_hero.motion.pos.f[2] > 1.0f)) {
                int voice;
                if (vars->wait_timer == 0) {
                    vars->wait_timer = scale_ticks(30);
                }
                voice = vars->voice;
                vars->speed = 0;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
            } else {
                int point;
                float part, whole;
                Vec4A *from;
                if (!voice_is_playing(moby, vars->voice)) {
                    vars->voice = Moby_PlaySound(TAXI_SOUND, VOICE_LOOPS, moby);
                }
                /* it needs a second to get to its full speed */
                vars->speed += vars->max_speed * g_frame_time;
                if (absolute_float(vars->speed) > absolute_float(vars->max_speed)) {
                    vars->speed = vars->max_speed;
                }
                vars->progress = vars->progress + vars->speed;
                if (0.5f < absolute_float(vars->progress - 0.5f)) {
                    int voice;
                    if (vars->hero_moves == 0 && is_hero_on_moby(moby)) {
                        set_hero_idle_state_for_vehicle_mode();
                    }
                    if (0.0f < vars->max_speed) {
                        moby->command = TAXI_WAITS_TO_SHRINK;
                        vars->progress = 1.0f;
                    } else { /* not used: max_speed is never below 0 */
                        moby->command = TAXI_WAITS;
                        vars->progress = 0.0f;
                    }
                    vars->speed = 0;
                    vars->wait_timer = scale_ticks(15);
                    voice = vars->voice;
                    if (voice != -1) {
                        VoicePoolRow *row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != VOICE_FREE) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->voice = -1;
                }
                part = IntToFloat(path->count - 1);
                point = truncate_float_to_s32(part * vars->progress);
                part = IntToFloat(path->count - 1);
                whole = IntToFloat(point);
                part *= vars->progress;
                part -= whole;
                if (point == path->count - 1) {
                    qcopy(&moby->pos, &path->points[point]);
                } else {
                    from = &path->points[point];
                    FastVecSub(&offset, &path->points[point + 1], from);
                    FastVecScale(&offset, &offset, part);
                    FastVecAdd(&moby->pos, &offset, from);
                }
                vars->rise = moby->pos.z - old_pos.z;
            }
            break;
        case TAXI_WAITS_TO_SHRINK:
            if (!is_hero_on_moby(moby)) {
                moby->command = TAXI_SHRINKS;
            }
            break;
    }
    FastVecSub(&step, &moby->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &step, &moby->rot, &moby->rot);
    if (!is_hero_on_moby(moby)) {
        if (2.0f < vec_distance_xy(&moby->pos, &g_hero.motion.pos)) {
            if (vars->wait_timer == 0) {
                vars->hero_was_away = 1;
            }
        }
    }
}
/* ---- Scenes ---- */

/* Moby.state of umbris_scene_progression_update: how far the story of the level is. */
enum UmbrisSceneState {
    SCENES_START = 0,
    SCENES_ARRIVAL = 1,
    SCENES_ARRIVAL_PLAYS = 2,
    SCENES_ARRIVAL_OVER = 3,
    SCENES_WAIT_FOR_ARENA = 4, /* until the hero is at the arena; no wait when the boss scene was seen */
    SCENES_BOSS_PLAYS = 5,
    SCENES_SECOND_BOSS_PLAYS = 6,
    SCENES_FIGHT_STARTS = 7,
    SCENES_FIGHT = 8, /* until the boss is gone and the hero is in the arena */
    SCENES_INFOBOT_PLAYS = 9,
    SCENES_BEFORE_LAST = 10,
    SCENES_LAST_PLAYS = 11, /* then the ship leaves for Batalia */
    SCENES_OVER = 12,
    SCENES_REMOVE = 13
};

/* Cutscenes of the level, for start_scene */
enum UmbrisScene {
    SCENE_ARRIVAL = 0,
    SCENE_BOSS = 1,
    SCENE_SECOND_BOSS = 2, /* right after the first */
    SCENE_INFOBOT = 3,
    SCENE_LAST = 4
};
#define MOVIE_BATALIA 8 /* what the infobot shows; after it Batalia is unlocked */

/* Entries of gSpecialItems: 1 when that scene was seen */
#define SEEN_ARRIVAL_SCENE 0x28
#define SEEN_BOSS_SCENE 0x29
#define SEEN_INFOBOT_SCENE 0x2A

#define BOSS_MUSIC 2

/* The moby that starts the scenes; there is one, of class 436. Mobys and cuboids are numbers in umbris_mobys and
   umbris_cuboids, -1 none. */
typedef struct UmbrisSceneVars {
    s32 boss_scene_cuboid; /* 0x00 */
    s32 infobot_scene_cuboid; /* 0x04 */
    s32 early_moby; /* 0x08 only there before the boss scene */
    s32 boss; /* 0x0C the Snagglebeast */
    s32 infobot; /* 0x10 the reward of the fight */
    s32 fight_moby; /* 0x14 the hatch above the arena; hidden during the boss scenes, as the boss */
    s32 fight_start_cuboid; /* 0x18 where the hero stands after the boss scenes */
    s32 infobot_start_cuboid; /* 0x1C and before and after the infobot scenes */
} UmbrisSceneVars;

extern unsigned char special_item_blarg_trespasser_used[];
/* KEPT: gSpecialItems[SEEN_BOSS_SCENE] through another symbol, for the same code */
#define SEEN_BOSS_SCENE_AT_START special_item_blarg_trespasser_used[4]

extern Moby *umbris_mobys MACRO_ADDR;
extern int umbris_game_mode MACRO_ADDR;
extern LevelCuboid *umbris_cuboids MACRO_ADDR;

/* Plays the scenes of the level: on arrival, before the fight with the Snagglebeast, and after it, when the hero gets
   the infobot. Then it saves the game and starts the flight to Batalia. */
void umbris_scene_progression_update(Moby *moby) {
    UmbrisSceneVars *vars = (UmbrisSceneVars *)moby->pvars;
    Vec4A offset;

    switch (moby->state) {
        case SCENES_START:
            if (SEEN_BOSS_SCENE_AT_START != 0 && vars->early_moby != -1) {
                DeleteMoby(&umbris_mobys[vars->early_moby]);
            }
            if (umbris_game_mode == GAME_MODE_PLAY)
                moby->state = SCENES_ARRIVAL;
            break;
        case SCENES_ARRIVAL:
            if (gSpecialItems[SEEN_ARRIVAL_SCENE] == 0) {
                gSpecialItems[SEEN_ARRIVAL_SCENE] = 1;
                moby->state = SCENES_ARRIVAL_PLAYS;
                start_scene(SCENE_ARRIVAL);
            } else {
                moby->state = SCENES_ARRIVAL_OVER;
            }
            break;
        case SCENES_ARRIVAL_PLAYS:
            if (umbris_game_mode != GAME_MODE_CUTSCENE)
                moby->state = SCENES_ARRIVAL_OVER;
            break;
        case SCENES_ARRIVAL_OVER:
            moby->state = SCENES_WAIT_FOR_ARENA;
            break;
        case SCENES_WAIT_FOR_ARENA:
            if (gSpecialItems[SEEN_BOSS_SCENE] == 0) {
                if (vars->boss_scene_cuboid != -1) {
                    if (is_point_in_cuboid(&g_hero.motion.pos, vars->boss_scene_cuboid) != 0) {
                        gSpecialItems[SEEN_BOSS_SCENE] = 1;
                        if (vars->boss != -1) {
                            Moby *boss = &umbris_mobys[vars->boss];
                            boss->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                        }
                        if (vars->fight_moby != -1) {
                            Moby *other = &umbris_mobys[vars->fight_moby];
                            other->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                        }
                        moby->state = SCENES_BOSS_PLAYS;
                        start_scene(SCENE_BOSS);
                    }
                } else {
                    moby->state = SCENES_FIGHT;
                }
            } else {
                moby->state = SCENES_FIGHT_STARTS;
            }
            if (moby->state != SCENES_WAIT_FOR_ARENA && vars->early_moby != -1) {
                DeleteMoby(&umbris_mobys[vars->early_moby]);
            }
            break;
        case SCENES_BOSS_PLAYS:
            if (umbris_game_mode == GAME_MODE_CUTSCENE)
                break;
            if (vars->boss != -1) {
                Moby *boss = &umbris_mobys[vars->boss];
                boss->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            moby->state = SCENES_SECOND_BOSS_PLAYS;
            start_scene(SCENE_SECOND_BOSS);
            break;
        case SCENES_SECOND_BOSS_PLAYS:
            if (umbris_game_mode == GAME_MODE_CUTSCENE)
                break;
            if (vars->fight_start_cuboid != -1) {
                place_hero(&umbris_cuboids[vars->fight_start_cuboid].pos, &umbris_cuboids[vars->fight_start_cuboid].rot,
                           HERO_STATE_IDLE, 1);
            }
            moby->state = SCENES_FIGHT_STARTS;
            break;
        case SCENES_FIGHT_STARTS:
            if (vars->boss != -1) {
                Moby *boss = &umbris_mobys[vars->boss];
                boss->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            if (vars->fight_moby != -1) {
                Moby *other = &umbris_mobys[vars->fight_moby];
                other->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            /* BUG: comes here on every visit after the boss scene, from anywhere in the level. So it asks for the music
               of the boss far from the arena, and even when the boss was beaten long ago. */
            request_music_track(BOSS_MUSIC, 4);
            moby->state = SCENES_FIGHT;
            break;
        case SCENES_FIGHT:
            if (gSpecialItems[SEEN_INFOBOT_SCENE] == 0) {
                Moby *boss;
                if (vars->boss == -1 || (boss = &umbris_mobys[vars->boss]) == 0 || boss->state == MOBY_FREE ||
                    boss->state == MOBY_DELETED) {
                    if (vars->infobot_scene_cuboid != -1) {
                        if (is_point_in_cuboid(&g_hero.motion.pos, vars->infobot_scene_cuboid) != 0) {
                            place_hero(&umbris_cuboids[vars->infobot_start_cuboid].pos,
                                       &umbris_cuboids[vars->infobot_start_cuboid].rot, HERO_STATE_STAND_STILL, 1);
                            gSpecialItems[SEEN_INFOBOT_SCENE] = 1;
                            moby->state = SCENES_INFOBOT_PLAYS;
                            start_scene(SCENE_INFOBOT);
                        }
                    } else {
                        moby->state = SCENES_REMOVE;
                    }
                }
            } else {
                moby->state = SCENES_OVER;
            }
            if (moby->state != SCENES_FIGHT && vars->infobot != -1) {
                Moby *infobot = &umbris_mobys[vars->infobot];
                infobot->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            break;
        case SCENES_INFOBOT_PLAYS:
            if (umbris_game_mode == GAME_MODE_CUTSCENE)
                break;
            moby->state = SCENES_BEFORE_LAST;
            PlayMovieEntryIfIdle(MOVIE_BATALIA);
            break;
        case SCENES_BEFORE_LAST:
            if (umbris_game_mode == GAME_MODE_CUTSCENE)
                break;
            moby->state = SCENES_LAST_PLAYS;
            start_scene(SCENE_LAST);
            /* fall through */
        case SCENES_LAST_PLAYS:
            if (umbris_game_mode == GAME_MODE_CUTSCENE)
                break;
            if (vars->infobot_start_cuboid != -1) {
                place_hero(&umbris_cuboids[vars->infobot_start_cuboid].pos,
                           &umbris_cuboids[vars->infobot_start_cuboid].rot, HERO_STATE_IDLE, 1);
            }
            if (vars->infobot != -1) {
                Moby *infobot = &umbris_mobys[vars->infobot];
                FastVecSub(&offset, &g_hero.motion.pos, &infobot->pos);
                clamp_vec_length(&offset, &offset, 0.9f);
                FastVecAdd(&infobot->pos, &g_hero.motion.pos, &offset);
                DeleteMoby(infobot);
            }
            uncover_map_rectangle(135, 12, 86, 60);
            unlock_planet(LEVEL_BATALIA);
            memcard_Save(0, LEVEL_BATALIA);
            request_space_load(LEVEL_BATALIA);
            moby->state = SCENES_OVER;
            break;
        case SCENES_OVER:
            if (vars->infobot != -1) {
                Moby *infobot = &umbris_mobys[vars->infobot];
                if (infobot != 0 && infobot->state != MOBY_FREE && infobot->state != MOBY_DELETED) {
                    DeleteMoby(infobot);
                }
            }
            moby->state = SCENES_REMOVE;
            break;
        case SCENES_REMOVE:
            DeleteMoby(moby);
            break;
    }
}

/* ---- Small helpers ---- */

/* The type is for a function that returns nothing: with the int of AddDrawCallback the compiler makes other code. */
#define add_draw_callback_void ((void (*)(void *, void *))AddDrawCallback)

/* A ship that stands in the level as scenery (MOBY_CLASS_PURPLE_SHIP_529): drawn shiny, with the environment map that
   render_environment_mapped_object uses for MOBY_CLASS_HERO_SHIP_PURPLE. */
void InitEnvMappedMoby(Moby *moby) {
    moby->update_dist = 8;
    moby->oclass = MOBY_CLASS_HERO_SHIP_PURPLE;
    add_draw_callback_void((void *)render_environment_mapped_object, moby);
}

/* Puts a moby back as its class starts it, with full health. The mines of a group come back with it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030af40. */
void reset_moby_from_class_defaults(Moby *moby) {
    MobyClass *pclass;
    MobyTargetInfo *info;

    moby->state = 0;
    pclass = moby->pclass;
    moby->command = 0;
    moby->flags = pclass->flags;
    moby->scale = pclass->scale;
    moby->update_dist = 255;
    moby->draw_dist = 255;
    moby->visible = 1;
    moby_set_coll_cell_range(moby, 0x80807F7F); /* in no cell of the grid of mobys */
    moby->occlusion = 0x7F80;
    moby->lod_dist = 255;
    moby->hit_slot = MOBY_NO_HIT;
    moby->bounds_frame = 255;
    moby->collision = moby->pclass->collision;
    copy_hero_light(moby);
    moby_build_matrix(moby);
    info = get_moby_target_info_lvl(moby);
    if (info != 0)
        info->health = info->max_health;
}

/* ---- Mine group ---- */

extern char mine_group_not_found_message[];
extern char mine_group_too_few_mines_message[];
extern char mine_group_extra_mines_message[];

enum MineGroupState { MINE_GROUP_STARTS = 0, MINE_GROUP_RUNS = 1 };

/* Leads a group of diving mines along a closed path: it moves the goals, and the mines follow. A dead mine comes back
   where the group is nearest to the path. When the group itself is destroyed all its mines explode, but none of the
   four groups of this level can be hit, and their mines never come back (linger_time is -1). */
void mine_group_update(Moby *moby) {
    MineGroupVars *vars;
    LevelPath *path;
    MobyTargetInfo *info;
    int result;
    Moby *mine;
    int i;
    int point;
    float ahead;
    float distance;
    Vec4A place;
    HitMessage *hit;
    int response;

    if (!moby)
        return;
    vars = (MineGroupVars *)moby->pvars;
    if (!vars)
        return;
    info = &vars->info;
    if (vars->can_be_hit) {
        hit = MobyGetHitMessage(moby, HIT_HURTS_MINES_AND_TURRETS, 0);
        response = ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
        switch ((unsigned)response) {
            case HIT_NOTHING:
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
            case HIT_IGNORED:
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                info->health = 0.0f;
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            float damage = hit->damage;
            if (info->health <= damage) {
                info->health = 0.0f;
                set_moby_list_state(vars->mines, DIVING_MINE_EXPLODES);
                clear_vector(&place);
                spawn_explosion(moby, &place, (void *)0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1,
                                -1, 0);
                DeleteMoby(moby);
                return;
            }
            info->health -= damage;
            vars->color_fade.color[0] = 250;
            vars->info.hurt_timer = scale_ticks(60);
            StartColorFade(moby, &vars->color_fade);
        }
        moby->hit_slot = MOBY_NO_HIT;
    }
    StepColorFade(moby, &vars->color_fade);
    if (vars->path == -1)
        return;
    path = (LevelPath *)umbris_paths[vars->path];
    switch (moby->state) {
        case MINE_GROUP_STARTS: {
            int j;
            int placed;
            DivingMineVars *mine_vars;
            mine = 0;
            ahead = 0;
            qcopy(&place, &path->points[0]);
            for (j = 0; j < path->count; j++) {
                path->points[j].w = fast_vec_dist(&path->points[j], &path->points[(j + 1) % path->count]);
            }
            if (get_first_moby_in_group(&mine, vars->mines, 1, 0)) {
                STUB_printf(mine_group_not_found_message, vars->mines);
                return;
            }
            point = vars->start_point = select_point_index_by_distance(&moby->pos, path, 0.0f);
            placed = 0;
            /* BUG: the first mine starts at the first point of the path, the others on from start_point. */
            if (0 < vars->mine_count)
                do {
                    mine_vars = (DivingMineVars *)mine->pvars;
                    mine_vars->mine_group = moby;
                    qcopy(&mine->pos, &place);
                    qcopy(&mine_vars->goal, &place);
                    qcopy(&mine_vars->home, &place);
                    mine_vars->path_point = point;
                    mine_vars->next_path_point = point + 1;
                    if (get_next_moby_in_group(&mine, (void *)mine, 1, 0)) {
                        int count = vars->mine_count;
                        if (placed < count - 1) {
                            STUB_printf(mine_group_too_few_mines_message, placed + 1, vars->mines, count);
                        } else if (placed == count - 1) {
                            /* BUG: the text says that there are extra mines, but here the number is right. */
                            STUB_printf(mine_group_extra_mines_message, vars->mines, count);
                        }
                        vars->mine_count = placed + 1;
                        break;
                    }
                    sample_path(path, &place, &point, &ahead, 1, vars->spacing);
                    placed++;
                } while (placed < vars->mine_count);
            if (!vars->can_be_hit) {
                moby->collision = 0;
                moby->flags &= ~MOBY_IS_TARGET;
            }
            if (!vars->is_visible)
                moby->flags |= MOBY_HIDDEN;
            moby->state = MINE_GROUP_RUNS;
            break;
        }
        case MINE_GROUP_RUNS: {
            Moby *mine = 0;
            DivingMineVars *mine_vars;
            get_first_moby_in_group(&mine, vars->mines, 1, 0);
            for (i = 0; i < vars->mine_count; i++) {
                mine_vars = (DivingMineVars *)mine->pvars;
                {
                    float from_point = fast_vec_dist(&mine_vars->goal, &path->points[mine_vars->path_point]);
                    float step = vars->speed * g_frame_time;
                    distance = from_point;
                    sample_path(path, &mine_vars->goal, &mine_vars->path_point, &distance, 1, step);
                }
                mine_vars->next_path_point = mine_vars->path_point + 1;
                if (mine == 0 || mine->state == MOBY_FREE || mine->state == MOBY_DELETED) {
                    if (vars->linger_time != -1) { /* mark_mine_for_removal put it into life_timer */
                        FastVecSub(&mine_vars->velocity, &mine_vars->goal, &mine->pos);
                        qcopy(&mine->pos, &mine_vars->goal);
                        if (fast_dec_timer(&mine_vars->life_timer) && mine_vars->path_point == vars->start_point)
                            reset_moby_from_class_defaults(mine);
                    }
                }
                get_next_moby_in_group(&mine, (void *)mine, 1, 0);
            }
            break;
        }
    }
    add_ground_shadow(moby, 1.5f);
}

/* ---- Shots of the machine-gun turret ---- */

#define TURRET_SHOT_CLASS 880

typedef struct TurretShotVars {
    HitInfo hit; /* 0x00 what it does to whom it hits */
    Vec4 velocity; /* 0x30 per frame */
    Vec4 origin; /* 0x40 */
    Moby *turret; /* 0x50 it goes through this moby */
    s32 shot_kind; /* 0x54 as in the turret, TURRET_SHOT_PASSES_LEVEL or another */
} TurretShotVars;

#define TURRET_SHOT_PASSES_LEVEL 0 /* it goes through the level and only hits mobys */
/* Fires a shot from a place, with a velocity per frame. */
void *spawn_machinegun_turret_projectile(void *pos, float *velocity, void *turret, int shot_kind) {
    Moby *shot = CreateMoby(TURRET_SHOT_CLASS);
    if (shot) {
        TurretShotVars *vars;
        Vec4A push;
        shot->update_dist = 255;
        shot->draw_dist = 127;
        shot->visible = 1;
        *(int *)&shot->rot.x = 0;
        vars = (TurretShotVars *)shot->pvars;
        shot->rot.y = -fast_atan2(vector_length_xy(velocity), velocity[2]);
        shot->rot.z = fast_atan2(velocity[0], velocity[1]);
        qcopy(&shot->pos, pos);
        qcopy(&vars->origin, pos);
        qcopy(&vars->velocity, velocity);
        qcopy(&push, &vars->velocity);
        push.z = 0.0f;
        vec_set_length_xy(&push, &push, 1.0f);
        push.z = 1.0f;
        make_hit_descriptor(&vars->hit, shot, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, &push);
        vars->hit.kind = HIT_KIND_SHOT;
        vars->hit.strength = 1;
        MobyBlendAnimation(shot, 1, 0, scale_ticks(5));
        shot->flags = MOBY_BLENDS_ADD | MOBY_SEE_THROUGH;
        vars->turret = turret;
        vars->shot_kind = shot_kind;
        shot->alpha = 16;
        moby_build_matrix(shot);
    }
    return shot;
}

#define TURRET_SHOT_RANGE 30.0f

extern Vec4 umbris_coll_hit_point;
extern char umbris_coll_hit_normal[];

/* Flies straight on until it hits something, with sparks that fly off, or until the end of its range. One that nobody
   sees goes through everything while the hero is 30 or more away.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030b6a8. */
void machinegun_turret_projectile_update(Moby *moby) {
    TurretShotVars *vars = (TurretShotVars *)moby->pvars;
    Vec4 old_pos;
    Vec4 way;
    Vec4 random;
    int mask;
    int i;
    int j;

    qcopy(&old_pos, &moby->pos);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    mask = vars->shot_kind == TURRET_SHOT_PASSES_LEVEL;
    if (vec_distance_xy(&moby->pos, &vars->origin) > TURRET_SHOT_RANGE) {
        if (moby->visible != 0) {
            for (i = 0; i < 3; i++) {
                random.q = 0;
                random.f[0] = random_float_between(-1.0f, 1.0f);
                random.f[1] = random_float_between(-1.0f, 1.0f);
                random.f[2] = random_float_between(-1.0f, 1.0f);
                way.q = random.q;
                vec_scale_to_length(&way, &way, FastVecLength(&random) * 0.1f);
                FastVecAdd(&way, &random, &way);
                vec_scale_to_length(&way, &way, random_float_between(g_frame_time + g_frame_time, g_frame_time * 4.0f));
                spawn_puff_particle(&moby->pos, &way);
            }
        }
        DeleteMoby(moby);
        return;
    }
    if ((moby->visible != 0 || vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 30.0f) &&
        coll_line(&old_pos, &moby->pos, mask, vars->turret, &vars->hit) != 0) {
        qcopy(&moby->pos, &umbris_coll_hit_point);
        if (moby->visible != 0) {
            for (j = 0; j < 5; j++) {
                random.q = 0;
                random.f[0] = random_float_between(-1.0f, 1.0f);
                random.f[1] = random_float_between(-1.0f, 1.0f);
                random.f[2] = random_float_between(-1.0f, 1.0f);
                way.q = random.q;
                /* from here on `random` is the way it bounces off, and `way` the random part of it */
                reflect_vector(&random, &vars->velocity, umbris_coll_hit_normal);
                vec_scale_to_length(&way, &way, FastVecLength(&random) * 0.5f);
                FastVecAdd(&way, &random, &way);
                vec_scale_to_length(&way, &way, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                spawn_fading_particle(&moby->pos, &way, 0x7F2F4F6F,
                                      random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
            }
        }
        Moby_PlaySound(0, 0, moby);
        DeleteMoby(moby);
        return;
    }
    /* out of the level */
    if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
        moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
        DeleteMoby(moby);
    }
}

/* ---- Bombs of the Bombomatic ---- */

#define CLASS_881 881 /* its bombs go through it, but no level has this class */

typedef struct BombomaticBombVars {
    Vec4 velocity; /* 0x00 per frame */
    Moby *bombomatic; /* 0x10 it goes through this moby */
    s32 number; /* 0x14 of the shot: odd and even ones look different, and one in three makes a light */
    f32 spin_y; /* 0x18 per frame */
    f32 spin_z; /* 0x1C */
} BombomaticBombVars;

/* Throws a bomb from a place, with a velocity per frame. */
void *spawn_bombomatic_projectile(void *pos, void *velocity, void *bombomatic, s16 number) {
    Moby *bomb = CreateMoby(MOBY_CLASS_BOMB_882);
    BombomaticBombVars *vars;
    if (bomb) {
        vars = (BombomaticBombVars *)bomb->pvars;
        bomb->update_dist = 255;
        bomb->draw_dist = 255;
        bomb->visible = 1;
        bomb->rot.x = random_angle_radians();
        bomb->rot.y = random_angle_radians();
        bomb->rot.z = random_angle_radians();
        vars->spin_y = randf_sym(100.0f, 300.0f) * DEG_TO_RAD * g_frame_time;
        vars->spin_z = randf_sym(100.0f, 300.0f) * DEG_TO_RAD * g_frame_time;
        qcopy(&bomb->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->bombomatic = bombomatic;
        vars->number = number;
        moby_build_matrix(bomb);
    }
    return bomb;
}

extern char hero_pos[];
extern Moby *umbris_coll_hit_moby; /* umbris_coll_hit.moby: what the last collision test hit, 0 none */
extern char umbris_camera_pos[];
extern float g_frame_time_sq MACRO_ADDR;

/* Flies and falls, and explodes on what it hits, but not on other bombs. Far from the camera the explosion is simpler,
   and one that nobody sees is only a sound and does no damage, unless it is less than 5 from the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030bbc8. */
void bombomatic_bomb_update(Moby *moby) {
    Vec4f *pos = &moby->pos;
    BombomaticBombVars *vars = (BombomaticBombVars *)moby->pvars;
    Vec4 old_pos;
    float light_size;

    qcopy(&old_pos, pos);
    FastVecAdd(pos, pos, &vars->velocity);
    vars->velocity.f[2] -= g_frame_time_sq * 9.8f;
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin_z);
    if (coll_line(&old_pos, pos, 0, vars->bombomatic, 0) != 0 || coll_sphere(pos, 0.5f, 0, vars->bombomatic) != 0) {
        if (umbris_coll_hit_moby == 0 ||
            (umbris_coll_hit_moby->oclass != CLASS_881 && umbris_coll_hit_moby->oclass != MOBY_CLASS_BOMB_882)) {
            if (moby->visible != 0 || vec_distance_xy(pos, hero_pos) < 5.0f) {
                light_size = 0.0f;
                if (vars->number % 3 == 0) {
                    light_size = 10.0f;
                }
                if (vec_distance_xy(pos, umbris_camera_pos) > 50.0f) {
                    if (vars->number & 1) {
                        spawn_explosion(moby, vars, 0, 2.0f, 1.0f, 1, 2, 3, 0.0f, 0.0f, 1000.0f, 1.3f, -1, light_size,
                                        0, 1, -1, 0);
                    } else {
                        spawn_explosion(moby, vars, 0, 2.0f, 1.0f, 0, 2, 3, 0.0f, 0.0f, 1000.0f, 1.2f, 0, light_size, 0,
                                        1, -1, 0);
                    }
                } else {
                    if (vars->number & 1) {
                        spawn_explosion(moby, vars, 0, 2.0f, 1.0f, 0, 2, 4, 0.0f, 1.0f, 1000.0f, 1.0f, 0, light_size, 0,
                                        1, -1, 0);
                    } else {
                        spawn_explosion(moby, vars, 0, 2.0f, 1.0f, 1, 2, 4, 0.0f, 0.0f, 1000.0f, 1.0f, 0, light_size, 0,
                                        1, -1, 0);
                    }
                }
            } else {
                Moby_PlaySound(0, 0, moby);
            }
            DeleteMoby(moby);
            return;
        }
    }
    /* out of the level */
    if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
        moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
        DeleteMoby(moby);
    }
}

/* ---- Water ---- */

#define UMBRIS_WATER_TILES 36
#define WATER_TILE_SIZE 16.0f

/* Only what WaterPlateUpdate reads */
typedef struct WaterLightSource {
    u8 pad0[16];
    f32 x; /* 0x10 */
    f32 y; /* 0x14 */
} WaterLightSource;

/* Moby.state of a water tile */
enum WaterPlateState {
    WATER_STARTS = 0,
    WATER_HIGH = 1,
    WATER_LOW = 2,
    WATER_WAITS_TO_FLOOD = 3, /* until the hero is in its cuboid */
    WATER_BEFORE_FLOOD = 4, /* a second */
    WATER_FLOODS = 5, /* for 30 seconds */
    WATER_FLOODS_FASTER = 6,
    WATER_FLOOD_OVER = 7
};

/* Moby.command of a water tile: bits. The first two are the level it goes to in that state; the first tile of a group
   gives it to the others. The last two come from hydrodisplacer_update (nanotech_ball_and_suck_cannon.c), when the
   hero gives the water back or takes it: with them the group changes its state. */
#define WATER_GOES_LOW 1
#define WATER_GOES_HIGH 2
#define WATER_TURNS_HIGH 4
#define WATER_TURNS_LOW 8

#define FLOOD_TOP_Z 54.0f

/* One tile of the water of the level (MOBY_CLASS_WATER_902 and 19 other classes). */
typedef struct WaterPlateVars {
    f32 high_z; /* 0x00 */
    f32 low_z; /* 0x04 */
    s32 starts_high; /* 0x08 */
    s32 floods; /* 0x0C 0 in all tiles of the level: nothing starts a flood */
    s32 flood_cuboid; /* 0x10 -1 none */
    s32 tile; /* 0x14 its number in l07_water_grids */
    s32 timer; /* 0x18 ticks */
    s32 unk_1C; /* 0x1C only set to 0 */
} WaterPlateVars;

extern PoolTile l07_water_grids[];
extern WaterLightSource umbris_directional_lights;
extern WaterLook l07_water_grid_parameters;
extern int umbris_pool_tile_places[][4];
extern u16 l07_water_grid_visible_subtiles[]; /* PoolTile.blocks of each tile */
extern int umbris_pool_draw_count MACRO_ADDR;
extern float umbris_water_fog_far_dist MACRO_ADDR;
extern float umbris_water_fog_near_intensity MACRO_ADDR;
extern float umbris_water_fog_far_intensity MACRO_ADDR;
extern PoolTile *umbris_pool_draw_tiles MACRO_ADDR;
extern int (*umbris_pool_draw_places)[4] MACRO_ADDR;
extern int umbris_water_fog_near_dist MACRO_ADDR;
/* For tests while the level was made: with the first one the hero loses two items; the other two change the blocks of
   one tile. */
extern int umbris_water_takes_two_items SDATA(umbris_water_takes_two_items);
extern int water_grid_override_index SDATA(water_grid_override_index); /* -1 none */
extern u16 l07_water_grid_override_blocks SDATA(l07_water_grid_override_blocks);
extern char gHaveHeliPack[];
extern char gHavePersuader[];

extern void render_level07_water_grids(void);
extern void initialize_level07_water_grid_neighbors(int tile);

/* Moves one tile of the water up or down with its group. The moby of tile 0 also sets up all the tiles, moves their
   waves on and has them drawn. */
void WaterPlateUpdate(Moby *moby) {
    WaterPlateVars *vars = (WaterPlateVars *)moby->pvars;
    int i;
    int j;
    int k;
    int n;
    float angle;
    float shown;

    if (vars == 0) {
        return;
    }
    if (umbris_water_takes_two_items != 0) {
        gHaveHeliPack[2] = 0;
        gHavePersuader[9] = 0;
    }
    switch (moby->state) {
        case WATER_STARTS:
            moby->flags |= MOBY_HIDDEN | MOBY_HIDDEN_BY_SCENE;
            if (vars->tile == 0) {
                WaterLook *look;
                WaterLightSource *light;
                int (*p)[4];
                pool_init_tiles(l07_water_grids, UMBRIS_WATER_TILES);
                pool_set_scale(1.0f);
                look = &l07_water_grid_parameters;
                light = &umbris_directional_lights;
                look->tile_width = WATER_TILE_SIZE;
                look->tile_height = WATER_TILE_SIZE;
                look->first_x = -8.0f;
                look->first_y = -8.0f;
                look->step_x = 1.0f;
                look->step_y = 1.0f;
                look->mirror_scale = 0.9f;
                look->wave_rate = 0.1f;
                angle = fast_atan2(light->x, light->y);
                look->light_x = FastCos(angle) * 0.57735f;
                look->light_y = FastSin(angle) * 0.57735f;
                look->light_z = -0.57735f;
                look->texture = 40;
                look->second_texture = 41;
                p = umbris_pool_tile_places;
                umbris_pool_draw_count = UMBRIS_WATER_TILES;
                umbris_water_fog_far_dist = 32768.0f;
                umbris_water_fog_near_intensity = 255.0f;
                umbris_water_fog_far_intensity = 48.0f;
                look->second_alpha = 64;
                look->alpha = 64;
                umbris_pool_draw_tiles = l07_water_grids;
                umbris_pool_draw_places = umbris_pool_tile_places;
                umbris_water_fog_near_dist = 0;
                for (i = 0; i < UMBRIS_WATER_TILES; i++) {
                    pool_bind_tile(&l07_water_grids[i], p[i]);
                    /* BUG: sets tile 0 each time, not tile i. Each tile's own moby sets it anyway, below. */
                    l07_water_grids[vars->tile].blocks = l07_water_grid_visible_subtiles[vars->tile];
                }
                /* the water does not start flat */
                for (k = 0; k < UMBRIS_WATER_TILES; k++) {
                    PoolTile *tiles = l07_water_grids;
                    PoolTile *tile = &tiles[k];
                    for (j = 0; j < 2; j++) {
                        float x = tile->x + random_float_between(-6.0f, 6.0f);
                        float y = tile->y + random_float_between(-6.0f, 6.0f);
                        pool_ripple(x, y, 2.0f, 0.2f, tiles, UMBRIS_WATER_TILES);
                    }
                }
                for (n = 0; n < UMBRIS_WATER_TILES; n++) {
                    initialize_level07_water_grid_neighbors(n);
                }
            }
            if (vars->floods != 0) {
                moby->state = WATER_WAITS_TO_FLOOD;
                vars->timer = scale_ticks(60);
                if (moby->pos.z < vars->low_z) {
                    l07_water_grids[vars->tile].blocks = 0;
                }
            } else if (vars->starts_high != 0) {
                moby->state = WATER_HIGH;
            } else {
                moby->state = WATER_LOW;
            }
            break;
        case WATER_LOW:
            if (moby->command & WATER_TURNS_HIGH) {
                set_moby_list_state(moby->group, WATER_HIGH);
            } else if (is_first_moby_in_group(moby, moby->group, 1, 0) && moby->command != WATER_GOES_LOW) {
                ApproachValue(&moby->pos.z, vars->low_z, g_frame_time * 4.0f);
                set_group_command(moby->group, WATER_GOES_LOW);
            } else if (moby->command == WATER_GOES_LOW) {
                ApproachValue(&moby->pos.z, vars->low_z, g_frame_time * 4.0f);
            }
            if (random_integer_below(200) == 0) {
                float x = l07_water_grids[vars->tile].x + random_float_between(-4.0f, 4.0f);
                float y = random_float_between(-4.0f, 4.0f);
                PoolTile *tile = &l07_water_grids[vars->tile];
                pool_splash(tile, 1, 1, x, tile->y + y, 1.0f, -0.05f);
            }
            break;
        case WATER_HIGH:
            if (moby->command & WATER_TURNS_LOW) {
                set_moby_list_state(moby->group, WATER_LOW);
            } else if (is_first_moby_in_group(moby, moby->group, 1, 0) && moby->command != WATER_GOES_HIGH) {
                ApproachValue(&moby->pos.z, vars->high_z, g_frame_time * 4.0f);
                set_group_command(moby->group, WATER_GOES_HIGH);
            } else if (moby->command == WATER_GOES_HIGH) {
                ApproachValue(&moby->pos.z, vars->high_z, g_frame_time * 4.0f);
            }
            if (random_integer_below(200) == 0) {
                float x = l07_water_grids[vars->tile].x + random_float_between(-4.0f, 4.0f);
                float y = random_float_between(-4.0f, 4.0f);
                PoolTile *tile = &l07_water_grids[vars->tile];
                pool_splash(tile, 1, 1, x, tile->y + y, 1.0f, -0.05f);
            }
            break;
        case WATER_WAITS_TO_FLOOD:
            if (vars->flood_cuboid >= 0 && is_point_in_cuboid(&g_hero.motion.pos, vars->flood_cuboid)) {
                vars->unk_1C = 0;
                set_moby_list_state(moby->group, WATER_BEFORE_FLOOD);
            }
            break;
        case WATER_BEFORE_FLOOD:
            if (fast_dec_timer(&vars->timer)) {
                vars->timer = scale_ticks(1800);
                moby->state = WATER_FLOODS;
            }
            break;
        case WATER_FLOODS:
            moby->pos.z += g_frame_time * 0.32f;
            if (fast_dec_timer(&vars->timer)) {
                moby->state = WATER_FLOODS_FASTER;
            }
            break;
        case WATER_FLOODS_FASTER:
            moby->pos.z += g_frame_time * 0.42f;
            if (moby->pos.z >= FLOOD_TOP_Z) {
                moby->state = WATER_FLOOD_OVER;
            }
            break;
        case WATER_FLOOD_OVER:
            if (vars->high_z < moby->pos.z) {
                l07_water_grids[vars->tile].blocks = 0;
                DeleteMoby(moby);
                return;
            }
            break;
    }
    if (vars->tile < 0) {
        return;
    }
    {
        WaterLook *look = &l07_water_grid_parameters;
        l07_water_grids[vars->tile].second_alpha = look->second_alpha;
        l07_water_grids[vars->tile].alpha = look->alpha;
    }
    l07_water_grids[vars->tile].z = moby->pos.z;
    shown = 0.0f;
    if (moby->collision != 0 && check_scaled_vector_bsphere(moby, 48.0f) != -1) {
        if (!(moby->state >= WATER_WAITS_TO_FLOOD && moby->state <= WATER_FLOOD_OVER) ||
            (moby->pos.z > vars->low_z && moby->pos.z < vars->high_z)) {
            shown = 1.0f;
        }
    }
    if (shown == 0.0f) {
        l07_water_grids[vars->tile].blocks = 0;
    } else {
        l07_water_grids[vars->tile].blocks = l07_water_grid_visible_subtiles[vars->tile];
    }
    if (vars->tile == 0) {
        pool_flush(l07_water_grids, UMBRIS_WATER_TILES);
        AddDrawCallback(render_level07_water_grids, moby);
    }
    if (vars->tile == water_grid_override_index) {
        l07_water_grids[vars->tile].blocks = l07_water_grid_override_blocks;
        l07_water_grid_visible_subtiles[vars->tile] = l07_water_grid_override_blocks;
    }
}

/* Draws all the water of the level. */
void render_level07_water_grids(void) {
    render_water_grids(l07_water_grids, UMBRIS_WATER_TILES);
}

#define NEAR(a) (absolute_float(a) < 0.1f)

/* Finds the eight tiles round a tile, by their places. */
void initialize_level07_water_grid_neighbors(int number) {
    int i;
    PoolTile *first = &l07_water_grids[number];
    first->neighbor[POOL_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_ROW_AFTER] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_COLUMN_AFTER] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_AFTER] = POOL_NO_NEIGHBOR;
    for (i = 0; i < UMBRIS_WATER_TILES; i++) {
        PoolTile *tiles = l07_water_grids;
        if (number != i) {
            PoolTile *tile = &tiles[number];
            float x = tile->x - tiles[i].x;
            float y = tile->y - tiles[i].y;
            if (NEAR(x)) {
                if (NEAR(y - WATER_TILE_SIZE))
                    tile->neighbor[POOL_ROW_BEFORE] = i;
                if (NEAR(y + WATER_TILE_SIZE))
                    tile->neighbor[POOL_ROW_AFTER] = i;
            } else if (NEAR(y)) {
                if (NEAR(x - WATER_TILE_SIZE))
                    tile->neighbor[POOL_COLUMN_BEFORE] = i;
                if (NEAR(x + WATER_TILE_SIZE))
                    tile->neighbor[POOL_COLUMN_AFTER] = i;
            } else {
                if (NEAR(x + WATER_TILE_SIZE)) {
                    if (NEAR(y - WATER_TILE_SIZE))
                        tile->neighbor[POOL_CORNER_ROW_BEFORE] = i;
                    if (NEAR(y + WATER_TILE_SIZE))
                        tile->neighbor[POOL_CORNER_AFTER] = i;
                } else if (NEAR(x - WATER_TILE_SIZE)) {
                    if (NEAR(y - WATER_TILE_SIZE))
                        tile->neighbor[POOL_CORNER_BEFORE] = i;
                    if (NEAR(y + WATER_TILE_SIZE))
                        tile->neighbor[POOL_CORNER_COLUMN_BEFORE] = i;
                }
            }
        }
    }
}

/* ---- Sliding doors ---- */

extern int g_current_level_index MACRO_ADDR;
extern u8 saved_mission_state[]; /* 16 for each level; 255: done, also when that was a moment ago */
extern float frame_scale MACRO_ADDR;

/* The wings of the doors: each door has two mobys, which slide away from each other */
#define DOOR_LEFT_WING_CLASS MOBY_CLASS_UMBRIS_SLIDING_DOOR_WING_1013
#define DOOR_RIGHT_WING_CLASS MOBY_CLASS_UMBRIS_SLIDING_DOOR_WING_1014
#define SMALL_DOOR_RIGHT_WING_CLASS MOBY_CLASS_UMBRIS_SLIDING_DOOR_WING_1064
#define SMALL_DOOR_LEFT_WING_CLASS MOBY_CLASS_UMBRIS_SLIDING_DOOR_WING_1065

/* Moby.state of a wing */
enum DoorWingState {
    DOOR_STARTS = 0,
    DOOR_CLOSED = 1,
    DOOR_OPENS = 2,
    DOOR_OPEN = 3,
    DOOR_CLOSES = 4,
    DOOR_STATE_5 = 5 /* does nothing */
};

/* A wing of a sliding door. Nobody sends it a command: it looks at the state of a switch, one of the timed pads
   (timed_activation_pads_update in doors_and_bridges.c). */
typedef struct DoorWingVars {
    Vec3f closed_pos; /* 0x00 */
    s16 voice; /* 0x0C only stopped here, -1 none */
    s8 move_sound; /* 0x0E of its class, -1 none */
    s8 stop_sound; /* 0x0F the same */
    s32 switch_moby; /* 0x10 in umbris_mobys. The door opens and stays open with -1, or when that moby is gone */
    s16 indicator; /* 0x14 in umbris_map_filter_unlocked_flags: 1 while it is open; -1 none */
    s16 open_state; /* 0x16 Moby.state of the switch that opens it: 7, all pads were pressed */
    s32 close_state; /* 0x18 and the one that closes it, -1 none. 0 in the others: the pads never go back to that */
    f32 open_distance; /* 0x1C */
} DoorWingVars;

#define DOOR_SWITCH(vars) ((Moby *)((char *)umbris_mobys + (vars)->switch_moby * 256))

/* One wing of a door: slides to its side when its switch says so or the mission of the place is done, and back. */
void sliding_door_wing_update(Moby *moby) {
    DoorWingVars *vars = (DoorWingVars *)moby->pvars;
    Vec4A closed_pos;
    Vec4 local;
    Vec4 step;
    Moby *pads;
    s16 voice;
    float distance;
    float speed;

    closed_pos.x = vars->closed_pos.x;
    closed_pos.y = vars->closed_pos.y;
    closed_pos.z = vars->closed_pos.z;
    closed_pos.w = 0.0f;
    if (moby->mission != MISSION_NONE &&
        saved_mission_state[moby->mission + (g_current_level_index << 4)] == MISSION_DONE)
        vars->switch_moby = -1;

    switch (moby->state) {
        case DOOR_STARTS: {
            Vec4f *pos = &moby->pos;
            vars->closed_pos.x = pos->x;
            vars->closed_pos.y = pos->y;
            vars->closed_pos.z = pos->z;
            vars->voice = -1;
            if (vars->indicator != -1)
                umbris_map_filter_unlocked_flags[vars->indicator] = 0;
            moby->state = DOOR_CLOSED;
            break;
        }
        case DOOR_CLOSED:
            if (vars->switch_moby != -1) {
                pads = DOOR_SWITCH(vars);
                if (pads != 0 && pads->state != MOBY_FREE && pads->state != MOBY_DELETED &&
                    pads->state != vars->open_state)
                    return;
            }
            if (vars->move_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, moby);
            moby->state = DOOR_OPENS;
            break;
        case DOOR_OPENS:
            if (vars->switch_moby != -1 && (pads = DOOR_SWITCH(vars)) != 0 && pads->state != MOBY_FREE &&
                pads->state != MOBY_DELETED && pads->state == vars->close_state) {
                /* BUG: a -1, which means no sound, is not tested here, nor where it opens again. */
                Moby_PlaySound(vars->move_sound, 0, moby);
                moby->state = DOOR_CLOSES;
                break;
            }
            distance = vec_distance_xy(&moby->pos, &closed_pos);
            if (vars->open_distance < distance) {
                if (vars->stop_sound != -1)
                    Moby_PlaySound(vars->stop_sound, 0, moby);
                if (vars->indicator != -1)
                    umbris_map_filter_unlocked_flags[vars->indicator] = 1;
                moby->state = DOOR_OPEN;
            } else {
                step.q = 0;
                step.f[1] = -(frame_scale * 0.01f);
                local.q = step.q;
                if (moby->oclass == DOOR_LEFT_WING_CLASS || moby->oclass == SMALL_DOOR_LEFT_WING_CLASS)
                    local.f[1] = -local.f[1];
                transform_vector_by_basis(&step, &local, &moby->rot_row0);
                FastVecAdd(&moby->pos, &moby->pos, &step);
                return;
            }
            break;
        case DOOR_OPEN:
            if (vars->switch_moby != -1) {
                pads = DOOR_SWITCH(vars);
                if (pads != 0 && pads->state != MOBY_FREE && pads->state != MOBY_DELETED) {
                    if (pads->state != vars->close_state)
                        return;
                    if (vars->move_sound != -1)
                        Moby_PlaySound(vars->move_sound, 0, moby);
                    moby->state = DOOR_CLOSES;
                }
            }
            break;
        case DOOR_CLOSES:
            if (vars->switch_moby == -1 || (pads = DOOR_SWITCH(vars)) == 0 || pads->state == MOBY_FREE ||
                pads->state == MOBY_DELETED || pads->state == vars->open_state) {
                Moby_PlaySound(vars->move_sound, 0, moby);
                moby->state = DOOR_OPENS;
                return;
            }
            distance = vec_distance_xy(&moby->pos, &closed_pos);
            speed = frame_scale * 0.01f;
            if (distance <= speed) {
                Vec4f *pos = &moby->pos;
                pos->x = vars->closed_pos.x;
                pos->y = vars->closed_pos.y;
                pos->z = vars->closed_pos.z;
                pos->w = 0.0f;
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE)
                        Sound_StopSlot(voice);
                }
                vars->voice = -1;
                if (vars->stop_sound != -1)
                    Moby_PlaySound(vars->stop_sound, 0, moby);
                if (vars->indicator != -1)
                    umbris_map_filter_unlocked_flags[vars->indicator] = 0;
                moby->state = DOOR_CLOSED;
                break;
            }
            step.q = 0;
            step.f[1] = speed;
            local.q = step.q;
            if (moby->oclass == DOOR_LEFT_WING_CLASS || moby->oclass == SMALL_DOOR_LEFT_WING_CLASS)
                local.f[1] = -local.f[1];
            transform_vector_by_basis(&step, &local, &moby->rot_row0);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            break;
        case DOOR_STATE_5:
            break;
    }
}

/* ---- Ocean ---- */

/* The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_US)
extern char umbris_ocean_grid[] __asm__("D_U_L07_00208560");
#elif defined(VERSION_PAL_V1)
extern char umbris_ocean_grid[] __asm__("D_E1_L07_00208460");
#elif defined(VERSION_JP)
extern char umbris_ocean_grid[] __asm__("D_J_L07_00208C20");
#else
extern char umbris_ocean_grid[];
#endif

enum OceanState { OCEAN_STARTS = 0, OCEAN_RUNS = 1 };

/* The ocean round the level (MOBY_CLASS_OCEAN_UMBRIS); it is drawn unless the camera is in the cuboid of its pvars. */
void ocean_umbris_update(Moby *moby) {
    switch (moby->state) {
        case OCEAN_STARTS:
            prepare_scaled_table_with_byte_128(umbris_ocean_grid, 0.66666669f);
            moby->state = OCEAN_RUNS;
            moby->update_dist = 255;
            break;
        case OCEAN_RUNS:
            if (!is_point_in_cuboid(umbris_camera_pos, *(s32 *)moby->pvars)) {
                add_draw_callback_before_shrubs((void *)draw_grid_of_level, moby);
            }
            break;
    }
}

/* ---- Bombomatic ---- */

extern float umbris_zero_vec[] MACRO_ADDR;
extern int umbris_frame_count MACRO_ADDR;

/* The two parts it breaks into */
#define BOMBOMATIC_PART_1569 1569
#define BOMBOMATIC_PART_1570 1570

enum BombomaticState { BOMBOMATIC_STARTS = 0, BOMBOMATIC_WAITS = 1, BOMBOMATIC_FIRES = 2 };

#define BOMBOMATIC_RANGE 20.0f
#define BOMBOMATIC_BARRELS 3 /* its joints 1 to 3 */
#define BOMBOMATIC_SPIN DEG(1020) /* per second */
#define BOMB_SPEED 7.0f /* over the ground, per second */
#define BOMB_GRAVITY 9.8f

/* BombomaticVars.flags */
#define BOMBOMATIC_ODD_SHOT 1 /* changes with each shot */

/* Bombomatic (MOBY_CLASS_BOMBOMATIC) */
typedef struct BombomaticVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Manip spin; /* 0x70 turns its joint 0 */
    s32 first_wait; /* 0xB0 ticks before its first shots */
    s32 next_time; /* 0xB4 umbris_frame_count when its state ends */
    s16 shot_timer; /* 0xB8 */
    s16 shot_count; /* 0xBA since it started to fire */
    f32 aim_yaw; /* 0xBC */
    f32 spin_yaw; /* 0xC0 */
    s32 flags; /* 0xC4 BOMBOMATIC_ODD_SHOT */
} BombomaticVars;

/* A turret that spins all the time. For 3 seconds it throws bombs, one every 7 ticks, then it waits for 2. It throws
   towards a target within its range, else in the last direction, which is random at the start of a burst. How far is
   always random. */
void bombomatic_update(Moby *moby) {
    BombomaticVars *vars;
    HitMessage *hit;
    MobyTargetInfo *info;
    int result;
    int response;

    float damage;
    float health;
    Vec4A goal;
    TargetLock target;
    Vec4A aim_rot;
    Vec4A velocity;
    Vec4A muzzle;
    float aim_matrix[4][4];
    Vec4A nearest_barrel;
    Vec4A barrel;

    if (moby == 0) {
        return;
    }
    vars = (BombomaticVars *)moby->pvars;
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, umbris_camera_pos) < 27.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 21;
        }
    }
    if (vars == 0) {
        return;
    }
    hit = MobyGetHitMessage(moby, HIT_HURTS_MINES_AND_TURRETS, 0);
    info = &vars->info;
    response = ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
    switch (response) {
        case HIT_NOTHING:
            break;
        case HIT_KILLS:
            info->health = 0;
            break;
        case HIT_KILLS_AND_THROWS:
            info->health = 0;
            break;
        case HIT_THROWS:
        case HIT_THROWS_UP:
        case HIT_THROWS_FAR:
        case HIT_DROPS:
        case HIT_SHAKES:
        case HIT_SHAKES_UP:
        case HIT_FLASHES:
        case HIT_FLASHES_TARGET:
        case HIT_IGNORED:
            break;
    }

    if (result >= HIT_RESULT_HIT) {
        Moby *source;
        /* KEPT: one test for all of this, without the goto, changes the code further down */
        if (hit == 0) {
            damage = hit->damage; /* BUG: a null pointer. There is no such result without a hit, though. */
        } else {
            source = (Moby *)hit->source;
            if (source == 0) {
                damage = hit->damage;
            } else {
                if (source->oclass == MOBY_CLASS_BOMB_882) {
                    goto not_hurt;
                }
                damage = hit->damage;
            }
        }
        health = info->health;
        if (health <= damage) {
            SetDeathBits(moby, 0, -1);
            info->health = 0.0f;
            clear_vector(&goal);
            spawn_explosion(moby, &goal, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, 1, 15.0f, 1, 1, -1, 0);
            SpawnBreakFragment(moby, BOMBOMATIC_PART_1569, &moby->pos, &moby->rot, 0, 0, 0.0f, umbris_zero_vec,
                               umbris_zero_vec, umbris_zero_vec);
            SpawnBreakFragment(moby, BOMBOMATIC_PART_1570, &moby->pos, &moby->rot, 0, 0, 0.0f, umbris_zero_vec,
                               umbris_zero_vec, umbris_zero_vec);
            DeleteMoby(moby);
            return;
        }
        health -= damage;
        info->health = health;
        vars->color_fade.color[0] = 250;
        vars->info.hurt_timer = scale_ticks(60);
        StartColorFade(moby, &vars->color_fade);
    }
not_hurt:
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
    FindNearestTargetMoby(moby, BOMBOMATIC_RANGE, &target);
    switch (moby->state) {
        case BOMBOMATIC_STARTS: {
            int wait = scale_ticks(vars->first_wait);
            int extra;
            int extra_frames;
            extra = random_int_between(0, 10);
            extra_frames = scale_ticks(extra);
            vars->next_time = umbris_frame_count + wait + extra_frames;
            AttachManipulator(moby, 0, &vars->spin);
            vars->spin_yaw = 0;
            Moby_PlaySound(0, VOICE_LOOPS, moby);
            moby->state = BOMBOMATIC_WAITS;
            vars->flags = 0;
            break;
        }
        case BOMBOMATIC_WAITS: {
            if (vars->next_time <= umbris_frame_count) {
                int frames = scale_ticks(180);
                vars->next_time = umbris_frame_count + frames;
                vars->shot_timer = 0;
                vars->aim_yaw = random_angle_radians();
                vars->shot_count = 0;
                moby->state = BOMBOMATIC_FIRES;
            }
            break;
        }
        case BOMBOMATIC_FIRES: {
            int i;
            if (FastDecTimer(&vars->shot_timer) != 0) {
                vars->shot_timer = scale_ticks(7);
                /* BUG: the flag changes only with a shot. Out of view and between 40 and 90 from the camera it so fires
                   once at most, and not every other time. */
                if (moby->visible != 0 ||
                    (vec_distance_xy(&moby->pos, umbris_camera_pos) < 90.0f &&
                     (vars->flags & BOMBOMATIC_ODD_SHOT) != 0) ||
                    vec_distance_xy(&moby->pos, umbris_camera_pos) < 40.0f) {
                    vars->flags ^= BOMBOMATIC_ODD_SHOT;
                    if (vec_distance_xy(&moby->pos, &target.pos) < BOMBOMATIC_RANGE) {
                        vars->aim_yaw = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
                    }
                    /* where the bomb lands, seen from its middle: x is ahead */
                    goal.x = random_float_between(3.0f, 11.0f);
                    goal.y = random_float_between(-2.0f, 2.0f);
                    goal.z = 0.0f;
                    nearest_barrel.w = -1.0f;
                    {
                        float smallest = DEG(180);
                        for (i = 1; i < BOMBOMATIC_BARRELS + 1; i++) {
                            float angle;
                            float aim;
                            moby_point_position(moby, i, &barrel);
                            angle = fast_atan2(barrel.x - moby->pos.x, barrel.y - moby->pos.y);
                            aim = FastSubRots(vars->aim_yaw, g_frame_time * BOMBOMATIC_SPIN);
                            angle = FastDiffRots(angle, aim);
                            if (angle < smallest) {
                                qcopy(&nearest_barrel, &barrel);
                                smallest = angle;
                            }
                        }
                        qcopy(&muzzle, &nearest_barrel);
                    }
                    qzero(&aim_rot);
                    aim_rot.z = vars->aim_yaw;
                    euler_to_matrix(aim_matrix, &aim_rot);
                    transform_vector(&goal, &goal, aim_matrix);
                    vec_scale_to_length(&velocity, &goal, g_frame_time * BOMB_SPEED);
                    FastVecAdd(&goal, &goal, &moby->pos);
                    velocity.z = get_jump_rise_speed(&muzzle, &goal, 0, g_frame_time * BOMB_SPEED,
                                                     -(g_frame_time_sq * BOMB_GRAVITY));
                    FastVecAdd(&muzzle, &muzzle, &velocity);
                    spawn_bombomatic_projectile(&muzzle, &velocity, moby, vars->shot_count);
                    vars->shot_count = vars->shot_count + 1;
                }
            }
            if (vars->next_time <= umbris_frame_count) {
                int frames = scale_ticks(120);
                vars->next_time = umbris_frame_count + frames;
                moby->state = BOMBOMATIC_WAITS;
            }
            break;
        }
    }

    if (moby->state != BOMBOMATIC_STARTS) {
        float turn = g_frame_time * BOMBOMATIC_SPIN;
        float yaw = FastAddRots(vars->spin_yaw, turn);
        vars->spin_yaw = yaw;
        build_axis_rotation_quaternion(&vars->spin.quat, 2, yaw);
    }
}

/* ---- Shock wave ---- */

/* The camera that umbris_camera_pos is a part of */
#define CAMERA_OF_POS(pos) ((CameraSystem *)((char *)(pos) - 0x140))

#define SHOCK_WAVE_BANDS 10 /* it is drawn as so many rings, one inside the other */
#define SHOCK_WAVE_STEP DEG(18)

/* KEPT: qcopy makes other code here */
#define QUAD(place) (*(VecQuad *)&(place))

/* A ring that grows over the ground (SHOCK_WAVE_CLASS), from a stomp of the Snagglebeast */
typedef struct ShockWaveVars {
    f32 start_radius; /* 0x00 */
    f32 end_radius; /* 0x04 */
    f32 radius; /* 0x08 */
    f32 growth; /* 0x0C per frame */
    f32 height; /* 0x10 of the outer band; the others are lower */
    s32 sender; /* 0x14 the moby that made it */
    s32 texture; /* 0x18 for GetEffectTex */
    f32 damage; /* 0x1C */
} ShockWaveVars;

/* Makes a shock wave and shakes the camera, less the further away it is, up to 30. */
void *spawn_shock_wave(int sender, void *pos, int texture, float start_radius, float end_radius, float height,
                       float growth, float damage) {
    Moby *moby = CreateMoby(SHOCK_WAVE_CLASS);
    if (moby != 0) {
        ShockWaveVars *vars;
        char *camera_pos;
        CameraSystem *camera;
        vars = (ShockWaveVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        qcopy(&moby->pos, pos);
        vars->sender = sender;
        vars->end_radius = end_radius;
        vars->height = height;
        vars->growth = growth;
        vars->start_radius = start_radius;
        vars->radius = start_radius;
        vars->texture = texture;
        vars->damage = damage;
        moby->flags |= MOBY_BLENDS_ADD;
        camera_pos = umbris_camera_pos;
        camera = CAMERA_OF_POS(camera_pos);
        /* BUG: below 0 beyond 30. A shake below 0 is as strong as one above, so from there on it grows again. */
        camera->shake[0].amplitude = 0.3f - vec_distance_xy(&moby->pos, camera_pos) / 100.0f;
        camera->shake[0].frames = scale_ticks(20);
        moby_build_matrix(moby);
        Moby_PlaySound(0, 0, moby);
    }
    return moby;
}

/* Draws the bands of a shock wave: each is a wall that leans inwards, and goes on below the ground so that no gap shows
   where the ground is lower. The inner bands are lower and darker. */
void draw_shock_wave(Moby *moby) {
    CornerQuad wall;
    CornerQuad below;
    float whole[4] __attribute__((aligned(16)));
    unsigned int alpha = (unsigned int)moby->alpha / 5u;
    int band = 0;
    unsigned int shade = 128;
    float part = 0.0f; /* band / SHOCK_WAVE_BANDS */
    ShockWaveVars *vars = (ShockWaveVars *)moby->pvars;
    unsigned int shade_step = (shade / 11) & 0xFF;
    float spread = 0.9f; /* from the outer band to the inner one */
    float lean = 0.96f;
    float last = DEG(180);
    wall.tex0 = GetEffectTex(vars->texture);
    wall.tex1 = GS_TEX1_SMOOTH;
    wall.clamp = 4;
    wall.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    do {
        float zero, radius, height, center, angle, top_radius, width, scroll, time;
        unsigned int low = (shade << 8) | 0x80;
        int color = ((alpha & 0xFF) << 24) | low | (shade << 16);
        wall.color[3] = color;
        wall.color[2] = color;
        wall.color[1] = color;
        wall.color[0] = color;
        if (vars->radius < spread)
            radius = vars->radius * part;
        else
            radius = vars->radius - part * spread;
        height = (1.0f - part * 0.5f) * vars->height;
        /* the texture turns round the ring, the other way in every other band */
        time = IntToFloat(umbris_frame_count);
        scroll = split_float_fraction(whole, time / (part * 40.0f + 40.0f));
        if ((band & 1) == 0)
            scroll = -scroll;
        wall.uv[0][0] = scroll;
        wall.uv[2][0] = scroll;
        width = IntToFloat((band + 1) < 6 ? band + 1 : 5);
        center = moby->pos.x;
        wall.uv[1][0] = wall.uv[0][0] + width;
        {
            int zero_bits = 0;
            zero = *(float *)&zero_bits;
        }
        wall.uv[0][1] = zero;
        wall.uv[2][1] = 1.0f;
        wall.corner[1].f[1] = moby->pos.y;
        wall.corner[1].f[2] = height + moby->pos.z;
        wall.corner[3].f[2] = moby->pos.z;
        wall.corner[1].f[0] = center - radius * (lean - part * 0.03f);
        wall.uv[3][1] = 1.0f;
        wall.corner[3].f[1] = wall.corner[1].f[1];
        wall.corner[3].f[0] = center - radius;
        wall.uv[3][0] = wall.uv[1][0];
        wall.uv[1][1] = zero;
        wall.corner[0].f[2] = height + moby->pos.z;
        wall.corner[2].f[2] = moby->pos.z;
        below = wall;
        below.corner[1].f[2] = moby->pos.z - 5.0f;
        below.corner[0].f[2] = below.corner[1].f[2];
        angle = -2.8274336f; /* one step after -180 degrees */
        do {
            float x, y, less;
            QUAD(wall.corner[0]) = QUAD(wall.corner[1]);
            QUAD(wall.corner[2]) = QUAD(wall.corner[3]);
            x = FastCos(angle);
            less = part * 0.03f;
            top_radius = radius * (lean - less);
            wall.corner[1].f[0] = moby->pos.x + top_radius * x;
            x = FastCos(angle);
            wall.corner[3].f[0] = moby->pos.x + radius * x;
            y = FastSin(angle);
            wall.corner[1].f[1] = moby->pos.y + top_radius * y;
            y = FastSin(angle);
            angle = angle + SHOCK_WAVE_STEP;
            wall.corner[3].f[1] = moby->pos.y + radius * y;
            draw_world_quad(&wall, 0, 1);
            QUAD(below.corner[0]) = QUAD(below.corner[1]);
            QUAD(below.corner[2]) = QUAD(below.corner[3]);
            below.corner[3].f[0] = wall.corner[3].f[0];
            below.corner[3].f[1] = wall.corner[3].f[1];
            below.corner[1].f[0] = wall.corner[1].f[0];
            below.corner[1].f[1] = wall.corner[1].f[1];
            draw_world_quad(&below, 0, 1);
        } while (angle < last);
        band++;
        part = part + 0.1f;
        shade = shade - shade_step;
        shade &= 255;
    } while (part < 1.0f);
}

/* Hits a moby that the ring of a shock wave goes through, unless it is above it. The push is away from the middle and
   up. */
void hit_with_shock_wave(Moby *target, Moby *wave, ShockWaveVars *vars) {
    Vec4A push;
    Vec4A place;
    if (target->pos.z < wave->pos.z + vars->height * 0.3f) {
        float distance = vec_distance_xy(&wave->pos, &target->pos);
        if (absolute_float(distance - vars->radius) < 0.3f) {
            FastVecSub(&push, &target->pos, &wave->pos);
            vec_scale_to_length(&place, &push, vars->radius - 0.05f);
            vec_scale_to_length(&push, &push, 1.0f);
            push.z = 1.0f;
            /* BUG: `place` is seen from the middle of the wave, not a place in the level. */
            PostHitMessage(target, (int)wave, HIT_FROM_MOBY | HIT_HURTS_HERO, &place, &push, vars->damage);
        }
    }
}

extern Moby *umbris_updated_mobys MACRO_ADDR; /* all mobys that get an update, by Moby.next */

/* A shock wave grows, and is gone at its full size. It fades in and out, and hits what it goes through. */
void shock_wave_update(Moby *moby) {
    ShockWaveVars *vars = (ShockWaveVars *)moby->pvars;
    float done;
    Moby *target;
    vars->radius = vars->radius + vars->growth;
    moby->scale = vars->radius;
    done = (vars->radius - vars->start_radius) / (vars->end_radius - vars->start_radius);
    if (done < 0.2f) {
        moby->alpha = truncate_float_to_s32(done * 5.0f * 127.0f);
    } else if (done > 0.8f) {
        moby->alpha = truncate_float_to_s32((1.0f - done) * 5.0f * 127.0f);
    } else {
        moby->alpha = 128;
    }
    if (done >= 1.0f) {
        DeleteMoby(moby);
        return;
    }
    add_draw_callback_void((void *)draw_shock_wave, moby);
    hit_with_shock_wave(g_hero.moby, moby, vars);
    for (target = umbris_updated_mobys; target; target = target->next) {
        hit_with_shock_wave(target, moby, vars);
    }
}

/* ---- Glow balls of the Snagglebeast ---- */

#define CLASS_1045 1045 /* its balls go through it, but no level has this class */

/* A ball that the Snagglebeast throws (GLOW_BALL_CLASS) */
typedef struct GlowBallVars {
    Vec4 velocity; /* 0x00 per frame */
    s32 thrower; /* 0x10 the moby that it goes through */
} GlowBallVars;

/* Throws a glow ball from a place, with a velocity per frame. */
void *spawn_glow_ball(void *pos, void *velocity, int thrower) {
    Moby *ball = CreateMoby(GLOW_BALL_CLASS);
    if (ball != 0) {
        GlowBallVars *vars;
        ball->draw_dist = ball->update_dist = 255;
        ball->visible = 1;
        vars = (GlowBallVars *)ball->pvars;
        ball->rot.x = random_angle_radians();
        ball->rot.y = random_angle_radians();
        ball->rot.z = random_angle_radians();
        qcopy(&ball->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->thrower = thrower;
        ball->alpha = 48;
        ball->flags |= MOBY_BLENDS_ADD;
        moby_build_matrix(ball);
        spawn_glow_on_moby_particle(500000.0f, ball, 0x800040FF, 128, -1);
    }
    return ball;
}

/* Flies and falls, grows by a fifth per frame to 3 times its size, and explodes on what it hits, but not on the
   Snagglebeast and other balls. One that nobody sees is only a sound and does no damage. */
void glow_ball_update(Moby *moby) {
    GlowBallVars *vars = (GlowBallVars *)moby->pvars;
    Vec4A old_pos;
    qcopy(&old_pos, &moby->pos);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    {
        float fall = g_frame_time_sq * 9.8f;
        float turn = g_frame_time * DEG(360);
        vars->velocity.f[2] -= fall;
        moby->rot.z += turn;
    }
    if (moby->scale < moby->pclass->scale * 2.8f) {
        moby->scale *= 1.2f;
    }
    if (umbris_frame_count % 3 == 0) {
        spawn_animated_glow_on_joint_particle(moby, 0, 400000.0f, 5.0f);
    }
    if (coll_line(&old_pos, &moby->pos, 0, vars->thrower, 0) != 0 ||
        coll_sphere(&moby->pos, 0.1f, 0, vars->thrower) != 0) {
        Moby *target = umbris_coll_hit_moby;
        if (target == 0 || (target->oclass != CLASS_1045 && target->oclass != GLOW_BALL_CLASS &&
                            target->oclass != MOBY_CLASS_SNAGGLEBEAST)) {
            if (moby->visible != 0) {
                spawn_explosion(moby, &vars->velocity, 0, 2.0f, 1.0f, 0, 3, 5, 0.0f, 0.0f, 1000.0f, 1.2f, 0, 10.0f, 0,
                                1, -1, 0);
            } else {
                Moby_PlaySound(0, 0, moby);
            }
            DeleteMoby(moby);
            return;
        }
    }
    /* out of the level */
    if (moby->pos.x < 2.0f || 1021.0f < moby->pos.x || moby->pos.y < 2.0f || 1021.0f < moby->pos.y ||
        moby->pos.z < 2.0f || 1021.0f < moby->pos.z) {
        DeleteMoby(moby);
    }
}

/* ---- Sharkigator ---- */

/* Moby.state of a Sharkigator */
enum SharkigatorState {
    SHARK_STARTS = 0,
    SHARK_FLOATS = 1, /* in deep water */
    SHARK_SWIMS = 2,
    SHARK_CHASES = 4,
    SHARK_LUNGES = 5, /* its head goes to the hero, who dies */
    SHARK_SWIMS_OFF = 6, /* with them */
    SHARK_STANDS = 7, /* in low water */
    SHARK_WALKS = 8,
    SHARK_WALKS_TO_HERO = 9,
    SHARK_BITES = 10,
    SHARK_AFTER_BITE = 11,
    SHARK_IS_THROWN = 12, /* by a hit */
    SHARK_IS_HURT = 13,
    SHARK_DIES = 14,
    SHARK_LIES = 15, /* the water is gone */
    SHARK_LIES_DOWN = 16,
    SHARK_GETS_UP = 17 /* the water comes back */
};

/* Moby.command of a Sharkigator: how much water there is (classify_sharkigator_water_height_gap) */
enum SharkigatorWater {
    SHARK_WATER_DEEP = 0, /* it swims, and no weapon hurts it */
    SHARK_WATER_LOW = 1, /* it walks */
    SHARK_WATER_NONE = 2
};

enum SharkigatorAnim {
    SHARK_ANIM_FLOATS = 0,
    SHARK_ANIM_SWIMS = 1,
    SHARK_ANIM_LUNGES = 2,
    SHARK_ANIM_STANDS = 3,
    SHARK_ANIM_WALKS = 4,
    SHARK_ANIM_BITES = 5,
    SHARK_ANIM_THROWN = 6,
    SHARK_ANIM_LIES = 9,
    SHARK_ANIM_DIES = 12
};

/* A Sharkigator (MOBY_CLASS_SHARKIGATOR_1059): it lives in one of the pools, whose water can go away. */
typedef struct SharkigatorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Knockback knockback; /* 0x70 */
    Vec4 velocity; /* 0xD0 per frame */
    Vec4 start_pos; /* 0xE0 only written */
    Vec4 guard_point; /* 0xF0 the middle of its cuboid: it turns that way before it rests */
    Vec4 lunge_start; /* 0x100 */
    s32 bounds_path; /* 0x110 round the place where it stays, in umbris_paths */
    s32 guard_cuboid; /* 0x114 */
    s32 water_moby; /* 0x118 the water tile (WaterPlateUpdate) that it looks at, in umbris_mobys */
    u8 pad_11C[4];
    f32 turn_speed; /* 0x120 */
    f32 pitch_speed; /* 0x124 */
    LevelPath *bounds; /* 0x128 */
    f32 *water_z; /* 0x12C Moby.pos.z of that tile */
    f32 ground_z; /* 0x130 */
    s32 wander_timer; /* 0x134 frames until it rests, or goes about again; it does not wait for this to attack */
    f32 swim_z; /* 0x138 the height it swims at: half way between ground and surface, or that of the hero */
    f32 heading; /* 0x13C */
    f32 search_step; /* 0x140 to which side it looks for a free way, 20 degrees at a time */
    s32 detect_path; /* 0x144 it attacks a hero inside of this path */
    LevelPath *detect; /* 0x148 */
    f32 lunge; /* 0x14C 0 to 1 */
    Manip scale; /* 0x150 of its head, 2.2 with the big-head cheat */
} SharkigatorVars;

/* Throws a dead Sharkigator, away from the hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030e720. */
void start_sharkigator_death_knockback(void *moby, void *knockback, void *hit_push) {
    Knockback *knock = knockback;
    Vec4 push;
    f32 yaw;

    knock->gravity = g_frame_time_sq * 29.400002f;
    knock->drag = 0.0005f;
    knock->speed = g_frame_time * 9.0f;
    knock->rise_speed = g_frame_time * 7.0f;
    knock->radius = 1024;
    knock->flags = KNOCK_NO_TURN | 8 | 1;
    knock->height = 1.0f;
    knock->bounce = 0.24f;
    knock->unk_34 = 0.5f;
    knock->unk_38 = 0.65f;
    knock->turn_max = 0.2f;
    knock->end_speed = 0.01f;
    knock->top_anim_time = 3.0f;
    knock->land_anim_time = 9.0f;
    knock->unk_3D = 0;
    push.q = ((Vec4 *)hit_push)->q;
    split_hit_push(&push, &yaw, &knock->speed, &knock->rise_speed);
    InitKnockback(moby, knock, yaw, SHARK_ANIM_DIES, 1, 0);
}

/* As start_sharkigator_death_knockback, for one that lives on.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030e858. */
void start_sharkigator_hit_knockback(void *moby, void *knockback, void *hit_push) {
    Knockback *knock = knockback;
    Vec4 push;
    f32 yaw;

    knock->gravity = g_frame_time_sq * 29.400002f;
    knock->drag = 0.0005f;
    knock->speed = g_frame_time * 9.0f;
    knock->rise_speed = g_frame_time * 7.0f;
    knock->radius = 1433;
    knock->flags = KNOCK_NO_TURN | 8 | 1;
    knock->height = 1.4f;
    knock->bounce = 0.24f;
    knock->unk_34 = 0.5f;
    knock->unk_38 = 0.65f;
    knock->turn_max = 0.2f;
    knock->end_speed = 0.01f;
    knock->top_anim_time = 8.0f;
    knock->land_anim_time = 19.0f;
    knock->unk_3D = 0;
    push.q = ((Vec4 *)hit_push)->q;
    split_hit_push(&push, &yaw, &knock->speed, &knock->rise_speed);
    InitKnockback(moby, knock, yaw, SHARK_ANIM_THROWN, 1, 0);
}

/* Takes hits, but none while it is in deep water. */
void handle_sharkigator_hit(Moby *moby, SharkigatorVars *vars, MobyTargetInfo *info) {
    HitMessage *hit;
    int result;
    int response;
    if (moby->state == SHARK_DIES)
        return;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
    if (moby->command != SHARK_WATER_DEEP) {
        switch (response) {
            case HIT_NOTHING:
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                info->health = 0.0f;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                start_sharkigator_hit_knockback(moby, &vars->knockback, &hit->push);
                moby->state = SHARK_IS_THROWN;
                break;
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                if (moby->next_seq != SHARK_ANIM_WALKS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_WALKS, 4, 4);
                }
                moby->state = SHARK_IS_HURT;
                break;
            case HIT_IGNORED:
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            if (info->health <= hit->damage) {
                info->health = 0.0f;
                moby->flags &= ~MOBY_IS_TARGET;
                start_sharkigator_death_knockback(moby, &vars->knockback, &hit->push);
                SetDeathBits(moby, 0, -1);
                vars->color_fade.color[0] = 120;
                StartColorFade(moby, &vars->color_fade);
                moby->state = SHARK_DIES;
            } else {
                info->health -= hit->damage;
                vars->color_fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->color_fade);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
}

/* Puts the length of each piece of a closed path into w of its first point. */
void cache_path_segment_lengths(LevelPath *path) {
    int i;
    if (path != 0) {
        for (i = 0; i < path->count; i++) {
            path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
        }
    }
}

/* Finds out how deep the water is and at which height to swim. Returns SHARK_WATER_*. */
int classify_sharkigator_water_height_gap(Moby *moby, SharkigatorVars *vars) {
    float ground = probe_ground_height_under_water(&moby->pos);
    float depth;
    vars->ground_z = ground;
    depth = *vars->water_z - ground;
    vars->swim_z = ground + depth * 0.5f;
    if (depth < 0.41f)
        return SHARK_WATER_NONE;
    if (depth > 0.68f)
        return SHARK_WATER_DEEP;
    return SHARK_WATER_LOW;
}

/* Starts to wait in the way that goes with the depth of the water. `vars` is not used. */
void set_sharkigator_idle_state_from_water_height_gap(Moby *moby, SharkigatorVars *vars) {
    switch (moby->command) {
        case SHARK_WATER_DEEP:
            if (moby->next_seq != SHARK_ANIM_FLOATS) {
                MobyBlendAnimation(moby, SHARK_ANIM_FLOATS, 0, 10);
            }
            moby->state = SHARK_FLOATS;
            break;
        case SHARK_WATER_LOW:
            if (moby->next_seq != SHARK_ANIM_STANDS) {
                MobyBlendAnimation(moby, SHARK_ANIM_STANDS, 0, 10);
            }
            moby->state = SHARK_STANDS;
            break;
        case SHARK_WATER_NONE:
            if (moby->next_seq != SHARK_ANIM_LIES) {
                MobyBlendAnimation(moby, SHARK_ANIM_LIES, 0, 10);
            }
            moby->state = SHARK_LIES;
            break;
    }
}

extern char umbris_sharkigator_no_path_msg[];
extern char umbris_sharkigator_no_other_path_msg[];
extern char umbris_sharkigator_no_target_moby_msg[];
extern char umbris_sharkigator_no_point_msg[];

/* The number of a moby in umbris_mobys */
#define MOBY_NUMBER(moby) ((int)((char *)(moby) - (char *)umbris_mobys) >> 8)

/* Finds the paths, the water and the cuboid that belong to it. Returns 1 when one is missing. */
int initialize_sharkigator(Moby *moby, SharkigatorVars *vars) {
    LevelPath *bounds;
    LevelPath *detect;
    LevelCuboid *cuboids;
    LevelPath **paths;
    int number = vars->bounds_path;
    int detect_number, water, cuboid;
    if (number == -1) {
        STUB_printf(umbris_sharkigator_no_path_msg, MOBY_NUMBER(moby));
        return 1;
    }
    paths = (LevelPath **)umbris_paths;
    bounds = paths[number];
    vars->bounds = bounds;
    cache_path_segment_lengths(bounds);
    detect_number = vars->detect_path;
    if (detect_number == -1) {
        STUB_printf(umbris_sharkigator_no_other_path_msg, MOBY_NUMBER(moby));
        return 1;
    }
    detect = paths[detect_number];
    vars->detect = detect;
    cache_path_segment_lengths(detect);
    water = vars->water_moby;
    if (water == -1) {
        STUB_printf(umbris_sharkigator_no_target_moby_msg, MOBY_NUMBER(moby));
        return 1;
    }
    vars->water_z = &umbris_mobys[water].pos.z;
    moby->command = classify_sharkigator_water_height_gap(moby, vars);
    cuboids = umbris_cuboids;
    cuboid = vars->guard_cuboid;
    if (cuboid == -1) {
        STUB_printf(umbris_sharkigator_no_point_msg, MOBY_NUMBER(moby));
        return 1;
    }
    qcopy(&vars->guard_point, &cuboids[cuboid].pos);
    qcopy(&vars->start_pos, &moby->pos);
    set_sharkigator_idle_state_from_water_height_gap(moby, vars);
    vars->wander_timer = rand() % 120;
    if (rand() & 1) {
        vars->search_step = DEG(20);
    } else {
        vars->search_step = -DEG(20);
    }
    vars->lunge = 0;
    vars->info.wrench_sound = 1;
    return 0;
}

/* Chooses where to swim or walk: on if the way is free, else the first free way to one side. When there is none, or
   when it is time to rest, towards its guard point. It does not get there: it rests as soon as it faces that way.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030eee8. */
void select_sharkigator_navigation_heading(Moby *moby, SharkigatorVars *vars) {
    Vec4A probe;
    float angle;
    float turned;
    float step;

    if (vars->wander_timer == 0) {
        vars->heading = fast_atan2(vars->guard_point.f[0] - moby->pos.x, vars->guard_point.f[1] - moby->pos.y);
        return;
    }
    {
        probe.x = FastCos(moby->rot.z) * 5.2f;
        probe.y = FastSin(moby->rot.z) * 5.2f;
        *(s32 *)&probe.z = 0;
        FastVecAdd(&probe, &probe, &moby->pos);
        if (point_in_path_xy(&probe, vars->bounds->points, vars->bounds->count) &&
            !coll_line(&moby->pos, &probe, COLL_SOLID, moby, 0) && !coll_sphere(&probe, 1.5f, COLL_SOLID, moby))
            return;
        step = absolute_float(vars->search_step);
        angle = moby->rot.z;
        for (turned = 0.0f; turned < DEG(360); turned += step) {
            angle = FastAddRots(angle, vars->search_step);
            probe.x = FastCos(angle) * 5.2f;
            probe.y = FastSin(angle) * 5.2f;
            *(s32 *)&probe.z = 0;
            FastVecAdd(&probe, &probe, &moby->pos);
            if (point_in_path_xy(&probe, vars->bounds->points, vars->bounds->count) &&
                !coll_line(&moby->pos, &probe, COLL_SOLID, moby, 0) && !coll_sphere(&probe, 1.5f, COLL_SOLID, moby)) {
                vars->heading = angle;
                return;
            }
        }
    }
    vars->heading = fast_atan2(vars->guard_point.f[0] - moby->pos.x, vars->guard_point.f[1] - moby->pos.y);
}

/* Moves it by its velocity, up or down to swim_z; it falls when it is out of the water. The last three are as for
   ApproachWithVelocity. */
void advance_sharkigator_swim_movement(Moby *moby, SharkigatorVars *vars, float accel, float damping, float max_speed) {
    Vec4A pos;
    Vec4 *velocity;
    if (*vars->water_z - 0.3f < moby->pos.z) {
        vars->velocity.f[2] -= g_frame_time * 9.8f;
    }
    qcopy(&pos, &moby->pos);
    ApproachWithVelocity(&pos.z, vars->swim_z, &vars->velocity.f[2], accel, damping, max_speed);
    velocity = &vars->velocity;
    if (move_moby_with_collision_integer_radius(moby, velocity, 1.0f, 1024, 0.0f, 16)) {
        FastVecScale(velocity, velocity, 0.5f);
    }
}

/* Goes on the way it faces: faster by `accel` while it faces `heading` within `near`, slower by `braking` when it is
   off by more than `far`. Returns 1 when it goes faster. */
int update_sharkigator_horizontal_velocity_by_heading(Moby *moby, SharkigatorVars *vars, float heading, float near,
                                                      float accel, float far, float braking, float max_speed,
                                                      float min_speed) {
    float speed = vector_length_xy(&vars->velocity);
    int faces = 0;
    float off = FastDiffRots(moby->rot.z, heading);
    if (off < near) {
        speed += accel;
        faces = 1;
    } else if (far < off) {
        speed -= braking;
    }
    if (max_speed < speed) {
        speed = max_speed;
    } else if (speed < min_speed) {
        speed = min_speed;
    }
    vars->velocity.f[0] = FastCos(moby->rot.z) * speed;
    vars->velocity.f[1] = FastSin(moby->rot.z) * speed;
    return faces;
}

/* While its bite animation is between two frames, hits what its head touches. When that is the target, the
   Sharkigator itself bounces back, plays an animation and changes its state.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/002cd2b0.c, FUN_L07_0030f308. */
void handle_sharkigator_contact_attack(Moby *moby, SharkigatorVars *vars, int state, int bite_seq, int next_seq,
                                       int next_frame, int next_state, Moby *target, float first_frame,
                                       float last_frame, float push_speed, float damage, float radius) {
    Vec4A push;
    HitInfo hit;
    Vec4A head;
    float frame;
    Vec4 *velocity;

    frame = get_moby_anim_frame(moby);
    if (moby->state != state) {
        return;
    }
    if (moby->seq != bite_seq) {
        return;
    }
    if (!(first_frame < frame)) {
        return;
    }
    if (!(frame < last_frame)) {
        return;
    }
    velocity = &vars->velocity;
    vec_scale_to_length(&push, velocity, push_speed);
    push.z = 1.0f;
    make_hit_descriptor(&hit, moby, HIT_HURTS_HERO, damage, &push);
    moby_point_position(moby, 0, &head);
    if (coll_sphere_mobys(&head, radius, COLL_NO_LEVEL | COLL_SKIPS_GROUND, moby, &hit) == 0) {
        return;
    }
    if (umbris_coll_hit_moby != target) {
        return;
    }
    FastVecScale(velocity, velocity, -1.0f);
    /* KEPT: *& gives `vars` the register that retail uses */
    (*&vars)->velocity.f[2] = -(frame_scale * 0.05f);
    if (moby->next_seq != next_seq) {
        MobyBlendAnimation(moby, next_seq, next_frame, 5);
    }
    moby->state = next_state;
}

/* 1 when a ball round its head touches the target. */
int test_sharkigator_target_sphere_collision(Moby *moby, Moby *target, float radius) {
    Vec4A head;
    moby_point_position(moby, 0, &head);
    if (coll_sphere(&head, radius, COLL_NO_LEVEL | COLL_SKIPS_GROUND, moby) && umbris_coll_hit_moby == target) {
        return 1;
    }
    return 0;
}

/* 1 when another moby of its group is in one of these states. */
int test_other_group_moby_state_range(Moby *moby, int first_state, int last_state) {
    Moby *other = 0;
    if (!get_first_moby_in_group(&other, moby->group, 0, 0)) {
        if (other) {
            do {
                if (other != moby) {
                    int state = other->state;
                    if (state >= first_state) {
                        if (state <= last_state) {
                            goto found;
                        }
                    }
                }
                if (get_next_moby_in_group(&other, (void *)other, 0, 0))
                    break;
            } while (other);
        }
    }
    return 0;
found:
    return 1;
}

extern char umbris_sharkigator_init_failed_msg[];
extern char sharkigator_unexpected_init_message[];

/* What a Sharkigator does when the depth of the water changes, by [old SHARK_WATER_*][new]: one table of states and one
   of animations.
     deep to low: SHARK_STANDS         deep to none: SHARK_LIES_DOWN    low to none: SHARK_LIES_DOWN
     low to deep: SHARK_FLOATS         none to low or deep: SHARK_GETS_UP
   NO_CHANGE where both are the same.
   KEPT: declared as short, for the same code */
extern s16 l07_sharkigator_water_gap_transition_states;
extern s16 l07_sharkigator_water_gap_transition_sequences;
typedef struct WaterChangeTable {
    u8 to[3][3];
} WaterChangeTable;
#define WATER_TABLE(symbol) ((WaterChangeTable *)&(symbol))->to
#define NO_CHANGE 255

#define BITE                                                                                          \
    ((void (*)(Moby *, float, SharkigatorVars *, float, int, float, int, float, float, int, int, int, \
               Moby *))handle_sharkigator_contact_attack)

/* A Sharkigator. In deep water it chases a hero who swims, and kills them when it reaches them. In low water it walks
   to them and bites, and can be hurt. Without water it lies there. */
void SharkigatorUpdate(Moby *moby) {
    SharkigatorVars *vars;
    TargetLock target;
    Vec4A head;
    Vec4A head_offset;
    Vec4A goal;
    Vec4A step;
    Vec4A old_pos;
    int wander_over; /* wander_timer is at 0: time to rest, or to go about again */
    int inside; /* the target is in the detect path */
    int water_anim;
    int water_state; /* what to do when the water got deeper or lower, else NO_CHANGE */
    u8 old_water;
    u8 water;
    HeroMotion *hero;

    if (moby == 0) {
        return;
    }
    vars = (SharkigatorVars *)moby->pvars;
    if (vars == 0) {
        return;
    }
    apply_big_head_cheat((void *)moby, 0, &vars->scale, 2.2f);
    if (moby->state == SHARK_STARTS) {
        if (initialize_sharkigator(moby, vars)) {
            STUB_printf(umbris_sharkigator_init_failed_msg, MOBY_NUMBER(moby));
            DeleteMoby(moby);
            return;
        }
        goto end;
    }
    FindNearestTargetMoby(moby, 30.0f, &target);
    handle_sharkigator_hit(moby, vars, &vars->info);
    StepColorFade(moby, &vars->color_fade);
    wander_over = fast_dec_timer(&vars->wander_timer) != 0;
    /* BUG: tests for 0, but -1 means no path (see initialize_sharkigator). */
    if (vars->bounds_path != 0 && moby->state >= SHARK_STANDS) {
        LevelPath *detect = vars->detect;
        inside = point_in_path_xy(&target.pos, detect->points, detect->count) != 0;
    } else {
        LevelPath *detect = vars->detect;
        /* in the water it only looks for the hero themselves, not for a Decoy */
        hero = &g_hero.motion;
        inside = point_in_path_xy(&hero->pos, detect->points, detect->count) != 0;
        if (vec_distance_xy(&moby->pos, &hero->pos) < 30.0f) {
            target.moby = HERO_OF_POS(hero)->moby;
            qcopy(&target.pos, &hero->pos);
            qcopy(&target.rot, &hero->rot);
            qcopy(&target.ground_point, &hero->near_ground_point);
            qcopy(&target.body_point, &hero->body_center);
            target.result = LOCK_HERO;
        } else {
            target.moby = 0;
            qzero(&target.pos);
            qzero(&target.rot);
            qzero(&target.body_point);
            qzero(&target.ground_point);
            target.result = LOCK_NONE;
        }
    }
    if (vars->bounds_path != 0) { /* the result is not used */
        LevelPath *bounds = vars->bounds;
        point_in_path_xy(&moby->pos, bounds->points, bounds->count);
    }
    old_water = moby->command;
    water_state = NO_CHANGE;
    water_anim = NO_CHANGE;
    moby->command = classify_sharkigator_water_height_gap(moby, vars);
    water = moby->command;
    if (old_water != water) {
        water_state = WATER_TABLE(l07_sharkigator_water_gap_transition_states)[old_water][water];
        water_anim = WATER_TABLE(l07_sharkigator_water_gap_transition_sequences)[old_water][water];
    }
    moby_point_position(moby, 0, &head);
    /* its head is in the water: splashes and ripples, larger when it is thrown */
    if (coll_sphere(&head, 0.8f, COLL_NO_LEVEL, moby) != 0 && CollType() == GROUND_WATER) {
        float height;
        float radius;
        height = *vars->water_z;
        height -= vars->ground_z;
        height *= 0.5f;
        if (height < absolute_float(moby->pos.z - head.z)) {
            height = (*vars->water_z - vars->ground_z) * 0.5f;
        } else {
            height = absolute_float(moby->pos.z - head.z);
        }
        if (vars->velocity.f[2] < 0.0f) {
            height = -height;
        }
        if (moby->state == SHARK_DIES || moby->state == SHARK_IS_THROWN) {
            height += height;
        }
        if (0.5f < vec_distance_xy(&moby->pos, &umbris_coll_hit_point)) {
            radius = vec_distance_xy(&moby->pos, &umbris_coll_hit_point);
            radius += radius;
        } else {
            radius = 1.0f;
        }
        /* BUG: only a Sharkigator with a save_id below 45 ever splashes. */
        if (umbris_frame_count % 45 == (s16)moby->save_id && random_integer_below(2) == 0) {
            pool_splash(umbris_pool_draw_tiles, umbris_pool_draw_count, 1, moby->pos.x, moby->pos.y, radius, height);
        }
        if (umbris_frame_count % ((rand() & 7) + 20) == 0) {
            float ripple = random_float_between(1.5f, 2.4f);
            head.x += random_float_between(-0.15f, 0.15f);
            head.y += random_float_between(-0.15f, 0.15f);
            head.z = resolve_camera_surface_height(&umbris_coll_hit_point, 0);
            spawn_ripple_particle(&head, 0, -1, ripple, 5250.0f);
        }
    }
    if (1.0f <= vars->lunge) {
        /* it has caught them. KEPT: neither qcopy nor g_hero.motion.pos.q */
        *(VecQuad *)&g_hero.motion.pos.i[0] = *(VecQuad *)&moby->pos;
    }

    switch (moby->state) {
        case SHARK_STARTS:
            STUB_printf(sharkigator_unexpected_init_message);
            goto end;
        /* Floats until the hero swims in its path and no other one of its group is after them. From time to time it
           swims about. */
        case SHARK_FLOATS:
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != SHARK_ANIM_FLOATS) {
                MobyBlendAnimation(moby, SHARK_ANIM_FLOATS, 0, 10);
            }
            if (inside && target.moby != 0 && target.moby == g_hero.moby &&
                !test_other_group_moby_state_range(moby, SHARK_CHASES, SHARK_SWIMS_OFF)) {
                if (moby->next_seq != SHARK_ANIM_SWIMS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
                }
                moby->state = SHARK_CHASES;
            }
            if (target.moby != 0 && target.moby == g_hero.moby &&
                test_sharkigator_target_sphere_collision(moby, target.moby, 1.5f)) {
                /* BUG: here and in SHARK_SWIMS lunge_start is not set as in SHARK_CHASES. The lunge starts where the
                   last one did, or at the origin of the level, where the Sharkigator is deleted. */
                if (moby->next_seq != SHARK_ANIM_LUNGES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_LUNGES, 0, 2);
                }
                moby->state = SHARK_LUNGES;
            } else if (wander_over) {
                if (moby->next_seq != SHARK_ANIM_SWIMS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
                }
                vars->wander_timer = rand() % 200 + 300;
                vars->heading = random_angle_radians();
                moby->state = SHARK_SWIMS;
            }
            FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.95f - 1.0f) + 1.0f);
            advance_sharkigator_swim_movement(moby, vars, g_frame_time_sq * 15.0f, g_frame_time_sq * 50.0f,
                                              g_frame_time * 8.0f);
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        /* Swims about. Floats again when the time is over; chases and lunges as when it floats. */
        case SHARK_SWIMS:
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != SHARK_ANIM_SWIMS) {
                MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
            }
            if (inside && target.moby != 0 && target.moby == g_hero.moby) {
                if (!test_other_group_moby_state_range(moby, SHARK_CHASES, SHARK_SWIMS_OFF)) {
                    if (moby->next_seq != SHARK_ANIM_SWIMS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
                    }
                    moby->state = SHARK_CHASES;
                }
            } else {
                float turn = DEG(100);
                float damping = DEG(260);
                MobySpringTurn(moby, vars->heading, &vars->turn_speed, g_frame_time_sq * turn,
                               g_frame_time_sq * damping, g_frame_time * turn);
                moby->rot.y = SpringTurn(moby->rot.y, 0.0f, &vars->pitch_speed, g_frame_time_sq * turn,
                                         g_frame_time_sq * damping, g_frame_time * turn);
                if (wander_over && is_point_in_cuboid(&moby->pos, vars->guard_cuboid)) {
                    if (moby->next_seq != SHARK_ANIM_FLOATS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_FLOATS, 0, 10);
                    }
                    vars->wander_timer = rand() % 120 + 60;
                    moby->state = SHARK_FLOATS;
                }
            }
            select_sharkigator_navigation_heading(moby, vars);
            if (update_sharkigator_horizontal_velocity_by_heading(
                    moby, vars, vars->heading, DEG(12), g_frame_time_sq * 6.0f, DEG(30), g_frame_time_sq * 4.0f,
                    g_frame_time * 7.0f, g_frame_time * 3.0f) &&
                wander_over) {
                if (moby->next_seq != SHARK_ANIM_FLOATS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_FLOATS, 0, 10);
                }
                vars->wander_timer = rand() % 120 + 60;
                moby->state = SHARK_FLOATS;
            }
            if (target.moby != 0 && target.moby == g_hero.moby &&
                test_sharkigator_target_sphere_collision(moby, target.moby, 1.5f)) {
                if (moby->next_seq != SHARK_ANIM_LUNGES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_LUNGES, 0, 2);
                }
                moby->state = SHARK_LUNGES;
            }
            advance_sharkigator_swim_movement(moby, vars, g_frame_time_sq * 15.0f, g_frame_time_sq * 50.0f,
                                              g_frame_time * 8.0f);
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        /* Swims at the hero, slower near them, and lunges within 3. */
        case SHARK_CHASES: {
            float yaw;
            float pitch;
            int close = 1;
            float turn = DEG(720);
            float three = 3.0f;
            float zero = 0.0f;
            yaw = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_speed, g_frame_time_sq * turn, g_frame_time_sq * zero,
                           g_frame_time * turn);
            pitch = vec_distance_xy(&moby->pos, &target.pos);
            pitch = fast_atan2(pitch, target.pos.f[2] - moby->pos.z);
            moby->rot.y = SpringTurn(moby->rot.y, -pitch, &vars->pitch_speed, g_frame_time_sq * turn,
                                     g_frame_time_sq * zero, g_frame_time * turn);
            if (!(vec_distance_xy(&moby->pos, &g_hero.motion.pos) < three)) {
                close = 0;
            }
            if (close) {
                FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.9f - 1.0f) + 1.0f);
            }
            if (update_sharkigator_horizontal_velocity_by_heading(moby, vars, yaw, DEG(12), g_frame_time_sq * 20.0f,
                                                                  DEG(30), g_frame_time_sq * three,
                                                                  g_frame_time * 20.0f, g_frame_time * 5.0f) &&
                close) {
                if (moby->next_seq != SHARK_ANIM_LUNGES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_LUNGES, 4, 2);
                }
                /* BUG: nothing sets this back when it does not catch the hero. */
                moby->collision = 0;
                moby->state = SHARK_LUNGES;
                vars->lunge = zero;
                qcopy(&vars->lunge_start, &moby->pos);
            }
            vars->swim_z = target.pos.f[2] - 0.25f;
            advance_sharkigator_swim_movement(moby, vars, g_frame_time_sq * 38.0f, g_frame_time_sq * 0.0f,
                                              g_frame_time * 38.0f);
            /* gives up when they leave the path or stand on the ground: frames_off_ground counts while they swim too */
            if (!inside || g_hero.frames_off_ground.s == 0) {
                if (moby->next_seq != SHARK_ANIM_SWIMS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
                }
                moby->state = SHARK_SWIMS;
            }
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        }
        /* Its head goes to the hero in about 36 frames. When it is there they die. */
        case SHARK_LUNGES: {
            float yaw;
            Vec4f *pos;
            Vec4 *start;
            float whole;
            moby_point_position(moby, 0, &head);
            pos = &moby->pos;
            FastVecSub(&head_offset, &head, pos);
            yaw = fast_atan2(target.pos.f[0] - head.x, target.pos.f[1] - head.y);
            MobySpringTurn(moby, yaw, &vars->turn_speed, g_frame_time_sq * DEG(720), g_frame_time_sq * 0.0f,
                           g_frame_time * DEG(720));
            moby->rot.y *= frame_scale * 0.7f;
            vars->lunge += 0.028f;
            qcopy(&old_pos, pos);
            FastVecSub(&goal, &target.pos, &head_offset);
            start = &vars->lunge_start;
            FastVecSub(&step, &goal, start);
            whole = 1.0f;
            FastVecScale(&step, &step, vars->lunge < whole ? vars->lunge : whole);
            FastVecAdd(pos, &step, start);
            Profile_Mark(&old_pos, pos);
            Profile_Mark(start, pos);
            FastVecSub(&vars->velocity, pos, &old_pos);
            if (whole <= vars->lunge) {
                Hero *g = &g_hero;
                g->health.hp = 0;
                HeroEnterMoveState(HERO_STATE_DYING, 1);
                g->moby->collision_disable = -1;
                g->hide_hero = 1;
                moby->state = SHARK_SWIMS_OFF;
            } else {
                vars->heading = yaw;
            }
            /* once it lunges, it gives up only when they have left the path and stand on the ground */
            if (inside || g_hero.frames_off_ground.s != 0) {
                goto end;
            }
            vars->lunge = 0;
            if (moby->next_seq != SHARK_ANIM_SWIMS) {
                MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
            }
            moby->state = SHARK_SWIMS;
            goto end;
        }
        /* Swims about with the hero, whose place is that of the Sharkigator (see above the switch). */
        case SHARK_SWIMS_OFF: {
            float max_speed = 7.0f;
            float half_turn = DEG(180);
            float quarter_turn = DEG(90);
            select_sharkigator_navigation_heading(moby, vars);
            update_sharkigator_horizontal_velocity_by_heading(moby, vars, vars->heading, DEG(12),
                                                              g_frame_time_sq * 6.0f, DEG(30), g_frame_time_sq * 4.0f,
                                                              g_frame_time * max_speed, g_frame_time * 3.0f);
            advance_sharkigator_swim_movement(moby, vars, g_frame_time_sq * 12.0f, g_frame_time_sq * 50.0f,
                                              g_frame_time * max_speed);
            MobySpringTurn(moby, vars->heading, &vars->turn_speed, g_frame_time_sq * quarter_turn,
                           g_frame_time_sq * half_turn, g_frame_time * half_turn);
            moby->rot.y = SpringTurn(moby->rot.y, 0.0f, &vars->pitch_speed, g_frame_time_sq * quarter_turn,
                                     g_frame_time_sq * half_turn, g_frame_time * half_turn);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != SHARK_ANIM_SWIMS) {
                MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, 10);
            }
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        }
        /* Stands in low water. Walks to a target in its path, or walks about from time to time. */
        case SHARK_STANDS:
            if (inside) {
                if (moby->next_seq != SHARK_ANIM_WALKS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_WALKS, 0, 10);
                }
                moby->state = SHARK_WALKS_TO_HERO;
            } else if (wander_over) {
                if (moby->next_seq != SHARK_ANIM_WALKS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_WALKS, 0, 10);
                }
                vars->wander_timer = rand() % 200 + 300;
                vars->heading = random_angle_radians();
                moby->state = SHARK_WALKS;
            }
            FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.95f - 1.0f) + 1.0f);
            vars->velocity.f[2] -= g_frame_time * 9.8f;
            if (move_moby_with_collision_integer_radius(moby, &vars->velocity, 1.0f, 1024, 0.0f, 16)) {
                FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
            }
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        /* Walks about, and stands when the time is over. */
        case SHARK_WALKS:
            if (inside) {
                if (moby->next_seq != SHARK_ANIM_WALKS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_WALKS, 0, 10);
                }
                moby->state = SHARK_WALKS_TO_HERO;
            } else {
                float turn = DEG(45);
                float damping = DEG(90);
                MobySpringTurn(moby, vars->heading, &vars->turn_speed, g_frame_time_sq * turn,
                               g_frame_time_sq * damping, g_frame_time * turn);
                moby->rot.y = SpringTurn(moby->rot.y, 0.0f, &vars->pitch_speed, g_frame_time_sq * turn,
                                         g_frame_time_sq * damping, g_frame_time * turn);
                if (wander_over && is_point_in_cuboid(&moby->pos, vars->guard_cuboid)) {
                    if (moby->next_seq != SHARK_ANIM_STANDS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_STANDS, 0, 10);
                    }
                    vars->wander_timer = rand() % 120 + 60;
                    moby->state = SHARK_STANDS;
                }
            }
            select_sharkigator_navigation_heading(moby, vars);
            if (update_sharkigator_horizontal_velocity_by_heading(moby, vars, vars->heading, DEG(20),
                                                                  g_frame_time_sq * 3.0f, DEG(60),
                                                                  g_frame_time_sq * 9.0f, g_frame_time, g_frame_time) &&
                wander_over) {
                if (moby->next_seq != SHARK_ANIM_STANDS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_STANDS, 0, 10);
                }
                vars->wander_timer = rand() % 120 + 60;
                moby->state = SHARK_STANDS;
            }
            vars->velocity.f[2] -= g_frame_time * 9.8f;
            if (move_moby_with_collision_integer_radius(moby, &vars->velocity, 1.0f, 1024, 0.0f, 16)) {
                FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
            }
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        /* Walks to the target and bites within 1.9. Walks about when the target leaves its path or the animation is
           over. */
        case SHARK_WALKS_TO_HERO:
        case SHARK_BITES: {
            float yaw;
            float quarter_turn = DEG(90);
            yaw = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_speed, g_frame_time_sq * DEG(45), g_frame_time_sq * quarter_turn,
                           g_frame_time * DEG(45));
            if (update_sharkigator_horizontal_velocity_by_heading(moby, vars, yaw, DEG(30), g_frame_time_sq * 4.0f,
                                                                  quarter_turn, g_frame_time_sq * 9.0f,
                                                                  g_frame_time * 1.5f, g_frame_time) &&
                vec_distance_xy(&moby->pos, &target.pos) < 1.9f && moby->state != SHARK_BITES) {
                if (moby->next_seq != SHARK_ANIM_BITES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_BITES, 0, 2);
                }
                moby->state = SHARK_BITES;
            }
            vars->velocity.f[2] -= g_frame_time * 9.8f;
            if (move_moby_with_collision_integer_radius(moby, &vars->velocity, 1.0f, 1024, 0.0f, 16)) {
                FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
            }
            vars->info.look_range = truncate_float_to_s32(8.0f);
            vars->info.look_height = truncate_float_to_s32(9.6f);
            if (!inside) {
                if (moby->next_seq != SHARK_ANIM_WALKS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_WALKS, 0, 10);
                }
                moby->state = SHARK_WALKS;
            }
            /* From frame 17 to 20 of the bite, in SHARK_BITES: a push of 1, damage 1, within 1 of its head. When it
               hits, it goes on with frame 4 of its walk, in SHARK_AFTER_BITE. */
            BITE(moby, 17.0f, vars, 20.0f, SHARK_BITES, 1.0f, SHARK_ANIM_BITES, 1.0f, 1.0f, SHARK_ANIM_WALKS, 4,
                 SHARK_AFTER_BITE, target.moby);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != SHARK_ANIM_WALKS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_WALKS, 0, 10);
                }
                vars->wander_timer = rand() % 200 + 300;
                moby->state = SHARK_WALKS;
            }
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        }
        /* After the animation it stands. */
        case SHARK_AFTER_BITE:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = SHARK_STANDS;
            }
            goto end;
        /* When it lands, the water decides what it does next. */
        case SHARK_IS_THROWN:
            if (step_moby_motion(moby, &vars->knockback) & KNOCK_HIT_GROUND) {
                set_sharkigator_idle_state_from_water_height_gap(moby, vars);
            }
            goto end;
        /* After the animation the water decides what it does next. */
        case SHARK_IS_HURT:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                set_sharkigator_idle_state_from_water_height_gap(moby, vars);
            }
            goto end;
        case SHARK_DIES:
            /* its animation is over, and it is on the ground or at a wall: KNOCK_TOUCHES is the same bit as
               MOBY_ANIM_LOOPED */
            if (step_moby_motion(moby, &vars->knockback) & (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                spawn_explosion(moby, &vars->velocity, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, -1, 7.0f, 0, 1,
                                -1, 0);
                DeleteMoby(moby);
                return;
            }
            goto end;
        /* The water went away: it falls to the ground. */
        case SHARK_LIES_DOWN:
            FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.95f - 1.0f) + 1.0f);
            vars->velocity.f[2] -= g_frame_time * 9.8f;
            move_moby_with_collision_integer_radius(moby, &vars->velocity, 1.0f, 1024, 0.0f, 16);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                set_sharkigator_idle_state_from_water_height_gap(moby, vars);
            }
            goto end;
        /* Lies there until the water comes back. */
        case SHARK_LIES:
            FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.95f - 1.0f) + 1.0f);
            vars->velocity.f[2] -= g_frame_time * 9.8f;
            move_moby_with_collision_integer_radius(moby, &vars->velocity, 1.0f, 1024, 0.0f, 16);
            if (water_state != NO_CHANGE) {
                if (moby->next_seq != water_anim) {
                    MobyBlendAnimation(moby, water_anim, 0, 6);
                }
                moby->state = water_state;
            }
            goto end;
        /* After the animation the water decides what it does next. */
        case SHARK_GETS_UP:
            FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.95f - 1.0f) + 1.0f);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                set_sharkigator_idle_state_from_water_height_gap(moby, vars);
            }
            goto end;
        default:
            goto end;
    }
end:
    /* out of the level */
    if (moby->pos.x < 2.0f || 1021.0f < moby->pos.x || moby->pos.y < 2.0f || 1021.0f < moby->pos.y ||
        moby->pos.z < 2.0f || 1021.0f < moby->pos.z) {
        DeleteMoby(moby);
    }
}

/* ---- Bridges over the pits ---- */

#define PLATE_LOWEST 15.0f /* how far below the height where it floats a plate falls */
#define PLATE_MAX_TILT DEG(30)

/* A plate of a bridge. The middle one, when the Snagglebeast is on it, makes the whole bridge fall, and the boss with
   it. Later the plates come up again and float on the liquid, where the hero can stand on them. */
void bridge_plate_update(Moby *moby) {
    Vec4A unused;
    Vec4A step;
    Vec4A old_rot;
    Vec4A hero_offset;
    Vec4A rot_before;
    Vec4A pos_before;
    Vec4A hero_goal;
    BridgePlateVars *vars = (BridgePlateVars *)moby->pvars;
    Moby *boss = 0;
    SnagglebeastVars *boss_vars = 0;

    qcopy(&unused, &moby->pos);
    FastVecScale(&step, &moby->pos, -1.0f);
    qcopy(&old_rot, &moby->rot);
    if (vars->boss != -1) {
        boss = (Moby *)((char *)umbris_mobys + (vars->boss << 8));
        boss_vars = (SnagglebeastVars *)boss->pvars;
    }
    if (moby->command == PLATE_MUST_FALL) {
        moby->state = PLATE_SHAKES;
        moby->command = PLATE_IS_FALLING;
        vars->timer = vars->delay;
    }
    switch (moby->state) {
        case PLATE_STARTS:
            *(s32 *)&vars->info.health = 0;
            vars->info.max_health = 0;
            vars->info.weight = WEIGHT_OF_PLATFORM;
            vars->info.flags = MOBY_INFO_NO_WALK_GROUND | 4 | MOBY_INFO_LEDGE;
            if (rand() & 1) { /* so that they do not all look the same */
                moby->rot.z = FastAddRots(moby->rot.z, DEG(180));
            }
            vars->start_rot_x = moby->rot.x;
            vars->start_rot_y = moby->rot.y;
            vars->splash_timer = -1;
            moby->state = PLATE_RESTS;
            moby->command = PLATE_NO_COMMAND;
            if (moby->mission != MISSION_NONE &&
                saved_mission_state[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                moby->pos.z -= 5.0f;
                if (vars->floats != 0) {
                    moby->state = PLATE_FLOATS;
                } else {
                    DeleteMoby(moby);
                    return;
                }
            }
            break;
        case PLATE_RESTS:
            if (moby->command == PLATE_IS_LOADED) {
                float size;
                /* BUG: nothing counts the timer here, so the plate leans once and does not shake. */
                if (vars->timer == 0)
                    vars->timer = rand() % 10;
                if (vars->is_middle != 0)
                    set_group_command(moby->group, PLATE_MUST_FALL);
                size = DEG(1);
                moby->rot.x =
                    FastAddRots(vars->start_rot_x, FastSin(normalize_angle(IntToFloat(vars->timer) * 0.75f)) * size);
                moby->rot.y =
                    FastAddRots(vars->start_rot_y, FastCos(normalize_angle(IntToFloat(vars->timer) * 0.89f)) * size);
            }
            break;
        case PLATE_SHAKES: {
            float size = DEG(1);
            moby->rot.x =
                FastAddRots(vars->start_rot_x, FastSin(normalize_angle(IntToFloat(vars->timer) * 0.75f)) * size);
            moby->rot.y =
                FastAddRots(vars->start_rot_y, FastCos(normalize_angle(IntToFloat(vars->timer) * 0.89f)) * size);
            if (fast_dec_timer(&vars->timer) != 0) {
                if (vars->is_middle != 0) {
                    boss_vars->pit = vars->pit;
                    boss->state = SNAGGLEBEAST_STARTS_FALL;
                }
                moby->state = PLATE_FALLS;
            }
            break;
        }
        case PLATE_FALLS: {
            float turn = (DEG(80) - moby->rot.x) * 0.05f;
            moby->rot.x = moby->rot.x + turn;
            moby->pos.z -= FastSin(turn) * 3.1f;
            vars->speed -= vars->gravity * g_frame_time_sq;
            moby->pos.z += vars->speed;
            if (moby->pos.z < vars->float_z - PLATE_LOWEST) {
                if (vars->floats != 0) {
                    vars->speed = 0;
                    moby->state = PLATE_WAITS_BELOW;
                } else {
                    DeleteMoby(moby);
                    return;
                }
            }
            break;
        }
        case PLATE_WAITS_BELOW:
            if (boss_vars->unk_EF >= 2 || boss->state < SNAGGLEBEAST_STARTS_FALL) {
                vars->speed = random_float_between(g_frame_time, g_frame_time * 4.0f);
                vars->wave_x = random_angle_radians();
                vars->wave_y = random_angle_radians();
                moby->state = PLATE_FLOATS;
                moby->rot.x = 0;
                moby->rot.y = 0;
                vars->timer = 0;
            }
            break;
        case PLATE_FLOATS: {
            float next_z = moby->pos.z + vars->speed;
            float surface = vars->float_z;
            float goal_x;
            float goal_y;
            float size;
            if (g_hero.air_frames.s == 0 && g_hero.ground_moby == moby) {
                if (vars->timer == 0)
                    Moby_PlaySound(0, 0, moby);
                if (vars->timer < scale_ticks(90))
                    vars->timer = scale_ticks(90);
            }
            if (vars->timer != 0) { /* sinks slowly under the hero */
                if (vars->float_z - 2.6f < moby->pos.z) {
                    vars->speed = -(g_frame_time * 0.25f);
                } else {
                    vars->speed = 0;
                }
            } else {
                if (next_z < surface) {
                    float lift = (surface - next_z) * 0.2f;
                    if (0.9f < lift) {
                        lift = 0.9f;
                    } else if (lift < -0.9f) {
                        lift = -0.9f;
                    }
                    vars->speed += lift;
                }
                vars->speed -= g_frame_time_sq * 9.8f;
                if (g_frame_time * 5.0f < vars->speed)
                    vars->speed = g_frame_time * 5.0f;
            }
            moby->pos.z += vars->speed;
            size = 0.02f;
            /* BUG: wave_y does not go on by 0.017, but gets that much ahead of wave_x. */
            vars->wave_y = FastAddRots(vars->wave_x = FastAddRots(vars->wave_x, 0.01f), 0.017f);
            goal_x = FastSin(vars->wave_x) * size;
            goal_y = FastSin(vars->wave_y) * size;
            if (vars->timer != 0) {
                float along_x;
                float along_y;
                fast_dec_timer(&vars->timer);
                FastVecSub(&hero_offset, &g_hero.motion.pos, &moby->pos);
                along_x = FastVecDot(&hero_offset, &moby->rot_row0);
                along_y = FastVecDot(&hero_offset, &moby->rot_row1);
                along_x = along_x * 0.03f;
                /* BUG: both go into the turn about x; goal_y is what along_x was meant for (assumed). */
                goal_x = FastAddRots(FastAddRots(goal_x, along_y * -0.03f), along_x);
                rot_before = *(Vec4A *)&moby->rot;
                pos_before = *(Vec4A *)&moby->pos;
                /* BUG: the plate has not turned yet, both angles are the same: only its height moves the hero. */
                reorient_position_about_pivot(&g_hero.motion.pos, &hero_goal, &moby->pos, &rot_before, &moby->rot);
                FastVecSub(&g_hero.motion.platform_delta, &hero_goal, &g_hero.motion.pos);
                g_hero.motion.platform_delta.f[2] += moby->pos.z - pos_before.z;
            }
            step_angle_toward_target(&moby->rot.x, 0, goal_x, g_frame_time * DEG(10));
            step_angle_toward_target(&moby->rot.y, 0, goal_y, g_frame_time * DEG(10));
            if (moby->rot.x > PLATE_MAX_TILT)
                moby->rot.x = PLATE_MAX_TILT;
            if (moby->rot.x < -PLATE_MAX_TILT)
                moby->rot.x = -PLATE_MAX_TILT;
            if (moby->rot.y > PLATE_MAX_TILT)
                moby->rot.y = PLATE_MAX_TILT;
            if (moby->rot.y < -PLATE_MAX_TILT)
                moby->rot.y = -PLATE_MAX_TILT;
            break;
        }
    }
    if (moby->state == PLATE_FLOATS && fast_dec_timer(&vars->splash_timer) != 0) {
        if ((vars->last_z >= vars->float_z && moby->pos.z < vars->float_z) ||
            (vars->last_z <= vars->float_z && vars->float_z < moby->pos.z)) {
            int random;
            int frames;
            Moby_PlaySound(0, 0, moby);
            random = rand();
            frames = scale_ticks(20);
            vars->splash_timer = random % frames + scale_ticks(20);
        }
    }
    vars->last_z = moby->pos.z;
    FastVecAdd(&step, &step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
}

/* ---- Falling boards ---- */

#define FALLING_BOARD_CLASS MOBY_CLASS_UMBRIS_FALLING_BOARD

enum FallingBoardState {
    BOARD_STARTS = 0,
    BOARD_RESTS = 1,
    BOARD_SHAKES = 2,
    BOARD_FALLS = 3,
    BOARD_STATE_4 = 4 /* does nothing */
};

/* A piece of a way that falls when the hero steps on it (FALLING_BOARD_CLASS) */
typedef struct FallingBoardVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s16 shake_timer; /* 0xA0 */
    s16 sound; /* 0xA2 of its class, when it starts to shake; -1 none */
    f32 fall_speed; /* 0xA4 per frame */
    f32 start_rot_x; /* 0xA8 only written */
    f32 start_rot_y; /* 0xAC */
} FallingBoardVars;

/* Shakes for half a second under the hero, then falls. Each lies a little crooked, up to 2 degrees, but jumps almost
   level when it starts to shake. */
void falling_board_update(Moby *moby) {
    FallingBoardVars *vars;
    Vec4A old_pos;
    Vec4A step;
    float turn;
    float gravity;
    if (moby == 0)
        return;
    vars = (FallingBoardVars *)moby->pvars;
    if (vars == 0)
        return;
    qcopy(&old_pos, &moby->pos);
    switch (moby->state) {
        case BOARD_STARTS:
            *(s32 *)&vars->info.health = 0;
            vars->info.max_health = 0;
            vars->info.weight = WEIGHT_OF_PLATFORM;
            vars->info.flags = MOBY_INFO_NO_WALK_GROUND | 4 | MOBY_INFO_LEDGE;
            set_moby_color(moby, 80, 64, 16);
            moby->rot.x += random_float_between(-DEG(2), DEG(2));
            moby->rot.y += random_float_between(-DEG(2), DEG(2));
            moby->pos.z += random_float_between(-0.02f, 0.02f);
            moby->state = BOARD_RESTS;
            break;
        case BOARD_RESTS:
            if (is_hero_on_moby(moby)) {
                vars->start_rot_x = moby->rot.x;
                vars->start_rot_y = moby->rot.y;
                vars->shake_timer = scale_ticks(30);
                if (vars->sound != -1)
                    Moby_PlaySound(vars->sound, 0, moby);
                moby->state = BOARD_SHAKES;
            }
            break;
        case BOARD_SHAKES:
            moby->rot.x = FastSin(normalize_angle(IntToFloat(vars->shake_timer) * 0.75f)) * DEG_TO_RAD;
            {
                float wave = FastCos(normalize_angle(IntToFloat(vars->shake_timer) * 0.89f));
                float scale = frame_scale;
                moby->rot.y = wave * DEG_TO_RAD;
                moby->pos.z -= scale * 0.002f;
            }
            if (FastDecTimer(&vars->shake_timer)) {
                vars->fall_speed = frame_scale * 0.002f;
                moby->state = BOARD_FALLS;
            }
            break;
        case BOARD_FALLS:
            turn = (DEG(80) - moby->rot.x) * 0.05f;
            moby->rot.x += turn;
            turn = FastSin(turn);
            gravity = g_frame_time_sq * 9.8f;
            moby->pos.z -= turn + turn;
            vars->fall_speed += gravity;
            moby->pos.z -= vars->fall_speed;
            if (moby->pos.z < 2.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
        case BOARD_STATE_4:
            break;
    }
    FastVecSub(&step, &moby->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &step, &moby->rot, &moby->rot);
}

/* ---- Attacks of the Snagglebeast ---- */

extern PointLight umbris_point_lights[];

#define LIGHT_KEEPS -1 /* as an argument of configure_timed_point_light: do not change this */
#define COLOR_TO_LIGHT 0.0078125f /* 128 of a colour is a full light */

/* Gives the Snagglebeast its light, or changes it. There is one, for all its attacks: another attack (`owner`) takes it
   over at once, and the same one only makes it stay a little shorter than new. Colours are alpha, blue, green, red. */
void configure_timed_point_light(void *moby_, void *vars_, short owner, void *pos, short duration, unsigned int color,
                                 int end_color, float radius) {
    Moby *moby = (Moby *)moby_;
    SnagglebeastVars *vars = (SnagglebeastVars *)vars_;
    Vec4A place;
    PointLight *light;
    int hold;
    if (pos == 0) {
        qcopy(&place, &moby->pos);
    } else {
        qcopy(&place, pos);
    }
    if (vars->light_slot == -1) {
        if (duration > 0) {
            if (radius == (float)LIGHT_KEEPS) {
                radius = 15.0f;
            }
            if ((int)color == LIGHT_KEEPS) {
                color = 0x80004080U;
            }
            if (end_color == LIGHT_KEEPS) {
                end_color = 0;
            }
            vars->light_slot = allocate_packed_color_point_light_slot(&place, radius, 0.0f, color);
            vars->light_timer = 0;
        }
    }
    if (vars->light_slot != -1) {
        light = &umbris_point_lights[vars->light_slot];
        if (vars->light_owner == owner && (owner == LIGHT_KEEPS || vars->light_timer == 0) ||
            vars->light_owner != owner) {
            if (duration != LIGHT_KEEPS) {
                vars->light_timer = duration;
                vars->light_duration = duration;
            }
            if (radius != (float)LIGHT_KEEPS) {
                light->pos.w = radius;
            }
        } else {
            if (duration != LIGHT_KEEPS) {
                /* where it has its full colour, see update_timed_point_light_color */
                hold = vars->light_duration * 7 / 8;
                if (!(hold < vars->light_timer)) {
                    vars->light_timer = hold;
                }
                if (radius != (float)LIGHT_KEEPS) {
                    light->pos.w = radius;
                }
            } else if (radius != (float)LIGHT_KEEPS) {
                light->pos.w = radius;
            }
        }
        if ((int)color != LIGHT_KEEPS) {
            vars->light_color = color;
            light->red = IntToFloat(color & 0xFF) * COLOR_TO_LIGHT;
            light->green = IntToFloat(((int)color >> 8) & 0xFF) * COLOR_TO_LIGHT;
            light->blue = IntToFloat(((int)color >> 16) & 0xFF) * COLOR_TO_LIGHT;
        }
        if (end_color != LIGHT_KEEPS) {
            vars->light_end_color = end_color;
        }
        if (pos != 0) {
            qcopy(&light->pos, pos);
        }
        if (owner != LIGHT_KEEPS) {
            vars->light_owner = owner;
        }
    }
}

/* Shakes the camera for 20 frames, less the further away the moby is, and not at all from 80 on. */
void camera_shake_by_distance(Moby *moby) {
    float distance = fast_vec_dist(&moby->pos, umbris_camera_pos);
    CameraSystem *camera;
    if (distance > 80.0f)
        distance = 80.0f;
    camera = CAMERA_OF_POS(umbris_camera_pos);
    camera->shake[0].frames = 20;
    camera->shake[0].amplitude = ((80.0f - distance) / 80.0f) * 0.1f;
}

/* Lets the light of the Snagglebeast come up in the first eighth of its time, then go over to its end colour. */
void update_timed_point_light_color(SnagglebeastVars *vars) {
    int hold;
    float left;
    int color;
    PointLight *light;
    if (FastDecTimer(&vars->light_timer)) {
        if (vars->light_slot != -1) {
            release_point_light_slot(vars->light_slot);
            vars->light_slot = -1;
            vars->light_owner = -1;
        }
    } else if (vars->light_slot != -1) {
        hold = (vars->light_duration * 7) / 8;
        if (hold < vars->light_timer) {
            left = IntToFloat(vars->light_timer - hold);
            left /= IntToFloat(vars->light_duration - hold);
            color = FastTweenColor(0, vars->light_color, 1.0f - left);
        } else {
            left = IntToFloat(vars->light_timer);
            left /= IntToFloat(hold);
            color = FastTweenColor(vars->light_color, vars->light_end_color, 1.0f - left);
        }
        light = &umbris_point_lights[vars->light_slot];
        light->red = IntToFloat(color & 0xFF) * COLOR_TO_LIGHT;
        light->green = IntToFloat((color >> 8) & 0xFF) * COLOR_TO_LIGHT;
        light->blue = IntToFloat((color >> 16) & 0xFF) * COLOR_TO_LIGHT;
    }
}

#define BALLS_THROWN 21
#define LIGHT_OF_BALLS 0 /* SnagglebeastVars.light_owner */

/* SNAGGLEBEAST_THROWS: throws a ball at a place every 9 ticks, from one hand after the other. Returns the next
   state. */
int throw_snagglebeast_glow_balls(void *moby_, SnagglebeastVars *vars, float *target) {
    Moby *moby = moby_;
    Vec4A hand;
    Vec4A velocity;
    if (fast_dec_timer(&vars->phase_timer)) {
        moby_point_position(moby, vars->phase & 1, &hand);
        /* straight at the target, but never upwards, and a little above it. As if it were at most 10.7 away, so for one
           further off it is steeper and falls short. */
        FastVecSub(&velocity, target, &hand);
        clamp_vec_length_xy(10.7f, &velocity, &velocity);
        velocity.z += 0.5f;
        if (velocity.z > 0.0f)
            velocity.z = 0.0f;
        vec_scale_to_length(&velocity, &velocity, g_frame_time * 9.0f);
        spawn_glow_ball(&hand, &velocity, (int)moby);
        Moby_PlaySound(0, 0, moby);
        configure_timed_point_light(moby, vars, LIGHT_OF_BALLS, &hand, scale_ticks(30), 0x800060FF, 0, 10.0f);
        vars->phase_timer = scale_ticks(9);
        if (++vars->phase >= BALLS_THROWN) {
            vars->throw_cooldown = scale_ticks(35);
            vars->phase_timer = scale_ticks(30);
            return SNAGGLEBEAST_WAITS;
        }
    }
    return moby->state;
}

/* The kinds of spawn_ground_fire_particle, as in alpha_fade_particle_updates.c */
#define FIRE_BURNS 0
#define FIRE_ONLY_GLOWS 1

extern char umbris_camera_matrix[]; /* the beam is a flat strip, at a right angle to this */

/* SNAGGLEBEAST_SWEEPS: draws the beam from its head (joint 2) to the ground, and sets the ground on fire
   there. From the last place towards this one it makes four more fires, always 0.2 apart: they can end before this
   place, or go past it. The third burns and the others only glow. */
void draw_snagglebeast_sweep_beam(Moby *moby) {
    Vec4A end, offset, side, start, to_start, aim, fire, gap, reach, above, below;
    WorldQuad quad;
    SnagglebeastVars *vars = (SnagglebeastVars *)moby->pvars;
    float time, wave;
    int hits = 1;
    int i;

    time = IntToFloat(umbris_frame_count);
    qcopy(&aim, &vars->attack_point);
    wave = FastCos(normalize_angle(time / 11.0f));
    time = time / 10.0f;
    wave = normalize_angle(time + wave * DEG(90));
    aim.x = aim.x + FastSin(wave);
    moby_point_position(moby, 2, &start);
    FastVecSub(&offset, &aim, &start);
    vec_scale_to_length(&offset, &offset, 30.0f);
    FastVecAdd(&end, &aim, &offset);
    if (coll_line(&start, &end, COLL_NO_SHAPES, moby, 0)) {
        qcopy(&end, &umbris_coll_hit_point);
    } else {
        hits = 0;
    }
    FastVecSub(&to_start, &start, &end);
    FastVecCross(&side, umbris_camera_matrix, &to_start);
    vec_scale_to_length(&side, &side, 0.25f);
    FastVecAdd(&offset, &side, &end);
    if (hits) {
        spawn_ground_fire_particle(&end, FIRE_BURNS, scale_ticks((rand() & 1) + 45), scale_ticks((rand() & 7) + 55), 1,
                                   scale_ticks((rand() & 3) + 13), moby, 1.0f, 1.0f);
        if (vars->mark.f[3] != 0.0f) {
            FastVecSub(&gap, &end, &vars->mark);
            vec_scale_to_length(&gap, &gap, 0.2f);
            qcopy(&fire, &vars->mark);
            for (i = 0; i < 4; i++) {
                FastVecAdd(&fire, &fire, &gap);
                /* puts it on the ground, along the beam */
                FastVecSub(&reach, &fire, &start);
                vec_scale_to_length(&reach, &reach, 5.0f);
                FastVecSub(&above, &fire, &reach);
                FastVecAdd(&below, &fire, &reach);
                if (coll_line(&above, &below, COLL_NO_SHAPES, moby, 0)) {
                    qcopy(&fire, &umbris_coll_hit_point);
                }
                if (i == 2) {
                    spawn_ground_fire_particle(&fire, FIRE_BURNS, scale_ticks((rand() & 1) + 45),
                                               scale_ticks((rand() & 7) + 55), 1, scale_ticks((rand() & 3) + 13), moby,
                                               1.0f, 1.0f);
                } else {
                    spawn_ground_fire_particle(&fire, FIRE_ONLY_GLOWS, scale_ticks(45), scale_ticks(55), 1,
                                               scale_ticks(13), moby, 1.0f, 1.0f);
                }
            }
        }
        qcopy(&vars->mark, &end);
        vars->mark.f[3] = 1.0f;
    } else {
        vars->mark.f[3] = 0.0f;
    }
    quad.tex0 = GetEffectTex(59);
    quad.color[0] = quad.color[1] = quad.color[2] = quad.color[3] = 0x80808080;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = 4;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.uv[2][0] = quad.uv[0][0] = 0.0f;
    quad.uv[3][0] = quad.uv[1][0] = 1.0f;
    quad.uv[1][1] = quad.uv[0][1] = 0.0f;
    quad.uv[3][1] = quad.uv[2][1] = 1.0f;
    qcopy_nc(quad.corner[0], &start);
    FastVecAdd(quad.corner[1], quad.corner[0], &side);
    qcopy(quad.corner[2], &end);
    qcopy(quad.corner[3], &offset);
    draw_world_quad(&quad, 0, 1);
}
