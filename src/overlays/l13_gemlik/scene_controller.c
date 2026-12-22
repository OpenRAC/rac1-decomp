/* The story of Gemlik Base (level 13) and small things around it, in this order: the scenes before, during and after
   the fight with Qwark's starfighter, a marker that goes where the starfighter goes, the sparks of the infobot, the
   watchers of small groups, the hit proxy (a larger target around a moby), the fragments of a poison vessel, and the
   Blarg ships that stand in the base. See docs/game/gemlik.md. Starts at 0x0030CAE0 (was vendor_0030CAE0.c). */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "asm_functions/shared_levels.h"
#include "data/level_13.h"
#include "game/moby/mobyutil.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/system/memcard.h"
#include "game/render/partupd.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/moby_path_advance.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "enums/hero_state.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "structs/checkpoint.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/hit_response.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/vector.h"
#include "pvars/gemlik.h"
#include "enums/ground_type.h"
extern Hero g_hero;
extern Moby *gemlik_mobys MACRO_ADDR;
extern LevelCuboid *gemlik_cuboids MACRO_ADDR; /* all cuboids of the level */
extern int gemlik_game_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern char gSkillPoints[];

extern int truncate_float_to_s32(float);

/* The moby is still in the level, and still what it was. */
#define IS_STILL_THERE(moby, a_class) \
    ((moby) != 0 && (moby)->oclass == (a_class) && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED)

/* ---- The scenes ---- */

/* Moby.state of the moby that starts them */
enum GemlikSceneState {
    GEMLIK_STARTS = 0,
    GEMLIK_ARRIVES = 1, /* scene 0, only the first time */
    GEMLIK_ARRIVES_2 = 2, /* until it is over */
    GEMLIK_ARRIVED = 3,
    GEMLIK_WAITS_FOR_HERO = 4, /* to meet Qwark at the end of the base */
    GEMLIK_MEETS_QWARK = 5, /* scene 1; then the hero is in the jet */
    GEMLIK_FLIGHT_BEGINS = 6,
    GEMLIK_FLIGHT = 7, /* until the starfighter is gone */
    GEMLIK_QWARK_IS_BEATEN = 8, /* scene 2 */
    GEMLIK_MOVIE = 9,
    GEMLIK_LAST_SCENE = 10, /* scene 3 */
    GEMLIK_JET_LEAVES = 11, /* until the jet is gone */
    GEMLIK_FLIGHT_ENDS = 12,
    GEMLIK_WAITS_FOR_MISSION = 13,
    GEMLIK_IS_OVER = 14
};

/* Its pvars. Numbers of mobys and cuboids of the level, -1 none. */
typedef struct GemlikSceneVars {
    s32 qwark_cuboid; /* 0x00 the hero comes here: scene 1 */
    s32 jet_cuboid; /* 0x04 the cuboid around the jet; not read */
    s32 end_cuboid; /* 0x08 where the hero stands after a scene */
    s32 qwark; /* 0x0C moby: Qwark, on foot */
    s32 jet; /* 0x10 moby: the jet of the hero */
    s32 starfighter; /* 0x14 moby */
    s32 spawn_point; /* 0x18 number of a spawn point; not read */
    s32 unk_1C; /* 0x1C -1 (data); not read */
    s32 ship; /* 0x20 moby: the purple ship, which is the hero's from then on */
} GemlikSceneVars;

/* What happened in earlier visits. They are saved with the special items (assumed), as rows of this. */
extern unsigned char gSpecialItems[];
#define SAW_GEMLIK_ARRIVAL 100
#define SAW_QWARK_MEETING 101
#define SAW_QWARK_BEATEN 102

#define GEMLIK_END_MOVIE 14

/* The place of the hero's ship in the level: a part of level_render_state
   (overlays/shared/ship_mode_and_level_entry.c). */
typedef struct ShipPlace {
    u8 pad_00[96];
    Vec4 pos; /* 0x60 */
    Vec4 rot; /* 0x70 */
} ShipPlace;
extern ShipPlace level_render_state;

extern float gemlik_fade_level MACRO_ADDR; /* 1: the picture is dark */
extern int gemlik_scripted_camera_active MACRO_ADDR;
extern unsigned char gemlik_mission_group_state[] MACRO_ADDR; /* for each mission of the level */
extern unsigned char hero_hidden[] NOT_SDA; /* only written here */

/* Plays the scenes of the level in their order and gives the hero the jet, the way to Oltanis and the purple ship. */
void gemlik_scene_controller_update(Moby *moby) {
    GemlikSceneVars *vars = (GemlikSceneVars *)moby->pvars;

    switch (moby->state) {
        case GEMLIK_STARTS:
            if (gemlik_game_mode == GAME_MODE_PLAY) {
                moby->state = GEMLIK_ARRIVES;
            }
            break;
        case GEMLIK_ARRIVES:
            if (gSpecialItems[SAW_GEMLIK_ARRIVAL] == 0) {
                gSpecialItems[SAW_GEMLIK_ARRIVAL] = 1;
                moby->state = GEMLIK_ARRIVES_2;
                start_scene(0);
            } else {
                moby->state = GEMLIK_ARRIVED;
            }
            break;
        case GEMLIK_ARRIVES_2:
            if (gemlik_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = GEMLIK_ARRIVED;
            }
            break;
        case GEMLIK_ARRIVED:
            moby->state = GEMLIK_WAITS_FOR_HERO;
            break;
        case GEMLIK_WAITS_FOR_HERO:
            if (gSpecialItems[SAW_QWARK_MEETING] == 0) {
                if (vars->qwark_cuboid != -1) {
                    if (is_point_in_cuboid(&g_hero.motion.pos, vars->qwark_cuboid) != 0) {
                        gSpecialItems[SAW_QWARK_MEETING] = 1;
                        if (vars->starfighter != -1) {
                            Moby *starfighter = &gemlik_mobys[vars->starfighter];
                            starfighter->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                        }
                        moby->state = GEMLIK_MEETS_QWARK;
                        start_scene(1);
                    }
                } else {
                    moby->state = GEMLIK_FLIGHT;
                }
            } else {
                moby->state = GEMLIK_FLIGHT_BEGINS;
            }
            /* Qwark has left for the starfighter. */
            if (moby->state != GEMLIK_WAITS_FOR_HERO && vars->qwark != -1) {
                DeleteMoby(&gemlik_mobys[vars->qwark]);
            }
            break;
        case GEMLIK_MEETS_QWARK:
            if (gemlik_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            if (vars->starfighter != -1) {
                Moby *starfighter = &gemlik_mobys[vars->starfighter];
                starfighter->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            if (vars->end_cuboid != -1 && vars->jet != -1) {
                Moby *jet = &gemlik_mobys[vars->jet];
                qcopy_nc(&jet->pos, &gemlik_cuboids[vars->end_cuboid].pos);
                place_hero(&gemlik_cuboids[vars->end_cuboid].pos, &gemlik_cuboids[vars->end_cuboid].rot,
                           HERO_STATE_IDLE, 1);
                hero_hidden[0] = 1;
                ((FighterJetVars *)jet->pvars)->fade = 0.99f;
                gemlik_fade_level = 0.99f;
                jet->state = JET_FADES_TO_FLIGHT;
            }
            moby->state = GEMLIK_FLIGHT_BEGINS;
            break;
        case GEMLIK_FLIGHT_BEGINS:
            moby->state = GEMLIK_FLIGHT;
            break;
        case GEMLIK_FLIGHT:
            if (gSpecialItems[SAW_QWARK_BEATEN] != 0) {
                goto flight_ends;
            }
            if (vars->starfighter == -1) {
                goto no_fight;
            }
            {
                Moby *starfighter = &gemlik_mobys[vars->starfighter];
                if (IS_STILL_THERE(starfighter, STARFIGHTER_CLASS)) {
                    break;
                }
            }
            if (vars->jet != -1) {
                Moby *jet = &gemlik_mobys[vars->jet];
                jet->flags |= MOBY_NO_UPDATE;
            }
            place_hero(&gemlik_cuboids[vars->end_cuboid].pos, &gemlik_cuboids[vars->end_cuboid].rot,
                       HERO_STATE_STAND_STILL, 1);
            gSpecialItems[SAW_QWARK_BEATEN] = 1;
            if (vars->ship != -1) {
                Moby *ship = &gemlik_mobys[vars->ship];
                ship->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            request_music_track(0, 5);
            moby->state = GEMLIK_QWARK_IS_BEATEN;
            start_scene(2);
            break;
        case GEMLIK_QWARK_IS_BEATEN:
            if (gemlik_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = GEMLIK_MOVIE;
                PlayMovieEntryIfIdle(GEMLIK_END_MOVIE);
            }
            break;
        case GEMLIK_MOVIE:
            if (gemlik_game_mode != GAME_MODE_CUTSCENE) {
                start_scene(3);
                moby->state = GEMLIK_LAST_SCENE;
            }
            break;
        case GEMLIK_LAST_SCENE:
            if (gemlik_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            if (vars->jet != -1) {
                Moby *jet = &gemlik_mobys[vars->jet];
                jet->flags &= ~MOBY_NO_UPDATE;
            }
            unlock_planet(LEVEL_OLTANIS);
            if (vars->ship != -1) {
                Moby *ship = &gemlik_mobys[vars->ship];
                ship->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                set_hero_ship(ship);
                level_render_state.pos.f[0] = 464.66f;
                level_render_state.pos.f[1] = 580.68f;
                level_render_state.pos.f[2] = 316.72f;
                level_render_state.rot.f[2] = 2.77f;
            }
            gemlik_scripted_camera_active = 0;
            moby->state = GEMLIK_JET_LEAVES;
            break;
        case GEMLIK_JET_LEAVES:
            if (vars->jet == -1) {
                goto flight_ends;
            }
            {
                Moby *jet = &gemlik_mobys[vars->jet];
                if (IS_STILL_THERE(jet, MOBY_CLASS_FIGHTER_JET_69)) {
                    break;
                }
            }
            memcard_Save(0, -1);
            moby->state = GEMLIK_FLIGHT_ENDS;
            break;
        flight_ends:
            moby->state = GEMLIK_FLIGHT_ENDS;
            break;
        case GEMLIK_FLIGHT_ENDS:
        no_fight:
            moby->state = GEMLIK_WAITS_FOR_MISSION;
            break;
        case GEMLIK_WAITS_FOR_MISSION:
            if (vars->jet != -1) {
                if (gemlik_mission_group_state[gemlik_mobys[vars->jet].mission] != MISSION_DONE) {
                    break;
                }
                /* The purple ship goes again, which is the hero's ship by now. Why is not known. */
                if (vars->ship != -1) {
                    DeleteMoby(&gemlik_mobys[vars->ship]);
                }
                moby->state = GEMLIK_IS_OVER;
            } else {
                DeleteMoby(moby);
            }
            break;
        case GEMLIK_IS_OVER:
            moby->flags |= MOBY_NO_UPDATE;
            break;
    }
}

/* ---- Starfighter marker ---- */

/* Moby.state of it */
enum MarkerState { MARKER_STARTS = 0, MARKER_FOLLOWS = 1, MARKER_GOES_ALONE = 2, MARKER_IS_AT_END = 3 };

/* pvars */
typedef struct MarkerVars {
    s32 target; /* 0x00 number of the moby that it follows: the starfighter */
    s32 path; /* 0x04 where it goes when the starfighter falls */
    s32 point; /* 0x08 of the path */
    f32 part; /* 0x0C how far it is behind that point, in metres */
    s32 fall_frames; /* 0x10 */
} MarkerVars;

/* A moby without a model that is where the starfighter is. When the starfighter falls, the marker is at the closest
   place on a path; when that place does not move on for some time, it goes along the path by itself, 0.25 m in each
   60th of a second. Probably for a camera (assumed). */
void starfighter_marker_update(Moby *moby) {
    MarkerVars *vars = (MarkerVars *)moby->pvars;
    LevelPath *path;
    LevelPath *fall_path;
    Moby *target;
    float place[4];
    int point;
    float part;
    int i;
    if (moby->state == MARKER_STARTS) {
        moby->update_dist = 255;
        if (vars->path != -1) {
            /* The w of a point is the way to the next one. */
            path = (LevelPath *)gemlik_paths[vars->path];
            for (i = 0; i < path->count; i++) {
                path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
            }
        }
        vars->point = 0;
        *(s32 *)&vars->part = 0;
        moby->state = MARKER_FOLLOWS;
        vars->fall_frames = 0;
    }
    if (vars->target == -1) {
        return;
    }
    target = &gemlik_mobys[vars->target];
    if (target == 0 || target->state == MOBY_FREE || target->state == MOBY_DELETED) {
        DeleteMoby(moby);
        return;
    }
    if (target->state >= STARFIGHTER_FALLS) {
        vars->fall_frames++;
        if (vars->path == -1) {
            return;
        }
        fall_path = (LevelPath *)gemlik_paths[vars->path];
        if (moby->state == MARKER_FOLLOWS) {
            find_nearest_path_point(fall_path, &target->pos, place, &point, &part, 0, 100.0f, 1.0f, 0.0f);
            if (point > vars->point || part > vars->part || vars->fall_frames < 30) {
                vars->point = point;
                vars->part = part;
                qcopy(&moby->pos, place);
            } else {
                moby->state = MARKER_GOES_ALONE;
            }
        }
        if (moby->state == MARKER_GOES_ALONE) {
            if (vars->point < fall_path->count - 1) {
                int next = compute_advanced_moby_path_position(moby, fall_path, &moby->pos, vars->point, 1,
                                                               frame_scale * 0.25f);
                vars->point = next;
                vars->part = fast_vec_dist(&moby->pos, &fall_path->points[next]);
            } else {
                moby->state = MARKER_IS_AT_END;
            }
        }
    } else {
        qcopy(&moby->pos, &target->pos);
    }
}

/* ---- Infobot sparks ---- */

extern CutsceneState gemlik_cutscene_state; /* cutscene_state in the shared code */

/* Sparks on the infobot in scene 2, where it is actor 2. */
void SparksTriggerL13_Update(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (gemlik_game_mode == GAME_MODE_CUTSCENE && gemlik_cutscene_state.scene == 2) {
                spawn_infobot_glow(gemlik_cutscene_state.mobys[2]);
            }
            break;
    }
}

/* ---- Group watcher ---- */

/* Moby.state of it */
enum GroupWatcherState {
    WATCHER_STARTS = 0,
    WATCHER_WATCHES = 1,
    WATCHER_WAITS = 2 /* it was placed without a number */
};

/* pvars */
typedef struct GroupWatcherVars {
    s32 needed; /* 0x00 how many of the mobys must be left */
    u8 pad_04[12];
    s32 mobys[8]; /* 0x10 numbers of them, -1 none */
    s32 classes[8]; /* 0x30 what they were at the start, -1 when it is gone */
} GroupWatcherVars;

/* Deletes itself when fewer than `needed` of its mobys are left. Others can look whether it is still there (assumed).
   BUG: at the start it reads the moby before the first one for each -1.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/vendor/003058a8.c, FUN_L13_0030be60. */
void tracked_group_watcher_update(Moby *moby) {
    GroupWatcherVars *vars = (GroupWatcherVars *)moby->pvars;
    if (moby->state == WATCHER_STARTS) {
        s32 *numbers = vars->mobys;
        s32 *classes = vars->classes;
        Moby *mobys;
        int i;
        moby->state = WATCHER_WATCHES;
        mobys = gemlik_mobys;
        for (i = 0; i < 8; i++) {
            Moby *watched = &mobys[numbers[i]];
            if (watched != 0 && watched->state != MOBY_FREE && watched->state != MOBY_DELETED) {
                classes[i] = watched->oclass;
            } else {
                classes[i] = -1;
            }
        }
        if (vars->needed == 0) {
            moby->state = WATCHER_WAITS;
        }
    } else if (moby->state == WATCHER_WATCHES) {
        s32 *numbers = vars->mobys;
        s32 *classes = vars->classes;
        Moby *mobys = gemlik_mobys;
        int left = 0;
        int i;
        for (i = 0; i < 8; i++) {
            int number = numbers[i];
            int old_class;
            Moby *watched;
            if (number != -1 && (old_class = classes[i]) != -1) {
                watched = &mobys[number];
                if (IS_STILL_THERE(watched, old_class)) {
                    left++;
                    continue;
                }
            }
            classes[i] = -1;
        }
        if (left < vars->needed) {
            DeleteMoby(moby);
        }
    }
}

/* ---- Hit proxy ---- */


/* pvars */
typedef struct HitProxyVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Moby *owner; /* 0x60 */
    s32 owner_class; /* 0x64 to see that the owner is still the same moby */
} HitProxyVars;

/* Makes a ball that cannot be seen (assumed) around `position`, `size` times as large as its class. What hits it
   hits the owner: the towers of the force fields are easier to hit so. */
Moby *spawn_hit_proxy(Moby *owner, void *position, float size) {
    Moby *proxy = (Moby *)CreateMoby(MOBY_CLASS_HIT_PROXY);
    if (proxy != 0) {
        HitProxyVars *vars = (HitProxyVars *)proxy->pvars;
        proxy->update_dist = 255;
        proxy->draw_dist = 255;
        proxy->visible = 1;
        proxy->state = 0;
        vars->owner = owner;
        proxy->scale = proxy->pclass->scale * size;
        qcopy(&proxy->pos, position);
        if (owner != 0) {
            vars->owner_class = owner->oclass;
        }
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
        /* Later versions: weapons can aim at it (it has a MobyTargetInfo, with 0 health). */
        vars->blocks.info = &vars->info;
        proxy->flags |= MOBY_HAS_BLOCKS;
#endif
        moby_build_matrix(proxy);
    }
    return proxy;
}

/* Hands each hit on to the owner, and goes when the owner goes. */
void hit_proxy_update(Moby *moby) {
    HitProxyVars *vars = (HitProxyVars *)moby->pvars;
    Moby *owner = vars->owner;
    HitMessage *hit;
    HitInfo info;
    if (owner == 0 || owner->oclass != vars->owner_class || owner->state == MOBY_FREE || owner->state == MOBY_DELETED) {
        DeleteMoby(moby);
        return;
    }
    hit = (HitMessage *)MobyGetHitMessage(moby, -1, 0);
    if (hit != 0) {
        qcopy(&info.push, &hit->push);
        info.source = (Moby *)hit->source;
        info.flags = hit->flags;
        info.kind = hit->kind;
        info.strength = hit->strength;
        info.source_class = hit->source_class;
        info.damage = hit->damage;
        info.has_push = hit->has_push;
        record_moby_hit(vars->owner, &info);
    }
    moby->hit_slot = MOBY_NO_HIT;
}

/* ---- Fragments of a poison vessel ---- */

/* Moby.command of one */
#define FRAGMENT_LEAVES_TRAIL 1 /* and it splashes on the ground */

/* pvars */
typedef struct VesselFragmentVars {
    Vec4 velocity; /* 0x00 per frame */
    f32 spin_x; /* 0x10 per frame */
    f32 spin_y; /* 0x14 */
    s16 timer; /* 0x18 */
    s16 life; /* 0x1A the first value of the timer */
    f32 scale; /* 0x1C its size, for the time when it shrinks */
} VesselFragmentVars;

/* A fragment of a poison vessel at `pos` that lives for `life` frames. `trail`: FRAGMENT_LEAVES_TRAIL or 0. One with
   0 is smaller. */
Moby *spawn_poison_vessel_fragment(void *pos, void *velocity, int life, int trail) {
    Moby *fragment = (Moby *)CreateMoby(MOBY_CLASS_POISON_VESSEL_FRAGMENT);
    if (fragment != 0) {
        VesselFragmentVars *vars;
        float spin, time;
        vars = (VesselFragmentVars *)fragment->pvars;
        fragment->update_dist = 255;
        fragment->draw_dist = 255;
        fragment->visible = 1;
        fragment->alpha = random_int_between(64, 128);
        set_moby_color(fragment, 32, 96, 16);
        qcopy(&fragment->pos, pos);
        qcopy(&vars->velocity, velocity);
        spin = random_float_between(g_frame_time * DEG(360), g_frame_time * DEG(720));
        time = g_frame_time;
        vars->spin_x = spin;
        vars->spin_y = random_float_between(time * DEG(360), time * DEG(720));
        vars->timer = life;
        vars->life = life;
        if (trail == 0) {
            fragment->scale = fragment->scale * random_float_between(0.5f, 0.75f);
        }
        /* BUG: the larger size is not noted, so it jumps back to the first one when it begins to shrink. */
        vars->scale = fragment->scale;
        fragment->scale = fragment->scale * random_float_between(2.0f, 5.0f);
        fragment->command = trail;
        moby_build_matrix(fragment);
    }
    return fragment;
}

/* The numbers of the two kinds of smoke behind a fragment (PartType02Spawn): speeds in metres per second, times in
   ticks. Their names call the velocity at the end an acceleration. */
extern float moby_spark_first_batch_vertical_velocity_base_gp SDATA(moby_spark_first_batch_vertical_velocity_base_gp);
extern float moby_spark_second_batch_frame_count_base_gp SDATA(moby_spark_second_batch_frame_count_base_gp);
extern float moby_spark_second_batch_second_frame_count_base_gp
    SDATA(moby_spark_second_batch_second_frame_count_base_gp);
extern float moby_spark_second_batch_third_frame_count_base_gp SDATA(moby_spark_second_batch_third_frame_count_base_gp);
extern float moby_spark_second_batch_vertical_velocity_base_gp SDATA(moby_spark_second_batch_vertical_velocity_base_gp);
extern float moby_spark_second_batch_horizontal_acceleration_gp
    SDATA(moby_spark_second_batch_horizontal_acceleration_gp);
extern float moby_spark_second_batch_vertical_acceleration_base_gp
    SDATA(moby_spark_second_batch_vertical_acceleration_base_gp);
extern float gemlik_spark1_spread_deg SDATA(gemlik_spark1_spread_deg);
extern float gemlik_spark2_spread_deg SDATA(gemlik_spark2_spread_deg);
extern float moby_spark_second_batch_discarded_random_bound_gp SDATA(moby_spark_second_batch_discarded_random_bound_gp);
extern float moby_spark_first_batch_discarded_velocity_w_initializer_gp
    SDATA(moby_spark_first_batch_discarded_velocity_w_initializer_gp);
extern float moby_spark_first_batch_acceleration_w_initializer_gp
    SDATA(moby_spark_first_batch_acceleration_w_initializer_gp);
extern float moby_spark_second_batch_discarded_velocity_w_initializer_gp
    SDATA(moby_spark_second_batch_discarded_velocity_w_initializer_gp);
extern float moby_spark_second_batch_acceleration_w_initializer_gp
    SDATA(moby_spark_second_batch_acceleration_w_initializer_gp);
extern int moby_spark_first_batch_initial_word_gp SDATA(moby_spark_first_batch_initial_word_gp);
extern int moby_spark_first_batch_second_word_gp SDATA(moby_spark_first_batch_second_word_gp);
extern int moby_spark_second_batch_initial_word_gp SDATA(moby_spark_second_batch_initial_word_gp);
extern int moby_spark_second_batch_second_word_gp SDATA(moby_spark_second_batch_second_word_gp);
extern float moby_spark_first_batch_frame_count_base_gp SDATA(moby_spark_first_batch_frame_count_base_gp);
extern float moby_spark_first_batch_second_frame_count_base_gp SDATA(moby_spark_first_batch_second_frame_count_base_gp);
extern float moby_spark_first_batch_third_frame_count_base_gp SDATA(moby_spark_first_batch_third_frame_count_base_gp);
extern float moby_spark_first_batch_horizontal_acceleration_gp SDATA(moby_spark_first_batch_horizontal_acceleration_gp);
extern float moby_spark_first_batch_vertical_acceleration_base_gp
    SDATA(moby_spark_first_batch_vertical_acceleration_base_gp);

/* A fragment falls and turns, and shrinks in the last quarter of its life. One with a trail puts four puffs of smoke
   behind it in each frame, and splashes on the ground. */
void poison_vessel_fragment_update(Moby *moby) {
    VesselFragmentVars *vars = (VesselFragmentVars *)moby->pvars;
    Vec4 old_pos, place, start_velocity, end_velocity, place2;
    float spread, deg;
    float random, yaw, ticks;
    int i, in_ticks, hold_ticks, out_ticks;

    qcopy(&old_pos, &moby->pos);
    if (moby->command == FRAGMENT_LEAVES_TRAIL) {
        start_velocity.f[3] = moby_spark_first_batch_discarded_velocity_w_initializer_gp;
        end_velocity.f[3] = moby_spark_first_batch_acceleration_w_initializer_gp;
        for (i = 0; i < 2; i++) {
            qcopy(&place, &moby->pos);
            random = random_float_between(-0.065f, 0.065f);
            place.f[0] = place.f[0] + random;
            random = random_float_between(-0.065f, 0.065f);
            place.f[1] = place.f[1] + random;
            random = random_float_between(-0.065f, 0.065f);
            place.f[2] = place.f[2] + random;
            qzero(&start_velocity);
            random = DEG(1); /* KEPT: with a variable of its own it is kept in a register, 16 bytes more */
            start_velocity.f[2] =
                random_float_between(moby_spark_first_batch_vertical_velocity_base_gp * g_frame_time * 0.9f,
                                     moby_spark_first_batch_vertical_velocity_base_gp * g_frame_time * 1.1f);
            spread = random_float_between(-gemlik_spark1_spread_deg, gemlik_spark1_spread_deg) * random;
            yaw = FastAddRots(fast_atan2(vars->velocity.f[0], vars->velocity.f[1]), spread);
            end_velocity.f[0] = FastCos(yaw) * (moby_spark_first_batch_horizontal_acceleration_gp * g_frame_time);
            yaw = FastAddRots(fast_atan2(vars->velocity.f[0], vars->velocity.f[1]), spread);
            end_velocity.f[1] = FastSin(yaw) * (moby_spark_first_batch_horizontal_acceleration_gp * g_frame_time);
            end_velocity.f[2] = 0.0f;
            end_velocity.f[2] =
                random_float_between(moby_spark_first_batch_vertical_acceleration_base_gp * g_frame_time * 0.9f,
                                     moby_spark_first_batch_vertical_acceleration_base_gp * g_frame_time * 1.1f);
            ticks = random_float_between(moby_spark_first_batch_frame_count_base_gp,
                                         moby_spark_first_batch_frame_count_base_gp +
                                             moby_spark_first_batch_frame_count_base_gp);
            in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
            ticks = random_float_between(moby_spark_first_batch_second_frame_count_base_gp,
                                         moby_spark_first_batch_second_frame_count_base_gp * 1.2f);
            hold_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
            ticks = random_float_between(moby_spark_first_batch_third_frame_count_base_gp,
                                         moby_spark_first_batch_third_frame_count_base_gp * 1.2f);
            out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
            PartType02Spawn(&place, &start_velocity, &end_velocity, moby_spark_first_batch_initial_word_gp,
                            moby_spark_first_batch_second_word_gp, in_ticks, hold_ticks, out_ticks, -1);
        }
        start_velocity.f[3] = moby_spark_second_batch_discarded_velocity_w_initializer_gp;
        end_velocity.f[3] = moby_spark_second_batch_acceleration_w_initializer_gp;
        for (i = 0; i < 2; i++) {
            qcopy(&place2, &moby->pos);
            random = random_float_between(-0.1f, 0.1f);
            place2.f[0] = place2.f[0] + random;
            random = random_float_between(-0.1f, 0.1f);
            place2.f[1] = place2.f[1] + random;
            random = random_float_between(-0.1f, 0.1f);
            place2.f[2] = place2.f[2] + random;
            random_float_between(-moby_spark_second_batch_discarded_random_bound_gp,
                                 moby_spark_second_batch_discarded_random_bound_gp);
            qzero(&start_velocity);
            deg = DEG(1);
            start_velocity.f[2] =
                random_float_between(moby_spark_second_batch_vertical_velocity_base_gp * g_frame_time * 0.7f,
                                     moby_spark_second_batch_vertical_velocity_base_gp * g_frame_time * 1.5f);
            spread = random_float_between(-gemlik_spark2_spread_deg, gemlik_spark2_spread_deg) * deg;
            yaw = FastAddRots(fast_atan2(vars->velocity.f[0], vars->velocity.f[1]), spread);
            end_velocity.f[0] = FastCos(yaw) * (moby_spark_second_batch_horizontal_acceleration_gp * g_frame_time);
            yaw = FastAddRots(fast_atan2(vars->velocity.f[0], vars->velocity.f[1]), spread);
            end_velocity.f[1] = FastSin(yaw) * (moby_spark_second_batch_horizontal_acceleration_gp * g_frame_time);
            end_velocity.f[2] = 0.0f;
            end_velocity.f[2] =
                random_float_between(moby_spark_second_batch_vertical_acceleration_base_gp * g_frame_time * 0.7f,
                                     moby_spark_second_batch_vertical_acceleration_base_gp * g_frame_time * 1.5f);
            ticks = random_float_between(moby_spark_second_batch_frame_count_base_gp,
                                         moby_spark_second_batch_frame_count_base_gp +
                                             moby_spark_second_batch_frame_count_base_gp);
            in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
            ticks = random_float_between(moby_spark_second_batch_second_frame_count_base_gp,
                                         moby_spark_second_batch_second_frame_count_base_gp * 1.2f);
            hold_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
            ticks = random_float_between(moby_spark_second_batch_third_frame_count_base_gp,
                                         moby_spark_second_batch_third_frame_count_base_gp * 1.2f);
            out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
            PartType02Spawn(&place2, &start_velocity, &end_velocity, moby_spark_second_batch_initial_word_gp,
                            moby_spark_second_batch_second_word_gp, in_ticks, hold_ticks, out_ticks, -1);
        }
    }

    moby->rot.x = FastAddRots(moby->rot.x, vars->spin_x);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * 14.6f;
    if (moby->pos.x < 0.0f || moby->pos.y < 0.0f || moby->pos.z < 0.0f) {
        DeleteMoby(moby);
        return;
    }
    if (vars->timer < vars->life / 4) {
        spread = IntToFloat(vars->timer);
        moby->scale = vars->scale * spread / IntToFloat(vars->life / 4);
    }
    if (FastDecTimer(&vars->timer) != 0) {
        DeleteMoby(moby);
    } else if (moby->command == FRAGMENT_LEAVES_TRAIL) {
        if (coll_line(&old_pos, &moby->pos, COLL_NO_SHAPES, (int)g_hero.moby, 0)) {
            spawn_ground_puff_near_moby(moby);
            DeleteMoby(moby);
        }
    }
}

/* ---- Blarg ships in the base ---- */

#define BLARG_SHIP_PIECE_CLASS 1801 /* and the three after it */
#define SKILL_POINT_BLARG_SHIPS 22 /* all of them destroyed */

/* Moby.state of one */
enum BlargShipState { BLARG_SHIP_STARTS = 0, BLARG_SHIP_STANDS = 1, BLARG_SHIP_EXPLODES = 2 };

/* pvars */
typedef struct BlargShipVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color; /* 0x60 */
} BlargShipVars;

/* The same functions with their arguments in another order: the order in which GCC 2.95 loads them depends on it. */
extern void *SpawnBreakFragment_v(Moby *moby, int piece, float *pos, void *rot, int life, int flags, float *velocity,
                                  float *spin, float gravity, float *unk) __asm__("func_L00_00265050");
extern void spawn_explosion_v(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");

extern int level_moby_killed[][64] NOT_SDA; /* a bit for each save id, for each level */
extern int blarg_ship_destroyed_save_id_bits[];
extern float gemlik_zero_vec[] MACRO_ADDR;

/* A Blarg ship that stands in the base. It stays destroyed. The last one of its group gives a skill point. */
void blarg_ship_1805_update(Moby *moby) {
    BlargShipVars *vars;
    HitMessage *hit;
    ColorFade *color;
    int result;
    float place[4];
    int piece, round;

    if ((level_moby_killed[g_current_level_index][(s16)moby->save_id >> 5] >> (moby->save_id & 0x1F)) & 1) {
        DeleteMoby(moby);
        return;
    }
    vars = (BlargShipVars *)moby->pvars;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
    switch (moby->state) {
        case BLARG_SHIP_STARTS:
            moby->state = BLARG_SHIP_STANDS;
            break;
        case BLARG_SHIP_STANDS:
            color = &vars->color;
            if (hit != 0) {
                float health = vars->info.health;
                float damage = hit->damage;
                if (health < damage) {
                    moby->state = BLARG_SHIP_EXPLODES;
                } else {
                    vars->info.health = health - damage;
                    vars->color.color[0] = 250;
                    StartColorFade(moby, color);
                }
                moby->hit_slot = MOBY_NO_HIT;
            }
            StepColorFade(moby, color);
            break;
        case BLARG_SHIP_EXPLODES: {
            if (moby->group != MOBY_NO_GROUP) {
                int left = count_active_moby_group_members(moby->group, -1);
                if (left == 1) {
                    u8 *skill_points = (u8 *)gSkillPoints;
                    if (skill_points[SKILL_POINT_BLARG_SHIPS] == 0) {
                        skill_points[SKILL_POINT_BLARG_SHIPS] = left;
                        allocate_voice_for_bank_entry(1, 0, 0);
                        queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                    }
                }
            }
            Moby_PlaySound(0, 0, (int)moby);
            spawn_proximity_gated_bolts(moby);
            level_moby_killed[g_current_level_index][(s16)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
            blarg_ship_destroyed_save_id_bits[(s16)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
            for (round = 0; round < 2; round++) {
                for (piece = BLARG_SHIP_PIECE_CLASS; piece < BLARG_SHIP_PIECE_CLASS + 4; piece++) {
                    qzero(place);
                    add_random_offset_to_vector_xyz(place, 1.5f);
                    place[2] += 1.7f;
                    FastVecAdd(place, place, &moby->pos);
                    SpawnBreakFragment_v(moby, piece, place, &moby->rot, 0, 0, gemlik_zero_vec, gemlik_zero_vec, 0.0f,
                                         gemlik_zero_vec);
                }
            }
            spawn_explosion_v(moby, &moby->pos, 0, 0.0f, 0.0f, 10, 3, 16, 6.0f, 3.0f, 9.0f, 0, 1.1f, 15.0f, 1, 3, -1,
                              0);
            DeleteMoby(moby);
            break;
        }
    }
}
