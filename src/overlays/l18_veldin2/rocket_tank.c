/* Veldin (return), level 18: the rocket tanks of the way to the arenas, and the Deplanetizer gun behind them.

   1434, 1435 the gun, in three parts                     deplanetizer_gun_update
   1454 a rocket tank (MOBY_CLASS_ROCKET_TANK)            rocket_tank_update
   Its rockets (moby 41) are in rockets_and_platforms.c; what the gun looks like when it fires is in
   deplanetizer_and_gadgebots.c. */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "structs/color_fade.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/manipulator.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "data/level_18.h"
#include "game/audio/sound.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/l18_veldin2/rockets_and_platforms.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/radial_particle_burst.h"

extern Hero g_hero;
extern float g_frame_time MACRO_ADDR; /* seconds in a frame */
extern float g_frame_time_sq MACRO_ADDR;
extern float veldin2_zero_vec[] MACRO_ADDR;
extern int veldin2_frame_count MACRO_ADDR;
extern int veldin2_game_mode MACRO_ADDR; /* GAME_MODE_CUTSCENE while a scene plays */
extern LevelPath *veldin2_paths[];

/* The robot of Drek is beaten (drek_boss_fight.c). KEPT: that file reaches it as small data, this one does not; so
   the two were separate files in the game too. */
extern int drek_boss_is_beaten MACRO_ADDR;

/* ---- The gun of the Deplanetizer (mobys 1434 and 1435) ---- */

#define GUN_SCENE 3 /* in this scene it is hidden: the scene has a gun of its own (assumed) */
#define GUN_MIDDLE_Z 101.6f

/* A frame of a part of the gun. Hidden during GUN_SCENE. When Drek is beaten it is turned upside down, once: half a
   turn round x, and to the other side of GUN_MIDDLE_Z. If the level starts when he is beaten already, that is done in
   its first five frames. */
void deplanetizer_gun_update(Moby *moby) {
    enum { GUN_STARTS = 0, GUN_IS_SHOWN = 1, GUN_IS_HIDDEN = 2 };
    switch (moby->state) {
        case GUN_STARTS:
            moby->state = GUN_IS_SHOWN;
            /* fall through */
        case GUN_IS_SHOWN:
            if ((veldin2_game_mode == GAME_MODE_CUTSCENE && veldin2_cutscene_scene == GUN_SCENE) ||
                (veldin2_frame_count < 5 && drek_boss_is_beaten != 0 && moby->rot.x == 0.0f)) {
                moby->state = GUN_IS_HIDDEN;
                moby->flags |= MOBY_HIDDEN;
                moby->visible = 0;
            }
            break;
        case GUN_IS_HIDDEN:
            if (drek_boss_is_beaten != 0 && moby->rot.x == 0.0f) {
                float below_middle = GUN_MIDDLE_Z - moby->pos.z;
                moby->rot.x = FastAddRots(moby->rot.x, DEG(180));
                moby->pos.z += below_middle + below_middle;
            }
            if (veldin2_game_mode != GAME_MODE_CUTSCENE) {
                moby->visible = 1;
                moby->state = GUN_IS_SHOWN;
                moby->flags &= ~MOBY_HIDDEN;
            }
            break;
    }
}

/* ---- The rocket tank (moby 1454) ---- */

/* Moby.state of a tank */
enum TankState {
    TANK_STARTS = 0,
    TANK_DRIVES = 1,
    TANK_FIRES = 2 /* and drives on */
};

enum TankAnim { TANK_ANIM_FIRST = 0, TANK_ANIM_DRIVE = 1, TANK_ANIM_FIRE = 2 };

/* It fires in these frames of TANK_ANIM_FIRE, first from one barrel and then from the other. */
#define FIRE_FRAME_1 4.0f
#define FIRE_FRAME_2 10.0f

/* Moby 331 has two of them: the crawler tracks (assumed: they are a mirrored pair and run as fast as it drives) */

#define TANK_SEES_FROM 30.0f /* metres */
#define TANK_PREFERS_HERO_WITHIN 10.0f

typedef struct RocketTankVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    TargetLock target; /* 0x70 */
    Manip turret; /* 0xC0 joint 0 */
    s32 path; /* 0x100 the points it drives to */
    u8 pad_104[12];
    f32 turret_yaw; /* 0x110 in the level */
    f32 turret_yaw_speed; /* 0x114 */
    f32 turret_pitch; /* 0x118 above 0: down */
    f32 turret_pitch_speed; /* 0x11C */
    s32 path_point; /* 0x120 where it drives to */
    s32 timer; /* 0x124 only set */
    f32 turn_speed; /* 0x128 */
    f32 speed; /* 0x12C metres per frame */
    f32 aim_distance; /* 0x130 it aims no further than this, metres; grows while it fires */
    f32 aim_sway; /* 0x134 an angle: the turret goes a little to and fro */
    Moby *track_1; /* 0x138 */
    Moby *track_2; /* 0x13C */
} RocketTankVars;

extern float rocket_tank_shot_speed SDATA(rocket_tank_shot_speed); /* 20 m/s */
/* KEPT: the same variable under a second name. The two barrels read it in two ways in retail; with one name the
   compiler makes one piece of code of the two. */
extern short rocket_tank_shot_speed_b __asm__("D_L18_0016250C");
extern void update_rocket_tank_damage_and_aim(Moby *tank);
extern void update_rocket_tank_path_movement(Moby *tank);

/* Makes one track, where the tank is. */
#define MAKE_TRACK(track, track_flags)                  \
    if (track == 0) {                                   \
        Moby *made = CreateMoby(MOBY_CLASS_TANK_TRACK); \
        track = made;                                   \
        made->update_dist = 64;                         \
        track->draw_dist = 64;                          \
        track->visible = 1;                             \
        {                                               \
            u64 light = g_hero.moby->light;             \
            track->light = light;                       \
        }                                               \
        track->flags = track_flags;                     \
        {                                               \
            Moby *placed = track;                       \
            qcopy(&placed->pos, &tank->pos);            \
            placed->collision = 0;                      \
        }                                               \
        MobyBlendAnimation(track, 0, 0, 0);             \
        moby_build_matrix(track);                       \
    }

/* A frame of a rocket tank. It drives to and fro between the points of its path. When it sees the hero (or a decoy) it
   fires as well: a rocket from each barrel in turn, straight on, but one that homes when the hero is within 10 m. */
void rocket_tank_update(Moby *tank) {
    RocketTankVars *vars = (RocketTankVars *)tank->pvars;
    update_rocket_tank_damage_and_aim(tank);
    switch (tank->state) {
        case TANK_STARTS:
            AttachManipulator(tank, 0, &vars->turret);
            vars->info.max_health = 6;
            vars->info.weight = 3;
            vars->info.health = 6.0f;
            vars->timer = scale_ticks(240);
            vars->path_point = 0;
            MAKE_TRACK(vars->track_1, MOBY_TAKES_HITS)
            MAKE_TRACK(vars->track_2, MOBY_MIRRORED)
            if (tank->next_seq != TANK_ANIM_DRIVE) {
                MobyBlendAnimation(tank, TANK_ANIM_DRIVE, 0, scale_ticks(10));
            }
            tank->state = TANK_DRIVES;
            break;
        case TANK_DRIVES:
            update_rocket_tank_path_movement(tank);
            if (vars->target.result != LOCK_NONE) {
                vars->aim_sway = 0;
                vars->aim_distance = 10.0f;
                if (tank->next_seq != TANK_ANIM_FIRE) {
                    MobyBlendAnimation(tank, TANK_ANIM_FIRE, 0, scale_ticks(20));
                }
                tank->state = TANK_FIRES;
            }
            break;
        case TANK_FIRES:
            update_rocket_tank_path_movement(tank);
            ApproachValue(&vars->aim_distance, 30.0f, g_frame_time * 6.0f);
            vars->aim_sway = FastAddRots(vars->aim_sway, g_frame_time * DEG(360));
            if (moby_anim_passes_frame(tank, FIRE_FRAME_1) || moby_anim_passes_frame(tank, FIRE_FRAME_2)) {
                float velocity[4];
                float muzzle[4];
                float speed;
                if (get_moby_anim_frame(tank) < 7.0f) {
                    moby_point_position(tank, 1, muzzle);
                    speed = rocket_tank_shot_speed;
                } else {
                    moby_point_position(tank, 2, muzzle);
                    speed = *(float *)&rocket_tank_shot_speed_b;
                }
                speed *= g_frame_time;
                velocity[0] = FastCos(vars->turret_yaw) * (FastCos(vars->turret_pitch) * speed);
                velocity[1] = FastSin(vars->turret_yaw) * (FastCos(vars->turret_pitch) * speed);
                velocity[2] = 0;
                velocity[2] = -FastSin(vars->turret_pitch) * speed;
                Moby_PlaySound(0, 0, (int)tank);
                spawn_gun_smoke(tank, muzzle, 0);
                if (vec_distance_xy(&tank->pos, &g_hero.motion.pos) > TANK_PREFERS_HERO_WITHIN) {
                    create_class_29_moby(tank, muzzle, velocity, 0);
                } else {
                    create_class_29_moby(tank, muzzle, velocity, 1);
                }
            }
            if (vars->target.result == LOCK_NONE) {
                if (tank->next_seq != TANK_ANIM_DRIVE) {
                    MobyBlendAnimation(tank, TANK_ANIM_DRIVE, 0, scale_ticks(20));
                }
                tank->state = TANK_DRIVES;
            }
            break;
    }
}

/* What it breaks into; these mobys have no names. */
#define TANK_PIECE(oclass) \
    SpawnBreakFragment(tank, oclass, pos, &tank->rot, 0, 0, 0.0f, no_velocity, no_velocity, no_velocity)

/* Takes hits (it has 6 health; one that is destroyed stays away for good), chooses the target and turns the turret to
   it, or forwards when there is none. */
void update_rocket_tank_damage_and_aim(Moby *tank) {
    RocketTankVars *vars = (RocketTankVars *)tank->pvars;
    int unused;
    float damage;
    float v[4];
    int result;
    ComputeHitResponse(tank, MobyGetHitMessage(tank, HIT_HURTS_ENEMIES, 0), &vars->info, 0, &result, &damage, 0, 4);
    if (result != HIT_RESULT_NONE && tank->state != TANK_STARTS) {
        float health = vars->info.health - damage;
        vars->info.health = health;
        if (health > 0.0f) {
            vars->color_fade.color[0] = 120;
        } else {
            Vec4f *pos;
            float *no_velocity;
            qcopy(v, &tank->pos);
            v[2] = v[2] + 1.0f;
            pos = &tank->pos;
            spawn_explosion(tank, &vars->info.velocity, v, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1,
                            1, -1, 0);
            no_velocity = veldin2_zero_vec;
            TANK_PIECE(1792);
            TANK_PIECE(1793);
            TANK_PIECE(1794);
            TANK_PIECE(1796);
            TANK_PIECE(1790);
            TANK_PIECE(1790);
            TANK_PIECE(1791);
            TANK_PIECE(1791);
            TANK_PIECE(1791);
            SetDeathBits(tank, 0, -1);
            DeleteMoby(tank);
            if (vars->track_1) {
                DeleteMoby(vars->track_1);
            }
            if (vars->track_2) {
                DeleteMoby(vars->track_2);
            }
            return;
        }
        StartColorFade(tank, &vars->color_fade);
    }
    tank->hit_slot = MOBY_NO_HIT;
    if (FindNearestTargetMoby(tank, &vars->target, TANK_SEES_FROM) != LOCK_NONE) {
        Vec4f *pos = &tank->pos;
        if (vec_distance_xy(pos, &g_hero.motion.pos) < TANK_PREFERS_HERO_WITHIN) {
            /* the hero is this near: aims at them even if there is a decoy */
            vars->target.moby = g_hero.moby;
            qcopy(&vars->target, &g_hero.moby->pos);
        } else if (vars->target.moby) {
            if (TANK_SEES_FROM < vec_distance_xy(pos, &vars->target.moby->pos)) {
                vars->target.result = LOCK_NONE;
            }
        }
    }
    if (vars->target.result != LOCK_NONE) {
        float yaw, pitch;
        FastVecSub(v, &vars->target, &tank->pos);
        v[2] = v[2] - 3.0f; /* the height of the turret (assumed) */
        if (FastVecLength(v) > vars->aim_distance) {
            vec_set_length_xy(v, v, vars->aim_distance);
        }
        yaw = FastSin(vars->aim_sway) * DEG(5);
        yaw = FastAddRots(fast_atan2(v[0], v[1]), yaw);
        pitch = -fast_atan2(vector_length_xy(v), v[2]);
        if (pitch > DEG(20)) {
            pitch = DEG(20);
        } else if (pitch < -DEG(45)) {
            pitch = -DEG(45);
        }
        SteerAngleWithVelocity(&vars->turret_yaw, &vars->turret_yaw_speed, yaw, g_frame_time_sq * DEG(720),
                               g_frame_time_sq * DEG(720), g_frame_time * DEG(540));
        SteerAngleWithVelocity(&vars->turret_pitch, &vars->turret_pitch_speed, pitch, g_frame_time_sq * DEG(720),
                               g_frame_time_sq * DEG(720), g_frame_time * DEG(540));
    } else {
        SteerAngleWithVelocity(&vars->turret_yaw, &vars->turret_yaw_speed, tank->rot.z, g_frame_time_sq * DEG(720),
                               g_frame_time_sq * DEG(720), g_frame_time * DEG(540));
        SteerAngleWithVelocity(&vars->turret_pitch, &vars->turret_pitch_speed, 0.0f, g_frame_time_sq * DEG(720),
                               g_frame_time_sq * DEG(720), g_frame_time * DEG(540));
    }
    build_axis_rotation_quaternion(v, 1, vars->turret_pitch);
    build_axis_rotation_quaternion(&vars->turret.quat, 2, FastSubRots(vars->turret_yaw, tank->rot.z));
    multiply_quaternions(&vars->turret.quat, v, &vars->turret.quat);
    StepColorFade(tank, &vars->color_fade);
}

extern float rocket_tank_path_target_speed_gp SDATA(rocket_tank_path_target_speed_gp); /* 4 m/s */
/* At this speed the tracks run at their normal pace. */
extern float rocket_tank_track_reference_speed SDATA(rocket_tank_track_reference_speed); /* 4 m/s */

/* Drives to the next point of its path; within a metre of it, takes another one at random. While it has to turn by more
   than 15 degrees it goes at 1 m/s only. The tracks go with it. */
void update_rocket_tank_path_movement(Moby *tank) {
    RocketTankVars *vars = (RocketTankVars *)tank->pvars;
    float goal[4];
    float step[4];
    float yaw, speed, zero, pace;
    Moby *track;
    qcopy(goal, &veldin2_paths[vars->path]->points[vars->path_point]);
    yaw = fast_atan2(goal[0] - tank->pos.x, goal[1] - tank->pos.y);
    SteerAngleWithVelocity(&tank->rot.z, &vars->turn_speed, yaw, g_frame_time_sq * DEG(180), g_frame_time_sq * DEG(180),
                           g_frame_time * DEG(360));
    speed = rocket_tank_path_target_speed_gp * g_frame_time;
    if (FastDiffRots(yaw, tank->rot.z) > DEG(15)) {
        speed = g_frame_time;
    }
    ApproachValue(&vars->speed, speed, g_frame_time_sq);
    zero = 0.0f;
    vec_scale_to_length(step, &tank->rot_row0, vars->speed);
    MoveMobyWithCollision((int)tank, (int)step, 0.5f, 0.5f, zero, 0);
    if (fast_vec_dist(&tank->pos, goal) < 1.0f) {
        int steps = random_integer_below(veldin2_paths[vars->path]->count - 1) + 1;
        vars->path_point = (vars->path_point + steps) % veldin2_paths[vars->path]->count;
    }
    pace = vars->speed / (rocket_tank_track_reference_speed * g_frame_time);
    if (pace > 2.0f)
        pace = 2.0f;
    else if (pace < zero)
        pace = zero;
    track = vars->track_1;
    if (track) {
        Moby *placed;
        track->anim_speed = pace;
        placed = vars->track_1;
        qcopy(&placed->rot, &tank->rot);
        qcopy(&placed->pos, &tank->pos);
    }
    track = vars->track_2;
    if (track) {
        Moby *placed;
        track->anim_speed = pace;
        placed = vars->track_2;
        qcopy(&placed->rot, &tank->rot);
        qcopy(&placed->pos, &tank->pos);
    }
}
