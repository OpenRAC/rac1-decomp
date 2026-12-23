/* Gemlik Base (level 13): the volume triggers and lifts, the turrets of the Blarg with their gunners, the
   Robosquawkers, and the jet that the hero flies against Qwark's starfighter. The functions that end in _update run
   for one moby each. The jet's own drawing and firing hang on fly_fighter_jet_l13. The fight itself, with the
   rockets and mines of the starfighter, is in qwark_starfighter_and_forcefield.c and space_fighters_and_rockets.c;
   the variables of the jet are in pvars/gemlik.h because those files use them too. The Blarg fleet (level 17) has
   the same jet with other settings: overlays/l17_fleet/fighter_jet_and_turrets.c. What the player sees:
   docs/game/gemlik.md and docs/game/gemlik_starfighter.md. Starts at 0x002B2020 (was vendor_002B2020.c).

   In this file, in order:
     Volume trigger: moby_volume_trigger_update
     Lifts: gemlik_lift_update
     Turrets and their gunners: blarg_turret_update
     Robosquawkers: update_robosquawker_beam
     The jet of the hero: its exhaust and its display: draw_target_mark
     The jet of the hero: weapons and flight: update_fighter_jet_gun_and_aim */
#include "enums/ground_type.h"
#include "common.h"
#include "enums/game_mode.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_group_flags.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/ship_pickup_and_rocket.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/shared_levels.h"
#include "data/level_13.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/system/stub.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/l13_gemlik/qwark_starfighter_and_forcefield.h"
#include "overlays/l13_gemlik/moby_group_switches.h"
#include "overlays/l13_gemlik/joint_particle.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/ui/help.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/pad.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/music.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/voice.h"
#include "structs/radar.h"
#include "structs/level_file.h"
#include "enums/occlusion.h"
#include "pvars/gemlik.h"
#include "pvars/spatial_trigger.h"
#include "overlays/shared/frame_counts.h"

extern Hero g_hero;

extern PadState g_controller_state;
extern char g_screen_extent[];
extern int pad_held;
extern char voice_pool[];
/* [1] is g_frame_time_sq, the next variable. */
extern float g_frame_time MACRO_ADDR;
extern int gemlik_frame_count MACRO_ADDR;
extern Moby *gemlik_mobys MACRO_ADDR; /* umbris_mobys */
extern char moby_volume_trigger_missing_volume_format[];

/* ---- Volume trigger ---- */

/* Volume trigger: switches mobys, and groups of mobys, when the hero comes into a cuboid and when they leave it. -1 in
   a list or a state leaves that one out. The four of Gemlik only set their own state and command. Turning doors
   watch the state of two of them; nothing found reads the other two. */
typedef struct VolumeTriggerVars {
    s32 cuboid; /* 0x00 -1: it deletes itself */
    s32 mobys[4]; /* 0x04 */
    s32 groups[4]; /* 0x14 */
    s8 moby_states_in[4]; /* 0x24 Moby.state that they get when they come in */
    s8 moby_states_out[4]; /* 0x28 and when they leave */
    s8 group_states_in[4]; /* 0x2C */
    s8 group_states_out[4]; /* 0x30 */
    s8 own_state_in; /* 0x34 */
    s8 own_state_out; /* 0x35 */
    s8 own_command_in; /* 0x36 */
    s8 own_command_out; /* 0x37 */
    s8 hero_is_in; /* 0x38 */
} VolumeTriggerVars;

/* KEPT: two ifs for the state, here and in process_blarg_gunner_hits, or they become one test. */
#define SWITCH_MOBY(i, states)                                 \
    {                                                          \
        int number = vars->mobys[i];                           \
        if (number != -1) {                                    \
            Moby *switched = &gemlik_mobys[number];            \
            if (switched != 0) {                               \
                u8 state = switched->state;                    \
                if (state != MOBY_FREE) {                      \
                    if (state != MOBY_DELETED) {               \
                        if (vars->states[i] != -1) {           \
                            switched->state = vars->states[i]; \
                        }                                      \
                    }                                          \
                }                                              \
            }                                                  \
        }                                                      \
    }
#define SWITCH_GROUP(i, states)                                \
    if (vars->groups[i] != -1 && vars->states[i] != -1) {      \
        set_moby_list_state(vars->groups[i], vars->states[i]); \
    }

/* Update of a volume trigger: see VolumeTriggerVars. */
void moby_volume_trigger_update(Moby *moby) {
    VolumeTriggerVars *vars = (VolumeTriggerVars *)moby->pvars;
    if (vars->cuboid == -1) {
        STUB_printf(moby_volume_trigger_missing_volume_format, (s16)moby->save_id);
        DeleteMoby(moby);
        return;
    }
    if (is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid) != 0) {
        if (vars->hero_is_in == 0) {
            SWITCH_MOBY(0, moby_states_in)
            SWITCH_GROUP(0, group_states_in)
            SWITCH_MOBY(1, moby_states_in)
            SWITCH_GROUP(1, group_states_in)
            SWITCH_MOBY(2, moby_states_in)
            SWITCH_GROUP(2, group_states_in)
            SWITCH_MOBY(3, moby_states_in)
            SWITCH_GROUP(3, group_states_in)
            if (vars->own_state_in != -1) {
                moby->state = vars->own_state_in;
            }
            if (vars->own_command_in != -1) {
                moby->command = vars->own_command_in;
            }
            vars->hero_is_in = 1;
        }
    } else {
        if (vars->hero_is_in == 1) {
            SWITCH_MOBY(0, moby_states_out)
            SWITCH_GROUP(0, group_states_out)
            SWITCH_MOBY(1, moby_states_out)
            SWITCH_GROUP(1, group_states_out)
            SWITCH_MOBY(2, moby_states_out)
            SWITCH_GROUP(2, group_states_out)
            SWITCH_MOBY(3, moby_states_out)
            SWITCH_GROUP(3, group_states_out)
            if (vars->own_state_out != -1) {
                moby->state = vars->own_state_out;
            }
            if (vars->own_command_out != -1) {
                moby->command = vars->own_command_out;
            }
            vars->hero_is_in = 0;
        }
    }
}

/* ---- Lifts ---- */

extern void get_lift_camera_pose(Moby *moby, Vec4 *pos, Vec4 *rot);

extern int truncate_float_to_s32(float);
/* KEPT: g_frame_time_sq with its full address. Further down it is read through the gp. */
extern float g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern Vec4 gemlik_camera_pos[]; /* CameraSystem.pos, and rot after it */

typedef struct LiftVars {
    u8 pad_00[32]; /* its blocks: only `ride` is set, by the level */
    MobyRide ride; /* 0x20 */
    f32 top; /* 0x60 Moby.pos.z of the stops */
    f32 bottom; /* 0x64 */
    f32 speed; /* 0x68 per frame */
    s32 sound; /* 0x6C -1 none */
    f32 camera_blend; /* 0x70 0 to 1, from the camera of the game to the one of the ride */
    f32 camera_blend_speed; /* 0x74 */
    f32 pulse; /* 0x78 an angle, for the glow */
    u8 hero_left; /* 0x7C since its last ride: only then it takes them again */
} LiftVars;

enum LiftState {
    LIFT_SETS_UP = 0,
    LIFT_TAKES_CAMERA = 1,
    LIFT_GOES_UP = 2,
    LIFT_GOES_DOWN = 3,
    LIFT_WAITS_AT_TOP = 4,
    LIFT_WAITS_AT_BOTTOM = 5,
    LIFT_ARRIVED_AT_TOP = 6, /* until the hero gets off */
    LIFT_ARRIVED_AT_BOTTOM = 7
};
/* In all these states and commands an odd number from 3 on is for the way down, an even one for the way up. */
#define GOES_DOWN(state) ((state) >= LIFT_GOES_UP && ((state) & 1))

/* Moby.command of the lift: while it takes the camera, the state that comes next; then one of these. */
#define LIFT_WITHOUT_HERO 0
#define LIFT_WITH_HERO 1

/* The hero stands on the lift, not in the air. */
#define HERO_ON_LIFT(hero, moby) ((hero)->ground_moby == (moby) && (hero)->air_frames.s == 0)

/* Update of both kinds of lift. When the hero stands on its middle it takes the camera over in about a second
   and goes to the other end. While it waits it glows in pulses. It comes without them when they stand on the
   other floor, 5 to 32 m away. */
void gemlik_lift_update(Moby *moby) {
    LiftVars *vars = (LiftVars *)moby->pvars;
    Vec4 delta;
    Vec4 old_rot;
    Vec4 from; /* where the camera is, seen from its goal; in the ride its place */
    Vec4 goal; /* the place of the camera; in the ride its angles */
    Vec4 goal_rot;

    FastVecScale(&delta, &moby->pos, -1.0f);
    qcopy(&old_rot, &moby->rot);
    switch (moby->state) {
        case LIFT_SETS_UP:
            vars->pulse = random_angle_radians();
            vars->sound = -1;
            moby->state = LIFT_GOES_DOWN;
            break;
        case LIFT_TAKES_CAMERA: {
            float old_blend = vars->camera_blend;
            ApproachWithVelocity(&vars->camera_blend, 1.0f, &vars->camera_blend_speed, g_frame_time_sq_r * 4.0f,
                                 g_frame_time_sq_r * 4.0f, g_frame_time * 4.0f);
            if (vars->camera_blend < 1.0f) {
                float left = (1.0f - vars->camera_blend) / (1.0f - old_blend);
                CameraSystem *camera;
                get_lift_camera_pose(moby, &goal, &goal_rot);
                FastVecSub(&from, gemlik_camera_pos, &goal);
                camera = (CameraSystem *)((char *)gemlik_camera_pos - 0x140);
                FastVecScale(&from, &from, left);
                FastVecAdd(&goal, &goal, &from);
                goal_rot.f[1] = FastAddRots(FastSubRots(camera->rot.f[1], goal_rot.f[1]) * left, goal_rot.f[1]);
                goal_rot.f[2] = FastAddRots(FastSubRots(camera->rot.f[2], goal_rot.f[2]) * left, goal_rot.f[2]);
                set_camera_position(&goal);
                set_camera_rotation(&goal_rot);
            } else {
                u8 next = moby->command;
                moby->command = LIFT_WITH_HERO;
                moby->state = next;
            }
            break;
        }
        case LIFT_GOES_UP:
        case LIFT_GOES_DOWN: {
            float target;
            if (!voice_is_playing(moby, vars->sound)) {
                vars->sound = Moby_PlaySound(0, 4, moby);
            }
            if (moby->command != LIFT_WITHOUT_HERO) {
                get_lift_camera_pose(moby, &from, &goal);
                set_camera_position(&from);
                set_camera_rotation(&goal);
            }
            if (moby->state == LIFT_GOES_UP) {
                target = vars->top;
            } else {
                target = vars->bottom;
            }
            ApproachWithVelocity(&moby->pos.z, target, &vars->speed, g_frame_time_sq_r * 8.0f, g_frame_time_sq_r * 8.0f,
                                 g_frame_time * 40.0f);
            if (absolute_float(moby->pos.z - target) == 0.0f) {
                if (moby->state == LIFT_GOES_UP) {
                    moby->state = LIFT_ARRIVED_AT_TOP;
                } else {
                    moby->state = LIFT_ARRIVED_AT_BOTTOM;
                }
                if (moby->command != LIFT_WITHOUT_HERO) {
                    HeroEnterMoveState(HERO_STATE_IDLE, 0);
                    pose_camera_end(1);
                }
            }
            break;
        }
        case LIFT_ARRIVED_AT_TOP:
        case LIFT_ARRIVED_AT_BOTTOM: {
            Hero *hero;
            if (voice_is_playing(moby, vars->sound)) {
                Sound_StopSlot(vars->sound);
                vars->sound = -1;
            }
            hero = &g_hero;
            if (HERO_ON_LIFT(hero, moby) && !(vec_distance_xy(&hero->motion.pos, &moby->pos) > 0.5f)) {
                break;
            }
            if (moby->state == LIFT_ARRIVED_AT_BOTTOM) {
                vars->hero_left = 0;
                moby->state = LIFT_WAITS_AT_BOTTOM;
            } else {
                vars->hero_left = 0;
                moby->state = LIFT_WAITS_AT_TOP;
            }
            break;
        }
        case LIFT_WAITS_AT_TOP:
        case LIFT_WAITS_AT_BOTTOM: {
            int light;
            Hero *hero;
            vars->pulse = FastAddRots(vars->pulse, g_frame_time * DEG(360));
            light = truncate_float_to_s32((FastSin(vars->pulse) * 4.0f - 3.0f) * 128.0f);
            if (light > 128) {
                light = 128;
            } else if (light < 32) {
                light = 32;
            }
            moby->glow_color = 0x80000000 | (light << 16) | (light << 8) | light;
            hero = &g_hero;
            if (hero->ground_moby != moby || hero->air_frames.s != 0 ||
                vec_distance_xy(&hero->motion.pos, &moby->pos) > 1.1f) {
                vars->hero_left = 1;
            }
            if (vars->hero_left != 0) {
                Hero *hero_2 = &g_hero;
                if (HERO_ON_LIFT(hero_2, moby) && vec_distance_xy(&hero_2->motion.pos, &moby->pos) < 0.5f) {
                    moby->glow_color = 0x80208020; /* green */
                    if (moby->state == LIFT_WAITS_AT_BOTTOM) {
                        moby->command = LIFT_GOES_UP;
                    } else {
                        moby->command = LIFT_GOES_DOWN;
                    }
                    moby->state = LIFT_TAKES_CAMERA;
                    HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
                    pose_camera_start(gemlik_camera_pos, gemlik_camera_pos + 1, 1, 0, 0);
                    vars->camera_blend = 0.0f;
                    break;
                }
            }
            if (moby->state == LIFT_WAITS_AT_TOP) {
                float dist = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                float height = absolute_float(g_hero.ground_z.f - vars->bottom);
                if (height < 2.0f && dist < 32.0f && dist > 5.0f) {
                    moby->command = LIFT_WITHOUT_HERO;
                    moby->state = LIFT_GOES_DOWN;
                    vars->speed = -(g_frame_time * 5.0f);
                }
            } else if (moby->state == LIFT_WAITS_AT_BOTTOM) {
                float dist = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                float height = absolute_float(g_hero.ground_z.f - vars->top);
                if (height < 2.0f && dist < 32.0f && dist > 5.0f) {
                    moby->command = LIFT_WITHOUT_HERO;
                    moby->state = LIFT_GOES_UP;
                    vars->speed = g_frame_time * 5.0f;
                }
            }
            break;
        }
    }
    FastVecAdd(&delta, &delta, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &delta, &old_rot, &moby->rot);
}

/* The camera of a ride: beside the lift, on its left when it goes up and on its right when it goes down, level and
   turned to the hero. */
void get_lift_camera_pose(Moby *moby, Vec4 *pos, Vec4 *rot) {
    float side = moby->rot.z;
    float dist = 2.5f;
    float height = 1.5f;
    Hero *hero;
    if (GOES_DOWN(moby->command) || GOES_DOWN(moby->state)) {
        side = FastSubRots(side, DEG(90));
    } else {
        side = FastAddRots(side, DEG(90));
    }
    if (moby->oclass == MOBY_CLASS_ELEVATOR_21) {
        dist = 2.0f;
        height = 1.2f;
    }
    pos->f[0] = FastCos(side) * dist;
    pos->f[1] = FastSin(side) * dist;
    pos->f[2] = height;
    FastVecAdd(pos, pos, &moby->pos);
    clear_vector(rot);
    hero = &g_hero;
    rot->f[2] = fast_atan2(hero->motion.body_center.f[0] - pos->f[0], hero->motion.body_center.f[1] - pos->f[1]);
    *(int *)&rot->f[1] = 0;
}

/* ---- Turrets and their gunners ---- */

/* Blarg turret (MOBY_CLASS_BLARG_TURRET) */
typedef struct BlargTurretVars {
    TargetLock lock; /* 0x00; its moby is the hero when nothing else is near */
    s32 area; /* 0x50 cuboid: it only fires at a hero who is in it, -1 at any place */
    f32 rest_yaw; /* 0x54 */
    u8 pad_58[4];
    Moby *gunner; /* 0x5C 0 when he is gone */
    f32 turn_speed; /* 0x60 */
    f32 end_timer; /* 0x64 frames until it explodes, once the gunner is gone */
    f32 shot_range; /* 0x68 8 m at first, up to 20 m while it goes on firing */
    f32 turn_limit; /* 0x6C degrees to each side of rest_yaw */
    Manip gunner_scale; /* 0x70 */
} BlargTurretVars;

enum BlargTurretState { TURRET_STARTS = 0, TURRET_RESTS = 1, TURRET_FIRES = 3, TURRET_EXPLODES = 4, TURRET_ENDS = 5 };

/* Blarg gunner (MOBY_CLASS_BLARG_GUNNER), who sits in a turret */
typedef struct BlargGunnerVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    Moby *turret; /* 0x70 */
} BlargGunnerVars;

enum BlargGunnerState { GUNNER_STARTS = 0, GUNNER_FIGHTS = 1, GUNNER_DIES = 2 };

#define TURRET_FIRE_RANGE 20.0f
#define TURRET_KEEP_RANGE 22.0f /* while it fires */

extern void update_blarg_turret_target_and_state(Moby *moby);
extern Moby *spawn_blarg_gunner(Moby *turret);
extern void fire_blarg_turret_projectile(Moby *moby);

/* spawn_explosion with the class number before one more of the floats */

#define GUNNER_IS_GONE(gunner)                                                                       \
    ((gunner) == 0 || (gunner)->oclass != MOBY_CLASS_BLARG_GUNNER || (gunner)->state == MOBY_FREE || \
     (gunner)->state == MOBY_DELETED || (gunner)->state == GUNNER_DIES)
#define TURN_TURRET(goal, max_speed)                                                           \
    SteerAngleWithVelocity(&moby->rot.z, goal, &vars->turn_speed, g_frame_time_sq_r *DEG(720), \
                           g_frame_time_sq_r *DEG(720), g_frame_time *(max_speed))

/* Update of a Blarg turret. It turns to its target within 90 degrees of where it was placed and fires all the time
   while the target is near. Only its gunner can be hurt: when he dies it explodes. */
void blarg_turret_update(Moby *moby) {
    BlargTurretVars *vars = (void *)moby->pvars;
    Moby *target;
    Moby *gunner;
    float yaw;

    update_blarg_turret_target_and_state(moby);
    target = vars->lock.moby;
    if (vars->gunner != 0 && vars->gunner->oclass == MOBY_CLASS_BLARG_GUNNER && *(s8 *)&vars->gunner->state >= 0) {
        apply_big_head_cheat(vars->gunner, 1, &vars->gunner_scale, 2.7f);
    }
    switch (moby->state) {
        case TURRET_STARTS:
            moby->scale = moby->pclass->scale * 1.5f;
            vars->gunner = spawn_blarg_gunner(moby);
            vars->rest_yaw = moby->rot.z;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, 10);
            }
            moby->state = TURRET_RESTS;
            break;
        case TURRET_RESTS:
            yaw = FastDiffRots(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), vars->rest_yaw);
            if (yaw < DEG(90) && vec_distance_xy(&moby->pos, &target->pos) < TURRET_FIRE_RANGE &&
                (vars->area == -1 || is_point_in_cuboid(&g_hero.motion.body_center, vars->area) != 0)) {
                vars->shot_range = 8.0f;
                if (moby->next_seq != 1) {
                    int frame = random_int_between(0, 3);
                    MobyBlendAnimation(moby, 1, frame, random_int_between(7, 13));
                }
                moby->state = TURRET_FIRES;
            }
            TURN_TURRET(vars->rest_yaw, DEG(720));
            if (GUNNER_IS_GONE(vars->gunner)) {
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, random_int_between(7, 13));
                }
                vars->end_timer = 1.0f;
                moby->state = TURRET_ENDS;
            }
            break;
        case TURRET_FIRES:
            yaw = FastDiffRots(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), vars->rest_yaw);
            if (yaw >= DEG(90) || vec_distance_xy(&moby->pos, &target->pos) > TURRET_KEEP_RANGE ||
                (vars->area != -1 && is_point_in_cuboid(&g_hero.motion.body_center, vars->area) == 0)) {
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, random_int_between(7, 13));
                }
                moby->state = TURRET_RESTS;
            } else {
                float limit;
                ApproachValue(&vars->shot_range, 20.0f, g_frame_time * 6.0f);
                yaw = FastSubRots(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), vars->rest_yaw);
                limit = vars->turn_limit * DEG_TO_RAD;
                if (limit < yaw) {
                    yaw = limit;
                } else if (yaw < -limit) {
                    yaw = -limit;
                }
                yaw = FastAddRots(yaw, vars->rest_yaw);
                TURN_TURRET(yaw, DEG(720));
                fire_blarg_turret_projectile(moby);
                if (GUNNER_IS_GONE(vars->gunner)) {
                    if (moby->next_seq != 0) {
                        MobyBlendAnimation(moby, 0, 0, random_int_between(7, 13));
                    }
                    vars->end_timer = 1.0f;
                    moby->state = TURRET_ENDS;
                }
            }
            break;
        case TURRET_EXPLODES: {
            Vec4A way;
            random_vector(&way.x, 0.5f, 1.0f);
            SetDeathBits(moby, 0, -1);
            spawn_explosion(moby, &way, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1, -1,
                            0);
            DeleteMoby(moby);
            return;
        }
        case TURRET_ENDS:
            TURN_TURRET(vars->rest_yaw, DEG(1440));
            vars->end_timer -= 1.0f;
            if (vars->end_timer <= 0.0f) {
                moby->state = TURRET_EXPLODES;
            }
            break;
    }
    gunner = vars->gunner;
    if (gunner != 0 && gunner->oclass == MOBY_CLASS_BLARG_GUNNER && gunner->state != MOBY_FREE &&
        gunner->state != MOBY_DELETED) {
        /* he turns with it */
        qcopy(&gunner->rot, &moby->rot);
        (*(Vec4A *)&gunner->rot_row0) = (*(Vec4A *)&moby->rot_row0);
        (*(Vec4A *)&gunner->rot_row1) = (*(Vec4A *)&moby->rot_row1);
        (*(Vec4A *)&gunner->rot_row2) = (*(Vec4A *)&moby->rot_row2);
    } else {
        vars->gunner = 0;
    }
}

extern int l13_blarg_turret_fire_interval_frames SDATA(l13_blarg_turret_fire_interval_frames);
extern float gemlik_turret_shot_speed SDATA(gemlik_turret_shot_speed);

/* Every second frame fires a shot where the turret points, 40 m per second. It is off by up to 2.5 degrees at 20 m, and
   by more the nearer the target is: up to 7.5 degrees. */
void fire_blarg_turret_projectile(Moby *moby) {
    float pos[4];
    float velocity[4];
    BlargTurretVars *vars;
    float dist, spread, yaw;
    vars = (BlargTurretVars *)moby->pvars;
    if (gemlik_frame_count % l13_blarg_turret_fire_interval_frames == 0) {
        moby_point_position(moby, 0, pos);
        dist = vec_distance_xy(&moby->pos, &vars->lock.moby->pos);
        spread = (20.0f - dist) / 20.0f * 5.0f + 2.5f;
        yaw = FastAddRots(random_float_between(-spread, spread) * DEG_TO_RAD, moby->rot.z);
        velocity[0] = FastCos(yaw) * (gemlik_turret_shot_speed * g_frame_time);
        velocity[1] = FastSin(yaw) * (gemlik_turret_shot_speed * g_frame_time);
        velocity[2] = 0;
        FastVecAdd(pos, pos, velocity);
        spawn_gemlik_projectile(vars->shot_range, pos, velocity, moby);
    }
}

/* Finds the target of a turret: the hero, or a decoy that is nearer. Other code can end the turret by its command:
   from 4 on it becomes the state. */
void update_blarg_turret_target_and_state(Moby *moby) {
    BlargTurretVars *vars = (BlargTurretVars *)moby->pvars;
    float range;
    if (moby->state == TURRET_FIRES) {
        range = TURRET_KEEP_RANGE;
    } else {
        range = TURRET_FIRE_RANGE;
    }
    FindNearestTargetMoby(moby, range, vars);
    /* KEPT: the pointers as numbers, or the hero is read earlier. */
    if (*(int *)&vars->lock.moby == 0) {
        *(int *)&vars->lock.moby = *(int *)&g_hero.moby;
    }
    if (moby->command >= TURRET_EXPLODES) {
        moby->state = moby->command;
    }
}

/* Makes the gunner of a turret: he stands where it does, and he is as much too big as it is. 0 when there is no room
   for a moby. */
Moby *spawn_blarg_gunner(Moby *turret) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_BLARG_GUNNER);
    if (moby) {
        BlargGunnerVars *vars = (BlargGunnerVars *)moby->pvars;
        vars->turret = turret;
        vars->blocks.info = &vars->info;
        vars->blocks.color = (u8 *)&vars->fade;
        moby->update_dist = turret->update_dist;
        moby->draw_dist = vars->turret->draw_dist;
        moby->visible = 1;
        moby->flags |= MOBY_HAS_BLOCKS;
        moby->state = GUNNER_STARTS;
        moby->command = 0;
        qcopy(&moby->pos, &vars->turret->pos);
        moby->scale = moby->pclass->scale * turret->scale / turret->pclass->scale;
        vars->info.health = 1.0f;
        vars->info.max_health = 1;
        vars->info.weight = 0;
        vars->info.wrench_sound = 1;
        vars->info.radius = 3;
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
        vars->info.aim_height = 0.9f;
#else
        vars->info.aim_height = 0.7f; /* later versions: weapons aim a little lower */
#endif
        moby_build_matrix(moby);
        copy_hero_light(moby);
    }
    return moby;
}

/* Takes the hits of a gunner. The turret shields him: a hit with HIT_STRONG from the front, up to 95
   degrees off, does nothing. He blinks red for a hit; when his health is gone he dies, and the turret explodes. */
void process_blarg_gunner_hits(Moby *moby, BlargGunnerVars *vars) {
    MobyTargetInfo *info = &vars->info;
    HitMessage *hit;
    int result;
    int response;
    if (moby->state != GUNNER_DIES) {
        hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        response = ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
        if (hit != 0) {
            if (hit->flags & HIT_STRONG) {
                Moby *source = (Moby *)hit->source;
                if (source == 0) {
                    *(int *)&hit->damage = 0;
                    result = HIT_RESULT_NONE;
                } else {
                    float off = FastDiffRots(fast_atan2(source->pos.x - moby->pos.x, source->pos.y - moby->pos.y),
                                             ((BlargTurretVars *)vars->turret->pvars)->rest_yaw);
                    if (off < DEG(95)) {
                        *(int *)&hit->damage = 0;
                        result = HIT_RESULT_NONE;
                    }
                }
            }
        }
        switch (response) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                *(int *)&info->health = 0;
                break;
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
        }
        if (result >= HIT_RESULT_HIT) {
            float damage = hit->damage;
            float health = info->health;
            if (health <= damage) {
                Moby *turret;
                *(int *)&info->health = 0;
                moby->flags &= ~MOBY_IS_TARGET;
                turret = vars->turret;
                if (turret != 0) {
                    if (turret->oclass == MOBY_CLASS_BLARG_TURRET) {
                        u8 state = turret->state;
                        if (state != MOBY_FREE) {
                            if (state != MOBY_DELETED) {
                                turret->state = TURRET_EXPLODES;
                            }
                        }
                    }
                }
                SetDeathBits(moby, 0, -1);
                vars->fade.color[0] = 120;
                StartColorFade(moby, &vars->fade);
                if (moby->next_seq != 3) {
                    MobyBlendAnimation(moby, 3, 1, 0);
                }
                moby->state = GUNNER_DIES;
            } else {
                info->health = health - damage;
                vars->fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->fade);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
}

/* Animations (Moby.seq). */
#define GUNNER_ANIM_WAITS 0
#define GUNNER_ANIM_FIDGETS 1
#define GUNNER_ANIM_FIRES 2

/* Update of a gunner: he fires (animation 2) while his turret does, and else sits there, one time in seven with
   animation 1. When he is dead he blows up at the end of his animation. */
void blarg_gunner_update(Moby *moby) {
    BlargGunnerVars *vars = (BlargGunnerVars *)moby->pvars;
    float way[4];
    float pos[4];
    switch (moby->state) {
        case GUNNER_STARTS:
            vars->info.wrench_sound = 1;
            moby->state = GUNNER_FIGHTS;
            vars->info.look_height = 6;
            vars->info.look_range = 8;
            break;
        case GUNNER_FIGHTS:
            if (vars->turret->state == TURRET_FIRES) {
                if (moby->next_seq != GUNNER_ANIM_FIRES) {
                    int frame = random_int_between(0, 3);
                    int blend = random_int_between(7, 12);
                    MobyBlendAnimation(moby, GUNNER_ANIM_FIRES, frame, blend);
                }
            } else {
                if (moby->next_seq >= 2 || (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    if (!random_integer_below(7)) {
                        if (moby->next_seq != GUNNER_ANIM_FIDGETS) {
                            MobyBlendAnimation(moby, GUNNER_ANIM_FIDGETS, 0, random_int_between(7, 13));
                        }
                    } else {
                        if (moby->next_seq != GUNNER_ANIM_WAITS) {
                            MobyBlendAnimation(moby, GUNNER_ANIM_WAITS, 0, random_int_between(7, 13));
                        }
                    }
                    moby->anim_speed = random_float_between(0.8f, 1.2f);
                }
            }
            process_blarg_gunner_hits(moby, vars);
            break;
        case GUNNER_DIES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                FastVecSub(way, gemlik_camera_pos, &moby->pos);
                moby_point_position(moby, 0, pos);
                spawn_explosion(moby, way, pos, 0.0f, 0.0f, 20, 9, 32, 10.0f, 7.0f, 20.0f, 2.0f, -1, 40.0f, 0, 1, -1,
                                0);
                DeleteMoby(moby);
            }
            break;
    }
}

/* ---- Robosquawkers ---- */

/* Robosquawker (MOBY_CLASS_ROBOSQUAWKER), a robot bird */
typedef struct RobosquawkerVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    SuckRecord suck; /* 0x060 the Suck Cannon can take it */
    ColorFade fade; /* 0x110 */
    Knockback knock; /* 0x120 of a hit, or of its jump */
    MobyWalk walk; /* 0x180 */
    Vec4 home; /* 0x1D0 where it was placed; w: normal_range */
    Vec4 goal; /* 0x1E0 of its flight */
    f32 turn_velocity; /* 0x1F0 */
    f32 side_angle; /* 0x1F4 how far beside its target it runs, now on one side and now on the other */
    f32 side_degrees; /* 0x1F8 the same in degrees; the level gives 30 */
    f32 range; /* 0x1FC how far it sees now */
    f32 alert_range; /* 0x200 while alert_timer runs */
    f32 speed; /* 0x204 4 m per second */
    s16 unk_208; /* 0x208 a timer that nothing reads */
    s16 kind; /* 0x20A SQUAWKER_KIND_* */
    s32 wait_timer; /* 0x20C */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    s32 side_timer; /* 0x210 */
#else
    s16 side_timer; /* 0x210 until it runs on the other side */
    s16 unk_212; /* 0x212 only written, in SQUAWKER_FOLLOWS */
#endif
    s16 alert_timer; /* 0x214 it sees further after a Taunter called it */
    s16 follow_range; /* 0x216 */
    Moby *leader; /* 0x218 of SQUAWKER_FOLLOWS, nothing found sets it */
    s32 area_path; /* 0x21C in gemlik_paths: it walks inside of this ring, -1 none */
    s32 fly_path; /* 0x220 in gemlik_paths, -1: it flies around its home */
    s32 fly_point; /* 0x224 */
    void *beam; /* 0x228 the ray below it while it flies, 0 none */
    s32 target_area; /* 0x22C cuboid: it sees nothing outside of it, -1 none */
    Manip size; /* 0x230 */
} RobosquawkerVars;
typedef char robosquawker_vars_size[(sizeof(RobosquawkerVars) == 624) ? 1 : -1];

/* RobosquawkerVars.kind */
enum RobosquawkerKind {
    SQUAWKER_KIND_FLIES = 0, /* starts in the air, and goes up again when the hero is far away */
    SQUAWKER_KIND_WALKS = 1, /* starts on the ground */
    SQUAWKER_KIND_IN_CROWD = 2 /* the same, and some go away when the frames take too long */
};

/* Moby.state */
enum RobosquawkerState {
    SQUAWKER_STARTS = 0,
    SQUAWKER_STANDS = 1,
    SQUAWKER_IS_STARTLED = 2, /* turns its back to the target, until that is near enough */
    SQUAWKER_CHASES = 3,
    SQUAWKER_PECKS = 4,
    SQUAWKER_GOES_HOME = 5,
    SQUAWKER_IS_THROWN = 6, /* by a hit */
    SQUAWKER_IS_CARRIED = 7, /* by the Suck Cannon */
    SQUAWKER_STATE_8 = 8, /* nothing sets this one, SQUAWKER_WAITS_TO_JUMP and SQUAWKER_FOLLOWS */
    SQUAWKER_WAITS_TO_JUMP = 10,
    SQUAWKER_JUMPS = 11,
    SQUAWKER_IS_STUCK = 12, /* on its way home */
    SQUAWKER_FOLLOWS = 13,
    SQUAWKER_HOVERS = 14,
    SQUAWKER_FLIES = 15, /* to a random place near its home */
    SQUAWKER_TAKES_OFF = 16,
    SQUAWKER_DROPS = 17, /* from the air, to attack */
    SQUAWKER_FLIES_PATH = 18,
    SQUAWKER_DIES = 99
};

/* Moby.command, which set_group_command gives to its whole group */
enum RobosquawkerCommand { SQUAWKER_NO_COMMAND = 0, SQUAWKER_ATTACK = 1, SQUAWKER_JUMP = 2 };

/* Its animations */
enum RobosquawkerAnim {
    SQUAWKER_ANIM_FLY = 0,
    SQUAWKER_ANIM_LAND = 2,
    SQUAWKER_ANIM_STAND = 3,
    SQUAWKER_ANIM_LOOK = 4,
    SQUAWKER_ANIM_RUN = 5,
    SQUAWKER_ANIM_PECK = 6,
    SQUAWKER_ANIM_THROWN = 9 /* 2 of them */
};

/* Keeps a ray of light under a Robosquawker while it is drawn. */
void update_robosquawker_beam(Moby *moby, RobosquawkerVars *vars) {
    float size = 0.2f;
    void **beam = &vars->beam;
    if (moby->visible) {
        if (!*beam) {
            *beam = spawn_joint_ray_particle(moby, 0, 0x80808080, size, size, 0x10808080, 0.8f, 25);
        }
    } else if (*beam) {
        KillPart(*beam);
        *beam = 0;
    }
}

/* Takes that ray away. */
void release_robosquawker_beam(RobosquawkerVars *vars) {
    if (vars->beam != 0) {
        KillPart(vars->beam);
        vars->beam = 0;
    }
}

extern float g_frame_time_sq SDATA(g_frame_time_sq);

/* Lets a Robosquawker fall to the ground, or lifts it out of the ground a little each frame. */
void update_robosquawker_ground_height(Moby *moby, RobosquawkerVars *vars) {
    float ground = probe_ground_height(&moby->pos, 0, 0.5f);
    float z = moby->pos.z;
    if (ground < z + 0.3f) {
        float fall = vars->knock.velocity.f[2] - g_frame_time_sq * 9.8f;
        vars->knock.velocity.f[2] = fall;
        moby->pos.z = moby->pos.z + fall;
        if (moby->pos.z < ground) {
            moby->pos.z = ground;
        }
    } else if (z < ground) {
        moby->pos.z = z + g_frame_time_sq * 9.8f;
        qzero(&vars->knock.velocity);
    } else {
        qzero(&vars->knock.velocity);
    }
}

/* KEPT: other argument types, its result is used here. */
extern int MoveMobyWithCollision_v(void *, void *, float, float, float, int) __asm__("func_L00_00259868");

extern int gemlik_game_mode MACRO_ADDR;
extern int robosquawker_explosion_slots[] MACRO_ADDR;
extern Moby *gemlik_updated_mobys MACRO_ADDR;
/* The part of a frame that the drawing and the processor took: 1 is a whole frame. */
extern float gemlik_draw_frame_load MACRO_ADDR;
extern float gemlik_cpu_frame_load MACRO_ADDR;
extern float robosquawker_knockback_lift SDATA(robosquawker_knockback_lift);
extern float robosquawker_knockback_speed SDATA(robosquawker_knockback_speed);
extern float robosquawker_jump_speed SDATA(robosquawker_jump_speed);
extern float robosquawker_jump_gravity SDATA(robosquawker_jump_gravity);
extern unsigned char robosquawker_suck_anims[16] SDATA(robosquawker_suck_anims); /* its SuckRecord.anims */

typedef struct {
    float f[4];
} PlainVec __attribute__((aligned(16)));

/* Blends to an animation, if it does not play yet. */
#define PLAY_ANIM(anim, frame, ticks)                   \
    if (moby->next_seq != (anim)) {                     \
        MobyBlendAnimation(moby, (anim), frame, ticks); \
    }

/* Runs beside its target from now on: on which side is random. */
#define PICK_SIDE()                                     \
    if (random_integer_below(256) & 1) {                \
        vars->side_degrees = -vars->side_degrees;       \
    }                                                   \
    vars->side_angle = vars->side_degrees * DEG_TO_RAD; \
    vars->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f))

#define ALERT_GROUP(command)                     \
    if (moby->group != MOBY_NO_GROUP) {          \
        set_group_command(moby->group, command); \
    }

/* A decoy of the Morph-o-Ray: it is pecked at from further away. */
#define TARGET_IS_CHICKEN                                                                                          \
    (target.moby != 0 && target.moby->oclass == MOBY_CLASS_MORPHORAY_CHICKEN && target.moby->state != MOBY_FREE && \
     target.moby->state != MOBY_DELETED)

/* Update of a Robosquawker. It waits in the air or on the ground, drops down or starts to run when a target comes
   within its range, and pecks it for 1 damage. A hit, or one that attacks, alerts its whole group. One hit kills.
   When it dies it flies away and blows up. */
void robosquawker_update(Moby *moby) {
    RobosquawkerVars *vars;
    PlainVec old_pos;
    TargetLock target;
    PlainVec way; /* also the push of a hit */
    PlainVec place; /* where it goes */
    PlainVec from_home; /* from its home to the target */
    int result;
    float damage;
    float yaw;
    float speed;
    float time;
    HitMessage *hit;
    Moby *target_moby;

    vars = (RobosquawkerVars *)moby->pvars;
    apply_big_head_cheat(moby, 0, &vars->size, 2.5f);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, gemlik_camera_pos) < 28.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 22;
        }
    }
    if (gemlik_game_mode == GAME_MODE_CUTSCENE) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    moby->collision = moby->pclass->collision;
    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    FindNearestTargetMoby(moby, vars->range + 4.0f, &target);
    target_moby = target.moby;
    if (target_moby == 0 ||
        (vars->alert_timer == 0 && vars->target_area != -1 && is_point_in_cuboid(&target, vars->target_area) == 0)) {
        target.moby = 0;
        target_moby = 0;
        qzero(&target);
    }
    qcopy(&old_pos, &moby->pos);
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(240);
    }
    vars->info.taunter = 0;
    FastDecTimer(&vars->unk_208);
    if (moby->state != SQUAWKER_STARTS) {
        if (FastDecTimer(&vars->alert_timer) != 0) {
            vars->range = vars->home.f[3];
        } else {
            vars->range = vars->alert_range;
        }
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info.health, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    FastDecTimer(&vars->info.hurt_timer);
    /* after a hit it cannot be hurt for the first quarter of a second */
    if (vars->info.hurt_timer < scale_ticks(45) && hit != 0 && moby->state != SQUAWKER_DIES) {
        if (((Moby *)hit->source)->oclass >= MOBY_CLASS_PYROCITOR &&
            ((Moby *)hit->source)->oclass <= MOBY_CLASS_TESLA_CLAW && vars->info.hurt_timer != 0) {
            /* these two go on hitting: only the first one counts */
            hit->damage = 0.0f;
        }
        ALERT_GROUP(SQUAWKER_ATTACK);
        if (hit->damage != 0.0f) {
            yaw = fast_atan2(moby->pos.x - target.pos.f[0], moby->pos.y - target.pos.f[1]);
            vars->knock.height = 0.5f;
            vars->knock.radius = 514;
            vars->info.health -= hit->damage;
            vars->knock.gravity = 0.0055f;
            vars->knock.drag = 0.0011f;
            vars->knock.speed = robosquawker_knockback_speed * g_frame_time;
            vars->knock.rise_speed = robosquawker_knockback_lift * g_frame_time;
            vars->knock.flags = 9;
            vars->knock.unk_3D = 0;
            if (vars->info.health <= 0.0f) {
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.speed = g_frame_time * 10.0f;
                vars->knock.rise_speed = g_frame_time * 5.5f;
                way = *(PlainVec *)&hit->push;
                split_hit_push(&way, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, (rand() & 1) + SQUAWKER_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 11.0f;
                vars->knock.land_anim_time = 18.0f;
                moby->state = SQUAWKER_DIES;
                release_robosquawker_beam(vars);
                vars->fade.color[0] = 120;
                StartColorFade(moby, &vars->fade);
                if (absolute_float(g_hero.motion.pos.f[2] - 248.0f) < 4.0f) {
                    /* the hero is within 4 m of height 248, the floor of the last six of them: as with
                       Hero.quick_drops */
                    SetDeathBits(moby, 512, -1);
                } else {
                    SetDeathBits(moby, 0, -1);
                }
            } else {
                way = *(PlainVec *)&hit->push;
                split_hit_push(&way, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, (rand() & 1) + SQUAWKER_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                moby->state = SQUAWKER_IS_THROWN;
                release_robosquawker_beam(vars);
                vars->fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->fade);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    switch (moby->state) {
        /* Once: its home is where the level puts it. It stands there, or hovers 6 above it. */
        case SQUAWKER_STARTS:
            qcopy(&vars->home, &moby->pos);
            vars->home.f[3] = vars->range;
            if (vars->kind != SQUAWKER_KIND_FLIES) {
                moby->state = SQUAWKER_STANDS;
                PLAY_ANIM(SQUAWKER_ANIM_STAND, 0, 0);
            } else {
                moby->state = SQUAWKER_HOVERS;
                moby->pos.z += 6.0f;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, 0);
            }
            vars->alert_timer = 0;
            vars->unk_208 = 0;
            vars->info.wrench_sound = 0;
            vars->info.health = 1.0f;
            vars->info.max_health = 1;
            vars->info.look_range = 8;
            vars->info.look_height = 4;
            MoveCtl_Init(&vars->walk);
            vars->walk.radius = 909;
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.max_speed = vars->speed * g_frame_time;
            vars->walk.flags |= WALK_NOT_ON_MOBYS | WALK_INTO_WATER;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            vars->suck.anims = robosquawker_suck_anims;
            if (vars->fly_path != -1) {
                vars->fly_point = select_point_index_by_distance(&moby->pos, gemlik_paths[vars->fly_path], 0.0f);
            }
            break;
        /* In the air. Drops when a target is near or the group attacks. Else it goes on along its path, or from time
           to time to another place near its home. It only drops where there is ground. */
        case SQUAWKER_HOVERS: {
            float ground;

            update_robosquawker_beam(moby, vars);
            FastVecSub(&way, &target, &moby->pos);
            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            /* 1 or less: there is no ground below */
            if (ground > 1.0f && vector_length_xy(&way) < vars->range + 4.0f &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 10.0f && random_integer_below(19) == 0) {
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_DROPS;
                release_robosquawker_beam(vars);
            } else if (ground > 1.0f && moby->command == SQUAWKER_ATTACK && random_integer_below(4) == 0) {
                PICK_SIDE();
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                release_robosquawker_beam(vars);
                moby->state = SQUAWKER_DROPS;
                clear_vector(&vars->info.velocity);
                moby->command = SQUAWKER_NO_COMMAND;
            } else if (vars->fly_path != -1) {
                LevelPath *path;

                path = (LevelPath *)gemlik_paths[vars->fly_path];
                if (fast_vec_dist(&moby->pos, &path->points[vars->fly_point]) < 0.25f) {
                    vars->fly_point += 1;
                    if (vars->fly_point >= path->count) {
                        vars->fly_point = 0;
                    }
                }
                qcopy(&vars->goal, &path->points[vars->fly_point]);
                moby->state = SQUAWKER_FLIES_PATH;
            } else if (fast_dec_timer(&vars->wait_timer) != 0) {
                int i;

                vars->wait_timer = scale_ticks(random_int_between(40, 120));
                /* a place 5 to 7 m above its home and up to 4 m beside it, with ground below */
                for (i = 0; i < 10; i++) {
                    float dist;
                    float angle;

                    dist = random_float_between(0.0f, 4.0f);
                    angle = random_angle_radians();
                    place.f[0] = FastCos(angle) * dist;
                    place.f[1] = FastSin(angle) * dist;
                    place.f[2] = 0.0f;
                    place.f[2] = random_float_between(5.0f, 7.0f);
                    FastVecAdd(&vars->goal, &place, &vars->home);
                    if (probe_ground_height(&vars->goal, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f) >
                        1.0f) {
                        break;
                    }
                }
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_FLIES;
            }
            break;
        }
        /* Flies to `goal`, slower on the last metre, and hovers there. */
        case SQUAWKER_FLIES: {
            float yaw_to_place;

            yaw_to_place = fast_atan2(vars->goal.f[0] - moby->pos.x, vars->goal.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.03f, 0.6f, 0.09f);
            speed = FastVecLength(&vars->info.velocity);
            moby->anim_speed = speed * 20.0f + 1.0f;
            FastVecSub(&vars->info.velocity, &vars->goal, &moby->pos);
            if (FastVecLength(&vars->info.velocity) > 1.0f) {
                ApproachValue(&speed, g_frame_time * 4.0f, (&g_frame_time)[1] * 6.0f);
            } else {
                ApproachValue(&speed, g_frame_time, (&g_frame_time)[1] * 8.0f);
            }
            ClampVectorLength(&vars->info.velocity, speed);
            FastVecAdd(&way, &vars->info.velocity, &moby->pos);
            /* it stops at a wall, and looks for another place */
            if (coll_sphere(&way, 1.2f, 0, moby) != 0) {
                clear_vector(&vars->info.velocity);
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_HOVERS;
            } else {
                qcopy(&moby->pos, &way);
            }
            if (fast_vec_dist(&moby->pos, &vars->goal) < speed || speed == 0.0f) {
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_HOVERS;
            }
            update_robosquawker_beam(moby, vars);
            break;
        }
        /* Flies along its path from point to point. At each point it looks for a target, as in SQUAWKER_HOVERS. */
        case SQUAWKER_FLIES_PATH: {
            LevelPath *path;
            float yaw_to_place;
            float left;

            path = (LevelPath *)gemlik_paths[vars->fly_path];
            yaw_to_place = fast_atan2(vars->goal.f[0] - moby->pos.x, vars->goal.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.018f, 0.8f, 0.09f);
            FastVecSub(&vars->info.velocity, &vars->goal, &moby->pos);
            ClampVectorLength(&vars->info.velocity, g_frame_time * 4.0f);
            FastVecAdd(&way, &vars->info.velocity, &moby->pos);
            moby->anim_speed = FastVecLength(&vars->info.velocity) * 20.0f + 1.0f;
            if (coll_sphere(&way, 1.2f, 0, moby) != 0) {
                /* something is in the way: a place near its home, as in SQUAWKER_HOVERS */
                int i;

                vars->wait_timer = scale_ticks(120);
                for (i = 0; i < 10; i++) {
                    float dist;
                    float angle;

                    dist = random_float_between(0.0f, 3.0f);
                    angle = random_angle_radians();
                    place.f[0] = FastCos(angle) * dist;
                    place.f[1] = FastSin(angle) * dist;
                    place.f[2] = 0.0f;
                    place.f[2] = random_float_between(5.0f, 7.0f);
                    FastVecAdd(&vars->goal, &place, &vars->home);
                    if (probe_ground_height(&vars->goal, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f) >
                        1.0f) {
                        break;
                    }
                }
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_FLIES;
            } else {
                qcopy(&moby->pos, &way);
            }
            left = fast_vec_dist(&moby->pos, &vars->goal);
            if (left < FastVecLength(&vars->info.velocity)) {
                float ground;

                vars->fly_point += 1;
                if (vars->fly_point >= path->count) {
                    vars->fly_point = 0;
                }
                qcopy(&vars->goal, &path->points[vars->fly_point]);
                vars->goal.f[2] = vars->goal.f[2] + random_float_between(-0.2f, 0.2f);
                ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
                /* BUG: `place` is not the way to the target here. It was never set, unless it
                   hit something in this frame. */
                if (ground > 1.0f && vector_length_xy(&place) < vars->range + 4.0f &&
                    absolute_float(moby->pos.z - target.pos.f[2]) < 10.0f && random_integer_below(19) == 0) {
                    PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                    qzero(&vars->info.velocity);
                    moby->state = SQUAWKER_DROPS;
                    release_robosquawker_beam(vars);
                } else if (ground > 1.0f && moby->command == SQUAWKER_ATTACK && random_integer_below(4) == 0) {
                    PICK_SIDE();
                    PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                    release_robosquawker_beam(vars);
                    qzero(&vars->info.velocity);
                    moby->state = SQUAWKER_DROPS;
                    clear_vector(&vars->info.velocity);
                    moby->command = SQUAWKER_NO_COMMAND;
                }
            }
            update_robosquawker_beam(moby, vars);
            break;
        }
        /* Falls, lands and starts to run at the target. */
        case SQUAWKER_DROPS: {
            float ground;

            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            ApproachValue(&vars->info.velocity.z, -(g_frame_time * 8.0f), (&g_frame_time)[1] * 10.8f);
            MoveMobyWithCollision_v(moby, &vars->info.velocity, 0.6f, 0.5f, 0.0f, 0);
            /* the animation starts 45 frames before it lands */
            if (moby->next_seq != SQUAWKER_ANIM_LAND &&
                moby->pos.z - ground <= g_frame_time * 8.0f * scale_frames(45.0f) &&
                moby->next_seq != SQUAWKER_ANIM_LAND) {
                MobyBlendAnimation(moby, SQUAWKER_ANIM_LAND, 0, scale_ticks(5));
            }
            if (moby->pos.z <= ground) {
                moby->pos.z = ground;
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                clear_vector(&vars->info.velocity);
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            break;
        }
        /* Flies up to 6 above the ground, then hovers. */
        case SQUAWKER_TAKES_OFF: {
            float ground;

            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            if (moby->pos.z - ground < 3.0f) {
                ApproachValue(&vars->info.velocity.z, g_frame_time * 8.0f, (&g_frame_time)[1] * 10.8f);
            } else {
                ApproachValue(&vars->info.velocity.z, g_frame_time, (&g_frame_time)[1] * 10.8f);
            }
            MoveMobyWithCollision_v(moby, &vars->info.velocity, 0.6f, 0.5f, 0.0f, 0);
            moby->anim_speed = 6.0f - (moby->pos.z - ground) / 6.0f * 5.0f;
            if (ground + 6.0f <= moby->pos.z) {
                moby->pos.z = ground + 6.0f;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_HOVERS;
                clear_vector(&vars->info.velocity);
            }
            update_robosquawker_beam(moby, vars);
            break;
        }
        /* On the ground. A near target startles it; it joins the attack of its group; a flier takes off when the
           target is far away. */
        case SQUAWKER_STANDS:
            FastVecSub(&way, &target, &moby->pos);
            if (FastVecLength(&way) < vars->range + 4.0f && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                moby->state = SQUAWKER_IS_STARTLED;
                PLAY_ANIM(SQUAWKER_ANIM_LOOK, 0, scale_ticks(3));
            } else if (moby->command == SQUAWKER_ATTACK && random_integer_below(19) == 0) {
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                moby->command = SQUAWKER_NO_COMMAND;
            } else if (FastVecLength(&way) > vars->range + 6.0f && vars->kind == SQUAWKER_KIND_FLIES) {
                qzero(&vars->info.velocity);
                moby->state = SQUAWKER_TAKES_OFF;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
            }
            update_robosquawker_ground_height(moby, vars);
            break;
        /* As standing, but the target has to come closer. */
        case SQUAWKER_STATE_8:
            FastVecSub(&way, &target, &moby->pos);
            if (FastVecLength(&way) < vars->range - 4.0f && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                moby->state = SQUAWKER_IS_STARTLED;
                moby->pos.z += 1.0f;
                PLAY_ANIM(SQUAWKER_ANIM_LOOK, 0, scale_ticks(3));
            }
            break;
        /* Turns to its home, and jumps there when the target is near that home or the group jumps. */
        case SQUAWKER_WAITS_TO_JUMP: {
            float yaw_to_place;

            yaw_to_place = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            FastVecSub(&way, &target, &vars->home);
            if ((FastVecLength(&way) < vars->range && absolute_float(vars->home.f[2] - target.pos.f[2]) < 8.0f) ||
                moby->command == SQUAWKER_JUMP) {
                ALERT_GROUP(SQUAWKER_JUMP);
                PLAY_ANIM((rand() & 1) + SQUAWKER_ANIM_THROWN, 0, scale_ticks(3));
                vars->knock.drag = 0.0f;
                vars->knock.gravity = robosquawker_jump_gravity;
                vars->knock.speed = robosquawker_jump_speed * g_frame_time;
                vars->knock.rise_speed = get_jump_rise_speed(
                    &moby->pos, &vars->home, &time, robosquawker_jump_speed * g_frame_time, -robosquawker_jump_gravity);
                vars->knock.flags = KNOCK_NO_TURN | 8 | 1; /* what 8 and 1 do is not known */
                vars->knock.unk_3D = 0;
                InitKnockback(moby, &vars->knock, moby->rot.z, (rand() & 1) + SQUAWKER_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                update_robosquawker_beam(moby, vars);
                moby->state = SQUAWKER_JUMPS;
            }
            break;
        }
        /* In the air. Runs at the target when it lands, and is removed when it falls below 5. */
        case SQUAWKER_JUMPS:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                release_robosquawker_beam(vars);
                qzero(&vars->knock);
                moby->state = SQUAWKER_CHASES;
                PICK_SIDE();
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 8, scale_ticks(3));
                return;
            } else if (moby->pos.z < 5.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* By chance it soon alerts the group and runs at the target. Otherwise it keeps standing. */
        case SQUAWKER_IS_STARTLED: {
            float yaw_away;

            yaw_away = fast_atan2(moby->pos.x - target.pos.f[0], moby->pos.y - target.pos.f[1]);
            MobySpringTurn(moby, yaw_away, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            FastVecSub(&way, &target, &moby->pos);
            if (FastVecLength(&way) < vars->range && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                ALERT_GROUP(SQUAWKER_ATTACK);
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                moby->command = SQUAWKER_NO_COMMAND;
            } else if (moby->command == SQUAWKER_ATTACK && random_integer_below(19) == 0) {
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                moby->command = SQUAWKER_NO_COMMAND;
            }
            if (moby->next_seq == SQUAWKER_ANIM_LOOK && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, SQUAWKER_ANIM_STAND, 0, scale_ticks(3));
            }
            update_robosquawker_ground_height(moby, vars);
            break;
        }
        /* Runs at the target, or along its path to it, a bit to one side. It pecks when it is near enough. It goes
           home when the target is far from there and the group does not attack. */
        case SQUAWKER_CHASES: {
            float steepness;
            int walked;
            float yaw_to_place;
            float dist;

            steepness = absolute_float(moby->pos.z - target.pos.f[2]);
            steepness = steepness / vec_distance_xy(&moby->pos, &target);
            if (vars->area_path != -1) {
                select_list_point_toward_target(moby, gemlik_paths[vars->area_path], &target, &place);
            } else {
                qcopy(&place, &target);
            }
            yaw_to_place = fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y) + vars->side_angle;
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            way.f[0] = FastCos(moby->rot.z) * 2.0f;
            way.f[1] = FastSin(moby->rot.z) * 2.0f;
            way.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &way, &place, 1.0f);
            if (FastDecTimer(&vars->side_timer) != 0) {
                vars->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                vars->side_angle = -vars->side_angle;
            }
            FastVecSub(&from_home, &target, &vars->home);
            dist = vec_distance_xy(&moby->pos, &target);
            if ((dist < 1.5f || (TARGET_IS_CHICKEN && dist < 2.3f)) && !(walked & WALK_BLOCKED)) {
                moby->state = SQUAWKER_PECKS;
                PLAY_ANIM(SQUAWKER_ANIM_PECK, 0, scale_ticks(3));
            } else {
                /* it does not go up or down to a target that is more above it than away */
                if (steepness > 1.0f || (walked & WALK_BLOCKED)) {
                    moby->pos.x = old_pos.f[0];
                    moby->pos.y = old_pos.f[1];
                }
                if (FastVecLength(&from_home) < vars->range + 4.0f &&
                    absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f) {
                    ALERT_GROUP(SQUAWKER_ATTACK);
                } else if (moby->command != SQUAWKER_ATTACK) {
                    moby->state = SQUAWKER_GOES_HOME;
                }
            }
            moby->command = SQUAWKER_NO_COMMAND;
            update_robosquawker_ground_height(moby, vars);
            break;
        }
        /* Pecks until the target is more than 1.5 away, then runs again. */
        case SQUAWKER_PECKS: {
            float yaw_to_target;
            int pecking;
            float frame;
            float height_off;
            float dist;
            float off;
            float ground;

            yaw_to_target = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_target, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            pecking = moby->seq == moby->next_seq;
            frame = get_moby_anim_frame(moby);
            height_off = absolute_float(moby->pos.z - target.pos.f[2]);
            dist = vec_distance_xy(&moby->pos, &target);
            off = FastDiffRots(fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y), moby->rot.z);
            /* its beak comes down in frame 13 */
            if (pecking && absolute_float(frame - 13.0f) < 0.2f && height_off < 1.5f &&
                (dist < 2.0f || (TARGET_IS_CHICKEN && dist < 2.6f)) && off < DEG(15)) {
                way.f[0] = FastCos(moby->rot.z) * 0.2f;
                way.f[1] = FastSin(moby->rot.z) * 0.2f;
                way.f[2] = 0.0f;
                qcopy(&place, &target);
                place.f[2] += 0.75f;
                if (target_moby != 0) {
                    PostHitMessage(target_moby, (int)moby, HIT_HURTS_HERO, &place, &way, 1.0f);
                }
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && vec_distance_xy(&moby->pos, &target) > 1.5f) {
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            vars->walk.fall_speed -= (&g_frame_time)[1] * 9.8f;
            moby->pos.z += vars->walk.fall_speed;
            if (moby->pos.z < ground) {
                vars->walk.fall_speed = 0.0f;
                moby->pos.z = ground;
            }
            update_robosquawker_ground_height(moby, vars);
            break;
        }
        /* Runs home and stands there. Attacks again when the target comes near that home, or when the group attacks. */
        case SQUAWKER_GOES_HOME: {
            int walked;
            float yaw_to_place;

            if (vars->area_path != -1) {
                select_list_point_toward_target(moby, gemlik_paths[vars->area_path], &vars->home, &place);
            } else {
                qcopy(&place, &vars->home);
            }
            yaw_to_place = fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            way.f[0] = FastCos(moby->rot.z) * 2.0f;
            way.f[1] = FastSin(moby->rot.z) * 2.0f;
            way.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &way, &place, 1.0f);
            if (vec_distance_xy(&moby->pos, &vars->home) < 2.0f) {
                moby->state = SQUAWKER_STANDS;
                PLAY_ANIM(SQUAWKER_ANIM_STAND, 0, scale_ticks(3));
            }
            FastVecSub(&from_home, &target, &vars->home);
            if (FastVecLength(&from_home) < vars->range) {
                ALERT_GROUP(SQUAWKER_ATTACK);
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            } else if (moby->command == SQUAWKER_ATTACK) {
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            } else if (walked & WALK_BLOCKED) {
                moby->pos.x = old_pos.f[0];
                moby->pos.y = old_pos.f[1];
                moby->state = SQUAWKER_IS_STUCK;
                PLAY_ANIM(SQUAWKER_ANIM_LOOK, 0, scale_ticks(3));
            }
            update_robosquawker_ground_height(moby, vars);
            moby->command = SQUAWKER_NO_COMMAND;
            break;
        }
        /* Thrown by a hit that did not kill. Runs at the target when it lands. */
        case SQUAWKER_IS_THROWN:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                qzero(&vars->knock);
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                return;
            } else if (moby->pos.z < 5.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* The Suck Cannon has it. When that is over it hovers. */
        case SQUAWKER_IS_CARRIED:
            release_robosquawker_beam(vars);
            if (CarriedMobyUpdate(moby, &vars->knock) != 0) {
                moby->state = SQUAWKER_HOVERS;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, 0);
                vars->suck.state = SUCK_FREE;
            }
            break;
        /* Thrown by the hit that killed it. It blows up when that is over. */
        case SQUAWKER_DIES: {
            int ticks;

            moby->flags &= ~MOBY_IS_TARGET;
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_LOST | KNOCK_ANIM_ENDED)) {
                clear_vector(&way);
                ticks = (int)((float)scale_ticks(1) * 60.0f);
                /* no more than three explosions in a second */
                if (reserve_expired_frame_slot(robosquawker_explosion_slots, 3, ticks) >= 0) {
                    spawn_small_explosion(moby, &moby->pos, 4, 0.5f, 13.0f);
                }
                DeleteMoby(moby);
                return;
            } else if (moby->pos.z < 0.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
        }
        /* Tries to go home. Pecks a target that is near, goes on when the way is free, and now and then takes off. */
        case SQUAWKER_IS_STUCK: {
            float steepness;
            int walked;
            float yaw_to_place;

            steepness = absolute_float(moby->pos.z - target.pos.f[2]);
            steepness = steepness / vec_distance_xy(&moby->pos, &target);
            if (vars->area_path != -1) {
                select_list_point_toward_target(moby, gemlik_paths[vars->area_path], &vars->home, &place);
            } else {
                qcopy(&place, &vars->home);
            }
            yaw_to_place = fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            way.f[0] = FastCos(moby->rot.z) * 2.0f;
            way.f[1] = FastSin(moby->rot.z) * 2.0f;
            way.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &way, &place, 1.0f);
            FastVecSub(&from_home, &target, &vars->home);
            if (vec_distance_xy(&moby->pos, &target) < 1.5f && steepness <= 1.0f) {
                moby->state = SQUAWKER_PECKS;
                PLAY_ANIM(SQUAWKER_ANIM_PECK, 0, scale_ticks(3));
            } else if (steepness <= 1.0f && !(walked & WALK_BLOCKED)) {
                moby->state = SQUAWKER_GOES_HOME;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            } else {
                if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    int anim;

                    anim = SQUAWKER_ANIM_LOOK;
                    random_integer_below(4); /* its number is not used */
                    if (random_integer_below(4) != 0) {
                        anim = SQUAWKER_ANIM_STAND;
                    }
                    MobyBlendAnimation(moby, anim, 0, scale_ticks(3));
                }
                if (random_integer_below(99) == 0) {
                    qzero(&vars->info.velocity);
                    moby->state = SQUAWKER_TAKES_OFF;
                    PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            moby->command = SQUAWKER_NO_COMMAND;
            break;
        }
        /* Runs straight on, until it is too far from its leader. Then it goes home. */
        case SQUAWKER_FOLLOWS: {
            Moby *other;
            float ground;

            if (moby->seq != SQUAWKER_ANIM_RUN && moby->next_seq != SQUAWKER_ANIM_RUN) {
                MobyBlendAnimation(moby, SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            vars->unk_212 = 1;
            way.f[0] = FastCos(moby->rot.z) * (vars->speed * g_frame_time);
            way.f[1] = FastSin(moby->rot.z) * (vars->speed * g_frame_time);
            way.f[2] = 0.0f;
            FastVecAdd(&place, &moby->pos, &way);
            for (other = gemlik_updated_mobys; other != 0; other = other->next) {
                if (other == moby) {
                    continue;
                }
                if (*(s8 *)&other->state < 0) {
                    continue;
                }
                if (other->oclass != MOBY_CLASS_RATCHET && other->oclass != MOBY_CLASS_ROBOSQUAWKER) {
                    continue;
                }
                if (vec_distance_xy(&place, &other->pos) < 2.0f) {
                    /* it keeps 2 m away from the hero and the others */
                    float z;
                    float side;
                    float turn;

                    z = moby->pos.z;
                    side = fast_atan2(other->pos.x - moby->pos.x, other->pos.y - moby->pos.y);
                    side = FastSubRots(moby->rot.z, side);
                    turn = g_frame_time * DEG(90);
                    if (!(side > 0.0f)) {
                        turn = -turn;
                    }
                    moby->rot.z = FastAddRots(moby->rot.z, turn);
                    FastVecSub(&place, &moby->pos, &other->pos);
                    vec_scale_to_length(&place, &place, 2.0f);
                    FastVecAdd(&place, &place, &other->pos);
                    place.f[2] = z;
                }
            }
            qcopy(&moby->pos, &place);
            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            vars->walk.fall_speed -= (&g_frame_time)[1] * 9.8f;
            moby->pos.z += vars->walk.fall_speed;
            if (moby->pos.z < ground) {
                vars->walk.fall_speed = 0.0f;
                moby->pos.z = ground;
            }
            if (vars->leader == 0 || vec_distance_xy(&moby->pos, &vars->leader->pos) > IntToFloat(vars->follow_range)) {
                moby->state = SQUAWKER_GOES_HOME;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            moby->command = SQUAWKER_NO_COMMAND;
            break;
        }
    }
    StepColorFade(moby, &vars->fade);
    if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
        moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
        DeleteMoby(moby);
        return;
    }
    /* When the frames take too long, those of a crowd that nobody sees go away, while three or more of the
       group are left. */
    if (vars->kind == SQUAWKER_KIND_IN_CROWD) {
        if (gemlik_draw_frame_load > 0.98f || gemlik_cpu_frame_load > 0.98f) {
            if (random_integer_below(29) == 0 && moby->visible == 0) {
                int others;

                others = rand() % 3;
                if (moby->group != MOBY_NO_GROUP) {
                    others = count_active_moby_group_members(moby->group, -1);
                }
                if (others >= 3) {
                    DeleteMoby(moby);
                }
            }
        }
    }
}

/* ---- The jet of the hero: its exhaust and its display ---- */

/* Pictures of the display, as numbers for GetEffectTex */
#define RADAR_TEXTURE 40 /* and the next one, over it; counted from FighterJetVars.effect_texture. The icons follow. */
#define LOCK_TEXTURE 55
#define SIGHT_TEXTURE 17 /* and the next one */
#define SIGHT_DOT_TEXTURE 8

/* The radar */
#define RADAR_X 432
#define RADAR_BOTTOM 80 /* its middle is this far above the lower edge of the picture */
#define RADAR_RADIUS 46.0f
#define RADAR_FADE 8.0f /* the icons fade in this part of the edge */

/* Radar icons: rows of l13_fighter_jet_radar_icon_definitions */
enum RadarIcon { RADAR_TARGET = 0, RADAR_ENEMY = 1, RADAR_CRATE = 2 };

/* Colours are alpha, blue, green, red. */
#define RADAR_GREY 0x75808080
#define RADAR_ORANGE 0x75004080
#define RADAR_YELLOW 0x75007080
#define RED_RING 0x500000FF
#define GREEN_RING 0xFF00FF00
#define SIGHT_GREEN 0xFF20FF20
#define ROCKET_LEFT_COLOR 0x50008F00
#define ROCKET_USED_COLOR 0x20004F00

/* The sizes of the picture are in 16ths of a pixel, from the middle of the GS's own 4096 pixels. */
#define TO_PIXELS 0.0625f

/* The mark on a target: one corner of the ring, drawn four times, each a quarter turn further. */
void draw_target_mark(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, float x, float y,
                      float size, float angle) {
    int texture;
    float width;
    texture = GetEffectTex(LOCK_TEXTURE);
    width = size * 20.0f;
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
}

typedef int u128 __attribute__((mode(TI)));

/* Kinds of sparks: their colours, life and size */
extern short gemlik_jet_first_flame;
extern short gemlik_jet_second_flame;
extern short gemlik_jet_third_flame;
extern short gemlik_jet_side_flame;
extern short gemlik_jet_last_flame;

#define EXHAUST_JOINT 1 /* and 2 */

/* One spark that flies backwards from `pos`: 6 to 7 m per second, and up to `more` faster at full speed. */
#define EXHAUST_SPARK(pos, more, kind)                                                                \
    velocity[0] = -((random_float_between(6.0f, 7.0f) + vars->boost * (more)) * g_frame_time) * size; \
    spawn_spark_on_moby_particle(moby, pos, velocity, &kind, 1)

/* The fire of the two engines. The faster the jet flies the longer it is, and above half of the boost there are
   five more sparks at each engine. */
void spawn_fighter_jet_joint_particles(Moby *moby, FighterJetVars *vars) {
    float velocity[4];
    float pos[4];
    float pos_1[4];
    float pos_2[4];
    float pos_3[4];
    float size;
    int i;

    for (i = EXHAUST_JOINT; i < EXHAUST_JOINT + 2; i++) {
        *(u128 *)velocity = 0;
        size = vars->speed / (g_frame_time * 24.0f);
        if (size > 1.0f) {
            size = 1.0f;
        } else if (size < 0.35f) {
            size = 0.35f;
        }
        moby_point_position(moby, i, pos);
        pos[3] = 0;
        qcopy(pos_1, pos);
        qcopy(pos_2, pos);
        qcopy(pos_3, pos);
        add_random_offset_to_vector_xyz(pos_1, vars->boost * 0.02f + 0.02f);
        add_random_offset_to_vector_xyz(pos_2, vars->boost * 0.02f + 0.02f);
        add_random_offset_to_vector_xyz(pos_3, vars->boost * 0.01f + 0.02f);
        EXHAUST_SPARK(pos_1, 2.0f, gemlik_jet_first_flame);
        EXHAUST_SPARK(pos_2, 3.0f, gemlik_jet_second_flame);
        EXHAUST_SPARK(pos_3, 4.0f, gemlik_jet_third_flame);
        if (vars->boost > 0.5f) {
            add_random_offset_to_vector_xyz(pos_1, vars->boost * 0.02f + 0.01f);
            add_random_offset_to_vector_xyz(pos_2, vars->boost * 0.02f + 0.01f);
            add_random_offset_to_vector_xyz(pos_3, vars->boost * 0.01f + 0.01f);
            EXHAUST_SPARK(pos_1, 2.0f, gemlik_jet_first_flame);
            EXHAUST_SPARK(pos_2, 3.0f, gemlik_jet_second_flame);
            EXHAUST_SPARK(pos_3, 4.0f, gemlik_jet_third_flame);
            EXHAUST_SPARK(pos_1, 2.0f, gemlik_jet_side_flame);
            EXHAUST_SPARK(pos, 3.0f, gemlik_jet_last_flame);
        }
    }
}

extern int frame_size; /* the height of the picture in pixels */

extern RadarIconPicture l13_fighter_jet_radar_icon_definitions[];

/* Draws the icon of a moby on the radar, which turns with the camera: up is where that looks. 14 m are one pixel. */
void draw_fighter_jet_radar_icon(float *camera_rot, char *camera_pos, Moby *moby, int icon, long color,
                                 int effect_texture) {
    float turn[4];
    float matrix[16];
    float way[4];
    float pos[4];
    float length;
    int x, y;
    RadarIconPicture *picture;

    qzero(turn);
    turn[2] = camera_rot[2];
    turn[2] = FastSubRots(DEG(90), turn[2]);
    euler_to_matrix(matrix, turn);
    FastVecSub(way, &moby->pos, camera_pos);
    way[2] = 0.0f;
    transform_vector(pos, way, matrix);
    FastVecScale(pos, pos, 1.0f / 14.0f);
    length = FastVecLength(pos);
    x = truncate_float_to_s32(pos[0]);
    y = truncate_float_to_s32(-pos[1]);
    if (length < RADAR_RADIUS) {
        if (length > RADAR_RADIUS - RADAR_FADE) {
            float alpha;
            length = RADAR_RADIUS - length;
            alpha = IntToFloat(((unsigned long)color >> 24) & 0xFF) * length;
            color &= 0xFFFFFF;
            color = (truncate_float_to_s32(alpha * (1.0f / RADAR_FADE)) << 24) | color;
        }
        picture = &l13_fighter_jet_radar_icon_definitions[icon];
        y -= RADAR_BOTTOM;
        y += frame_size;
        x += RADAR_X;
        DrawTexturedQuad(x - picture->x, y - picture->y, picture->width, picture->height, picture->u, picture->v,
                         picture->width, picture->height, color,
                         GetEffectTex(effect_texture + RADAR_TEXTURE + picture->texture));
    }
}

extern float gemlik_camera_lateral_axis[]; /* CameraSystem.matrix[1], the side axis: of length 1 */
extern char fighter_jet_target_marker_vertices[];
extern char gemlik_camera_matrix[]; /* CameraSystem.matrix */
extern short l13_fighter_jet_offscreen_arrow_vertices;

/* Draws a ring that turns round a target on the screen. */
#define DRAW_TARGET_RING(points, color, size, turns)                                \
    {                                                                               \
        float x = (above[0] - screen[4]) * TO_PIXELS;                               \
        float y = (above[1] - screen[5]) * TO_PIXELS;                               \
        float angle = normalize_angle(IntToFloat(gemlik_frame_count) / 20.0f);      \
        draw_turned_shape_2d(points, 30, 0xFFFFF3, color, x, y, size, turns angle); \
    }

/* Goes through all mobys. Finds the target nearest to the sight, draws crates, rockets, mines and enemies on the radar
   and rings round the enemies, and counts what must be shot down in targets_left: in this level only the starfighter.
   When that is out of the picture an arrow points to it, unless it is within 45 degrees of the way of the jet; then it
   gets rings all the same. `lock` is the target to keep, `skipped` one not to take. The names of the classes say how
   this function treats them; some belong to the flights of other levels. The rows for the starfighter, its weak spot,
   shield, rockets and mines are in pvars/gemlik.h. */
int select_fighter_jet_target_and_draw_indicators(Moby *jet, FighterJetVars *vars, char *camera_pos, float *camera_rot,
                                                  float unused_0, float unused_1, float unused_2, Moby *lock,
                                                  Moby *skipped) {
    float above[4]; /* a place on the screen, in 16ths of a pixel */
    float matrix[16];
    float arrow[4];
    int x_on_screen, y_on_screen, edge_x, edge_y;
    Moby *moby;
    Moby *target;
    int best;
    int *screen;
    int dx, dy, reach, sight_dist;
    float arrow_angle, dist, yaw_error, pitch_error, error, wave;
    char *ring;

    moby = gemlik_updated_mobys;
    target = 0;
    best = 0x7FFFFFFF;
    vars->targets_left = 0;
    while (moby != 0) {
        ring = fighter_jet_target_marker_vertices;
        screen = (int *)g_screen_extent;
        if ((moby->flags & MOBY_IS_TARGET) && !(moby->flags & (MOBY_HIDDEN | MOBY_NO_UPDATE)) && moby->visible != 0 &&
            moby != 0 && moby->pclass != 0 && moby->pclass->type == MOBY_TYPE_CREATURE) {
            project_world_point_to_screen_pixels(&moby->pos, &x_on_screen, &y_on_screen, 0);
            dx = x_on_screen - vars->aim_x;
            dy = y_on_screen - vars->aim_y;
            if (dx < 0) {
                dx = -dx;
            }
            if (dy < 0) {
                dy = -dy;
            }
            /* how big it is on the screen: from its middle to its edge, and 28 pixels more */
            qcopy(above, gemlik_camera_lateral_axis);
            FastVecScale(above, gemlik_camera_lateral_axis, moby->bsphere.w / 1280.0f);
            FastVecAdd(above, above, &moby->pos);
            project_world_point_to_screen_pixels(above, &edge_x, &edge_y, 0);
            edge_x -= x_on_screen;
            edge_y -= y_on_screen;
            reach = truncate_float_to_s32(square_root(IntToFloat(edge_x * edge_x + edge_y * edge_y))) + 28;
            if (dx < reach && dy < reach) {
                if (lock != 0) {
                    if (moby == lock) {
                        best = 0;
                        target = moby;
                    }
                } else if (moby != skipped) {
                    sight_dist = dx * dx + dy * dy;
                    if (sight_dist < best) {
                        best = sight_dist;
                        target = moby;
                    }
                }
            }
        }
        switch (moby->oclass) {
            case MOBY_CLASS_SHIP_AMMO_PICKUP:
            case MOBY_CLASS_SHIP_CRATE_MISSILES:
                draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_CRATE, RADAR_GREY,
                                            vars->effect_texture);
                break;
            case MOBY_CLASS_SHIP_HEALTH_PICKUP:
            case MOBY_CLASS_SHIP_CRATE_HEALTH:
                draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_CRATE, RADAR_GREY,
                                            vars->effect_texture);
                break;
            case MOBY_CLASS_STARFIGHTER_HOMING_ROCKET:
                draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_ORANGE,
                                            vars->effect_texture);
                break;
            case MOBY_CLASS_STARFIGHTER_MINE:
                draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_YELLOW,
                                            vars->effect_texture);
                break;
            case MOBY_CLASS_UNMARKED_COUNTED_TARGET:
            case MOBY_CLASS_STARFIGHTER_WEAK_SPOT:
            case MOBY_CLASS_PRIORITY_LOCK_TARGET:
            case MOBY_CLASS_MARKED_COUNTED_TARGET:
                project_to_screen(above, &moby->pos);
                if (moby->oclass != MOBY_CLASS_UNMARKED_COUNTED_TARGET) {
                    if (moby->visible != 0) {
                        DRAW_TARGET_RING(ring, RED_RING, 1.0f, +)
                        DRAW_TARGET_RING(ring, RED_RING, 1.3f, -)
                    }
                }
                if (moby->oclass != MOBY_CLASS_STARFIGHTER_WEAK_SPOT) {
                    if (moby->visible == 0) {
                        char *pos = (char *)&moby->pos;
                        int alpha;
                        matrix_from_basis_rows(matrix, gemlik_camera_matrix);
                        FastVecSub(arrow, pos, &g_hero.motion.pos);
                        transform_vector(arrow, arrow, matrix);
                        arrow[0] = -arrow[1];
                        arrow[1] = -arrow[2];
                        arrow[2] = 0.0f;
                        vec_scale_to_length(arrow, arrow, 160.0f);
                        arrow_angle = FastAddRots(fast_atan2(arrow[0], arrow[1]), DEG(90));
                        arrow[0] += 256.0f;
                        arrow[1] += 208.0f;
                        dist = fast_vec_dist(&jet->pos, pos);
                        yaw_error = absolute_float(
                            FastSubRots(fast_atan2(moby->pos.x - jet->pos.x, moby->pos.y - jet->pos.y), vars->rot.z));
                        pitch_error = absolute_float(FastSubRots(
                            -fast_atan2(vec_distance_xy(&jet->pos, pos), moby->pos.z - jet->pos.z), vars->rot.y));
                        error = square_root(yaw_error * yaw_error + pitch_error * pitch_error);
                        /* the arrow blinks faster the nearer the jet points to the target */
                        wave = FastAddRots(vars->arrow_wave, 0.1f / (error / DEG(180)));
                        vars->arrow_wave = wave;
                        alpha = truncate_float_to_s32((FastSin(wave) + 1.4f) * 53.0f);
                        if (yaw_error < DEG(45) && pitch_error < DEG(45)) {
                            DRAW_TARGET_RING(ring, RED_RING, 1.0f, +)
                            DRAW_TARGET_RING(ring, RED_RING, 1.3f, -)
                        } else {
                            draw_turned_shape_2d(&l13_fighter_jet_offscreen_arrow_vertices, 3, 0xFFFFF3,
                                                 (alpha << 24) | 0x8000, arrow[0], arrow[1], 240.0f / dist + 1.5f,
                                                 arrow_angle);
                        }
                    }
                    draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_TARGET, RADAR_GREY,
                                                vars->effect_texture);
                    if (moby->oclass != MOBY_CLASS_STARFIGHTER_WEAK_SPOT) {
                        vars->targets_left = vars->targets_left + 1;
                    }
                }
                break;
            case MOBY_CLASS_STARFIGHTER_ESCORT:
            case MOBY_CLASS_FLAG_GATED_SCREEN_MARKER_TARGET:
                if (!(moby->flags & MOBY_HIDDEN)) {
                    project_to_screen(above, &moby->pos);
                    if (moby->visible != 0) {
                        DRAW_TARGET_RING(fighter_jet_target_marker_vertices, GREEN_RING, 1.0f, -)
                    }
                    draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_GREY,
                                                vars->effect_texture);
                }
                break;
            case MOBY_CLASS_STATE_GATED_MARKED_TARGET:
                if (!(moby->flags & MOBY_HIDDEN) && moby->state >= 2) {
                    project_to_screen(above, &moby->pos);
                    if (moby->visible != 0) {
                        DRAW_TARGET_RING(fighter_jet_target_marker_vertices, GREEN_RING, 1.0f, -)
                    }
                    draw_fighter_jet_radar_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_GREY,
                                                vars->effect_texture);
                }
                break;
            case MOBY_CLASS_EXCLUDED_FROM_RADAR:
            case MOBY_CLASS_RADAR_RENDER_BYPASS:
            case MOBY_CLASS_RADAR_ICON_SUPPRESSED:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_392:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_393:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_394:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_395:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_396:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_399:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_400:
            case MOBY_CLASS_RADAR_DRAW_SUPPRESSED:
            case 1333:
            case 1334:
            case 1335:
            case 1336:
            case 1337:
            case 1338:
                break;
        }
        moby = moby->next;
    }
    return (int)target;
}

extern unsigned char hero_globals_base[];
extern float gemlik_camera_rot[]; /* CameraSystem.rot */

/* Lets go of the target. */
#define DROP_TARGET(vars)      \
    (vars)->locked_target = 0; \
    (vars)->target_class = -1; \
    (vars)->target = 0
#define SHIP_AMMO (hero_globals_base[0x2413]) /* Hero.ship_ammo, in g_hero */

/* Keeps the target of the rockets or looks for a new one, and draws the marks and the radar. It is dropped when it is
   gone or out of the picture, when it leaves the sight (once it is locked: for a second), after lock_ticks frames,
   when no rockets are left, or with Right on the pad, which then looks for another one.
   KEPT: the jumps. */
void update_fighter_jet_target_tracking(Moby *jet, FighterJetVars *vars) {
    Moby *skipped = 0;
    PadState *pad;
    Moby *target;
    Moby *found;
    float camera_rot[4];
    if (!(gemlik_game_mode >= GAME_MODE_MENU && gemlik_game_mode <= GAME_MODE_MESSAGE)) {
        fast_dec_timer(&vars->target_timer);
    }
    if (vars->target_timer != 0 && vars->target != 0 && vars->target->oclass == vars->target_class &&
        vars->target->state != MOBY_FREE && vars->target->state != MOBY_DELETED) {
        pad = &g_controller_state;
        if (vars->target->visible != 0) {
            if (pad->raw_pressed & PAD_RIGHT) {
                goto take;
            }
            if (SHIP_AMMO != 0) {
                goto skip;
            }
        }
    }
    pad = &g_controller_state;
    if (pad->raw_pressed & PAD_RIGHT) {
    take:
        skipped = vars->target;
    }
    DROP_TARGET(vars);
skip:
    qcopy(camera_rot, gemlik_camera_rot);
    found = (Moby *)select_fighter_jet_target_and_draw_indicators(
        jet, vars, (char *)gemlik_camera_rot - 16, camera_rot, DEG(11.25), DEG(11.25), 255.0f, vars->target, skipped);
    if ((found != vars->target && vars->target_timer >= 501) || SHIP_AMMO == 0) {
        DROP_TARGET(vars);
    }
    if (found != 0 &&
        (vars->target == 0 || (vars->target->oclass != MOBY_CLASS_PRIORITY_LOCK_TARGET &&
                               found->oclass == MOBY_CLASS_PRIORITY_LOCK_TARGET)) &&
        SHIP_AMMO != 0) {
        vars->target = found;
        vars->target_class = found->oclass;
        vars->target_timer = vars->lock_ticks;
    }
    if (found != vars->target) {
        vars->lost_timer = vars->lost_timer + 1;
        if (scale_ticks(60) < vars->lost_timer) {
            DROP_TARGET(vars);
        }
    } else {
        vars->lost_timer = 0;
    }
    target = vars->target;
    if (target != 0 && vars->rocket_timer == 0) {
        if (target->oclass != vars->target_class || target->state == MOBY_FREE || target->state == MOBY_DELETED) {
            vars->target = 0;
            vars->target_class = -1;
        }
    }
}

/* draw_target_mark */
extern void draw_target_mark_f(float, float, float, float, unsigned char, unsigned char, unsigned char,
                               unsigned char) __asm__("func_L13_002B9590");

extern char jet_hud_rocket_shape[];
extern int jet_hud_palette_backup[];
extern int *jet_hud_palette SDATA(jet_hud_palette); /* the colours of the health bar */

/* Draws the display (HUD) of the jet: the mark on the target, the rockets that are left, the sight, a warning when a
   tenth of the health is left, the health and the radar. The mark on a target gets smaller while it is being locked,
   then it blinks yellow and red. The health is part of the picture of the radar: its colours after the level of the
   health are made black. */
void draw_fighter_jet_hud(Moby *moby) {
    FighterJetVars *vars = (FighterJetVars *)moby->pvars;
    char *screen;
    Hero *hero;
    Hero *hero_2;
    Hero *hero_3;
    Hero *hero_4;
    int screen_x;
    int screen_y;
    int texture;
    int i;
    unsigned char max_ammo;
    unsigned char alpha;
    int step;
    int x;
    int y;
    int aim_x;
    int aim_y;
    int green;
    int level;
    int low;
    int high;
    int color;
    float part;
    float size;
    float fade;
    float change;
    float size_of_change;

    update_fighter_jet_target_tracking(moby, vars);
    if (vars->target != 0) {
        project_world_point_to_screen_pixels(&vars->target->pos, &screen_x, &screen_y, 0);
        if (vars->target_timer > scale_ticks(500)) {
            part = IntToFloat(vars->target_timer - scale_ticks(500));
            part = part / IntToFloat(scale_ticks(75));
            fade = 2.0f * (1.0f - part);
            size = part * 5.0f + 1.0f;
            if (fade > 1.0f) {
                fade = 1.0f;
            }
            alpha = truncate_float_to_s32(fade * 96.0f);
            draw_target_mark_f(IntToFloat(screen_x), IntToFloat(screen_y), size,
                               normalize_angle(IntToFloat(gemlik_frame_count) / 30.0f), 0, 255, 0, alpha);
            vars->locked_target = 0;
        } else {
            green = 255;
            if ((vars->target_timer / scale_ticks(20)) & 1) {
                green = 0;
            }
            draw_target_mark_f(IntToFloat(screen_x), IntToFloat(screen_y), 1.0f, 0.0f, 255, green, 0, 96);
            vars->locked_target = vars->target;
        }
    }
    /* the rockets, in two columns */
    y = 64;
    x = 24;
    hero = &g_hero;
    max_ammo = hero->ship_ammo_max;
    for (i = 0; i < max_ammo; i++) {
        hero_2 = &g_hero;
        if (i < hero_2->ship_ammo) {
            append_scaled_screen_triangle_strip(jet_hud_rocket_shape, 25, x, y, 0xFFFFF3, ROCKET_LEFT_COLOR, 0.5f);
        } else {
            append_scaled_screen_triangle_strip(jet_hud_rocket_shape, 25, x, y, 0xFFFFF3, ROCKET_USED_COLOR, 0.5f);
        }
        max_ammo = hero_2->ship_ammo_max;
        if (i == max_ammo >> 1) {
            y = 46;
            x += 30;
        }
        y += 18;
    }
    aim_x = vars->aim_x;
    aim_y = vars->aim_y;
    texture = GetEffectTex(SIGHT_TEXTURE);
    append_rotated_sprite_quad(aim_x, aim_y, 40.0f, 40.0f, 0.0f, 63, 63, texture, 0xFFFFF3, SIGHT_GREEN, 0, 0, 0.5f,
                               0.5f);
    append_rotated_sprite_quad(aim_x, aim_y, 40.0f, 40.0f, 0.0f, 63, 63, GetEffectTex(SIGHT_TEXTURE + 1), 0xFFFFF3,
                               SIGHT_GREEN, 0, 0, 0.5f, 0.5f);
    append_rotated_sprite_quad(aim_x, aim_y, 10.0f, 10.0f, 0.0f, 31, 31, GetEffectTex(SIGHT_DOT_TEXTURE), 0xFFFFF3,
                               SIGHT_GREEN, 0, 0, 0.5f, 0.5f);
    hero_3 = &g_hero;
    if (hero_3->ship_hp < hero_3->ship_hp_max / 10.0f && (gemlik_frame_count / 90) & 1) {
        FontPrintCenterSmall(256, 390, 0x80000080L, msg_string(TEXT_SHIP_NEEDS_REPAIR), 100);
    }
    /* the bar follows the health by at most 1 in a frame */
    hero_4 = &g_hero;
    change = hero_4->ship_hp - vars->hp_shown;
    change *= 0.2f;
    size_of_change = absolute_float(change);
    if (size_of_change > 1.0f) {
        change /= size_of_change;
    }
    vars->hp_shown += change;
    level = truncate_float_to_s32(vars->hp_shown * 251.0f / hero_4->ship_hp_max) + 2;
    if (level > 253) {
        level = 253;
    }
    if (level < 2) {
        level = 2;
    }
    low = vars->hp_bar <= level ? vars->hp_bar : level;
    high = vars->hp_bar < level ? level : vars->hp_bar;
    for (step = low; step <= high; step++) {
        /* the GS keeps the colours of a picture with bits 3 and 4 of their number swapped */
        color = (step & 0xE7) | ((step & 0x10) >> 1) | ((step & 8) << 1);
        if (step < level) {
            jet_hud_palette[color] = jet_hud_palette_backup[color];
        } else {
            jet_hud_palette[color] = 0x80000000;
        }
    }
    screen = g_screen_extent;
    DrawTexturedQuad(368, *(int *)(screen + 4) - 144, 128, 128, 0, 0, 128, 128, 0x70808080,
                     GetEffectTex64(vars->effect_texture + RADAR_TEXTURE));
    DrawTexturedQuad(368, *(int *)(screen + 4) - 144, 128, 128, 0, 0, 128, 128, 0x70808080,
                     GetEffectTex64(vars->effect_texture + RADAR_TEXTURE + 1));
    vars->hp_bar = level;
}

/* ---- The jet of the hero: weapons and flight ---- */

/* Sounds of the jet */
enum JetSound { JET_SOUND_ENGINE = 0, JET_SOUND_BOOST = 1, JET_SOUND_ROCKET = 2, JET_SOUND_GUN = 3 };

#define JET_GUN_JOINT 3 /* 2 of them */
#define JET_ROCKET_JOINT 7 /* 4 of them */

/* Fires the guns of the jet while L1 or Square is held, in turn from both sides every 4 ticks, 400 m per second. Then
   works out where the sight is on the screen: 23 m ahead. */
void update_fighter_jet_gun_and_aim(Moby *moby, FighterJetVars *vars, float yaw, float pitch) {
    float velocity[4];
    float muzzle[4];
    float ahead[4];
    float sight[4];
    BuildSphericalOffset(velocity, g_frame_time * 400.0f, yaw, pitch);
    FastVecAdd(velocity, velocity, vars);
    if (fast_dec_timer(&vars->gun_timer) && (g_controller_state.raw_held & (PAD_L1 | PAD_SQUARE))) {
        Moby_PlaySound(JET_SOUND_GUN, 0, moby);
        vec_scale_to_length(ahead, velocity, 2.2f);
        moby_point_position(moby, JET_GUN_JOINT + (vars->gun_side & 1), muzzle);
        FastVecAdd(muzzle, muzzle, ahead);
        spawn_fighter_jet_missile(moby, velocity, muzzle, 200.0f, -1.0f);
        vars->gun_timer = scale_ticks(4);
        vars->gun_side ^= 1;
    }
    vec_scale_to_length(velocity, velocity, 23.0f);
    FastVecAdd(sight, velocity, &moby->pos);
    project_world_point_to_screen_pixels(sight, &vars->aim_x, &vars->aim_y, 0);
}

/* Fires a rocket with R1 or Circle, at most two a second, in turn from four tubes. It follows the locked target. */
void fire_fighter_jet_rocket(Moby *moby, FighterJetVars *vars) {
    if (fast_dec_timer(&vars->rocket_timer) && (g_controller_state.raw_held & (PAD_R1 | PAD_CIRCLE))) {
        Hero *hero = &g_hero;
        if (hero->ship_ammo != 0) {
            float start[4];
            float ahead[4];
            float speed;
            int life;
            char *rot = (char *)&moby->rot;
            short tube = ((u16)vars->rocket_tube + 1) & 3;
            vars->rocket_tube = tube;
            moby_point_position(moby, tube + JET_ROCKET_JOINT, start);
            vec_scale_to_length(ahead, vars, 0.3f);
            FastVecAdd(start, start, ahead);
            speed = g_frame_time * 100.0f;
            life = scale_ticks(300);
            if (spawn_fighter_jet_rocket(moby, start, speed, *(int *)&vars->locked_target, rot, life) != 0) {
                Moby_PlaySound(JET_SOUND_ROCKET, 0, moby);
                hero->ship_ammo--;
                vars->rocket_timer = scale_ticks(30);
            }
        }
    }
}

extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern LevelCuboid *gemlik_cuboids MACRO_ADDR; /* the cuboids of the level */
extern Camera *gemlik_current_camera; /* CameraSystem.current */
extern Vec4 gemlik_level_middle SDATA(gemlik_level_middle); /* (512, 512, 320): the middle of the level */
extern CollisionHit gemlik_coll_hit;
extern char fighter_jet_camera_mode_correction_message[];
extern float gemlik_view_tan_half_fov;

typedef float AlignedVec[4] __attribute__((aligned(16)));

#define JET_VOICE(number) ((VoicePoolRow *)(voice_pool + (number) * sizeof(SoundVoice)))
/* Stops the sound of the boost, if the jet still has it. */
#define STOP_BOOST_SOUND()                                        \
    number = vars->boost_sound;                                   \
    if (number != -1) {                                           \
        voice = JET_VOICE(number);                                \
        if (voice->owner == moby && voice->state != VOICE_FREE) { \
            Sound_StopSlot(number);                               \
        }                                                         \
    }                                                             \
    vars->boost_sound = -1

#define JET_MAX_PITCH DEG(80)
/* From this far from the middle of the level (gemlik_level_middle) on, the jet is turned back to
   the middle of its arena: very little at first, wholly as far away as the edge of the arena. */
#define JET_TURN_BACK_FROM 50.0f
#define JET_TURN_BACK_SOFTNESS 5
#define JET_EXPLODES(push) \
    spawn_explosion(moby, push, 0, 8.0f, 100.0f, 30, 10, 24, 16.0f, 8.0f, 9.0f, 1.0f, 6, 50.0f, 1, 1, -1, 0)
#define JET_FLIGHT_SCALE 0.25f
#define JET_SPEED 24.0f /* m per second */
#define JET_BOOST_SPEED 30.0f
#define JET_TURN_RATE 0.012271847f /* radians in a frame with the stick right over: 42 degrees in a second */
#define JET_SHARP_TURN_RATE 0.015707964f /* 54 degrees */
#define POSE_CAMERA_ID 5 /* Camera.id */

/* What the jet flies through: crates of its weapons and health, rockets and mines */
#define JET_FLIES_THROUGH(a_class)                                                                             \
    ((a_class) == 0 || (a_class) == 402 || (a_class) == MOBY_CLASS_SHIP_CRATE_MISSILES || (a_class) == 1219 || \
     (a_class) == MOBY_CLASS_STARFIGHTER_HOMING_ROCKET || (a_class) == MOBY_CLASS_STARFIGHTER_MINE)

/* Flies the jet for a frame: its speed (Cross goes faster), the turns with the stick (sharper with L3 held), the way
   back into its arena, the camera behind it, what it hits, and its weapons. While the tractor beam of the starfighter
   holds it, it does not move by itself. A crash into a moby costs 5 of the 255 health; one into the level itself
   destroys the jet. */
void fly_fighter_jet_l13(Moby *moby, FighterJetVars *vars) {
    AlignedVec old_pos;
    AlignedVec push = {0.0f, 0.0f, g_frame_time * 8.0f, 0.0f};
    AlignedVec step;
    AlignedVec hit_way;
    AlignedVec up = {0.0f, 0.0f, 1.0f, 0.0f};
    AlignedVec camera_rot;
    AlignedVec middle;
    AlignedVec offset;
    float stick_x;
    float stick_y;
    float max_x;
    float max_y;
    float half_height;
    float half_width;
    float dist;
    float height_off, height_off_2;
    float half_view, tangent;
    float boost;
    PadState *pad;
    Hero *hero;
    VoicePoolRow *voice;
    CollisionHit *hit;
    int number;
    int hit_class;

    moby->flags &= ~MOBY_OWN_MATRIX;
    if (moby->command == JET_IS_FREE) {
        if (vars->flight_frames > scale_ticks(120)) {
            pad = &g_controller_state;
            if (pad->raw_pressed & PAD_CROSS) {
                STOP_BOOST_SOUND();
                vars->boost_sound = Moby_PlaySound(JET_SOUND_BOOST, 4, moby);
            } else if (pad->raw_released & PAD_CROSS) {
                STOP_BOOST_SOUND();
            }
            pad = &g_controller_state;
            if (pad->raw_held & PAD_CROSS) {
                float faster = vars->speed + frame_scale * 0.035f;
                float max = g_frame_time * JET_BOOST_SPEED;
                vars->speed = faster;
                if (max < faster) {
                    vars->speed = max;
                }
            } else {
                float normal = g_frame_time * JET_SPEED;
                float gain = frame_scale * 0.025f;
                float now = vars->speed;
                if (now < normal - gain) {
                    vars->speed = now + gain;
                } else if (normal < now) {
                    vars->speed = now + (normal - now) * (frame_scale * 0.1f);
                } else {
                    vars->speed = normal;
                }
            }
        } else {
            vars->flight_frames += 1;
            vars->speed += frame_scale * 0.003f;
        }
    } else {
        vars->speed = 0.0001f;
    }

    if (vars->flight_frames > scale_ticks(5)) {
        Hero *hero = &g_hero;
        max_x = frame_scale * 0.1f;
        max_y = frame_scale * 0.25f;
        stick_x = hero->stick_x;
        stick_y = hero->stick_y;
        if (pad_held & PAD_L3) {
            stick_x = stick_x / (frame_scale * JET_TURN_RATE);
            stick_x = stick_x * (frame_scale * JET_SHARP_TURN_RATE);
            stick_y = stick_y / (frame_scale * JET_TURN_RATE);
            stick_y = stick_y * (frame_scale * JET_SHARP_TURN_RATE);
            max_x = frame_scale * 0.08f;
            max_y = frame_scale * 0.08f;
        }
        Spring(&vars->turn_x, stick_x, &vars->turn_x_speed, g_frame_scale_sq * 0.03f, g_frame_scale_sq, max_x);
        Spring(&vars->turn_y, stick_y, &vars->turn_y_speed, g_frame_scale_sq * 0.03f, g_frame_scale_sq, max_y);
        spring_angle(&vars->rot.x, vars->turn_x, &vars->roll_speed, 0, g_frame_scale_sq * 0.05f, g_frame_scale_sq,
                     frame_scale);
        vars->rot.y = FastSubRots(vars->rot.y, vars->turn_y * (frame_scale * JET_TURN_RATE));
        vars->rot.z = FastSubRots(vars->rot.z, vars->turn_x * (frame_scale * JET_TURN_RATE));
        if (vars->rot.y > JET_MAX_PITCH) {
            vars->rot.y = JET_MAX_PITCH;
        } else if (vars->rot.y < -JET_MAX_PITCH) {
            vars->rot.y = -JET_MAX_PITCH;
        }
        if (moby->rot.y > JET_MAX_PITCH) {
            moby->rot.y = JET_MAX_PITCH;
        } else if (moby->rot.y < -JET_MAX_PITCH) {
            moby->rot.y = -JET_MAX_PITCH;
        }
    }

    half_height = 310.0f;
    half_width = 500.0f;
    if (vars->arena_cuboid != -1) {
        /* KEPT: the place of the cuboid is worked out in three ways. */
        int row = vars->arena_cuboid << 7;
        char *base = (char *)gemlik_cuboids;
        qcopy(middle, &((LevelCuboid *)base)[vars->arena_cuboid].pos);
        half_height = FastVecLength(&((LevelCuboid *)(base + row))->axis[2]);
        FastVecAdd(offset, (vars->arena_cuboid << 7) + (char *)gemlik_cuboids,
                   (vars->arena_cuboid << 7) + (char *)gemlik_cuboids + sizeof(Vec4));
        half_width = FastVecLength(offset);
    } else {
        qcopy(middle, &gemlik_level_middle);
    }

    /* the further from the middle, the more it turns back */
    dist = vec_distance_xy(&moby->pos, &gemlik_level_middle);
    vars->rot.z =
        ease_between(1, JET_TURN_BACK_SOFTNESS, dist, vars->rot.z,
                     fast_atan2(middle[0] - moby->pos.x, middle[1] - moby->pos.y), JET_TURN_BACK_FROM, half_width);
    moby->rot.z =
        ease_between(1, JET_TURN_BACK_SOFTNESS, dist, moby->rot.z,
                     fast_atan2(middle[0] - moby->pos.x, middle[1] - moby->pos.y), JET_TURN_BACK_FROM, half_width);
    height_off = absolute_float(middle[2] - moby->pos.z);
    vars->rot.y = ease_between(1, JET_TURN_BACK_SOFTNESS, height_off, vars->rot.y,
                               -fast_atan2(vec_distance_xy(&moby->pos, middle), middle[2] - moby->pos.z),
                               JET_TURN_BACK_FROM, half_height);
    height_off_2 = absolute_float(middle[2] - moby->pos.z);
    moby->rot.y = ease_between(1, JET_TURN_BACK_SOFTNESS, height_off_2, moby->rot.y,
                               -fast_atan2(vec_distance_xy(&moby->pos, middle), middle[2] - moby->pos.z),
                               JET_TURN_BACK_FROM, half_height);
    BuildSphericalOffset(step, vars->speed, vars->rot.z, -vars->rot.y);
    vec_scale_to_length(&vars->direction, step, 1.0f);
    qcopy(old_pos, &moby->pos);
    if (moby->command == JET_IS_FREE) {
        FastVecAdd(&moby->pos, &moby->pos, step);
    }
    {
        float normal = g_frame_time * JET_SPEED;
        float faster = vars->speed - normal;
        float range = g_frame_time * JET_BOOST_SPEED - normal;
        if (faster < 0.0f) {
            boost = 0.0f / range;
        } else {
            boost = faster / range;
        }
    }
    vars->boost = boost;
    {
        /* The two places of the camera, from the jet: x forwards, y to the left, z up. Only the first one is used, 15 m
           behind the jet and 4 m above it before the scale. It moves with the turns and the speed. */
        AlignedVec views[2] = {{(-15.0f - vars->turn_y - boost * 4.0f) * JET_FLIGHT_SCALE,
                                vars->turn_x * -3.0f * JET_FLIGHT_SCALE,
                                (4.0f + vars->turn_y * 2.0f) * JET_FLIGHT_SCALE},
                               {-1.275f, 0.0f, 0.65f}};
        float matrix[12];
        AlignedVec camera_pos;
        AlignedVec goal_rot;
        if (moby->state == JET_FADES_TO_FLIGHT) {
            vars->camera_offset.x = views[vars->view][0];
            vars->camera_offset.y = views[vars->view][1];
            vars->camera_offset.z = views[vars->view][2];
        } else {
            Spring(&vars->camera_offset.x, views[vars->view][0], &vars->camera_offset_speed.x, g_frame_scale_sq * 0.15f,
                   g_frame_scale_sq * 0.8f, frame_scale);
            Spring(&vars->camera_offset.y, views[vars->view][1], &vars->camera_offset_speed.y, g_frame_scale_sq * 0.15f,
                   g_frame_scale_sq * 0.8f, frame_scale);
            Spring(&vars->camera_offset.z, views[vars->view][2], &vars->camera_offset_speed.z, g_frame_scale_sq * 0.15f,
                   g_frame_scale_sq * 0.8f, frame_scale);
        }
        offset[0] = vars->camera_offset.x;
        offset[1] = vars->camera_offset.y;
        offset[2] = vars->camera_offset.z;
        offset[3] = 0.0f;
        euler_rotation_basis(matrix, &vars->rot.x);
        transform_vector_by_basis(middle, offset, matrix);
        FastVecAdd(camera_pos, &moby->pos, middle);
        set_camera_position(camera_pos);
        goal_rot[0] = FastAddRots(vars->rot.x * 0.5f, vars->turn_x * 0.03125f);
        goal_rot[1] = FastSubRots(FastAddRots(vars->rot.y, 0.09817477f), vars->turn_y * (frame_scale * JET_TURN_RATE));
        goal_rot[2] = vars->rot.z;
        if (moby->state == JET_FADES_TO_FLIGHT) {
            qcopy(&vars->camera_rot.x, goal_rot);
        } else {
            spring_angle(&vars->camera_rot.x, goal_rot[0], &vars->camera_rot_speed.x, 0, g_frame_scale_sq * 0.15f,
                         g_frame_scale_sq * 0.8f, frame_scale);
            spring_angle(&vars->camera_rot.y, goal_rot[1], &vars->camera_rot_speed.y, 0, g_frame_scale_sq * 0.15f,
                         g_frame_scale_sq * 0.8f, frame_scale);
            spring_angle(&vars->camera_rot.z, goal_rot[2], &vars->camera_rot_speed.z, 0, g_frame_scale_sq * 0.15f,
                         g_frame_scale_sq * 0.8f, frame_scale);
        }
        camera_rot[0] = vars->camera_rot.x;
        camera_rot[2] = vars->camera_rot.z;
        camera_rot[1] = vars->camera_rot.y;
        set_camera_rotation(camera_rot);
        if (gemlik_current_camera->id != POSE_CAMERA_ID) {
            STUB_printf(fighter_jet_camera_mode_correction_message);
            pose_camera_start(camera_pos, camera_rot, 0, 0, 0);
        }
    }
    /* the picture gets wider with the speed: 65 to 85 degrees */
    Spring(&vars->view_angle, DEG(65) + (DEG(85) - DEG(65)) * boost, &vars->view_angle_speed, 0.05f, 1.0f, 1.0f);
    half_view = vars->view_angle * 0.5f;
    tangent = FastSin(half_view) / FastCos(half_view);
    gemlik_view_tan_half_fov = tangent;
    UpdateViewContext();
    moby->rot.x = FastAddRots(vars->rot.x, vars->turn_x * 0.5f);
    moby->rot.y = FastAddRots(vars->rot.y, -vars->turn_y * 0.5f);
    moby->rot.z = FastAddRots(vars->rot.z, -vars->turn_x * 0.0f);
    if (coll_sphere(&moby->pos, 1.2f, 0, moby)) {
        hit = &gemlik_coll_hit;
        if (hit->moby == 0 || (hit_class = ((Moby *)hit->moby)->oclass, !JET_FLIES_THROUGH(hit_class))) {
            qcopy(&moby->pos, &hit->pushed);
            reflect_vector(step, step, &hit->normal);
            vars->rot.z =
                FastAddRots(vars->rot.z, FastSubRots(fast_atan2(step[0], step[1]), vars->rot.z) * (frame_scale * 0.1f));
            vars->rot.y =
                FastAddRots(vars->rot.y, FastSubRots(-fast_atan2(vector_length_xy(step), step[2]), vars->rot.y) *
                                             (frame_scale * 0.1f));
            vars->speed = vars->speed * 0.7f;
            if (hit->moby != 0) {
                if (vars->crash_timer == 0) {
                    hero = &g_hero;
                    hero->ship_hp = hero->ship_hp - 5.0f;
                    if (hero->ship_hp < 0.0f) {
                        FastVecSub(hit_way, &hit->corner_0, &hit->corner_1);
                        vec_scale_to_length(hit_way, hit_way, 1.0f);
                        reflect_vector(push, step, &hit->normal);
                        vec_scale_to_length(push, push, g_frame_time + g_frame_time);
                        vec_scale_to_length(up, &hit->normal, 1.0f);
                        JET_EXPLODES(push);
                        vars->respawn_timer = scale_ticks(240);
                        moby->state = JET_IS_SHOT_DOWN;
                    }
                    vars->crash_timer = scale_ticks(10);
                }
            } else {
                g_hero.ship_hp = 0.0f;
                JET_EXPLODES(push);
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                vars->respawn_timer = scale_ticks(240);
                moby->state = JET_IS_SHOT_DOWN;
            }
        }
    }
    AddDrawCallback(draw_fighter_jet_hud, moby);
    fire_fighter_jet_rocket(moby, vars);
    update_fighter_jet_gun_and_aim(moby, vars, FastAddRots(vars->camera_rot.z, -vars->turn_x / 7.0f),
                                   -FastAddRots(vars->camera_rot.y, -(vars->turn_y / 7.0f) - 0.1f));
}

extern int g_current_level_index MACRO_ADDR;
extern unsigned char help_stats_base[]; /* for VIA_BASE, as the next one */
extern unsigned char pad_globals_base[];
extern CameraSystem gemlik_camera; /* the camera of the level */
extern LevelTextureRow gemlik_effect_textures[];
extern unsigned int gemlik_effect_texture_data_base MACRO_ADDR;
/* Classes of the base on the ground, which do not run and are not drawn during the flight; the second list is doors
   and other things that only stop. */
extern short classes_off_in_flight[];
extern short classes_stopped_in_flight;
extern float gemlik_fade_level MACRO_ADDR;
extern int gemlik_occl_fallback_mode MACRO_ADDR; /* enum OcclFallback: occl_fallback_mode of the level */
extern char jet_no_escape_path_msg[], jet_no_destination_path_msg[];
extern int jet_hud_palette_ready SDATA(jet_hud_palette_ready);

#define HERO ((Hero *)VIA_BASE(g_hero))
#define HIT_HURTS_JET (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_HURTS_HERO) /* a mask for MobyGetHitMessage */
/* KEPT: read as unsigned. */
#define SOURCE_CLASS(hit) (*(u16 *)&((Moby *)(hit)->source)->oclass)
#define JET_HIT_WAS_LAST 10000 /* in FighterJetVars.hit_class */
#define HELP_SLOT_FLIGHT 6 /* kept empty during the flight */
#define HELP_SLOT_GET_IN 7
#define SPATIAL_TRIGGER_CLASS 258
#define JET_FADE_SPEED 4.0f /* of the picture, per second */
/* It never gets closer to the edges of the map of the level. */
#define JET_MIN_POS 15.0f
#define JET_MAX_POS 1008.0f

/* Stops the sounds of the engine and the boost, if the jet still has them. `none` is -1. */
#define STOP_JET_SOUND(field, none)                                               \
    id = vars->field;                                                             \
    if (id != none) {                                                             \
        voice = (VoicePoolRow *)(VIA_BASE(voice_pool) + id * sizeof(SoundVoice)); \
        if (voice->owner == moby && voice->state) {                               \
            Sound_StopSlot(id);                                                   \
        }                                                                         \
    }                                                                             \
    vars->field = -1
#define STOP_JET_SOUNDS(none)               \
    {                                       \
        int id;                             \
        VoicePoolRow *voice;                \
        STOP_JET_SOUND(engine_sound, none); \
        STOP_JET_SOUND(boost_sound, -1);    \
    }

/* Update of the jet. The hero gets in with Triangle, or by going into its cuboid; then everything of the base is
   switched off and the fight in the air starts. It does nothing while a camera shows the hero something else. When no
   targets are left the mission is done, the hero stands on the ground again and the jet is gone. When the jet is
   destroyed the hero comes back at the last checkpoint, and it waits as before. The states are in enum FighterJetState
   (pvars/gemlik.h). */
void JetFighterUpdateL13(Moby *moby) {
    FighterJetVars *vars;
    AlignedVec way;
    int state, old_state;
    if (HERO->state.current == HERO_STATE_STAND_STILL) {
        return;
    }
    vars = (FighterJetVars *)moby->pvars;
    vars->hit_class = 0;
    fast_dec_timer((int *)&vars->crash_timer);
    old_state = moby->state;
    /* Hits: they take health, push it and turn it. The last one ends the flight. */
    if ((unsigned int)(old_state - JET_IS_SHOT_DOWN) >= 2 && (unsigned char)old_state != JET_STANDS &&
        (unsigned char)old_state != JET_FADES_TO_FLIGHT) {
        HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_JET, 0);
        if (hit && moby->state == JET_FLIES) {
            if (HERO->ship_hp > hit->damage) {
                HERO->ship_hp -= hit->damage;
                if (hit->source && (unsigned int)(SOURCE_CLASS(hit) - MOBY_CLASS_STARFIGHTER_HOMING_ROCKET) < 2) {
                    vars->hit_class = (short)SOURCE_CLASS(hit);
                }
                if (hit->has_push & 1) {
                    float weight, yaw_delta, pitch_delta;
                    gemlik_camera.shake[0].amplitude = 1.0f;
                    gemlik_camera.shake[0].frames = scale_ticks(4);
                    /* the hit pushes it, and turns it the way it bounces off */
                    weight = hit->damage * 0.05f;
                    BuildSphericalOffset(way, vars->speed, vars->rot.z, -vars->rot.y);
                    clamp_vec_length(&hit->push, &hit->push, g_frame_time * 3.0f);
                    FastVecAdd(&moby->pos, &moby->pos, &hit->push);
                    reflect_vector(way, way, &hit->push);
                    yaw_delta = FastSubRots(fast_atan2(way[0], way[1]), vars->rot.z);
                    vars->rot.z = FastAddRots(vars->rot.z, yaw_delta * (frame_scale * 0.1f) * weight);
                    pitch_delta = FastSubRots(fast_atan2(vector_length_xy(way), way[2]), vars->rot.y);
                    vars->rot.y = FastAddRots(vars->rot.y, pitch_delta * (frame_scale * 0.1f) * weight);
                }
            } else {
                BuildSphericalOffset(way, vars->speed, vars->rot.z, -vars->rot.y);
                if (hit->source && (unsigned int)(SOURCE_CLASS(hit) - MOBY_CLASS_STARFIGHTER_HOMING_ROCKET) < 2) {
                    vars->hit_class = (short)SOURCE_CLASS(hit) + JET_HIT_WAS_LAST;
                }
                gemlik_camera.shake[0].amplitude = 0.2f;
                gemlik_camera.shake[0].frames = scale_ticks(5);
                HERO->ship_hp = 0.0f;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                spawn_explosion(moby, way, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, 6, 15.0f, 1, 1, -1, 0);
                moby->collision = 0;
                vars->respawn_timer = scale_ticks(240);
                moby->state = JET_IS_SHOT_DOWN;
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (HERO->ship_moby == moby) {
        HERO->ship_hp_percent = (int)(HERO->ship_hp * (1.0f / 256.0f) * 200.0f);
    }
    switch (moby->state) {
        /* Once, and again after it was shot down: its values and the place where it stands. The mobys of the flight
           are off. */
        case JET_STARTS: {
            float view_angle;
            int *palette;
            LevelTextureRow *texture_table;
            unsigned int level_palettes;
            int texture_index, is_saved;
            moby->state = JET_STANDS;
            vars->view = 0;
            moby->scale = moby->pclass->scale;
            /* KEPT: camera_rot as an array, or the loads change places. */
            ((float *)&vars->camera_rot)[0] = vars->rot.x;
            ((float *)&vars->camera_rot)[1] = vars->rot.y;
            view_angle = fast_atan2(1.0f, gemlik_view_tan_half_fov);
            view_angle += view_angle;
            vars->view_angle_speed = 0;
            vars->hit_class = 0;
            vars->start_view_angle = view_angle;
            vars->view_angle = view_angle;
            qcopy(&vars->rot, &moby->rot);
            qcopy(&vars->start_rot, &moby->rot);
            qcopy(&vars->start_pos, &moby->pos);
            /* the colours of the health bar, which is the first picture of the radar, and a copy of them */
            texture_index = vars->effect_texture;
            texture_table = gemlik_effect_textures;
            vars->fade = 0.0f;
            texture_index += RADAR_TEXTURE;
            level_palettes = gemlik_effect_texture_data_base;
            is_saved = jet_hud_palette_ready;
            palette = (int *)(level_palettes + ((u16)texture_table[texture_index].palette_block << 4));
            jet_hud_palette = palette;
            if (!is_saved) {
                __builtin_memcpy(jet_hud_palette_backup, palette, 1024);
            }
            jet_hud_palette_ready = 1;
            vars->wait_timer = 1;
            vars->targets_left = 1;
            if (moby->mission != MISSION_NONE &&
                (VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                moby->state = JET_IS_DONE;
            }
            if (vars->moby_group > 0) {
                set_group_updated_drawn_solid(vars->moby_group, 0, 0, 0);
            }
            if (vars->moby_group_2 > 0) {
                set_group_updated_drawn_solid(vars->moby_group_2, 0, 0, 0);
            }
            switch_base_classes(classes_off_in_flight, 1, 1, -1);
            switch_base_classes(&classes_stopped_in_flight, 1, -1, -1);
            set_state_of_class(SPATIAL_TRIGGER_CLASS, SPATIAL_TRIGGER_STARTS);
            vars->unk_128 = -1;
            vars->lock_ticks = scale_ticks(575);
            break;
        }
        /* The hero gets in by the cuboid or with Triangle. */
        case JET_STANDS: {
            short gets_in = 0;
            if (moby->mission != MISSION_NONE &&
                (VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                moby->state = JET_IS_DONE;
            } else if (vars->enter_cuboid != -1 && is_point_in_cuboid(&HERO->motion.pos, vars->enter_cuboid)) {
                vars->fade = 0.99f;
                gemlik_fade_level = 0.99f;
                gets_in = 1;
            } else if (moby_bounds_distance(moby, HERO->moby) < 2.0f
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                       /* later versions: not from another ride, with the Visibomb or in a disguise */
                       && HERO->state.current != HERO_STATE_RIDE && HERO->state.current != HERO_STATE_VISIBOMB &&
                       !HERO->vehicle_mode
#endif
            ) {
                int pressed = try_set_help_message(HELP_SLOT_GET_IN, TEXT_ASK_ENTER_SHIP) != 0;
                if (*(int *)VIA_BASE(pad0_pressed) & PAD_TRIANGLE) {
                    gets_in = pressed;
                }
            }
            if (gets_in) {
                float view_angle;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                HeroEnterMoveState(HERO_STATE_RIDE, 1); /* later versions: before the picture gets dark */
#endif
                moby->scale = moby->pclass->scale;
                /* KEPT: camera_rot as an array, or the loads change places. */
                ((float *)&vars->camera_rot)[0] = vars->rot.x;
                ((float *)&vars->camera_rot)[1] = vars->rot.y;
                view_angle = fast_atan2(1.0f, gemlik_view_tan_half_fov);
                view_angle += view_angle;
                vars->view_angle_speed = 0;
                vars->hit_class = 0;
                vars->start_view_angle = view_angle;
                vars->view_angle = view_angle;
                qcopy(&vars->rot, &moby->rot);
                vars->wait_timer = 1;
                vars->targets_left = 1;
                moby->state = JET_FADES_TO_FLIGHT;
                vars->unk_128 = -1;
            } else if (vars->fade != 0.0f) {
                ApproachValue(&vars->fade, 0.0f, g_frame_time * JET_FADE_SPEED);
                gemlik_fade_level = vars->fade;
            }
            add_ground_shadow((unsigned char *)moby, 1.5f);
            break;
        }
        /* The picture gets dark. Then the hero, the jet and the camera are at the start, the mobys of the flight are
           on and those of the base off. */
        case JET_FADES_TO_FLIGHT:
            ApproachValue(&vars->fade, 1.0f, g_frame_time * JET_FADE_SPEED);
            gemlik_fade_level = vars->fade;
            if (vars->fade == 1.0f) {
                if (vars->entry_cuboid != -1) {
                    LevelCuboid *place = &gemlik_cuboids[vars->entry_cuboid];
                    place_hero(&place->pos, &place->rot, HERO_STATE_RIDE, 1);
                    {
                        int index = vars->entry_cuboid;
                        LevelCuboid *cuboids = gemlik_cuboids;
                        qcopy(&moby->pos, &cuboids[index].pos);
                        qcopy(&moby->rot, &cuboids[index].rot);
                    }
                }
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
                HeroEnterMoveState(HERO_STATE_RIDE, 1);
#endif
                pose_camera_start(&moby->pos, &moby->rot, 0, 0, 0);
                vars->flight_frames = 0;
                vars->turn_x = 0;
                vars->turn_y = 0;
                vars->rocket_timer = 0;
                vars->speed = frame_scale * 0.1f;
                vars->gun_timer = 0;
                moby->update_dist = moby->draw_dist = 255;
                HERO->moby->collision_disable = -1;
                qcopy(&vars->camera_rot, &moby->rot);
                vars->camera_rot_speed.x = 0;
                vars->camera_rot_speed.y = 0;
                vars->camera_rot_speed.z = 0;
                vars->camera_offset_speed.x = 0;
                vars->camera_offset_speed.y = 0;
                vars->camera_offset_speed.z = 0;
                HERO->ship_moby = moby;
                {
                    unsigned short cls = moby->oclass;
                    HERO->ship_hp = 255.0f;
                    HERO->ship_ammo = 10;
                    HERO->unk_160E = 1;
                    HERO->ship_ammo_max = 20;
                    HERO->ship_oclass = cls;
                    HERO->unk_15F8 = 20;
                    vars->hp_bar = 255;
                    vars->hp_shown = 0;
                    HERO->unk_15F9 = 3;
                    HERO->unk_15FA = 3;
                    HERO->unk_15FB = 3;
                    HERO->ship_flags = 0;
                    HERO->ship_hp_max = 256.0f;
                    HERO->unk_1604 = 100.0f;
                }
                BuildSphericalOffset(vars, frame_scale * 0.1f, vars->rot.z, -vars->rot.y);
                if (vars->moby_group > 0) {
                    set_group_updated_drawn_solid(vars->moby_group, 1, 1, 1);
                }
                if (vars->moby_group_2 > 0) {
                    set_group_updated_drawn_solid(vars->moby_group_2, 1, 1, 1);
                }
                switch_base_classes(classes_off_in_flight, 0, 0, -1);
                switch_base_classes(&classes_stopped_in_flight, 0, -1, -1);
                set_state_of_class(SPATIAL_TRIGGER_CLASS, SPATIAL_TRIGGER_STARTS);
                /* in the air the jet is a quarter of its size */
                moby->pos.z += 3.0f;
                moby->scale = moby->pclass->scale * JET_FLIGHT_SCALE;
                HERO->hide_hero = 1;
                if (vars->engine_sound == -1) {
                    vars->engine_sound = Moby_PlaySound(JET_SOUND_ENGINE, 4, moby);
                }
                gemlik_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                fly_fighter_jet_l13(moby, vars);
                jet_camera_mode();
                request_music_track(2, 4);
                moby->state = JET_FLIES;
            }
            break;
        /* Flies until no target is left, or the hero gets out through the menu. */
        case JET_FLIES: {
            VoicePoolRow *voice;
            if (vars->fade != 0.0f) {
                ApproachValue(&vars->fade, 0.0f, g_frame_time * JET_FADE_SPEED);
                gemlik_fade_level = vars->fade;
            }
            force_help_message(HELP_SLOT_FLIGHT, 0);
            gemlik_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            voice = (VoicePoolRow *)(VIA_BASE(voice_pool) + vars->engine_sound * sizeof(SoundVoice));
            if (voice->owner != moby || !voice->state) {
                vars->engine_sound = -1;
                vars->engine_sound = Moby_PlaySound(JET_SOUND_ENGINE, 4, moby);
            }
            fly_fighter_jet_l13(moby, vars);
            if (HERO->ship_flags & SHIP_IS_LEFT) {
                moby->state = JET_LANDS;
            }
            if (vars->targets_left <= 0) {
                vars->wait_timer = scale_ticks(1200);
                moby->state = JET_ENDS_MISSION;
            }
            break;
        }
        /* Back to where it stood, and the hero on the ground. The base is on again. */
        case JET_LANDS:
            HERO->hide_hero = 0;
            HERO->moby->collision_disable = 0;
            HeroEnterMoveState(HERO_STATE_IDLE, 1);
            pose_camera_end(0);
            set_hud_element_flags(HERO->ship_hud_element, 0);
            qcopy(&moby->pos, &vars->start_pos);
            qcopy(&moby->rot, &vars->start_rot);
            moby->scale = moby->pclass->scale;
            refresh_moby_spatial_bounds_from_basis(moby);
            if (vars->moby_group > 0) {
                set_group_updated_drawn_solid(vars->moby_group, 0, 0, 0);
            }
            if (vars->moby_group_2 > 0) {
                set_group_updated_drawn_solid(vars->moby_group_2, 0, 0, 0);
            }
            switch_base_classes(classes_off_in_flight, 1, 1, -1);
            switch_base_classes(&classes_stopped_in_flight, 1, -1, -1);
            set_state_of_class(SPATIAL_TRIGGER_CLASS, SPATIAL_TRIGGER_STARTS);
            if (vars->exit_cuboid != -1) {
                LevelCuboid *place = &gemlik_cuboids[vars->exit_cuboid];
                place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
            } else
                place_hero(&vars->start_pos, &gemlik_cuboids[vars->end_hero_cuboid].rot, HERO_STATE_IDLE, 1);
            STOP_JET_SOUNDS(-1);
            request_music_track(0, 5);
            vars->fade = 0.99f;
            gemlik_fade_level = 0.99f;
            moby->state = JET_STANDS;
            break;
        /* The sounds end. */
        case JET_IS_SHOT_DOWN:
            gemlik_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            STOP_JET_SOUNDS(-1);
            moby->state = JET_WAITS_FOR_RESPAWN;
            break;
        /* After 4 seconds, and when no line of speech is left, it counts as a death and the jet starts again. */
        case JET_WAITS_FOR_RESPAWN: {
            struct MusicStreamState *music;
            gemlik_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            if (FastDecTimer(&vars->respawn_timer)) {
                /* not before Qwark has said his line */
                music = (struct MusicStreamState *)VIA_BASE(cd_read_state);
                if (!music->secondary.handle) {
                    int track = music->queued_secondary_track;
                    if (track == -1) {
                        count_hero_death();
                        pose_camera_end(0);
                        qcopy(&moby->pos, &vars->start_pos);
                        qcopy(&moby->rot, &vars->start_rot);
                        refresh_moby_spatial_bounds_from_basis(moby);
                        STOP_JET_SOUNDS(track);
                        moby->state = JET_STARTS;
                    }
                }
            }
            break;
        }
        /* Both are on the ground again, the base is on, the mission is done and the checkpoint is here. */
        case JET_ENDS_MISSION:
            HERO->hide_hero = 0;
            HERO->moby->collision_disable = 0;
            HeroEnterMoveState(HERO_STATE_IDLE, 1);
            pose_camera_end(0);
            if (vars->end_cuboid == -1) {
                STUB_printf(jet_no_escape_path_msg);
                qcopy(&moby->pos, &vars->start_pos);
                qcopy(&moby->rot, &vars->start_rot);
            } else {
                int index = vars->end_cuboid;
                LevelCuboid *cuboids = gemlik_cuboids;
                qcopy(&moby->pos, &cuboids[index].pos);
                qcopy(&moby->rot, &cuboids[index].rot);
                moby->pos.z += 0.57318f;
            }
            moby->scale = moby->pclass->scale;
            refresh_moby_spatial_bounds_from_basis(moby);
            if (vars->end_hero_cuboid == -1) {
                STUB_printf(jet_no_destination_path_msg);
            } else {
                LevelCuboid *place;
                if (vars->moby_group > 0) {
                    set_group_updated_drawn_solid(vars->moby_group, 0, 0, 0);
                }
                if (vars->moby_group_2 > 0) {
                    set_group_updated_drawn_solid(vars->moby_group_2, 0, 0, 0);
                }
                switch_base_classes(classes_off_in_flight, 1, 1, -1);
                switch_base_classes(&classes_stopped_in_flight, 1, -1, -1);
                set_state_of_class(SPATIAL_TRIGGER_CLASS, SPATIAL_TRIGGER_STARTS);
                place = &gemlik_cuboids[vars->end_hero_cuboid];
                place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
            }
            if (moby->mission != MISSION_NONE) {
                mission_set_done(moby->mission);
            }
            STOP_JET_SOUNDS(-1);
            set_checkpoint(&HERO->motion.pos, &HERO->motion.rot);
            moby->state = JET_IS_DONE;
            break;
        case JET_IS_DONE:
            DeleteMoby(moby);
            return;
        case JET_STATE_10:
            break;
        default:
            break;
    }
    if (moby->pos.x < JET_MIN_POS) {
        moby->pos.x = JET_MIN_POS;
    }
    if (moby->pos.x > JET_MAX_POS) {
        moby->pos.x = JET_MAX_POS;
    }
    if (moby->pos.y < JET_MIN_POS) {
        moby->pos.y = JET_MIN_POS;
    }
    if (moby->pos.y > JET_MAX_POS) {
        moby->pos.y = JET_MAX_POS;
    }
    if (moby->pos.z < JET_MIN_POS) {
        moby->pos.z = JET_MIN_POS;
    }
    if (moby->pos.z > JET_MAX_POS) {
        moby->pos.z = JET_MAX_POS;
    }
    state = moby->state;
    /* the hero flies along, so that what looks at the hero looks at the jet */
    if ((unsigned char)state == JET_FLIES) {
        qcopy_nc(&HERO->motion.pos, &moby->pos);
        qcopy_nc(&HERO->motion.rot, &vars->rot);
    }
    if ((unsigned int)(state - JET_STATE_3) < 2 || (unsigned char)state == JET_ENDS_MISSION) {
        spawn_fighter_jet_joint_particles(moby, vars);
    }
}
