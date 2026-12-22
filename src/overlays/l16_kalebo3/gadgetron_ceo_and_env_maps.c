/* Objects of level 16 (Kalebo III): the Gadgetron CEO, who gives out the hoverboard race, a skill point for a ride on
   the grindrail, the traffic in the sky, the lift platform with its rings, the Gadgetron sign, what lets chickens out
   of a teleporter, and the shine on windows and metal. See docs/game/kalebo3.md; the race is that of Rilgar
   (docs/game/rilgar.md). Starts at 0x002E7C70 (was vendor_002E7C70.c). */
#include "common.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "overlays/shared/moby_group_flags.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "asm_functions/shared_levels.h"
#include "data/level_16.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/l16_kalebo3/test_dummies_and_conveyors.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/gs_packet.h"
#include "structs/joint_turn.h"
#include "structs/map.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/world_quad.h"
#include "via_base.h"
#include "enums/help_record.h"
#include "pvars/hoverboard.h"
#include "overlays/shared/frame_counts.h"
extern char hero_pos[];
extern unsigned char gSkillPoints[];
extern Hero g_hero;
extern char help_records[];

extern void clear_hoverboard_race(Moby *);
extern void set_up_hoverboard_race(Moby *);

extern int truncate_float_to_s32(float);

extern void update_joint_turn_v(float, float, void *, void *, int) __asm__("func_L00_00263950");

extern unsigned char items_acquired_from_21[], item_available[];
#define ITEMS_ACQUIRED_FROM_BASE (-21) /* items_acquired is there */

extern int race_best_records[2] MACRO_ADDR; /* the best score of each hoverboard race: Rilgar, Kalebo III */
extern char hero_globals_base[];
extern Vec4 race_places[]; /* place and angles of the hero at the start of the race */
extern Vec4 gadgetron_ceo_hero_return_pose[]; /* the same beside the CEO; it comes right after the first two */
extern int kalebo3_game_mode MACRO_ADDR;
extern int kalebo3_frame_count MACRO_ADDR;
extern float kalebo3_death_height MACRO_ADDR; /* below this height a fall is a deadly one (assumed) */
extern float g_frame_scale_sq MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;

#define HERO ((Hero *)VIA_BASE(g_hero))

/* The place of the hero in the two functions that differ between the versions: the same address, other code. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1) || defined(VERSION_JP)
#define VERSION_HERO_POS ((Vec4 *)hero_pos)
#else
#define VERSION_HERO_POS (&g_hero.motion.pos)
#endif
#if defined(VERSION_JP)
#define CEO_SAVED_PLACE HERO->saved_pos_rot
#else
#define CEO_SAVED_PLACE g_hero.saved_pos_rot
#endif

/* ---- Gadgetron CEO ---- */

/* Vars of the CEO. For the race the crates on its track are shown and the traffic in the sky is hidden. */
typedef struct CeoVars {
    MobyBlocks blocks; /* 0x000 */
    DialogState dialog; /* 0x020 */
    s32 race_groups[16]; /* 0x060 crates and boxes on the track; -1 none */
    s32 traffic_groups[8]; /* 0x0A0 the six rows of flying cars */
    s32 sea; /* 0x0C0 number of the moby of the sea; not read here */
    f32 talk_yaw; /* 0x0C4 where they look while they talk: as placed */
    s32 watch_timer; /* 0x0C8 frames, they look at the hero until it is 0 */
    s32 look_timer; /* 0x0CC frames until they look elsewhere */
    Vec4 look_at; /* 0x0D0 */
    JointTurn head; /* 0x0E0 joint 0 */
    JointTurn body; /* 0x160 joint 1 */
} CeoVars;

enum CeoState {
    CEO_STARTS = 0,
    CEO_WAITS = 1,
    CEO_TALKS = 2,
    CEO_HAS_RACE = 3, /* the hero is at the race */
    CEO_SHOWS_PRIZE = 4 /* a film plays, then the hero gets the Hologuise */
};

/* Steps of the talk. */
enum CeoStep { CEO_OFFERS_RACE = 2, CEO_STARTS_RACE = 3, CEO_GIVES_PRIZE = 4 };

/* The row of global_map_points that is 0 until the hero knows of the CEO (assumed). */
#define MAP_POINT_CEO 102
/* From Hero.motion.pos to two other fields. KEPT: the code has only the address of the place there. */
#define DISPLACEMENT_FROM_POS 128
#define CONTROL_MODE_FROM_POS 8204


#define SKILL_POINT_GRINDRAIL 25 /* the grindrail without running into something */
#define SKILL_POINT_KALEBO3_RACE 26 /* 4500 points in the race */

typedef struct {
    float target[4];
    float eye[4];
    float way[4];
} CeoLook;

/* From Hero.saved_pos_rot to Hero.item_use_locked. */
#define ITEM_USE_LOCKED_FROM_SAVED 940

/* Puts the hero at the start of the race. After it they come back beside the CEO.
   KEPT: a macro with the variables of the caller: the function is written out in both places. */
#define PUT_HERO_AT_RACE_START(places)                          \
    place_hero(&(places)[0], &(places)[1], HERO_STATE_IDLE, 1); \
    back = (char *)CEO_SAVED_PLACE;                             \
    qcopy(back, &(places)[2]);                                  \
    qcopy(back + 16, &(places)[3]);

/* Gadgetron CEO: offers the hoverboard race, puts the hero at the start, and gives the Hologuise to the winner. A
   score of 4500 in the race is a skill point. */
void gadgetron_ceo_update(Moby *m) {
    CeoLook look;
    CeoVars *vars = (CeoVars *)m->pvars;
    DialogState *dialog = &vars->dialog;
    float rate, damping;
    int looks;
    if (m->visible && fast_vec_dist(&m->pos, kalebo3_camera_pos) < 28.0f) {
        set_ground_height_band(m);
        m->shadow_range = 22;
    }
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    switch (m->state) {
        case CEO_STARTS:
            m->update_dist = 255;
            m->state = CEO_WAITS;
            DialogRequest_Init(m, dialog);
            vars->dialog.range = 3.7f;
            vars->talk_yaw = m->rot.z;
            /* The CEO has their back to the hero until the first visit (assumed). */
            if (((MapPoint *)VIA_BASE(global_map_points))[MAP_POINT_CEO].state == MAP_POINT_NOTHING_YET) {
                m->rot.z = FastAddRots(m->rot.z, DEG(180));
            }
            clear_hoverboard_race(m);
            break;
        case CEO_WAITS: {
            if (HERO->state.control_mode != HERO_MODE_GRIND) {
                kalebo3_death_height = 115.0f;
            } else {
                kalebo3_death_height = 100.0f;
            }
            if (
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                HERO->state.current != HERO_STATE_VISIBOMB && /* not in the US and PAL v1.00 versions */
#endif
                Npc_TryStartDialog(m, &vars->dialog)) {
                m->rot.z = vars->talk_yaw;
                set_hero_in_front_of_moby_after_scene(3.5f, m);
                m->state = CEO_TALKS;
            }
            /* Without the Hoverboard: a hint, when the hero was away for 8 to 18 seconds at 60 Hz (last_time counts in
               tens). */
            if (!item_available[ITEM_HOVERBOARD] && vec_distance_xy(VERSION_HERO_POS, &m->pos) < 3.5f) {
                int elapsed, period;
                MoveUsage *records;
                elapsed = scale_ticks(gameplay_event_frame_count);
                period = 600;
                records = (MoveUsage *)help_records;
                elapsed -= records[HELP_RECORD_NEED_HOVERBOARD].last_time * period;
                if (elapsed > (int)((float)scale_ticks(18) * 60.0f) ||
                    records[HELP_RECORD_NEED_HOVERBOARD].last_time * period == 0) {
                    help_request(HELP_NEED_HOVERBOARD, HELP_RECORD_NEED_HOVERBOARD);
                } else if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                           records[HELP_RECORD_NEED_HOVERBOARD].last_time) {
                    records[HELP_RECORD_NEED_HOVERBOARD].last_time =
                        scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                }
            }
            if (dialog->step == CEO_STARTS_RACE) {
                char *back;
                Vec4 *places;
                int now;
                now = kalebo3_frame_count;
                dialog->last_step = (unsigned short)dialog->step;
                dialog->step = CEO_OFFERS_RACE;
                dialog->step_since = now;
                m->command = 0;
                places = race_places;
                PUT_HERO_AT_RACE_START(places)
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                back[ITEM_USE_LOCKED_FROM_SAVED] = 1; /* not in the US and PAL v1.00 versions */
#endif
                m->state = CEO_HAS_RACE;
                set_up_hoverboard_race(m);
            }
            if (HERO->state.control_mode == HERO_MODE_HOVERBOARD) {
                m->state = CEO_HAS_RACE;
                set_up_hoverboard_race(m);
            }
            break;
        }
        case CEO_TALKS:
            if (kalebo3_game_mode != GAME_MODE_CUTSCENE) {
                int previous;
                m->state = CEO_WAITS;
                previous = dialog->last_step;
                if (previous == CEO_GIVES_PRIZE) {
                    play_extra_movie(0);
                    m->state = previous; /* KEPT: CEO_SHOWS_PRIZE has the same number */
                }
            }
            break;
        case CEO_SHOWS_PRIZE:
            if (kalebo3_game_mode == GAME_MODE_PLAY) {
                m->state = CEO_WAITS;
                grant_inventory_item(ITEM_HOLOGUISE, 1);
                memcard_Save(0, -1);
            }
            break;
        case CEO_HAS_RACE:
        default: {
            Hero *racer = HERO;
            unsigned char command;
            if (racer->race_score >= 4500) {
                unsigned char *skill_points = gSkillPoints;
                if (!skill_points[SKILL_POINT_KALEBO3_RACE]) {
                    skill_points[SKILL_POINT_KALEBO3_RACE] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
                /* Only the first score of this size; the race keeps the best ones itself (assumed). */
                if (race_best_records[1] < 4500) {
                    race_best_records[1] = racer->race_score;
                }
            }
            if (HERO->state.control_mode == HERO_MODE_IDLE) {
                m->state = CEO_WAITS;
                clear_hoverboard_race(m);
            }
            command = m->command;
            if (command == RACE_WON) {
                m->state = command; /* KEPT: CEO_WAITS has the same number */
                place_hero(&gadgetron_ceo_hero_return_pose[0], &gadgetron_ceo_hero_return_pose[1], HERO_STATE_IDLE, 1);
                m->command = 0;
                if (!items_acquired_from_21[ITEMS_ACQUIRED_FROM_BASE + ITEM_HOLOGUISE]) {
                    int now;
                    unsigned short previous;
                    previous = dialog->step;
                    now = kalebo3_frame_count;
                    dialog->last_step = previous;
                    dialog->step = CEO_GIVES_PRIZE;
                    dialog->step_since = now;
                    dialog->starts_itself = command; /* 1 */
                }
                clear_hoverboard_race(m);
            }
            if (m->command == RACE_ENDED) {
                m->state = CEO_WAITS;
                place_hero(&gadgetron_ceo_hero_return_pose[0], &gadgetron_ceo_hero_return_pose[1], HERO_STATE_IDLE, 1);
                m->command = 0;
                clear_hoverboard_race(m);
            }
            if (m->command == RACE_AGAIN) {
                char *back;
                Vec4 *places = race_places;
                m->command = 0;
                PUT_HERO_AT_RACE_START(places)
            }
            break;
        }
    }
    /* Where they look, as all who talk do (NPC_LOOKS_AROUND in src/overlays/l03_kerwan/taxi_and_mine_layer.c). */
    rate = 0.02f;
    damping = 0.3f;
    looks = 0;
    if (m->next_seq == 0) {
        char *at = (char *)&HERO->motion.pos;
        looks = 1;
        if (vec_distance_xy(&m->pos, at) < 8.0f &&
            FastDiffRots(m->rot.z, fast_atan2(HERO->motion.body_center.f[0] - m->pos.x,
                                              HERO->motion.body_center.f[1] - m->pos.y)) < DEG(90)) {
            if (FastVecLength(at + DISPLACEMENT_FROM_POS) > 0.01f) {
                vars->watch_timer = scale_ticks(120);
            } else {
                fast_dec_timer(&vars->watch_timer);
            }
        } else if (vars->watch_timer) {
            vars->watch_timer = 0;
            qcopy(&vars->look_at, &HERO->motion.body_center);
        }
        if (fast_dec_timer(&vars->look_timer)) {
            float heading;
            vars->look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(m->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(&vars->look_at, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(&vars->look_at, &vars->look_at, &m->pos);
        }
        if (vars->watch_timer) {
            qcopy(look.target, &HERO->motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(look.target, &vars->look_at);
        }
    }
    if (looks) {
        float yaw;
        float pitch;
        qcopy(look.eye, &m->pos);
        look.eye[2] += 1.0f;
        FastVecSub(look.way, look.target, look.eye);
        yaw = FastSubRots(fast_atan2(look.way[0], look.way[1]), m->rot.z);
        pitch = -fast_atan2(vector_length_xy(look.way), look.way[2]);
        if (yaw > DEG(90)) {
            yaw = DEG(90);
        } else if (yaw < -DEG(90)) {
            yaw = -DEG(90);
        }
        if (pitch > DEG(30)) {
            pitch = DEG(30);
        } else if (pitch < -DEG(30)) {
            pitch = -DEG(30);
        }
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.7f;
        vars->body.yaw = yaw * 0.3f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS]) {
        vars->head.scale = 2.75f;
    }
    update_joint_turn_v(rate * g_frame_scale_sq, damping * g_frame_scale_sq, m, &vars->head, 0);
    update_joint_turn_v(rate * g_frame_scale_sq, damping * g_frame_scale_sq, m, &vars->body, 1);
}

/* For the race: the crates on the track appear, the traffic goes, the hero may fall down to 74, and the music of the
   race plays. */
void set_up_hoverboard_race(Moby *moby) {
    CeoVars *vars = (CeoVars *)moby->pvars;
    int *group = &vars->race_groups[0];
    int i;
    for (i = 15; i >= 0; i--) {
        set_group_updated_drawn_solid(*group, 1, 1, 1);
        group++;
    }
    group = &vars->traffic_groups[0];
    for (i = 7; i >= 0; i--) {
        set_group_updated_drawn_solid(*group, 0, 0, 0);
        group++;
    }
    kalebo3_death_height = 74.0f;
    challenge_set_layout_param(76.0f);
    request_music_track(2, 6);
}

/* When there is no race: the traffic is there, without collision, and the crates of the track are not. */
void clear_hoverboard_race(Moby *moby) {
    CeoVars *vars = (CeoVars *)moby->pvars;
    int *group;
    int i;
    group = &vars->race_groups[0];
    for (i = 15; i >= 0; i--) {
        set_group_updated_drawn_solid(group[0], 0, 0, 0);
        group++;
    }
    group = &vars->traffic_groups[0];
    for (i = 7; i >= 0; i--) {
        set_group_updated_drawn_solid(group[0], 1, 1, 0);
        group++;
    }
    challenge_set_layout_param(100.0f);
    request_music_track(0, 8);
}

/* ---- Skill point of the grindrail ---- */

/* Vars of what gives it */
typedef struct GrindrailSkillVars {
    s32 start; /* 0x00 the cuboid near the start of the rail */
    s32 end; /* 0x04 the one near its end */
    s32 state; /* 0x08 enum GrindrailSkillState */
} GrindrailSkillVars;

enum GrindrailSkillState { GRINDRAIL_SKILL_WAITS = 0, GRINDRAIL_SKILL_ON_RAIL = 1 };

/* A skill point when the hero rides through the first cuboid on the rail and comes to the second one without having
   run into something. BUG (assumed): only that stops it, so a hero who jumps or falls off and gets there in another
   way has it too. */
void grindrail_skill_point_update(Moby *moby) {
    GrindrailSkillVars *vars = (GrindrailSkillVars *)moby->pvars;
    switch (vars->state) {
        case GRINDRAIL_SKILL_WAITS: {
            char *pos = (char *)VERSION_HERO_POS;
            if (is_point_in_cuboid(pos, vars->start) != 0) {
                if (*(int *)(pos + CONTROL_MODE_FROM_POS) == HERO_MODE_GRIND) {
                    vars->state = GRINDRAIL_SKILL_ON_RAIL;
                }
            }
            break;
        }
        case GRINDRAIL_SKILL_ON_RAIL: {
            struct Hero *hero = &g_hero;
            if (hero->state.current == HERO_STATE_GRIND_HURT) {
                vars->state = GRINDRAIL_SKILL_WAITS;
            } else if (is_point_in_cuboid(&hero->motion.pos, vars->end) != 0) {
                unsigned char *skill_points = gSkillPoints;
                if (skill_points[SKILL_POINT_GRINDRAIL] == 0) {
                    skill_points[SKILL_POINT_GRINDRAIL] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
            break;
        }
    }
}

/* ---- Traffic ---- */

extern void initialize_flying_car_group(Moby *);
extern void emit_flying_car_trail(Moby *, void *);
extern void sample_camera_path_v(void *, float, int, void *, float *, int) __asm__("func_00215CA8");

extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
/* The numbers of the traffic. Lengths along the path are counted in its points, about 3 apart. */
extern float kalebo3_flying_car_gap_min SDATA(kalebo3_flying_car_gap_min); /* 3 */
extern float kalebo3_flying_car_gap_max SDATA(kalebo3_flying_car_gap_max); /* 6 */
extern float kalebo3_flying_car_speed_min SDATA(kalebo3_flying_car_speed_min); /* 5 per second */
extern float kalebo3_flying_car_speed_max SDATA(kalebo3_flying_car_speed_max); /* 15 per second */
extern float kalebo3_flying_car_acceleration SDATA(kalebo3_flying_car_acceleration); /* 10 */
extern float kalebo3_flying_car_height_min SDATA(kalebo3_flying_car_height_min); /* 4.25 */
extern float kalebo3_flying_car_height_max SDATA(kalebo3_flying_car_height_max); /* -4.25 */
extern float kalebo3_flying_car_reposition_advance_rate
    SDATA(kalebo3_flying_car_reposition_advance_rate); /* 100 per second */
extern int kalebo3_flying_car_draw_distance SDATA(kalebo3_flying_car_draw_distance); /* 250 */

/* Vars of a flying car. The level gives only the path. */
typedef struct FlyingCarVars {
    s32 path; /* 0x00 */
    f32 at; /* 0x04 where it is on the path, in points */
    f32 speed; /* 0x08 per frame */
    f32 path_length; /* 0x0C */
    Moby *ahead; /* 0x10 the car before it; the first has the last one */
    f32 height; /* 0x14 above the path */
    f32 speed_goal; /* 0x18 */
    s16 jumps; /* 0x1C how often it may still close up behind a car that is seen */
    s16 voice; /* 0x1E the sound of the engine */
} FlyingCarVars;

enum FlyingCarState { FLYING_CAR_STARTS = 0, FLYING_CAR_FLIES = 1 };

/* Of the five classes of cars (1667 to 1671) those with an even number have a sound, those with an odd one a trail. */
#define MOBY_FORWARD(m) (&(m)->rot_row0) /* the way it points */
#define FLYING_CAR_HAS_TRAIL(m) ((unsigned short)(m)->oclass & 1)

/* A flying car: goes round its path. It does not come too near to the car ahead: the two change speeds. While nobody
   sees or hears it, and the way ahead is long, it is put forward, so that there is always some traffic to see. */
void flying_car_update_l16(Moby *m) {
    float old_pos[4], rotation[4], next_pos[4];
    char *path;
    FlyingCarVars *vars;
    int is_heard = 0;

    vars = (FlyingCarVars *)m->pvars;
    path = kalebo3_paths[vars->path];
    if ((((unsigned short)m->oclass ^ 1) & 1) != 0) {
        if (voice_is_playing(m, vars->voice) == 0) {
            vars->voice = Moby_PlaySound(0, 4, (int)m);
        } else {
            is_heard = 1;
        }
    } else {
        qcopy(old_pos, &m->pos);
    }
    switch (m->state) {
        case FLYING_CAR_STARTS:
            if (m->group == MOBY_NO_GROUP) {
                DeleteMoby(m);
                return;
            }
            initialize_flying_car_group(m);
            break;
        case FLYING_CAR_FLIES: {
            FlyingCarVars *ahead = (FlyingCarVars *)vars->ahead->pvars;
            float gap, step, next, height, acceleration;
            /* KEPT: is_heard again, in a variable of this case. The logic does not need it: tested directly, is_heard
               is one value from the top of the function to the test, the compiler ranks it below `path` and gives them
               $s5 and $s4, the reverse of retail. The narrowing copy ends that value here and starts another; each
               ranks above `path`, both get $s4 and the copy itself leaves no instruction. A same-width copy (int) is
               folded away and does not do it. */
            char heard = is_heard;

            sample_camera_path_v(path, vars->at, 0, &m->pos, (float *)(&m->rot), 0);
            acceleration = kalebo3_flying_car_acceleration * g_frame_time_sq;
            m->pos.z += vars->height;
            vars->at += vars->speed;
            ApproachValue(&vars->speed, vars->speed_goal, acceleration);
            gap = ahead->at - vars->at;
            if (gap < 0.0f) {
                gap += vars->path_length;
            }
            if (gap < kalebo3_flying_car_gap_min && vars->speed_goal > ahead->speed_goal) {
                float mine = vars->speed_goal;
                float theirs = ahead->speed_goal;

                ahead->speed_goal = mine;
                vars->speed_goal = theirs;
            }
            if (gap < 1.5f) {
                step = g_frame_time_sq * 50.0f;
                ApproachValue(&vars->speed, vars->speed_goal, step);
                ApproachValue(&ahead->speed, ahead->speed_goal, step);
            }
            if (m->visible == 0 && heard == 0) {
                if (gap > kalebo3_flying_car_gap_max + 1.0f) {
                    height = random_float_between(kalebo3_flying_car_height_min, kalebo3_flying_car_height_max);
                    if (vars->ahead->visible != 0 && vars->jumps != 0) {
                        next = ahead->at - random_float_between(kalebo3_flying_car_gap_min, kalebo3_flying_car_gap_max);
                        vars->jumps--;
                    } else {
                        next = vars->at + kalebo3_flying_car_reposition_advance_rate * g_frame_time;
                    }
                    if (next < 0.0f) {
                        next += vars->path_length;
                    }
                    sample_camera_path_v(path, next, 0, next_pos, rotation, 1);
                    next_pos[2] += height;
                    next_pos[3] = 2.0f;
                    /* Only to where the camera does not see it. */
                    if (FastBSphereCheck(next_pos, (float)kalebo3_flying_car_draw_distance) == -1) {
                        float speed = random_float_between(kalebo3_flying_car_speed_min, kalebo3_flying_car_speed_max);

                        vars->at = next;
                        vars->height = height;
                        vars->speed_goal = speed * g_frame_time;
                    }
                }
            } else {
                vars->jumps = 30;
            }
            if (vars->at > vars->path_length) {
                vars->at -= vars->path_length;
            }
            break;
        }
    }
    if (FLYING_CAR_HAS_TRAIL(m)) {
        emit_flying_car_trail(m, old_pos);
    }
}
typedef int u128 __attribute__((mode(TI)));
extern int kalebo3_flying_car_trail_start_color SDATA(kalebo3_flying_car_trail_start_color);
extern int kalebo3_flying_car_trail_end_color SDATA(kalebo3_flying_car_trail_end_color);
extern float kalebo3_flying_car_trail_speed_scale SDATA(kalebo3_flying_car_trail_speed_scale); /* 0.4 */
extern float kalebo3_flying_car_trail_random_speed SDATA(kalebo3_flying_car_trail_random_speed); /* 1 */
extern float kalebo3_flying_car_trail_size SDATA(kalebo3_flying_car_trail_size); /* 1.5 */

/* The trail of a car: a puff half a unit behind it, every second frame while it is seen within 75. */
void emit_flying_car_trail(Moby *m, void *old_pos) {
    float from[4];
    float pos[4];
    float onward[4];
    float velocity[4];
    float yaw, pitch, speed, moved, size;
    *(u128 *)from = *(u128 *)old_pos;
    if (m->visible == 0) {
        return;
    }
    if ((kalebo3_frame_count & 1) != (((int)m >> 8) & 1)) {
        return;
    }
    if (!(fast_vec_dist(&m->pos, kalebo3_camera_pos) < 75.0f)) {
        return;
    }
    moved = fast_vec_dist(&m->pos, from);
    FastVecScale(onward, MOBY_FORWARD(m), kalebo3_flying_car_trail_speed_scale * moved);
    speed = kalebo3_flying_car_trail_random_speed;
    speed *= g_frame_time;
    vec_scale_to_length(pos, MOBY_FORWARD(m), -0.5f);
    FastVecAdd(pos, pos, &m->pos);
    yaw = random_angle_radians();
    pitch = random_angle_radians();
    BuildSphericalOffset(velocity, speed, yaw, pitch);
    FastVecAdd(velocity, velocity, onward);
    size = kalebo3_flying_car_trail_size;
    size *= 210000.0f;
    spawn_growing_particle(pos, velocity, kalebo3_flying_car_trail_start_color, kalebo3_flying_car_trail_end_color,
                           size, scale_ticks(35));
}

extern short *kalebo3_moby_groups[];
extern char *kalebo3_mobys MACRO_ADDR;
extern float kalebo3_flying_car_scale SDATA(kalebo3_flying_car_scale); /* 1.5 */

/* Sets up all cars of a group: spreads them over the path in random order, and tells each which one is ahead. */
void initialize_flying_car_group(Moby *m) {
    Moby *cars[16];
    Moby *previous;
    FlyingCarVars *vars = (FlyingCarVars *)m->pvars;
    short *list = kalebo3_moby_groups[m->group];
    short count = 0, rank;
    int i;
    float path_length;

    if (list == 0 || vars->path == -1) {
        return;
    }
    path_length = (float)((LevelPath *)kalebo3_paths[vars->path])->count - 1.0f;
    do {
        cars[count] = (Moby *)(kalebo3_mobys + ((*(unsigned short *)list & 0x7FFF) << 8));
        count++;
    } while (*list++ >= 0);
    previous = cars[count - 1];
    rank = count;
    for (i = 0; i < count; i++) {
        Moby *car;
        FlyingCarVars *car_vars;
        unsigned short draw_dist;

        if (i == count - 1) {
            /* the last one takes the slot the loop index is on */
            car = cars[i];
        } else {
            /* the others take a random slot, or the next one still in use after it */
            int selected = random_integer_below(count - 1);

            for (;;) {
                if (cars[selected] != 0) {
                    car = cars[selected];
                    cars[selected] = 0;
                    break;
                }
                selected = (selected + 1) % (count - 1);
            }
        }
        draw_dist = kalebo3_flying_car_draw_distance;
        car->update_dist = 255;
        car->scale *= kalebo3_flying_car_scale;
        *(int *)&car->collision = 0;
        *(unsigned short *)&car->draw_dist = draw_dist;
        car_vars = (FlyingCarVars *)car->pvars;
        car_vars->at = (float)rank * (path_length / IntToFloat(count));
        car_vars->ahead = previous;
        car_vars->path_length = path_length;
        previous = car;
        car_vars->height = random_float_between(kalebo3_flying_car_height_min, kalebo3_flying_car_height_max);
        car_vars->speed =
            random_float_between(kalebo3_flying_car_speed_min, kalebo3_flying_car_speed_max) * g_frame_time;
        car_vars->speed_goal = car_vars->speed;
        car->state = FLYING_CAR_FLIES;
        rank--;
    }
}

/* ---- Effect of a scene ---- */

extern CutsceneState kalebo3_cutscene_state;

typedef float W[4] __attribute__((aligned(16)));

/* Sparks in scene 0, out of the points 6 and 7 of actor 3 and away from 4 and 5: its two engines (assumed). */
void scene_engine_sparks_update(Moby *moby) {
    W end1, end2, start1, start2, way1, way2;
    float speed1 = 0.075f, big_size1 = 20000.0f, small_size1 = 1000.0f;
    float speed2 = 0.075f, big_size2 = 20000.0f, small_size2 = 1000.0f;
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (kalebo3_game_mode == GAME_MODE_CUTSCENE) {
                CutsceneState *cutscene = &kalebo3_cutscene_state;
                if (cutscene->scene == 0) {
                    Moby *actor = cutscene->mobys[3];
                    moby_point_position(actor, 6, end1);
                    moby_point_position(actor, 4, start1);
                    FastVecSub(way1, end1, start1);
                    vec_scale_to_length(way1, way1, speed1);
                    spawn_engine_flame(end1, end1, way1, big_size1, small_size1);
                    moby_point_position(actor, 7, end2);
                    moby_point_position(actor, 5, start2);
                    FastVecSub(way2, end2, start2);
                    vec_scale_to_length(way2, way2, speed2);
                    spawn_engine_flame(end2, end2, way2, big_size2, small_size2);
                }
            }
            break;
    }
}

/* ---- Lift platform ---- */

typedef union {
    u128 q;
    float v[4];
} LiftVector;

/* Vars of the lift */
typedef struct RingLiftVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s32 cylinder; /* 0xA0 its shaft: it goes from one end to the other */
    s32 starts_free; /* 0xA4 not read here; on Aridia, 0: it waits for the Trespasser */
    f32 goal; /* 0xA8 height */
    u8 pad_AC[4];
    f32 speed; /* 0xB0 per frame */
    s32 voice; /* 0xB4 */
    f32 rings_from; /* 0xB8 above the end of the shaft */
    f32 ring_gap; /* 0xBC */
} RingLiftVars;

enum RingLiftState { LIFT_STARTS = 0, LIFT_WAITS = 2, LIFT_MOVES = 3 };

/* The middle of the shaft and its height, up and down from there */
#define SHAFT_Z(vars) (*(float *)(kalebo3_cylinders + (vars)->cylinder * sizeof(LevelCuboid) + 56))
#define SHAFT(vars) (kalebo3_cylinders + ((vars)->cylinder << 7))

extern char *kalebo3_cylinders MACRO_ADDR; /* level_cylinders */
extern float elevator_height_offset SDATA(elevator_height_offset); /* 0.5, above the end of the shaft */
extern float elevator_height_acceleration SDATA(elevator_height_acceleration); /* 12 */
extern short elevator_max_speed; /* 6 per second */
/* KEPT: floats and ints that are declared as short and read through a cast: it decides how the code gets their
   address. */
#define LIFT_FLOAT(name) (*(float *)&(name))
#define LIFT_INT(name) (*(int *)&(name))

extern void DrawRingStack(Moby *);

/* A lift platform. It goes to the other end when the hero steps on it, and comes when they stand near the other end.
   Moby.command is 1 at the top and 0 at the bottom. The same as ElevatorUpdate of Aridia (src/overlays/l02_aridia/
   sand_shark.c), which can also wait for the Trespasser. */
void ring_lift_update(Moby *m) {
    LiftVector step, old_rot, end;
    RingLiftVars *vars = (RingLiftVars *)m->pvars;
    float *pos = (float *)&m->pos;
    float *rot = (float *)&m->rot;

    FastVecScale(step.v, pos, -1.0f);
    qcopy(old_rot.v, rot);
    if (vars) {
        switch (m->state) {
            case LIFT_STARTS:
                end.q = 0;
                end.v[2] = 1.0f;
                vars->voice = -1;
                transform_vector_by_basis(end.v, end.v, SHAFT(vars));
                vars->goal = end.v[2] + SHAFT_Z(vars);
                m->pos.z = end.v[2] + SHAFT_Z(vars) + elevator_height_offset;
                m->command = 1;
                m->state = LIFT_WAITS;
                break;
            case LIFT_WAITS:
                if (voice_is_playing(m, vars->voice)) {
                    Sound_StopSlot(vars->voice);
                    vars->voice = -1;
                }
                if (vec_distance_xy(pos, g_hero.motion.pos.f) < 20.0f) {
                    clear_vector(end.v);
                    if (m->command) {
                        end.v[2] = -1.0f;
                    } else {
                        end.v[2] = 1.0f;
                    }
                    transform_vector(end.v, end.v, SHAFT(vars));
                    end.v[2] = end.v[2] + SHAFT_Z(vars) + elevator_height_offset;
                    if (absolute_float(g_hero.motion.pos.f[2] - end.v[2]) < 1.0f) {
                        m->command = (m->command + 1) & 1;
                        vars->goal = end.v[2];
                        vars->speed = 0.0f;
                        m->state = LIFT_MOVES;
                        break;
                    }
                }
                if (g_hero.ground_moby == m && g_hero.air_frames.s == 0) {
                    clear_vector(end.v);
                    if (m->command) {
                        end.v[2] = -1.0f;
                    } else {
                        end.v[2] = 1.0f;
                    }
                    m->command = (m->command + 1) & 1;
                    transform_vector(end.v, end.v, SHAFT(vars));
                    vars->goal = end.v[2] + SHAFT_Z(vars) + elevator_height_offset;
                    vars->speed = 0.0f;
                    m->state = LIFT_MOVES;
                }
                break;
            case LIFT_MOVES: {
                float *hero_place = g_hero.motion.pos.f;
                float moved;

                /* It brakes when it comes down on a hero in the shaft. */
                if (vec_distance_xy(hero_place, &((LevelCuboid *)SHAFT(vars))->pos) > 2.25f ||
                    absolute_float(m->pos.z - hero_place[2] - 2.0f) > 1.0f || m->pos.z < vars->goal) {
                    moved = ApproachWithVelocity(
                        &m->pos.z, &vars->speed, vars->goal, elevator_height_acceleration * g_frame_time_sq,
                        elevator_height_acceleration * g_frame_time_sq, LIFT_FLOAT(elevator_max_speed) * g_frame_time);
                } else {
                    moved = ApproachWithVelocity(&m->pos.z, &vars->speed, m->pos.z,
                                                 elevator_height_acceleration * 4.0f * g_frame_time_sq,
                                                 elevator_height_acceleration * 4.0f * g_frame_time_sq,
                                                 LIFT_FLOAT(elevator_max_speed) * g_frame_time);
                }
                clear_vector(end.v);
                end.v[2] = moved;
                get_moby_ride_from_poses(&vars->ride, end.v, &m->rot, &m->rot);
                if (end.v[2] != 0.0f) {
                    if (!voice_is_playing(m, vars->voice)) {
                        vars->voice = Moby_PlaySound(0, 4, (int)m);
                    }
                } else if (voice_is_playing(m, vars->voice)) {
                    Sound_StopSlot(vars->voice);
                    vars->voice = -1;
                }
                if (m->pos.z == vars->goal && (g_hero.ground_moby != m || g_hero.air_frames.s != 0)) {
                    clear_vector(&vars->ride.step);
                    m->state = LIFT_WAITS;
                    break;
                }
                if (vars->speed != 0.0f) {
                    AddDrawCallback(DrawRingStack, m);
                }
                break;
            }
        }
        FastVecAdd(step.v, step.v, &m->pos);
        get_moby_ride_from_poses(&vars->ride, step.v, old_rot.v, &m->rot);
    }
}

extern float elevator_ring_quad_uvs[][2];
extern short l16_elevator_ring_tint_start_color, l16_elevator_ring_tint_end_color;
extern short l16_elevator_ring_blend_color_b_selector, l16_elevator_ring_blend_color_a_selector,
    l16_elevator_ring_blend_alpha_selector, l16_elevator_ring_blend_color_d_selector;
extern short elevator_ring_half_height, elevator_ring_outer_radius, elevator_ring_segment_angle_degrees;
typedef struct {
    QuadCorner basis[3];
    QuadCorner position;
} RingMatrix;

#define RING_PART_ANGLE (LIFT_FLOAT(elevator_ring_segment_angle_degrees) * DEG_TO_RAD) /* 15 degrees */

/* Rings of light all along the shaft while the lift moves, each made of flat pieces. They turn round once in four
   seconds, every other one the other way, and get their second colour with the speed of the lift. */
void DrawRingStack(Moby *m) {
    CornerQuad quad;
    RingMatrix matrix;
    RingLiftVars *vars = (RingLiftVars *)m->pvars;
    int offset = vars->cylinder << 7;
    LevelCuboid *shaft = (LevelCuboid *)(offset + (int)kalebo3_cylinders);
    float above = vars->rings_from;
    float bottom = shaft->pos.f[2];
    float half = shaft->axis[2].f[2];
    float top = bottom + half + above;
    int color;
    float (*uv)[2];
    QuadCorner *corner;
    float *v, *u;
    RingMatrix *transform;
    float radius, side, turn;
    int i, j, sign, period;
    bottom = bottom - half;
    bottom += above;
    color = FastTweenColor(LIFT_INT(l16_elevator_ring_tint_start_color), LIFT_INT(l16_elevator_ring_tint_end_color),
                           absolute_float(vars->speed) / (LIFT_FLOAT(elevator_max_speed) * g_frame_time));
    copy_matrix_rotation(&matrix, &m->rot_row0);
    qcopy(&matrix.position, &m->pos);
    matrix.position.f[2] = bottom;
    matrix.position.f[3] = 1.0f;
    quad.tex0 = GetEffectTex(14);
    quad.tex1 = GS_TEX1_SMOOTH;
    /* source and target of the mix, the way they are mixed, and a fixed amount of 128 */
    quad.alpha = (long)LIFT_INT(l16_elevator_ring_blend_color_a_selector) |
                 ((long)LIFT_INT(l16_elevator_ring_blend_color_b_selector) << 2) |
                 ((long)LIFT_INT(l16_elevator_ring_blend_alpha_selector) << 4) |
                 ((long)LIFT_INT(l16_elevator_ring_blend_color_d_selector) << 6) | GS_BLEND_FIXED(128);
    quad.clamp = GS_CLAMP_REPEAT;
    uv = elevator_ring_quad_uvs;
    corner = quad.corner;
    v = &quad.uv[0][1];
    u = &quad.uv[0][0];
    for (i = 0; i < 4; i++) {
        *u = (*uv)[0];
        *v = (*uv)[1];
        if (i & 1) {
            corner->f[2] = LIFT_FLOAT(elevator_ring_half_height);
            radius = LIFT_FLOAT(elevator_ring_outer_radius);
        } else {
            corner->f[2] = -LIFT_FLOAT(elevator_ring_half_height);
            radius = LIFT_FLOAT(elevator_ring_outer_radius) - 0.05f;
        }
        side = (float)(i >> 1);
        corner->f[0] = FastCos(side * RING_PART_ANGLE) * radius;
        corner->f[1] = FastSin(side * RING_PART_ANGLE) * radius;
        corner->f[3] = 1.0f;
        v += 2;
        u += 2;
        uv++;
        corner++;
    }
    transform = &matrix;
    sign = 1;
    if (matrix.position.f[2] < top) {
        period = 120;
        do {
            turn = (float)(kalebo3_frame_count % period) * 0.02617991715669632f; /* 1.5 degrees */
            sign = -sign;
            for (j = 0; (float)j < 360.0f / LIFT_FLOAT(elevator_ring_segment_angle_degrees); j++) {
                matrix.basis[0].f[0] = FastCos(FastNormalizeAngle(RING_PART_ANGLE * (float)j + turn * (float)sign));
                matrix.basis[0].f[1] = FastSin(FastNormalizeAngle(RING_PART_ANGLE * (float)j + turn * (float)sign));
                matrix.basis[0].f[2] = 0.0f;
                matrix.basis[1].f[0] =
                    FastCos(FastNormalizeAngle(RING_PART_ANGLE * (float)j + DEG(90) + turn * (float)sign));
                matrix.basis[1].f[1] =
                    FastSin(FastNormalizeAngle(RING_PART_ANGLE * (float)j + DEG(90) + turn * (float)sign));
                matrix.basis[1].f[2] = 0.0f;
                matrix.basis[2].f[2] = 1.0f;
                quad.color[3] = color;
                quad.color[2] = color;
                quad.color[1] = color;
                quad.color[0] = color;
                draw_world_quad(&quad, transform, 0);
            }
            matrix.position.f[2] += vars->ring_gap;
        } while (matrix.position.f[2] < top);
    }
}

/* ---- Gadgetron sign ---- */

/* Gadgetron sign: four times as large as its model, at a height of 160. It turns by 15 degrees a second. */
void gadgetron_sign_update(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS: {
            float size = moby->scale * 4.0f;
            int update_dist = 255;
            int draw_dist = 512;
            moby->state = MOBY_RUNS;
            moby->update_dist = update_dist;
            moby->draw_dist = draw_dist;
            moby->pos.z = 160.0f;
            moby->scale = size;
        } break;
        case MOBY_RUNS:
            moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * -DEG(15));
            break;
    }
}

/* ---- Chickens out of a teleporter ---- */

/* Vars of the moby that lets them out */
typedef struct ChickenReleaseVars {
    s32 group; /* 0x00 with the chickens */
    s32 teleporter; /* 0x04 */
    s32 volume; /* 0x08 a cuboid: only while the hero is in it */
    s32 timer; /* 0x0C frames */
} ChickenReleaseVars;

enum ChickenReleaseState { CHICKEN_RELEASE_STARTS = 0, CHICKEN_RELEASE_WAITS = 1, CHICKEN_RELEASE_OPENS = 2 };

/* What get_teleporter_release_status says of the teleporter. */
enum TeleporterLetOut { LET_OUT_NOT = 0, LET_OUT_READY = 2 };

extern Moby *find_group_morphoray_chicken_moby_in_state_6(int);

/* Brings chickens that are gone back through a teleporter, one every 3 to 6 seconds, while the hero is in the room and
   not within 3 of the teleporter. */
void chicken_relocator_update(Moby *moby) {
    char *hero_place = (char *)&g_hero.motion.pos;
    ChickenReleaseVars *vars = (ChickenReleaseVars *)moby->pvars;
    Moby *teleporter;
    int let_out;
    float pos[4];
    if (!is_point_in_cuboid(hero_place, vars->volume)) {
        return;
    }
    teleporter = (Moby *)(kalebo3_mobys + (vars->teleporter << 8));
    switch ((unsigned char)moby->state) {
        case CHICKEN_RELEASE_STARTS:
            moby->state = CHICKEN_RELEASE_WAITS;
            vars->timer = scale_ticks(random_int_between(180, 360));
            break;
        case CHICKEN_RELEASE_WAITS:
            if (vec_distance_xy(hero_place, &teleporter->pos) > 3.0f) {
                if (find_group_morphoray_chicken_moby_in_state_6(vars->group) != 0) {
                    if (fast_dec_timer(&vars->timer)) {
                        moby->state = CHICKEN_RELEASE_OPENS;
                        open_teleporter_to_release(teleporter);
                        vars->timer = scale_ticks(random_int_between(180, 360));
                    }
                }
            }
            break;
        case CHICKEN_RELEASE_OPENS:
            let_out = get_teleporter_release_status(teleporter);
            switch (let_out) {
                case LET_OUT_NOT:
                    moby->state = CHICKEN_RELEASE_WAITS;
                    break;
                case LET_OUT_READY:
                    moby->state = CHICKEN_RELEASE_WAITS;
                    {
                        Moby *chicken = find_group_morphoray_chicken_moby_in_state_6(vars->group);
                        if (chicken != 0) {
                            qcopy(pos, &teleporter->pos);
                            pos[2] += 1.0f;
                            pos[2] = probe_ground_height(pos, 0, 0.5f);
                            let_chicken_out(chicken, pos);
                        }
                    }
                    break;
            }
            break;
    }
}

/* The first Morph-o-Ray chicken of a group that is gone (is_chicken_gone), 0 if there is none. */
Moby *find_group_morphoray_chicken_moby_in_state_6(int group) {
    short *list = kalebo3_moby_groups[group];
    Moby *moby;
    if (list == 0) {
        return 0;
    }
    for (;;) {
        moby = (Moby *)(kalebo3_mobys + ((*(unsigned short *)list & 0x7FFF) << 8));
        if (moby->oclass == MOBY_CLASS_MORPHORAY_CHICKEN && is_chicken_gone(moby)) {
            return moby;
        }
        if (*list++ < 0) {
            return 0;
        }
    }
}

/* ---- Shine ---- */

/* These mobys have no model of their own to show. Each draws up to three meshes of the level with a picture of the
   surroundings on them, as a thin shine over what is there. The place in the picture comes from the direction in which
   the surface mirrors the view, so it moves with the camera.

   Of every set of meshes there are five tables with a row for each mesh: the number of points, their places, pairs of
   floats that nothing reads, their normals, and their colours. */

/* The sphere around a mesh. */
typedef struct MeshSphere {
    float x, y, z, radius;
} MeshSphere;

#define SHINE_TEXTURE 41
#define SHINE_DRAW_DISTANCE 512.0f

/* Texture, mix (half and half: 64 of 128) and filter for all of them. */
#define BEGIN_SHINE()                                                         \
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(SHINE_TEXTURE));              \
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(64)); \
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);                         \
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);                           \
    queue_strip_vu_state();

/* The place in the picture for each point of a mesh: that of a sphere map, times 2 so that the picture is there twice
   in each direction. `unused` is the table that nothing reads. */
void compute_level16_reflection_map_coordinates(int count, Vec3f *normals, Vec3f *points, int unused, float *out) {
    int i;
    float view[4];
    float point[4];
    float mirrored[4];
    float normal[4];

    for (i = 0; i < count; i++) {
        float along;
        float length;

        point[3] = 1.0f;
        point[0] = points[i].x;
        point[1] = points[i].y;
        point[2] = points[i].z;
        FastVecSub(view, point, kalebo3_camera_pos);
        vec_scale_to_length(view, view, 1.0f);
        normal[3] = 1.0f;
        normal[0] = normals[i].x;
        normal[1] = normals[i].y;
        normal[2] = normals[i].z;
        vec_scale_to_length(normal, normal, 1.0f);
        along = FastVecDot(normal, view);
        FastVecScale(mirrored, normal, along + along);
        FastVecSub(mirrored, view, mirrored);
        vec_scale_to_length(mirrored, mirrored, 1.0f);
        mirrored[2] = mirrored[2] + 1.0f;
        length = FastVecLength(mirrored);
        length = length + length;
        out[i * 2] = (mirrored[0] / length + 0.5f) * 2.0f;
        out[i * 2 + 1] = (mirrored[1] / length + 0.5f) * 2.0f;
    }
}

/* Works out the spheres around meshes 0 to `last` from their points: first the middle, then the point that is farthest
   from it. KEPT: a macro: it is written out in every update. `middle` gives the sphere for the first part. */
#define MEASURE_MESHES(last, counts, points, spheres, middle) \
    for (i = 0; i <= (last); i++) {                           \
        maxx = maxy = maxz = -1024.0f;                        \
        minx = miny = minz = 1024.0f;                         \
        {                                                     \
            int k;                                            \
            for (k = 0; k < ((int *)&(counts))[i]; k++) {     \
                float x, y, z;                                \
                point = ((float **)&(points))[i] + k * 3;     \
                x = point[0];                                 \
                if (x > maxx) {                               \
                    maxx = x;                                 \
                }                                             \
                y = point[1];                                 \
                if (y > maxy) {                               \
                    maxy = y;                                 \
                }                                             \
                z = point[2];                                 \
                if (z > maxz) {                               \
                    maxz = z;                                 \
                }                                             \
                if (x < minx) {                               \
                    minx = x;                                 \
                }                                             \
                if (y < miny) {                               \
                    miny = y;                                 \
                }                                             \
                if (z < minz) {                               \
                    minz = z;                                 \
                }                                             \
            }                                                 \
        }                                                     \
        {                                                     \
            middle(spheres) sphere->radius = 0.0f;            \
            sphere->x = (maxx + minx) * 0.5f;                 \
            sphere->y = (maxy + miny) * 0.5f;                 \
            sphere->z = (maxz + minz) * 0.5f;                 \
        }                                                     \
        for (j = 0; j < ((int *)&(counts))[i]; j++) {         \
            float dist;                                       \
            around = (float *)((spheres) + i);                \
            pos[0] = ((float **)&(points))[i][j * 3 + 0];     \
            pos[1] = ((float **)&(points))[i][j * 3 + 1];     \
            pos[2] = ((float **)&(points))[i][j * 3 + 2];     \
            dist = fast_vec_dist(pos, around);                \
            if (dist > around[3]) {                           \
                around[3] = dist;                             \
            }                                                 \
        }                                                     \
    }

/* KEPT: two ways to the same sphere, for the order of the addition. */
#define SPHERE_FROM_BASE(spheres) \
    MeshSphere *base = (spheres); \
    MeshSphere *sphere = base + i;
#define SPHERE_AT_ONCE(spheres) MeshSphere *sphere = (spheres) + i;

extern short reflection_mesh_trio_vertex_counts;
extern short reflection_mesh_trio_position_tables;
extern int reflection_mesh_trio_unused_pair_tables SDATA(reflection_mesh_trio_unused_pair_tables);
extern int reflection_mesh_trio_normal_tables SDATA(reflection_mesh_trio_normal_tables);
extern int reflection_mesh_trio_colour_tables SDATA(reflection_mesh_trio_colour_tables);
extern MeshSphere reflection_mesh_trio_bounding_spheres[];
extern char reflection_mesh_trio_uvs[];

/* Draws the three meshes of the shine (1943) that the camera can see. They are under the Gadgetron sign (measured). */
void env_map_a_draw(void) {
    int *counts = (int *)&reflection_mesh_trio_vertex_counts;
    int *points = (int *)&reflection_mesh_trio_position_tables;
    int *unused = &reflection_mesh_trio_unused_pair_tables;
    int *normals = &reflection_mesh_trio_normal_tables;
    int *colours = &reflection_mesh_trio_colour_tables;
    int i;

    BEGIN_SHINE()
    for (i = 0; i < 3; i++) {
        if (FastBSphereCheck(&reflection_mesh_trio_bounding_spheres[i], SHINE_DRAW_DISTANCE) != -1) {
            compute_level16_reflection_map_coordinates(counts[i], normals[i], points[i], unused[i],
                                                       reflection_mesh_trio_uvs);
            draw_env_overlay_mesh(counts[i], points[i], colours[i], reflection_mesh_trio_uvs, 1);
        }
    }
}

/* The shine of moby 1943, three meshes.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l16/gameplay_vendor_002e3190.c, FUN_L16_002e8e80. */
void reflection_mesh_trio_update(Moby *m) {
    int i, j;
    float maxx, maxy, maxz, minx, miny, minz;
    float pos[4];
    float *around;
    float *point;
    switch (m->state) {
        case MOBY_STARTS: {
            MEASURE_MESHES(2, reflection_mesh_trio_vertex_counts, reflection_mesh_trio_position_tables,
                           reflection_mesh_trio_bounding_spheres, SPHERE_FROM_BASE)
            m->state = MOBY_RUNS;
            break;
        }
        case MOBY_RUNS:
            AddDrawCallback(env_map_a_draw, m);
            break;
    }
}

extern int single_reflection_mesh_vertex_counts SDATA(single_reflection_mesh_vertex_counts);
extern int single_reflection_mesh_position_tables SDATA(single_reflection_mesh_position_tables);
extern int single_reflection_mesh_unused_pair_tables SDATA(single_reflection_mesh_unused_pair_tables);
extern int single_reflection_mesh_normal_tables SDATA(single_reflection_mesh_normal_tables);
extern int single_reflection_mesh_colour_tables SDATA(single_reflection_mesh_colour_tables);
extern MeshSphere l16_single_reflection_mesh_bounds[] MACRO_ADDR;
extern char single_reflection_mesh_uvs[];

/* Draws the mesh of the shine (1947) when the camera can see it. */
void draw_level16_visible_single_reflection_mesh(void) {
    int *counts = &single_reflection_mesh_vertex_counts;
    int *points = &single_reflection_mesh_position_tables;
    int *unused = &single_reflection_mesh_unused_pair_tables;
    int *normals = &single_reflection_mesh_normal_tables;
    int *colours = &single_reflection_mesh_colour_tables;
    int i;
    MeshSphere *spheres = l16_single_reflection_mesh_bounds;

    BEGIN_SHINE()
    for (i = 0; i < 1; i++) {
        if (FastBSphereCheck(&spheres[i], SHINE_DRAW_DISTANCE) != -1) {
            compute_level16_reflection_map_coordinates(counts[i], normals[i], points[i], unused[i],
                                                       (float *)single_reflection_mesh_uvs);
            draw_env_overlay_mesh(counts[i], points[i], colours[i], single_reflection_mesh_uvs, 1);
        }
    }
}

/* The shine of moby 1947, one mesh. */
void reflection_mesh_update(Moby *m) {
    int i, j;
    float maxx, maxy, maxz, minx, miny, minz;
    float pos[4];
    float *around;
    float *point;
    switch (m->state) {
        case MOBY_STARTS: {
            MEASURE_MESHES(0, single_reflection_mesh_vertex_counts, single_reflection_mesh_position_tables,
                           l16_single_reflection_mesh_bounds, SPHERE_AT_ONCE)
            m->state = MOBY_RUNS;
            m->update_dist = *(unsigned short *)&m->draw_dist = 255;
            break;
        }
        case MOBY_RUNS:
            AddDrawCallback(draw_level16_visible_single_reflection_mesh, m);
            break;
    }
}

extern MeshSphere reflection_mesh_pair_bounding_spheres[];
extern char reflection_mesh_pair_uvs[];
extern short reflection_mesh_pair_vertex_counts;
extern short reflection_mesh_pair_position_tables;
extern int reflection_mesh_pair_unused_pair_tables SDATA(reflection_mesh_pair_unused_pair_tables);
extern int reflection_mesh_pair_normal_tables SDATA(reflection_mesh_pair_normal_tables);
extern int reflection_mesh_pair_colour_tables SDATA(reflection_mesh_pair_colour_tables);

/* Draws the two meshes of the shine (1948) that the camera can see. */
void draw_level16_visible_textured_batches(void) {
    int *counts = (int *)&reflection_mesh_pair_vertex_counts;
    int *points = (int *)&reflection_mesh_pair_position_tables;
    int *unused = &reflection_mesh_pair_unused_pair_tables;
    int *normals = &reflection_mesh_pair_normal_tables;
    int *colours = &reflection_mesh_pair_colour_tables;
    int i;

    BEGIN_SHINE()
    for (i = 0; i < 2; i++) {
        if (FastBSphereCheck(&reflection_mesh_pair_bounding_spheres[i], SHINE_DRAW_DISTANCE) != -1) {
            compute_level16_reflection_map_coordinates(counts[i], normals[i], points[i], unused[i],
                                                       reflection_mesh_pair_uvs);
            draw_env_overlay_mesh(counts[i], points[i], colours[i], reflection_mesh_pair_uvs, 1);
        }
    }
}

/* The shine of moby 1948, two meshes.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l16/gameplay_vendor_002e3190.c, FUN_L16_002e98e0. */
void reflection_mesh_pair_update(Moby *m) {
    int i, j;
    float maxx, maxy, maxz, minx, miny, minz;
    float pos[4];
    float *around;
    float *point;
    switch (m->state) {
        case MOBY_STARTS: {
            MEASURE_MESHES(1, reflection_mesh_pair_vertex_counts, reflection_mesh_pair_position_tables,
                           reflection_mesh_pair_bounding_spheres, SPHERE_FROM_BASE)
            m->state = MOBY_RUNS;
            m->update_dist = *(unsigned short *)&m->draw_dist = 255;
            break;
        }
        case MOBY_RUNS:
            AddDrawCallback(draw_level16_visible_textured_batches, m);
            break;
    }
}

extern short reflection_mesh_batch_vertex_counts[1];
extern short reflection_mesh_batch_position_tables[1];
extern short reflection_mesh_batch_unused_pair_tables[1];
extern short reflection_mesh_batch_normal_tables[1];
extern short reflection_mesh_batch_colour_tables[1];
extern char reflection_mesh_batch_uvs[];

/* Draws the three meshes of the shine (1952), seen or not (draw_only_moby_update in src/overlays/shared/
   elite_commando_and_armed_transport.c asks for it). */
void draw_level16_reflection_mesh_batch(void) {
    int i;
    BEGIN_SHINE()
    for (i = 0; i < 3; i++) {
        compute_level16_reflection_map_coordinates(
            ((int *)reflection_mesh_batch_vertex_counts)[i], ((int *)reflection_mesh_batch_normal_tables)[i],
            ((int *)reflection_mesh_batch_position_tables)[i], ((int *)reflection_mesh_batch_unused_pair_tables)[i],
            reflection_mesh_batch_uvs);
        draw_env_overlay_mesh(((int *)reflection_mesh_batch_vertex_counts)[i],
                              ((int *)reflection_mesh_batch_position_tables)[i],
                              ((int *)reflection_mesh_batch_colour_tables)[i], reflection_mesh_batch_uvs, 1);
    }
}

extern short reflection_mesh_trio_b_vertex_counts;
extern short reflection_mesh_trio_b_position_tables;
extern MeshSphere reflection_mesh_trio_b_bounding_spheres[];

/* Draws the three meshes of the shine (1953) that the camera can see. It is env_map_a_draw with other tables, so the
   project gives the two one symbol. */
#define env_map_trio_b_draw env_map_a_draw

/* The shine of moby 1953, three meshes. They have their own draw function.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l16/gameplay_vendor_002e3190.c, FUN_L16_002ea128. */
void reflection_mesh_trio_b_update(Moby *m) {
    int i, j;
    float maxx, maxy, maxz, minx, miny, minz;
    float pos[4];
    float *around;
    float *point;
    switch (m->state) {
        case MOBY_STARTS: {
            MEASURE_MESHES(2, reflection_mesh_trio_b_vertex_counts, reflection_mesh_trio_b_position_tables,
                           reflection_mesh_trio_b_bounding_spheres, SPHERE_FROM_BASE)
            m->state = MOBY_RUNS;
            m->update_dist = *(unsigned short *)&m->draw_dist = 255;
            break;
        }
        case MOBY_RUNS:
            AddDrawCallback(env_map_trio_b_draw, m);
            break;
    }
}
