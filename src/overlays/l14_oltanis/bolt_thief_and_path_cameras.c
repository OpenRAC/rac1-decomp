/* Level 14 (Oltanis), the last part of its own code. What the player sees of it: docs/game/oltanis.md.
   The list of classes says which function runs each frame for which moby (docs/game/mobys.md):

     class  update function                    what it is
     923    minebot_update_l14                    MineBot (its error texts call it that): brings a mine and goes away
     924    sam_update                         Sam, who gives the infobot for Quartu
     1193   tank_bomb_update              bomb of the hovertank (heavy_interceptor_and_turrets.c)
     1260   textured_grid_update_l14  draws the textured grid far below the city
     1352   swing_targets_lift_update  brings the Swingshot targets up when a button is pressed
     1354   morphoray_pickup_update            the Morph-o-Ray that lies there
     1395   unfolding_column_update            column that unfolds when a button is pressed
     1396   (none here)                        its pivot
     1397   unfolding_column_piece_update      one of its six pieces
     1416   floor_button_update_l14            button on the floor
     1417   flying_car_update                  flying car with a target for the Swingshot under it
     1418   level_effects_update               19 textured effects that belong to the level
     1559   street_light_skill_point_update        the skill point for the street lights, and sparks in scenes 3 to 5

   The rest are the two cameras of the grind race: camera 20 flies along the rails before it, camera 21 follows the hero
   and lets the rail robots shoot.

   Times are in ticks of 1/60 second; scale_ticks makes frames of them. The numbers after the declarations are the
   values in the PAL game.

   In this file, in order:
     The engine flames of the rocket (moby 922) of the fighter 921: spawn_statue_rocket_exhaust
     MineBot (moby 923): minebot_update_l14
     Sam (moby 924): sam_update
     Bomb of a hovertank (moby 1193): tank_bomb_update
     The textured grid far below the city (moby 1260): textured_grid_update_l14
     Swingshot targets that come up (moby 1352): swing_targets_lift_update
     The Morph-o-Ray that lies there (moby 1354): morphoray_pickup_update
     The column that unfolds (mobys 1395 to 1397): unfolding_column_update
     Button on the floor (moby 1416): floor_button_update_l14
     Flying car (moby 1417): flying_car_update
     The rest of the scenery (mobys 1418 and 1559): draw_level14_textured_effect_list
     The camera while the hero hangs under a flying car: follow_car_with_swing_camera
     Camera 20: the flight along the rails before the race: start_race_intro_camera
     Camera 21: the race itself: start_race_camera */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/plasmabot.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "asm_functions/shared_levels.h"
#include "data/level_14.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "game/audio/music.h"
#include "overlays/shared/blarg_commander.h"
#include "overlays/l14_oltanis/heavy_interceptor_and_turrets.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/hero_state.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "structs/hit_message.h"
#include "structs/moby_anim.h"
#include "structs/knockback.h"
#include "structs/color_fade.h"
#include "structs/target_info.h"
#include "structs/joint_turn.h"
#include "structs/dialog.h"
#include "structs/cutscene.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/path.h"
#include "structs/voice.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/collision.h"
#include "structs/help.h"
#include "structs/view.h"
#include "structs/level_rail.h"
#include "pvars/floor_button.h"
#include "pvars/swing_target.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/textured_grid.h"

extern Hero g_hero;
extern char hero_pos[]; /* Hero.motion.pos */
extern Moby *oltanis_mobys MACRO_ADDR;
extern LevelPath *oltanis_paths[];
extern LevelCuboid *l14_cuboids MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern int oltanis_game_mode MACRO_ADDR; /* enum GameMode */
extern s32 level_moby_killed[][64]; /* in the saved game: a bit for each save id */
extern u8 saved_mission_state[]; /* in the saved game: 16 for each level */
extern float g_frame_time MACRO_ADDR;
extern int truncate_float_to_s32(float);

/* ---- The engine flames of the rocket (moby 922) of the fighter 921 ---- */

extern float oltanis_zero_vector[] MACRO_ADDR;
/* Where the engine is, in metres along the axes of the moby */
extern float rocket_exhaust_forward SDATA(rocket_exhaust_forward); /* -0.3 */
extern float rocket_exhaust_side SDATA(rocket_exhaust_side); /* 0 */
extern float rocket_exhaust_up SDATA(rocket_exhaust_up); /* 0 */
extern float rocket_exhaust_ring_forward SDATA(rocket_exhaust_ring_forward); /* 0.25 */
extern float rocket_exhaust_smoke_forward SDATA(rocket_exhaust_smoke_forward); /* -0.5 */
extern int rocket_exhaust_color SDATA(rocket_exhaust_color); /* orange */

/* What comes out of the engine of the rocket in each frame: two short orange lights, three white ones that turn against
   each other and last 2, 4 and 8 ticks, and mostly also a grey puff of smoke that lasts a second. The fighters have
   nearly the same (spawn_enemy_fighter_exhaust, wind_lightning_and_taxi.c). */
void spawn_statue_rocket_exhaust(Moby *moby) {
    Vec4 step;
    Vec4 pos;
    Vec4 middle;
    Particle *puff;
    int i, j, spin, life, turn, grey;
    float size;

    FastVecScale(&step, &moby->rot_row0, rocket_exhaust_forward);
    FastVecAdd(&pos, &moby->pos, &step);
    FastVecScale(&step, &moby->rot_row2, rocket_exhaust_up);
    FastVecAdd(&pos, &pos, &step);
    qcopy(&middle, &pos);
    FastVecScale(&step, &moby->rot_row1, rocket_exhaust_side);
    FastVecAdd(&pos, &pos, &step);
    for (i = 1; i >= 0; i--) {
        spin = random_integer_below(16);
        turn = random_integer_below(2) == 0 ? spin : -spin;
        puff = spawn_drifting_glow_particle(&pos, 0.2f, 1.0f, 0.9f, turn, oltanis_zero_vector, 200000.0f,
                                            rocket_exhaust_color);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;

            puff->timer = scale_ticks(12);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    FastVecScale(&step, &moby->rot_row0, rocket_exhaust_ring_forward);
    size = 100000.0f;
    FastVecAdd(&pos, &pos, &step);
    spin = 16;
    life = scale_ticks(2);
    for (j = 0; j < 3; j++) {
        puff = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;

            puff->timer = life;
            puff->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
        spin = -spin;
        life = life << 1;
        size = size - 20000.0f;
    }
    size = 300000.0f;
    FastVecScale(&step, &moby->rot_row0, rocket_exhaust_smoke_forward);
    FastVecAdd(&pos, &middle, &step);
    grey = random_int_between(64, 128);
    turn = (grey << 8) | 0x7F000000;
    grey = grey | ((grey << 16) | turn);
    if (random_integer_below(3)) {
        Particle *smoke;

        spin = random_integer_below(4);
        turn = random_integer_below(2) == 0 ? spin : -spin;
        smoke = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, turn, oltanis_zero_vector, size, grey);
        if (smoke != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)smoke->data;

            smoke->timer = scale_ticks(60);
            if (random_integer_below(2)) {
                smoke->blend = PART_BLENDS;
            }
            glow->max_alpha = 64;
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_timer = scale_ticks(60);
        }
    }
}

/* What this file must know of the vars of a rocket (moby 922, RocketVars) */
typedef struct RocketTarget {
    u8 pad_00[4];
    s32 target; /* 0x04 number of the moby that it destroys */
} RocketTarget;

/* Deletes a rocket and what it is meant for, the statue. The fighter calls it when that was destroyed before. */
void delete_rocket_and_statue(Moby *moby) {
    RocketTarget *vars = (RocketTarget *)moby->pvars;
    Moby *target = &oltanis_mobys[vars->target];

    if (target != 0 && (s8)target->state >= 0) {
        DeleteMoby(target);
    }
    if ((s8)moby->state >= 0) {
        DeleteMoby(moby);
    }
}

/* ---- MineBot (moby 923) ---- */

typedef struct MineBotVars {
    u8 blocks[32]; /* 0x00 MobyBlocks */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    Knockback knockback; /* 0x70 */
    s32 seg; /* 0xD0 the piece of the path it is on */
    f32 along; /* 0xD4 and how far on that */
    s32 fly_path; /* 0xD8 row of oltanis_paths: the way in */
    s32 exit_path; /* 0xDC the way out */
    s32 wake_cuboid; /* 0xE0 */
    Vec3f velocity; /* 0xE4 of the spring that moves it */
    f32 turn_vel; /* 0xF0 */
    Moby *mine; /* 0xF4 the mine that it carries */
    f32 speed; /* 0xF8 metres per second; 0: the normal one */
    s32 mode; /* 0xFC enum MineBotMode */
} MineBotVars;
typedef char mine_bot_vars_size[(0x100 == sizeof(MineBotVars)) ? 1 : -1];

/* Both on Oltanis have MINEBOT_BRINGS_MINES. */
enum MineBotMode {
    MINEBOT_BRINGS_MINES = 0,
    MINEBOT_COMES_WITHOUT_MINE = 1, /* and then stands there */
    MINEBOT_STANDS = 2
};

enum MineBotState {
    MINEBOT_STARTS = 0,
    MINEBOT_LOOKS_AT_HERO = 1,
    MINEBOT_IS_HIDDEN = 2, /* until the hero is in its cuboid */
    MINEBOT_DROPS_MINE = 3, /* at the end of its way in */
    MINEBOT_COMES = 4,
    MINEBOT_GOES = 5,
    MINEBOT_IS_THROWN = 6 /* a hit killed it */
};

extern float minebot_path_speed SDATA(minebot_path_speed); /* 25 m/s */
extern float minebot_spring_stiffness SDATA(minebot_spring_stiffness); /* 0.01 */
extern float minebot_spring_damping SDATA(minebot_spring_damping); /* 0.2 */
extern char minebot_no_fly_path_msg[]; /* "MineBot (moby923) with no flyPath! UID: %d - REMOVED" */
extern char minebot_empty_fly_path_msg[];
extern char minebot_no_exit_path_msg[]; /* "... exitPath" */
extern char minebot_empty_exit_path_msg[];
extern char minebot_no_activation_cuboid_msg[]; /* "MineBot (moby923) with no activation cuboid." */

int move_minebot(struct Moby *moby);

/* Animations (Moby.seq). */
#define MINEBOT_ANIM_BUMPED 1 /* the hero ran into it */
#define MINEBOT_ANIM_CARRIES 2
#define MINEBOT_ANIM_DROPS 3

/* MineBot. It is hidden until the hero comes into its cuboid; then it flies in along its path with a mine, drops that
   at the end, flies away on the second path, and hides until the hero is in the cuboid again. Any hit kills it, for
   good. Kalebo III has a copy of it (test_dummies_and_conveyors.c, moby 1401). */
void minebot_update_l14(Moby *m) {
    MineBotVars *vars = (MineBotVars *)m->pvars;
    HitMessage *hit;

    if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq && m->seq == MINEBOT_ANIM_BUMPED) {
        MobyBlendAnimation(m, 4, 0, scale_ticks(5));
    }
    if ((Moby *)g_hero.coll_hit_moby == m && m->next_seq != MINEBOT_ANIM_BUMPED && m->seq != MINEBOT_ANIM_BUMPED) {
        MobyBlendAnimation(m, MINEBOT_ANIM_BUMPED, 0, scale_ticks(5));
    }
    hit = MobyGetHitMessage(m, HIT_FROM_MOBY | HIT_ELECTRIC, 0);
    if (hit && m->state != MINEBOT_IS_THROWN) {
        vars->knockback.gravity = 0.008f;
        vars->knockback.drag = 0.0005f;
        vars->knockback.speed = g_frame_time * 24.0f;
        vars->knockback.rise_speed = g_frame_time * 12.0f;
        vars->knockback.flags = 1;
        vars->knockback.unk_3D = 0;
        InitKnockback(m, &vars->knockback,
                      fast_atan2(m->pos.x - g_hero.motion.pos.f[0], m->pos.y - g_hero.motion.pos.f[1]), 1, 1, 0);
        vars->fade.color[0] = 120;
        SetDeathBits(m, 0, -1);
        m->state = MINEBOT_IS_THROWN;
    }
    m->hit_slot = MOBY_NO_HIT;
    switch (m->state) {
        case MINEBOT_STARTS:
            if (vars->mode == MINEBOT_STANDS) {
                m->state = MINEBOT_LOOKS_AT_HERO;
                vars->turn_vel = 0.0f;
                MobySetAnimation(m, 4, 0);
            } else {
                if (vars->fly_path == -1) {
                    STUB_printf(minebot_no_fly_path_msg, (short)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                if (oltanis_paths[vars->fly_path]->count == 0) {
                    STUB_printf(minebot_empty_fly_path_msg, (short)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                if (vars->mode != MINEBOT_COMES_WITHOUT_MINE) {
                    if (vars->exit_path == -1) {
                        STUB_printf(minebot_no_exit_path_msg, (short)m->save_id);
                        DeleteMoby(m);
                        return;
                    }
                    if (oltanis_paths[vars->exit_path]->count == 0) {
                        STUB_printf(minebot_empty_exit_path_msg, (short)m->save_id);
                        DeleteMoby(m);
                        return;
                    }
                }
                if (vars->wake_cuboid == -1) {
                    STUB_printf(minebot_no_activation_cuboid_msg, (short)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                minebot_start_path(m);
                m->state = MINEBOT_IS_HIDDEN;
                m->update_dist = 128;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                m->collision = 0;
            }
            vars->mine = 0;
            break;
        case MINEBOT_LOOKS_AT_HERO: {
            MobySpringTurn(m, fast_atan2(g_hero.motion.pos.f[0] - m->pos.x, g_hero.motion.pos.f[1] - m->pos.y),
                           &vars->turn_vel, 0.005f, 0.2f, 0.0f);
            spawn_minebot_jet(m);
            break;
        }
        case MINEBOT_IS_HIDDEN:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->wake_cuboid)) {
                if (vars->mode == MINEBOT_COMES_WITHOUT_MINE) {
                    MobySetAnimation(m, 0, 0);
                } else {
                    vars->mine = spawn_minebot_mine(m, &m->pos);
                    minebot_carry_mine(m);
                    MobySetAnimation(m, MINEBOT_ANIM_CARRIES, 0);
                }
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                m->collision = m->pclass->collision;
                m->state = MINEBOT_COMES;
            }
            break;
        case MINEBOT_COMES:
            if (vars->mode == MINEBOT_BRINGS_MINES) {
                minebot_carry_mine(m);
            }
            if (move_minebot(m)) {
                m->state = MINEBOT_DROPS_MINE;
                MobyBlendAnimation(m, MINEBOT_ANIM_DROPS, 0, 5);
            }
            spawn_minebot_jet(m);
            break;
        case MINEBOT_DROPS_MINE: {
            MineBotVars *vars = (MineBotVars *)m->pvars; /* KEPT: once more; without it the code is 4 bytes shorter */
            LevelPath *path = oltanis_paths[vars->fly_path];
            float goal[4];
            float zero;

            if (vars->mode == MINEBOT_BRINGS_MINES) {
                minebot_carry_mine(m);
            }
            qcopy(goal, &path->points[path->count - 1]);
            zero = 0.0f;
            Spring(&m->pos.x, goal[0], &vars->velocity.x, minebot_spring_stiffness, minebot_spring_damping, zero);
            Spring(&m->pos.y, goal[1], &vars->velocity.y, minebot_spring_stiffness, minebot_spring_damping, zero);
            Spring(&m->pos.z, goal[2], &vars->velocity.z, minebot_spring_stiffness, minebot_spring_damping, zero);
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                if (vars->mode == MINEBOT_COMES_WITHOUT_MINE) {
                    m->state = MINEBOT_LOOKS_AT_HERO;
                    vars->turn_vel = zero;
                    MobySetAnimation(m, 4, 0);
                } else {
                    if (vars->mine) {
                        let_minebot_mine_go(vars->mine); /* it floats on its own now */
                        vars->mine = 0;
                    }
                    m->state = MINEBOT_GOES;
                    MobyBlendAnimation(m, 0, 0, 20);
                    vars->along = zero;
                    vars->seg = 0;
                }
            }
            spawn_minebot_jet(m);
            break;
        }
        case MINEBOT_GOES:
            if (move_minebot(m)) {
                LevelPath *path;

                m->state = MINEBOT_IS_HIDDEN;
                m->collision = 0;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                vars->along = 0.0f;
                vars->seg = 0;
                vars->turn_vel = vars->velocity.x = vars->velocity.y = vars->velocity.z = vars->along;
                path = oltanis_paths[vars->fly_path];
                qcopy(&m->pos, &path->points[0]);
                m->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
            } else {
                spawn_minebot_jet(m);
            }
            break;
        case MINEBOT_IS_THROWN:
            if (step_moby_motion(m, &vars->knockback) & (KNOCK_HIT_GROUND | KNOCK_TOUCHES)) {
                spawn_small_explosion(m, &m->pos, -1, 1.0f, 13.0f);
                DeleteMoby(m);
                return;
            }
            if (m->pos.z < 5.0f) {
                DeleteMoby(m);
                return;
            }
            break;
    }
    StepColorFade(m, &vars->fade);
}

/* Moves a MineBot along its path, in or out, and turns it to where it goes; returns whether it is at the end. */
int move_minebot(struct Moby *moby) {
    float goal[4];
    float to_goal[4];
    MineBotVars *vars = (MineBotVars *)moby->pvars;
    float step = minebot_path_speed * g_frame_time;
    int at_end;
    LevelPath *path;

    if (g_current_level_index == LEVEL_KALEBO3) { /* its own copy there does this job */
        step = g_frame_time * 20.0f;
    }
    if (vars->speed != 0.0f) {
        step = vars->speed * g_frame_time;
    }
    if (moby->state == MINEBOT_GOES) {
        path = oltanis_paths[vars->exit_path];
    } else {
        path = oltanis_paths[vars->fly_path];
    }
    at_end = sample_path(path, goal, &vars->seg, &vars->along, 0, step);
    Spring(&moby->pos.x, goal[0], &vars->velocity.x, minebot_spring_stiffness, minebot_spring_damping, 0.0f);
    Spring(&moby->pos.y, goal[1], &vars->velocity.y, minebot_spring_stiffness, minebot_spring_damping, 0.0f);
    Spring(&moby->pos.z, goal[2], &vars->velocity.z, minebot_spring_stiffness, minebot_spring_damping, 0.0f);
    FastVecSub(to_goal, goal, &moby->pos);
    /* BUG (assumed): it does not turn when it goes straight along x or y */
    if (absolute_float(to_goal[0]) > 0.01f) {
        if (absolute_float(to_goal[1]) > 0.01f) {
            MobySpringTurn(moby, fast_atan2(to_goal[0], to_goal[1]), &vars->turn_vel, minebot_spring_stiffness,
                           minebot_spring_damping, 0.0f);
        }
    }
    return at_end;
}

/* ---- Sam (moby 924) ---- */

typedef struct SamVars {
    DialogState dialog; /* 0x00 */
    s32 near_cuboid; /* 0x40 where he starts to talk; to come here is a mission */
    s32 checkpoint_cuboid; /* 0x44 where the hero then comes back after death */
    s32 after_cuboid; /* 0x48 where the hero stands after the scene */
    u8 pad_4C[4];
    JointTurn head; /* 0x50 */
    JointTurn waist; /* 0xD0 */
    Vec4A look_place; /* 0x150 what he looks at while the hero stands still */
    s32 moving_timer; /* 0x160 while it runs, he looks at the hero */
    s32 look_timer; /* 0x164 until he looks somewhere else */
} SamVars;

enum SamState {
    SAM_STARTS = 0,
    SAM_WAITS = 1,
    SAM_TALKS = 2,
    SAM_GOES = 3 /* nothing here sets it */
};

#define SAM_GAVE_INFOBOT 4 /* DialogState.last_step after the talk */

typedef struct Level14Flags {
    u8 pad0[1108];
    u8 collected[1]; /* of each Moby.save_id: gone in this visit */
} Level14Flags;

extern Level14Flags oltanis_checkpoint_level_state;
/* The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_US)
extern char oltanis_sam_dialogue_name[] __asm__("D_U_L14_00161FE8");
#elif defined(VERSION_PAL_V1)
extern char oltanis_sam_dialogue_name[] __asm__("D_E1_L14_00161FA8");
#else
extern char oltanis_sam_dialogue_name[];
#endif
extern CutsceneState oltanis_cutscene_state;
extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char gemlik_available[] NOT_SDA; /* level_available from Gemlik on; [2] is Quartu */
extern unsigned char help_stats_base[] NOT_SDA;
extern unsigned char hero_globals_base[] NOT_SDA;

#define MISSION_STATE(mission) saved_mission_state[(mission) + (g_current_level_index << 4)]
#define KILLED_BITS(save_id) \
    (*(int *)((char *)level_moby_killed + (((short)(save_id) >> 5) * 4 + (g_current_level_index << 8))))

/* Sam. When the hero comes near, a mission is done, the checkpoint is here, and the talk starts by itself. After it the
   hero can fly to Quartu, the game is saved and he is gone for good. He is not there when that planet is known
   already. He looks around like Qwark does (qwark_oltanis_update, wind_lightning_and_taxi.c). */
void sam_update(Moby *m) {
    SamVars *vars = (SamVars *)m->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    switch (m->state) {
        case SAM_STARTS: {
            unsigned short save_id;
            if (gemlik_available[2] != 0 ||
                oltanis_checkpoint_level_state.collected[(short)(save_id = m->save_id)] != 0 ||
                (KILLED_BITS(save_id) >> (save_id & 0x1F)) & 1 || vars->checkpoint_cuboid == -1 ||
                vars->after_cuboid == -1) {
                DeleteMoby(m);
                return;
            }
            vars->dialog.name = oltanis_sam_dialogue_name;
            DialogRequest_Init(m, &vars->dialog);
            m->state = SAM_WAITS;
            vars->dialog.starts_itself = 1;
            break;
        }
        case SAM_WAITS:
            if (vars->dialog.starts_itself == 1 && is_point_in_cuboid(&g_hero.motion.pos, vars->near_cuboid) != 0) {
                if (MISSION_STATE(m->mission) != MISSION_DONE) {
                    LevelCuboid *place;
                    mission_set_done((unsigned char)m->mission);
                    place = &l14_cuboids[vars->checkpoint_cuboid];
                    set_checkpoint(&place->pos, &place->rot);
                }
                vars->dialog.range = 255.0f; /* the first talk starts as soon as the hero is in near_cuboid */
            } else {
                vars->dialog.range = 3.0f;
            }
            if (Npc_TryStartDialog(m, &vars->dialog) != 0) {
                CutsceneState *scene = &oltanis_cutscene_state;
                LevelCuboid *place = &l14_cuboids[vars->after_cuboid];
                scene->moves_hero = 1;
                qcopy(&scene->hero_pos, &place->pos);
                clear_vector(&scene->hero_rot);
                scene->hero_rot.f[2] = place->rot.f[2];
                m->state = SAM_TALKS;
            }
            break;
        case SAM_TALKS:
            if (oltanis_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            m->state = SAM_WAITS;
            if (vars->dialog.last_step != SAM_GAVE_INFOBOT) {
                break;
            }
            unlock_planet(LEVEL_QUARTU);
            queue_planet_unlock_message(LEVEL_QUARTU);
            KILLED_BITS(m->save_id) |= 1 << (m->save_id & 0x1F);
            oltanis_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
            memcard_Save(0, -1);
            /* fall through */
        case SAM_GOES:
            DeleteMoby(m);
            return;
    }
    {
        float target[4];
        float rate = 0.02f;
        float max_rate = 0.3f;
        int looks = 0;
        if (m->next_seq == 0) {
            char *hero_place = &g_hero.motion.pos;
            Hero *hero;
            looks = 1;
            if (vec_distance_xy(&m->pos, hero_place) < 8.0f &&
                FastDiffRots(m->rot.z,
                             fast_atan2((hero = (Hero *)(hero_place - 128))->motion.body_center.f[0] - m->pos.x,
                                        hero->motion.body_center.f[1] - m->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(&g_hero.motion.displacement)) {
                    vars->moving_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->moving_timer);
                }
            } else if (vars->moving_timer != 0) {
                vars->moving_timer = 0;
                qcopy(&vars->look_place, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->look_timer) != 0) {
                float yaw;
                float pitch;
                float ticks = random_float_between(180.0f, 300.0f);
                vars->look_timer = truncate_float_to_s32(scale_frames(ticks));
                yaw = FastAddRots(m->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(&vars->look_place, 6.0f, yaw, pitch);
                FastVecAdd(&vars->look_place, &vars->look_place, &m->pos);
            }
            if (vars->moving_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                max_rate = 0.3f;
            } else {
                qcopy(target, &vars->look_place);
            }
        }
        if (looks != 0) {
            float eye[4];
            float to_target[4];
            float yaw;
            float pitch;
            qcopy(eye, &m->pos);
            eye[2] = eye[2] + 1.0f;
            FastVecSub(to_target, target, eye);
            yaw = FastSubRots(fast_atan2(to_target[0], to_target[1]), m->rot.z);
            pitch = -fast_atan2(vector_length_xy(to_target), to_target[2]);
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
            vars->head.yaw = yaw * 0.6f;
            vars->waist.yaw = yaw * 0.4f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
            vars->head.scale = 2.75f;
        }
        update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, max_rate * g_frame_scale_sq);
        update_joint_turn(m, &vars->waist, 1, rate * g_frame_scale_sq, max_rate * g_frame_scale_sq);
    }
}

/* ---- Bomb of a hovertank (moby 1193) ---- */

typedef struct TankBombVars {
    u8 pad_00[16];
    Vec4f velocity; /* 0x10 per frame; w: gravity while it bounces, then its speed while it rolls */
    s32 fuse; /* 0x20 frames until it explodes */
    Moby *owner; /* 0x24 the hovertank */
    s16 trail_timer; /* 0x28 the trail gets smaller until this is 0 */
    s16 bounces; /* 0x2A */
    f32 inv_fuse; /* 0x2C 1 / fuse when it started to roll */
} TankBombVars;

enum TankBombState { BOMB_FALLS = 0, BOMB_RISES = 1, BOMB_ROLLS = 2, BOMB_EXPLODES = 3 };

#define BOMB_BOUNCES 4 /* then it rolls */

typedef struct Rgb {
    float r, g, b;
} Rgb;

extern CollisionHit oltanis_coll_hit;
extern Moby *oltanis_coll_hit_moby __attribute__((section(".data"))); /* oltanis_coll_hit.moby */
extern int tank_bomb_trail_ticks SDATA(tank_bomb_trail_ticks); /* 12 */
extern float tank_bomb_contact_radius SDATA(tank_bomb_contact_radius); /* 0.208 */
extern float tank_bomb_min_speed SDATA(tank_bomb_min_speed); /* 0.2 m/s */
extern float tank_bomb_roll_slowdown SDATA(tank_bomb_roll_slowdown); /* 0.96 in each frame */
extern float tank_bomb_bounce_damping SDATA(tank_bomb_bounce_damping); /* 1/3 */
extern float tank_bomb_first_bounce_speed SDATA(tank_bomb_first_bounce_speed); /* 6 m/s */
extern Rgb tank_bomb_roll_start_rgb;
extern float frame_scale MACRO_ADDR;

/* The bomb that a hovertank throws. It bounces three times, each time slower; when it touches the ground for the fourth
   time it rolls and glows red until its time is over. It explodes then, or as soon as it touches a moby that is not its
   hovertank. */
void tank_bomb_update(Moby *m) {
    TankBombVars *vars = (TankBombVars *)m->pvars;
    union {
        Vec4 place;
        Rgb color;
    } next;
    Vec4 offset;
    Vec4 from;
    float speed;
    float slowest;
    float fastest;

    if (((coll_sphere(&m->pos, 0.65f, 0, m) != 0) && (oltanis_coll_hit_moby != 0)) &&
        (oltanis_coll_hit_moby != vars->owner)) {
        m->state = BOMB_EXPLODES;
    }
    if (fast_dec_timer(&vars->fuse) != 0) {
        m->state = BOMB_EXPLODES;
    }
    switch (m->state) {
        case BOMB_FALLS:

        case BOMB_RISES: {
            FastVecAdd(&next.place, &m->pos, &vars->velocity);
            vars->velocity.z -= vars->velocity.w;
            if ((m->state == BOMB_RISES) && (vars->velocity.z < 0.0f)) {
                m->state = BOMB_FALLS;
            }
            FastDecTimer(&vars->trail_timer);
            if (vars->trail_timer != 0) {
                int i;
                for (i = 0; i < 3; i++) {
                    float one = 1.0f;
                    float third = 0.3333f;
                    int spin;
                    Particle *puff;
                    from.q = ((Vec4 *)&m->pos)->q;
                    interpolate_vector(&offset, &from, &next.place, ((float)i) * third);
                    spin = random_integer_below(6);
                    if (random_integer_below(2) != 0) {
                        spin = -spin;
                    }
                    puff = spawn_drifting_glow_particle(
                        &offset, 0.025f, one, one, spin, oltanis_zero_vector,
                        ((((float)vars->trail_timer) / IntToFloat(scale_ticks(tank_bomb_trail_ticks))) * 45000.0f) +
                            5000.0f,
                        0x80808080);
                    if (puff != 0) {
                        DriftingGlowData *glow = (DriftingGlowData *)puff->data;
                        s16 life = scale_ticks(120);
                        puff->timer = life;
                        glow->state = GLOW_FADES_OUT_FROM_MAX;
                        glow->max_alpha = 127;
                        glow->max_timer = puff->timer;
                    }
                }
            }
            if ((coll_line(&m->pos, &next.place, 0, m, 0) != 0) &&
                ((oltanis_coll_hit.moby == 0) || (oltanis_coll_hit.moby != vars->owner))) {
                qcopy(&m->pos, &oltanis_coll_hit.point);
            } else {
                qcopy(&m->pos, &next.place);
            }
            if (((coll_sphere(&m->pos, tank_bomb_contact_radius, 0, m) != 0) &&
                 ((m->state == BOMB_FALLS) || ((m->pos.z - oltanis_coll_hit.point.f[2]) < 0.0f))) &&
                ((oltanis_coll_hit.moby == 0) || (oltanis_coll_hit.moby != vars->owner))) {
                vec_scale_to_length(&offset, &oltanis_coll_hit.normal, tank_bomb_contact_radius);
                FastVecAdd(&m->pos, &oltanis_coll_hit.point, &offset);
                reflect_vector(&vars->velocity, &vars->velocity, &oltanis_coll_hit.normal);
                Moby_PlaySound(1, 0, m);
                if (m->state == BOMB_FALLS) {
                    m->state = BOMB_RISES;
                    if ((++vars->bounces) == 1) {
                        vec_set_length_xy(&vars->velocity, &vars->velocity,
                                          tank_bomb_first_bounce_speed * g_frame_time);
                        vars->velocity.z = vars->velocity.z * tank_bomb_bounce_damping;
                    } else {
                        FastVecScale(&from, &vars->velocity, tank_bomb_bounce_damping);
                        if (vector_length_xy(&from) < (tank_bomb_min_speed * g_frame_time)) {
                            vec_set_length_xy(&vars->velocity, &vars->velocity, tank_bomb_min_speed * g_frame_time);
                            vars->velocity.z *= tank_bomb_bounce_damping;
                        } else {
                            qcopy(&vars->velocity, &from);
                        }
                    }
                }
                if (vars->bounces >= BOMB_BOUNCES) {
                    float min;
                    float length;
                    float damping;
                    m->state = BOMB_ROLLS;
                    vars->velocity.z = 0.0f;
                    length = vector_length_xy(&vars->velocity);
                    damping = tank_bomb_bounce_damping;
                    min = tank_bomb_min_speed;
                    vars->velocity.w = length;
                    min *= g_frame_time;
                    vars->velocity.w *= damping;
                    if (vars->velocity.w < min) {
                        vars->velocity.w = min;
                    }
                    vec_scale_to_length(&vars->velocity, &vars->velocity, vars->velocity.w);
                    vars->inv_fuse = 1.0f / IntToFloat(vars->fuse);
                }
            }
            break;
        }

        case BOMB_ROLLS: {
            float part;
            int red;
            int green;
            int blue;
            float slowdown;
            float min;
            next.color = tank_bomb_roll_start_rgb;
            part = ((float)vars->fuse) * vars->inv_fuse;
            red = truncate_float_to_s32(((next.color.r - 255.0f) * part) + 255.0f);
            green = truncate_float_to_s32(((next.color.g - 0.0f) * part) + 0.0f);
            blue = truncate_float_to_s32(((next.color.b - 0.0f) * part) + 0.0f);
            slowdown = ((tank_bomb_roll_slowdown - 1.0f) * frame_scale) + 1.0f;
            min = tank_bomb_min_speed * g_frame_time;
            m->glow_color = 0xFF000000;
            m->glow_color = (((blue << 16) | m->glow_color) | (green << 8)) | red;
            vars->velocity.w *= slowdown;
            if (vars->velocity.w < min) {
                vars->velocity.w = min;
            }
            vec_scale_to_length(&vars->velocity, &vars->velocity, vars->velocity.w);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            break;
        }

        case BOMB_EXPLODES:
            spawn_explosion(m, &vars->velocity, &m->pos, 2.0f, 1.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 0, 15.0f, 1, 1,
                            -1, 0);
            DeleteMoby(m);
            return;
    }

    if (m->state < BOMB_ROLLS) {
        speed = vector_length_xy(&vars->velocity);
    } else if (m->state == BOMB_ROLLS) {
        speed = vars->velocity.w;
    } else {
        return;
    }
    /* It turns by 1 to 8 degrees in a frame: the faster it goes, the more. */
    slowest = g_frame_time * 0.2f;
    fastest = g_frame_time * 6.0f;
    if (speed < slowest) {
        speed = slowest;
    }
    if (fastest < speed) {
        speed = fastest;
    }
    speed -= slowest;
    m->rot.y = FastAddRots((((speed / (fastest - slowest)) * 7.0f) + 1.0f) * DEG_TO_RAD, m->rot.y);
}

extern float tank_bomb_start_scale SDATA(tank_bomb_start_scale); /* 1.3 */

/* Makes a bomb. `gravity` is what its upward speed loses in a frame. */
Moby *create_tank_bomb(int owner, float *pos, float *velocity, int fuse, float gravity) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_TANK_BOMB);
    float yaw, scale;
    unsigned short trail;
    if (moby != 0) {
        TankBombVars *vars = (TankBombVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = BOMB_FALLS;
        vars->owner = owner;
        qcopy(&moby->pos, pos);
        qcopy(&vars->velocity, velocity);
        trail = tank_bomb_trail_ticks;
        vars->velocity.w = gravity;
        vars->fuse = fuse;
        vars->trail_timer = trail;
        vars->bounces = 0;
        moby->rot.x = 0.0f;
        moby->rot.y = 0.0f;
        yaw = fast_atan2(velocity[0], velocity[1]);
        scale = moby->scale * tank_bomb_start_scale;
        moby->rot.z = yaw;
        moby->scale = scale;
        moby_build_matrix(moby);
    }
    return moby;
}

/* ---- The textured grid far below the city (moby 1260) ---- */

/* The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_US)
extern char oltanis_textured_grid[] __asm__("D_U_L14_001E9C60");
#elif defined(VERSION_PAL_V1)
extern char oltanis_textured_grid[] __asm__("D_E1_L14_001E9BE0");
#elif defined(VERSION_JP)
extern char oltanis_textured_grid[] __asm__("D_J_L14_001EA3A0");
#else
extern char oltanis_textured_grid[];
#endif

/* Draws the grid in each frame, half transparent. */
void textured_grid_update_l14(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            setup_textured_grid(oltanis_textured_grid, 0.6666667f, 64);
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            break;
        case MOBY_RUNS:
            AddDrawCallback(draw_grid_of_level, moby);
            break;
    }
}

/* ---- Swingshot targets that come up (moby 1352) ---- */

typedef struct TargetLiftVars {
    s32 group; /* 0x00 the mobys that come up: 18 Swingshot targets */
    s32 timer; /* 0x04 */
    f32 inv_time; /* 0x08 */
    s32 button; /* 0x0C number of the button (moby 1416) that starts it */
    s32 camera; /* 0x10 camera row that shows it */
} TargetLiftVars;

enum TargetLiftState { TARGETS_START = 0, TARGETS_ARE_DOWN = 1, TARGETS_COME_UP = 2, TARGETS_ARE_UP = 3 };

extern unsigned short *oltanis_moby_groups[]; /* a list of moby numbers each; the last one has 0x8000 */
extern float swing_target_heights[];

extern void lower_swing_targets(Moby *moby);
extern void raise_swing_targets(struct Moby *);

/* Keeps the Swingshot targets 20 metres too low and hidden until the hero presses the button, then shows them with a
   camera while they come up in two seconds. That is kept in the saved game.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_00305408. */
void swing_targets_lift_update(Moby *moby) {
    TargetLiftVars *vars = (TargetLiftVars *)moby->pvars;
    short id;

    switch (moby->state) {
        case TARGETS_START:
            if (vars->button < 0 || vars->group < 0 || vars->camera < 0) {
                DeleteMoby(moby);
                return;
            }
            id = (short)moby->save_id;
            if (oltanis_checkpoint_level_state.collected[id] != 0) {
                moby->state = TARGETS_ARE_UP;
                return;
            }
            if (level_moby_killed[g_current_level_index][id >> 5] >> (moby->save_id & 0x1F) & 1) {
                moby->state = TARGETS_ARE_UP;
                return;
            }
            moby->state = TARGETS_ARE_DOWN;
            lower_swing_targets(moby);
            break;
        case TARGETS_ARE_DOWN:
            if (oltanis_mobys[vars->button].state != FLOOR_BUTTON_IS_PRESSED) {
                return;
            }
            level_moby_killed[g_current_level_index][(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
            oltanis_moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
            moby->state = TARGETS_COME_UP;
            vars->timer = scale_ticks(120);
            vars->inv_time = 1.0f / IntToFloat(vars->timer);
            start_path_camera(vars->camera);
            break;
        case TARGETS_COME_UP:
            fast_dec_timer(&vars->timer);
            raise_swing_targets(moby);
            if (vars->timer == 0) {
                moby->state = TARGETS_ARE_UP;
            }
            break;
    }
}

/* Keeps the height of each moby of the group, then puts it 20 metres lower and hides it. */
void lower_swing_targets(Moby *moby) {
    unsigned short *member = oltanis_moby_groups[((TargetLiftVars *)moby->pvars)->group];
    float *height;
    if (member != 0) {
        Moby *mobys = oltanis_mobys;
        height = swing_target_heights;
        do {
            Moby *target = &mobys[*member & 0x7FFF];
            *height++ = target->pos.z;
            target->pos.z -= 20.0f;
            target->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        } while (*(short *)member++ >= 0);
    }
}

/* One frame of their way up, slower towards the end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_00305680. */
void raise_swing_targets(Moby *moby) {
    TargetLiftVars *vars = (TargetLiftVars *)moby->pvars;
    short *member = (short *)oltanis_moby_groups[vars->group];
    float up;
    float *height;
    Moby *mobys;
    float left;
    if (member == 0) {
        return;
    }
    left = IntToFloat(vars->timer) * vars->inv_time;
    up = cubic_hermite_scalar(-1.0f, 0.0f, 1.0f, 0.0f, 1.0f - left);
    mobys = oltanis_mobys;
    height = swing_target_heights;
    do {
        Moby *target = &mobys[*(unsigned short *)member & 0x7FFF];
        float top = *height++;
        float bottom = top - 20.0f;
        target->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        target->pos.z = bottom + (top - bottom) * up;
    } while (*member++ >= 0);
}

/* ---- The Morph-o-Ray that lies there (moby 1354) ---- */

typedef struct MorphPickupVars {
    Vec4f pos; /* 0x00 the middle of the circle it moves on */
    u8 pad_10[8];
    s32 had_it; /* 0x18 the hero has one from an earlier game */
    u8 pad_1C[4];
    f32 spin[4]; /* 0x20 of the four lights behind it; a turn is 255 */
    f32 spin_speed[4]; /* 0x30 per frame */
    s32 timer[4]; /* 0x40 frames left of the way its colour goes */
    f32 size[4]; /* 0x50 */
} MorphPickupVars;

enum MorphPickupState {
    MORPH_PICKUP_STARTS = 0,
    MORPH_PICKUP_TURNS = 1,
    MORPH_PICKUP_IN_SCENE = 2, /* the scene that plays when the hero has it */
    MORPH_PICKUP_SHRINKS = 3 /* nothing here sets it */
};

#define MORPH_PICKUP_SCENE 6

extern u8 gHaveMorphORay NOT_SDA;
extern s32 oltanis_frame_count MACRO_ADDR;
extern f32 oltanis_coll_hit_point_z[]; /* oltanis_coll_hit.point.f[2] */
extern f32 morph_pickup_height SDATA(morph_pickup_height); /* 0.8 m above the ground */
extern f32 morph_pickup_turn_speed SDATA(morph_pickup_turn_speed); /* 1.5 degrees in a frame */
extern f32 morph_pickup_circle_radius SDATA(morph_pickup_circle_radius); /* 0.4 m */

void draw_morph_pickup_lights(Moby *moby);
void init_morph_pickup_lights(Moby *moby);

/* The Morph-o-Ray at the end of the grind rails. It stands on end and moves around in a small circle. Every tenth frame
   it looks whether the hero is within a metre: then they get it, scene 6 plays, the mission is done, the game is saved
   and a help text tells how to use it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_00305758. */
void morphoray_pickup_update(struct Moby *moby) {
    MorphPickupVars *vars = (MorphPickupVars *)moby->pvars;
    f32 offset[4];
    u8 state = moby->state;

    switch (state) {
        case MORPH_PICKUP_STARTS:
            if (saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            init_morph_pickup_lights(moby);
            probe_ground_height(&moby->pos, 0, 0.5f);
            moby->rot.x = 0.0f;
            moby->rot.y = -DEG(90);
            moby->pos.z = oltanis_coll_hit_point_z[0] + morph_pickup_height;
            qcopy(&vars->pos, &moby->pos);
            moby->state = MORPH_PICKUP_TURNS;
            break;
        case MORPH_PICKUP_TURNS:
            moby->rot.z = FastAddRots(moby->rot.z, morph_pickup_turn_speed);
            qcopy(&moby->pos, &vars->pos);
            FastVecScale(offset, &moby->rot_row1, morph_pickup_circle_radius);
            FastVecAdd(&moby->pos, &moby->pos, offset);
            draw_morph_pickup_lights(moby);
            if (oltanis_frame_count % 10 != 0) {
                return;
            }
            if (!(vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < 1.0f)) {
                return;
            }
            if (!(absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < 2.0f)) {
                return;
            }
            if (gHaveMorphORay != 0) {
                vars->had_it = state; /* 1 */
            } else {
                vars->had_it = 0;
            }
            grant_inventory_item(ITEM_MORPH_O_RAY, 1);
            start_scene(MORPH_PICKUP_SCENE);
            moby->state = MORPH_PICKUP_IN_SCENE;
            break;
        case MORPH_PICKUP_IN_SCENE:
            if (oltanis_game_mode != state) { /* KEPT: state is 2, GAME_MODE_CUTSCENE, too */
                if (saved_mission_state[moby->mission + g_current_level_index * 16] != MISSION_DONE) {
                    mission_set_done(moby->mission);
                    memcard_Save(0, -1);
                }
                if (vars->had_it != 0) {
                    queue_dialogue_message(TEXT_GOT_MORPH_O_RAY_AGAIN, -1);
                } else {
                    queue_dialogue_message(TEXT_FOUND_MORPH_O_RAY, -1);
                }
                help_request(HELP_GOT_MORPH_O_RAY, HELP_RECORD_GOT_MORPH_O_RAY);
                DeleteMoby(moby);
                return;
            }
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            break;
        case MORPH_PICKUP_SHRINKS:
            ApproachValue(&moby->scale, 0.0f, moby->pclass->scale * 0.02f);
            if (moby->scale == 0.0f) {
                DeleteMoby(moby);
            }
            break;
    }
}

/* Sets up its four lights: a random angle each, and fixed speeds and sizes. */
void init_morph_pickup_lights(Moby *moby) {
    MorphPickupVars *vars = (MorphPickupVars *)moby->pvars;
    int i;
    for (i = 0; i < 4; i++) {
        vars->spin[i] = (float)random_integer_below(255);
    }
    vars->spin_speed[0] = -1.0f;
    vars->spin_speed[1] = -2.25f;
    vars->spin_speed[2] = 1.25f;
    vars->spin_speed[3] = 2.5f;
    for (i = 0; i < 4; i++) {
        vars->timer[i] = scale_ticks(63 + i * 64);
    }
    vars->size[0] = 2.0f;
    vars->size[1] = 2.5f;
    vars->size[3] = 2.0f;
    vars->size[2] = 2.5f;
}

extern unsigned char *spawn_timed_sprite_particle(float size, void *pos, int color, unsigned char spin, int texture,
                                                  int flag, int frames, int mode);

/* Draws its four lights, 0.3 to 0.6 m behind it as seen from the camera. Each gets brighter and darker over 255 ticks.
   */
void draw_morph_pickup_lights(Moby *moby) {
    float v[8]; /* the place of the light, and the step to the next one */
    MorphPickupVars *vars = (MorphPickupVars *)moby->pvars;
    float *spin;
    int *timer;
    int i, j, color, turn;
    float angle, part;
    j = 0;
    vars->pos.z += 0.1f;
    FastVecSub(v, oltanis_camera_pos, &vars->pos);
    timer = vars->timer;
    spin = vars->spin;
    vec_scale_to_length(v, v, -0.3f);
    vec_scale_to_length(&v[4], v, 0.1f);
    FastVecAdd(v, v, &vars->pos);
    vars->pos.z -= 0.1f;
    for (i = 3; i >= 0; i--) {
        angle = *spin + vars->spin_speed[j];
        *spin = angle;
        if (angle >= 255.0f) {
            *spin = angle - 255.0f;
        } else if (angle <= 0.0f) {
            *spin = angle + 255.0f;
        }
        if (fast_dec_timer(timer)) {
            vars->timer[j] = scale_ticks(255);
        }
        timer++;
        part = IntToFloat(scale_ticks(255) - vars->timer[j]);
        part = part / (float)scale_ticks(255);
        color = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - part));
        turn = truncate_float_to_s32(*spin++);
        spawn_timed_sprite_particle(vars->size[j], v, color, turn, 53, 1, 2, 0);
        j++;
        FastVecAdd(v, v, &v[4]);
    }
}

/* ---- The column that unfolds (mobys 1395 to 1397) ---- */

#define COLUMN_PIECES 6

/* A struct, as the code goes through the six by one address */
typedef struct ColumnPieces {
    Moby *moby[COLUMN_PIECES];
} ColumnPieces;

typedef struct ColumnVars {
    Moby *pivot; /* 0x00 moby 1396, an axis at the foot */
    ColumnPieces pieces; /* 0x04 mobys 1397 */
    s32 button; /* 0x1C number of the button (moby 1416) that starts it */
    s16 timer; /* 0x20 */
    s16 piece; /* 0x22 the one that unfolds now */
    f32 inv_time; /* 0x24 */
    s32 piece_number[COLUMN_PIECES]; /* 0x28 of each piece in oltanis_mobys */
    s32 voice; /* 0x40 -1 none */
} ColumnVars;

enum ColumnState {
    COLUMN_STARTS = 0,
    COLUMN_STANDS = 1,
    COLUMN_UNFOLDS = 2, /* one piece after the other, from the top */
    COLUMN_TIPS = 3, /* all of it turns over its foot */
    COLUMN_IS_DOWN = 4
};

enum ColumnPieceState {
    COLUMN_PIECE_STARTS = 0,
    COLUMN_PIECE_WAITS = 1,
    COLUMN_PIECE_IS_DOWN = 2,
    COLUMN_PIECE_HAS_LEDGE = 3 /* the hero can hang from it */
};

typedef struct ColumnPieceVars {
    u8 blocks[32]; /* 0x00 MobyBlocks */
    MobyTargetInfo info; /* 0x20 */
} ColumnPieceVars;

extern float column_foot_offset SDATA(column_foot_offset); /* 0.48 m to the front */
extern float column_piece_height SDATA(column_piece_height); /* 1.05 m */
extern float column_first_piece_height SDATA(column_first_piece_height); /* 0 */
extern float column_tips_by SDATA(column_tips_by); /* 182 degrees */
extern int column_piece_ticks SDATA(column_piece_ticks); /* 15 */
extern int column_tip_ticks SDATA(column_tip_ticks); /* 120 */

Moby *create_unfolding_column_pivot(Moby *owner);

#define VOICE_ROW_SIZE 112 /* of voice_pool, structs/voice.h */
/* Stops a voice if it still plays a sound of this moby. */
#define STOP_VOICE_OF(voice_owner, voice)                                                            \
    if ((voice) != -1) {                                                                             \
        VoicePoolRow *row = (VoicePoolRow *)((u8 *)VIA_BASE(voice_pool) + (voice) * VOICE_ROW_SIZE); \
        if (row->owner == (voice_owner) && row->state != VOICE_FREE) {                               \
            Sound_StopSlot(voice);                                                                   \
        }                                                                                            \
    }

/* A column of six pieces. When the hero presses the button, the pieces turn by 90 degrees, one after the other from
   the top; then the whole thing tips over its foot by half a turn, so that it hangs down and the hero can hold on to
   the edges of the pieces. */
void unfolding_column_update(Moby *moby) {
    ColumnVars *vars = (ColumnVars *)moby->pvars;
    float offset[4];

    switch (moby->state) {
        case COLUMN_STARTS: {
            int i;
            if (vars->pivot == 0) {
                vars->pivot = create_unfolding_column_pivot(moby);
                FastVecScale(offset, &moby->rot_row0, column_foot_offset);
                FastVecAdd(&vars->pivot->pos, &moby->pos, offset);
            }
            for (i = 0; i < COLUMN_PIECES; i++) {
                if (vars->pieces.moby[i] == 0) {
                    vars->pieces.moby[i] = &oltanis_mobys[vars->piece_number[i]];
                    FastVecScale(offset, &moby->rot_row0, column_foot_offset);
                    FastVecAdd(&vars->pieces.moby[i]->pos, &moby->pos, offset);
                    vars->pieces.moby[i]->pos.z =
                        vars->pieces.moby[i]->pos.z + (column_piece_height * (float)i + column_first_piece_height);
                }
            }
            vars->voice = -1;
            if (vars->pivot != 0) {
                moby->state = COLUMN_STANDS;
            }
            break;
        }
        case COLUMN_STANDS:
            /* KEPT: the address as a sum; oltanis_mobys[vars->button] adds the other way round */
            if (((Moby *)((char *)oltanis_mobys + (vars->button << 8)))->state == FLOOR_BUTTON_IS_PRESSED) {
                moby->state = COLUMN_UNFOLDS;
                vars->piece = COLUMN_PIECES - 1;
                vars->timer = scale_ticks(column_piece_ticks);
                vars->inv_time = 1.0f / IntToFloat(vars->timer);
                Sound_PlayClassSound(0, 0, vars->pieces.moby[vars->piece], MOBY_CLASS_UNFOLDING_COLUMN_PIECE);
            }
            break;
        case COLUMN_UNFOLDS: {
            ColumnPieces *pieces = &vars->pieces;
            Moby *piece = pieces->moby[vars->piece];
            FastDecTimer(&vars->timer);
            piece->rot.y = interpolate_angle(DEG(90), 0.0f, IntToFloat(vars->timer) * vars->inv_time);
            if (vars->timer == 0) {
                vars->timer = scale_ticks(column_piece_ticks);
                vars->piece--;
                if (vars->piece < 0) {
                    moby->state = COLUMN_TIPS;
                    vars->timer = scale_ticks(column_tip_ticks);
                    vars->inv_time = 1.0f / IntToFloat(vars->timer);
                } else {
                    Sound_PlayClassSound(0, 0, pieces->moby[vars->piece], MOBY_CLASS_UNFOLDING_COLUMN_PIECE);
                }
            }
            break;
        }
        case COLUMN_TIPS: {
            Moby *pivot = vars->pivot;
            Moby **pieces;
            int i;
            float left;
            if (!voice_is_playing(moby, vars->voice)) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            FastDecTimer(&vars->timer);
            pieces = vars->pieces.moby;
            left = IntToFloat(vars->timer) * vars->inv_time;
            pivot->rot.y = lerp_float(column_tips_by * DEG_TO_RAD, 0.0f, left);
            for (i = 0; i < COLUMN_PIECES; i++) {
                FastVecScale(offset, &pivot->rot_row2, column_piece_height * (float)i + column_first_piece_height);
                FastVecAdd(&pieces[i]->pos, &pivot->pos, offset);
            }
            if (vars->timer == 0) {
                int j;
                STOP_VOICE_OF(moby, vars->voice)
                vars->voice = -1;
                moby->state = COLUMN_IS_DOWN;
                for (j = 0; j < COLUMN_PIECES; j++) {
                    pieces[j]->state = COLUMN_PIECE_IS_DOWN;
                }
            }
            break;
        }
    }
}

/* Makes the axis at the foot of the column. */
Moby *create_unfolding_column_pivot(Moby *owner) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_UNFOLDING_COLUMN_PIVOT);
    if (moby != 0) {
        qcopy(&moby->pos, &owner->pos);
        qcopy(&moby->rot, &owner->rot);
        moby->update_dist = 64;
        moby->state = 0;
        moby->draw_dist = 64;
        moby->visible = 1;
        moby_build_matrix(moby);
    }
    return moby;
}

/* A piece of the column. The hero can hang from its edge only when all is done.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_003061d8. */
void unfolding_column_piece_update(Moby *moby) {
    ColumnPieceVars *vars;
    switch (moby->state) {
        case COLUMN_PIECE_STARTS:
            vars = (ColumnPieceVars *)moby->pvars;
            vars->info.weight = 4;
            vars->info.health = 0.0f;
            vars->info.max_health = 0;
            vars->info.flags = 0;
            moby->state = COLUMN_PIECE_WAITS;
            break;
        case COLUMN_PIECE_IS_DOWN:
            ((ColumnPieceVars *)moby->pvars)->info.flags = MOBY_INFO_LEDGE | 4;
            moby->state = COLUMN_PIECE_HAS_LEDGE;
            break;
    }
}

/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L14_00307680);

INCLUDE_ASM("asm/overlays", func_L14_003076A4);

/* ---- Button on the floor (moby 1416) ---- */

#define BUTTON_GREEN 0x80208020
/* The path moved by i points: its points[0] is point i. */
#define PATH_FROM_POINT(path, i) ((LevelPath *)((char *)(path) + (i) * 16))

/* Like floor_button_update of the other levels (trigger_switches_and_hoverboard.c), but this one stays pressed in the
   saved game at once, also when the hero dies. The lift of the Swingshot targets and the column look at its state.
   KEPT: the loops with do, as there.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_00306b78. */
void floor_button_update_l14(struct Moby *moby) {
    FloorButtonVars *vars = (FloorButtonVars *)moby->pvars;
    s16 id;
    s32 i;
    s32 wall;
    LevelPath *path;
    f32 angle;
    s32 grey;
    u32 green_part;
    u32 blue_part;

    switch (moby->state) {
        case FLOOR_BUTTON_STARTS:
            vars->glow_phase = random_angle_radians();
            moby->pos.z -= 0.35f; /* into the ground, pressed or not */
            id = (s16)moby->save_id;
            if (oltanis_checkpoint_level_state.collected[id] != 0 ||
                (level_moby_killed[g_current_level_index][id >> 5] >> (moby->save_id & 31) & 1) != 0 ||
                (vars->pressed_by_mission != 0 &&
                 saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE)) {
                moby->command = BUTTON_PRESSED_BEFORE;
                moby->glow_color = BUTTON_GREEN;
                moby->state = FLOOR_BUTTON_IS_PRESSED;
                wall = vars->wall_path;
                if (wall != -1) {
                    i = 0;
                    if (oltanis_paths[wall]->count > 0) {
                        do {
                            path = PATH_FROM_POINT(oltanis_paths[wall], i);
                            if (path->points[0].w == vars->wall_mark) {
                                path->points[0].w = 0.0f;
                            }
                            wall = vars->wall_path;
                            i++;
                        } while (i < oltanis_paths[wall]->count);
                    }
                }
            } else {
                moby->state = FLOOR_BUTTON_WAITS;
            }
            break;
        case FLOOR_BUTTON_WAITS:
            angle = FastAddRots(vars->glow_phase, g_frame_time * DEG(360));
            vars->glow_phase = angle;
            grey = truncate_float_to_s32((FastSin(angle) * 4.0f - 3.0f) * 128.0f);
            if (grey > 128) {
                grey = 128;
            } else if (grey < 32) {
                grey = 32;
            }
            green_part = 0x80000000 | (grey << 8);
            blue_part = grey << 16;
            moby->glow_color = blue_part | green_part | grey;
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0) {
                id = (s16)moby->save_id;
                level_moby_killed[g_current_level_index][id >> 5] |= 1 << (moby->save_id & 31);
                oltanis_moby_killed[(s16)moby->save_id >> 5] |= 1 << (moby->save_id & 31);
                moby->state = FLOOR_BUTTON_IS_PRESSED;
                moby->command = BUTTON_PRESSED;
                moby->glow_color = BUTTON_GREEN;
                Moby_PlaySound(0, 0, moby);
                wall = vars->wall_path;
                if (wall != -1) {
                    i = 0;
                    if (oltanis_paths[wall]->count > 0) {
                        do {
                            path = PATH_FROM_POINT(oltanis_paths[wall], i);
                            if (path->points[0].w == vars->wall_mark) {
                                path->points[0].w = 0.0f;
                            }
                            wall = vars->wall_path;
                            i++;
                        } while (i < oltanis_paths[wall]->count);
                    }
                }
            }
            break;
    }
}

/* ---- Flying car (moby 1417) ---- */

typedef struct FlyingCarVars {
    u8 blocks[32]; /* 0x00 MobyBlocks */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    s32 seg; /* 0x70 the piece of the path it is on */
    f32 along; /* 0x74 and how far on that */
    s32 path; /* 0x78 row of oltanis_paths */
    s32 voice; /* 0x7C the engine, -1 none */
    Vec3f velocity; /* 0x80 of the spring that moves it */
    s16 away_timer; /* 0x8C until it comes back after it was destroyed */
    s16 path_loops; /* 0x8E */
    f32 bank_vel; /* 0x90 */
    f32 pitch_vel; /* 0x94 */
    f32 yaw_vel; /* 0x98 */
    u8 pad_9C[4];
    s32 target; /* 0xA0 number of the Swingshot target under it, < 0 none */
    f32 target_forward; /* 0xA4 where that hangs, along the axes of the car */
    f32 target_side; /* 0xA8 */
    f32 target_up; /* 0xAC -3 m */
    f32 sink; /* 0xB0 how far the hero has pulled it down */
    f32 sink_vel; /* 0xB4 */
    f32 sink_accel; /* 0xB8 0 for all that are placed */
    f32 pitch_phase; /* 0xBC angles of its slow swing */
    f32 roll_phase; /* 0xC0 */
    s32 start_cuboid; /* 0xC4 it comes when the hero is in it; < 0: it is there from the start */
    f32 speed; /* 0xC8 metres per second */
    s32 release_timer; /* 0xCC until this is 0 the target takes nobody from more than 2 m away */
    Manip hides_joint; /* 0xD0 makes a joint of it too small to see */
} FlyingCarVars;
typedef char flying_car_vars_size[(0x110 == sizeof(FlyingCarVars)) ? 1 : -1];

enum FlyingCarState { CAR_STARTS = 0, CAR_WAITS_FOR_HERO = 1, CAR_FLIES = 2, CAR_IS_GONE = 3 };

extern char flying_car_no_path_msg[]; /* "Flying Car (moby1417) with no flyPath! UID: %d - REMOVED" */
extern char flying_car_path_unset_msg[];
extern int flying_car_away_ticks SDATA(flying_car_away_ticks); /* 500 */
extern float flying_car_swing_a SDATA(D_L14_00162360); /* 0.15 */
extern float flying_car_swing_b SDATA(D_L14_00162364); /* 0.05 */
extern float flying_car_swing_c SDATA(D_L14_00162368); /* 0.025 */

/* KEPT: with the arguments in the order of the header the code of the call has another order */
extern void spawn_small_explosion_r(void *, void *, float, float, int) __asm__("func_L00_00260108");
extern void initialize_flying_car_path(Moby *);
extern int move_flying_car(struct Moby *moby);
extern void follow_car_with_swing_camera(Moby *car);

/* Car of the traffic over the city. A Swingshot target (moby 758 or 803) hangs 3 m under it, so that the hero can ride
   with it. For 30 ticks after they let go of the target, it can only be used from within 2 m. The car waits hidden
   until the hero is in its cuboid. A blast or a weapon of the hero (HIT_STRONG) destroys it, and so does the end of its
   path; it comes back after 500 ticks, where it started. */
void flying_car_update(Moby *m) {
    FlyingCarVars *vars = (FlyingCarVars *)m->pvars;
    Vec4A offset;
    HitMessage *hit;

    hit = MobyGetHitMessage(m, HIT_FROM_BLAST & ~HIT_FROM_MOBY, 0);
    m->hit_slot = MOBY_NO_HIT;
    if (hit && m->state != CAR_IS_GONE) {
        m->state = CAR_IS_GONE;
        spawn_small_explosion_r(m, &m->pos, 5.0f, 13.0f, -1);
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        m->collision = 0;
        if (vars->target >= 0) {
            Moby *target = &oltanis_mobys[vars->target];
            target->pos.x = target->pos.y = target->pos.z = 5.0f;
            target->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
        STOP_VOICE_OF(m, vars->voice)
        vars->voice = -1;
    }
    switch (m->state) {
        case CAR_STARTS:
            if (vars->path == -1) {
                STUB_printf(flying_car_no_path_msg, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            if (oltanis_paths[vars->path]->count == 0) {
                STUB_printf(flying_car_path_unset_msg, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            initialize_flying_car_path(m);
            m->state = CAR_FLIES;
            m->update_dist = 255;
            m->draw_dist = 255;
            vars->voice = -1;
            vars->away_timer = scale_ticks(flying_car_away_ticks);
            vars->sink = 0.0f;
            vars->sink_vel = 0.0f;
            vars->pitch_phase = 0.0f;
            vars->roll_phase = 0.0f;
            vars->release_timer = 0;
            if (vars->target >= 0) {
                Moby *target = &oltanis_mobys[vars->target];
                target->draw_dist = m->draw_dist;
                target->update_dist = m->update_dist;
            }
            FastMemSet(&vars->hides_joint, 0, 64);
            AttachManipulator(m, 0, &vars->hides_joint);
            StartColorFade(m, &vars->fade);
            if (vars->start_cuboid >= 0) {
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                m->collision = 0;
                if (vars->target >= 0) {
                    Moby *target = &oltanis_mobys[vars->target];
                    target->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                }
                m->state = CAR_WAITS_FOR_HERO;
            }
            break;
        case CAR_WAITS_FOR_HERO:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->start_cuboid)) {
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                m->collision = m->pclass->collision;
                if (vars->target >= 0) {
                    Moby *target = &oltanis_mobys[vars->target];
                    target->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                }
                m->state = CAR_FLIES;
            }
            break;
        case CAR_FLIES:
            vars->hides_joint.unk_02 = 1;
            vars->hides_joint.scale.f[0] = vars->hides_joint.scale.f[1] = vars->hides_joint.scale.f[2] = 0.0001f;
            wobble_moby(m, &vars->pitch_phase, &vars->roll_phase, flying_car_swing_a, flying_car_swing_b,
                        flying_car_swing_c);
            if (move_flying_car(m)) {
                if (vars->target >= 0) {
                    Moby *target = &oltanis_mobys[vars->target];
                    FastVecScale(&offset, &m->rot_row0, vars->target_forward);
                    FastVecAdd(&target->pos, &m->pos, &offset);
                    FastVecScale(&offset, &m->rot_row1, vars->target_side);
                    FastVecAdd(&target->pos, &target->pos, &offset);
                    FastVecScale(&offset, &m->rot_row2, vars->target_up);
                    FastVecAdd(&target->pos, &target->pos, &offset);
                    if ((g_hero.state.control_mode == HERO_MODE_GRAPPLE && g_hero.grapple_target == target) ||
                        (g_hero.state.control_mode == HERO_MODE_GRAPPLE_SWING && g_hero.swing_target_moby == target)) {
                        follow_car_with_swing_camera(m);
                        vars->release_timer = scale_ticks(30);
                    } else {
                        fast_dec_timer(&vars->release_timer);
                        if (vars->release_timer != 0) {
                            ((SwingTargetVars *)target->pvars)->max_range = 2.0f;
                        } else {
                            SwingTargetVars *swing = (SwingTargetVars *)target->pvars;
                            swing->max_range = 0.0f;
                            if (target->oclass == MOBY_CLASS_SWINGSHOT_SWINGING_VERSATARGET) {
                                swing->max_range = 40.0f;
                                swing->rope_spring = 0.01f;
                                swing->rope_damping = 0.2f;
                                swing->rope_max_speed = g_frame_time * 24.0f;
                            }
                        }
                    }
                }
            }
            break;
        case CAR_IS_GONE:
            if (FastDecTimer(&vars->away_timer)) {
                LevelPath *path = oltanis_paths[vars->path];
                set_moby_color(m, vars->fade.normal[0], vars->fade.normal[1], vars->fade.normal[2]);
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                m->collision = m->pclass->collision;
                vars->away_timer = scale_ticks(flying_car_away_ticks);
                m->state = CAR_FLIES;
                vars->seg = 0;
                vars->along = 0.0f;
                qcopy(&m->pos, &path->points[0]);
                m->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                vars->velocity.x = vars->velocity.y = vars->velocity.z = 0.0f;
                vars->bank_vel = vars->pitch_vel = vars->yaw_vel = 0.0f;
                if (vars->target >= 0) {
                    Moby *target = &oltanis_mobys[vars->target];
                    target->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    FastVecScale(&offset, &m->rot_row0, vars->target_forward);
                    FastVecAdd(&target->pos, &m->pos, &offset);
                    FastVecScale(&offset, &m->rot_row1, vars->target_side);
                    FastVecAdd(&target->pos, &target->pos, &offset);
                    FastVecScale(&offset, &m->rot_row2, vars->target_up);
                    FastVecAdd(&target->pos, &target->pos, &offset);
                }
                if (vars->start_cuboid >= 0) {
                    /* its target stays visible */
                    m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    m->state = CAR_WAITS_FOR_HERO;
                    m->collision = 0;
                }
            }
            break;
    }
    if (m->state == CAR_STARTS || m->state == CAR_IS_GONE || m->state == CAR_WAITS_FOR_HERO) {
        return;
    }
    if (voice_is_playing(m, vars->voice) == 0) {
        vars->voice = Moby_PlaySound(0, 4, m);
    }
}

/* Works out how long the pieces of its path are, and puts the car at the start. */
void initialize_flying_car_path(Moby *moby) {
    FlyingCarVars *vars = (FlyingCarVars *)moby->pvars;
    LevelPath *path = oltanis_paths[vars->path];
    int i;
    for (i = 0; i < path->count; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
    }
    vars->seg = 0;
    vars->along = 0.0f;
    qcopy(&moby->pos, &path->points[0]);
    moby->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
    vars->bank_vel = vars->pitch_vel = vars->yaw_vel = vars->velocity.x = vars->velocity.y = vars->velocity.z = 0.0f;
}

extern float flying_car_tracking_spring_gain_gp SDATA(flying_car_tracking_spring_gain_gp);
extern float flying_car_motion_spring_damping_gp SDATA(flying_car_motion_spring_damping_gp);
extern float oltanis_flying_car_max_bank SDATA(oltanis_flying_car_max_bank);
extern float flying_car_full_bank_yaw_error_gp SDATA(flying_car_full_bank_yaw_error_gp);
extern float flying_car_max_sink_offset_rate_gp SDATA(flying_car_max_sink_offset_rate_gp);
extern float flying_car_sink_offset_recovery_rate_gp SDATA(flying_car_sink_offset_recovery_rate_gp);
extern float flying_car_burst_height_threshold_gp SDATA(flying_car_burst_height_threshold_gp);

#define CAR_TARGET(vars) (&oltanis_mobys[(vars)->target])

/* One frame of its flight; returns whether it still flies. At the end of its path, or when it is too low, it explodes.
   While the hero hangs under it, it sinks by sink_accel, never lower than 10 m, and comes up again after that; the
   placed cars have 0 there, so they do not sink. It banks in bends.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_00307620. */
int move_flying_car(struct Moby *moby) {
    float goal[4];
    float to_goal[4];
    FlyingCarVars *vars = (FlyingCarVars *)moby->pvars;
    float yaw;
    float bank;
    float pitch;
    int at_end;
    int voice;

    at_end = sample_path(oltanis_paths[vars->path], goal, &vars->seg, &vars->along, vars->path_loops,
                         vars->speed * g_frame_time);
    if ((vars->path_loops == 0 && at_end != 0) || moby->pos.z <= flying_car_burst_height_threshold_gp) {
        spawn_small_explosion_r(moby, &moby->pos, 5.0f, 13.0f, -1);
        moby->state = CAR_IS_GONE;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        moby->collision = 0;
        if (vars->target >= 0) {
            struct Moby *target = CAR_TARGET(vars);
            target->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            target->pos.z = 5.0f;
            target->pos.y = 5.0f;
            target->pos.x = 5.0f;
        }
        voice = vars->voice;
        STOP_VOICE_OF(moby, voice)
        vars->voice = -1;
        return 0;
    }
    if (((unsigned)(g_hero.state.current - HERO_STATE_GRAPPLE_PULL) < 2 && vars->target >= 0 &&
         g_hero.grapple_target == CAR_TARGET(vars)) ||
        (g_hero.state.control_mode == HERO_MODE_GRAPPLE_SWING && vars->target >= 0 &&
         g_hero.swing_target_moby == CAR_TARGET(vars))) {
        float max;
        float speed;
        speed = vars->sink_vel + vars->sink_accel * g_frame_scale_sq;
        max = flying_car_max_sink_offset_rate_gp * g_frame_time;
        vars->sink_vel = speed;
        if (max < speed) {
            vars->sink_vel = max;
        }
        vars->sink += vars->sink_vel;
    } else {
        vars->sink -= flying_car_sink_offset_recovery_rate_gp * g_frame_time;
        vars->sink_vel = 0.0f;
        if (vars->sink < vars->sink_vel) {
            vars->sink = vars->sink_vel;
        }
    }
    goal[2] -= vars->sink;
    if (goal[2] < 10.0f) {
        goal[2] = 10.0f;
    }
    Spring(&moby->pos.x, goal[0], &vars->velocity.x, flying_car_tracking_spring_gain_gp,
           flying_car_motion_spring_damping_gp, 0.0f);
    Spring(&moby->pos.y, goal[1], &vars->velocity.y, flying_car_tracking_spring_gain_gp,
           flying_car_motion_spring_damping_gp, 0.0f);
    Spring(&moby->pos.z, goal[2], &vars->velocity.z, flying_car_tracking_spring_gain_gp,
           flying_car_motion_spring_damping_gp, 0.0f);
    FastVecSub(to_goal, goal, &moby->pos);
    if (0.01f < absolute_float(to_goal[0]) && 0.01f < absolute_float(to_goal[1])) {
        yaw = fast_atan2(to_goal[0], to_goal[1]);
        bank = FastSubRots(moby->rot.z, yaw);
        MobySpringTurn(moby, yaw, &vars->yaw_vel, flying_car_tracking_spring_gain_gp,
                       flying_car_motion_spring_damping_gp, 0.0f);
        pitch = -fast_atan2(vector_length_xy(to_goal), to_goal[2]);
        Spring(&moby->rot.y, pitch, &vars->pitch_vel, flying_car_tracking_spring_gain_gp,
               flying_car_motion_spring_damping_gp, 0.0f);
        bank /= flying_car_full_bank_yaw_error_gp;
        if (1.0f < bank) {
            bank = 1.0f;
        }
        if (bank < -1.0f) {
            bank = -1.0f;
        }
        Spring(&moby->rot.x, bank * oltanis_flying_car_max_bank, &vars->bank_vel, 0.003f,
               flying_car_motion_spring_damping_gp, 0.0f);
    }
    return 1;
}

/* ---- The rest of the scenery (mobys 1418 and 1559) ---- */

#define TEXTURED_EFFECTS 19

extern char level14_textured_effect_list[];

/* Draws the textured effects of the level, which stand still. */
void draw_level14_textured_effect_list(void) {
    draw_textured_effect_list(level14_textured_effect_list, TEXTURED_EFFECTS, GetEffectTex(46), GetEffectTex(47));
}

extern void draw_level14_textured_effect_list(void);

/* Lets draw_level14_textured_effect_list draw in each frame. */
void level_effects_update(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            break;
        case MOBY_RUNS:
            add_draw_callback_before_shrubs(draw_level14_textured_effect_list, moby);
            break;
    }
}

typedef struct SkillPointVars {
    s32 group; /* 0x00 the mobys that must be gone: the 22 street lights; -1 none */
} SkillPointVars;

#define STREET_LIGHT_SKILL_POINT 23

extern unsigned char gSkillPoints[];

/* Gives a skill point when the 22 street lights of its group are gone. It also lets sparks come out of the infobot, the
   second actor in scenes 3 to 5. */
void street_light_skill_point_update(Moby *moby) {
    SkillPointVars *vars = (SkillPointVars *)moby->pvars;
    unsigned scene;
    int actor;
    if (vars->group != -1) {
        if (count_active_moby_group_members(vars->group, -1) == 0) {
            if (gSkillPoints[STREET_LIGHT_SKILL_POINT] == 0) {
                gSkillPoints[STREET_LIGHT_SKILL_POINT] = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
    }
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (oltanis_game_mode == GAME_MODE_CUTSCENE) {
                scene = oltanis_cutscene_state.scene - 3;
                if (scene < 3) {
                    /* KEPT: this way of saying 1: scene is below 3, so the test is always true, and state is 1 */
                    actor = 0;
                    if (scene <= oltanis_game_mode) {
                        actor = moby->state;
                    }
                    spawn_infobot_glow(oltanis_cutscene_state.mobys[actor]);
                }
            }
            break;
    }
}

/* ---- The camera while the hero hangs under a flying car ---- */

#define CAMERA_ID_SWING 7 /* TargetCameraState */

extern Camera *oltanis_current_camera; /* the camera that shows the game */

/* Lets the camera of the Swingshot turn with the car, from 7 m behind and 2 m above. */
void follow_car_with_swing_camera(Moby *car) {
    Camera *camera = oltanis_current_camera;
    if (camera->id == CAMERA_ID_SWING) {
        TargetCameraFollow *follow = &((TargetCameraState *)camera->state_buf)->follow;
        TargetCameraState *state;
        follow->use_hero_moby_yaw = 1;
        follow->hero_moby = car;
        follow->look_height = 2.0f;
        state = (TargetCameraState *)camera->state_buf;
        state->distance = 7.0f;
        state->height = 2.0f;
    }
}

LINKER_REMNANT("asm/overlays", func_L14_003162A0);

/* ---- Camera 20: the flight along the rails before the race ---- */

extern CameraDef *oltanis_camera_descriptors MACRO_ADDR;
extern CameraSystem l14_camera;
extern ViewParams oltanis_view_params;

/* Starts the camera that flies along the rails before the grind race: measures both paths, keeps the points that set a
   field of view, takes over the current view, and puts the hero at the start. */
void start_race_intro_camera(Camera *cam) {
    float rot[4] __attribute__((aligned(16)));
    PathCameraInfo *info;
    PathCameraState *state;
    PathCameraRun *run;
    PathCameraZoom *zoom;
    LevelPath *path;
    Camera *before;
    LevelCuboid *place;
    int i, k, next;
    float length, fov, stiffness, damping;

    info = CAMERA_INFO(PathCameraInfo, oltanis_camera_descriptors, cam);
    info->started = 3;
    run = &((PathCameraState *)cam->state_buf)->run;
    run->segment = 0;
    run->segment_dist = 0.0f;
    run->path_length = 0.0f;
    run->look_path_length = 0.0f;
    run->dist = 0.0f;
    run->stage = PATH_CAMERA_START;
    run->timer = scale_ticks(info->frames);

    zoom = &((PathCameraState *)cam->state_buf)->zoom;
    for (k = 0; k < 8; k++) {
        zoom->fov[k] = 0.0f;
        zoom->point[k] = -1;
    }

    zoom->old_fov = fast_atan2(1.0f, oltanis_view_params.tan_half_fov) * 2.0f;

    if (info->path >= 0) {
        path = oltanis_paths[info->path];
        k = 0;
        for (i = 0; i < path->count; i = next) {
            /* Until now w is a field of view. */
            fov = path->points[i].w;
            if (0.0f < fov) {
                zoom->fov[k] = fov;
                zoom->point[k] = i;
                k++;
            }
            next = i + 1;
            length = fast_vec_dist(&path->points[i], &path->points[next % path->count]);
            path->points[i].w = length;
            if (i < path->count - 1) {
                run->path_length += length;
            }
        }
    }

    if (info->frames > 0) {
        float frames = IntToFloat(scale_ticks(info->frames));
        info->speed = run->path_length / frames * 60.0f;
    }

    if (info->look_path >= 0) {
        path = oltanis_paths[info->look_path];
        for (i = 0; i < path->count;) {
            int after = i + 1;
            length = fast_vec_dist(&path->points[i], &path->points[after % path->count]);
            path->points[i].w = length;
            if (i < path->count - 1) {
                run->look_path_length += length;
            }
            i = after;
        }
    }

    stiffness = 0.03f;
    damping = 0.2f;
    state = (PathCameraState *)cam->state_buf;
    state->spring[0].stiffness = stiffness;
    state->spring[0].damping = damping;
    clear_vector(state->spring[0].vel);
    state = (PathCameraState *)cam->state_buf;
    state->spring[1].stiffness = stiffness;
    state->spring[1].damping = damping;
    clear_vector(state->spring[1].vel);

    before = l14_camera.previous;
    qcopy(&cam->pos, &before->pos);
    qcopy(&cam->basis[0], &before->basis[0]);
    qcopy(&cam->basis[1], &before->basis[1]);
    qcopy(&cam->basis[2], &before->basis[2]);

    place = &l14_cuboids[info->hero_cuboid];
    ((Vec4 *)rot)->q = 0;
    rot[3] = 1.0f;
    place_hero(&place->pos, rot, HERO_STATE_STAND_STILL, 0);
}

extern s32 oltanis_letterbox_enabled MACRO_ADDR;
extern char oltanis_camera_matrix[];
extern float oltanis_camera_fade_rate; /* CameraFollow.fade_rate: how much of the black goes away in each frame */
extern float hero_gravity_dir[]; /* Hero.gravity_dir */

/* Flies the camera before the race along its path, looking at a moby or along the second path, and changes the field of
   view between the points that set one. At the end it cuts to a view of the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/vendor/00300e00.c, FUN_L14_00315290. */
void update_race_intro_camera(Camera *cam) {
    float dir[4];
    float t[4];
    float u[4];
    float v[4];
    s32 seg;
    f32 along;
    s32 look_seg;
    f32 look_along;
    PathCameraState *state = (PathCameraState *)cam->state_buf;
    PathCameraInfo *info = CAMERA_INFO(PathCameraInfo, oltanis_camera_descriptors, cam);
    PathCameraRun *run = &state->run;
    PathCameraZoom *zoom = &state->zoom;
    LevelPath *path;
    int done;
    int i;

    if (run->stage == PATH_CAMERA_START) {
        LevelPath *way = oltanis_paths[info->path];
        LevelPath *look = oltanis_paths[info->look_path];
        oltanis_letterbox_enabled = 1;
        run->stage = PATH_CAMERA_FLY;
        qcopy(&cam->pos, &way->points[0]);
        if (info->look_moby >= 0) {
            struct Moby *moby = &oltanis_mobys[info->look_moby];
            float *offset = info->look_offset;
            t[0] = offset[0];
            t[1] = offset[1];
            t[2] = offset[2];
            t[3] = 0.0f;
            transform_vector_by_basis(t, t, oltanis_camera_matrix);
            FastVecAdd(u, &moby->pos, t);
            FastVecSub(dir, u, &cam->pos);
        } else {
            FastVecSub(dir, &look->points[0], &cam->pos);
        }
        FastVecScale(t, hero_gravity_dir, -1.0f);
        vec_scale_to_length(&cam->basis[0], dir, 1.0f);
        FastVecCross(&cam->basis[1], &cam->basis[0], t);
        vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
        FastVecCross(&cam->basis[2], &cam->basis[1], &cam->basis[0]);
        return;
    }
    path = oltanis_paths[info->path];
    qcopy(dir, &cam->pos);
    done = sample_path(path, &cam->pos.x, &run->segment, &run->segment_dist, 0, info->speed * g_frame_time);
    if (run->timer != 0 && FastDecTimer(&run->timer) != 0) {
        done = 1;
    }
    if (info->finished != 0) {
        done = 1;
    }
    if (done) {
        float half_fov = zoom->old_fov * 0.5f;
        LevelPath *rail;
        Moby *mobys;
        oltanis_view_params.tan_half_fov = FastSin(half_fov) / FastCos(half_fov);
        UpdateViewContext();
        oltanis_camera_fade_rate = 0.25f;
        cam->transition_state = CAMERA_TRANSITION_CUT;
        oltanis_letterbox_enabled = 0;
        /* Start the race: the racers go 9 m behind the hero, each on its own rail. Look back at the hero from 10 m
           further on. */
        mobys = oltanis_mobys;
        start_rail_race(&mobys[info->racer_moby]);
        rail = (LevelPath *)g_hero.rail_spline;
        seg = g_hero.rail_segment;
        along = g_hero.rail_seg_frac;
        sample_path(rail, &cam->pos.x, &seg, &along, 0, 10.0f);
        cam->pos.z += 2.0f;
        seg = g_hero.rail_segment;
        along = g_hero.rail_seg_frac;
        sample_path(rail, u, &seg, &along, 0, 0.0f);
        u[2] += 1.5f;
        FastVecSub(t, u, &cam->pos);
        vec_scale_to_length(&cam->basis[0], t, 1.0f);
        FastVecCross(&cam->basis[1], &cam->basis[0], &g_hero.gravity_dir);
        vec_scale_to_length(&cam->basis[1], &cam->basis[1], -1.0f);
        FastVecCross(&cam->basis[2], &cam->basis[1], &cam->basis[0]);
        return;
    }
    /* Between two points that set a field of view: as far from the one to the other as it has flown. */
    for (i = 0; i < 7 && zoom->point[i] >= 0 && zoom->point[i + 1] >= 0; i++) {
        int first = zoom->point[i];
        if (run->segment >= first && run->segment < zoom->point[i + 1]) {
            float flown = 0.0f;
            float total;
            float half_fov;
            int m;
            int n;
            for (m = first; m < run->segment; m++) {
                flown += path->points[m].w;
            }
            total = flown;
            flown += run->segment_dist;
            for (n = run->segment; n < zoom->point[i + 1]; n++) {
                total += path->points[n].w;
            }
            half_fov = cosine_interpolate(zoom->fov[i], zoom->fov[i + 1], flown / total) * DEG_TO_RAD * 0.5f;
            oltanis_view_params.tan_half_fov = FastSin(half_fov) / FastCos(half_fov);
            UpdateViewContext();
        }
    }
    run->dist += fast_vec_dist(dir, &cam->pos);
    if (info->look_moby >= 0) {
        struct Moby *moby = &oltanis_mobys[info->look_moby];
        float *offset = info->look_offset;
        u[0] = offset[0];
        u[1] = offset[1];
        u[2] = offset[2];
        u[3] = 0.0f;
        transform_vector_by_basis(u, u, oltanis_camera_matrix);
        FastVecAdd(v, &moby->pos, u);
        FastVecSub(t, v, &cam->pos);
    } else {
        LevelPath *look = oltanis_paths[info->look_path];
        look_seg = 0;
        look_along = 0.0f;
        sample_path(look, u, &look_seg, &look_along, 0, run->dist / run->path_length * run->look_path_length);
        FastVecSub(t, u, &cam->pos);
    }
    FastVecScale(u, hero_gravity_dir, -1.0f);
    vec_scale_to_length(&cam->basis[0], t, 1.0f);
    FastVecCross(&cam->basis[1], &cam->basis[0], u);
    vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
    FastVecCross(&cam->basis[2], &cam->basis[1], &cam->basis[0]);
}

/* Whether the camera before the race wants to be current: -1 never (it has run), 0 no, 1 yes. `now` is the camera that
   shows the game. */
int check_race_intro_camera(Camera *cam, Camera *now) {
    PathCameraInfo *info = CAMERA_INFO(PathCameraInfo, oltanis_camera_descriptors, cam);
    int required_control_mode, required_hero_state;
    if (info->started != 0) {
        return -1;
    }
    if (now != 0 && now->transition_state == CAMERA_TRANSITION_NONE) {
        if (g_hero.state.control_mode != HERO_MODE_GRIND) {
            return 0;
        }
    }
    if (is_hero_in_path_camera_place(cam) == 0) {
        return 0;
    }
    required_control_mode = info->required_control_mode;
    if (required_control_mode >= 0 && g_hero.state.control_mode != required_control_mode) {
        return 0;
    }
    required_hero_state = info->required_hero_state;
    if (required_hero_state >= 0 && g_hero.state.current != required_hero_state) {
        return 0;
    }
    return 1;
}

/* ---- Camera 21: the race itself ---- */

#define RAIL_POINTS 1000
#define RACE_KEYS 40

extern LevelRail *oltanis_rails MACRO_ADDR;
/* For each rail: how far its points are from the start */
extern float race_rail_distances[][RAIL_POINTS];
extern RaceCameraKey race_camera_keys[];
extern float race_camera_unused SDATA(race_camera_unused); /* only set to 1 here */

/* Starts the race camera: measures the three rails, starts at the first row of the table, and looks at the hero.
   Adapted from Lombyte's project (GPL-3.0): src/overlays/l14/gameplay/entities/morphoray.c, FUN_L14_003159d8. */
void start_race_camera(Camera *cam) {
    float place[4];
    float pad[4]; /* unused; keeps the frame layout */
    float dir[4];
    float up[4];
    RaceCameraInfo *info = CAMERA_INFO(RaceCameraInfo, oltanis_camera_descriptors, cam);
    LevelPath *path;
    LevelRail *paths;
    RaceCameraState *state;
    RaceCameraPose *pose;
    RaceCameraRun *run;
    int j;
    float *vel;
    s32 *duration;
    float sum;
    float yaw;
    int i;

    paths = oltanis_rails;
    info->stage = RACE_CAMERA_RUNS;
    info->racer_event = 0;
    info->lean_event = 0;
    path = (LevelPath *)paths[info->rails[0]].spline;
    sum = 0.0f;
    for (i = 0; i < path->count - 1; i++) {
        race_rail_distances[0][i] = sum;
        sum += path->points[i].w;
    }
    race_rail_distances[0][i] = sum;
    path = (LevelPath *)oltanis_rails[info->rails[1]].spline;
    sum = 0.0f;
    for (i = 0; i < path->count - 1; i++) {
        race_rail_distances[1][i] = sum;
        sum += path->points[i].w;
    }
    race_rail_distances[1][i] = sum;
    path = (LevelPath *)oltanis_rails[info->rails[2]].spline;
    sum = 0.0f;
    for (i = 0; i < path->count - 1; i++) {
        race_rail_distances[2][i] = sum;
        sum += path->points[i].w;
    }
    race_rail_distances[2][i] = sum;
    state = (RaceCameraState *)cam->state_buf;
    state->run.frames = 1;
    run = &state->run;
    run->key = 0;
    run->heading_from = 0.0f;
    run->heading_to = 0.0f;
    run->heading_blend = 0.0f;
    race_camera_unused = 1.0f;
    pose = &((RaceCameraState *)cam->state_buf)->pose;
    pose->yaw = race_camera_keys[0].pose.yaw * DEG_TO_RAD;
    pose->elevation = race_camera_keys[0].pose.elevation * DEG_TO_RAD;
    pose->distance = race_camera_keys[0].pose.distance;
    pose->tilt = race_camera_keys[0].pose.tilt * DEG_TO_RAD;
    pose->turn = race_camera_keys[0].pose.turn * DEG_TO_RAD;
    vel = ((RaceCameraState *)cam->state_buf)->vel;
    vel[0] = 0.0f;
    vel[1] = 0.0f;
    vel[2] = 0.0f;
    vel[3] = 0.0f;
    vel[4] = 0.0f;
    yaw = fast_atan2(g_hero.moby->rot_row1.x, g_hero.moby->rot_row1.y);
    place[1] = pose->elevation;
    place[0] = yaw;
    place[2] = pose->distance;
    compute_position_from_spherical_offset(&cam->pos, place, &g_hero.motion);
    FastVecSub(dir, &g_hero.motion, &cam->pos);
    FastVecScale(up, &g_hero.gravity_dir, -1.5f);
    FastVecAdd(dir, dir, up);
    vec_scale_to_length(&cam->basis[0], dir, 1.0f);
    FastVecCross(&cam->basis[1], &cam->basis[0], up);
    vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
    FastVecCross(&cam->basis[2], &cam->basis[1], &cam->basis[0]);
    /* Mark the rows that have no duration, from the second one on. */
    duration = &race_camera_keys[1].duration;
    for (j = RACE_KEYS - 2; j >= 0; j--) {
        if (*duration == 0) {
            *duration = RACE_KEY_NO_DURATION;
        }
        duration = (s32 *)((RaceCameraKey *)duration + 1);
    }
}

/* What the race camera must know of the vars of a rail robot (moby 211, RacerVars in heavy_interceptor_and_turrets.c)
   */
typedef struct RacerOrders {
    u8 pad_00[96];
    s32 rail; /* 0x60 row of oltanis_rails */
    u8 pad_64[356];
    s32 fire_delay; /* 0x1C8 */
} RacerOrders;

/* Moby.command of a rail robot */
#define RACER_FIRES 1
#define RACER_FIRES_LATER 5 /* after fire_delay */

/* Only update_race_camera uses these four. The first is RaceCameraRun.frames, no number of rows. */
extern int oltanis_key_cam_frames MACRO_ADDR;
extern int oltanis_key_cam_key_index MACRO_ADDR;
extern float oltanis_key_cam_yaw MACRO_ADDR;
extern float oltanis_key_cam_path_progress MACRO_ADDR; /* 0 to 1: how much of the rail is done */
extern float path_key_camera_heading_offset_spring_gain SDATA(path_key_camera_heading_offset_spring_gain);
extern float path_key_camera_placement_elevation_spring_gain SDATA(path_key_camera_placement_elevation_spring_gain);
extern float path_key_camera_placement_distance_spring_gain SDATA(path_key_camera_placement_distance_spring_gain);
extern float path_key_camera_lateral_axis_rotation_spring_gain SDATA(path_key_camera_lateral_axis_rotation_spring_gain);
extern float path_key_camera_up_axis_rotation_spring_gain SDATA(path_key_camera_up_axis_rotation_spring_gain);
extern float path_key_camera_heading_blend_step_factor SDATA(path_key_camera_heading_blend_step_factor);
extern float oltanis_key_cam_lean_second_deg SDATA(oltanis_key_cam_lean_second_deg);
extern float oltanis_key_cam_lean_first_deg SDATA(oltanis_key_cam_lean_first_deg);
extern float race_lean_progress[][3];
extern float race_robot_fire_progress[][3];
/* The two angles in oltanis_hero_joint_eases that make the hero lean */
typedef struct HeroLean {
    u8 pad_00[628];
    f32 first; /* 0x274 */
    f32 second; /* 0x278 */
} HeroLean;
extern char oltanis_hero_joint_eases[];

extern float Cam_InterpValues(void *, float, float, float, float, float);

/* The race camera. It goes around the hero by the rows of its table; a row starts when that much of the rail is done.
   The angles go to those of the next row with springs; a row can also give the way from hero to camera in the level.
   How much of the rail is done is measured with the last entry of its table, which is only filled for a rail of 1000
   points; all three have as many. At two points of the rail it changes how far the hero leans; at three it
   lets rail robots shoot: the one behind the hero at once, at the second point one of the others 80 ticks later, at
   the third both, after 45 and 110 ticks. */
void update_race_camera(Camera *cam) {
    RaceCameraState *state = (RaceCameraState *)cam->state_buf;
    RaceCameraRun *run = &state->run;
    RaceCameraInfo *info = (RaceCameraInfo *)oltanis_camera_descriptors[cam->def_index].info;
    RaceCameraPose *pose = &state->pose;
    float *vel = state->vel;
    int side;
    float t;
    float gain;
    float goal;
    float ang;
    float a;
    float b;
    float place[4];
    float unused[4];
    float dir[4];
    float up[4];

    oltanis_key_cam_frames = state->run.frames;
    oltanis_key_cam_key_index = run->key;
    if ((struct Spline *)g_hero.rail_spline == oltanis_rails[info->rails[0]].spline) {
        side = 0;
    } else if ((struct Spline *)g_hero.rail_spline == oltanis_rails[info->rails[1]].spline) {
        side = 1;
    } else {
        side = 2;
    }
    oltanis_key_cam_path_progress =
        (race_rail_distances[side][g_hero.rail_segment] + g_hero.rail_seg_frac) / race_rail_distances[side][999];
    if (info->lean_event < 2 && race_lean_progress[info->lean_event][side] <= oltanis_key_cam_path_progress) {
        info->lean_event++;
    }
    if (info->lean_event == 1) {
        ((HeroLean *)oltanis_hero_joint_eases)->first = oltanis_key_cam_lean_first_deg * DEG_TO_RAD;
        ((HeroLean *)oltanis_hero_joint_eases)->second = oltanis_key_cam_lean_second_deg * DEG_TO_RAD;
    }
    /* racer_event is below 3 in here, so what it does for 3 never comes. */
    if (info->racer_event < 3 && race_robot_fire_progress[info->racer_event][side] <= oltanis_key_cam_path_progress) {
        Moby *racer0 = &oltanis_mobys[info->mobys[0]];
        Moby *racer1 = &oltanis_mobys[info->mobys[1]];
        Moby *racer2 = &oltanis_mobys[info->mobys[2]];

        if ((struct Spline *)g_hero.rail_spline == oltanis_rails[((RacerOrders *)racer0->pvars)->rail].spline) {
            racer0->command = RACER_FIRES;
            if (info->racer_event > 0) {
                RacerOrders *orders = (RacerOrders *)racer1->pvars;

                racer1->command = RACER_FIRES_LATER;
                if (info->racer_event == 2) {
                    RacerOrders *third;

                    orders->fire_delay = scale_ticks(45);
                    racer2->command = RACER_FIRES_LATER;
                    third = (RacerOrders *)racer2->pvars;
                    third->fire_delay = scale_ticks(110);
                } else if (info->racer_event == 3) { /* never: see above */
                    orders->fire_delay = scale_ticks(45);
                } else {
                    orders->fire_delay = scale_ticks(80);
                }
            }
        } else if ((struct Spline *)g_hero.rail_spline == oltanis_rails[((RacerOrders *)racer1->pvars)->rail].spline) {
            racer1->command = RACER_FIRES;
            if (info->racer_event > 0) {
                if (random_integer_below(2)) {
                    RacerOrders *orders = (RacerOrders *)racer0->pvars;

                    racer0->command = RACER_FIRES_LATER;
                    if (info->racer_event == 2) {
                        RacerOrders *third;

                        orders->fire_delay = scale_ticks(45);
                        racer2->command = RACER_FIRES_LATER;
                        third = (RacerOrders *)racer2->pvars;
                        third->fire_delay = scale_ticks(110);
                    } else if (info->racer_event == 3) { /* never: see above */
                        orders->fire_delay = scale_ticks(45);
                    } else {
                        orders->fire_delay = scale_ticks(80);
                    }
                } else {
                    RacerOrders *orders = (RacerOrders *)racer2->pvars;

                    racer2->command = RACER_FIRES_LATER;
                    if (info->racer_event == 2) {
                        RacerOrders *third;

                        orders->fire_delay = scale_ticks(45);
                        racer0->command = RACER_FIRES_LATER;
                        third = (RacerOrders *)racer0->pvars;
                        third->fire_delay = scale_ticks(110);
                    } else if (info->racer_event == 3) { /* never: see above */
                        orders->fire_delay = scale_ticks(45);
                    } else {
                        orders->fire_delay = scale_ticks(80);
                    }
                }
            }
        } else {
            racer2->command = RACER_FIRES;
            if (info->racer_event > 0) {
                RacerOrders *orders = (RacerOrders *)racer1->pvars;

                racer1->command = RACER_FIRES_LATER;
                if (info->racer_event == 2) {
                    RacerOrders *third;

                    orders->fire_delay = scale_ticks(45);
                    racer0->command = RACER_FIRES_LATER;
                    third = (RacerOrders *)racer0->pvars;
                    third->fire_delay = scale_ticks(110);
                } else if (info->racer_event == 3) { /* never: see above */
                    orders->fire_delay = scale_ticks(45);
                } else {
                    orders->fire_delay = scale_ticks(80);
                }
            }
        }
        info->racer_event++;
    }
    if (side == 0 && race_camera_keys[run->key + 1].progress[0] <= oltanis_key_cam_path_progress) {
        run->key++;
    } else if (side == 1 && race_camera_keys[run->key + 1].progress[1] <= oltanis_key_cam_path_progress) {
        run->key++;
    } else if (side == 2 && race_camera_keys[run->key + 1].progress[2] <= oltanis_key_cam_path_progress) {
        run->key++;
    }
    if (race_camera_keys[run->key + 1].duration == RACE_KEY_NO_DURATION) {
        /* no more rows: stay at the end of the last two */
        t = 1.0f;
        run->key--;
    } else {
        float num;
        float den;

        if (side == 0) {
            den = race_camera_keys[run->key + 1].progress[0] - race_camera_keys[run->key].progress[0];
            num = oltanis_key_cam_path_progress - race_camera_keys[run->key].progress[0];
        } else if (side == 1) {
            den = race_camera_keys[run->key + 1].progress[1] - race_camera_keys[run->key].progress[1];
            num = oltanis_key_cam_path_progress - race_camera_keys[run->key].progress[1];
        } else {
            den = race_camera_keys[run->key + 1].progress[2] - race_camera_keys[run->key].progress[2];
            num = oltanis_key_cam_path_progress - race_camera_keys[run->key].progress[2];
        }
        t = num / den;
    }
    gain = path_key_camera_heading_offset_spring_gain;
    goal = interpolate_angle(race_camera_keys[run->key].pose.yaw * DEG_TO_RAD,
                             race_camera_keys[run->key + 1].pose.yaw * DEG_TO_RAD, t);
    pose->yaw = camera_smooth_angle(vel, pose->yaw, goal, gain, 0.2f, 0.0f);
    gain = path_key_camera_placement_elevation_spring_gain;
    goal = interpolate_angle(race_camera_keys[run->key].pose.elevation * DEG_TO_RAD,
                             race_camera_keys[run->key + 1].pose.elevation * DEG_TO_RAD, t);
    pose->elevation = camera_smooth_angle(vel + 1, pose->elevation, goal, gain, 0.2f, 0.0f);
    pose->distance = Cam_InterpValues(
        vel + 2, pose->distance,
        race_camera_keys[run->key].pose.distance +
            (race_camera_keys[run->key + 1].pose.distance - race_camera_keys[run->key].pose.distance) * t,
        path_key_camera_placement_distance_spring_gain, 0.2f, 0.0f);
    gain = path_key_camera_lateral_axis_rotation_spring_gain;
    goal = interpolate_angle(race_camera_keys[run->key].pose.tilt * DEG_TO_RAD,
                             race_camera_keys[run->key + 1].pose.tilt * DEG_TO_RAD, t);
    pose->tilt = camera_smooth_angle(vel + 3, pose->tilt, goal, gain, 0.2f, 0.0f);
    gain = path_key_camera_up_axis_rotation_spring_gain;
    goal = interpolate_angle(race_camera_keys[run->key].pose.turn * DEG_TO_RAD,
                             race_camera_keys[run->key + 1].pose.turn * DEG_TO_RAD, t);
    pose->turn = camera_smooth_angle(vel + 4, pose->turn, goal, gain, 0.2f, 0.0f);
    ang = FastAddRots(fast_atan2(g_hero.moby->rot_row1.x, g_hero.moby->rot_row1.y), pose->yaw);
    oltanis_key_cam_yaw = ang;
    if (side == 0) {
        a = race_camera_keys[run->key].heading[0];
        b = race_camera_keys[run->key + 1].heading[0];
    } else if (side == 1) {
        a = race_camera_keys[run->key].heading[1];
        b = race_camera_keys[run->key + 1].heading[1];
    } else {
        a = race_camera_keys[run->key].heading[2];
        b = race_camera_keys[run->key + 1].heading[2];
    }
    if (b == 0.0f && a == 0.0f) {
        b = (run->heading_to != 0.0f) ? run->heading_to : run->heading_from;
        run->heading_blend += (0.0f - run->heading_blend) * path_key_camera_heading_blend_step_factor;
        ang = interpolate_angle(ang, b, cubic_hermite_scalar(1.0f, 0.0f, 1.0f, 0.0f, run->heading_blend));
    } else {
        if (b != 0.0f) {
            run->heading_blend += (1.0f - run->heading_blend) * path_key_camera_heading_blend_step_factor;
            ang = interpolate_angle(ang, b, cubic_hermite_scalar(1.0f, 0.0f, 1.0f, 0.0f, run->heading_blend));
            run->heading_from = a;
            run->heading_to = b;
        } else {
            run->heading_blend += (0.0f - run->heading_blend) * path_key_camera_heading_blend_step_factor;
            ang = interpolate_angle(ang, a, cubic_hermite_scalar(1.0f, 0.0f, 1.0f, 0.0f, run->heading_blend));
            run->heading_from = a;
            run->heading_to = b;
        }
    }
    place[1] = pose->elevation;
    place[0] = ang;
    place[2] = pose->distance;
    compute_position_from_spherical_offset(&cam->pos, place, hero_pos);
    FastVecSub(dir, hero_pos, &cam->pos);
    FastVecScale(up, hero_pos + 528, -1.5f); /* Hero.gravity_dir */
    FastVecAdd(dir, dir, up);
    vec_scale_to_length(&cam->basis[0], dir, 1.0f);
    FastVecCross(&cam->basis[1], &cam->basis[0], up);
    if (pose->tilt != 0.0f) {
        rotate_vector_around_axis(&cam->basis[0], &cam->basis[0], &cam->basis[1], pose->tilt);
        vec_scale_to_length(&cam->basis[0], &cam->basis[0], 1.0f);
        FastVecCross(&cam->basis[1], &cam->basis[0], up);
    }
    if (pose->turn != 0.0f) {
        rotate_vector_around_axis(&cam->basis[0], &cam->basis[0], up, pose->turn);
        vec_scale_to_length(&cam->basis[0], &cam->basis[0], 1.0f);
        FastVecCross(&cam->basis[1], &cam->basis[0], up);
    }
    vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
    FastVecCross(&cam->basis[2], &cam->basis[1], &cam->basis[0]);
    run->frames++;
}
/* Whether the race camera wants to be current: once, right after the camera before it (id 20).
   Retail has this function joined with the 28-byte piece after it: one function of 152 bytes with the nops the build
   pads its short backward branch with. KEPT: every "return 0" leaves through the one shared exit at the end. */
int check_race_camera(Camera *cam, Camera *now) {
    RaceCameraInfo *info = CAMERA_INFO(RaceCameraInfo, oltanis_camera_descriptors, cam);

    if (info->stage == RACE_CAMERA_WAITS && oltanis_current_camera->id == CAMERA_ID_RACE_INTRO) {
        info->stage = RACE_CAMERA_IS_READY;
        goto done;
    }
    if (info->stage != RACE_CAMERA_IS_READY) {
        goto done;
    }
    if (oltanis_current_camera->id != CAMERA_ID_RACE_INTRO) {
        return 1;
    }
    if (now == 0 || now->transition_state != CAMERA_TRANSITION_NONE) {
        return 1;
    }
done:
    return 0;
}

INCLUDE_ASM("asm/overlays", func_L14_00317C4C);

/* Leaves the race camera when the hero is no longer on a rail. */
void exit_race_camera(Camera *cam) {
    if (g_hero.state.control_mode != HERO_MODE_GRIND) {
        cam->transition_state = CAMERA_TRANSITION_HANDOFF;
    }
}
