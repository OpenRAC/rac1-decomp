/*
 * Quartu (level 15): the scientist, the help messages, and the camera of the fight with the Ultra-Mechs.
 *
 * In the order of the file, with the class of each moby:
 *   the Ultra-Mech scientist (1446), who lets Ratchet use the pad of Giant Clank and ends the fight
 *   the help messages of the level (1469)
 *   sparks around the Infobot in the scenes (1560)
 *   two functions that draw water with ripples, like the two in gates_helicopters_ultramechs.c
 *   a question of the Codebot slot (1430) about its camera
 *   the camera that turns Giant Clank's view to a target ("look camera"): where it works, and what it does
 *
 * The game calls each *_update function once per frame for each moby of its class. moby_follow_camera.c calls the look
 * camera. docs/game/quartu.md tells how it all fits together.
 */
#include "common.h"
#include "callees.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "game/render/draw.h"
#include "overlays/shared/blarg_commander.h"
#include "overlays/shared/hero_update_bone_attachment.h"
#include "asm_functions/level_15.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/pause_menu.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/shot_tracking.h"
#include "enums/hero_state.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "enums/level.h"
#include "enums/game_mode.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/joint_turn.h"
#include "structs/path.h"
#include "structs/usage_stats.h"
#include "pvars/ripple.h"
#include "via_base.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"
extern Hero g_hero;
extern char saved_mission_state[];

extern int truncate_float_to_s32(float);

extern char gemlik_available[]; /* level_available from level 13 on */
extern int quartu_mobys MACRO_ADDR;
extern int quartu_game_mode MACRO_ADDR;
extern char *quartu_updated_mobys MACRO_ADDR;
extern LevelCuboid *quartu_cuboids MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;

/* ---- The Ultra-Mech scientist (1446) ---- */

enum ScientistState {
    SCIENTIST_STARTS = 0,
    SCIENTIST_WAITS = 1, /* for the hero to talk */
    SCIENTIST_TALKS = 2,
    SCIENTIST_FIGHT = 3, /* until the Ultra-Mechs and helicopters are gone */
    SCIENTIST_FIGHT_ENDS = 4,
    SCIENTIST_FIRST_SCENE = 5,
    SCIENTIST_MOVIE = 6,
    SCIENTIST_SECOND_SCENE = 7,
    SCIENTIST_SAVES = 8, /* not reached: state 7 saves by itself and goes on to 9 in the same frame */
    SCIENTIST_GONE = 9
};

/* DialogState.step and last_step */
#define SCIENTIST_STEP_FIRST_TALK 0
#define SCIENTIST_STEP_AFTER_FIGHT 1

/* Moby.state of the mobys of the fight when they are dead (MECH_DEAD and HELI_DEAD). */
#define FIGHTER_DEAD 64

#define SCIENTIST_FIRST_SCENE_ID 1
#define SCIENTIST_SECOND_SCENE_ID 2
#define SCIENTIST_MOVIE_ID 16

typedef struct ScientistVars {
    DialogState dialog; /* 0x00 */
    u8 pad_40[256];
    s32 unk_140; /* 0x140 only set to 1, after the fight */
    s32 groups[2]; /* 0x144 the mobys that must be dead: groups 21 and 54, the last wave */
    s32 giant_clank; /* 0x14C number of the moby (419) of Giant Clank, hidden while the hero is not Giant Clank */
    s32 talk_cuboid; /* 0x150 where a hero that is lost comes back after the talk, -1 none */
    s32 after_cuboid; /* 0x154 the same after the fight; they are put there too */
    s32 removed; /* 0x158 number of a moby that goes away when the fight starts, -1 none */
    s32 timer; /* 0x15C */
    JointTurn head; /* 0x160 joint 1 */
    JointTurn body; /* 0x1E0 joint 0 */
    Vec4 look_target; /* 0x260 what it looks at while the hero does not move */
    u8 pad_270[4];
    s32 look_timer; /* 0x274 it looks at the hero while this runs */
    s32 look_around_timer; /* 0x278 until it looks at another place */
    s32 cuboid; /* 0x27C the hero must be in it to talk */
    s32 talk_mission; /* 0x280 numbers of the two missions: find out about the Ultra-Mech */
    s32 fight_mission; /* 0x284 and destroy them */
} ScientistVars;

/* Talks to the hero, and that ends the first mission. When the last wave of the fight is dead it makes the hero Ratchet
   again, plays a scene, a movie and another scene, and gives the player the coordinates of Kalebo III. The second half
   turns its head: to the hero for two seconds after they moved, else to places at random. */
void ultramech_scientist_update(Moby *moby) {
    ScientistVars *vars;
    char *hero_position;
    Moby *other;
    int control_mode;

    vars = (ScientistVars *)moby->pvars;
    apply_npc_big_head_cheat(moby);
    if (vars->giant_clank == -1) {
        return;
    }
    {
        struct Hero *player = &g_hero;
        if (player->vehicle_mode != HERO_AS_GIANT_CLANK) {
            int mobys = quartu_mobys;
            ((Moby *)((vars->giant_clank << 8) + mobys))->collision = 0;
            ((Moby *)((vars->giant_clank << 8) + mobys))->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
    }
    if (moby->state == SCIENTIST_GONE) {
        moby->update_dist = 0;
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    if (quartu_game_mode == GAME_MODE_CUTSCENE) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    } else {
        moby->collision = moby->pclass->collision;
        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        init_moby_height_range(moby);
    }

    switch (moby->state) {
        case SCIENTIST_STARTS:
            moby->state = SCIENTIST_WAITS;
            moby->update_dist = 255;
            vars->dialog.range = 20.0f;
            DialogRequest_Init(moby, &vars->dialog);
            if (((unsigned char *)saved_mission_state)[vars->talk_mission + (g_current_level_index << 4)] !=
                MISSION_DONE) {
                break;
            }
            if (*(unsigned char *)(gemlik_available + (LEVEL_KALEBO3 - LEVEL_GEMLIK)) != 0) {
                moby->state = SCIENTIST_GONE;
                break;
            }
            moby->state = SCIENTIST_FIGHT;
            /* The other mobys of the talk mission go: the plasmabots, chompers and crates around the pad (data). */
            other = (Moby *)quartu_updated_mobys;
            if (other == 0) {
                break;
            }
            {
                int dead_state = MOBY_FREE;
                int gone_state = MOBY_DELETED;
                for (; other != 0; other = other->next) {
                    if (other->mission != vars->talk_mission) {
                        continue;
                    }
                    if (other == moby) {
                        continue;
                    }
                    if (other == 0) {
                        continue;
                    }
                    if (other->state == dead_state) {
                        continue;
                    }
                    if (other->state == gone_state) {
                        continue;
                    }
                    DeleteMoby(other);
                }
            }
            break;
        case SCIENTIST_WAITS:
            hero_position = (char *)&g_hero.motion.pos;
            if (is_point_in_cuboid(hero_position, vars->cuboid) == 0) {
                break;
            }
            control_mode = *(int *)(hero_position + 8204); /* Hero.state.control_mode */
            if ((unsigned int)control_mode >= HERO_MODE_FALL && control_mode != HERO_MODE_NO_CONTROL) {
                break;
            }
            if (Npc_TryStartDialog(moby, &vars->dialog) == 0) {
                break;
            }
            mission_set_done(vars->talk_mission);
            moby->anim_speed = 0.0f;
            moby->state = SCIENTIST_TALKS;
            /* As in SCIENTIST_STARTS. */
            other = (Moby *)quartu_updated_mobys;
            if (other == 0) {
                break;
            }
            {
                int dead_state = MOBY_FREE;
                int gone_state = MOBY_DELETED;
                for (; other != 0; other = other->next) {
                    if (other->mission != vars->talk_mission) {
                        continue;
                    }
                    if (other == moby) {
                        continue;
                    }
                    if (other == 0) {
                        continue;
                    }
                    if (other->state == dead_state) {
                        continue;
                    }
                    if (other->state == gone_state) {
                        continue;
                    }
                    DeleteMoby(other);
                }
            }
            break;
        case SCIENTIST_TALKS:
            if (quartu_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            moby->anim_speed = 1.0f;
            if (vars->dialog.last_step == SCIENTIST_STEP_FIRST_TALK) {
                if (vars->talk_cuboid != -1) {
                    LevelCuboid *cuboids = quartu_cuboids;
                    set_checkpoint(&cuboids[vars->talk_cuboid].pos, &cuboids[vars->talk_cuboid].rot);
                }
                moby->state = SCIENTIST_FIGHT;
            } else {
                /* SCIENTIST_STEP_AFTER_FIGHT is only set at the end of the fight. */
                moby->state = SCIENTIST_GONE;
            }
            break;
        case SCIENTIST_FIGHT: {
            struct Hero *player = &g_hero;
            if (player->vehicle_mode != HERO_AS_GIANT_CLANK) {
                break;
            }
        }
            if (vars->removed != -1) {
                char *removed = (char *)quartu_mobys + (vars->removed << 8);
                if (removed != 0) {
                    int state = ((Moby *)removed)->state;
                    if (state != MOBY_FREE) {
                        if (state != MOBY_DELETED) {
                            DeleteMoby(removed);
                            vars->removed = -1;
                        }
                    }
                }
            }
            if (count_active_moby_group_members(vars->groups[0], FIGHTER_DEAD) != 0) {
                break;
            }
            if (count_active_moby_group_members(vars->groups[1], FIGHTER_DEAD) != 0) {
                break;
            }
            moby->state = SCIENTIST_FIGHT_ENDS;
            vars->timer = scale_ticks(120);
            break;
        case SCIENTIST_FIGHT_ENDS:
            if (fast_dec_timer(&vars->timer) == 0) {
                break;
            }
            l15_exit_hero_vehicle_mode();
            MobySetAnimation((char *)quartu_mobys + (vars->giant_clank << 8), 0, 0);
            vars->unk_140 = 1;
            vars->dialog.step = SCIENTIST_STEP_AFTER_FIGHT;
            vars->dialog.starts_itself = 1;
            unlock_planet(LEVEL_KALEBO3);
            mission_set_done(vars->fight_mission);
            request_music_track(0, 5);
            if (vars->after_cuboid != -1) {
                LevelCuboid *cuboids = quartu_cuboids;
                LevelCuboid *cuboids_again;
                place_hero(&cuboids[vars->after_cuboid].pos, &cuboids[vars->after_cuboid].rot, HERO_STATE_IDLE, 1);
                cuboids_again = quartu_cuboids;
                set_checkpoint(&cuboids_again[vars->after_cuboid].pos, &cuboids_again[vars->after_cuboid].rot);
            }
            moby->state = SCIENTIST_FIRST_SCENE;
            break;
        case SCIENTIST_FIRST_SCENE:
            start_scene(SCIENTIST_FIRST_SCENE_ID);
            moby->state = SCIENTIST_MOVIE;
            break;
        case SCIENTIST_MOVIE:
            if (quartu_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            PlayMovieEntryIfIdle(SCIENTIST_MOVIE_ID);
            moby->state = SCIENTIST_SECOND_SCENE;
            break;
        case SCIENTIST_SECOND_SCENE:
            /* This does not wait: when a scene still runs, the second one is left out, and the game is saved. */
            if (quartu_game_mode != GAME_MODE_CUTSCENE) {
                queue_planet_unlock_message(LEVEL_KALEBO3);
                start_scene(SCIENTIST_SECOND_SCENE_ID);
                moby->state = SCIENTIST_SAVES;
            }
            memcard_Save(0, -1);
            moby->state = SCIENTIST_GONE;
            break;
        case SCIENTIST_SAVES:
            memcard_Save(0, -1);
            moby->state = SCIENTIST_GONE;
            break;
        default:
            break;
    }

    {
        struct Hero *player;
        float target[4];
        float eye[4];
        float eye_to_target_vector[4];
        float value;
        float pitch;
        float yaw;
        float deg_to_rad;
        float heading;
        float ease_rate;
        float ease_limit;
        int tracking = 0;
        ease_rate = 0.02f;
        ease_limit = 0.3f;
        tracking = 1; /* the same code in other characters sets it only in some animations */
        value = vec_distance_xy(&moby->pos, (float *)(&g_hero.motion.pos));
        if (value < 8.0f) {
            player = &g_hero;
            value = fast_atan2(player->motion.body_center.f[0] - moby->pos.x,
                               player->motion.body_center.f[1] - moby->pos.y);
            value = FastDiffRots(moby->rot.z, value);
            if (value < DEG(90)) {
                value = FastVecLength(&player->motion.displacement);
                if (0.01f < value) {
                    vars->look_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->look_timer);
                }
                goto wander;
            }
        }
        if (vars->look_timer != 0) {
            vars->look_timer = 0;
            qcopy(&vars->look_target, &g_hero.motion.body_center);
        }
    wander:
        if (fast_dec_timer(&vars->look_around_timer) == 0) {
            goto aim_head;
        }
        deg_to_rad = DEG(1);
        value = random_float_between(180.0f, 300.0f);
        value = scale_frames(value);
        vars->look_around_timer = truncate_float_to_s32(value);
        value = random_float_between(-90.0f, 90.0f);
        heading = FastAddRots(moby->rot.z, value * deg_to_rad);
        value = random_float_between(0.0f, 30.0f);
        BuildSphericalOffset(&vars->look_target, 6.0f, heading, value * deg_to_rad);
        FastVecAdd(&vars->look_target, &vars->look_target, &moby->pos);
    aim_head:
        if (vars->look_timer != 0) {
            qcopy(target, &g_hero.motion.body_center);
            ease_rate = 0.04f;
            ease_limit = 0.3f;
        } else {
            qcopy(target, &vars->look_target);
        }
        if (tracking != 0) {
            qcopy(eye, &moby->pos);
            eye[2] = eye[2] + 1.0f;
            FastVecSub(eye_to_target_vector, target, eye);
            value = fast_atan2(eye_to_target_vector[0], eye_to_target_vector[1]);
            yaw = FastSubRots(value, moby->rot.z);
            value = vector_length_xy(eye_to_target_vector);
            value = fast_atan2(value, eye_to_target_vector[2]);
            pitch = -value;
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
            vars->head.yaw = yaw * 0.5f;
            vars->head.pitch = pitch * 1.25f;
            vars->body.yaw = yaw * 0.5f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
            vars->head.scale = 2.75f;
        }
        update_joint_turn(moby, &vars->head, 1, ease_rate * g_frame_scale_sq, ease_limit * g_frame_scale_sq);
        update_joint_turn(moby, &vars->body, 0, ease_rate * g_frame_scale_sq, ease_limit * g_frame_scale_sq);
    }
}

/* ---- Help messages (1469) ---- */


enum HelpHintState { HELP_HINTS_START = 0, HELP_HINTS_RUN = 1 };

#define FORCE_FIELD_CLASS 78 /* Moby.oclass of a force field that only opens for the Hologuise */
#define FIELD_IS_OPEN 3 /* its Moby.state: FORCE_FIELD_OFF */
#define GIANT_CLANK_BLAST_ANIM 12 /* Moby.seq of Giant Clank: GIANT_CLANK_ANIM_TRIANGLE_ATTACK */

/* Rows of gSpecialItems. */
#define KNOWS_SECURE_AREA 110 /* the player was at the secure area: that mission is in the list */
#define USED_CLANK_BLAST 111

typedef struct HelpHintVars {
    s32 wait_cuboids[3]; /* 0x00 in front of the force fields; only the first is used */
    s32 field_cuboid; /* 0x0C the same, for the messages about the Hologuise */
    s32 fields[3]; /* 0x10 numbers of the mobys of the force fields; only the first is used */
    s32 fight_cuboid; /* 0x1C */
    s32 water_cuboids[3]; /* 0x20 */
    s32 secure_area_cuboid; /* 0x2C */
    s32 unk_30; /* 0x30 184, as fields[0]; not read here */
    s32 wait; /* 0x34 so long the hero stands in front of the field until the wave is explained */
    s32 water_frames; /* 0x38 */
    s32 field_frames; /* 0x3C */
    /* 0x40 of the last message, -1 none. Both kinds of message share it, and each clears it while the hero is in none
       of its own cuboids. */
    s32 last_cuboid;
    u8 pad_44[16];
    s32 sentrybot_cuboid; /* 0x54 */
} HelpHintVars;

#define HINT_CAN_SHOW (quartu_help_popup_state.state == HELP_CLOSED && quartu_help_popup_state.pending == -1)

/* Not shown yet: help_request also sets the sign bit. */
#define HINT_IS_NEW(hint) (((MoveUsage *)VIA_BASE(help_records))[hint].level_mask >= 0)

/* The hero stands or runs, or something else moves them. */
#define HERO_IS_ON_FOOT \
    (g_hero.state.control_mode < (u32)HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_NO_CONTROL)

extern unsigned char gHaveHologuise[];
extern int gameplay_event_frame_count MACRO_ADDR;
extern int quartu_mine_77_killed_hero MACRO_ADDR; /* a mine killed the hero here; count_hero_death sets it */
extern int quartu_alarm_on MACRO_ADDR;
extern HelpState quartu_help_popup_state;
extern char help_stats_base[]; /* for VIA_BASE */
extern MoveUsage help_records[];
extern unsigned char gSpecialItems[];
extern unsigned char gHaveHeliPack[]; /* row 2 is the Hydro-Pack */

/* Shows the help messages of the level: the Hologuise at the force field, sentry bots and their alarm, the blast of
   Giant Clank, and the Hydro-Pack for the jets under water. */
void help_hints_update_l15(Moby *moby) {
    HelpHintVars *vars = (HelpHintVars *)moby->pvars;
    int state = moby->state;
    Moby *field;
    int i, j, found, field_number, cuboid;

    switch (state) {
        case HELP_HINTS_START:
            moby->update_dist = 255;
            vars->wait = scale_ticks(1200);
            moby->state = HELP_HINTS_RUN;
            break;
        case HELP_HINTS_RUN:
            if (vars->fields[0] != -1) {
                field = (Moby *)(quartu_mobys + (vars->fields[0] << 8));
                if (field != 0 && field->oclass == FORCE_FIELD_CLASS && field->state != MOBY_FREE &&
                    field->state != MOBY_DELETED && field->state != FIELD_IS_OPEN &&
                    is_point_in_cuboid(&g_hero.motion.pos, vars->field_cuboid) != 0 && HERO_IS_ON_FOOT &&
                    HINT_CAN_SHOW) {
                    /* Shown again after 8 to 18 seconds at 60 Hz (last_time counts in tens); standing there puts that
                       off. */
                    if (gHaveHologuise[0] == 0) {
                        int since, now;
                        now = scale_ticks(gameplay_event_frame_count);
                        since = now - help_records[HELP_RECORD_NEED_HOLOGUISE].last_time * USAGE_TIME_UNIT;
                        if ((int)((float)scale_ticks(18) * 60.0f) < since ||
                            help_records[HELP_RECORD_NEED_HOLOGUISE].last_time * USAGE_TIME_UNIT == 0) {
                            help_request(HELP_NEED_HOLOGUISE, HELP_RECORD_NEED_HOLOGUISE);
                        } else {
                            now = scale_ticks(gameplay_event_frame_count);
                            if (now / USAGE_TIME_UNIT > help_records[HELP_RECORD_NEED_HOLOGUISE].last_time) {
                                help_records[HELP_RECORD_NEED_HOLOGUISE].last_time =
                                    scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                            }
                        }
                    } else if (help_records[HELP_RECORD_USE_HOLOGUISE].count != 0) {
                        int since, now;
                        now = scale_ticks(gameplay_event_frame_count);
                        since = now - help_records[HELP_RECORD_USE_HOLOGUISE].last_time * USAGE_TIME_UNIT;
                        if ((int)((float)scale_ticks(18) * 60.0f) < since ||
                            help_records[HELP_RECORD_USE_HOLOGUISE].last_time * USAGE_TIME_UNIT == 0) {
                            help_request(HELP_USE_HOLOGUISE, HELP_RECORD_USE_HOLOGUISE);
                        } else {
                            now = scale_ticks(gameplay_event_frame_count);
                            if (now / USAGE_TIME_UNIT > help_records[HELP_RECORD_USE_HOLOGUISE].last_time) {
                                help_records[HELP_RECORD_USE_HOLOGUISE].last_time =
                                    scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                            }
                        }
                    } else {
                        /* The first time with the Hologuise shows nothing, it only counts. */
                        int now;
                        help_records[HELP_RECORD_USE_HOLOGUISE].count++;
                        now = scale_ticks(gameplay_event_frame_count);
                        if (now / USAGE_TIME_UNIT > help_records[HELP_RECORD_USE_HOLOGUISE].last_time) {
                            help_records[HELP_RECORD_USE_HOLOGUISE].last_time =
                                scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                        }
                        help_records[HELP_RECORD_USE_HOLOGUISE].level_mask =
                            help_records[HELP_RECORD_USE_HOLOGUISE].level_mask | (1 << g_current_level_index) |
                            USAGE_ANYWHERE;
                    }
                }
            }
            if (quartu_mine_77_killed_hero != 0 && HINT_CAN_SHOW &&
                ((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_SENTRY_BOT_ALARM].count == 0) {
                help_request(HELP_SENTRY_BOT_ALARM, HELP_RECORD_SENTRY_BOT_ALARM);
                quartu_mine_77_killed_hero = 0;
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->sentrybot_cuboid) != 0 &&
                g_hero.vehicle_mode == HERO_AS_HOLOGUISE && g_hero.glow_pulse_level == 0 && quartu_alarm_on == 0 &&
                ((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_DESTROY_SENTRY_BOTS].count == 0) {
                help_request(HELP_DESTROY_SENTRY_BOTS, HELP_RECORD_DESTROY_SENTRY_BOTS);
            }
            cuboid = -1;
            field_number = -1;
            found = 0;
            for (i = 0; i < 1; i++) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->wait_cuboids[i]) != 0) {
                    cuboid = vars->wait_cuboids[i];
                    field_number = vars->fields[i];
                    found = 1;
                    break;
                }
            }
            if (found != 0) {
                vars->field_frames = vars->field_frames + 1;
            } else {
                vars->field_frames = 0;
                vars->last_cuboid = -1;
            }
            if (field_number != -1) {
                field = (Moby *)(quartu_mobys + (field_number << 8));
                if (field != 0 && field->oclass == FORCE_FIELD_CLASS && field->state != MOBY_FREE &&
                    field->state != MOBY_DELETED && field->state != FIELD_IS_OPEN && vars->field_frames > vars->wait &&
                    cuboid != -1 && cuboid != vars->last_cuboid && HERO_IS_ON_FOOT && HINT_CAN_SHOW &&
                    gHaveHologuise[0] != 0) {
                    vars->wait = scale_ticks(1800);
                    if (HINT_IS_NEW(HELP_RECORD_HOLOGUISE_WAVE)) {
                        help_request(HELP_HOLOGUISE_WAVE, HELP_RECORD_HOLOGUISE_WAVE);
                    }
                    vars->last_cuboid = cuboid;
                    vars->field_frames = 0;
                }
            }
            if (g_hero.moby->seq == GIANT_CLANK_BLAST_ANIM && g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
                gSpecialItems[USED_CLANK_BLAST] = 1;
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->fight_cuboid) != 0 &&
                g_hero.vehicle_mode == HERO_AS_GIANT_CLANK && gSpecialItems[USED_CLANK_BLAST] == 0 && HINT_CAN_SHOW &&
                HINT_IS_NEW(HELP_RECORD_GIANT_CLANK_BLAST)) {
                help_request(HELP_GIANT_CLANK_BLAST, HELP_RECORD_GIANT_CLANK_BLAST);
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->water_cuboids[0]) != 0 && HINT_CAN_SHOW &&
                gHaveHeliPack[2] == 0 &&
                !((u32)((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_NEED_HYDRO_PACK].level_mask &
                  (1 << g_current_level_index))) {
                help_request(HELP_NEED_HYDRO_PACK, HELP_RECORD_NEED_HYDRO_PACK);
            }
            cuboid = -1;
            found = 0;
            for (j = 0; j < 3; j++) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->water_cuboids[j]) != 0) {
                    found = 1;
                    if (vars->last_cuboid != vars->water_cuboids[j]) {
                        cuboid = vars->water_cuboids[j];
                    }
                    break;
                }
            }
            if (found == 0) {
                vars->water_frames = 0;
                vars->last_cuboid = -1;
            } else {
                vars->water_frames = vars->water_frames + 1;
                if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                    vars->water_frames = 0;
                    vars->last_cuboid = -1;
                }
            }
            if (scale_ticks(3600) < vars->water_frames && cuboid != -1 && is_hero_in_water_or_dying() != 0 &&
                HINT_CAN_SHOW && gHaveHeliPack[2] != 0) {
                help_request(HELP_HYDRO_PACK_JETS, HELP_RECORD_HYDRO_PACK_JETS);
                vars->last_cuboid = cuboid;
                vars->water_frames = 0;
            }
            if (gSpecialItems[KNOWS_SECURE_AREA] == 0 &&
                is_point_in_cuboid(&g_hero.motion.pos, vars->secure_area_cuboid) != 0) {
                gSpecialItems[KNOWS_SECURE_AREA] = 1;
            }
            break;
    }
}

/* ---- Sparks around the Infobot (1560) ---- */

enum InfobotSparksState { SPARKS_START = 0, SPARKS_RUN = 1 };

extern CutsceneState quartu_cutscene_state; /* the scene that plays */

/* Makes sparks around the Infobot in the scenes 1 to 4 and 6. Which of the actors is the Infobot differs from scene to
   scene, so the numbers are written here.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l15/gameplay/vendor/002e73c0.c, FUN_L15_002edb20. */
void infobot_sparks_update_l15(struct Moby *moby) {
    switch (moby->state) {
        case SPARKS_START:
            moby->update_dist = 255;
            moby->state = SPARKS_RUN;
            break;
        case SPARKS_RUN:
            if (quartu_game_mode == GAME_MODE_CUTSCENE) {
                if (quartu_cutscene_state.scene == 1 || quartu_cutscene_state.scene == 2 ||
                    quartu_cutscene_state.scene == 3 || quartu_cutscene_state.scene == 4 ||
                    quartu_cutscene_state.scene == 6) {
                    int scene = quartu_cutscene_state.scene;
                    int actor;
                    actor = 0;
                    if (scene == 1) {
                        actor = 4;
                    } else if (scene == 2 || scene == 3 || scene == 4) {
                        actor = 2;
                    } else if (scene == 6) {
                        actor = 1;
                    }
                    spawn_infobot_glow(quartu_cutscene_state.mobys[actor]);
                }
            }
            break;
    }
}

/* ---- Water with ripples: drawing ---- */

/* Two more round sheets of water, as draw_moby_radial_ripple_mesh_buffers in gates_helicopters_ultramechs.c, which
   tells how it works. The points of these meshes are also made smaller or larger. */

extern float g_frame_time MACRO_ADDR;
extern int quartu_frame_count MACRO_ADDR;
extern float scaled_ripple_world_vertices[][3];
extern float scaled_ripple_template_vertices[][3];
extern int scaled_ripple_colours[];
extern float scaled_ripple_template_uvs[][2];
extern float scaled_ripple_scrolled_uvs[][2];
typedef struct RippleUvSpeeds {
    float f[2][2]; /* for each layer how fast it moves in u and v */
} RippleUvSpeeds;

#define SMALL_POINTS 46
#define LARGE_POINTS 88

extern RippleUvSpeeds l15_scaled_ripple_uv_scroll_factors;
extern int scaled_ripple_vertex_counts[1] SDATA(scaled_ripple_vertex_counts);
extern int scaled_ripple_world_vertex_tables[1] SDATA(scaled_ripple_world_vertex_tables);
extern int scaled_ripple_scrolled_uv_tables[1] SDATA(scaled_ripple_scrolled_uv_tables);
extern int scaled_ripple_colour_tables[1] SDATA(scaled_ripple_colour_tables);
extern int scaled_ripple_alpha_1_fix SDATA(scaled_ripple_alpha_1_fix);
extern int scaled_ripple_effect_texture_id SDATA(scaled_ripple_effect_texture_id);
extern int scaled_ripple_vertex_alpha SDATA(scaled_ripple_vertex_alpha);
extern float quartu_ripple_mesh_wavelength SDATA(quartu_ripple_mesh_wavelength);
extern float scaled_ripple_wave_seconds_gp SDATA(scaled_ripple_wave_seconds_gp);
extern float quartu_ripple_mesh_wave_height SDATA(quartu_ripple_mesh_wave_height);
extern float quartu_ripple_mesh_uv_scroll_rate SDATA(quartu_ripple_mesh_uv_scroll_rate);
extern float quartu_ripple_vertex_scale SDATA(quartu_ripple_vertex_scale);

/* Draw callback of the sheet with 46 points, at half size. */
void draw_scaled_moby_radial_ripple_mesh(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    RippleVars *vars = (RippleVars *)m->pvars;
    unsigned int i;
    unsigned int uv_vertex_index;
    int j;
    int k;
    int r;
    int g;
    int b;
    int color;
    float scroll;
    scroll = IntToFloat(quartu_frame_count) * (quartu_ripple_mesh_uv_scroll_rate * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(scaled_ripple_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)scaled_ripple_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase =
        FastAddRots(vars->phase, 360.0f / scale_frames(scaled_ripple_wave_seconds_gp) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &r, &g, &b);
    color = (scaled_ripple_vertex_alpha << 24) | (b << 16) | (g << 8) | r;
    for (i = 0; i < SMALL_POINTS; i++) {
        float *template_vertex = scaled_ripple_template_vertices[i];
        float x = template_vertex[0];
        float y = template_vertex[1];
        float rad = square_root(x * x + y * y);
        float radius_remainder = fast_fmod(rad, quartu_ripple_mesh_wavelength);
        float w = FastNormalizeAngle(radius_remainder * DEG(360) / quartu_ripple_mesh_wavelength);
        float z = FastSin(FastAddRots(w, vars->phase));
        scaled_ripple_world_vertices[i][0] = quartu_ripple_vertex_scale * template_vertex[0] + m->pos.x;
        scaled_ripple_world_vertices[i][1] = quartu_ripple_vertex_scale * template_vertex[1] + m->pos.y;
        scaled_ripple_world_vertices[i][2] =
            quartu_ripple_vertex_scale * template_vertex[2] + m->pos.z + quartu_ripple_mesh_wave_height * z;
        scaled_ripple_colours[i] = color;
    }
    for (j = 0; j < 2; j++) {
        for (uv_vertex_index = 0; uv_vertex_index < SMALL_POINTS; uv_vertex_index++) {
            RippleUvSpeeds uv_scroll_factors = l15_scaled_ripple_uv_scroll_factors;
            scaled_ripple_scrolled_uvs[uv_vertex_index][0] =
                scaled_ripple_template_uvs[uv_vertex_index][0] + fast_fmod(scroll * uv_scroll_factors.f[j][0], 1.0f);
            scaled_ripple_scrolled_uvs[uv_vertex_index][1] =
                scaled_ripple_template_uvs[uv_vertex_index][1] + fast_fmod(scroll * uv_scroll_factors.f[j][1], 1.0f);
        }
        queue_strip_vu_state();
        for (k = 0; k < 1; k++) {
            draw_env_overlay_mesh(scaled_ripple_vertex_counts[k], scaled_ripple_world_vertex_tables[k],
                                  scaled_ripple_colour_tables[k], (void *)scaled_ripple_scrolled_uv_tables[k], 1);
        }
    }
}

extern float ripple_88_world_vertices[][3];
extern float ripple_88_template_vertices[][3];
extern int ripple_88_colours[];
extern float ripple_88_template_uvs[][2];
extern float ripple_88_scrolled_uvs[][2];
extern RippleUvSpeeds l15_ripple_88_uv_scroll_factors;
extern int ripple_88_vertex_counts[1] SDATA(ripple_88_vertex_counts);
extern int ripple_88_world_vertex_tables[1] SDATA(ripple_88_world_vertex_tables);
extern int ripple_88_scrolled_uv_tables[1] SDATA(ripple_88_scrolled_uv_tables);
extern int ripple_88_colour_tables[1] SDATA(ripple_88_colour_tables);
extern int ripple_88_alpha_1_fix SDATA(ripple_88_alpha_1_fix);
extern int ripple_88_effect_texture_id SDATA(ripple_88_effect_texture_id);
extern int ripple_88_vertex_alpha SDATA(ripple_88_vertex_alpha);
extern float quartu_ripple88_wavelength SDATA(quartu_ripple88_wavelength);
extern float ripple_88_wave_seconds_gp SDATA(ripple_88_wave_seconds_gp);
extern float quartu_ripple88_wave_height SDATA(quartu_ripple88_wave_height);
extern float quartu_ripple88_uv_scroll_rate SDATA(quartu_ripple88_uv_scroll_rate);
extern float quartu_ripple88_vertex_scale SDATA(quartu_ripple88_vertex_scale);

/* As draw_scaled_moby_radial_ripple_mesh, for the sheet with 88 points, 1.1 times as large. */
void draw_scaled_88_vertex_moby_radial_ripple_mesh(Moby *moby) {
    RippleVars *vars = (RippleVars *)moby->pvars;
    unsigned int i;
    unsigned int uv_vertex_index;
    int j;
    int k;
    int r;
    int g;
    int b;
    int color;
    float scroll;
    scroll = IntToFloat(quartu_frame_count) * (quartu_ripple88_uv_scroll_rate * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(ripple_88_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)ripple_88_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase =
        FastAddRots(vars->phase, 360.0f / scale_frames(ripple_88_wave_seconds_gp) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &r, &g, &b);
    color = (ripple_88_vertex_alpha << 24) | (b << 16) | (g << 8) | r;
    for (i = 0; i < LARGE_POINTS; i++) {
        float *template_vertex = ripple_88_template_vertices[i];
        float x = template_vertex[0];
        float y = template_vertex[1];
        float rad = square_root(x * x + y * y);
        float radius_remainder = fast_fmod(rad, quartu_ripple88_wavelength);
        float w = FastNormalizeAngle(radius_remainder * DEG(360) / quartu_ripple88_wavelength);
        float z = FastSin(FastAddRots(w, vars->phase));
        ripple_88_world_vertices[i][0] = quartu_ripple88_vertex_scale * template_vertex[0] + moby->pos.x;
        ripple_88_world_vertices[i][1] = quartu_ripple88_vertex_scale * template_vertex[1] + moby->pos.y;
        ripple_88_world_vertices[i][2] =
            quartu_ripple88_vertex_scale * template_vertex[2] + moby->pos.z + quartu_ripple88_wave_height * z;
        ripple_88_colours[i] = color;
    }
    for (j = 0; j < 2; j++) {
        for (uv_vertex_index = 0; uv_vertex_index < LARGE_POINTS; uv_vertex_index++) {
            RippleUvSpeeds uv_scroll_factors = l15_ripple_88_uv_scroll_factors;
            ripple_88_scrolled_uvs[uv_vertex_index][0] =
                ripple_88_template_uvs[uv_vertex_index][0] + fast_fmod(scroll * uv_scroll_factors.f[j][0], 1.0f);
            ripple_88_scrolled_uvs[uv_vertex_index][1] =
                ripple_88_template_uvs[uv_vertex_index][1] + fast_fmod(scroll * uv_scroll_factors.f[j][1], 1.0f);
        }
        queue_strip_vu_state();
        for (k = 0; k < 1; k++) {
            draw_env_overlay_mesh(ripple_88_vertex_counts[k], ripple_88_world_vertex_tables[k],
                                  ripple_88_colour_tables[k], (void *)ripple_88_scrolled_uv_tables[k], 1);
        }
    }
}

/* ---- The camera of the Codebot slot ---- */

extern Camera *quartu_current_camera; /* the current camera */
extern float quartu_fade_level MACRO_ADDR; /* how black the screen is, 0 to 1 */
extern char *quartu_camera_descriptors MACRO_ADDR; /* CameraDef for each camera of the level */

/* Whether the slot effect of a Codebot may start. While the path camera (id 19) is the current one, it must have
   finished, or be flying while the screen is faded (not 0). index is the row of that camera. Retail has
   this function joined with func_L15_002F8D9C. */
int can_spawn_codebot_slot_effect(int index) {
    Camera *current = quartu_current_camera;
    CameraDef *defs;
    CameraInfo *info;
    Camera *camera;
    PathCameraRun *run;
    if (current->id != CAMERA_ID_PATH) {
        return 1;
    }
    defs = (CameraDef *)quartu_camera_descriptors;
    info = defs[index].info;
    camera = info->slot;
    run = &((PathCameraState *)camera->state_buf)->run;
    if (run->stage == PATH_CAMERA_FLY && quartu_fade_level != 0.0f) {
        return 1;
    }
    return run->stage == PATH_CAMERA_DONE;
}

INCLUDE_ASM("asm/overlays", func_L15_002F8D9C);

/* ---- The look camera ---- */

extern LevelPath *quartu_paths[];
/* Whether the hero is in the place where a look camera works: one cuboid, cylinder, ball or shape on the ground, but
   not in its cylinder where it does not. */
int is_hero_in_moby_follow_camera_region(char *camera) {
    LookCameraInfo *info = CAMERA_INFO(LookCameraInfo, quartu_camera_descriptors, camera);
    int path;
    if (info->keep_out >= 0 && is_point_in_cylinder(&g_hero.motion.pos, info->keep_out)) {
        return 0;
    }
    if (info->clip_volume >= 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, info->clip_volume)) {
            return 1;
        }
    } else if (info->cylinder >= 0) {
        if (is_point_in_cylinder(&g_hero.motion.pos, info->cylinder)) {
            return 1;
        }
    } else if (info->sphere >= 0) {
        if (is_point_in_sphere((float *)(&g_hero.motion.pos), info->sphere)) {
            return 1;
        }
    } else if (info->area_path >= 0) {
        path = info->area_path;
        if (point_in_path_xy((float *)(&g_hero.motion.pos), (float *)quartu_paths[path]->points,
                             quartu_paths[path]->count)) {
            return 1;
        }
    }
    return 0;
}

extern CameraFollow quartu_camera_follow; /* l15_camera.follow */
extern CameraSystem l15_camera;

/* Whether the view is on the target of a look camera: within b degrees up or down and a degrees sideways of it. An
   angle of 0 is not tested. */
int check_moby_target_angular_limits(char *camera, float a, float b) {
    float to_target[4];
    float along_up[4];
    float target_flat[4];
    float view_flat[4];
    LookCameraInfo *info;
    CameraFollow *follow = &quartu_camera_follow;
    CameraSystem *system;
    float target_up;
    float view_up;
    float target_length;
    float view_length;
    float dot;
    float lengths;
    char *tbl = quartu_camera_descriptors;
    LevelCuboid *target;

    info = CAMERA_INFO(LookCameraInfo, tbl, camera);
    target = &quartu_cuboids[info->target_cuboid];
    if (a == 0.0f && b == 0.0f) {
        return 1;
    }
    system = &l15_camera;
    FastVecSub(to_target, &target->pos, &system->current->pos);
    target_up = FastVecDot(to_target, &follow->up_target);
    FastVecScale(along_up, &follow->up_target, target_up);
    FastVecSub(target_flat, to_target, along_up);
    target_length = FastVecLength(target_flat);
    view_up = FastVecDot(system->current->basis, &follow->up_target);
    FastVecScale(along_up, &follow->up_target, view_up);
    FastVecSub(view_flat, system->current->basis, along_up);
    view_length = FastVecLength(view_flat);
    if (b != 0.0f) {
        float target_pitch = fast_atan2(target_length, target_up);
        float view_pitch = fast_atan2(view_length, view_up);
        float difference = FastDiffRots(target_pitch, view_pitch);
        if (b * DEG_TO_RAD < difference) {
            return 0;
        }
    }
    if (a == 0.0f) {
        return 1;
    }
    dot = FastVecDot(target_flat, view_flat);
    lengths = view_length * target_length;
    if (lengths == 0.0f) {
        return 0;
    }
    if (absolute_float(DEG(90) - FastArcSin(dot / lengths)) < a * DEG_TO_RAD) {
        return 1;
    }
    return 0;
}

extern PadState g_controller_state;
extern int try_select_follow_camera_volume(char *);
extern void clear_follow_camera_volume_if_current(char *);

extern void set_follow_camera_angle_blend_from_position(void *, float, float);
extern void follow_camera_set_distance(int, float, float);
extern void follow_camera_no_pull_back(void);
extern void follow_camera_set_height(float, float);
extern void follow_camera_set_look_height(int, float, float);

#define LOOK_TURN_TICKS 200 /* until it turns at full speed */
#define LOOK_LET_GO_TICKS 300 /* LookCameraInfo.frames: the player moved the stick */
#define LOOK_WAIT_TICKS 400 /* LookCameraInfo.stick_frames: from here on it comes back if the view is near */
#define LOOK_COME_BACK_TICKS 560 /* LookCameraInfo.frames: it starts again */

/* Turns the follow camera to the target of a look camera, faster and faster over 200 ticks. When the player moves the
   stick it lets go. It comes back 260 ticks after the last move of the stick, or sooner when the view is within 30
   degrees of the target: `stick_frames` must reach 400, and it starts from 300 once the full speed was reached.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l15/gameplay/vendor/002e73c0.c, FUN_L15_002f88e8. */
void update_moby_follow_camera(void *camera) {
    LookCameraInfo *info = CAMERA_INFO(LookCameraInfo, quartu_camera_descriptors, camera);
    LevelCuboid *target = &quartu_cuboids[info->target_cuboid];
    int turns;
    int let_go;
    int wait;
    int come_back;
    int full_speed;
    float part;
    float angle;
    if (try_select_follow_camera_volume(camera) <= 0) {
        info->frames = 0;
        return;
    }
    if (is_hero_in_moby_follow_camera_region(camera) == 0) {
        info->frames = 0;
        clear_follow_camera_volume_if_current(camera);
        return;
    }
    ((FollowCameraState *)quartu_current_camera->state_buf)->control.mode = FOLLOW_CONTROL_GIANT_CLANK;
    turns = 1;
    (info->frames)++;
    let_go = scale_ticks(LOOK_LET_GO_TICKS);
    wait = scale_ticks(LOOK_WAIT_TICKS);
    come_back = scale_ticks(LOOK_COME_BACK_TICKS);
    full_speed = scale_ticks(LOOK_TURN_TICKS);
    set_nonzero_follow_camera_parameters(1.0f, 12.0f, 0.11f);
    if (g_controller_state.analog[0] != 0.0f) {
        info->frames = let_go;
    } else if (g_controller_state.analog[1] != 0.0f) {
        info->frames = let_go;
    }
    if (info->frames >= let_go) {
        if (++info->stick_frames >= wait && check_moby_target_angular_limits(camera, 30.0f, 0.0f)) {
            info->frames = come_back;
        } else {
            turns = 0;
        }
    }
    if (info->frames >= come_back) {
        turns = 1;
        info->stick_frames = 0;
        info->frames = 1;
    }
    if (full_speed < info->frames && info->frames < let_go) {
        info->stick_frames = let_go;
        info->frames = full_speed;
    }
    part = IntToFloat(info->frames) / IntToFloat(full_speed);
    angle = info->turn_speed * DEG_TO_RAD * part;
    if (turns) {
        set_follow_camera_angle_blend_from_position(&target->pos, angle, 0.0f);
    }
    if (info->distance != 0.0f) {
        follow_camera_set_distance(0, info->distance, 0.003f);
        follow_camera_no_pull_back();
    }
    if (info->height != 0.0f) {
        follow_camera_set_height(info->height, 0.003f);
    }
    if (info->look_height != 0.0f) {
        follow_camera_set_look_height(0, info->look_height, 0.005f);
    }
}
