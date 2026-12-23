/* Objects of level 02 (Aridia): Skid McMarx with the hunt for the sand sharks, his agent, the lift car, the sea, the
   rocket of the rocket launcher, the Helpdesk hints, the smoke vents and pose_camera_change_mode. The enemies and most
   of the machines are in sand_shark.c. See docs/game/aridia.md.
   Starts at 0x002E21F8 (was vendor_002E21F8.c). */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "enums/cheat.h"
#include "enums/hero_state.h"
#include "enums/hud_icon.h"
#include "enums/item_id.h"
#include "enums/moby_class.h"
#include "enums/special_item.h"
#include "enums/text_id.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/hero.h"
#include "structs/hud.h"
#include "structs/item_def.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "pvars/aridia.h"
#include "asm_functions/executable.h"
#include "asm_functions/level_02.h"
#include "asm_functions/shared_levels.h"
#include "data/level_02.h"
#include "game/audio/sound.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/render/draw.h"
#include "game/render/lights.h"
#include "game/render/partupd.h"
#include "game/system/memcard.h"
#include "game/ui/hud.h"
#include "overlays/l02_aridia/hud_frame_and_sky_shells.h"
#include "overlays/l02_aridia/sand_shark.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "enums/help_record.h"

extern Hero g_hero;
extern MoveUsage help_records[];
extern char voice_pool[];

extern int truncate_float_to_s32(float);

/* update_joint_turn. KEPT: with the arguments in this order. */
extern void update_joint_turn_r(float accel, float damping, Moby *moby, JointTurn *turn,
                                int joint) __asm__("func_L00_00263950");

extern char hero_globals_base[];
extern unsigned char help_stats_base[];
extern unsigned char item_available[]; /* has it now */
extern unsigned char items_acquired[]; /* got it once */
extern char skids_agent_dialogue_name[]; /* "McGuffin Surfer"; Skid is "Surfer Agent" (data) */
extern Vec4 skids_agent_prop_offset SDATA(skids_agent_prop_offset); /* a vector */
extern int g_current_level_index MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int aridia_game_mode MACRO_ADDR;
extern CutsceneState aridia_cutscene_state;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern LevelCuboid *aridia_cuboids MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern float aridia_fade_level MACRO_ADDR;

#define GAME_MODE_CUTSCENE 2
/* KEPT: the hero over another base, as in the game. */
#define HERO_BASE ((struct Hero *)VIA_BASE(g_hero))

/* ---- Skid's agent ---- */

/* Moby.state of the agent */
enum SkidsAgentState {
    AGENT_STARTS = 0,
    AGENT_WAITS = 1,
    AGENT_TALKS = 2,
    AGENT_CAMERA_LEAVES = 3, /* nothing found sets it: the camera flies away from it, then the picture fades out */
    AGENT_FADES_IN = 4,
    AGENT_SHOWS_MOVIE = 5
};

/* Steps of the agent's talk (DialogState.last_step) */
enum SkidsAgentStep {
    AGENT_STEP_FIRST_TALK = 0, /* its mission is done with it */
    AGENT_STEP_SELLS = 2 /* the hero gave the Zoomerator, and gets the Sonic Summoner */
};

#define AGENT_PROP_CLASS 56 /* what it holds */
#define AGENT_PROP_JOINT 2

/* Skid's agent (MOBY_CLASS_SKIDS_AGENT) */
typedef struct SkidsAgentVars {
    DialogState dialog; /* 0x00 */
    JointTurn head; /* 0x40 joint 0 */
    JointTurn body; /* 0xC0 joint 1 */
    s32 unk_140; /* 0x140 600 in the level; no code here reads it */
    u8 pad_144[8];
    s32 unk_14C; /* 0x14C 3 in the level; no code here reads it */
    s32 checkpoint_cuboid; /* 0x150 where the hero comes back after the first talk, -1 none */
    s32 talk_cuboid; /* 0x154 in there it can be spoken to from any distance, for a step that starts itself */
    s32 camera_from; /* 0x158 cuboids: AGENT_CAMERA_LEAVES goes from one to the other */
    s32 camera_to; /* 0x15C */
    Vec4 look_target; /* 0x160 a place it looks at when nothing goes on */
    u8 pad_170[2];
    s16 fidget_timer; /* 0x172 */
    s16 notice_timer; /* 0x174 while it runs it looks at the hero */
    s16 look_timer; /* 0x176 ticks until a new look_target */
    Moby *prop; /* 0x178 */
    f32 fade; /* 0x17C 1: the picture is black */
    f32 camera_t; /* 0x180 0 to 1 */
    f32 camera_speed; /* 0x184 */
} SkidsAgentVars;

/* Animations (Moby.seq). */
#define AGENT_ANIM_STANDS 0
#define AGENT_ANIM_FIDGETS 1

/* Skid's agent: waits in one place until the hero has the Zoomerator, and gives the Sonic Summoner
   for it. It is gone once the hero has that. Without it, whoever comes near is told about the race on Rilgar. It looks
   at the hero while they move in front of it, else at random places. */
void skids_agent_update(Moby *moby) {
    float v0[4];
    float v1[4];
    float v2[4];
    float v3[4];
    float v4[4];
    SkidsAgentVars *vars = (SkidsAgentVars *)moby->pvars;
    float rate, damping;
    int looks;
    attach_big_head_cheat_manipulator_to_matching_moby(moby);
    switch (moby->state) {
        case AGENT_STARTS:
            if (items_acquired[ITEM_SONIC_SUMMONER] != 0)
                goto gone;
            vars->dialog.name = skids_agent_dialogue_name;
            moby->state = AGENT_WAITS;
            DialogRequest_Init(moby, &vars->dialog);
            init_moby_height_range(moby);
            vars->prop = (Moby *)CreateMoby(AGENT_PROP_CLASS);
            vars->prop->draw_dist = 64;
            vars->prop->visible = 1;
            *(long *)&vars->prop->light = *(long *)&moby->light;
            vars->prop->flags |= MOBY_OWN_MATRIX;
            break;
        case AGENT_WAITS:
            if (vars->dialog.starts_itself == 1 && is_point_in_cuboid(&HERO_BASE->motion.pos, vars->talk_cuboid) != 0) {
                vars->dialog.range = 255.0f;
            } else {
                vars->dialog.range = 3.7f;
            }
            if (Npc_TryStartDialog(moby, &vars->dialog) != 0) {
                set_hero_in_front_of_moby_after_scene(2.2f, moby);
                moby->state = AGENT_TALKS;
            } else if (item_available[ITEM_SONIC_SUMMONER] == 0 &&
                       vec_distance_xy(&moby->pos, &HERO_BASE->motion.pos) < 3.0f) {
                /* the hint: not at the first visit, and only after 8 to 18 seconds away at 60 Hz
                   (last_time counts in tens) */
                MoveUsage *records = help_records;
                if (records[HELP_RECORD_WIN_HOVERBOARD_RACE].count != 0) {
                    int elapsed, unit;
                    elapsed = scale_ticks(gameplay_event_frame_count);
                    unit = USAGE_TIME_UNIT;
                    elapsed -= records[HELP_RECORD_WIN_HOVERBOARD_RACE].last_time * unit;
                    if (elapsed > (int)((float)scale_ticks(18) * 60.0f) ||
                        records[HELP_RECORD_WIN_HOVERBOARD_RACE].last_time * unit == 0) {
                        help_request(HELP_WIN_HOVERBOARD_RACE, HELP_RECORD_WIN_HOVERBOARD_RACE);
                    } else if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                               records[HELP_RECORD_WIN_HOVERBOARD_RACE].last_time) {
                        records[HELP_RECORD_WIN_HOVERBOARD_RACE].last_time =
                            scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                    }
                } else {
                    int now, unit;
                    records[HELP_RECORD_WIN_HOVERBOARD_RACE].count++;
                    now = scale_ticks(gameplay_event_frame_count);
                    unit = USAGE_TIME_UNIT;
                    if (now / unit > records[HELP_RECORD_WIN_HOVERBOARD_RACE].last_time) {
                        records[HELP_RECORD_WIN_HOVERBOARD_RACE].last_time =
                            scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                    }
                    records[HELP_RECORD_WIN_HOVERBOARD_RACE].level_mask =
                        records[HELP_RECORD_WIN_HOVERBOARD_RACE].level_mask | (1 << g_current_level_index) |
                        USAGE_ANYWHERE;
                }
            }
            if (moby->next_seq == AGENT_ANIM_STANDS && FastDecTimer(&vars->fidget_timer) != 0) {
                vars->fidget_timer = truncate_float_to_s32(scale_frames(random_float_between(1200.0f, 2400.0f)));
                if (moby->next_seq != AGENT_ANIM_FIDGETS) {
                    MobyBlendAnimation(moby, AGENT_ANIM_FIDGETS, 0, scale_ticks(10));
                }
            } else if (moby->next_seq == AGENT_ANIM_FIDGETS && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, AGENT_ANIM_STANDS, 0, scale_ticks(10));
            }
            break;
        case AGENT_TALKS:
            if (aridia_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = AGENT_WAITS;
                if (vars->dialog.last_step == AGENT_STEP_FIRST_TALK) {
                    mission_set_done(moby->mission);
                    if (vars->checkpoint_cuboid != -1) {
                        LevelCuboid *place = &aridia_cuboids[vars->checkpoint_cuboid];
                        set_checkpoint(&place->pos, &place->rot);
                    }
                } else if (vars->dialog.last_step == AGENT_STEP_SELLS) {
                    moby->visible = 0;
                    moby->flags |= MOBY_HIDDEN;
                    moby->collision = 0;
                    if (vars->prop != 0) {
                        vars->prop->flags |= MOBY_HIDDEN;
                        vars->prop->visible = 0;
                    }
                    play_extra_movie(2);
                    moby->state = AGENT_SHOWS_MOVIE;
                }
            } else {
                /* after the scene the hero stands in front of it, face to face */
                CutsceneState *scene = &aridia_cutscene_state;
                if (scene->moves_hero == 0) {
                    vec_scale_to_length(&scene->hero_pos, &moby->rot_row0, 2.5f);
                    FastVecAdd(&scene->hero_pos, &scene->hero_pos, &moby->pos);
                    scene->hero_pos.f[2] = probe_ground_height(&scene->hero_pos, 0, 0.5f);
                    clear_vector(&scene->hero_rot);
                    scene->hero_rot.f[2] = FastAddRots(moby->rot.z, 3.14159f);
                    scene->moves_hero = 1;
                }
            }
            break;
        case AGENT_SHOWS_MOVIE:
            grant_inventory_item(ITEM_SONIC_SUMMONER, 1);
            memcard_Save(0, -1);
            goto gone;
        case AGENT_CAMERA_LEAVES:
            ApproachWithVelocity(&vars->camera_t, &vars->camera_speed, 1.0f, g_frame_time_sq * 0.1f,
                                 g_frame_time_sq * 0.25f, g_frame_time * 0.5f);
            lerp_vector(v0, &aridia_cuboids[vars->camera_from].pos, &aridia_cuboids[vars->camera_to].pos,
                        vars->camera_t);
            {
                LevelCuboid *cuboids = aridia_cuboids;
                qcopy(v2, &cuboids[vars->camera_from].rot);
                qcopy(v3, &cuboids[vars->camera_to].rot);
            }
            v1[2] = FastAddRots(FastSubRots(v3[2], v2[2]) * vars->camera_t, v2[2]);
            v1[1] = FastAddRots(FastSubRots(v3[1], v2[1]) * vars->camera_t, v2[1]);
            v1[0] = FastAddRots(FastSubRots(v3[0], v2[0]) * vars->camera_t, v2[0]);
            set_camera_position(v0);
            set_camera_rotation(v1);
            if (vars->camera_t < 1.0f) {
                ApproachValue(&vars->fade, 0.0f, 0.1f);
            } else {
                ApproachValue(&vars->fade, 1.0f, 0.1f);
                if (vars->fade == 1.0f) {
                    moby->state = AGENT_FADES_IN;
                    pose_camera_end(0);
                }
            }
            aridia_fade_level = vars->fade;
            break;
        case AGENT_FADES_IN:
            ApproachValue(&vars->fade, 0.0f, 0.1f);
            aridia_fade_level = vars->fade;
            if (vars->fade == 0.0f) {
                if (vars->prop != 0) {
                    DeleteMoby(vars->prop);
                }
            gone:
                DeleteMoby(moby);
                return;
            }
            break;
    }
    if (vars->prop != 0) {
        moby_point_position(moby, AGENT_PROP_JOINT, &vars->prop->pos);
        get_moby_joint_matrix_in_level(moby, AGENT_PROP_JOINT, v0);
        copy_matrix3x4(&vars->prop->rot_row0, v0);
        transform_vector_by_basis(v4, &skids_agent_prop_offset, &vars->prop->rot_row0);
        FastVecAdd(&vars->prop->pos, &vars->prop->pos, v4);
        moby_build_matrix(vars->prop);
    }
    rate = 0.02f;
    damping = 0.3f;
    looks = 0;
    if (moby->next_seq == AGENT_ANIM_STANDS) {
        Vec4 *hero_pos = &HERO_BASE->motion.pos;
        looks = 1;
        if (vec_distance_xy(&moby->pos, hero_pos) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2(HERO_BASE->motion.body_center.f[0] - moby->pos.x,
                                                 HERO_BASE->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            /* hero_pos[8]: HeroMotion.displacement */
            if (FastVecLength(&hero_pos[8]) > 0.01f)
                vars->notice_timer = scale_ticks(120);
            else
                FastDecTimer(&vars->notice_timer);
        } else if (vars->notice_timer) {
            vars->notice_timer = 0;
            qcopy(&vars->look_target, &HERO_BASE->motion.body_center);
        }
        if (FastDecTimer(&vars->look_timer)) {
            float heading;
            vars->look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(&vars->look_target, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(&vars->look_target, &vars->look_target, &moby->pos);
        }
        if (vars->notice_timer) {
            qcopy(v0, &HERO_BASE->motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(v0, &vars->look_target);
        }
    }
    if (looks) {
        float yaw;
        float pitch;
        qcopy(v1, &moby->pos);
        v1[2] += 1.0f;
        FastVecSub(v2, v0, v1);
        yaw = FastSubRots(fast_atan2(v2[0], v2[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(v2), v2[2]);
        if (yaw > DEG(90))
            yaw = DEG(90);
        else if (yaw < -DEG(90))
            yaw = -DEG(90);
        if (pitch > DEG(30))
            pitch = DEG(30);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.7f;
        vars->body.yaw = yaw * 0.3f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS])
        vars->head.scale = 2.75f;
    update_joint_turn_r(rate * g_frame_scale_sq, damping * g_frame_scale_sq, moby, &vars->head, 0);
    update_joint_turn_r(rate * g_frame_scale_sq, damping * g_frame_scale_sq, moby, &vars->body, 1);
}

/* ---- Skid ---- */

extern void update_skid_mcmarx_relocation_sequence(Moby *moby);

extern char skid_mcmarx_dialogue_name[]; /* "Surfer Agent" */

/* Moby.state of Skid */
enum SkidState { SKID_STARTS = 0, SKID_WAITS = 1, SKID_TALKS = 2 };

#define SKID_STEP_GIVES_BOARD 2 /* DialogState.step: the hunt is over */

/* Animations (Moby.seq). */
#define SKID_ANIM_STANDS 0

/* Skid McMarx: afraid of the sand sharks. The hero has to kill those that count themselves (80 of 115) and the nests
   (update_skid_mcmarx_relocation_sequence), and gets the Hoverboard for it. He is gone once the hero has that. He looks
   at the hero as the agent does. */
void SkidMcMarxAridiaUpdate(Moby *moby) {
    SkidVars *vars;
    char *p;
    Hero *hero;
    float rate;
    float damping;
    int looks;
    float target[4];
    float eye[4];
    float way[4];

    vars = (SkidVars *)moby->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(moby);
    update_skid_mcmarx_relocation_sequence(moby);
    switch (moby->state) {
        case SKID_STARTS:
            if (items_acquired[ITEM_HOVERBOARD] != 0) {
                DeleteMoby(moby);
                return;
            }
            vars->hunt = HUNT_IS_OFF;
            vars->dialog.name = skid_mcmarx_dialogue_name;
            moby->state = SKID_WAITS;
            moby->update_dist = 255;
            DialogRequest_Init(moby, &vars->dialog);
            init_moby_height_range(moby);
            break;
        case SKID_WAITS:
            if (vars->dialog.starts_itself == 1 && is_point_in_cuboid(&g_hero.motion.pos, vars->talk_cuboid) != 0) {
                vars->dialog.range = 255.0f;
            } else {
                vars->dialog.range = 2.5f;
            }
            if (Npc_TryStartDialog(moby, &vars->dialog)) {
                set_hero_in_front_of_moby_after_scene(2.5f, moby);
                moby->state = SKID_TALKS;
            }
            if (vars->dialog.last_step == SKID_STEP_GIVES_BOARD) {
                help_request(HELP_GOT_HOVERBOARD, HELP_RECORD_GOT_HOVERBOARD);
                grant_inventory_item(ITEM_HOVERBOARD, 1);
                mission_set_done(moby->mission);
                set_checkpoint(&g_hero.motion.pos, &g_hero.motion.rot);
                memcard_Save(0, -1);
                DeleteMoby(moby);
                return;
            }
            if (moby->next_seq == SKID_ANIM_STANDS && FastDecTimer(&vars->fidget_timer)) {
                int fidget;
                vars->fidget_timer = truncate_float_to_s32(scale_frames(random_float_between(1200.0f, 2400.0f)));
                fidget = 1;
                if (random_integer_below(2) == 0)
                    fidget = 2;
                if (moby->next_seq != fidget)
                    MobyBlendAnimation(moby, fidget, 0, scale_ticks(10));
            } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != SKID_ANIM_STANDS) {
                MobyBlendAnimation(moby, SKID_ANIM_STANDS, 0, scale_ticks(10));
            }
            break;
        case SKID_TALKS: {
            CutsceneState *scene = &aridia_cutscene_state;
            if (scene->moves_hero == 0) {
                vec_scale_to_length(&scene->hero_pos, &moby->rot_row0, 2.5f);
                FastVecAdd(&scene->hero_pos, &scene->hero_pos, &moby->pos);
                scene->hero_pos.f[2] += 10.0f;
                scene->hero_pos.f[2] = probe_ground_height(&scene->hero_pos, 0, 0.5f);
                clear_vector(&scene->hero_rot);
                scene->hero_rot.f[2] = FastAddRots(moby->rot.z, 3.14159f);
                scene->moves_hero = 1;
            }
            if (aridia_game_mode != GAME_MODE_CUTSCENE)
                moby->state = SKID_WAITS;
        } break;
    }
    rate = 0.02f;
    damping = 0.3f;
    looks = 0;
    if (moby->next_seq == SKID_ANIM_STANDS) {
        p = (char *)&g_hero.motion.pos;
        looks = 1;
        if (vec_distance_xy(&moby->pos, p) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2((hero = (Hero *)(p - 128))->motion.body_center.f[0] - moby->pos.x,
                                                 hero->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f)
                vars->notice_timer = scale_ticks(120);
            else
                fast_dec_timer(&vars->notice_timer);
        } else if (vars->notice_timer != 0) {
            vars->notice_timer = 0;
            qcopy(&vars->look_target, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->look_timer)) {
            float heading;
            vars->look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(&vars->look_target, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(&vars->look_target, &vars->look_target, &moby->pos);
        }
        if (vars->notice_timer != 0) {
            qcopy(target, &g_hero.motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(target, &vars->look_target);
        }
    }
    if (looks) {
        float yaw;
        float pitch;
        qcopy(eye, &moby->pos);
        eye[2] += 2.0f;
        FastVecSub(way, target, eye);
        yaw = FastSubRots(fast_atan2(way[0], way[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(way), way[2]);
        if (yaw > DEG(90))
            yaw = DEG(90);
        else if (yaw < -DEG(90))
            yaw = -DEG(90);
        if (pitch > DEG(30))
            pitch = DEG(30);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.6f;
        vars->body.yaw = yaw * 0.4f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
        vars->head.scale = 2.75f;
    update_joint_turn(moby, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(moby, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

extern char hero_pos[];
extern Moby *aridia_mobys MACRO_ADDR;

/* The hunt for Skid (SkidVars.hunt). While the hero is in its area, the HUD counts the sand sharks and the nests that
   are left. When none are, the picture fades out for a moment: Skid stands at his meeting place with the hero in front
   of him, the two doors of the rocket open, and he starts to talk.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/entities/002e0dc0.c, FUN_L02_002e1fb8. */
void update_skid_mcmarx_relocation_sequence(Moby *moby) {
    SkidVars *vars = (SkidVars *)moby->pvars;
    float hero_goal[4] __attribute__((aligned(16)));
    float hero_rot[4] __attribute__((aligned(16)));
    LevelCuboid *place;
    int place_offset;
    char *base;
    float yaw;
    char *cuboids;
    if (vars->hunt == HUNT_IS_ON) {
        if (is_point_in_cuboid(hero_pos, vars->hunt_cuboid) == 0) {
            vars->hunt = HUNT_IS_OFF;
            set_hud_element_flags(vars->nests_element, 0);
            vars->nests_element = -1;
            set_hud_element_flags(vars->sharks_element, 0);
            vars->sharks_element = -1;
            return;
        }
        if (vars->sharks != 0 || vars->nests != 0)
            return;
        if (FastDecTimer(&vars->hunt_end_timer) == 0)
            return;
        vars->hunt = HUNT_IS_DONE;
        FadeToBlack(scale_ticks(16));
        set_hud_element_flags(vars->nests_element, 0);
        vars->nests_element = -1;
        set_hud_element_flags(vars->sharks_element, 0);
        /* KEPT: the address of the cuboid is made of its parts, in this order */
        cuboids = (char *)aridia_cuboids;
        place_offset = vars->meeting_cuboid << 7;
        base = cuboids;
        vars->sharks_element = -1;
        qcopy(&moby->pos, &((LevelCuboid *)(place_offset + (int)base))->pos);
        place = (LevelCuboid *)(place_offset + (int)base);
        moby->rot.z = yaw = fast_atan2(place->axis[0].f[0], place->axis[0].f[1]);
        qcopy(hero_goal, &moby->pos);
        hero_goal[0] += FastCos(yaw) * 1.5f;
        hero_goal[1] += FastSin(moby->rot.z) * 1.5f;
        clear_vector(hero_rot);
        hero_rot[2] = FastAddRots(moby->rot.z, DEG(180));
        place_hero(hero_goal, hero_rot, HERO_STATE_IDLE, 1);
        {
            int door_0 = vars->doors[0];
            int door_1 = vars->doors[1];
            base = (char *)aridia_mobys;
            ((Moby *)(base + (door_0 << 8)))->command = ROCKET_DOOR_MUST_OPEN;
            base += door_1 << 8;
            ((Moby *)base)->command = ROCKET_DOOR_MUST_OPEN;
            vars->dialog.step = SKID_STEP_GIVES_BOARD;
            vars->dialog.starts_itself = 1;
        }
    } else if (vars->hunt == HUNT_IS_OFF) {
        if (is_point_in_cuboid(hero_pos, vars->hunt_cuboid) != 0) {
            vars->hunt = HUNT_IS_ON;
            vars->sharks_element =
                show_hud_element(HUD_SLOT_COUNTER_A | HUD_KEEP_VISIBLE, HUD_ICON_COUNTER_A, init_hud_counter_no_offset,
                                 update_hud_counter_transition, draw_hud_counter, &vars->sharks, 100);
            vars->nests_element =
                show_hud_element(HUD_SLOT_NOTICE | HUD_KEEP_VISIBLE, HUD_ICON_COUNTER_B, init_hud_counter_no_offset,
                                 update_hud_counter_transition, draw_hud_counter, &vars->nests, 7);
        }
    }
}

/* ---- Lift car ---- */

extern Moby *aridia_mobys_r __asm__("D_L02_00160058") MACRO_ADDR;
extern unsigned char saved_mission_state[][16];

/* Moby.state of the lift car */
enum LiftCarState {
    CAR_STARTS = 0,
    CAR_WAITS_FOR_MISSION = 1,
    CAR_GOES_DOWN = 2,
    CAR_IS_DOWN = 3,
    CAR_GOES_UP = 4,
    CAR_IS_UP = 5,
    CAR_IS_OFF = 6 /* nothing found sets it */
};

/* Animations of its pole, which carries it */
enum LiftPoleAnim { POLE_GOES_DOWN = 0, POLE_IS_DOWN = 1, POLE_GOES_UP = 2, POLE_IS_UP = 3 };

/* The lift car (MOBY_CLASS_LIFTCAR_PLATFORM). Moby.command is 1 after a ride, until the hero steps off. */
typedef struct LiftCarVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s32 pole; /* 0xA0 the moby that moves: the car hangs on its joint 0 */
    s32 voice; /* 0xA4 of the pole's motor, -1 none */
} LiftCarVars;

/* The lift car: works once its mission is done. It goes when the hero steps on it, and comes when they are within 16
   and at its other end. On the way it stops while the hero is right below it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/entities/002e0dc0.c, FUN_L02_002e2228. */
void lift_car_update(Moby *moby) {
    LiftCarVars *vars = (LiftCarVars *)moby->pvars;
    Moby *pole = &aridia_mobys_r[vars->pole];
    Vec4 step;
    Vec4 old_rot;
    float joint_matrix[16];
    Vec4 pos;
    int goes;
    int voice;

    FastVecScale(&step, &moby->pos, -1.0f);
    qcopy(&old_rot, &moby->rot);
    moby_point_position(pole, 0, &pos);
    qcopy(&moby->pos, &pos);
    switch (moby->state) {
        case CAR_STARTS:
            get_moby_joint_matrix_in_level(pole, 0, joint_matrix);
            moby->rot.z = fast_atan2(joint_matrix[0], joint_matrix[1]);
            moby->state = CAR_WAITS_FOR_MISSION;
            MobyBlendAnimation(pole, POLE_IS_UP, 0, 0);
            break;
        case CAR_WAITS_FOR_MISSION:
            if (saved_mission_state[g_current_level_index][moby->mission] == MISSION_DONE) {
                moby->state = CAR_IS_UP;
            }
            break;
        case CAR_IS_DOWN:
        case CAR_IS_UP:
            goes = 0;
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0 && moby->command == 0) {
                goes = 1;
            } else if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 16.0f) {
                if (moby->state == CAR_IS_UP && g_hero.motion.pos.f[2] < moby->pos.z - 5.0f) {
                    goes = 1;
                } else if (moby->state == CAR_IS_DOWN && moby->pos.z + 5.0f < g_hero.motion.pos.f[2]) {
                    goes = 1;
                }
            }
            if (goes) {
                if (moby->state == CAR_IS_UP || moby->state == CAR_WAITS_FOR_MISSION) {
                    moby->state = CAR_GOES_DOWN;
                    MobySetAnimation(pole, POLE_GOES_DOWN, 0);
                    vars->voice = Moby_PlaySound(2, VOICE_LOOPS, (int)pole);
                } else {
                    moby->state = CAR_GOES_UP;
                    MobySetAnimation(pole, POLE_GOES_UP, 0);
                    vars->voice = Moby_PlaySound(0, VOICE_LOOPS, (int)pole);
                }
            } else if (g_hero.ground_moby != moby) {
                moby->command = 0;
            }
            break;
        case CAR_GOES_DOWN:
        case CAR_GOES_UP:
            get_moby_joint_matrix_in_level(pole, 0, joint_matrix);
            moby->rot.z = fast_atan2(joint_matrix[0], joint_matrix[1]);
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 1.5f && g_hero.motion.pos.f[2] < moby->pos.z - 1.5f) {
                pole->anim_speed = 0.0f;
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == pole && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
            }
            if (pole->anim_speed == 0.0f && (vec_distance_xy(&moby->pos, &g_hero.motion.pos) > 2.0f ||
                                             moby->pos.z - 1.25f < g_hero.motion.pos.f[2])) {
                pole->anim_speed = 1.0f;
                if (moby->state == CAR_GOES_DOWN) {
                    vars->voice = Moby_PlaySound(2, VOICE_LOOPS, (int)pole);
                } else {
                    vars->voice = Moby_PlaySound(0, VOICE_LOOPS, (int)pole);
                }
            }
            if (pole->anim_flags & MOBY_ANIM_LOOPED) {
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == pole && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
                if (moby->state == CAR_GOES_DOWN) {
                    moby->state = CAR_IS_DOWN;
                    MobyBlendAnimation(pole, POLE_IS_DOWN, 0, 0);
                    Moby_PlaySound(3, 0, (int)pole);
                } else {
                    moby->state = CAR_IS_UP;
                    MobyBlendAnimation(pole, POLE_IS_UP, 0, 0);
                    Moby_PlaySound(1, 0, (int)pole);
                }
                moby->command = 1;
            }
            break;
        case CAR_IS_OFF:
            break;
    }
    FastVecAdd(&step, &step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
}

/* ---- Sea ---- */

extern int aridia_occl_fallback_mode MACRO_ADDR; /* draw all of it; nothing found sets it */

/* The pieces of the sea, TexturedGrid each, and the packet with their animated picture */
extern char aridia_ocean_first_clip_draw_data[], aridia_ocean_last_clip_draw_data[];
extern char aridia_ocean_middle_clip_first_draw_data[], aridia_ocean_middle_clip_last_draw_data[];
extern char aridia_ocean_zone1_part1[], aridia_ocean_zone1_part2[], aridia_ocean_zone1_part3[];
extern char aridia_ocean_animated_frame_packet[];

/* Calls restore_view_after_textured_grid. In the list of functions it is one with call_with_stack_grid, which
   differs only in the function that it calls. */
extern void restore_view_after_ocean(void) __asm__("func_L02_002A59D8");
/* Draws one piece: textured_grid_transform_cells and textured_grid_build_gif_packet. In this level this function is at
   the address; the name RefreshPointLight, which it has in the list of functions, belongs to another one of the same
   shape. */
extern void draw_ocean_piece(void *grid) __asm__("func_00202790");
void func_L02_002EB480_r(Moby *moby) __asm__("func_L02_002EB480");

/* Moby.state of the sea */
enum OceanState { OCEAN_STARTS = 0, OCEAN_IS_DRAWN = 1 };

/* The sea (MOBY_CLASS_OCEAN_ARIDIA) */
typedef struct OceanVars {
    s32 cuboids[3]; /* each has its pieces, which are drawn while the camera is in it; -1 never */
} OceanVars;

/* Draws the pieces of the sea that can be seen from where the camera is.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/entities/002e0dc0.c, FUN_L02_002ea048. */
void func_L02_002EB480_r(Moby *moby) {
    OceanVars *vars = (OceanVars *)moby->pvars;

    /* KEPT: the floats come first here, after the fourth int in the definition (sand_shark.c). Both use the same
       registers. fog_near 0, fog_far 260080, their intensities 255 and 0; colour 15, 15, 25; frame_ticks 30, 64
       pictures from number 40. */
    begin_animated_frame_rendering(0.0f, 260080.0f, 255.0f, 0.0f, 15, 15, 25, 30, 40, 64,
                                   aridia_ocean_animated_frame_packet);
    if (aridia_occl_fallback_mode != 0 ||
        (vars->cuboids[0] != -1 && is_point_in_cuboid(aridia_camera_pos, vars->cuboids[0]))) {
        draw_ocean_piece(aridia_ocean_first_clip_draw_data);
    }
    if (aridia_occl_fallback_mode != 0 ||
        (vars->cuboids[1] != -1 && is_point_in_cuboid(aridia_camera_pos, vars->cuboids[1]))) {
        draw_ocean_piece(aridia_ocean_middle_clip_first_draw_data);
        draw_ocean_piece(aridia_ocean_zone1_part1);
        draw_ocean_piece(aridia_ocean_zone1_part2);
        draw_ocean_piece(aridia_ocean_zone1_part3);
        draw_ocean_piece(aridia_ocean_middle_clip_last_draw_data);
    }
    if (aridia_occl_fallback_mode != 0 ||
        (vars->cuboids[2] != -1 && is_point_in_cuboid(aridia_camera_pos, vars->cuboids[2]))) {
        draw_ocean_piece(aridia_ocean_last_clip_draw_data);
    }
    restore_view_after_ocean();
}

/* The sea: sets the size of its waves once, then has itself drawn in every frame. */
void ocean_aridia_update(Moby *moby) {
    switch (moby->state) {
        case OCEAN_STARTS:
            call_with_stack_grid(0.16666667f);
            moby->state = OCEAN_IS_DRAWN;
            moby->update_dist = 255;
            break;
        case OCEAN_IS_DRAWN:
            add_draw_callback_before_shrubs(draw_aridia_ocean_parts, moby);
            break;
    }
}

/* ---- Rocket ---- */

/* The first ones of the kinds of pictures for particles, as pointers to numbers of textures */
typedef struct ParticlePictures {
    u8 *kind_0_to_22[23];
    u8 *smoke; /* 0x5C */
} ParticlePictures;

/* KEPT: `short` reads these from $gp. */
extern short rocket_sink_rate SDATA(launcher_rocket_sink_rate); /* a float: 15 */
extern short rocket_smoke_color SDATA(l02_rocket_projectile_particle_color_argb);
extern s32 launcher_rocket_flame_color MACRO_ADDR; /* of its flame: only the alpha is used */
extern ParticlePictures aridia_part_type_textures;
extern int launcher_rocket_light_r SDATA(launcher_rocket_light_r); /* of the light on it */
extern int launcher_rocket_light_g SDATA(launcher_rocket_light_g),
    launcher_rocket_light_b SDATA(launcher_rocket_light_b);

#define ROCKET_SINK_RATE (*(f32 *)&rocket_sink_rate)
#define ROCKET_SMOKE_COLOR (*(s32 *)&rocket_smoke_color)

/* Moby.state of the rocket */
enum RocketState { ROCKET_IS_GONE = 0, ROCKET_FLIES = 1 };

/* The rocket of the rocket launcher (MOBY_CLASS_LAUNCHER_ROCKET) */
typedef struct LauncherRocketVars {
    Vec4 velocity; /* 0x00 for each frame */
    s32 life; /* 0x10 ticks left once it is out of sight */
} LauncherRocketVars;

/* The rocket: climbs, ever flatter, with a trail of smoke, and is deleted a second after it was last seen. It hits
   nothing: it is only something to look at.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/vendor/002ebf20.c, FUN_L02_002ebf20. */
void launcher_rocket_update(Moby *moby) {
    LauncherRocketVars *vars = (LauncherRocketVars *)moby->pvars;
    Vec4 pos, back, half, jitter;
    struct PartBase *smoke;
    s32 i;

    switch (moby->state) {
        case ROCKET_IS_GONE:
            DeleteMoby(moby);
            return;
        case ROCKET_FLIES:
            break;
        default:
            return;
    }
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    ApproachValue(&vars->velocity.f[2], 0.0f, ROCKET_SINK_RATE * g_frame_time_sq);
    moby->rot.y = DEG(90) - fast_atan2(vector_length_xy(&vars->velocity), vars->velocity.f[2]);
    /* two puffs of smoke: here, and about half a frame's way further on */
    qcopy(&pos, &moby->pos);
    FastVecScale(&half, &vars->velocity, 0.5f);
    FastVecScale(&back, &vars->velocity, -0.1f);
    for (i = 1; i >= 0; i--) {
        s32 life = scale_ticks(truncate_float_to_s32(random_float_between(20.0f, 60.0f)));
        smoke = (struct PartBase *)spawn_cloud_particle(
            &pos, &back, life, ROCKET_SMOKE_COLOR >> 24, ROCKET_SMOKE_COLOR & PART_RGB, 3,
            random_float_between(300000.0f, 500000.0f), 10000.0f, 1.0f, -0.0002f, 0.0f);
        if (smoke) {
            smoke->texture = *aridia_part_type_textures.smoke;
            smoke->draw_range = truncate_float_to_s32(4.0f) - 128;
        }
        FastVecAdd(&pos, &pos, &half);
        random_vector(&jitter, 0.5f, 1.5f);
        FastVecAdd(&pos, &pos, &jitter);
    }
    /* and a short one here, the flame */
    smoke = (struct PartBase *)spawn_cloud_particle(&moby->pos, &back, scale_ticks(6),
                                                    launcher_rocket_flame_color >> 24, ROCKET_SMOKE_COLOR & PART_RGB, 3,
                                                    250000.0f, 5000.0f, 1.0f, -0.0004f, 0.0f);
    if (smoke)
        smoke->draw_range = truncate_float_to_s32(4.0f) - 128;
    if (moby->visible == 0)
        fast_dec_timer(&vars->life);
    else
        vars->life = scale_ticks(60);
    if (vars->life == 0)
        DeleteMoby(moby);
}

/* Lets the launcher fire a rocket from pos; it flies with velocity.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/vendor/002ebf20.c, FUN_L02_002ec228. */
char *spawn_launcher_rocket(char *launcher, void *pos, float *velocity) {
    Moby *moby;
    LauncherRocketVars *vars;
    moby = CreateMoby(MOBY_CLASS_LAUNCHER_ROCKET);
    if (moby != 0) {
        moby->visible = 1;
        moby->update_dist = moby->draw_dist = 255;
        set_moby_color(moby, launcher_rocket_light_r, launcher_rocket_light_g, launcher_rocket_light_b);
        moby->flags = ((Moby *)launcher)->flags;
        qcopy(&moby->pos, pos);
        moby->rot.z = fast_atan2(velocity[0], velocity[1]);
        moby->rot.y = fast_atan2(vector_length_xy(velocity), velocity[2]);
        moby->state = ROCKET_FLIES;
        vars = (LauncherRocketVars *)moby->pvars;
        qcopy(&vars->velocity, velocity);
        vars->life = scale_ticks(60);
    }
    return (char *)moby;
}

/* ---- Helpdesk hints ---- */

extern ItemDef aridia_item_defs[];
extern unsigned char special_items_base[];
extern unsigned char special_item_veldin2_red_lock_down[];
extern unsigned short usage_stats_entry20_count NOT_SDA; /* usage_stats[USAGE_QUICK_SELECT].count */
extern unsigned short item_usage_entry36_last_time NOT_SDA; /* item_usage[36].last_time */
extern unsigned short usage_stats_entry8_count NOT_SDA; /* usage_stats[USAGE_TURN_CAMERA].count */
extern unsigned char aim_is_inverted[4] MACRO_ADDR; /* option: up and down on the camera stick is reversed */
extern unsigned char opt_cam_invert[4] MACRO_ADDR; /* option: left and right is reversed */


/* The vars of the hints. The numbers are cuboids of the level. */
typedef struct TutorialHintVars {
    s32 mission; /* 0x00 the Pyrocitor hints are about it */
    u8 pad_04[4];
    s32 unk_08; /* 0x08 3 in the level; no code here reads it */
    u8 pad_0C[4];
    s32 pyrocitor_cuboid; /* 0x10 */
    s32 swingshot_cuboid; /* 0x14 */
    s32 swing_done_cuboid; /* 0x18 on the other side: they can do it */
    s32 swing_cuboid; /* 0x1C round the swing target, down to 4 below it */
    Vec4 last_hero_pos; /* 0x20 no code here reads it */
    s32 swings; /* 0x30 that the hero has ended */
    u8 pad_34[12];
    s32 camera_cuboid; /* 0x40 */
    s32 special_item_cuboid; /* 0x44 the hero gets special item 20 here, which nothing found reads */
    s32 skill_from_cuboid; /* 0x48 */
    s32 skill_to_cuboid; /* 0x4C */
    s32 pad_frames; /* 0x50 how long the hero has stood on Trespasser pads */
    s32 skill_state; /* 0x54 enum SwingSkillState */
    s32 camera_hints; /* 0x58 they were in camera_cuboid */
    s32 quick_select_cuboid; /* 0x5C */
} TutorialHintVars;

/* TutorialHintVars.skill_state */
enum SwingSkillState { SKILL_NOT_TRIED = 0, SKILL_IN_THE_AIR = 1 };

#define SKILL_POINT_SWING 1 /* row of gSkillPoints */
#define SPECIAL_ITEM_20 20 /* not known */

#define ITEM_COUNT 37
/* KEPT: all these reach the globals through a base, as in the game. */
#define HELP_RECORDS ((MoveUsage *)VIA_BASE(help_records))
#define USAGE_NOW (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT)
/* A word of g_hero, from hero_pos: that is the place of HeroMotion.pos in it. */
#define HERO_WORD(field) (*(int *)(VIA_BASE(hero_pos) + ((int)&((Hero *)0)->field - (int)&((Hero *)0)->motion.pos)))

typedef struct ItemFlags {
    unsigned char has[32];
} ItemFlags;

/* The Helpdesk hints of the level (MOBY_CLASS_ARIDIA_HELP_HINTS): each has its place, and is told when the hero does
   not seem to know it yet. Also a skill point: to swing over a gap (from one cuboid to the other) without a touch of
   the ground. */
void help_hints_update_l02(Moby *moby) {
    TutorialHintVars *vars = (TutorialHintVars *)moby->pvars;
    moby->update_dist = 255;

    /* Quick select: never used, and there are two things in the hand to choose from. */
    if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->quick_select_cuboid) != 0 &&
        (unsigned int)HERO_WORD(state.control_mode) <= HERO_MODE_RUN) {
        MoveUsage *records = HELP_RECORDS;
        if (records[HELP_RECORD_QUICK_SELECT].count == 0 && usage_stats_entry20_count == 0) {
            int count = 0;
            int i;
            for (i = 0; i < ITEM_COUNT; i++) {
                if (aridia_item_defs[i].slot == 0 && i != ITEM_WRENCH && i != ITEM_DRONE_DEVICE) {
                    if ((VIA_BASE(item_available))[i] != 0) {
                        count++;
                    }
                }
            }
            if (count >= 2) {
                help_request(HELP_QUICK_SELECT, HELP_RECORD_QUICK_SELECT);
            }
        }
    }

    /* The skill point */
    switch (vars->skill_state) {
        case SKILL_NOT_TRIED:
            if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->skill_from_cuboid) != 0) {
                if (HERO_WORD(state.current) == HERO_STATE_GRAPPLE_SWING) {
                    vars->skill_state = SKILL_IN_THE_AIR;
                }
            }
            break;
        case SKILL_IN_THE_AIR: {
            Hero *hero = (Hero *)VIA_BASE(g_hero);
            if (hero->grounded_frames != 0) {
                vars->skill_state = SKILL_NOT_TRIED;
            } else if (is_point_in_cuboid(&hero->motion.pos, vars->skill_to_cuboid) != 0) {
                unsigned char *skill_points = VIA_BASE(gSkillPoints);
                if (skill_points[SKILL_POINT_SWING] == 0) {
                    skill_points[SKILL_POINT_SWING] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
            break;
        }
    }

    /* Try the Pyrocitor: they have it, and died six times in the mission.
       BUG: the uses of an item are in its own row of item_usage, this is 20 rows later. So using it does not hold the
       hint back. */
    {
        MoveUsage *records = HELP_RECORDS;
        if (records[HELP_RECORD_TRY_PYROCITOR].count == 0) {
            if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->pyrocitor_cuboid) != 0) {
                int mission = vars->mission;
                if (saved_mission_state[g_current_level_index][mission] != MISSION_DONE) {
                    unsigned char *items = VIA_BASE(item_available);
                    if (items[ITEM_PYROCITOR] != 0 && ((int *)VIA_BASE(mission_death_counts))[mission] >= 6) {
                        int elapsed =
                            scale_ticks(gameplay_event_frame_count) - item_usage_entry36_last_time * USAGE_TIME_UNIT;
                        if (scale_ticks(18000) < elapsed) {
                            help_request(HELP_TRY_PYROCITOR, HELP_RECORD_TRY_PYROCITOR);
                        }
                    }
                }
            }
        }
    }

    /* Camera: they have not turned it three times yet; and that it can be reversed, when it is so both ways. */
    if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->camera_cuboid) != 0) {
        vars->camera_hints = 1;
    }
    if (vars->camera_hints != 0) {
        if (usage_stats_entry8_count < 3) {
            MoveUsage *records = HELP_RECORDS;
            if (!((u32)records[HELP_RECORD_CAMERA_STICK].level_mask & (1 << g_current_level_index))) {
                help_request(HELP_CAMERA_STICK, HELP_RECORD_CAMERA_STICK);
            }
        }
        if (aim_is_inverted[0] != 0 && opt_cam_invert[0] != 0) {
            MoveUsage *records = HELP_RECORDS;
            if (!((u32)records[HELP_RECORD_REVERSE_CAMERA].level_mask & (1 << g_current_level_index))) {
                help_request(HELP_REVERSE_CAMERA, HELP_RECORD_REVERSE_CAMERA);
            }
        } else {
            MoveUsage *records = HELP_RECORDS;
            records[HELP_RECORD_REVERSE_CAMERA].count = HELP_RECORD_NEVER;
        }
    }

    /* Buy the Pyrocitor: they do not have it, and died three times in the mission. */
    {
        MoveUsage *records = HELP_RECORDS;
        if (records[HELP_RECORD_BUY_PYROCITOR].count == 0) {
            if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->pyrocitor_cuboid) != 0) {
                int mission = vars->mission;
                if (saved_mission_state[g_current_level_index][mission] != MISSION_DONE) {
                    unsigned char *items = VIA_BASE(item_available);
                    if (items[ITEM_PYROCITOR] == 0 && (float)((int *)VIA_BASE(mission_death_counts))[mission] >= 3.0f) {
                        help_request(HELP_BUY_PYROCITOR, HELP_RECORD_BUY_PYROCITOR);
                    }
                }
            }
        }
    }

    /* Swing farther: they let go twice and are at the target again. No more once they were on the other side. */
    {
        MoveUsage *records = HELP_RECORDS;
        if (records[HELP_RECORD_SWING_FARTHER].count == 0) {
            Hero *hero;
            if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->swing_done_cuboid) != 0) {
                records[HELP_RECORD_SWING_FARTHER].count = HELP_RECORD_NEVER;
            }
            hero = (Hero *)VIA_BASE(g_hero);
            if (hero->state.current != HERO_STATE_GRAPPLE_SWING && hero->state.prev == HERO_STATE_GRAPPLE_SWING &&
                hero->state_timer == 1) {
                vars->swings++;
            }
            if (vars->swings >= 2) {
                if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->swing_cuboid) != 0) {
                    help_request(HELP_SWING_FARTHER, HELP_RECORD_SWING_FARTHER);
                }
            }
        }
    }

    /* Needs the Swingshot: at once, and again only when they were away for 8 to 18 seconds at 60 Hz (last_time
       counts in tens; while they stay it is moved on). */
    if (((ItemFlags *)VIA_BASE(item_available))->has[ITEM_SWINGSHOT] == 0) {
        if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->swingshot_cuboid) != 0) {
            MoveUsage *records = HELP_RECORDS;
            int elapsed = scale_ticks(gameplay_event_frame_count) -
                          records[HELP_RECORD_NEED_SWINGSHOT].last_time * USAGE_TIME_UNIT;
            if ((int)(scale_ticks(18) * 60.0f) < elapsed ||
                records[HELP_RECORD_NEED_SWINGSHOT].last_time * USAGE_TIME_UNIT == 0) {
                help_request(HELP_NEED_SWINGSHOT, HELP_RECORD_NEED_SWINGSHOT);
            } else {
                int now = USAGE_NOW;
                if (records[HELP_RECORD_NEED_SWINGSHOT].last_time < now) {
                    records[HELP_RECORD_NEED_SWINGSHOT].last_time = USAGE_NOW;
                }
            }
        }
    }
    /* Use the Swingshot: the same, but the first visit is only noted. No more once they were at the swing target. */
    if (((ItemFlags *)VIA_BASE(item_available))->has[ITEM_SWINGSHOT] != 0 &&
        is_point_in_cuboid(VIA_BASE(hero_pos), vars->swingshot_cuboid) != 0) {
        MoveUsage *records = HELP_RECORDS;
        if (records[HELP_RECORD_USE_SWINGSHOT].count != 0) {
            int elapsed = scale_ticks(gameplay_event_frame_count) -
                          records[HELP_RECORD_USE_SWINGSHOT].last_time * USAGE_TIME_UNIT;
            if ((int)(scale_ticks(18) * 60.0f) < elapsed ||
                records[HELP_RECORD_USE_SWINGSHOT].last_time * USAGE_TIME_UNIT == 0) {
                help_request(HELP_USE_SWINGSHOT, HELP_RECORD_USE_SWINGSHOT);
            } else {
                int now = USAGE_NOW;
                if (records[HELP_RECORD_USE_SWINGSHOT].last_time < now) {
                    records[HELP_RECORD_USE_SWINGSHOT].last_time = USAGE_NOW;
                }
            }
        } else {
            int now;
            records[HELP_RECORD_USE_SWINGSHOT].count++;
            now = USAGE_NOW;
            if (records[HELP_RECORD_USE_SWINGSHOT].last_time < now) {
                records[HELP_RECORD_USE_SWINGSHOT].last_time = USAGE_NOW;
            }
            records[HELP_RECORD_USE_SWINGSHOT].level_mask =
                records[HELP_RECORD_USE_SWINGSHOT].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
        }
    } else if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->swing_cuboid) != 0) {
        MoveUsage *records = HELP_RECORDS;
        records[HELP_RECORD_USE_SWINGSHOT].count = HELP_RECORD_NEVER;
    }

    /* On a Trespasser pad: first what it is, then, after ten seconds on pads, how it is controlled. */
    {
        MoveUsage *records = HELP_RECORDS;
        unsigned short lock_count = records[HELP_RECORD_INVINCO_LOCK].count;
        if (lock_count == 0 || records[HELP_RECORD_TRESPASSER_CONTROLS].count == 0) {
            Hero *hero = (Hero *)VIA_BASE(g_hero);
            if (hero->state.current == HERO_STATE_STAND_STILL) {
                Moby *ground = hero->ground_moby;
                if (ground != 0 && ground->oclass == MOBY_CLASS_TRESPASSER_PAD) {
                    if (lock_count == 0) {
                        help_request(HELP_INVINCO_LOCK, HELP_RECORD_INVINCO_LOCK);
                    } else if (records[HELP_RECORD_TRESPASSER_CONTROLS].count == 0) {
                        vars->pad_frames++;
                        if (scale_ticks(600) < vars->pad_frames) {
                            help_request(HELP_TRESPASSER_CONTROLS, HELP_RECORD_TRESPASSER_CONTROLS);
                        }
                    }
                }
            }
        }
    }

    {
        unsigned char *special_items = VIA_BASE(gSpecialItems);
        if (special_items[SPECIAL_ITEM_20] == 0) {
            if (is_point_in_cuboid(VIA_BASE(hero_pos), vars->special_item_cuboid) != 0) {
                special_items[SPECIAL_ITEM_20] = 1;
            }
        }
    }
    qcopy(&vars->last_hero_pos, VIA_BASE(hero_pos));
}

/* ---- Smoke vents ---- */

/* The numbers of the two kinds of vent, from the level's data: for a second, and ticks at 60 frames. A `variation` is
   the part of a value that is random: 0.1 is up to ten percent more or less. The fourth number of a velocity is the
   size of the particle. */
/* smoke of the kind that changes, and of the small one */
extern float changing_vent_smoke_speed SDATA(changing_vent_smoke_speed);
extern float changing_vent_smoke_end_rise_speed SDATA(changing_vent_smoke_end_rise_speed);
extern float changing_vent_smoke_end_side_speed_max SDATA(changing_vent_smoke_end_side_speed_max);
extern float changing_vent_smoke_speed_variation SDATA(changing_vent_smoke_speed_variation),
    changing_vent_smoke_ticks_variation SDATA(changing_vent_smoke_ticks_variation);
extern int changing_vent_smoke_mid_ticks SDATA(changing_vent_smoke_mid_ticks),
    changing_vent_smoke_out_ticks SDATA(changing_vent_smoke_out_ticks);
extern float changing_vent_smoke_size_min SDATA(changing_vent_smoke_size_min),
    changing_vent_smoke_size_max SDATA(changing_vent_smoke_size_max);
extern float changing_vent_smoke_end_size_min SDATA(changing_vent_smoke_end_size_min),
    changing_vent_smoke_end_size_max SDATA(changing_vent_smoke_end_size_max);
extern int changing_vent_smoke_start_color_from SDATA(changing_vent_smoke_start_color_from),
    changing_vent_smoke_start_color_to SDATA(changing_vent_smoke_start_color_to);
extern int changing_vent_smoke_end_color_from SDATA(changing_vent_smoke_end_color_from),
    changing_vent_smoke_end_color_to SDATA(changing_vent_smoke_end_color_to);
extern float small_vent_smoke_speed SDATA(small_vent_smoke_speed);
extern float small_vent_smoke_end_rise_speed SDATA(small_vent_smoke_end_rise_speed);
extern float small_vent_smoke_end_side_speed_max SDATA(small_vent_smoke_end_side_speed_max);
extern float small_vent_smoke_speed_variation SDATA(small_vent_smoke_speed_variation),
    small_vent_smoke_ticks_variation SDATA(small_vent_smoke_ticks_variation);
extern int small_vent_smoke_in_ticks_max SDATA(small_vent_smoke_in_ticks_max);
extern int small_vent_smoke_mid_ticks SDATA(small_vent_smoke_mid_ticks),
    small_vent_smoke_out_ticks SDATA(small_vent_smoke_out_ticks);
extern float small_vent_smoke_size_min SDATA(small_vent_smoke_size_min),
    small_vent_smoke_size_max SDATA(small_vent_smoke_size_max);
extern float small_vent_smoke_end_size_min SDATA(small_vent_smoke_end_size_min),
    small_vent_smoke_end_size_max SDATA(small_vent_smoke_end_size_max);
extern int small_vent_smoke_start_color_from SDATA(small_vent_smoke_start_color_from),
    small_vent_smoke_start_color_to SDATA(small_vent_smoke_start_color_to);
extern int small_vent_smoke_end_color_from SDATA(small_vent_smoke_end_color_from),
    small_vent_smoke_end_color_to SDATA(small_vent_smoke_end_color_to);
/* sparks of the two */
extern float changing_vent_spark_speed SDATA(changing_vent_spark_speed);
extern float changing_vent_spark_end_speed SDATA(changing_vent_spark_end_speed);
extern float changing_vent_spark_end_fall_speed SDATA(changing_vent_spark_end_fall_speed);
extern float changing_vent_spark_jitter_max SDATA(changing_vent_spark_jitter_max);
extern float changing_vent_spark_speed_variation SDATA(changing_vent_spark_speed_variation),
    changing_vent_spark_ticks_variation SDATA(changing_vent_spark_ticks_variation);
extern int changing_vent_spark_in_ticks_max SDATA(changing_vent_spark_in_ticks_max);
extern int changing_vent_spark_mid_ticks SDATA(changing_vent_spark_mid_ticks),
    changing_vent_spark_out_ticks SDATA(changing_vent_spark_out_ticks);
extern float changing_vent_spark_size_min SDATA(changing_vent_spark_size_min),
    changing_vent_spark_size_max SDATA(changing_vent_spark_size_max);
extern float changing_vent_spark_end_size_min SDATA(changing_vent_spark_end_size_min),
    changing_vent_spark_end_size_max SDATA(changing_vent_spark_end_size_max);
extern int changing_vent_spark_start_color_from SDATA(changing_vent_spark_start_color_from),
    changing_vent_spark_start_color_to SDATA(changing_vent_spark_start_color_to);
extern int changing_vent_spark_end_color_from SDATA(changing_vent_spark_end_color_from),
    changing_vent_spark_end_color_to SDATA(changing_vent_spark_end_color_to);
extern float small_vent_spark_speed SDATA(small_vent_spark_speed);
extern float small_vent_spark_end_speed SDATA(small_vent_spark_end_speed);
extern float small_vent_spark_end_fall_speed SDATA(small_vent_spark_end_fall_speed);
extern float small_vent_spark_jitter_max SDATA(small_vent_spark_jitter_max);
extern float small_vent_spark_speed_variation SDATA(small_vent_spark_speed_variation),
    small_vent_spark_ticks_variation SDATA(small_vent_spark_ticks_variation);
extern int small_vent_spark_in_ticks_max SDATA(small_vent_spark_in_ticks_max);
extern int small_vent_spark_mid_ticks SDATA(small_vent_spark_mid_ticks),
    small_vent_spark_out_ticks SDATA(small_vent_spark_out_ticks);
extern float small_vent_spark_size_min SDATA(small_vent_spark_size_min),
    small_vent_spark_size_max SDATA(small_vent_spark_size_max);
extern float small_vent_spark_end_size_min SDATA(small_vent_spark_end_size_min),
    small_vent_spark_end_size_max SDATA(small_vent_spark_end_size_max);
extern int small_vent_spark_start_color_from SDATA(small_vent_spark_start_color_from),
    small_vent_spark_start_color_to SDATA(small_vent_spark_start_color_to);
extern int small_vent_spark_end_color_from SDATA(small_vent_spark_end_color_from),
    small_vent_spark_end_color_to SDATA(small_vent_spark_end_color_to);
extern int changing_vent_spark_texture SDATA(changing_vent_spark_texture),
    small_vent_spark_texture SDATA(small_vent_spark_texture);
/* ticks between two bursts of sparks */
extern int small_vent_spark_interval_min SDATA(small_vent_spark_interval_min),
    small_vent_spark_interval_max SDATA(small_vent_spark_interval_max);
extern int changing_vent_spark_interval_min SDATA(changing_vent_spark_interval_min),
    changing_vent_spark_interval_max SDATA(changing_vent_spark_interval_max);

/* Moby.state of a vent: its kind + 1 once it has started */
enum SmokeVentState { VENT_STARTS = 0, VENT_IS_SMALL = 1, VENT_CHANGES = 2, VENT_IS_REMOVED = 3 };

#define VENT_RADIUS 6.0f /* of what must be in the picture */
#define VENT_VIEW_DISTANCE 120.0f
#define OUT_OF_VIEW (-1) /* FastBSphereCheck */

/* A smoking hole (MOBY_CLASS_SMOKE_VENT). The smoke goes along the moby's x axis. */
typedef struct SmokeVentVars {
    u8 kind; /* 0x00 the state after VENT_STARTS, less 1 */
    u8 pad_01[191]; /* some of it has numbers in the level that no code here reads */
    s32 burst_timer; /* 0xC0 */
    s32 change_timer; /* 0xC4 VENT_CHANGES: ticks until the smoke starts fast or slowly instead */
    s32 smoke_in_ticks; /* 0xC8 how long a puff takes to come out at most, 10 or 30 */
} SmokeVentVars;

#define RANDOM_PART(variation) (random_float_between(-(variation), (variation)) + 1.0f)
#define RANDOM_TICKS(value) truncate_float_to_s32(scale_frames(value))
#define RANDOM_COLOR(from, to) FastTweenColor(from, to, random_float_between(0.0f, 1.0f))

/* Every now and then one spark; one time in seven 5 to 9. SET is the front of the names of the numbers. */
#define VENT_SPARKS(SET, interval_min, interval_max)                                                                   \
    if (fast_dec_timer(&vars->burst_timer)) {                                                                          \
        int count;                                                                                                     \
        int i;                                                                                                         \
        vars->burst_timer = RANDOM_TICKS(random_float_between((float)interval_min, (float)interval_max));              \
        count = random_integer_below(7) ? 1 : random_integer_below(5) + 5;                                             \
        for (i = 0; i < count; i++) {                                                                                  \
            random_vector(&side, 0.0f, SET##_jitter_max * g_frame_time);                                               \
            vec_scale_to_length(&velocity, &moby->rot_row0,                                                            \
                                SET##_speed * RANDOM_PART(SET##_speed_variation) * g_frame_time);                      \
            FastVecAdd(&velocity, &velocity, &side);                                                                   \
            vec_scale_to_length(&end_velocity, &velocity,                                                              \
                                SET##_end_speed * RANDOM_PART(SET##_speed_variation) * g_frame_time);                  \
            end_velocity.z -= SET##_end_fall_speed * g_frame_time;                                                     \
            velocity.w = random_float_between(SET##_size_min, SET##_size_max);                                         \
            end_velocity.w = random_float_between(SET##_end_size_min, SET##_end_size_max);                             \
            PartType02Spawn(&moby->pos, &velocity, &end_velocity,                                                      \
                            RANDOM_COLOR(SET##_start_color_from, SET##_start_color_to),                                \
                            RANDOM_COLOR(SET##_end_color_from, SET##_end_color_to),                                    \
                            RANDOM_TICKS((float)SET##_in_ticks_max * random_float_between(0.0f, 1.0f) + 1.0f),         \
                            RANDOM_TICKS((float)SET##_mid_ticks * RANDOM_PART(SET##_ticks_variation)),                 \
                            RANDOM_TICKS((float)SET##_out_ticks * RANDOM_PART(SET##_ticks_variation)), SET##_texture); \
        }                                                                                                              \
    }

/* One puff of smoke that turns upwards, and a little to a side. in_ticks: the longest time it takes to fade in. */
#define VENT_SMOKE(SET, in_ticks)                                                                       \
    {                                                                                                   \
        float rise;                                                                                     \
        {                                                                                               \
            float part = RANDOM_PART(SET##_speed_variation);                                            \
            vec_scale_to_length(&velocity, &moby->rot_row0, SET##_speed * part * g_frame_time);         \
        }                                                                                               \
        {                                                                                               \
            float part = RANDOM_PART(SET##_speed_variation);                                            \
            rise = SET##_end_rise_speed;                                                                \
            rise = rise * part;                                                                         \
        }                                                                                               \
        rise = rise * g_frame_time;                                                                     \
        clear_vector(&end_velocity);                                                                    \
        end_velocity.z = rise;                                                                          \
        {                                                                                               \
            float speed = random_float_between(-SET##_end_side_speed_max, SET##_end_side_speed_max);    \
            vec_scale_to_length(&side, &moby->rot_row1, speed * g_frame_time);                          \
        }                                                                                               \
        FastVecAdd(&end_velocity, &end_velocity, &side);                                                \
        velocity.w = random_float_between(SET##_size_min, SET##_size_max);                              \
        end_velocity.w = random_float_between(SET##_end_size_min, SET##_end_size_max);                  \
        PartType02Spawn(&moby->pos, &velocity, &end_velocity,                                           \
                        RANDOM_COLOR(SET##_start_color_from, SET##_start_color_to),                     \
                        RANDOM_COLOR(SET##_end_color_from, SET##_end_color_to),                         \
                        RANDOM_TICKS((float)in_ticks * random_float_between(0.0f, 1.0f) + 1.0f),        \
                        RANDOM_TICKS((float)SET##_mid_ticks * RANDOM_PART(SET##_ticks_variation)),      \
                        RANDOM_TICKS((float)SET##_out_ticks * RANDOM_PART(SET##_ticks_variation)), -1); \
    }

/* A vent: smoke and sparks. A small one does nothing while it is out of view, and smokes one time in four; a changing
   one does all in one time in four then, and smokes always while it can be seen. */
void smoke_vent_update(Moby *moby) {
    Vec4A sphere;
    Vec4A velocity;
    Vec4A end_velocity;
    Vec4A side;
    SmokeVentVars *vars = (SmokeVentVars *)moby->pvars;

    switch (moby->state) {
        case VENT_STARTS:
            moby->state = vars->kind + 1;
            euler_rotation_basis(&moby->rot_row0, &moby->rot);
            break;
        case VENT_IS_SMALL:
            qcopy(&sphere, &moby->pos);
            sphere.w = VENT_RADIUS;
            if (FastBSphereCheck(&sphere, VENT_VIEW_DISTANCE) == OUT_OF_VIEW)
                break;
            VENT_SPARKS(small_vent_spark, small_vent_spark_interval_min, small_vent_spark_interval_max)
            if (random_integer_below(4))
                break;
            VENT_SMOKE(small_vent_smoke, small_vent_smoke_in_ticks_max)
            break;
        case VENT_CHANGES:
            if (fast_dec_timer(&vars->change_timer)) {
                if (vars->smoke_in_ticks <= 20)
                    vars->smoke_in_ticks = 30;
                else
                    vars->smoke_in_ticks = 10;
                vars->change_timer = RANDOM_TICKS(random_float_between(120.0f, 180.0f));
            }
            qcopy(&sphere, &moby->pos);
            sphere.w = VENT_RADIUS;
            if (FastBSphereCheck(&sphere, VENT_VIEW_DISTANCE) == OUT_OF_VIEW) {
                if (random_integer_below(4))
                    break;
            }
            VENT_SPARKS(changing_vent_spark, changing_vent_spark_interval_min, changing_vent_spark_interval_max)
            VENT_SMOKE(changing_vent_smoke, vars->smoke_in_ticks)
            break;
        case VENT_IS_REMOVED:
            DeleteMoby(moby);
            break;
    }
}
LINKER_REMNANT("asm/overlays", func_L02_002F9E40);

/* ---- Camera ---- */

extern CameraSystem l02_camera;

/* Changes how the pose camera, which must be the current one, goes on to its goal (enum PoseCameraMode), and gives it
   that many frames for it. To orbit, it starts from where it is seen from the hero now.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/vendor/002ebf20.c, FUN_L02_002f8a18. */
void pose_camera_change_mode(int mode, int frames) {
    CameraSystem *cameras = &l02_camera;
    Camera *camera = cameras->current;
    PoseCameraState *pose = (PoseCameraState *)camera->state_buf;
    PoseCameraMove *move = &pose->move;

    camera->mode = mode;
    switch (mode) {
        case POSE_CAMERA_ORBIT:
            qcopy(&pose->move.center, &g_hero.motion.pos);
            compute_spherical_offset_from_positions(pose->move.polar, &cameras->pos, &g_hero.motion.pos);
            /* fall through */
        case POSE_CAMERA_EASE:
            move->frames = frames;
            pose->move.frames_left = frames;
            break;
    }
}
