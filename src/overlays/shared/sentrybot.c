/* Enemies and machines of Quartu and the fleet: the Sentrybot (MOBY_CLASS_SENTRYBOT) and its alarm, the mines that the
   alarm sends, the force fields a Sentrybot turns off, the Spiderbot and a door under water. In between: the rocket of
   the Blarg elite commando, and the missile, the hit and the charged blast of Giant Clank. The start of each part says
   what it is; the shared types are in pvars/sentrybot.h, missile.h, rocket.h and charged_blast.h. Starts at
   0x00298BB8.

   In this file, in order:
     Sentrybot: sentrybot_update
     Rocket of the Blarg elite commando: blarg_elite_commando_rocket_update
     Missile, hit and charged blast of Giant Clank: giant_clank_missile_update
     Mines of the alarm: hero_seeking_mine_update
     Force field: is_not_saved_as_killed
     Spiderbot: spiderbot_update
     Door under water: underwater_door_update
     Alarm of the Sentrybots: sentrybot_alarm_update */
#include "common.h"
#include "structs/particle_data.h"
#include "structs/hit_response.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/hero.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "data/level_15.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/draw_lists.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "callees.h"
#include "game/render/partupd.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/collision_queries.h"
#include "overlays/shared/animation_frame_range.h"
#include "asm_functions/level_08.h"
#include "overlays/shared/owner_target_particles.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#include "enums/game_mode.h"
#include "pvars/charged_blast.h"
#include "pvars/missile.h"
#include "pvars/rocket.h"
#include "pvars/sentrybot.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/flash_light.h"
#include "structs/gs_packet.h"
#include "structs/hit_message.h"
#include "structs/particle.h"
#include "structs/point_light.h"
#include "structs/screen_tint.h"
#include "structs/small_records.h"
#include "structs/world_quad.h"
#include "structs/burst_colors.h"
#include "pvars/hit_sphere.h"
#include "overlays/shared/sentrybot.h"
#include "overlays/shared/frame_counts.h"
#include "game/render/draw.h"

extern Hero g_hero;
extern int quartu_game_mode MACRO_ADDR;
extern float quartu_camera_pos[4];
extern int quartu_mobys MACRO_ADDR;
extern int *quartu_paths[]; /* the number of points, then from 0x10 on the points */
extern int quartu_moby_groups[];
extern int quartu_frame_count MACRO_ADDR;
extern int quartu_rendered_frame_count MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float quartu_zero_vec[] MACRO_ADDR;

extern int truncate_float_to_s32(float);
/* KEPT: called with 4 arguments here. */
extern Moby *spawn_sentrybot_projectile_v(Moby *, float *, void *, void *) __asm__("func_L15_002E5970");

/* ---- Sentrybot ---- */

/* Moby number `number` of the level. */
#define MOBY(number) ((Moby *)(((number) << 8) + quartu_mobys))
/* The same with the sum the other way around. KEPT: gives other bytes. */
#define MOBY_AT(number) ((Moby *)(quartu_mobys + ((number) << 8)))

/* The number in an entry of a group of mobys. The last entry of a group has the top bit set. */
#define GROUP_MOBY_NUMBER(entry) (*(u16 *)(entry) & 0x7FFF)

#define PATH_POINT(path, point) ((float *)((char *)quartu_paths[path] + ((point) * 16 + 16)))

/* Moby.group, Moby.hit_slot, and Moby.command as the number of a voice */
#define NO_GROUP 255
#define NO_VOICE 255

#define ANIM_ENDED(m) ((m)->anim_flags & MOBY_ANIM_LOOPED)

/* Goes over to an animation in so many ticks, if it does not play yet. */
#define PLAY_SEQ(m, anim, ticks) \
    if ((m)->next_seq != (anim)) \
        MobyBlendAnimation(m, anim, 0, scale_ticks(ticks));

#define SET_STATE(new_state, anim) \
    m->state = (new_state);        \
    PLAY_SEQ(m, anim, 10)

/* Moby.command of a Sentrybot; the others of its group read it. */
#define SENTRYBOT_CALM 0
#define SENTRYBOT_SAW_HERO 1
#define SENTRYBOT_WAS_HIT 2

/* It saw the hero: goes to that state, the first time after SENTRYBOT_WAKES. */
#define WAKE_AND(new_state, anim)            \
    m->command = SENTRYBOT_SAW_HERO;         \
    if (vars->woke != 0) {                   \
        SET_STATE(new_state, anim)           \
    } else {                                 \
        vars->woke = 1;                      \
        m->state = SENTRYBOT_WAKES;          \
        vars->next_state = new_state;        \
        vars->next_anim = anim;              \
        PLAY_SEQ(m, SENTRYBOT_ANIM_WAKE, 10) \
    }

#define TURN_TO(point, new_state, anim) begin_sentrybot_turn_toward_point(m, vars, point, new_state, anim)
#define TURN_HOME() begin_sentrybot_turn_toward_heading(m, vars, SENTRYBOT_STANDS, SENTRYBOT_ANIM_STAND, vars->home_yaw)

#define TURN_FORCE_FIELD_OFF(field)                              \
    if (vars->field != -1) {                                     \
        turn_off_force_field(quartu_mobys + (vars->field << 8)); \
        vars->field = -1;                                        \
    }

/* The hero gets to a place by themselves (a scene): no enemy then. */
#define HERO_IS_IN_SCENE (g_hero.state.current == HERO_STATE_APPROACH_TARGET_POSE)

#define YAW_TO_TARGET fast_atan2(vars->lock.pos.f[0] - m->pos.x, vars->lock.pos.f[1] - m->pos.y)

#define ALARM_VARS(number) ((SentrybotAlarmVars *)MOBY(number)->pvars)

extern int begin_sentrybot_turn_toward_heading(Moby *, SentrybotVars *, int, int, float);
extern void begin_sentrybot_turn_toward_point(Moby *, SentrybotVars *, float *, int, int);
extern int move_sentrybot_toward_point(Moby *, float *, float);
extern int can_sentrybot_go_to_alarm(Moby *);
extern Moby *find_sentrybot_attention_target(Moby *);
extern int can_sentrybot_advance_patrol(Moby *);
extern void alert_visible_group_sentrybots(Moby *);
extern void set_sentrybot_attention_target(Moby *, Moby *);
extern void update_sentrybot_joint_aim(Moby *);
extern void update_sentrybot_hit_response_and_target_visibility(Moby *, int);
extern void draw_sentrybot_lights(Moby *);
extern void turn_off_force_field(int);
extern void set_sentrybot_alarm_duration(Moby *, int);
extern void prepare_sentrybot_alarm(Moby *);

/* How far a turn is at each frame of its animation, in degrees. */
extern float sentrybot_turn_around_yaws[];
extern float sentrybot_turn_right_yaws[];
extern float sentrybot_turn_left_yaws[];
extern int sentrybots_off SDATA(sentrybots_off);
extern float sentrybot_shot_speed SDATA(sentrybot_shot_speed);
extern int sentrybot_alert_frame SDATA(sentrybot_alert_frame); /* the frame in which glow_pulse_level was set */

/* What SHOOT_WITH needs: where a Sentrybot shoots from, the way its arm points, and the way to the target. */
#define SHOOT_WITH(joint, arm, speed_of_arm)                                                                      \
    if (vars->fired == 0) {                                                                                       \
        float frame = get_moby_anim_frame(m);                                                                     \
        if (frame >= 0.85f && frame < 3.0f) {                                                                     \
            joint = arm;                                                                                          \
            compute_selected_world_matrices(m, 1, &joint, matrix);                                                \
            get_moby_joint_places(m, 1, &joint, from);                                                            \
            vec_scale_to_length(arm_way, matrix[1], speed_of_arm);                                                \
            FastVecSub(aim_way, &vars->lock.body_point, from);                                                    \
            vec_scale_to_length(aim_way, aim_way, sentrybot_shot_speed * g_frame_time);                           \
            if (FastDiffRots(fast_atan2(arm_way[0], arm_way[1]), fast_atan2(aim_way[0], aim_way[1])) > DEG(45) || \
                FastDiffRots(fast_atan2(vector_length_xy(arm_way), arm_way[2]),                                   \
                             fast_atan2(vector_length_xy(aim_way), aim_way[2])) > DEG(45)) {                      \
                spawn_sentrybot_projectile_v(m, arm_way, from, &vars->lock.body_point);                           \
            } else {                                                                                              \
                spawn_sentrybot_projectile_v(m, aim_way, from, &vars->lock.body_point);                           \
            }                                                                                                     \
            vars->fired = 1;                                                                                      \
        }                                                                                                         \
    }

/* A shot is over: to the alarm, turn to the target, guard, or shoot with the other arm. */
#define AFTER_SHOT(this_aim, this_anim, next_aim, next_aim_anim)                                                 \
    if (ANIM_ENDED(m)) {                                                                                         \
        if (HERO_IS_IN_SCENE) {                                                                                  \
            SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)                                                    \
        } else if (vars->alarm != -1 && ALARM_VARS(vars->alarm)->on == 0 && can_sentrybot_go_to_alarm(m) != 0) { \
            m->state = SENTRYBOT_RUNS_TO_ALARM;                                                                  \
            PLAY_SEQ(m, SENTRYBOT_ANIM_RUN, 20)                                                                  \
        } else if (FastDiffRots(m->rot.z, YAW_TO_TARGET) > DEG(45)) {                                            \
            TURN_TO(vars->lock.pos.f, this_aim, this_anim);                                                      \
        } else if (vars->lock.result == LOCK_NONE) {                                                             \
            SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)                                                    \
        } else {                                                                                                 \
            SET_STATE(next_aim, next_aim_anim)                                                                   \
        }                                                                                                        \
        vars->fired = 0;                                                                                         \
    }

/* A frame of a Sentrybot. It walks along its path and stands at each point for a while; looks at other mobys; salutes
   the hero when they gesture as a robot; and when it sees the hero it warns the others, runs to the alarm or shoots.
   When it has lost the hero it looks for them, and goes home after some time. Its colour shows what it knows: the more
   it knows, the faster it changes. */
void sentrybot_update(Moby *m) {
    float arm_way[4];
    float aim_way[4];
    float from[4];
    float matrix[4][4];
    int joint_b;
    int joint_a;
    SentrybotVars *vars;
    Moby *target;
    int is_off;
    int volume;
    int alert;
    int frame;
    int alpha;
    int period;
    int color;
    float wave;
    if (sentrybots_off != 0)
        return;
    vars = (SentrybotVars *)m->pvars;
    if (quartu_game_mode == GAME_MODE_CUTSCENE) {
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    /* It is only there while the camera is in one of its volumes. */
    volume = vars->show_volume[0];
    is_off = 0;
    if (volume != -1) {
        is_off = is_point_in_cuboid(quartu_camera_pos, volume) == 0;
        if (vars->show_volume[1] != -1) {
            is_off &= is_point_in_cuboid(quartu_camera_pos, vars->show_volume[1]) == 0;
        }
    } else if (vars->hide_volume[0] != -1) {
        /* BUG: `volume` is show_volume[0], which is -1 here. hide_volume[0] is never looked at, and ten of the 21 on
           Quartu have one. */
        is_off = is_point_in_cuboid(quartu_camera_pos, volume);
        if (vars->hide_volume[1] != -1) {
            is_off |= is_point_in_cuboid(quartu_camera_pos, vars->hide_volume[1]);
        }
    }
    update_sentrybot_hit_response_and_target_visibility(m, is_off);
    if (is_off != 0 && m->state != SENTRYBOT_KNOCKED && m->state != SENTRYBOT_DIES) {
        m->collision = 0;
        m->flags = (m->flags | MOBY_HIDDEN | MOBY_NO_ANIM) & (0xFFFF & ~MOBY_IS_TARGET);
        return;
    }
    m->flags = (m->flags & (0xFFFF & ~(MOBY_HIDDEN | MOBY_NO_ANIM))) | MOBY_IS_TARGET;
    m->collision = m->pclass->collision;
    target = vars->lock.moby;
    set_joint_turn_cheat_scale(&vars->head, 2.5f);
    if (m->visible != 0 && fast_vec_dist(&m->pos, quartu_camera_pos) < 28.0f) {
        set_ground_height_band(m);
        m->shadow_range = 22;
    }
    if (HERO_IS_IN_SCENE)
        vars->alert_timer = 0;
    FastDecTimer(&vars->salute_wait);
    FastDecTimer(&vars->alert_timer);
    FastDecTimer(&vars->noticed_timer);
    if (vars->alert_timer != 0 && vars->alarm != -1) {
        Moby *alarm = MOBY(vars->alarm);
        if (((SentrybotAlarmVars *)alarm->pvars)->on != 0)
            set_sentrybot_alarm_duration(alarm, 180);
    }
    if (m->command == SENTRYBOT_CALM)
        vars->woke = 0;
    switch (m->state) {
        /* Once: its values. One with wake_mobys sleeps, the others stand. */
        case SENTRYBOT_STARTS:
            if (vars->search_path == -1 || *quartu_paths[vars->search_path] == 0) {
                DeleteMoby(m);
                return;
            }
            vars->info.max_health = 3;
            vars->info.health = 3.0f;
            vars->info.weight = 2;
            vars->info.wrench_sound = 0;
            qcopy(&vars->home_pos, &m->pos);
            vars->home_yaw = m->rot.z;
            if (vars->wait_ticks < 5)
                vars->wait_ticks = 5;
            vars->at_point = 1;
            m->state = SENTRYBOT_STANDS;
            m->flags |= MOBY_IS_TARGET;
            {
                int i;
                for (i = 0; i < 4; i++) {
                    if (vars->wake_mobys[i] != -1) {
                        m->state = SENTRYBOT_SLEEPS;
                        break;
                    }
                }
            }
            m->command = SENTRYBOT_CALM;
            break;
        /* Until one of the four mobys has a state of 2 or more. */
        case SENTRYBOT_SLEEPS: {
            int i;
            for (i = 0; i < 4; i++) {
                /* BUG: an empty entry, -1, reads the memory before the first moby. */
                if (MOBY(vars->wake_mobys[i])->state >= 2) {
                    m->state = SENTRYBOT_STANDS;
                    break;
                }
            }
            break;
        }
        /* Both stand and look, and take the first of these: aim at the target; look for one that is gone; look at
           what it noticed; look at another moby. Only then they differ: SENTRYBOT_STANDS salutes, waits or turns
           home, SENTRYBOT_WAITS walks to the next point when its time is over. */
        case SENTRYBOT_STANDS:
        case SENTRYBOT_WAITS:
            if (vars->lock.result != LOCK_NONE) {
                WAKE_AND(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
            } else if (vars->alert_timer != 0 && vars->lost_target == 0) {
                if (vars->can_see != 0 || vars->patrol_path == -1) {
                    TURN_TO(&target->pos.x, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A);
                } else {
                    if (vars->at_point != 0) {
                        vars->patrol_point = (vars->patrol_point + 1) % *quartu_paths[vars->patrol_path];
                    }
                    vars->at_point = 0;
                    WAKE_AND(SENTRYBOT_RUNS, SENTRYBOT_ANIM_RUN)
                }
            } else if (vars->noticed_timer != 0) {
                TURN_TO(&vars->noticed->pos.x, SENTRYBOT_LOOKS, SENTRYBOT_ANIM_LOOK);
            } else if (FastDecTimer(&vars->attention_timer) != 0 &&
                       (vars->attention = find_sentrybot_attention_target(m)) != 0 &&
                       (vars->attention_locked != 0 || random_integer_below(scale_ticks(150)) == 0)) {
                TURN_TO(&vars->attention->pos.x, SENTRYBOT_LOOKS, SENTRYBOT_ANIM_LOOK);
            } else if (m->state == SENTRYBOT_STANDS) {
                if (vars->patrol_path != -1) {
                    if (vars->at_point == 0 || can_sentrybot_advance_patrol(m) != 0) {
                        vars->wait_timer = scale_ticks(vars->wait_ticks);
                        m->state = SENTRYBOT_WAITS;
                    }
                } else if (vars->sees_hologuise != 0 && g_hero.state.current == HERO_STATE_HOLOGUISE_GESTURE) {
                    if (vars->force_field_b != -1 || vars->force_field_a != -1 ||
                        (vars->salute_wait == 0 && random_integer_below(120) == 0)) {
                        vars->next_anim = SENTRYBOT_ANIM_STAND;
                        vars->next_state = SENTRYBOT_STANDS;
                        SET_STATE(SENTRYBOT_SALUTES, SENTRYBOT_ANIM_SALUTE)
                    }
                } else if (vars->patrol_path == -1) {
                    TURN_HOME();
                }
            } else if (m->state == SENTRYBOT_WAITS) {
                if (fast_dec_timer(&vars->wait_timer) != 0) {
                    if (vars->at_point != 0) {
                        vars->patrol_point = (vars->patrol_point + 1) % *quartu_paths[vars->patrol_path];
                    }
                    vars->at_point = 0;
                    TURN_TO(PATH_POINT(vars->patrol_path, vars->patrol_point), SENTRYBOT_WALKS, SENTRYBOT_ANIM_WALK);
                }
            }
            break;
        /* Looks for one round of the animation, then stands. Aims when it sees the target. */
        case SENTRYBOT_LOOKS:
            if (vars->lock.result != LOCK_NONE) {
                WAKE_AND(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
            } else if (ANIM_ENDED(m)) {
                SET_STATE(SENTRYBOT_STANDS, SENTRYBOT_ANIM_STAND)
                vars->attention_timer = scale_ticks(360);
                vars->attention_locked = 0;
            }
            break;
        /* At the end of the salute its force fields go off. Then it does what it did before. */
        case SENTRYBOT_SALUTES:
            if (ANIM_ENDED(m)) {
                vars->salute_wait = scale_ticks(240);
                TURN_FORCE_FIELD_OFF(force_field_b)
                TURN_FORCE_FIELD_OFF(force_field_a)
                m->state = vars->next_state;
                switch (m->state) {
                    case SENTRYBOT_STANDS:
                        PLAY_SEQ(m, SENTRYBOT_ANIM_STAND, 10)
                        break;
                    case SENTRYBOT_WALKS:
                        PLAY_SEQ(m, SENTRYBOT_ANIM_WALK, 10)
                        break;
                }
            }
            break;
        /* The table of each animation says how far it has turned at each frame. At the end it goes to next_state. */
        case SENTRYBOT_TURNS_RIGHT:
        case SENTRYBOT_TURNS_LEFT:
        case SENTRYBOT_TURNS_AROUND:
            if (vars->lock.result != LOCK_NONE && FastDiffRots(m->rot.z, YAW_TO_TARGET) < DEG(30)) {
                WAKE_AND(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
            } else {
                int anim = m->seq;
                float *yaws = 0;
                switch (anim) {
                    case SENTRYBOT_ANIM_TURN_AROUND:
                        yaws = sentrybot_turn_around_yaws;
                        break;
                    case SENTRYBOT_ANIM_TURN_RIGHT:
                        yaws = sentrybot_turn_right_yaws;
                        break;
                    case SENTRYBOT_ANIM_TURN_LEFT:
                        yaws = sentrybot_turn_left_yaws;
                        break;
                }
                if (ANIM_ENDED(m)) {
                    int whole = truncate_float_to_s32(animation_end(m->class_slot, anim));
                    if (yaws != 0) {
                        m->rot.z = FastAddRots(vars->turn_start, yaws[whole] * DEG_TO_RAD);
                    }
                    m->state = vars->next_state;
                    PLAY_SEQ(m, vars->next_anim, 10)
                } else if (m->seq == m->next_seq && yaws != 0) {
                    float time = get_moby_anim_frame(m);
                    int whole = truncate_float_to_s32(time);
                    time -= IntToFloat(whole);
                    m->rot.z = FastAddRots(vars->turn_start,
                                           (yaws[whole] + (yaws[whole + 1] - yaws[whole]) * time) * DEG_TO_RAD);
                }
            }
            break;
        /* Walks to the next point of its path and stands there. On the way it looks at the same things as when it
           stands. */
        case SENTRYBOT_WALKS: {
            float speed = g_frame_time * 2.0f;
            if (move_sentrybot_toward_point(m, PATH_POINT(vars->patrol_path, vars->patrol_point), speed)) {
                m->state = SENTRYBOT_STANDS;
                vars->at_point = 1;
                PLAY_SEQ(m, SENTRYBOT_ANIM_STAND, 10)
            } else if (vars->lock.result != LOCK_NONE) {
                WAKE_AND(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
            } else if (vars->alert_timer != 0 && vars->lost_target == 0) {
                if (vars->can_see != 0) {
                    TURN_TO(&target->pos.x, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A);
                } else {
                    vars->wait_timer = scale_ticks(60);
                    WAKE_AND(SENTRYBOT_RUNS, SENTRYBOT_ANIM_RUN)
                }
            } else if (vars->noticed_timer != 0) {
                TURN_TO(&vars->noticed->pos.x, SENTRYBOT_LOOKS, SENTRYBOT_ANIM_LOOK);
            } else if (vars->sees_hologuise != 0 && g_hero.state.current == HERO_STATE_HOLOGUISE_GESTURE) {
                if (vars->force_field_b != -1 || vars->force_field_a != -1 || vars->salute_wait == 0) {
                    vars->next_state = m->state;
                    vars->next_anim = SENTRYBOT_ANIM_WALK;
                    SET_STATE(SENTRYBOT_SALUTES, SENTRYBOT_ANIM_SALUTE)
                }
            } else if (FastDecTimer(&vars->attention_timer) != 0 &&
                       (vars->attention = find_sentrybot_attention_target(m)) != 0 &&
                       (vars->attention_locked != 0 || random_integer_below(scale_ticks(150)) == 0)) {
                TURN_TO(&vars->attention->pos.x, SENTRYBOT_LOOKS, SENTRYBOT_ANIM_LOOK);
            }
            break;
        }
        /* Runs to the next point of its path and looks around there. Aims when it sees the target, and goes home
           when the alert is over. */
        case SENTRYBOT_RUNS: {
            float speed = g_frame_time * 3.5f;
            if (move_sentrybot_toward_point(m, PATH_POINT(vars->patrol_path, vars->patrol_point), speed)) {
                m->state = SENTRYBOT_GUARDS;
                vars->at_point = 1;
                PLAY_SEQ(m, SENTRYBOT_ANIM_STAND, 10)
            } else if (vars->lock.result != LOCK_NONE && vars->lost_target == 0) {
                WAKE_AND(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
            } else if (vars->alert_timer != 0) {
                vars->wait_timer = scale_ticks(60);
            } else {
                SET_STATE(SENTRYBOT_GOES_HOME, SENTRYBOT_ANIM_WALK)
                if (vars->alarm != -1) {
                    Moby *alarm = MOBY(vars->alarm);
                    if (((SentrybotAlarmVars *)alarm->pvars)->on != 0)
                        set_sentrybot_alarm_duration(alarm, scale_ticks(30));
                }
            }
            break;
        }
        /* Walks home. There it is calm again, and goes on with its path or turns as it stood at first. */
        case SENTRYBOT_GOES_HOME: {
            Vec3f *home = &vars->home_pos;
            if (fast_vec_dist(&m->pos, home) > 0.2f) {
                move_sentrybot_toward_point(m, (float *)home, g_frame_time * 2.0f);
            } else if (vars->patrol_path != -1) {
                m->command = SENTRYBOT_CALM;
                vars->at_point = 0;
                TURN_TO(PATH_POINT(vars->patrol_path, vars->patrol_point), SENTRYBOT_STANDS, SENTRYBOT_ANIM_STAND);
            } else {
                TURN_HOME();
            }
            break;
        }
        /* Runs home. There it is calm when the alert is over, else it aims or looks around. */
        case SENTRYBOT_RUNS_HOME: {
            Vec3f *home = &vars->home_pos;
            if (fast_vec_dist(&m->pos, home) > 0.2f) {
                move_sentrybot_toward_point(m, (float *)home, g_frame_time * 3.0f);
            } else if (vars->alert_timer == 0) {
                m->command = SENTRYBOT_CALM;
                vars->at_point = 0;
                if (vars->patrol_path != -1) {
                    TURN_TO(PATH_POINT(vars->patrol_path, vars->patrol_point), SENTRYBOT_STANDS, SENTRYBOT_ANIM_STAND);
                } else {
                    TURN_HOME();
                }
            } else if (FastDiffRots(m->rot.z, YAW_TO_TARGET) > DEG(45) && vars->lost_target == 0) {
                TURN_TO(vars->lock.pos.f, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A);
            } else {
                SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)
            }
            break;
        }
        /* After the animation it warns the others. Then it runs to the alarm when that is off and it can get there,
           or does what it was about to do. */
        case SENTRYBOT_WAKES:
            if (vars->alarm != -1) {
                prepare_sentrybot_alarm(MOBY_AT(vars->alarm));
            }
            if (ANIM_ENDED(m)) {
                if (HERO_IS_IN_SCENE) {
                    SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)
                } else {
                    alert_visible_group_sentrybots(m);
                    if (vars->alarm != -1 && ALARM_VARS(vars->alarm)->on == 0 && can_sentrybot_go_to_alarm(m) != 0) {
                        m->state = SENTRYBOT_RUNS_TO_ALARM;
                        PLAY_SEQ(m, SENTRYBOT_ANIM_RUN, 20)
                    } else if (vars->next_state == SENTRYBOT_AIMS_A) {
                        TURN_TO(&target->pos.x, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A);
                    } else {
                        if (vars->next_state != 255)
                            m->state = vars->next_state;
                        if (vars->next_anim != 255 && m->next_seq != vars->next_anim)
                            MobyBlendAnimation(m, vars->next_anim, 0, scale_ticks(10));
                    }
                }
            }
            break;
        /* Runs to 1.5 before the alarm. */
        case SENTRYBOT_RUNS_TO_ALARM:
            prepare_sentrybot_alarm(MOBY_AT(vars->alarm));
            FastVecSub(arm_way, &MOBY_AT(vars->alarm)->pos, &m->pos);
            vec_scale_to_length(arm_way, arm_way, FastVecLength(arm_way) - 1.5f);
            FastVecAdd(arm_way, arm_way, &m->pos);
            if (move_sentrybot_toward_point(m, arm_way, g_frame_time * 4.0f)) {
                SET_STATE(SENTRYBOT_RAISES_ALARM, SENTRYBOT_ANIM_ALARM)
            }
            break;
        /* The alarm goes on at frame 12. After the animation it runs home. */
        case SENTRYBOT_RAISES_ALARM:
            if (m->seq == m->next_seq && get_moby_anim_frame(m) >= 12.0f) {
                set_sentrybot_alarm_duration(MOBY_AT(vars->alarm), 180);
            }
            if (ANIM_ENDED(m)) {
                set_sentrybot_alarm_duration(MOBY_AT(vars->alarm), 180);
                TURN_TO(&target->pos.x, SENTRYBOT_RUNS_HOME, SENTRYBOT_ANIM_RUN);
            }
            break;
        /* Raises the arm, then shoots. */
        case SENTRYBOT_AIMS_B:
            vars->noticed_timer = 0;
            vars->attention_locked = 0;
            alert_visible_group_sentrybots(m);
            if (ANIM_ENDED(m)) {
                if (HERO_IS_IN_SCENE) {
                    SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)
                } else {
                    m->state = SENTRYBOT_SHOOTS_B;
                    vars->fired = 0;
                    PLAY_SEQ(m, SENTRYBOT_ANIM_SHOOT_B, 10)
                }
            }
            break;
        case SENTRYBOT_AIMS_A:
            vars->noticed_timer = 0;
            vars->attention_locked = 0;
            alert_visible_group_sentrybots(m);
            if (ANIM_ENDED(m)) {
                if (HERO_IS_IN_SCENE) {
                    SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)
                } else {
                    m->state = SENTRYBOT_SHOOTS_A;
                    vars->fired = 0;
                    PLAY_SEQ(m, SENTRYBOT_ANIM_SHOOT_A, 10)
                }
            }
            break;
        /* One shot with this arm, then the other arm aims. */
        case SENTRYBOT_SHOOTS_B:
            vars->noticed_timer = 0;
            vars->attention_locked = 0;
            alert_visible_group_sentrybots(m);
            SHOOT_WITH(joint_b, 2, sentrybot_shot_speed * g_frame_time)
            AFTER_SHOT(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
            break;
        case SENTRYBOT_SHOOTS_A:
            vars->noticed_timer = 0;
            vars->attention_locked = 0;
            alert_visible_group_sentrybots(m);
            SHOOT_WITH(joint_a, 3, -(sentrybot_shot_speed * g_frame_time))
            AFTER_SHOT(SENTRYBOT_AIMS_B, SENTRYBOT_ANIM_AIM_B, SENTRYBOT_AIMS_B, SENTRYBOT_ANIM_AIM_B)
            break;
        /* Stands and looks for the hero. Aims when it sees them, runs to the next point of its path when it cannot,
           and goes home when the alert is over. */
        case SENTRYBOT_GUARDS:
            if (HERO_IS_IN_SCENE) {
                SET_STATE(SENTRYBOT_GOES_HOME, SENTRYBOT_ANIM_WALK)
                if (vars->alarm != -1) {
                    Moby *alarm = MOBY(vars->alarm);
                    if (((SentrybotAlarmVars *)alarm->pvars)->on != 0)
                        set_sentrybot_alarm_duration(alarm, -1);
                }
            } else {
                int result = vars->lock.result;
                if (result != LOCK_NONE && vars->lost_target == 0) {
                    TURN_TO(vars->lock.pos.f, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A);
                } else if (vars->alert_timer == 0) {
                    SET_STATE(SENTRYBOT_GOES_HOME, SENTRYBOT_ANIM_WALK)
                    if (vars->alarm != -1) {
                        Moby *alarm = MOBY(vars->alarm);
                        if (((SentrybotAlarmVars *)alarm->pvars)->on != 0)
                            set_sentrybot_alarm_duration(alarm, scale_ticks(30));
                    }
                } else if (vars->can_see != 0) {
                    if (result != LOCK_NONE && vars->lost_target == 0) {
                        TURN_TO(&target->pos.x, SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A);
                    } else {
                        TURN_TO(&target->pos.x, SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND);
                    }
                } else if (vars->patrol_path != -1) {
                    if (vars->at_point != 0) {
                        vars->patrol_point = (vars->patrol_point + 1) % *quartu_paths[vars->patrol_path];
                    }
                    vars->at_point = 0;
                    vars->wait_timer = scale_ticks(60);
                    WAKE_AND(SENTRYBOT_RUNS, SENTRYBOT_ANIM_RUN)
                }
            }
            break;
        /* Thrown by a hit. It gets up and aims, but blows up when it did not land on normal ground or fell more than
           5. */
        case SENTRYBOT_KNOCKED: {
            int result_flags = step_moby_motion(m, &vars->knock);
            if (result_flags & KNOCK_ANIM_ENDED) {
                probe_ground_height(&m->pos, 0, 0.5f);
                if (CollType() == GROUND_NONE && vars->home_pos.z - 5.0f < m->pos.z) {
                    if (HERO_IS_IN_SCENE) {
                        SET_STATE(SENTRYBOT_GUARDS, SENTRYBOT_ANIM_STAND)
                    } else {
                        WAKE_AND(SENTRYBOT_AIMS_A, SENTRYBOT_ANIM_AIM_A)
                    }
                    return;
                }
                TURN_FORCE_FIELD_OFF(force_field_a)
                TURN_FORCE_FIELD_OFF(force_field_b)
                Moby_PlaySound(13, 0, m);
                spawn_small_explosion(m, &m->pos, -1, 0.5f, 13.0f);
                SetDeathBits(m, 0, -1);
                DeleteMoby(m);
                return;
            } else if (result_flags & (KNOCK_LOST | KNOCK_NEVER)) {
                DeleteMoby(m);
                return;
            }
            break;
        }
        /* Thrown by the last hit, then it blows up. */
        case SENTRYBOT_DIES:
            if (step_moby_motion(m, &vars->knock) & (KNOCK_LOST | KNOCK_ANIM_ENDED | KNOCK_NEVER)) {
                TURN_FORCE_FIELD_OFF(force_field_a)
                TURN_FORCE_FIELD_OFF(force_field_b)
                Moby_PlaySound(13, 0, m);
                spawn_small_explosion(m, &m->pos, -1, 0.5f, 13.0f);
                SetDeathBits(m, 0, -1);
                DeleteMoby(m);
                return;
            }
            break;
    }
    update_sentrybot_joint_aim(m);
    /* How much it knows. The highest level of all Sentrybots in this frame goes to the hero. */
    if (vars->alert_timer != 0) {
        alert = 2;
    } else if (vars->lock.result != LOCK_NONE) {
        alert = 2;
    } else {
        alert = vars->sees_hologuise != 0;
    }
    frame = quartu_frame_count;
    if (frame != sentrybot_alert_frame || g_hero.glow_pulse_level < alert) {
        sentrybot_alert_frame = frame;
        g_hero.glow_pulse_level = alert;
    }
    /* Its colour goes up and down, the faster the more it knows. */
    alpha = 128;
    period = scale_ticks(170);
    if (alert == 2) {
        period = scale_ticks(50);
    } else if (alert == 1) {
        period = scale_ticks(90);
    }
    wave = FastSin((float)(quartu_frame_count % period) / IntToFloat(period) * 2.0f * DEG(180) + -DEG(180));
    {
        int red_wave = truncate_float_to_s32(wave * 20.0f);
        int green_wave = truncate_float_to_s32(wave * 70.0f);
        int blue_wave = truncate_float_to_s32(wave * 10.0f);
        int red = red_wave + 50;
        int blue = blue_wave + 20;
        int green = green_wave + 180;
        if (red > 255)
            red = 255;
        if (green > 255)
            green = 255;
        if (alert == 2) {
            color = (alpha << 24) | (blue << 16) | ((red / 2) << 8) | green;
        } else {
            color = (alpha << 24) | (blue << 16) | (green << 8) | red;
        }
    }
    m->glow_color = FastTweenColor(m->glow_color, color, 0.1f);
    {
        Vec4A *light = vars->lights;
        int i;
        for (i = 0; i < 3; i++) {
            moby_point_position(m, i + 4, light);
            light++;
        }
    }
    AddDrawCallback(draw_sentrybot_lights, m);
}

/* Turns a Sentrybot to a yaw, with the animation for that angle; after it comes `state` with `anim`. Up to 45 degrees
   it goes to them at once, and the result is 0. */
int begin_sentrybot_turn_toward_heading(Moby *m, SentrybotVars *vars, int state, int anim, float yaw) {
    float angle = -FastSubRots(m->rot.z, yaw);
    float turn;
    int turns = 1;
    vars->at_point = 0;
    vars->turn_start = m->rot.z;
    vars->turn_goal = yaw;
    vars->turn_angle = angle;
    vars->next_state = state;
    vars->next_anim = anim;
    if (angle > DEG(120) || angle < -DEG(120)) {
        m->state = SENTRYBOT_TURNS_AROUND;
        turn = vars->turn_angle;
        if (turn > 0.0f) {
            vars->turn_angle = turn + -DEG(360);
        }
        PLAY_SEQ(m, SENTRYBOT_ANIM_TURN_AROUND, 10)
    } else if (angle < -DEG(45)) {
        SET_STATE(SENTRYBOT_TURNS_RIGHT, SENTRYBOT_ANIM_TURN_RIGHT)
    } else if (angle > DEG(45)) {
        SET_STATE(SENTRYBOT_TURNS_LEFT, SENTRYBOT_ANIM_TURN_LEFT)
    } else {
        SET_STATE(state, anim)
        turns = 0;
    }
    return turns;
}

/* As begin_sentrybot_turn_toward_heading, to a point. */
void begin_sentrybot_turn_toward_point(Moby *m, SentrybotVars *vars, float *point, int state, int anim) {
    float yaw = fast_atan2(point[0] - m->pos.x, point[1] - m->pos.y);
    begin_sentrybot_turn_toward_heading(m, vars, state, anim, yaw);
}

/* Walks a Sentrybot to a point; it stops to turn when the point is more than 45 degrees off. 1 when it is there. */
int move_sentrybot_toward_point(Moby *m, float *point, float speed) {
    float *yaw = &m->rot.z;
    SentrybotVars *vars = (SentrybotVars *)m->pvars;
    float step[4];
    float goal_yaw;
    float point_yaw;
    goal_yaw = fast_atan2(point[0] - m->pos.x, point[1] - m->pos.y);
    SteerAngleWithVelocity(yaw, goal_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(720), g_frame_time_sq * DEG(720),
                           g_frame_time * DEG(400));
    point_yaw = fast_atan2(point[0] - m->pos.x, point[1] - m->pos.y);
    if (FastDiffRots(m->rot.z, point_yaw) < DEG(45)) {
        ApproachValue(&vars->speed, speed, g_frame_time_sq * 9.0f);
    } else {
        ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 9.0f);
    }
    step[0] = FastCos(m->rot.z) * vars->speed;
    step[1] = FastSin(m->rot.z) * vars->speed;
    step[2] = -(g_frame_time * 0.5f);
    MoveMobyWithCollision((int)m, (int)step, 0.5f, 0.5f, 0.0f, 0);
    return vec_distance_xy(&m->pos, point) < 0.2f;
}

/* Can a Sentrybot run to its alarm? Not when the alarm is on, when another one of its group is on the way to one, or
   when another one that saw the hero is closer to its own alarm. */
int can_sentrybot_go_to_alarm(Moby *m) {
    int number = ((SentrybotVars *)m->pvars)->alarm;
    Moby *alarm;
    float distance;
    short *entry;
    if (number == -1)
        return 0;
    alarm = MOBY_AT(number);
    if (((SentrybotAlarmVars *)alarm->pvars)->on != 0)
        return 0;
    if (m->group == NO_GROUP)
        return 1;
    distance = vec_distance_xy(&m->pos, &alarm->pos);
    entry = (short *)quartu_moby_groups[m->group];
    if (entry == 0)
        return 1;
    do {
        Moby *other = MOBY(GROUP_MOBY_NUMBER(entry));
        if (other->state == SENTRYBOT_RUNS_TO_ALARM)
            return 0;
        if (other->command == SENTRYBOT_SAW_HERO) {
            int other_alarm = ((SentrybotVars *)other->pvars)->alarm;
            if (other_alarm != -1) {
                if (vec_distance_xy(&other->pos, &MOBY_AT(other_alarm)->pos) < distance)
                    return 0;
            }
        }
    } while (*entry++ >= 0);
    return 1;
}

#define CLASS_TO_LOOK_AT 635 /* no level of the game has it */

/* The moby that a Sentrybot likes to look at: the closest one of its attention group that does something, within 8
   metres and 70 degrees, with nothing in between; 0 when there is none. Once one of them is in state 7 or 15, the angle
   and the 8 metres no longer count, for that one and all after it in the list. (BUG: the place it looks from
   goes up by a metre for each moby that it tests.) In the game it finds nothing: nine Sentrybots of Fleet
   have such a group, but no level has a moby of that class. */
Moby *find_sentrybot_attention_target(Moby *m) {
    SentrybotVars *vars = (SentrybotVars *)m->pvars;
    int best = 0;
    float best_distance;
    float from[4];
    float to[4];
    short *entry;
    int group = vars->attention_group;
    if (group == -1)
        return 0;
    entry = (short *)quartu_moby_groups[group];
    if (entry == 0)
        return 0;
    qcopy(from, &m->pos);
    from[2] += 1.0f;
    best_distance = 0.0f;
    do {
        int number = GROUP_MOBY_NUMBER(entry);
        Moby *other = MOBY(number);
        if (other->oclass == CLASS_TO_LOOK_AT && other->state >= 6 && other->state < 16) {
            float off = FastDiffRots(m->rot.z, fast_atan2(other->pos.x - m->pos.x, other->pos.y - m->pos.y));
            u8 state = MOBY(number)->state;
            if (state == 7 || state == 15)
                vars->attention_locked = 1;
            if (vars->attention_locked != 0 || off < DEG(70)) {
                qcopy(to, &MOBY(number)->pos);
                from[2] += 1.0f;
                if (coll_line(from, to, COLL_NO_SHAPES, 0, 0) == 0) {
                    float distance = fast_vec_dist(from, to);
                    if (best == 0 || distance < best_distance) {
                        best_distance = distance;
                        best = quartu_mobys + (number << 8);
                    }
                }
            }
        }
    } while (*entry++ >= 0);
    if (vars->attention_locked == 0) {
        if (best_distance > 8.0f)
            best = 0;
    }
    return (Moby *)best;
}

/* Can a Sentrybot go on to the next point of its path? It waits for those of its group that are still on the way to the
   same point or a later one. */
int can_sentrybot_advance_patrol(Moby *m) {
    u16 *entry;
    SentrybotVars *vars;
    if (m->group == NO_GROUP)
        return 1;
    entry = (u16 *)quartu_moby_groups[m->group];
    vars = (SentrybotVars *)m->pvars;
    if (entry == 0)
        return 1;
    do {
        Moby *other = MOBY(*entry & 0x7FFF);
        if (other->oclass == MOBY_CLASS_SENTRYBOT && other != 0 && other->state != MOBY_FREE &&
            other->state != MOBY_DELETED && other->command == SENTRYBOT_CALM) {
            SentrybotVars *other_vars = (SentrybotVars *)other->pvars;
            if (other_vars->at_point == 0 && other_vars->patrol_path != -1 &&
                other_vars->patrol_point >= vars->patrol_point)
                return 0;
        }
    } while (*(short *)entry++ >= 0);
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L15_0029B210);

/* Warns every Sentrybot of the group that can see this one: they know of the hero for five seconds, and look at this
   one. Without a group only it knows, for three seconds. */
void alert_visible_group_sentrybots(Moby *m) {
    float own_head[4];
    float other_head[4];
    SentrybotVars *vars = (SentrybotVars *)m->pvars;
    u16 *entry;
    int offset;
    int time;
    Moby *other;

    if (HERO_IS_IN_SCENE) {
        vars->alert_timer = 0;
        return;
    }
    if (m->group == NO_GROUP) {
        vars->alert_timer = scale_ticks(180);
        return;
    }
    entry = (u16 *)quartu_moby_groups[m->group];
    if (entry == 0)
        return;
    qcopy(own_head, &m->pos);
    own_head[2] = own_head[2] + 1.0f;
    do {
        offset = (*entry & 0x7FFF) << 8;
        other = (Moby *)(offset + quartu_mobys);
        if (*(s8 *)&other->state >= 0 && other->oclass == MOBY_CLASS_SENTRYBOT) {
            qcopy(other_head, &other->pos);
            other_head[2] = other_head[2] + 1.0f;
            if (coll_line(other_head, own_head, COLL_NO_SHAPES, 0, 0) == 0) {
                SentrybotVars *other_vars = (SentrybotVars *)((Moby *)(offset + quartu_mobys))->pvars;
                time = scale_ticks(300);
                other_vars->lost_target = 0;
                other_vars->alert_timer = time;
                set_sentrybot_attention_target(m, (Moby *)(quartu_mobys + offset));
            }
        }
    } while (*(short *)entry++ >= 0);
}

/* Lets the Sentrybot `other` look at `m` for three seconds. If it looks at another one already, only sometimes. */
void set_sentrybot_attention_target(Moby *m, Moby *other) {
    SentrybotVars *vars;
    if (m != other) {
        vars = (SentrybotVars *)other->pvars;
        if (vars->noticed_timer == 0 || random_integer_below(16) == 0) {
            vars->noticed = m;
            vars->noticed_timer = scale_ticks(180);
        }
    }
}

/* value, but not below -limit or above limit */
#define CLAMP_BOTH(value, limit) \
    if (limit < value)           \
        value = limit;           \
    else if (value < -limit)     \
        value = -limit;

#define SHOOTS_WITH_ARM_A ((unsigned int)(m->state - SENTRYBOT_AIMS_A) < 2)

/* Turns the head and the body of a Sentrybot to what it looks at: a moby of its attention group, another Sentrybot that
   noticed something, or the target. While it aims or shoots with arm A the body turns first, and the head only does the
   rest. */
void update_sentrybot_joint_aim(Moby *m) {
    SentrybotVars *vars = (SentrybotVars *)m->pvars;
    float target[4];
    float head[4];
    float way[4];
    float accel = 0.02f;
    float damping = 0.3f;
    float yaw, pitch;
    int looks = 0;
    if (vars->attention_locked != 0 && vars->attention != 0) {
        qcopy(target, &vars->attention->pos);
        looks = 1;
    } else if (vars->noticed_timer != 0 && vars->noticed != 0) {
        qcopy(target, &vars->noticed->pos);
        looks = 1;
    } else if (vars->sees_aim_point != 0) {
        qcopy(target, &vars->lock.body_point);
        looks = 1;
    }
    if (looks) {
        qcopy(head, &m->pos);
        head[2] += 1.0f;
        FastVecSub(way, target, head);
        yaw = FastSubRots(fast_atan2(way[0], way[1]), m->rot.z);
        pitch = -fast_atan2(vector_length_xy(way), way[2]);
        if (SHOOTS_WITH_ARM_A) {
            CLAMP_BOTH(yaw, DEG(90))
        } else {
            CLAMP_BOTH(yaw, DEG(60))
        }
        CLAMP_BOTH(pitch, DEG(30))
    } else {
        pitch = 0.0f;
        yaw = pitch;
    }
    if (SHOOTS_WITH_ARM_A) {
        vars->body.yaw = yaw;
        if (DEG(60) < yaw)
            vars->body.yaw = DEG(60);
        else if (yaw < -DEG(60))
            vars->body.yaw = -DEG(60);
        vars->head.yaw = yaw - vars->body.yaw;
    } else {
        vars->head.yaw = yaw * 0.7f;
        vars->body.yaw = yaw * 0.3f;
    }
    {
        float scale = g_frame_scale_sq;
        vars->head.pitch = pitch;
        update_joint_turn(m, &vars->head, 1, accel * scale, damping * scale);
    }
    update_joint_turn(m, &vars->body, 0, accel * g_frame_scale_sq, damping * g_frame_scale_sq);
}

extern float sentrybot_scale SDATA(sentrybot_scale);
/* Per second: */
extern float sentrybot_knock_gravity SDATA(sentrybot_knock_gravity);
extern float sentrybot_knock_rise_speed SDATA(sentrybot_knock_rise_speed);
extern float sentrybot_knock_speed SDATA(sentrybot_knock_speed);
extern float sentrybot_knock_drag SDATA(sentrybot_knock_drag);
extern float sentrybot_death_gravity SDATA(sentrybot_death_gravity);
extern float sentrybot_death_rise_speed SDATA(sentrybot_death_rise_speed);
extern float sentrybot_death_speed SDATA(sentrybot_death_speed);
extern float sentrybot_death_drag SDATA(sentrybot_death_drag);

/* Starts to throw the Sentrybot away from what hit it. `extra` is done between the two blocks. */
#define SET_KNOCKBACK(gravity_per_s, speed_per_s, rise_per_s, drag_per_s, top, land, extra) \
    {                                                                                       \
        float time;                                                                         \
        float time_sq;                                                                      \
        float speed;                                                                        \
        float rise_speed;                                                                   \
        float drag;                                                                         \
        float gravity;                                                                      \
        time = g_frame_time;                                                                \
        gravity = gravity_per_s;                                                            \
        time_sq = g_frame_time_sq;                                                          \
        gravity = gravity * time_sq;                                                        \
        speed = speed_per_s * time;                                                         \
        rise_speed = rise_per_s * time;                                                     \
        drag = drag_per_s * time;                                                           \
        extra vars->knock.gravity = gravity;                                                \
        vars->knock.speed = speed;                                                          \
        vars->knock.rise_speed = rise_speed;                                                \
        vars->knock.drag = drag;                                                            \
        vars->knock.top_anim_time = top;                                                    \
        vars->knock.land_anim_time = land;                                                  \
    }

#define THROW_AWAY(yaw_away, anim)                                                                                 \
    {                                                                                                              \
        float away = fast_atan2(m->pos.x - ((Moby *)hit->source)->pos.x, m->pos.y - ((Moby *)hit->source)->pos.y); \
        *(VecQuad *)push = *(VecQuad *)&hit->push;                                                                 \
        yaw_away = away;                                                                                           \
    }                                                                                                              \
    split_hit_push(push, &yaw_away, &vars->knock.speed, &vars->knock.rise_speed);                                  \
    InitKnockback(m, &vars->knock, yaw_away, anim, 1, 0);

/* Hits on a Sentrybot, and what it can see. A hit warns the others of its group, unless the hero is a vehicle or in
   disguise (vehicle_mode). The wrench always throws it away. Without health it dies. Then: is something between it and
   the hero, is the hero where it can see them, and are they dressed up as a robot? With `is_off` only the hits. */
void update_sentrybot_hit_response_and_target_visibility(Moby *m, int is_off) {
    SentrybotVars *vars = (SentrybotVars *)m->pvars;
    HitMessage *hit;
    float damage;
    int result;
    int response;
    float throw_yaw;
    float death_yaw;
    float gravity;
    int radius;
    float push[4]; /* then: where its eyes are */
    int *path;
    int field;
    u8 sees;

    if (m->state == SENTRYBOT_STARTS)
        return;
    m->scale = m->pclass->scale * sentrybot_scale;
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && m->state != SENTRYBOT_DIES) {
        if (g_hero.vehicle_mode == HERO_AS_RATCHET)
            alert_visible_group_sentrybots(m);
        vars->info.health -= damage;
        if (((Moby *)hit->source)->oclass == MOBY_CLASS_WRENCH)
            response = HIT_THROWS;
        if (vars->info.health <= 0.0f)
            response = HIT_KILLS;
        radius = truncate_float_to_s32(512.0f);
        gravity = sentrybot_knock_gravity * g_frame_time_sq;
        vars->knock.radius = radius;
        vars->knock.height = 0.5f;
        vars->knock.flags = 9;
        vars->knock.gravity = gravity;
        vars->knock.unk_3D = 0;
        switch (response) {
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->color_fade.color[0] = 250;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                SET_KNOCKBACK(sentrybot_knock_gravity, sentrybot_knock_speed, sentrybot_knock_rise_speed,
                              sentrybot_knock_drag, 5.0f, 10.0f,
                              ;)
                THROW_AWAY(throw_yaw, SENTRYBOT_ANIM_KNOCKED)
                m->state = SENTRYBOT_KNOCKED;
                m->command = SENTRYBOT_WAS_HIT;
                vars->color_fade.color[0] = 120;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                SET_KNOCKBACK(sentrybot_death_gravity, sentrybot_death_speed, sentrybot_death_rise_speed,
                              sentrybot_death_drag, 8.0f, 16.0f, m->flags &= 0xFFFF & ~MOBY_IS_TARGET;)
                THROW_AWAY(death_yaw, SENTRYBOT_ANIM_DIE)
                m->state = SENTRYBOT_DIES;
                m->command = SENTRYBOT_WAS_HIT;
                vars->color_fade.color[0] = 240;
                break;
        }
        StartColorFade(m, &vars->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->color_fade);
    if (is_off != 0)
        return;
    if (*(int *)&vars->info.taunter != 0) {
        float ticks;
        int frames;
        ticks = random_float_between(180.0f, 240.0f);
        frames = truncate_float_to_s32(scale_frames(ticks));
        *(int *)&vars->info.taunter = 0;
        vars->taunt_timer = (float)frames;
    }
    update_float_countdown(&vars->taunt_timer);
    if (fast_vec_dist(&m->pos, &g_hero.motion.body_center) < 64.0f) {
        field = 0;
        qcopy(push, &m->pos);
        push[2] += 1.0f;
        if (vars->force_field_a != -1)
            field = quartu_mobys + (vars->force_field_a << 8);
        vars->can_see = coll_line(push, &g_hero.motion.body_center, COLL_NO_SHAPES, field, 0) == 0;
    } else {
        vars->can_see = 0;
    }
    path = quartu_paths[vars->search_path];
    if (FindNearestEligibleMoby(128.0f, m, &vars->lock, 0, 0, path + 4, *path) != LOCK_NONE) {
        float target_yaw;
        sees = 0;
        target_yaw = YAW_TO_TARGET;
        if ((FastDiffRots(m->rot.z, target_yaw) < DEG(90) &&
             (g_hero.magnet_mode == 0 || absolute_float(m->pos.z - vars->lock.pos.f[2]) < 4.0f)) ||
            m->state == SENTRYBOT_AIMS_A || m->state == SENTRYBOT_SHOOTS_A) {
            sees = vars->can_see;
        }
        if (vars->lock.result == LOCK_DECOY)
            vars->decoy_count = vars->lost_target + 1;
        else if (g_hero.vehicle_mode != HERO_AS_HOLOGUISE)
            vars->decoy_count = 0;
        else if (vars->decoy_count >= 2)
            vars->lost_target = 1;
        vars->sees_aim_point = 1;
        if (sees == 0) {
            if (vars->can_see == 0)
                vars->lost_target = 1;
            vars->sees_aim_point = 0;
            vars->lock.result = LOCK_NONE;
            vars->sees_hologuise = 0;
        } else if (((vars->alert_timer == 0 || vars->lost_target != 0) && g_hero.vehicle_mode == HERO_AS_HOLOGUISE) ||
                   (vars->decoy_count != 0 && vars->lock.result != LOCK_DECOY)) {
            vars->lock.result = LOCK_NONE;
            vars->sees_hologuise = 1;
        } else if (g_hero.vehicle_mode != HERO_AS_HOLOGUISE && vars->lock.result != LOCK_NONE) {
            vars->lost_target = 0;
        }
        if (quartu_game_mode == GAME_MODE_CUTSCENE)
            vars->lock.result = LOCK_NONE;
    } else {
        vars->sees_aim_point = 0;
        vars->lost_target = 1;
        vars->sees_hologuise = 0;
    }
    if (*(int *)&vars->lock.moby == 0)
        *(int *)&vars->lock.moby = *(int *)&g_hero.moby;
}

/* Draws the three lights of a Sentrybot in the colour of its glow. */
void draw_sentrybot_lights(Moby *m) {
    int color = (m->glow_color & 0xFFFFFF) | 0x30000000;
    Vec4A *light = ((SentrybotVars *)m->pvars)->lights;
    int i;
    for (i = 2; i >= 0; i--) {
        draw_glow_facing_camera(light, color, 0.2f, 0.08f);
        light++;
    }
}

extern u8 hero_vehicle_mode[]; /* g_hero.vehicle_mode */
extern void spawn_rocket_glow(Moby *);

/* ---- Rocket of the Blarg elite commando ---- */

#define HIT_FROM_ROCKET (HIT_FROM_MOBY | HIT_HURTS_HERO | 2) /* what 2 means is not known */

/* The rocket of a Blarg elite commando: flies straight on and turns around itself, until it hits something or its time
   is over. Against Giant Clank four of five times it does no damage.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00278fd8.c, FUN_L15_0029ac30. */
void blarg_elite_commando_rocket_update(Moby *m) {
    RocketVars *vars = (RocketVars *)m->pvars;
    float next[4];
    float back[4];
    HitInfo hit;
    float damage;
    if (vars->sound_played == 0) {
        if (fast_vec_dist(&m->pos, quartu_camera_pos) < 15.0f) {
            Sound_PlayClassSound(9, 0, m, MOBY_CLASS_BLARG_ELITE_COMMANDO);
            vars->sound_played = 1;
        }
    }
    if (m->state != 0)
        return;
    damage = 1.0f;
    m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(360));
    FastVecAdd(next, &m->pos, &vars->velocity);
    FastVecScale(back, &vars->velocity, -2.0f);
    FastVecAdd(back, back, &m->pos);
    if (hero_vehicle_mode[0] == HERO_AS_GIANT_CLANK && random_integer_below(5) != 0)
        damage = 0.0f;
    make_hit_descriptor(&hit, m, HIT_FROM_ROCKET, damage, vars);
    hit.source_class = m->oclass;
    if (coll_line(back, next, COLL_BOTH_SIDES, m, &hit) != 0 || fast_dec_timer(&vars->life) != 0) {
        if (quartu_coll_hit_moby[0] != (int)vars->owner) {
            Sound_PlayClassSound(8, 0, m, MOBY_CLASS_BLARG_ELITE_COMMANDO);
            spawn_rocket_glow(m);
            DeleteMoby(m);
            return;
        }
    }
    qcopy(&m->pos, next);
    spawn_rocket_trail(m);
}

/* The trail of the rockets. KEPT: ints and floats, declared as shorts. */
extern short rocket_trail_start_color, rocket_trail_end_color, rocket_trail_start_size, rocket_trail_end_size;
extern short rocket_trail_in_ticks_min, rocket_trail_in_ticks_max, rocket_trail_mid_ticks_min,
    rocket_trail_mid_ticks_max;
extern short rocket_trail_out_ticks_min, rocket_trail_out_ticks_max, rocket_trail_start_spread_speed,
    rocket_trail_end_spread_speed;
extern short rocket_trail_start_velocity_scale, rocket_trail_end_velocity_scale, rocket_trail_texture;

#define TRAIL_FLOAT(name) (*(float *)&rocket_trail_##name)
#define TRAIL_INT(name) (*(int *)&rocket_trail_##name)
#define TRAIL_TIME(name)   \
    truncate_float_to_s32( \
        scale_frames(random_float_between(TRAIL_FLOAT(name##_ticks_min), TRAIL_FLOAT(name##_ticks_max))))

/* Adds a piece to the trail of a rocket: it changes from one speed, size and colour to another. */
void spawn_rocket_trail(Moby *m) {
    float spread_way[4];
    float way_a[4];
    float way_b[4];
    char *velocity = (char *)m->pvars;
    float spread;
    int time_a, time_b, time_c;
    spread = TRAIL_FLOAT(start_spread_speed);
    spread *= g_frame_time;
    FastVecScale(way_a, velocity, TRAIL_FLOAT(start_velocity_scale));
    random_vector(spread_way, spread, spread);
    FastVecAdd(way_a, way_a, spread_way);
    spread = TRAIL_FLOAT(end_spread_speed);
    spread *= g_frame_time;
    FastVecScale(way_b, velocity, TRAIL_FLOAT(end_velocity_scale));
    random_vector(spread_way, spread, spread);
    FastVecAdd(way_b, way_b, spread_way);
    way_a[3] = TRAIL_FLOAT(start_size);
    way_b[3] = TRAIL_FLOAT(end_size);
    time_a = TRAIL_TIME(in);
    time_b = TRAIL_TIME(mid);
    time_c = TRAIL_TIME(out);
    PartType02Spawn(&m->pos, way_a, way_b, TRAIL_INT(start_color), TRAIL_INT(end_color), time_a, time_b, time_c,
                    TRAIL_INT(texture));
}

extern int rocket_glow_time SDATA(rocket_glow_time);
extern float rocket_glow_size SDATA(rocket_glow_size);
extern u8 rocket_glow_red;
extern u8 rocket_glow_green;
extern u8 rocket_glow_blue;
extern u8 rocket_glow_alpha;

/* The flash where a rocket explodes. */
void spawn_rocket_glow(Moby *m) {
    Vec4f *pos = &m->pos;
    int time = scale_ticks(rocket_glow_time);
    spawn_glow_particle(m, pos, &quartu_zero_vec, rocket_glow_size, time, rocket_glow_red, rocket_glow_green,
                        rocket_glow_blue, rocket_glow_alpha);
}

/* ---- Missile, hit and charged blast of Giant Clank ---- */

extern FlashLight clank_missile_flash;
extern BurstColors clank_missile_burst_colors_a; /* the colour of a spark at first */
extern BurstColors clank_missile_burst_colors_b; /* and at the end */
extern int quartu_visibomb_render_override_active MACRO_ADDR;
extern float quartu_cpu_frame_load MACRO_ADDR;
extern u8 *quartu_part_type23_textures;
extern char quartu_active_homing_missiles[];
extern CollisionHit quartu_coll_hit;
extern Moby *quartu_coll_sphere_moby_hits[];
extern CameraSystem l15_camera;

/* A random way, each part from -1 to 1. KEPT: goes through `work`. */
#define RANDOM_WAY(way, work)                    \
    *(VecQuad *)work = 0;                        \
    work[0] = random_float_between(-1.0f, 1.0f); \
    work[1] = random_float_between(-1.0f, 1.0f); \
    work[2] = random_float_between(-1.0f, 1.0f); \
    *(VecQuad *)way = *(VecQuad *)work;

#define MISSILE_GLOW(size, ticks, red, green, blue, alpha)                                   \
    ((void (*)(void *, void *, void *, float, int, int, int, int, int))spawn_glow_particle)( \
        m, &m->pos, bounce, size, scale_ticks(ticks), red, green, blue, alpha);

/* A missile of Giant Clank. It turns to its target, or to where the target will be when it gets there; leaves smoke;
   and explodes where it hits something. Without a target it flies on. It is gone after its time or 260 metres from the
   hero. The explosion hurts all mobys within two metres, throws sparks (along the wall, if it is one) and shakes the
   camera. */
void giant_clank_missile_update(Moby *m) {
    FlashLight flash;
    float spark_way[4];
    float old_pos[4];
    float bounce[4];
    float normal[4];
    float smoke_pos[4];
    float velocity[4];
    float wall_way[4];
    float carry[4];
    Moby *owner;
    MissileVars *vars;
    Moby *target;
    Hero *hero;
    float yaw;
    float pitch;
    int spark_index;

    flash = clank_missile_flash;
    owner = 0;
    *(VecQuad *)normal = 0;
    normal[2] = g_frame_time * 8.0f;
    *(VecQuad *)bounce = *(VecQuad *)normal;
    *(VecQuad *)normal = 0;
    normal[2] = 1.0f;
    vars = (MissileVars *)m->pvars;
    /* Faster and faster up to its full speed. The part of the speed that came from the ground below the hero gets
       less. */
    target = vars->target;
    vars->speed = vars->speed + (vars->full_speed - vars->speed) / 10.0f * g_frame_scale_sq;
    FastDecTimer(&vars->carry_timer);
    {
        float qa = IntToFloat(vars->carry_timer);
        float qb = IntToFloat(vars->carry_frames);
        FastVecScale(carry, &g_hero.motion.platform_carry, qa / qb);
    }
    {
        float delta[4];
        float target_way[4];
        float target_pos[4];
        float aim[4];
        /* a mark on the target, smaller when it is far away */
        if (quartu_visibomb_render_override_active != 0 && target != 0) {
            float far = fast_vec_dist(quartu_camera_pos, &target->pos) / 50.0f;
            qcopy(delta, &target->pos);
            delta[2] = delta[2] + vars->aim_height;
            queue_sprite(m, 0xFF0FFFFF, absolute_float(0.5f - far * 0.35f), 0.0f, delta, 13, -1, 90.0f, 4);
        }
        /* Where it should point: to the target, not in the first frames. */
        if (target != 0 && vars->life < scale_ticks(150) - scale_ticks(0) && *(s8 *)&target->state >= 0) {
            float ahead = 0.0f;
            qcopy(target_pos, &target->pos);
            target_pos[2] = target_pos[2] + vars->aim_height;
            FastVecSub(delta, target_pos, &m->pos);
            if (vars->aims_ahead != 0) {
                /* when does it meet the target? time * speed = distance, a quadratic equation */
                float qa, qb, qc, time_a, time_b, root;
                FastVecSub(target_way, target_pos, &vars->aim_pos);
                vec3_sub_in_place_second_arg(aim, target_way, carry);
                qcopy(&vars->aim_pos, target_pos);
                qc = lensq_cc2e8(target_way);
                qb = (target_way[0] * delta[0] + target_way[1] * delta[1] + target_way[2] * delta[2]) * -2.0f;
                qa = vars->speed * vars->speed - qc;
                qc = -lensq_cc2e8(delta);
                root = square_root(qb * qb - qa * 4.0f * qc);
                time_a = (-qb + root) / (qa + qa);
                time_b = (-qb - root) / (qa + qa);
                if (time_a > 0.0f && time_b > 0.0f) {
                    if (time_b < time_a)
                        ahead = time_a;
                    else
                        ahead = time_b;
                } else if (time_a > 0.0f) {
                    ahead = time_a;
                } else if (time_b > 0.0f) {
                    ahead = time_b;
                } else {
                    ahead = -1.0f;
                }
            }
            if (ahead > 0.0f && ahead < (float)scale_ticks(150)) {
                FastVecScale(aim, target_way, ahead);
                FastVecAdd(aim, aim, delta);
                yaw = fast_atan2(aim[0], aim[1]);
                pitch = -fast_atan2(vector_length_xy(aim), aim[2]);
            } else {
                yaw = fast_atan2(delta[0], delta[1]);
                pitch = -fast_atan2(vector_length_xy(delta), delta[2]);
            }
        } else {
            if (vars->life < scale_ticks(150) - scale_ticks(0)) {
                yaw = vars->yaw;
                pitch = vars->pitch;
            } else {
                yaw = m->rot.z;
                pitch = m->rot.y;
            }
        }
        /* Turns there, a bit faster with a target. */
        if (target != 0) {
            m->rot.z = SpringTurn(m->rot.z, yaw, &vars->yaw_velocity, g_frame_time_sq * DEG(360),
                                  g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
            m->rot.y = SpringTurn(m->rot.y, pitch, &vars->pitch_velocity, g_frame_time_sq * DEG(360),
                                  g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
        } else {
            m->rot.z = SpringTurn(m->rot.z, yaw, &vars->yaw_velocity, g_frame_time_sq * DEG(360),
                                  g_frame_time_sq * DEG(180), g_frame_time * DEG(270));
            m->rot.y = SpringTurn(m->rot.y, pitch, &vars->pitch_velocity, g_frame_time_sq * DEG(360),
                                  g_frame_time_sq * DEG(180), g_frame_time * DEG(270));
        }
        {
            struct PartBase *smoke;
            /* Smoke and a spark behind it. */
            BuildSphericalOffset(velocity, vars->speed, m->rot.z, -m->rot.y);
            RANDOM_WAY(delta, target_way)
            vec_scale_to_length(delta, delta, random_float_between(0.1f, 0.2f) * g_frame_time);
            vec_scale_to_length(smoke_pos, velocity, -random_float_between(g_frame_time * 0.1f, g_frame_time));
            FastVecAdd(delta, delta, smoke_pos);
            vec_scale_to_length(smoke_pos, velocity, random_float_between(0.0f, 1.0f) * vars->speed);
            FastVecAdd(smoke_pos, smoke_pos, &m->pos);
            smoke = (struct PartBase *)spawn_cloud_particle(smoke_pos, delta, scale_ticks(60), 127, 0x606060, 3,
                                                            40000.0f, 1000.0f, 1.0f, -0.0002f, 0.0f);
            if (smoke != 0) {
                smoke->texture = *quartu_part_type23_textures;
                smoke->blend = PART_BLENDS;
            }
            spawn_cloud_particle(&m->pos, delta, scale_ticks(6), 127, 0xB0B0B0, 3, 40000.0f, 1000.0f, 1.0f, -0.0004f,
                                 0.0f);
            *(VecQuad *)target_way = 0;
            target_way[2] = 0.02f;
            transform_vector_by_basis(target_way, target_way, &m->rot_row0);
            rotate_vector_around_axis(target_way, target_way, &m->rot_row0, random_angle_radians());
            spawn_spark_particle(smoke_pos, target_way, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(5), 1, 20000.0f);
            qcopy(old_pos, &m->pos);
            add_vectors(delta, velocity, carry);
        }
    }
    FastVecAdd(&m->pos, &m->pos, velocity);
    /* outside of the level */
    if (m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f) {
        moby_index_list_remove(m, quartu_active_homing_missiles);
        DeleteMoby(m);
        return;
    }
    {
        HitInfo hit;
        /* What is on its way from the last place to this one? It stops there and explodes. With nothing there it is
           gone when its time is over or it is too far away. */
        hit.flags = HIT_FROM_HERO;
        hit.damage = 3.0f;
        hit.source = m;
        hit.has_push = 1;
        qcopy(&hit.push, velocity);
        vec_set_length_xy(&hit.push, &hit.push, 1.0f);
        hero = &g_hero;
        hit.push.f[3] = HIT_PUSH_MARK;
        hit.kind = HIT_KIND_BLAST;
        hit.source_class = m->oclass;
        hit.push.f[2] = 1.0f;
        hit.strength = 1;
        if (coll_line(old_pos, &m->pos, 0, hero->moby, &hit) != 0) {
            CollisionHit *result = &quartu_coll_hit;
            Moby *touched = (Moby *)result->moby;
            if (touched != 0) {
                if (touched != hero->moby && touched != vars->owner) {
                    m->command = MISSILE_HIT_MOBY;
                    qcopy(&m->pos, &result->point);
                    FastVecSub(wall_way, &result->corner_0, &result->corner_1);
                    owner = m;
                    vec_scale_to_length(wall_way, wall_way, 1.0f);
                    reflect_vector(bounce, velocity, &result->normal);
                    vec_scale_to_length(bounce, bounce, g_frame_time + g_frame_time);
                    vec_scale_to_length(normal, &result->normal, 1.0f);
                }
            } else if (result->surface > 0) {
                m->command = MISSILE_HIT_WALL;
                qcopy(&m->pos, &result->point);
                FastVecSub(wall_way, &result->corner_0, &result->corner_1);
                vec_scale_to_length(wall_way, wall_way, 1.0f);
                reflect_vector(bounce, velocity, &result->normal);
                vec_scale_to_length(bounce, bounce, g_frame_time + g_frame_time);
                vec_scale_to_length(normal, &result->normal, 1.0f);
            }
        } else if (fast_dec_timer(&vars->life) != 0 || vec_distance_xy(&m->pos, (float *)&hero->motion.pos) > 260.0f) {
            moby_index_list_remove(m, quartu_active_homing_missiles);
            DeleteMoby(m);
            return;
        }
        /* The explosion: first the hit for all that is near. */
        if (m->command != 0) {
            float way[4];
            float distance;
            CameraSystem *camera;
            int i, j;
            int hits = coll_sphere_mobys(&m->pos, 2.0f, COLL_BOTH_SIDES, m, 0);
            *(VecQuad *)way = *(VecQuad *)&m->pos;
            SendRadialMessageToMobys(m, way, quartu_coll_sphere_moby_hits, hits, (int)owner, HIT_FROM_BLAST,
                                     HIT_KIND_BLAST, 1, 3.0f, 1.0f, 1.0f);
            {
                float cross[16];
                float cross_sq[16];
                float turn[16];
                float part_b[16];
                float part_a[16];
                /* `cross` is the cross product with the normal as a matrix: for turns around the normal */
                float minus_y;
                cross[4] = -normal[2];
                cross[1] = normal[2];
                cross[0] = 0.0f;
                cross[8] = normal[1];
                minus_y = -normal[1];
                cross[9] = -normal[0];
                cross[2] = minus_y;
                cross[6] = normal[0];
                cross[12] = 0.0f;
                cross[5] = 0.0f;
                cross[13] = 0.0f;
                cross[10] = 0.0f;
                cross[14] = 0.0f;
                cross[3] = 0.0f;
                cross[7] = 0.0f;
                cross[11] = 0.0f;
                cross[15] = 0.0f;
                multiply_matrix(cross_sq, cross, cross);
                /* Ten sparks, from a wall along it, else to all sides. */
                for (spark_index = 0; spark_index < 10; spark_index++) {
                    if (m->command == MISSILE_HIT_WALL) {
                        float angle = random_angle_radians();
                        matrix4_scale(part_a, cross_sq, 1.0f - FastCos(angle));
                        matrix4_scale(part_b, cross, FastSin(angle));
                        matrix4_add(part_b, part_b, part_a);
                        set_identity_matrix(part_a);
                        matrix4_add(turn, part_b, part_a);
                        transform_vector(way, wall_way, turn);
                        vec_scale_to_length(way, way, random_float_between(8.5f, 16.5f) * g_frame_time);
                    } else {
                        float speed = random_float_between(8.5f, 16.5f) * g_frame_time;
                        float angle = random_angle_radians();
                        BuildSphericalOffset(way, speed, angle, random_angle_radians());
                    }
                    way[2] = way[2] + g_frame_time * 5.0f;
                    FastVecAdd(way, way, bounce);
                    spawn_falling_spark_particle(&m->pos, way, 0x4F007FFF, 0x1F00007F, 40000.0f,
                                                 random_int_between(scale_ticks(60), scale_ticks(120)), 1, -1, -1);
                }
                /* One spark to the camera, then fire, smoke and glows. How far the camera is away sets how much fire
                   there is and how fast it flies, and if there are two more glows. */
                {
                    float random[4];
                    {
                        RANDOM_WAY(way, random)
                    }
                }
                FastVecSub(spark_way, quartu_camera_pos, &m->pos);
                distance = FastVecLength(spark_way);
                spark_way[2] = spark_way[2] + distance * 0.5f;
                vec_scale_to_length(way, way, distance / 5.0f * g_frame_time);
                vec_scale_to_length(spark_way, spark_way, (distance + distance) * g_frame_time);
                FastVecAdd(way, way, spark_way);
                clamp_vec_length(way, way, g_frame_time * 10.0f);
                SpawnFallingSpark((char *)&m->pos, (char *)way, random_int_between(scale_ticks(60), scale_ticks(90)), 0,
                                  0);
                {
                    int bursts;
                    float closer;
                    if (distance < 6.0f) {
                        bursts = truncate_float_to_s32(distance) / 2;
                    } else {
                        bursts = 3;
                    }
                    closer = 0.0f;
                    if (distance < 7.0f)
                        closer = 7.0f - distance;
                    i = 0;
                    while (i < bursts) {
                        float size = random_float_between(8.0f, 10.0f) * g_frame_time - closer * g_frame_time;
                        BurstColors colors_a = clank_missile_burst_colors_a;
                        BurstColors colors_b = clank_missile_burst_colors_b;
                        int *color_a = &colors_a.color[random_integer_below(6)];
                        int *color_b = &colors_b.color[random_integer_below(6)];
                        int time_1 = random_int_between(scale_ticks(15), scale_ticks(20));
                        int time_2 = random_int_between(scale_ticks(25), scale_ticks(30));
                        int time_3, time_4;
                        spawn_fire_particle(&m->pos, bounce, *color_a, *color_b, 400000.0f, time_1, time_2, 0, 0, size);
                        time_3 = random_int_between(scale_ticks(5), scale_ticks(10));
                        time_4 = random_int_between(scale_ticks(15), scale_ticks(20));
                        spawn_fire_particle(&m->pos, bounce, 0x7FFFFFFF, 0xFFFFFF, 400000.0f, time_3, time_4, 0, 0,
                                            size * 0.5f);
                        i++;
                    }
                }
                for (j = 0; j < 10; j++) {
                    BurstColors colors_a = clank_missile_burst_colors_a;
                    BurstColors colors_b = clank_missile_burst_colors_b;
                    float spark[4];
                    {
                        float random[4];
                        RANDOM_WAY(spark, random)
                    }
                    vec_scale_to_length(spark, spark, random_float_between(0.0f, 3.0f) * g_frame_time);
                    {
                        int *color_a = &colors_a.color[random_integer_below(6)];
                        int *color_b = &colors_b.color[random_integer_below(6)];
                        spawn_smoke_particle(&m->pos, spark, *color_a, *color_b, 200000.0f,
                                             random_int_between(scale_ticks(20), scale_ticks(35)));
                    }
                }
                if (quartu_cpu_frame_load < 0.95f && 9.0f < distance) {
                    MISSILE_GLOW(4.0f, 15, 127, 127, 127, 32)
                    MISSILE_GLOW(4.0f, 24, 127, 127, 127, 32)
                }
                MISSILE_GLOW(4.0f, 20, 127, 127, 0, 48)
                MISSILE_GLOW(2.0f, 19, 255, 255, 255, 32)
                velocity[0] = 0.0f;
                /* The camera shakes, more when it is near. Then the sound, a light, and the missile is gone. */
                camera = &l15_camera;
                m->command = 0;
                if (distance < 20.0f) {
                    camera->shake[0].amplitude = 0.4f - distance * 0.0175f;
                } else {
                    camera->shake[0].amplitude = 0.050000012f;
                }
                {
                    int frames = scale_ticks(25);
                    CameraSystem *shaken = &l15_camera;
                    shaken->shake[0].frames = frames;
                }
                Moby_PlaySound(0, 0, m);
                spawn_flash_light(&flash, &m->pos, 0, 0);
                moby_index_list_remove(m, quartu_active_homing_missiles);
                DeleteMoby(m);
            }
        }
    }
}

#define HIT_FROM_SPHERE (HIT_FROM_MOBY | HIT_BREAKS_METAL)

/* A frame of the ball of a hit of Giant Clank (spawn_giant_clank_hit_sphere). */
void giant_clank_hit_sphere_update(Moby *m) {
    struct MobyClass *pclass = m->pclass;
    HitSphereVars *vars = (HitSphereVars *)m->pvars;
    float radius = m->scale / pclass->scale * 0.5f;
    void *pos;
    Hero *hero;
    radius = radius + vars->growth;
    m->scale = radius + radius;
    m->scale = m->scale * pclass->scale;
    if (vars->timer < scale_ticks(40))
        m->alpha = vars->timer * 127 / scale_ticks(40);
    hero = &g_hero;
    pos = &m->pos;
    MobySphereHitDirectional((int)hero->moby, radius, pos, HIT_FROM_SPHERE, (float)truncate_float_to_s32(vars->damage),
                             1.0f, HIT_KIND_WRENCH, 1, 0);
    if (fast_dec_timer(&vars->timer))
        DeleteMoby(m);
}

extern ScreenTint quartu_secondary_screen_overlay MACRO_ADDR;
extern ScreenTint quartu_screen_overlay MACRO_ADDR;
extern PointLight quartu_point_lights[];
extern u8 *quartu_part_type11_textures;
extern void *charged_blast_moby SDATA(charged_blast_moby);

/* Moby.state of the charged blast of Giant Clank */
enum ChargedBlastState { BLAST_CHARGES = 0, BLAST_FLIES = 1 };

#define HIT_FROM_CHARGED_BLAST (HIT_FROM_HERO | HIT_FROM_GIANT_CLANK)
#define BLAST_LIGHT (quartu_point_lights + vars->light)
#define RGBA(red, green, blue, alpha) (((alpha) << 24) | ((blue) << 16) | ((green) << 8) | (red))

/* The charged blast of Giant Clank. While he charges it, sparks fly into it, its light gets brighter and the screen
   darker. When he lets go it flies straight on for a second, gets bigger and bigger, and hits what it touches.
   BUG: the twelve flames follow FLICKER_AT_PVARS_E0, but its pvars (ChargedBlastVars) are only 0x30 long.
   (The three random parts of a colour are for blue, green and red, in this order.) */
void giant_clank_charged_blast_update(Moby *m) {
    float way[4];
    float work[4];
    float place[4];
    ChargedBlastVars *vars = (ChargedBlastVars *)m->pvars;

    switch (m->state) {
        case BLAST_CHARGES:
            if (vars->charging != 0 && g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
                float charge;
                int i;

                if (vars->charge_frames == 0) {
                    quartu_screen_overlay.on = 1;
                    quartu_screen_overlay.color.rgba = 0xFFFF00;
                }
                vars->charge_frames++;
                charge = IntToFloat(vars->charge_frames) / scale_frames(30.0f);
                if (charge > 1.0f)
                    charge = 1.0f;
                charge = charge * charge;
                for (i = 0; i < truncate_float_to_s32(charge * 10.0f); i++) {
                    int green;
                    int random;
                    int blue;

                    RANDOM_WAY(way, work)
                    green = random_int_between(79, 175);
                    random = random_int_between(79, 255);
                    blue = random > 255 ? 255 : random;
                    if (green > 255)
                        green = 255;
                    vec_scale_to_length(way, way, random_float_between(20.0f, 40.0f));
                    add_vectors(work, way, &m->pos);
                    spawn_pulled_streak_particle(RGBA(79, green, blue, 127), way, m);
                }
                if (vars->charge_frames < 50) {
                    int alpha = quartu_screen_overlay.color.part[3];

                    if (quartu_screen_overlay.blend == 0 && alpha == 255)
                        alpha = 37;
                    quartu_screen_overlay.blend = GS_BLEND_FIXED(31) | GS_BLEND_SUBTRACT;
                    if (alpha < 37 - scale_ticks(1))
                        alpha = alpha + scale_ticks(1);
                    else
                        alpha = 37;
                    quartu_screen_overlay.color.rgba = (quartu_screen_overlay.color.rgba & 0xFFFF00) | (alpha << 24);
                } else {
                    quartu_screen_overlay.color.rgba = quartu_screen_overlay.color.rgba | 0xFF000000;
                }
                if (vars->light != -1) {
                    float size;
                    int frames;

                    BLAST_LIGHT->pos.x = m->pos.x;
                    BLAST_LIGHT->pos.y = m->pos.y;
                    BLAST_LIGHT->pos.z = m->pos.z;
                    frames = vars->charge_frames;
                    if (frames > 50)
                        frames = 50;
                    if (frames < 0)
                        frames = 0;
                    BLAST_LIGHT->pos.w = IntToFloat(frames) * 7.0f / 50.0f;
                    size = IntToFloat(vars->charge_frames) / scale_frames(30.0f);
                    if (size > 1.0f)
                        size = 1.0f;
                    spawn_flash_particle(&quartu_point_lights[vars->light].pos, random_int_between(15, 47),
                                         random_int_between(47, 63), (unsigned char)random_int_between(63, 127),
                                         size * 4.0f * 210000.0f, 0.0f, scale_ticks(20));
                    BLAST_LIGHT->red = random_float_between(BLAST_LIGHT->red * 0.8f, BLAST_LIGHT->pos.w * 2.0f / 7.0f);
                    BLAST_LIGHT->green = random_float_between(
                        BLAST_LIGHT->red < BLAST_LIGHT->green * 0.8f ? BLAST_LIGHT->red : BLAST_LIGHT->green * 0.8f,
                        BLAST_LIGHT->red);
                } else if ((quartu_frame_count & 3) == 0) {
                    vars->light = allocate_packed_color_point_light_slot(&m->pos, 0.0f, 0.0f, 0);
                }
            } else {
                quartu_secondary_screen_overlay.on = 0;
                quartu_screen_overlay.on = 0;
                vars->charge_frames = 0;
                vars->velocity.f[0] = FastCos(g_hero.motion.rot.f[2]) * (g_frame_time * 40.0f);
                vars->velocity.f[1] = FastSin(g_hero.motion.rot.f[2]) * (g_frame_time * 40.0f);
                vars->velocity.f[2] = 0.0f;
                m->state = BLAST_FLIES;
                vars->fly_frames = 0;
            }
            break;
        case BLAST_FLIES: {
            float radius = g_frame_time * 40.0f * IntToFloat(vars->fly_frames) * 0.5f + 3.0f;
            int time;
            int hits;
            int color;

            vars->fly_frames++;
            if (vars->light != -1) {
                BLAST_LIGHT->pos.w = BLAST_LIGHT->pos.w * (frame_scale * -0.6f + 1.0f);
                if (BLAST_LIGHT->pos.w < 0.0001f) {
                    release_point_light_slot(vars->light);
                    vars->light = -1;
                }
            }
            /* KEPT: add_vectors moves the blast on by its velocity, inside of the test. It adds to its second argument
               and leaves the first alone. */
            if (scale_ticks(60) < vars->fly_frames || g_hero.vehicle_mode != HERO_AS_GIANT_CLANK ||
                (add_vectors(place, &m->pos, vars), m->pos.x < 2.0f) || m->pos.x > 1021.0f || m->pos.y < 2.0f ||
                m->pos.y > 1021.0f || m->pos.z < 2.0f || m->pos.z > 1021.0f) {
                DeleteMoby(charged_blast_moby);
                charged_blast_moby = 0;
                return;
            }
            hits = coll_sphere_mobys(&m->pos, radius, COLL_BOTH_SIDES, m, 0);
            *(VecQuad *)place = *(VecQuad *)&m->pos;
            SendRadialMessageToMobys(m, place, quartu_coll_sphere_moby_hits, hits, 0, HIT_FROM_CHARGED_BLAST,
                                     HIT_KIND_BOMB, 1, 20.0f, 1.0f, 1.0f);
            time = scale_ticks(60) - vars->fly_frames < scale_ticks(5) ? scale_ticks(60) - vars->fly_frames
                                                                       : scale_ticks(5);
            spawn_glow_on_moby_particle(radius * 0.5f * 210000.0f, m,
                                        (79 << 24) | (random_int_between(63, 127) << 16) |
                                            (random_int_between(47, 63) << 8) | random_int_between(15, 47),
                                        time, -1);
            random_spherical_offset(way, radius * g_frame_time, radius * 2.0f * g_frame_time);
            color = (127 << 24) | (random_int_between(63, 127) << 16) | (random_int_between(47, 63) << 8) |
                    random_int_between(15, 47);
            spawn_falling_spark_particle(&m->pos, way, color, 0x4F7F4F2F, 210000.0f, scale_ticks(45), 1,
                                         *quartu_part_type11_textures, -1);
            {
                int i;

                for (i = 0; i < 8; i++) {
                    Particle *particle;

                    random_spherical_offset(way, radius * g_frame_time, radius * 2.0f * g_frame_time);
                    random_spherical_offset(work, 0.0f, radius * 0.5f);
                    add_vectors(place, work, &m->pos);
                    particle = (Particle *)spawn_flicker_particle(work, way, 127, m);
                    if (particle != 0) {
                        particle->size = random_float_between(6000.0f, 32000.0f) * radius * 0.4f;
                    }
                }
            }
            {
                int i;

                for (i = 0; i < 12; i++) {
                    Particle *particle = (Particle *)spawn_flicker_particle(&m->pos, quartu_zero_vec, 127, m);

                    if (particle != 0) {
                        FlickerData *data = (FlickerData *)particle->data;

                        if (i == 2 && random_integer_below(8) == 0) {
                            particle->size = 180000.0f;
                        } else {
                            particle->size = random_float_between(80000.0f, 120000.0f);
                        }
                        particle->size = particle->size * radius;
                        particle->timer = scale_ticks(2);
                        data->inv_life = 1.0f / IntToFloat(particle->timer);
                        data->color = 0x7F7F7F;
                        data->mode = FLICKER_AT_PVARS_E0;
                    }
                }
            }
            break;
        }
    }
    vars->charging = 0;
}

/* KEPT: its address is made in another way here. */
extern int quartu_alarm_raised_m __asm__("D_L15_00161B40") MACRO_ADDR;
extern int seeking_mine_spark_time SDATA(seeking_mine_spark_time);
extern int seeking_mine_spark_color SDATA(seeking_mine_spark_color);
extern float seeking_mine_spark_size SDATA(seeking_mine_spark_size);
extern float seeking_mine_spark_height SDATA(seeking_mine_spark_height);
extern float seeking_mine_speed SDATA(seeking_mine_speed);

/* ---- Mines of the alarm ---- */

/* Moby.state of a mine that follows the hero */
enum SeekingMineState {
    SEEKING_MINE_STARTS = 0,
    SEEKING_MINE_OFF = 1, /* until an alarm sends it */
    SEEKING_MINE_RISES = 2,
    SEEKING_MINE_SEEKS = 3,
    SEEKING_MINE_EXPLODES = 4
};

typedef struct SeekingMineVars {
    u8 pad_00[100];
    f32 off_yaw; /* 0x64 it does not go straight to the hero but this much next to them */
    s32 timer; /* 0x68 */
    s32 *drawn_frame; /* 0x6C shared by all of them: the frame in which the last draw of their glows was asked for */
} SeekingMineVars;

extern void draw_seeking_mine_glows(Moby *);

#define HIT_FROM_SEEKING_MINE (HIT_FROM_MOBY | HIT_HURTS_HERO)

/* A mine that an alarm sent: it rises for a second, then floats after the hero for four, half a metre above the ground.
   It explodes when it gets there, when its time is over, or when something hits it. Without an alarm it is switched
   off. */
void hero_seeking_mine_update(Moby *m) {
    float way[4];
    float spark_pos[4];
    SeekingMineVars *vars;
    s32 *drawn_frame;
    Hero *hero;
    float dx;
    float dy;
    float cosine;
    float sine;
    float distance;
    float yaw;
    float ground;
    float above;
    int state;
    int ticks;
    int time;
    int whole_time;
    int angle;
    u8 life;

    vars = (SeekingMineVars *)m->pvars;
    if (MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0) != 0) {
        m->state = SEEKING_MINE_EXPLODES;
        m->hit_slot = MOBY_NO_HIT;
    }
    if (m->state != SEEKING_MINE_OFF) {
        random_vector(way, 0.0f, g_frame_time + g_frame_time);
        qcopy(spark_pos, &m->pos);
        spark_pos[2] = spark_pos[2] + seeking_mine_spark_height;
        if (quartu_alarm_raised_m == 0) {
            m->state = SEEKING_MINE_OFF;
            goto no_collision;
        }
        time = scale_ticks(seeking_mine_spark_time);
        whole_time = truncate_float_to_s32((float)time);
        life = (u8)whole_time;
        angle = random_integer_below(255);
        spawn_fading_glow_particle(spark_pos, way, seeking_mine_spark_color, life, (u8)angle, 0,
                                   seeking_mine_spark_size);
        drawn_frame = vars->drawn_frame;
        if (drawn_frame == 0 || *drawn_frame != quartu_frame_count) {
            if (drawn_frame != 0) {
                *drawn_frame = quartu_frame_count;
            }
            AddDrawCallback(draw_seeking_mine_glows, m);
        }
    }
    /* KEPT: a switch gives other bytes */
    state = m->state;
    if (state == SEEKING_MINE_RISES)
        goto rises;
    if (state < SEEKING_MINE_SEEKS) {
        if (state == SEEKING_MINE_STARTS)
            goto starts;
        return;
    }
    if (state == SEEKING_MINE_SEEKS)
        goto seeks;
    if (state == SEEKING_MINE_EXPLODES)
        goto explodes;
    return;

rises:
    m->pos.z = m->pos.z + (g_frame_time + g_frame_time);
    if (fast_dec_timer(&vars->timer) == 0)
        return;
    m->state = SEEKING_MINE_SEEKS;
    if (m->next_seq != 1) {
        ticks = scale_ticks(10);
        MobyBlendAnimation(m, 1, 0, ticks);
    }
    vars->timer = scale_ticks(240);
    return;

seeks:
    hero = &g_hero;
    dx = hero->motion.pos.f[0] - m->pos.x;
    dy = hero->motion.pos.f[1] - m->pos.y;
    yaw = FastAddRots(vars->off_yaw, fast_atan2(dx, dy));
    ground = hero->motion.near_ground_point.f[2];
    cosine = FastCos(yaw);
    way[0] = cosine * (seeking_mine_speed * g_frame_time);
    sine = FastSin(yaw);
    way[1] = sine * (seeking_mine_speed * g_frame_time);
    way[2] = 0.0f;
    above = m->pos.z - ground;
    if (0.6f < above) {
        way[2] = -(g_frame_time * 3.0f);
    } else if (above < 0.4f) {
        way[2] = g_frame_time * 3.0f;
    }
    MoveMobyWithCollision((int)m, (int)way, 0.25f, 0.25f, 0.0f, 0);
    distance = vec_distance_xy(&g_hero.motion.body_center, &m->pos);
    if (distance < 0.5f || fast_dec_timer(&vars->timer)) {
        m->state = SEEKING_MINE_EXPLODES;
        return;
    }
    if (m->next_seq != 1)
        return;
    if (ANIM_ENDED(m) == 0)
        return;
    ticks = scale_ticks(10);
    MobyBlendAnimation(m, 2, 0, ticks);
    return;

explodes:
    spawn_small_explosion(m, &m->pos, -1, 0.25f, 13.0f);
    MobySphereHitDirectional((int)m, 1.0f, &m->pos, HIT_FROM_SEEKING_MINE, 1.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);

starts:
    m->state = SEEKING_MINE_OFF;
    m->visible = 0;
    m->flags = m->flags | MOBY_HIDDEN;
no_collision:
    m->collision = 0;
}

/* Sends the first mine of a group that is off, from a metre below `pos`. 0 when all of them are on their way. */
int launch_seeking_mine(int group, void *pos) {
    short *entry = (short *)quartu_moby_groups[group];
    Hero *hero = &g_hero;
    do {
        Moby *mine = MOBY_AT(GROUP_MOBY_NUMBER(entry));
        if (mine->state == SEEKING_MINE_OFF) {
            SeekingMineVars *vars;
            mine->state = SEEKING_MINE_RISES;
            if (mine->next_seq != 0)
                MobyBlendAnimation(mine, 0, 0, 0);
            mine->flags |= MOBY_HIDDEN;
            mine->visible = 0;
            vars = (SeekingMineVars *)mine->pvars;
            mine->collision = mine->pclass->collision;
            vars->off_yaw = random_float_between(-15.0f, 15.0f) * DEG_TO_RAD;
            vars->timer = scale_ticks(60);
            qcopy(&mine->pos, pos);
            mine->pos.z -= 1.0f;
            mine->rot.z = fast_atan2(hero->motion.pos.f[0] - mine->pos.x, hero->motion.pos.f[1] - mine->pos.y);
            return 1;
        }
    } while (*entry++ >= 0);
    return 0;
}

extern QuadUv seeking_mine_glow_uvs[];
extern float seeking_mine_glow_corners[][4][4]; /* four pictures */
/* KEPT: a float, then the colours of the four pictures; declared as a short. */
extern short seeking_mine_spark_height_m __asm__("D_L15_00161544");

#define MINE_GLOW_TEXTURE 8

/* Draws the glow of each mine of the group that is on its way: four pictures that face the camera. */
void draw_seeking_mine_glows(Moby *m) {
    WorldQuad quad;
    float angles[4];
    float matrix[4][4]; /* the last row is the place */
    short *entry;
    CameraSystem *camera;
    int i, j, k;

    quad.tex0 = GetEffectTex(MINE_GLOW_TEXTURE);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_MIX;
    quad.clamp = GS_CLAMP_REPEAT;
    {
        QuadUv *uv = seeking_mine_glow_uvs;
        float *v = &quad.uv[0][1];
        float *u = &quad.uv[0][0];
        for (i = 3; i >= 0; i--) {
            *u = uv->u;
            *v = uv->v;
            uv++;
            u += 2;
            v += 2;
        }
    }
    entry = (short *)quartu_moby_groups[m->group];
    do {
        Moby *mine = (Moby *)(quartu_mobys + (GROUP_MOBY_NUMBER(entry) << 8));
        camera = &l15_camera;
        if (mine->state != SEEKING_MINE_OFF) {
            Vec4f *pos = &mine->pos;
            float distance;
            clear_vector(angles);
            angles[2] = fast_atan2(camera->pos.f[0] - mine->pos.x, camera->pos.f[1] - mine->pos.y);
            distance = vec_distance_xy(pos, &camera->pos);
            angles[1] = -fast_atan2(distance, camera->pos.f[2] - mine->pos.z);
            euler_to_matrix(matrix, angles);
            qcopy(matrix[3], pos);
            matrix[3][2] += *(float *)&seeking_mine_spark_height_m;
            matrix[3][3] = 1.0f;
            for (j = 0; j < 4; j++) {
                k = 0;
                do {
                    quad.color[k] = *(int *)(&seeking_mine_spark_height_m + 2 + j * 2);
                    qcopy_nc(quad.corner[k], seeking_mine_glow_corners[j][k]);
                    k++;
                } while (k < 4);
                draw_world_quad(&quad, matrix, 0);
            }
        }
    } while (*entry++ >= 0);
}

extern CheckpointState quartu_checkpoint_level_state;
extern u8 saved_mission_state[][16];
extern int level_moby_killed[][64];
extern u8 voice_pool[];
/* KEPT: as another type here. */
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern Moby *quartu_mobys_gp SDATA(D_L15_00160058);

extern void draw_force_field(Moby *);

/* ---- Force field ---- */

/* Moby.state of a force field */
enum ForceFieldState { FORCE_FIELD_STARTS = 0, FORCE_FIELD_ON = 1, FORCE_FIELD_FADES = 2, FORCE_FIELD_OFF = 3 };

/* Force field: a Sentrybot turns it off when it salutes or dies. Moby.command is its voice, 255 none. */
typedef struct ForceFieldVars {
    Vec4A spark_pos; /* 0x00 the point of it that is closest to the hero; 0: that is not on it */
    s32 linked; /* 0x10 the moby that takes it off together with itself, -1 none */
    s32 fade_frames; /* 0x14 */
} ForceFieldVars;

/* Was the moby with this save number not killed in an earlier game? */
static inline int is_not_saved_as_killed(u16 save_id) {
    return ((level_moby_killed[g_current_level_index_r][(short)save_id >> 5] >> (save_id & 31)) & 1) == 0;
}

/* A force field: hums and throws sparks while it is on, then fades in 60 frames. It is switched off when its linked
   moby is, or when its mission is over. (BUG: it fades in 60 frames but is drawn for 61, and in the
   last one the parts of its colour are a little below 0, which comes out as nearly 255.) */
void force_field_update(Moby *m) {
    ForceFieldVars *vars = (ForceFieldVars *)m->pvars;
    float way[4];
    float matrix[16];
    float spark[4];
    float velocity[4];
    float accel[4];

    switch (m->state) {
        case FORCE_FIELD_STARTS: {
            u16 save_id;
            m->flags |= MOBY_HIDDEN;
            m->visible = 0;
            save_id = m->save_id;
            if (quartu_checkpoint_level_state.mobys.killed[(short)save_id] == 0 && is_not_saved_as_killed(save_id)) {
                m->state = FORCE_FIELD_ON;
            } else {
                m->command = NO_VOICE;
                m->collision = 0;
                m->state = FORCE_FIELD_OFF;
            }
            break;
        }
        case FORCE_FIELD_ON: {
            int linked = vars->linked;
            if ((linked != -1 && quartu_mobys_gp[linked].state == FORCE_FIELD_FADES) ||
                saved_mission_state[g_current_level_index_r][m->mission] == MISSION_DONE) {
                turn_off_force_field((int)m);
            } else {
                VoicePoolRow *row = VOICE_ROW(m->command);
                float low, high, zero, one;
                int i;
                if (row->owner != m || row->state == 0) {
                    m->command = Moby_PlaySound(0, 4, m);
                }
                FastVecSub(way, &g_hero.motion.body_center, &m->pos);
                matrix_from_basis_rows(matrix, &m->rot_row0);
                transform_vector(way, way, matrix);
                way[0] = 0.0f;
                zero = way[0];
                i = 15;
                do {
                    int color, time_a, time_b, time_c;
                    low = -5.0f;
                    high = 5.0f;
                    one = 1.0f;
                    i--;
                    spark[0] = random_float_between(-0.25f, 0.25f);
                    spark[1] = random_float_between(low, high);
                    spark[2] = random_float_between(zero, high);
                    velocity[0] = zero;
                    velocity[1] = random_float_between(low, high);
                    velocity[2] = random_float_between(low, high);
                    accel[0] = zero;
                    accel[1] = random_float_between(low, high);
                    accel[2] = random_float_between(low, high);
                    transform_vector_by_basis(spark, spark, &m->rot_row0);
                    transform_vector_by_basis(velocity, velocity, &m->rot_row0);
                    transform_vector_by_basis(accel, accel, &m->rot_row0);
                    FastVecAdd(spark, spark, &m->pos);
                    vec_scale_to_length(velocity, velocity, one / (float)scale_ticks(30));
                    vec_scale_to_length(accel, accel, one / (float)scale_ticks(30));
                    velocity[3] = 0.125f;
                    {
                        int blue = random_integer_below(16);
                        int green = random_integer_below(32);
                        int red = random_integer_below(32);
                        int green_alpha = ((green + 96) << 8) | 0x60000000;
                        color = ((blue + 32) << 16) | green_alpha;
                        color |= red + 96;
                    }
                    time_a = truncate_float_to_s32((float)(scale_ticks(30) / 4));
                    time_b = truncate_float_to_s32((float)(scale_ticks(30) / 2));
                    time_c = truncate_float_to_s32((float)(scale_ticks(30) / 4));
                    spawn_three_phase_pulled_particle(spark, velocity, accel, color, 0x60808080, time_a, time_b, time_c,
                                                      m);
                } while (i >= 0);
                if (absolute_float(way[1]) < high && zero < way[2] && way[2] < high) {
                    transform_vector_by_basis(&vars->spark_pos, way, &m->rot_row0);
                    FastVecAdd(&vars->spark_pos, &vars->spark_pos, &m->pos);
                } else {
                    qzero(&vars->spark_pos);
                }
                AddDrawCallback(draw_force_field, m);
            }
            break;
        }
        case FORCE_FIELD_FADES:
            if ((vars->fade_frames)++ >= 61) {
                m->state = FORCE_FIELD_OFF;
            } else {
                qzero(&vars->spark_pos);
                AddDrawCallback(draw_force_field, m);
            }
            break;
    }
}

/* KEPT: a WorldQuad whose corners are moved as one. */
typedef struct ForceFieldQuad {
    VecQuad corner[4];
    s32 color[4];
    f32 uv[4][2];
    long clamp, tex0, tex1, alpha;
} ForceFieldQuad;

/* GS_REG_ALPHA of the even and of the odd layers, in its four parts. KEPT: ints, declared as shorts. */
extern short force_field_blend_a;
extern short force_field_blend_b;
extern short force_field_blend_c;
extern short force_field_blend_d;
extern int force_field_colors[]; /* by layer */
/* How the textures of each layer swing, along and across: how long one swing takes, in 360 frames, and with
   a cosine or a sine. */
extern float force_field_wave_lengths[][2];
extern int force_field_wave_is_cosine[][2];
extern float force_field_uvs[][2];
extern VecQuad force_field_top_corners[]; /* of the strip on top of it, a metre high */
extern VecQuad force_field_corners[];

#define FORCE_FIELD_LAYERS 6
#define FORCE_FIELD_TEXTURE 44

#define LAYER_BLEND(odd)                                                                                            \
    (long)*(int *)(&force_field_blend_a + odd * 2) | (long)*(int *)(&force_field_blend_b + odd * 2) << 2 |          \
        (long)*(int *)(&force_field_blend_c + odd * 2) << 4 | (long)*(int *)(&force_field_blend_d + odd * 2) << 6 | \
        GS_BLEND_FIXED(128)

#define SET_LAYER_COLOR(value)         \
    second.color[2] = value;           \
    second.color[0] = second.color[2]; \
    first.color[3] = second.color[2];  \
    first.color[2] = second.color[2];  \
    first.color[1] = second.color[2];  \
    first.color[0] = second.color[2];

/* Draws a force field: six layers, each a tenth of a metre behind the other, whose textures swing, and for each a strip
   on top that fades out upwards. */
void draw_force_field(Moby *m) {
    ForceFieldQuad first, second;
    float matrix[12] __attribute__((aligned(16)));
    float position[4] __attribute__((aligned(16)));
    ForceFieldVars *vars = (ForceFieldVars *)m->pvars;
    int layer, corner, axis, part;
    float *place;
    float *first_uv1, *first_uv3, *second_uv0, *second_uv1;
    int next_layer;
    int layer_offset;
    float *second_uv2, *second_uv3;
    VecQuad *second_corners;
    float (*first_uv)[2];

    copy_matrix_rotation(matrix, &m->rot_row0);
    qcopy(position, &m->pos);
    position[3] = 1.0f;
    first.tex0 = ((long (*)(int))GetEffectTex)(FORCE_FIELD_TEXTURE);
    first.tex1 = GS_TEX1_SMOOTH;
    first.clamp = GS_CLAMP_REPEAT;
    second.tex0 = ((long (*)(int))GetEffectTex)(FORCE_FIELD_TEXTURE);
    second_corners = second.corner;
    first_uv = first.uv;
    second_uv0 = second.uv[0];
    first_uv1 = first.uv[1];
    second_uv1 = second.uv[1];
    second_uv2 = second.uv[2];
    first_uv3 = first.uv[3];
    second_uv3 = second.uv[3];
    second.clamp = GS_CLAMP_REPEAT;
    second.tex1 = GS_TEX1_SMOOTH;
    second.color[3] = 0;
    second.color[1] = 0;
    for (corner = 0; corner < 4; corner++) {
        qcopy(&first.corner[corner], &force_field_corners[corner]);
        qcopy(&second_corners[corner], &force_field_top_corners[corner]);
    }
    for (layer = 0; layer < FORCE_FIELD_LAYERS; layer = next_layer) {
        int odd = layer & 1;
        first.alpha = LAYER_BLEND(odd);
        second.alpha = LAYER_BLEND(odd);
        if (vars->fade_frames != 0) {
            SET_LAYER_COLOR(FastTweenColor(force_field_colors[layer], 0, (float)vars->fade_frames / 60.0f))
        } else {
            SET_LAYER_COLOR(force_field_colors[layer])
        }
        corner = 0;
        layer_offset = layer * 8;
        next_layer = layer + 1;
        for (; corner < 4; corner++) {
            float *uv = (float *)(corner * 8 + (unsigned int)first_uv);
            float *length = (float *)((char *)force_field_wave_lengths + layer_offset); /* of a swing, in 360 frames */
            int wave_offset = layer_offset;
            int uv_offset = corner * 8;
            axis = 1;
            do {
                int period, is_cosine;
                float angle, swing;
                float size;
                float to_radians;
                axis--;
                period = truncate_float_to_s32(*length * 360.0f);
                angle = IntToFloat(quartu_rendered_frame_count % period) / *length - 180.0f;
                length++;
                is_cosine = *(int *)((char *)force_field_wave_is_cosine + wave_offset);
                wave_offset += 4;
                to_radians = DEG(1);
                size = 0.125f;
                if (is_cosine != 0) {
                    angle = FastCos(angle * to_radians);
                } else {
                    angle = FastSin(angle * to_radians);
                }
                swing = angle * size;
                *uv++ = *(float *)((char *)force_field_uvs + uv_offset) + swing;
                uv_offset += 4;
            } while (axis >= 0);
        }
        for (part = 0; part < 2; part++) {
            float width = (float)part * 0.125f;
            second_uv0[part] = first_uv1[part];
            second_uv1[part] = first_uv1[part] + width;
            second_uv2[part] = first_uv3[part];
            second_uv3[part] = first_uv3[part] + width;
        }
        place = matrix;
        draw_world_quad(&first, place, 0);
        draw_world_quad(second_corners, place, 0);
        for (corner = 0; corner < 4; corner++) {
            ((float *)&first.corner[corner])[0] += 0.1f;
            ((float *)&second_corners[corner])[0] += 0.1f;
        }
    }
}

extern s32 g_current_level_index SDATA(g_current_level_index);
extern CheckpointState quartu_current_level_state;
extern u8 quartu_mission_state_at_load[] MACRO_ADDR;

/* Turns a force field off for good (it stays off after the hero dies, when its mission allows that), and its sound too.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00278fd8.c, FUN_L15_002a35d8. */
void turn_off_force_field(int address) {
    Moby *m = (Moby *)address;
    s32 voice;
    m->collision = 0;
    quartu_current_level_state.mobys.killed[(s16)m->save_id] = m->mission + 2;
    if (m->mission == MISSION_NONE || (quartu_mission_state_at_load[m->mission] != 255 &&
                                       saved_mission_state[g_current_level_index][m->mission] == MISSION_DONE)) {
        quartu_checkpoint_level_state.mobys.killed[(s16)m->save_id] = m->mission + 2;
    }
    if (m->command != NO_VOICE) {
        VoicePoolRow *row;
        voice = m->command;
        row = VOICE_ROW(voice);
        if (row->owner == m && row->state != 0) {
            Sound_StopSlot(voice);
        }
    }
    m->command = NO_VOICE;
    m->state = FORCE_FIELD_FADES;
}

extern int spiderbot_spark_count SDATA(spiderbot_spark_count);
extern float spiderbot_spark_size SDATA(spiderbot_spark_size);
extern float spiderbot_spark_time SDATA(spiderbot_spark_time);
extern void draw_spiderbot_beam();

/* ---- Spiderbot ---- */

/* Moby.state of a Spiderbot */
enum SpiderbotState {
    SPIDERBOT_STARTS = 0,
    SPIDERBOT_CIRCLES = 1, /* around home_pos, like on the inside of a pipe */
    SPIDERBOT_SWINGS = 2, /* a half circle there and back, like inside of a pipe */
    SPIDERBOT_GOES_STRAIGHT = 3 /* there and back */
};

/* Spiderbot: a robot that walks on walls and sends a beam of 12 metres along its own up axis. */
typedef struct SpiderbotVars {
    Vec4A home_pos; /* 0x00 the middle of its way */
    Vec4A beam_end; /* 0x10 */
    s32 way; /* 0x20 0 circles, 1 straight on, 2 straight up, 3 swings, 4 swings but is turned by a quarter */
    f32 radius; /* 0x24 of its way */
    f32 angle; /* 0x28 where on its way it is */
    f32 heading; /* 0x2C */
    f32 speed; /* 0x30 metres per second */
} SpiderbotVars;

#define SPIDERBOT_CIRCLE_STEP \
    vars->angle =             \
        FastAddRots(vars->angle, 360.0f / (vars->radius * DEG(360) / vars->speed) * DEG_TO_RAD * g_frame_time);

/* Puts it on its circle. The callers then turn its own up axis to the middle. */
#define SPIDERBOT_PUT_ON_CIRCLE(around)                   \
    side[0] = FastCos(vars->heading);                     \
    side[1] = FastSin(vars->heading);                     \
    side[2] = 0.0f;                                       \
    rotate_vector_around_axis(place, beam, side, around); \
    FastVecAdd(sum, &vars->home_pos, place);              \
    *(VecQuad *)&m->pos = *(VecQuad *)sum;                \
    angles[2] = FastAddRots(vars->heading, DEG(90));

#define SPIDERBOT_TURN                      \
    euler_to_matrix(matrix, angles);        \
    copy_matrix3x4(&m->rot_row0, matrix);   \
    normalize_vector_triplet(&m->rot_row0); \
    m->flags |= MOBY_OWN_MATRIX;

#define HIT_FROM_SPIDERBOT (HIT_FROM_MOBY | HIT_HURTS_HERO)

/* A frame of a Spiderbot: walks on, hits what its beam touches, and adds sparks that fly along the beam, both ways. */
void spiderbot_update(Moby *m) {
    float old_pos[4];
    float place[4];
    float beam[4];
    float side[4];
    SpiderbotVars *vars = (SpiderbotVars *)m->pvars;
    *(VecQuad *)old_pos = *(VecQuad *)&m->pos;
    {
        float angles[4];
        float matrix[16];
        float sum[4];
        switch (m->state) {
            case SPIDERBOT_STARTS:
                *(VecQuad *)&vars->home_pos = *(VecQuad *)old_pos;
                m->anim_speed = vars->speed / 1.5f;
                vars->angle = vars->angle * DEG_TO_RAD;
                if (vars->way == 0) {
                    m->state = SPIDERBOT_CIRCLES;
                    vars->heading = m->rot.z;
                } else if (vars->way >= 3) {
                    m->state = SPIDERBOT_SWINGS;
                    vars->heading = m->rot.z;
                } else {
                    m->state = SPIDERBOT_GOES_STRAIGHT;
                }
                break;
            case SPIDERBOT_CIRCLES: {
                *(VecQuad *)side = 0;
                side[2] = vars->radius;
                *(VecQuad *)angles = 0;
                *(VecQuad *)beam = *(VecQuad *)side;
                SPIDERBOT_CIRCLE_STEP
                m->anim_speed = vars->speed / 1.5f;
                SPIDERBOT_PUT_ON_CIRCLE(vars->angle)
                angles[1] = FastAddRots(-vars->angle, DEG(180));
                SPIDERBOT_TURN
                break;
            }
            case SPIDERBOT_SWINGS: {
                float before;
                float after;
                *(VecQuad *)side = 0;
                side[2] = -vars->radius;
                *(VecQuad *)angles = 0;
                *(VecQuad *)beam = *(VecQuad *)side;
                before =
                    FastAddRots(FastNormalizeAngle(FastCos(vars->angle) * DEG(90)), vars->way == 4 ? DEG(90) : 0.0f);
                SPIDERBOT_CIRCLE_STEP
                after =
                    FastAddRots(FastNormalizeAngle(FastCos(vars->angle) * DEG(90)), vars->way == 4 ? DEG(90) : 0.0f);
                m->anim_speed = vars->radius * FastSubRots(after, before) / (g_frame_time * 1.5f);
                SPIDERBOT_PUT_ON_CIRCLE(after)
                angles[1] = FastAddRots(-after, 0.0f);
                SPIDERBOT_TURN
                break;
            }
            case SPIDERBOT_GOES_STRAIGHT: {
                float before;
                float after;
                before = FastCos(vars->angle) * vars->radius;
                SPIDERBOT_CIRCLE_STEP
                after = FastCos(vars->angle) * vars->radius;
                m->anim_speed = (after - before) / (g_frame_time * 1.5f);
                BuildSphericalOffset(place, after, vars->way != 2 ? m->rot.z : 0.0f, vars->way == 2 ? DEG(90) : 0.0f);
                FastVecAdd(beam, &vars->home_pos, place);
                *(VecQuad *)&m->pos = *(VecQuad *)beam;
                break;
            }
        }
    }
    {
        HitInfo hit;
        float work[4];
        int i;
        *(VecQuad *)beam = 0;
        beam[2] = 12.0f;
        transform_vector_by_basis(beam, beam, &m->rot_row0);
        FastVecAdd(&hit.push, &m->pos, beam);
        *(VecQuad *)place = *(VecQuad *)&hit.push;
        hit.flags = HIT_FROM_SPIDERBOT;
        hit.source = m;
        hit.damage = 1.0f;
        hit.has_push = 1;
        vec_scale_to_length(&hit.push, beam, 1.0f);
        hit.source_class = m->oclass;
        hit.push.f[2] = 1.0f;
        hit.push.f[3] = HIT_PUSH_MARK;
        hit.kind = HIT_KIND_SHOT;
        hit.strength = 1;
        FastVecSub(work, &m->pos, old_pos);
        *(VecQuad *)side = *(VecQuad *)work;
        coll_line(&m->pos, place, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, m, &hit);
        if (coll_line(&m->pos, place, COLL_NO_SHAPES, 0, 0)) {
            *(VecQuad *)&vars->beam_end = *(VecQuad *)quartu_coll_hit_point;
        } else {
            *(VecQuad *)&vars->beam_end = *(VecQuad *)place;
        }
        for (i = 0; i < spiderbot_spark_count; i++) {
            float direction;
            float length;
            int time;
            u8 life;
            direction = -1.0f;
            if (rand() & 1)
                direction = 1.0f;
            time = truncate_float_to_s32(
                scale_frames(random_float_between(spiderbot_spark_time * 0.5f, spiderbot_spark_time)));
            FastVecSub(work, &vars->beam_end, &m->pos);
            *(VecQuad *)beam = *(VecQuad *)work;
            FastVecScale(beam, beam, direction);
            length = FastVecLength(beam);
            *(VecQuad *)place = direction < 0.0f ? *(VecQuad *)&vars->beam_end : *(VecQuad *)&m->pos;
            life = time;
            FastVecScale(beam, beam, random_float_between(0.0f, 0.9f));
            add_vectors(work, place, beam);
            vec_scale_to_length(beam, beam, random_float_between(g_frame_time * 10.0f, length / IntToFloat(time * 4)));
            spawn_fading_glow_particle(place, beam, 0x604040FF, life, random_integer_below(255), 0,
                                       spiderbot_spark_size);
        }
    }
    AddDrawCallback(draw_spiderbot_beam, m);
}

extern QuadUv spiderbot_beam_uvs[];

#define SPIDERBOT_BEAM_TEXTURE 14
#define SPIDERBOT_BEAM_COLOR 0x80243278

/* Draws the beam of a Spiderbot: a flat strip that always shows its broad side to the camera. */
void draw_spiderbot_beam(Moby *m) {
    float forward[4];
    float side[4];
    WorldQuad quad;
    float end_side[4];
    float beam[4];
    float from[4];
    float work[4];
    SpiderbotVars *vars = (SpiderbotVars *)m->pvars;
    int i;
    FastVecSub(side, &vars->beam_end, &m->pos);
    *(VecQuad *)forward = *(VecQuad *)side;
    vec_scale_to_length(forward, forward, 0.5f);
    *(VecQuad *)from = *(VecQuad *)&m->pos;
    add_vectors(work, from, forward); /* moves `from`: half a metre along the beam */
    FastVecSub(beam, from, &vars->beam_end);
    FastVecSub(side, from, quartu_camera_pos);
    FastVecSub(end_side, &vars->beam_end, quartu_camera_pos);
    FastVecCross(side, side, beam);
    vec_scale_to_length(side, side, 0.1f);
    FastVecCross(end_side, end_side, beam);
    vec_scale_to_length(end_side, end_side, 0.1f);
    quad.tex0 = GetEffectTex(SPIDERBOT_BEAM_TEXTURE);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    quad.color[3] = SPIDERBOT_BEAM_COLOR;
    quad.color[2] = SPIDERBOT_BEAM_COLOR;
    quad.color[1] = SPIDERBOT_BEAM_COLOR;
    quad.color[0] = SPIDERBOT_BEAM_COLOR;
    for (i = 0; i < 4; i++) {
        quad.uv[i][0] = spiderbot_beam_uvs[i].u;
        quad.uv[i][1] = spiderbot_beam_uvs[i].v;
    }
    FastVecSub(work, from, side);
    *(VecQuad *)quad.corner[0] = *(VecQuad *)work;
    FastVecAdd(work, from, side);
    *(VecQuad *)quad.corner[1] = *(VecQuad *)work;
    FastVecSub(work, &vars->beam_end, end_side);
    *(VecQuad *)quad.corner[2] = *(VecQuad *)work;
    FastVecAdd(work, &vars->beam_end, end_side);
    *(VecQuad *)quad.corner[3] = *(VecQuad *)work;
    draw_world_quad(&quad, 0, 0);
}

/* ---- Door under water ---- */

/* Moby.state of this door */
enum UnderwaterDoorState {
    UNDERWATER_DOOR_STARTS = 0,
    UNDERWATER_DOOR_WAITS = 1, /* for its trigger */
    UNDERWATER_DOOR_OPENS = 2,
    UNDERWATER_DOOR_STAYS_OPEN = 3,
    UNDERWATER_DOOR_CLOSED = 4, /* until the hero comes */
    UNDERWATER_DOOR_OPEN = 5, /* until the hero goes */
    UNDERWATER_DOOR_CLOSES = 6
};

typedef struct UnderwaterDoorVars {
    Vec4 closed_pos; /* 0x00 */
    s32 trigger; /* 0x10 the moby that opens it for good; 0: the hero does */
    f32 travel; /* 0x14 how far it is open */
    s32 open_volume; /* 0x18 it opens when the hero is in here */
    s32 close_volume; /* 0x1C and closes when they leave this one */
} UnderwaterDoorVars;

#define PLAY_DOOR_SOUND \
    if (goes_left)      \
        Moby_PlaySound(0, 0, m);

/* Moves it along the way it faces. */
#define PUT_DOOR                                    \
    offset.f[0] = FastCos(m->rot.z) * vars->travel; \
    offset.f[1] = FastSin(m->rot.z) * vars->travel; \
    offset.f[2] = 0.0f;                             \
    FastVecAdd(&next, &vars->closed_pos, &offset);  \
    *(VecQuad *)&m->pos = next.q;

/* One half of a door that slides three metres to the side, in three seconds. The classes DOOR_196 and UNDERWATER_DOOR
   are the half that goes the other way; only that one makes the sound.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00278fd8.c, FUN_L15_002bddb0. */
void underwater_door_update(Moby *m) {
    UnderwaterDoorVars *vars = (UnderwaterDoorVars *)m->pvars;
    Vec4 offset;
    Vec4 next;
    f32 step;
    f32 distance;
    f32 travel;
    s32 goes_left;
    s32 unused;

    goes_left = m->oclass == MOBY_CLASS_DOOR_196 || m->oclass == MOBY_CLASS_UNDERWATER_DOOR;
    if (vars->trigger == -1 && (vars->open_volume == -1 || vars->close_volume == -1)) {
        DeleteMoby(m);
        return;
    }

    switch (m->state) {
        case UNDERWATER_DOOR_STARTS:
            vars->closed_pos.q = *(VecQuad *)&m->pos;
            /* BUG: the rest tests for -1; so a door with -1 waits for moby -1. All in the game have a moby. */
            if (vars->trigger != 0) {
                m->state = UNDERWATER_DOOR_WAITS;
                return;
            }
            m->state = UNDERWATER_DOOR_CLOSED;
            return;
        case UNDERWATER_DOOR_WAITS:
            if (((Moby *)(quartu_mobys + vars->trigger * 256))->state != 4)
                return;
            PLAY_DOOR_SOUND
            m->state = UNDERWATER_DOOR_OPENS;
            break;
        case UNDERWATER_DOOR_OPENS: {
            /* KEPT: 3.0f, as its bits */
            union {
                u32 bits;
                f32 value;
            } three;
            f32 move;
            f32 scale;
            travel = vars->travel;
            move = (m->scale * 3.0f / m->pclass->scale) / 3.0f * g_frame_time;
            move = goes_left ? -move : move;
            vars->travel = travel + move;
            PUT_DOOR
            distance = absolute_float(vars->travel);
            scale = m->scale;
            three.bits = 0x40400000;
            __builtin_memcpy(&step, &three.bits, sizeof(step));
            step = step + 0.0f;
            if (!(scale * step / m->pclass->scale < distance))
                return;
            if (vars->trigger != -1) {
                m->state = UNDERWATER_DOOR_STAYS_OPEN;
                return;
            }
            m->state = UNDERWATER_DOOR_OPEN;
            return;
        }
        case UNDERWATER_DOOR_CLOSED:
            vars->travel = 0.0f;
            if (!is_point_in_cuboid(&g_hero.motion.pos, vars->open_volume))
                return;
            PLAY_DOOR_SOUND
            m->state = UNDERWATER_DOOR_OPENS;
            break;
        case UNDERWATER_DOOR_OPEN:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->close_volume))
                return;
            PLAY_DOOR_SOUND
            m->state = UNDERWATER_DOOR_CLOSES;
            break;
        case UNDERWATER_DOOR_CLOSES: {
            f32 old_travel;
            f32 new_travel;
            distance = absolute_float(vars->travel);
            step = (m->scale * 3.0f / m->pclass->scale) / 3.0f * g_frame_time;
            if (step < distance) {
                old_travel = vars->travel;
                if (goes_left) {
                    f32 back = -step;
                    new_travel = old_travel - back;
                } else {
                    new_travel = old_travel - step;
                }
                vars->travel = new_travel;
            } else {
                vars->travel = 0.0f;
            }
            PUT_DOOR
            if (vars->travel != 0.0f)
                return;
            m->state = UNDERWATER_DOOR_CLOSED;
            break;
        }
    }
}

extern int sentrybot_alarm_effect_frame SDATA(sentrybot_alarm_effect_frame);
extern int quartu_alarm_raised SDATA(quartu_alarm_raised); /* 1: an alarm is on in this frame */
extern short quartu_alarm_intensity; /* 0 to 1. KEPT: a float, declared as a short */
extern int quartu_alarm_intensity_gp SDATA(quartu_alarm_intensity);
extern int launch_seeking_mine(int, void *);
extern void update_sentrybot_alarm_effect(Moby *);

#define ALARM_INTENSITY (*(float *)&quartu_alarm_intensity)

/* ---- Alarm of the Sentrybots ---- */

/* The animations of the alarm */
enum SentrybotAlarmAnim {
    ALARM_ANIM_FLASH = 0,
    ALARM_ANIM_COME_UP = 1,
    ALARM_ANIM_DOWN = 2,
    ALARM_ANIM_OPEN = 3,
    ALARM_ANIM_MINES_CLOSED = 4,
    ALARM_ANIM_MINES_OPEN = 5,
    ALARM_ANIM_SEND_MINES = 6,
    ALARM_ANIM_MINES_CLOSE = 7,
    ALARM_ANIM_CLOSE = 8
};

/* Its light goes to and fro between two colours. */
#define FLASH_ALARM(color_a, color_b, speed)                         \
    wave = FastSin(vars->flash_phase);                               \
    result = FastTweenColor(color_a, color_b, (wave + 1.0f) * 0.5f); \
    m->glow_color = result;                                          \
    vars->flash_phase = FastAddRots(vars->flash_phase, g_frame_time * speed);

/* An alarm of the Sentrybots. A Sentrybot turns it on (set_sentrybot_alarm_duration); then it flashes, or opens and
   sends mines as long as the hero is close and in sight. After its time it closes again. The first one in a frame also
   does the sound and the red screen. (An alarm that is off does not say that it is on, so the mines switch themselves
   off.) */
void sentrybot_alarm_update(Moby *m) {
    SentrybotAlarmVars *vars = (void *)m->pvars;
    float wave;
    int result;

    switch (m->state) {
        case ALARM_STARTS: {
            int kind = vars->kind;

            sentrybot_alarm_effect_frame = 0;
            quartu_alarm_raised = 0;
            quartu_alarm_intensity_gp = 0;
            if (kind == 2) {
                m->state = ALARM_MINES_CLOSED;
                if (m->next_seq != ALARM_ANIM_MINES_CLOSED)
                    MobyBlendAnimation(m, ALARM_ANIM_MINES_CLOSED, 0, 0);
            } else {
                m->state = ALARM_IS_DOWN;
                if (m->next_seq != ALARM_ANIM_DOWN)
                    MobyBlendAnimation(m, ALARM_ANIM_DOWN, 0, 0);
            }
            break;
        }
        case ALARM_IS_UP:
            FLASH_ALARM(0x801414BC, 0x801414DC, DEG(360))
            if (!vars->on)
                goto is_off;
            if (quartu_game_mode == GAME_MODE_CUTSCENE)
                break;
            if (vars->kind != 1) {
                m->state = ALARM_FLASHES;
                break;
            }
            m->state = ALARM_MINES_CLOSED;
            PLAY_SEQ(m, ALARM_ANIM_MINES_CLOSED, 30)
            break;
        case ALARM_COMES_UP:
            if (ANIM_ENDED(m)) {
                SET_STATE(ALARM_IS_DOWN, ALARM_ANIM_DOWN)
            }
            break;
        case ALARM_IS_DOWN:
            if (!vars->on)
                goto is_off;
            if (quartu_game_mode == GAME_MODE_CUTSCENE)
                break;
            SET_STATE(ALARM_OPENS, ALARM_ANIM_OPEN)
            break;
        case ALARM_OPENS:
            if (!ANIM_ENDED(m))
                break;
            if (vars->on && quartu_game_mode != GAME_MODE_CUTSCENE) {
                if (vars->kind == 1) {
                    SET_STATE(ALARM_MINES_OPEN, ALARM_ANIM_MINES_OPEN)
                } else {
                    PLAY_SEQ(m, ALARM_ANIM_CLOSE, 10)
                    m->state = ALARM_FLASHES;
                }
                break;
            }
            PLAY_SEQ(m, ALARM_ANIM_CLOSE, 10)
            m->state = ALARM_CLOSES;
            break;
        case ALARM_FLASHES:
            if (ANIM_ENDED(m) && m->next_seq != ALARM_ANIM_FLASH)
                MobyBlendAnimation(m, ALARM_ANIM_FLASH, 0, scale_ticks(10));
            FLASH_ALARM(0x801414DC, 0x8004048C, DEG(720))
            if (fast_dec_timer(&vars->timer) == 0 && quartu_game_mode != GAME_MODE_CUTSCENE)
                break;
            set_sentrybot_alarm_duration(m, 0);
            vars->on = 0;
            PLAY_SEQ(m, ALARM_ANIM_CLOSE, 10)
            m->state = ALARM_CLOSES;
            break;
        case ALARM_MINES_CLOSED:
            if (!vars->on)
                goto is_off;
            SET_STATE(ALARM_MINES_OPEN, ALARM_ANIM_MINES_OPEN)
            break;
        case ALARM_MINES_OPEN:
            if (!ANIM_ENDED(m))
                break;
            SET_STATE(ALARM_SENDS_MINES, ALARM_ANIM_SEND_MINES)
            break;
        case ALARM_SENDS_MINES: {
            Vec4f *pos = &m->pos;
            Vec4 *hero_pos = &g_hero.motion.pos;
            float from[4];

            if (vec_distance_xy(pos, hero_pos) < 16.0f && quartu_game_mode != GAME_MODE_CUTSCENE &&
                fast_dec_timer(&vars->mine_timer)) {
                qcopy(from, pos);
                from[2] = from[2] + 1.0f;
                /* hero_pos + 5 is g_hero.motion.body_center */
                if (coll_line(from, hero_pos + 5, COLL_NO_SHAPES, 0, 0) == 0 &&
                    launch_seeking_mine(vars->mine_group, pos))
                    vars->mine_timer = vars->mine_time;
            }
            result = fast_dec_timer(&vars->timer);
            if (result != 0 || quartu_game_mode == GAME_MODE_CUTSCENE) {
                set_sentrybot_alarm_duration(m, 0);
                vars->on = 0;
                SET_STATE(ALARM_MINES_CLOSE, ALARM_ANIM_MINES_CLOSE)
            }
            break;
        }
        case ALARM_MINES_CLOSE:
            if (!ANIM_ENDED(m))
                break;
            if (vars->kind == 2) {
                SET_STATE(ALARM_MINES_CLOSED, ALARM_ANIM_MINES_CLOSED)
            } else {
                SET_STATE(ALARM_CLOSES, ALARM_ANIM_CLOSE)
            }
            break;
        case ALARM_CLOSES:
            if (!ANIM_ENDED(m))
                break;
            SET_STATE(ALARM_COMES_UP, ALARM_ANIM_COME_UP)
            break;
    }
    if (vars->on)
        quartu_alarm_raised = 1;
is_off:
    if (sentrybot_alarm_effect_frame != quartu_frame_count) {
        sentrybot_alarm_effect_frame = quartu_frame_count;
        update_sentrybot_alarm_effect(m);
        quartu_alarm_raised = 0;
    }
}

/* Turns an alarm and all others of its group on for so many ticks, 0: off; -1: off at once. */
void set_sentrybot_alarm_duration(Moby *m, int ticks) {
    SentrybotAlarmVars *vars = (SentrybotAlarmVars *)m->pvars;
    int on;
    short *entry;
    if (ticks == -1) {
        *(int *)&quartu_alarm_intensity = 0;
        ticks = 0;
    }
    on = ticks != 0;
    if (m->group == NO_GROUP) {
        vars->timer = scale_ticks(ticks);
        vars->on = on;
        return;
    }
    entry = (short *)quartu_moby_groups[m->group];
    if (entry) {
        do {
            Moby *other = MOBY(GROUP_MOBY_NUMBER(entry));
            if (other->oclass == MOBY_CLASS_SENTRYBOT_ALARM) {
                SentrybotAlarmVars *other_vars = (SentrybotAlarmVars *)other->pvars;
                other_vars->on = on;
                other_vars->timer = scale_ticks(ticks);
            }
        } while (*entry++ >= 0);
    }
}

/* A Sentrybot is on its way to this alarm: it gets ready. */
void prepare_sentrybot_alarm(Moby *m) {
    SentrybotAlarmVars *vars = (SentrybotAlarmVars *)m->pvars;
    if (m->state == ALARM_IS_UP) {
        SET_STATE(ALARM_COMES_UP, ALARM_ANIM_COME_UP)
    }
    if (m->state == ALARM_IS_DOWN) {
        if (vars->on == 0) {
            vars->timer = scale_ticks(120);
        }
    }
}

extern void draw_alarm_flash(void);
extern int quartu_alarm_on SDATA(quartu_alarm_on);
extern int sentrybot_alarm_voice SDATA(sentrybot_alarm_voice);
/* The moby that plays the sound. KEPT: declared as a short. */
extern short sentrybot_alarm_voice_owner;
#define ALARM_VOICE_OWNER (*(void **)&sentrybot_alarm_voice_owner)

/* The sound and the red screen of the alarms: they come and go in half a second. In Quartu there is none while the
   hero is below 240 along y. */
void update_sentrybot_alarm_effect(Moby *m) {
    Hero *hero = &g_hero;
    if (hero->state.current == HERO_STATE_APPROACH_TARGET_POSE) {
        ApproachValue(&quartu_alarm_intensity, 0.0f, g_frame_time * 2);
        set_sentrybot_alarm_duration(m, 0);
    } else if (quartu_alarm_raised != 0 && (g_current_level_index != LEVEL_QUARTU || 240.0f < hero->motion.pos.f[1])) {
        ApproachValue(&quartu_alarm_intensity, 1.0f, g_frame_time * 2);
    } else {
        ApproachValue(&quartu_alarm_intensity, 0.0f, g_frame_time * 2);
    }
    if (ALARM_INTENSITY != 0.0f) {
        quartu_alarm_on = 1;
        if (voice_is_playing(ALARM_VOICE_OWNER, sentrybot_alarm_voice) == 0) {
            sentrybot_alarm_voice = Moby_PlaySound(5, 17, m);
            ALARM_VOICE_OWNER = m;
        }
        add_late_draw_callback(draw_alarm_flash, m);
    } else {
        if (voice_is_playing(ALARM_VOICE_OWNER, sentrybot_alarm_voice) != 0) {
            Sound_StopSlot(sentrybot_alarm_voice);
            *(int *)&sentrybot_alarm_voice_owner = 0;
            sentrybot_alarm_voice = -1;
        }
        quartu_alarm_on = 0;
    }
}

extern s8 quartu_alarm_flash_color_alpha[] MACRO_ADDR;
extern int alarm_flash_period SDATA(alarm_flash_period); /* ticks */
extern float alarm_flash_depth SDATA(alarm_flash_depth);
extern int alarm_flash_color SDATA(alarm_flash_color);

/* Makes the whole screen red, more and less in turn.
   (BUG: green and blue are only 0 or 1: comparisons stand where the two bytes of the colour should be.) */
void draw_alarm_flash(void) {
    int period = scale_ticks(alarm_flash_period);
    float ticks = IntToFloat(period);
    float wave = FastSin((float)(quartu_frame_count % period) / ticks * 6.28318f);
    float strength = ALARM_INTENSITY + alarm_flash_depth * wave;
    int alpha;
    int color;
    if (strength < 0.0f)
        strength = 0.0f;
    alpha = truncate_float_to_s32((float)quartu_alarm_flash_color_alpha[0] * strength);
    color = alarm_flash_color;
    emit_rgba_draw_packet(color & 0xFF, color >= 9, color >= 17, alpha);
}

/* Is the hero in water, or dying (is_hero_in_water_or_dying)? Also when they hang at a ledge and water comes up to
   them. */
int is_hero_in_water_or_at_water_ledge(void) {
    Hero *hero;
    float from[4];
    float height;
    if (is_hero_in_water_or_dying() != 0)
        return 1;
    hero = &g_hero;
    if ((unsigned)(hero->state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
        *(VecQuad *)from = *(VecQuad *)&hero->motion.pos;
        from[2] = from[2] + 2.0f;
        height = probe_ground_height(from, 0, 0.5f);
        if (CollType() != GROUND_WATER)
            return 0;
        if (hero->motion.pos.f[2] <= height)
            return 1;
    }
    return 0;
}
