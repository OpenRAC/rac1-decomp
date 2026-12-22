/* Objects of level 16 (Kalebo III): the racers' rocket and the test dummies on hoverboards, the obstacles, gates and
   buttons of the grindrails, the conveyor belts, the test dummies with their doors and rooms, the wall buttons and
   their electric barriers, the Helpdesk lady, the MineBots, the taxis and the chompers. See docs/game/kalebo3.md.
   Starts at 0x002A50F0 (was vendor_002A50F0.c). */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "overlays/shared/blarg_commander.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/plasmabot.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "asm_functions/shared_levels.h"
#include "data/level_16.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/system/memcard.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/pad.h"
#include "enums/hero_state.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "enums/game_mode.h"
#include "pvars/hoverboard.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/dialog.h"
#include "structs/flame.h"
#include "structs/gs_packet.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
extern Hero g_hero;
extern int pad0_pressed;
extern char gSpecialItems[];
extern char saved_mission_state[];
extern char voice_pool[];
extern char hero_globals_base[];
extern char special_items_base[];
extern unsigned short hero_path_constrain_pending NOT_SDA;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int kalebo3_frame_count MACRO_ADDR;
extern int *kalebo3_moby_groups[];
extern char *kalebo3_moby_array MACRO_ADDR;
extern LevelCuboid *kalebo3_level_cuboids_m __asm__("D_L16_001601AC") MACRO_ADDR;
extern CollisionHit kalebo3_coll_hit;
extern char kalebo3_zero_vec[] MACRO_ADDR;

typedef int u128 __attribute__((mode(TI)));

/* A group is a list of moby numbers; the last one has GROUP_END set. */
#define GROUP_END 0x8000
#define GROUP_MOBY(entry) ((Moby *)(kalebo3_moby_array + (((entry) & 0x7FFF) << 8)))

/* The bytes of gSpecialItems that say what the hero has done in this level. KEPT: through a struct; with numbers added
   to gSpecialItems the addresses are made in another way. */
typedef struct Kalebo3Done {
    u8 pad_00[112];
    u8 helpdesk_entered; /* 0x70 */
    u8 on_grindrail; /* 0x71 they were on a grindrail */
    u8 dummy_rooms[4]; /* 0x72 all test dummies of a room are beaten */
} Kalebo3Done;

/* These are called with their arguments in another order than they are defined with. */
extern float SpringAngle_v(void *, void *, int, float, float, float, float) __asm__("func_L00_0025CCF0");
extern float SpringAngle_spark(void *, void *, float, float, float, float, int) __asm__("func_L00_0025CCF0");
extern void spawn_explosion_v(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");
extern int Moby_PlaySound_i(int, int, void *) __asm__("func_0022ED80");
extern void BuildSphericalOffset_57(float, float, float, void *) __asm__("func_00215C00");
extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");
extern int FindNearestEligibleMoby_v(void *, void *, float, int, int, void *, int) __asm__("func_L00_00260FB0");
extern float ApproachWithVelocity_v(float, float, float, float, float *, float *) __asm__("func_00214D88");
extern void InitKnockback_v(void *, void *, int, int, int, float) __asm__("func_L00_0025D5B0");
extern void MobySpringTurn_v(void *, float, float *, float, float, float) __asm__("func_L00_002592B0");
extern int FastTweenColor_v(float, int, int) __asm__("func_001FA8A8");

/* ---- Rocket of the hoverboard race (1475) ---- */

extern char *kalebo3_part_type23_textures;

enum RaceRocketState { RACE_ROCKET_FLIES = 0, RACE_ROCKET_EXPLODES = 1 };

/* The rocket that the hero fires in the race: after 7 ticks it turns to its target, a racer. It leaves smoke and
   sparks, and explodes at what it hits. */
void race_rocket_update(Moby *m) {
    /* KEPT: a quadword copy or a zero of one of these must be a plain assignment. */
    typedef union {
        u128 quad;
        float f[4];
    } Vector;
    Vector desired, previous, velocity, random;
    HitInfo hit;
    RaceRocketVars *vars = (RaceRocketVars *)m->pvars;
    void *position;
    void *matrix;
    char *particle;
    Hero *hero;
    float yaw, pitch;
    switch (m->state) {
        case RACE_ROCKET_FLIES: {
            float step, time;
            step = g_frame_time;
            time = g_frame_time_sq;
            position = &m->pos;
            vars->age++;
            ApproachValue(&vars->speed, step * 30.0f, time * 70.0f);
            if (vars->target && *(s16 *)&vars->age > scale_ticks(7)) {
                qcopy(desired.f, &vars->target->pos);
                desired.f[2] += 0.7f;
                yaw = fast_atan2(desired.f[0] - m->pos.x, desired.f[1] - m->pos.y);
                pitch = -fast_atan2(vec_distance_xy(position, desired.f), desired.f[2] - m->pos.z);
                SpringAngle_spark(&m->rot.z, &vars->yaw_velocity, yaw, 0.03f, 0.3f, g_frame_time * DEG(550), 0);
                SpringAngle_spark(&m->rot.y, &vars->pitch_velocity, pitch, 0.03f, 0.3f, g_frame_time * DEG(550), 0);
            }
            BuildSphericalOffset(desired.f, vars->speed, m->rot.z, -m->rot.y);
            /* Smoke that stays behind, somewhere on the way of this frame. */
            random.quad = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            velocity.quad = random.quad;
            vec_scale_to_length(velocity.f, velocity.f, random_float_between(0.1f, 0.2f) * g_frame_time);
            vec_scale_to_length(previous.f, desired.f, -random_float_between(g_frame_time * 0.1f, g_frame_time));
            FastVecAdd(velocity.f, velocity.f, previous.f);
            vec_scale_to_length(previous.f, desired.f, random_float_between(0.0f, 1.0f) * vars->speed);
            FastVecAdd(previous.f, previous.f, position);
            particle = spawn_cloud_particle(previous.f, velocity.f, scale_ticks(60), 127, 0x606060, 3, 40000.0f,
                                            1000.0f, 1.0f, -0.0002f, 0.0f);
            if (particle) {
                unsigned char texture = *(unsigned char *)kalebo3_part_type23_textures;
                particle[3] = 68; /* PART_BLENDS */
                particle[2] = texture;
            }
            matrix = &m->rot_row0;
            spawn_cloud_particle(position, velocity.f, scale_ticks(6), 127, 0xB0B0B0, 3, 40000.0f, 1000.0f, 1.0f,
                                 -0.0004f, 0.0f);
            /* And a spark to a random side. */
            random.quad = 0;
            random.f[2] = 0.02f;
            transform_vector_by_basis(random.f, random.f, matrix);
            rotate_vector_around_axis(random.f, random.f, matrix, random_angle_radians());
            spawn_spark_particle(previous.f, random.f, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(5), 1, 20000.0f);
            qcopy(previous.f, position);
            FastVecAdd(position, position, desired.f);
            /* It left the level. */
            if (m->pos.x < 2.0f || m->pos.y < 2.0f || m->pos.z < 2.0f) {
                goto remove;
            }
            {
                int explodes;
                hit.flags = HIT_FROM_HERO;
                explodes = RACE_ROCKET_EXPLODES;
                hit.source = m;
                hit.damage = 1.0f;
                hit.has_push = explodes;
                qcopy(&hit.push, desired.f);
                vec_set_length_xy(&hit.push, &hit.push, 1.0f);
                hero = &g_hero;
                hit.push.f[2] = 1.0f;
                hit.push.f[3] = HIT_PUSH_MARK;
                hit.kind = HIT_KIND_BLAST;
                hit.source_class = *(u16 *)&m->oclass;
                hit.strength = explodes;
                if (coll_line(previous.f, position, 0, (int)hero->moby, &hit)) {
                    CollisionHit *result = &kalebo3_coll_hit;
                    Moby *hit_moby = (Moby *)result->moby;
                    if (hit_moby) {
                        if (hit_moby == hero->moby || hit_moby == vars->owner) {
                            break;
                        }
                    } else if (result->surface <= 0) { /* nor the level (assumed) */
                        break;
                    }
                    qcopy(position, &result->point);
                    m->state = explodes;
                } else if (FastDecTimer(&vars->life) || vec_distance_xy(position, &hero->motion.pos) > 60.0f) {
                remove:
                    DeleteMoby(m);
                }
            }
            break;
        }
        case RACE_ROCKET_EXPLODES:
            spawn_explosion_v(m, kalebo3_zero_vec, 0, 0.0f, 0.0f, 3, 3, 5, 1.0f, 0.5f, 4.0f, 0, 0.7f, 7.0f, 0, 0, -1,
                              0);
            DeleteMoby(m);
            break;
    }
}

/* ---- Obstacle of a grindrail (257) ---- */

typedef struct RailObstacleVars {
    s32 start_volume; /* 0x00 cuboid; it starts when the hero comes into it; -1 none */
    s32 path; /* 0x04 two points in all that are placed (measured); -1 none */
    f32 speed; /* 0x08 per second */
    f32 step; /* 0x0C what `progress` gains in a frame */
    union {
        f32 f;
        s32 i;
    } progress; /* 0x10 on the path, in points. KEPT: written as a float, zeroed as an int */
    s16 sound; /* 0x14 its voice */
    s16 passed; /* 0x16 it came near the hero and made its sound */
} RailObstacleVars;

enum RailObstacleState {
    RAIL_OBSTACLE_STARTS = 0,
    RAIL_OBSTACLE_WAITS = 1,
    RAIL_OBSTACLE_MOVES = 2,
    RAIL_OBSTACLE_AWAY = 3 /* until the hero is off the rail and nobody looks */
};

/* Something that crosses the grindrail: it starts when the hero on the rail comes into its cuboid, goes along its path
   once, and hides. It comes back when they have left the rail, so that they can try again. */
void rail_obstacle_update(unsigned char *moby) {
    Moby *m = (Moby *)moby;
    RailObstacleVars *vars = (RailObstacleVars *)m->pvars;
    LevelPath *path = (LevelPath *)kalebo3_path_table[vars->path];
    switch (m->state) {
        case RAIL_OBSTACLE_STARTS:
            if (vars->start_volume == -1 || vars->path == -1) {
                DeleteMoby(m);
                break;
            }
            vars->step = vars->speed * g_frame_time / fast_vec_dist(&path->points[0], &path->points[1]);
            m->state = RAIL_OBSTACLE_WAITS;
            m->update_dist = 100;
            m->command = 0;
            break;
        case RAIL_OBSTACLE_WAITS: {
            Hero *hero = &g_hero;
            if (hero->state.control_mode != HERO_MODE_GRIND) {
                break;
            }
            if (is_point_in_cuboid(&hero->motion.body_center, vars->start_volume)) {
                m->state = RAIL_OBSTACLE_MOVES;
                vars->passed = 0;
            }
            break;
        }
        case RAIL_OBSTACLE_MOVES:
            vars->progress.f += vars->step;
            if ((float)(path->count - 1) <= vars->progress.f) {
                m->update_dist = 255;
                m->state = RAIL_OBSTACLE_AWAY;
            } else {
                sample_camera_path(path, 0, &m->pos, &m->rot.x, 0, vars->progress.f);
            }
            /* The hero has run into it (assumed): it does not hit them again. */
            if (m->command) {
                m->collision = 0;
            }
            if (!voice_is_playing((int)m, vars->sound)) {
                vars->sound = Moby_PlaySound_i(0, VOICE_LOOPS, m);
            }
            if (vars->passed == 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) < 7.0f) {
                vars->passed = 1;
                Moby_PlaySound(1, 0, (int)m);
            }
            break;
        case RAIL_OBSTACLE_AWAY:
            /* The camera does not see it any more. */
            if (m->visible == 0) {
                m->visible = 0;
                m->collision = 0;
                m->flags |= MOBY_HIDDEN;
            }
            if (g_hero.state.control_mode != HERO_MODE_GRIND) {
                float sphere[4];
                qcopy(sphere, &path->points[0]);
                sphere[3] = 3.0f;
                if (FastBSphereCheck(sphere, 64.0f) == -1) {
                    m->command = 0;
                    vars->progress.i = 0;
                    sample_camera_path(path, 0, &m->pos, &m->rot.x, 0, vars->progress.f);
                    m->visible = 1;
                    m->flags &= ~MOBY_HIDDEN;
                    m->collision = m->pclass->collision;
                    vars->passed = 0;
                    m->state = RAIL_OBSTACLE_WAITS;
                }
            }
            break;
    }
}

/* ---- Chickens near the hoverboard ---- */

extern float reposition_effect_velocity_elevation_degrees SDATA(reposition_effect_velocity_elevation_degrees);
extern float reposition_effect_velocity_scale_range_start SDATA(reposition_effect_velocity_scale_range_start);
extern float reposition_effect_velocity_scale_range_end SDATA(reposition_effect_velocity_scale_range_end);
extern float reposition_effect_spawn_z_offset SDATA(reposition_effect_spawn_z_offset);
extern float reposition_effect_radius_range_start SDATA(reposition_effect_radius_range_start);
extern float reposition_effect_radius_range_end SDATA(reposition_effect_radius_range_end);

/* The vars of a chicken as far as they are used here; all of them are in
   src/overlays/shared/morphoray_chicken_and_drones.c. */
typedef struct ChickenVars {
    u8 pad_00[102];
    s16 wait_timer; /* 0x66 before it moves again */
    u8 pad_68[16];
    f32 health; /* 0x78 */
} ChickenVars;

/* Moby.state of a chicken, from the same file. */
#define CHICKEN_RUNS 4
#define CHICKEN_GONE 6

/* Lets a chicken that was gone run out of the teleporter, at `place`. If there is something in the way it bursts
   again: only four feathers fly up (chicken_relocator_update in gadgetron_ceo_and_env_maps.c). */
void let_chicken_out(Moby *m, void *place) {
    float origin[4];
    float pos[4];
    float vel[4];
    float out[4];
    float a, b, radius, speed;
    int i;
    ChickenVars *vars;
    *(u128 *)origin = *(u128 *)place;
    {
        float *start = origin;
        qcopy(&m->pos, start);
        qcopy(pos, start);
    }
    /* BUG: this raises the wrong copy: the test below is made with `pos`, on the ground (assumed). */
    origin[2] += 0.3f;
    if (coll_sphere(0.2f, pos, 0, m)) {
        float *feather_pos = out;
        float *feather_velocity = vel;
        i = 3;
        do {
            radius = random_float_between(reposition_effect_radius_range_start, reposition_effect_radius_range_end);
            a = random_angle_radians();
            b = random_angle_radians();
            BuildSphericalOffset_57(radius, a, b, feather_pos);
            out[2] += reposition_effect_spawn_z_offset;
            FastVecAdd(feather_pos, feather_pos, &m->pos);
            speed = random_float_between(reposition_effect_velocity_scale_range_start * g_frame_time,
                                         reposition_effect_velocity_scale_range_end * g_frame_time);
            b = random_angle_radians();
            BuildSphericalOffset_57(speed, b, reposition_effect_velocity_elevation_degrees * DEG_TO_RAD,
                                    feather_velocity);
            speed = random_float_between(3.5f, 5.5f);
            vel[2] = speed * g_frame_time;
            spawn_feather_moby(m, feather_pos, feather_velocity);
        } while (--i >= 0);
        Moby_PlaySound_i(1, 0, m);
    } else {
        vars = (ChickenVars *)m->pvars;
        vars->health = 1.0f;
        if (m->next_seq != 2) {
            MobyBlendAnimation(m, 2, 0, 1);
        }
        m->flags = (m->flags | MOBY_IS_TARGET) & (u16) ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        m->collision = m->pclass->collision;
        m->state = CHICKEN_RUNS;
        vars->wait_timer = scale_ticks(180);
    }
}

/* Is only the place of this chicken left? chicken_relocator_update looks for such a one. */
int is_chicken_gone(Moby *moby) {
    return moby->state == CHICKEN_GONE;
}


/* ---- Bomb of a test dummy (281) ---- */

typedef struct ThrownBombVars {
    ColorFade fade; /* 0x00 it blinks red before it bursts */
    Vec4 velocity; /* 0x10 per frame */
    Moby *owner; /* 0x20 who threw it; in the air it goes through them */
    f32 gravity; /* 0x24 per frame */
    s32 timer; /* 0x28 frames until it bursts */
} ThrownBombVars;

enum ThrownBombState { THROWN_BOMB_FLIES = 1, THROWN_BOMB_RESTS = 2, THROWN_BOMB_BURSTS = 3 };

/* A bomb that a test dummy throws: it flies, loses most of its speed when it bounces, and bursts a moment after it
   came to rest, or when its time is over. */
void test_dummy_bomb_update(Moby *m) {
    float previous[4], normal[4];
    ThrownBombVars *vars = (ThrownBombVars *)m->pvars;

    switch (m->state) {
        case THROWN_BOMB_FLIES:
            /* KEPT: no pointers to m->pos and vars->velocity in variables; the compiler makes them by itself, in other
               places. */
            qcopy(previous, &m->pos);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            /* It touched something on its way. */
            if (coll_line(previous, &m->pos, COLL_NO_LEVEL | COLL_MOVES, (int)vars->owner, 0)) {
                vec_scale_to_length(normal, &kalebo3_coll_hit.normal, 1.0f);
                if (FastVecDot(normal, &vars->velocity) < 0.0f) {
                    reflect_vector(&vars->velocity, &vars->velocity, normal);
                    FastVecScale(&vars->velocity, &vars->velocity, 0.25f);
                }
            }
            /* Is it in the ground or a wall? A ball of 0.333 is pushed out. */
            if (coll_sphere(0.333f, &m->pos, COLL_NO_SHAPES, 0)) {
                vec_scale_to_length(normal, &kalebo3_coll_hit.normal, 0.333f);
                if (FastVecDot(normal, &vars->velocity) < 0.0f) {
                    reflect_vector(&vars->velocity, &vars->velocity, normal);
                    FastVecScale(&vars->velocity, &vars->velocity, 0.25f);
                }
                qcopy(&m->pos, &kalebo3_coll_hit.point);
                m->pos.z += normal[2];
                if (normal[2] >= 0.3f && FastVecLength(&vars->velocity) < g_frame_time * 0.25f) {
                    m->state = THROWN_BOMB_RESTS;
                    vars->timer = scale_ticks(90);
                }
            }
            if (fast_dec_timer(&vars->timer)) {
                m->state = THROWN_BOMB_BURSTS;
            } else if (vars->timer < scale_ticks(45) && vars->timer % scale_ticks(10) == 0) {
                vars->fade.color[0] = 250;
                StartColorFade(m, &vars->fade);
            }
            vars->velocity.f[2] -= vars->gravity;
            break;
        case THROWN_BOMB_RESTS:
            if (fast_dec_timer(&vars->timer)) {
                m->state = THROWN_BOMB_BURSTS;
            } else if (vars->timer < scale_ticks(61) && vars->timer % scale_ticks(20) == 0) {
                vars->fade.color[0] = 250;
                StartColorFade(m, &vars->fade);
            }
            break;
        case THROWN_BOMB_BURSTS:
            Moby_PlaySound_i(0, 0, m);
            /* It hurts within 1.5. */
            spawn_explosion_v(m, kalebo3_zero_vec, 0, 1.5f, 1.0f, 7, 10, 20, 3.0f, 1.7f, 4.0f, -1, 1.0f, 7.0f, 0, 7, -1,
                              0);
            DeleteMoby(m);
            return;
    }
    StepColorFade(m, &vars->fade);
}

/* Throws a bomb from `pos` with a velocity and a gravity per frame; it bursts after `timer` frames. test_dummy_update
   has worked them out so that it lands on the target. */
unsigned char *spawn_test_dummy_bomb(Moby *owner, void *pos, float *velocity, int timer, float gravity) {
    Moby *bomb = CreateMoby(MOBY_CLASS_TEST_DUMMY_BOMB);
    if (bomb != 0) {
        ThrownBombVars *vars = (ThrownBombVars *)bomb->pvars;
        bomb->update_dist = 255;
        bomb->visible = 1;
        bomb->state = THROWN_BOMB_FLIES;
        bomb->draw_dist = 255;
        vars->owner = owner;
        vars->gravity = gravity;
        vars->timer = timer;
        vars->fade.in_ticks = scale_ticks(5);
        vars->fade.out_ticks = scale_ticks(15);
        qcopy(&bomb->pos, pos);
        qcopy(&vars->velocity, velocity);
        bomb->rot.x = random_float_between(-180.0f, 180.0f) * DEG_TO_RAD;
        bomb->rot.z = fast_atan2(velocity[0], velocity[1]) + DEG(90);
        moby_build_matrix(bomb);
    }
    return (unsigned char *)bomb;
}

/* ---- Rocket to pick up on the race track (470) ---- */

extern void initialize_rocket_pickup_glow(Moby *);
extern void draw_rocket_pickup_glow(Moby *);

#define GLOW_SPRITES 4

/* Four sprites glow around it. Each turns, and gets bright and faint again. */
typedef struct RocketPickupVars {
    f32 angle[GLOW_SPRITES]; /* 0x00 0 to 255 is a full turn */
    f32 spin[GLOW_SPRITES]; /* 0x10 per frame */
    s32 timer[GLOW_SPRITES]; /* 0x20 from 255 ticks down to 0, again and again */
    f32 size[GLOW_SPRITES]; /* 0x30 */
} RocketPickupVars;

/* A rocket that lies on the race track: it turns and glows. The hero's code (src/overlays/shared/hero_gadget_use.c)
   gives them a shot when they ride through it. It is not hidden then: Moby.command counts down the 300 frames until it
   works again. */
void rocket_pickup_update(Moby *moby) {
    enum { ROCKET_PICKUP_STARTS = 0, ROCKET_PICKUP_SPINS = 1 };
    switch (moby->state) {
        case ROCKET_PICKUP_STARTS: {
            float ground;
            float distance;
            initialize_rocket_pickup_glow(moby);
            moby->scale = moby->scale * 0.9f;
            /* One that was placed near the ground floats 0.9 over it. */
            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            distance = absolute_float(ground - moby->pos.z);
            if (distance < 1.0f) {
                moby->pos.z = ground + 0.9f;
            }
            moby->state = ROCKET_PICKUP_SPINS;
            break;
        }
        case ROCKET_PICKUP_SPINS:
            moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(240));
            draw_rocket_pickup_glow(moby);
            break;
    }
}

/* The four sprites start at random angles, and each a quarter of the time after the one before. */
void initialize_rocket_pickup_glow(Moby *moby) {
    RocketPickupVars *vars = (RocketPickupVars *)moby->pvars;
    float *angle = (float *)vars;
    int *timer;
    int i;
    int ticks;
    for (i = GLOW_SPRITES - 1; i >= 0; i--, angle++) {
        *angle = (float)random_integer_below(255);
    }
    timer = &vars->timer[0];
    vars->spin[0] = -1.0f;
    vars->spin[1] = -2.25f;
    vars->spin[2] = 1.25f;
    vars->spin[3] = 2.5f;
    ticks = 63;
    for (i = GLOW_SPRITES - 1; i >= 0; i--, timer++) {
        *timer = scale_ticks(ticks);
        ticks += 64;
    }
    vars->size[0] = 3.5f;
    vars->size[1] = 4.2f;
    vars->size[3] = 3.5f;
    vars->size[2] = 4.2f;
}

/* Draws the four sprites for this frame, one behind the other on the line to the camera, a little behind the rocket. */
void draw_rocket_pickup_glow(Moby *m) {
    RocketPickupVars *vars = (RocketPickupVars *)m->pvars;
    float pos[4] __attribute__((aligned(16)));
    float step[4] __attribute__((aligned(16)));
    int i, color;
    float brightness;

    m->pos.z += 0.1f;
    FastVecSub(pos, kalebo3_camera_pos, &m->pos);
    vec_scale_to_length(pos, pos, -0.3f);
    vec_scale_to_length(step, pos, 0.1f);
    FastVecAdd(pos, pos, &m->pos);
    m->pos.z -= 0.1f;
    for (i = 0; i < GLOW_SPRITES; i++) {
        float angle = vars->angle[i] + vars->spin[i];
        vars->angle[i] = angle;
        if (255.0f <= angle) {
            vars->angle[i] = angle - 255.0f;
        } else if (angle <= 0.0f) {
            vars->angle[i] = angle + 255.0f;
        }
        if (fast_dec_timer(&vars->timer[i])) {
            vars->timer[i] = scale_ticks(255);
        }
        brightness = IntToFloat(scale_ticks(255) - vars->timer[i]);
        brightness = brightness / (float)scale_ticks(255);
        /* The two colours differ in alpha only: 0x40 in the middle of the time, 0x28 at its ends. */
        color = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - brightness));
        spawn_timed_sprite_particle(pos, color, truncate_float_to_s32_r(vars->angle[i]) & 0xFF, 53, 1, 2, 0,
                                    vars->size[i]);
        FastVecAdd(pos, pos, step);
    }
}

/* ---- Conveyor belt (471) ---- */

extern float conveyor_belt_base_speed SDATA(conveyor_belt_base_speed);

/* A belt is a group of plates. Only one plate of it has the numbers of the cuboids, and works for all of them
   (measured). */
typedef struct ConveyorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 what stands on a plate moves with the belt */
    s32 volume; /* 0x60 cuboid of the whole belt, where the glow is drawn; -1: not the plate that works */
    s32 forward_volume; /* 0x64 at one end: the hero there makes the belt run forward, away from them */
    s32 back_volume; /* 0x68 at the other end: and here back */
    f32 speed; /* 0x6C per frame, below 0 forward */
    f32 scroll; /* 0x70 of the texture, 0 to 1 */
    s32 voice; /* 0x74 the hum, -1 none */
} ConveyorVars;

enum ConveyorState { CONVEYOR_STARTS = 0, CONVEYOR_RUNS_BACK = 1, CONVEYOR_RUNS_FORWARD = 2 };

extern void draw_conveyor_belt_strips(Moby *);
extern void update_conveyor_group_voice(Moby *);
extern void update_conveyor_group_motion_transforms(int, void *);

/* Conveyor belt: it runs forward or back, always away from the end where the hero came to it last. It carries what
   stands on it, and has a glow with a picture that moves along. */
void conveyor_belt_471_update(Moby *m) {
    ConveyorVars *vars = (ConveyorVars *)m->pvars;
    float step[4];
    float target;
    int back = CONVEYOR_RUNS_BACK;
    switch (m->state) {
        case CONVEYOR_STARTS:
            vars->ride.flags |= MOBY_RIDE_FULL_STEP;
            m->visible = 0;
            m->flags |= back; /* MOBY_HIDDEN */
            if (vars->volume == -1) {
                m->flags |= MOBY_NO_UPDATE;
            } else {
                m->state = CONVEYOR_RUNS_FORWARD;
            }
            vars->voice = -1;
            break;
        case CONVEYOR_RUNS_FORWARD:
            target = -(conveyor_belt_base_speed * g_frame_time);
            if (vars->speed != target) {
                ApproachValue(&vars->speed, target, g_frame_time_sq * 12.0f);
                vec_scale_to_length(step, &m->rot_row0, vars->speed);
                update_conveyor_group_motion_transforms(m->group, step);
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->back_volume)) {
                m->state = back;
            }
            AddDrawCallback(draw_conveyor_belt_strips, m);
            break;
        case CONVEYOR_RUNS_BACK:
            target = conveyor_belt_base_speed * g_frame_time;
            if (vars->speed != target) {
                ApproachValue(&vars->speed, target, g_frame_time_sq * 12.0f);
                vec_scale_to_length(step, &m->rot_row0, vars->speed);
                update_conveyor_group_motion_transforms(m->group, step);
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->forward_volume)) {
                m->state = CONVEYOR_RUNS_FORWARD;
            }
            AddDrawCallback(draw_conveyor_belt_strips, m);
            break;
    }
    if (m->state) {
        update_conveyor_group_voice(m);
    }
}

/* Lets the hum of the belt come from the plate nearest to the camera, while that is within 64. */
void update_conveyor_group_voice(Moby *m) {
    short *entry = (short *)kalebo3_moby_groups[m->group];
    ConveyorVars *vars = (ConveyorVars *)m->pvars;
    Moby *nearest = 0;
    float best = 1024.0f;
    float up[4];
    if (entry == 0) {
        return;
    }
    do {
        Moby *other = GROUP_MOBY(*(unsigned short *)entry);
        if (other->oclass == MOBY_CLASS_CONVEYOR_BELT_471) {
            float distance = fast_vec_dist(kalebo3_camera_pos, &other->pos);
            if (distance < best) {
                nearest = other;
                best = distance;
            }
        }
    } while (*entry++ >= 0);
    if (fast_vec_dist(&nearest->pos, kalebo3_camera_pos) < 64.0f) {
        int voice = vars->voice;
        VoicePoolRow *row;
        if (voice >= 0) {
            Moby *owner;
            row = (VoicePoolRow *)(VIA_BASE(voice_pool) + voice * sizeof(SoundVoice));
            owner = row->owner;
            if (owner && owner->oclass == MOBY_CLASS_CONVEYOR_BELT_471) {
                vec_scale_to_length(up, &nearest->rot_row2, 2.5f);
                FastVecAdd(VIA_BASE(voice_positions) + vars->voice * 112, up, &nearest->pos);
                /* KEPT: VOICE_ROW(vars->voice)->owner, from a neighbour. */
                *(Moby **)(hero_globals_base + 165 + vars->voice * 112) = nearest;
                return;
            }
        }
        voice = Moby_PlaySound_i(0, VOICE_LOOPS | VOICE_STAYS | VOICE_NO_PAN, nearest);
        vars->voice = voice;
        if (voice >= 0) {
            vec_scale_to_length(up, &m->rot_row2, 2.5f);
            FastVecAdd(VIA_BASE(voice_positions) + vars->voice * 112, up, &m->pos);
        }
    }
}

/* Gives every plate of the belt the step that it carries things by. */
void update_conveyor_group_motion_transforms(int group, void *step) {
    short *entry = (short *)kalebo3_moby_groups[group];
    if (entry) {
        do {
            Moby *moby = GROUP_MOBY(*(unsigned short *)entry);
            if (moby->oclass == MOBY_CLASS_CONVEYOR_BELT_471) {
                get_moby_ride_from_poses(&((ConveyorVars *)moby->pvars)->ride, step, &moby->rot, &moby->rot);
            }
        } while (*entry++ >= 0);
    }
}

extern float conveyor_belt_pulse_uvs[][2], conveyor_belt_scrolling_uvs[][2], conveyor_belt_quad_points[][4];
extern int conveyor_belt_pulse_color_start SDATA(conveyor_belt_pulse_color_start);
extern int conveyor_belt_pulse_color_end SDATA(conveyor_belt_pulse_color_end);
extern int conveyor_belt_scrolling_vertex_color SDATA(conveyor_belt_scrolling_vertex_color);
extern int conveyor_belt_pulse_texture_id SDATA(conveyor_belt_pulse_texture_id);
extern int conveyor_belt_scrolling_texture_id SDATA(conveyor_belt_scrolling_texture_id);
extern int conveyor_belt_alpha_blend_a_selector SDATA(conveyor_belt_alpha_blend_a_selector);
extern int conveyor_belt_alpha_blend_b_selector SDATA(conveyor_belt_alpha_blend_b_selector);
extern int conveyor_belt_alpha_blend_c_selector SDATA(conveyor_belt_alpha_blend_c_selector);
extern int conveyor_belt_alpha_blend_d_selector SDATA(conveyor_belt_alpha_blend_d_selector);

/* Draws the glow of the belt in its cuboid: tiles in a row, each with a picture that gets bright and faint again, and
   over it one that moves along with the belt. The first and the last tile fade out. */
void draw_conveyor_belt_strips(Moby *m) {
    WorldQuad quads[2]; /* the pulsing picture and the moving one */
    ConveyorVars *vars = (ConveyorVars *)m->pvars;
    /* The first axis of the cuboid is half of its length; the numbers in a quad go from -1 to 1 along it. */
    float length = FastVecLength(&kalebo3_level_cuboids_m[vars->volume]) * 2.001f;
    int count = truncate_float_to_s32_r(length);
    float step = 2.0f / length;
    int period, pulse, color, limit, j;
    float phase;
    long blend, filter;
    vars->scroll = vars->scroll + vars->speed;
    if (vars->scroll > 1.0f) {
        vars->scroll -= 1.0f;
    } else if (vars->scroll < 0.0f) {
        vars->scroll += 1.0f;
    }
    blend = GS_BLEND_FIXED(128);
    period = scale_ticks(120);
    filter = GS_TEX1_SMOOTH;
    limit = count + 2;
    phase = IntToFloat(kalebo3_frame_count % period);
    phase = phase / IntToFloat(period);
    phase = FastSin(phase * 6.28318f - 3.14159f) * 0.5f + 0.5f;
    pulse = FastTweenColor(conveyor_belt_pulse_color_start, conveyor_belt_pulse_color_end, phase);
    color = conveyor_belt_scrolling_vertex_color;
    quads[0].tex0 = GetEffectTex(conveyor_belt_pulse_texture_id);
    quads[0].alpha = (long)conveyor_belt_alpha_blend_a_selector | ((long)conveyor_belt_alpha_blend_b_selector << 2) |
                     ((long)conveyor_belt_alpha_blend_c_selector << 4) |
                     ((long)conveyor_belt_alpha_blend_d_selector << 6) | blend;
    quads[0].tex1 = filter;
    quads[0].clamp = GS_CLAMP_REPEAT;
    quads[1].tex0 = GetEffectTex(conveyor_belt_scrolling_texture_id);
    quads[1].alpha = (long)conveyor_belt_alpha_blend_a_selector | ((long)conveyor_belt_alpha_blend_b_selector << 2) |
                     ((long)conveyor_belt_alpha_blend_c_selector << 4) |
                     ((long)conveyor_belt_alpha_blend_d_selector << 6) | blend;
    quads[1].tex1 = filter;
    quads[1].clamp = GS_CLAMP_REPEAT;
    {
        int corner;
        for (corner = 0; corner < 4; corner++) {
            quads[0].uv[corner][0] = conveyor_belt_pulse_uvs[corner][0];
            quads[0].uv[corner][1] = conveyor_belt_pulse_uvs[corner][1];
            quads[1].uv[corner][0] = conveyor_belt_scrolling_uvs[corner][0] - vars->scroll;
            quads[1].uv[corner][1] = conveyor_belt_scrolling_uvs[corner][1];
            quads[0].color[corner] = pulse;
            quads[1].color[corner] = color;
            qcopy(quads[0].corner[corner], conveyor_belt_quad_points[corner]);
            qcopy(quads[1].corner[corner], conveyor_belt_quad_points[corner]);
            /* The first tile starts one tile before the belt. KEPT: from quads[0] on to the same corner of
               quads[1]. */
            if (corner < 2) {
                float *point = quads[0].corner[corner];
                point[0] -= step;
                point[sizeof(WorldQuad) / sizeof(float)] -= step;
            }
        }
    }
    {
        int tile;
        for (tile = 0; tile < limit; tile++) {
            if (tile == 0) {
                quads[0].color[1] = 0;
                quads[0].color[0] = 0;
                quads[1].color[1] = 0;
                quads[1].color[0] = 0;
            } else if (tile == count + 1) {
                quads[0].color[3] = 0;
                quads[0].color[2] = 0;
                quads[1].color[3] = 0;
                quads[1].color[2] = 0;
            } else if (tile == 1) {
                quads[0].color[1] = pulse;
                quads[0].color[0] = pulse;
                quads[1].color[1] = color;
                quads[1].color[0] = color;
            }
            draw_world_quad(&quads[0], &kalebo3_level_cuboids_m[vars->volume], 0);
            draw_world_quad(&quads[1], &kalebo3_level_cuboids_m[vars->volume], 0);
            {
                float *point = quads[0].corner[0];
                for (j = 3; j >= 0; j--) {
                    float pulse_x = *point + step, moving_x = point[sizeof(WorldQuad) / sizeof(float)] + step;
                    *point = pulse_x;
                    point[sizeof(WorldQuad) / sizeof(float)] = moving_x;
                    point += 4;
                }
            }
        }
    }
}


/* ---- Test dummy (541) ---- */

/* What a test dummy does. It holds something for that. */
enum TestDummyKind {
    TEST_DUMMY_THROWS_BOMBS = 0,
    TEST_DUMMY_CHARGES = 1, /* up and down its path, and hits who is in the way */
    TEST_DUMMY_SPRAYS_FIRE = 2
};

/* Classes of what they hold. */
#define TEST_DUMMY_HOLDS_THROWER 863
#define TEST_DUMMY_HOLDS_CHARGER 884
#define TEST_DUMMY_HOLDS_SPRAYER MOBY_CLASS_TEST_DUMMY_PYROCITOR

enum TestDummyState {
    TEST_DUMMY_STARTS = 0,
    TEST_DUMMY_WAITS = 1, /* until activate_test_dummy_group */
    TEST_DUMMY_COMES_OUT = 2, /* through its door, to the first point of its path */
    TEST_DUMMY_GOES_TO_THROW = 3, /* to the other point of its path */
    TEST_DUMMY_THROWS = 4,
    TEST_DUMMY_RUNS = 5, /* along its path, and hits */
    TEST_DUMMY_TURNS = 6, /* at a point of its path */
    TEST_DUMMY_GOES_TO_SPRAY = 7,
    TEST_DUMMY_SPRAYS = 8,
    TEST_DUMMY_IS_HIT = 9, /* turns to the hero, then goes on with what it did */
    TEST_DUMMY_BURSTS = 10,
    TEST_DUMMY_FALLS = 11 /* the next one comes down behind the door */
};

/* Animations of a test dummy, by what it does while they play. */
enum TestDummyAnim {
    TEST_DUMMY_ANIM_SPRAY = 1,
    TEST_DUMMY_ANIM_WALK_WITH_FIRE = 3,
    TEST_DUMMY_ANIM_HIT = 8,
    TEST_DUMMY_ANIM_STAND = 9,
    TEST_DUMMY_ANIM_START_RUN = 10,
    TEST_DUMMY_ANIM_RUN = 11,
    TEST_DUMMY_ANIM_THROW = 21,
    TEST_DUMMY_ANIM_WALK_WITH_BOMB = 23
};

typedef struct TestDummyVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    TargetLock lock; /* 0x070 */
    s32 kind; /* 0x0C0 TestDummyKind */
    s32 path; /* 0x0C4 the one that throws and the one that sprays use only its first two points */
    s32 lives; /* 0x0C8 how many more come after this one */
    s32 door_group; /* 0x0CC */
    s32 aim_places[2]; /* 0x0D0 cuboids: where it throws from each end of its path when it does not aim at the hero */
    s32 room_path; /* 0x0D8 round the room: it aims only at who is in there */
    s32 point; /* 0x0DC of the path */
    Vec4 home; /* 0x0E0 */
    s32 timer; /* 0x0F0 */
    u8 pad_F4[4];
    Moby *door; /* 0x0F8 */
    f32 velocity; /* 0x0FC per frame; in TEST_DUMMY_TURNS that of its angle */
    f32 turn_velocity; /* 0x100 */
    Moby *held; /* 0x104 */
    s32 direction; /* 0x108 1 or -1: which way it goes along its path */
    f32 hit_yaw; /* 0x10C to the hero who hit it */
    union {
        u8 state;
        s32 word;
    } after_hit; /* 0x110 the state to go on with. KEPT: written as a word, read as a byte */
    s32 anim_after_hit; /* 0x114 */
    s32 glow_frame; /* 0x118 the last frame in which the glow of its group was drawn */
    f32 glow_phase; /* 0x11C an angle */
    FlameShots flame; /* 0x120 */
    Manip big_head; /* 0x140 for the cheat */
} TestDummyVars;

extern int test_dummy_hold_joint SDATA(test_dummy_hold_joint);
extern float test_dummy_bomb_horizontal_launch_speed SDATA(test_dummy_bomb_horizontal_launch_speed);
extern float test_dummy_path_movement_speed_limit_gp SDATA(test_dummy_path_movement_speed_limit_gp);
extern float test_dummy_spray_range_gp SDATA(test_dummy_spray_range_gp);
extern void update_test_dummy_damage_and_respawn(Moby *);
extern void *find_nearest_test_dummy_door(int, void *);
extern void refresh_test_dummy_door_timer(Moby *);
extern int move_test_dummy_toward_position_and_heading(Moby *, void *, float);

/* KEPT: the last two arguments are the other way round than spawn_test_dummy_bomb has them; the game sets them in this
   order. */
extern unsigned char *spawn_test_dummy_bomb_r(int, void *, float *, float, int) __asm__("func_L16_002C75D0");

/* Test dummy: comes out of its door when the hero is in the room, and attacks in its own way. When it bursts, another
   one comes down behind the door, as often as `lives` says. */
void test_dummy_update(Moby *moby) {
    /* KEPT: some copies of these are plain assignments of a quadword. */
    typedef union {
        u128 quad;
        float f[4];
    } Vector;
    Vector target, from, velocity;
    HitInfo hit;
    TestDummyVars *vars = (TestDummyVars *)moby->pvars;
    LevelPath *path;

    update_test_dummy_damage_and_respawn(moby);
    path = (LevelPath *)kalebo3_path_table[vars->path];
    apply_big_head_cheat(2.5f, (int)moby, 2, &vars->big_head);
    switch (moby->state) {
        case TEST_DUMMY_STARTS:
            vars->info.morph = 1; /* the Morph-o-Ray may take it */
            /* BUG: with `lives` more to come there are lives + 1 dummies; the bolts are shared out by one less. */
            if (vars->lives > 0) {
                moby->bolts /= vars->lives;
            }
            moby->state = TEST_DUMMY_WAITS;
            moby->visible = 0;
            moby->flags |= MOBY_HIDDEN;
            if (random_integer_below(2)) {
                moby->flags |= MOBY_MIRRORED;
            }
            vars->info.weight = 1;
            vars->info.max_health = 2;
            vars->info.health = 2.0f;
            vars->glow_phase = random_angle_radians();
            vars->door = find_nearest_test_dummy_door(vars->door_group, &moby->pos);
            qcopy(&vars->home, &moby->pos);
            switch (vars->kind) {
                case TEST_DUMMY_THROWS_BOMBS:
                    vars->held = CreateMoby(TEST_DUMMY_HOLDS_THROWER);
                    break;
                case TEST_DUMMY_CHARGES:
                    vars->held = CreateMoby(TEST_DUMMY_HOLDS_CHARGER);
                    break;
                case TEST_DUMMY_SPRAYS_FIRE:
                    vars->held = CreateMoby(TEST_DUMMY_HOLDS_SPRAYER);
                    reset_flame_shots(&vars->flame);
                    break;
            }
            if (vars->held) {
                vars->held->flags |= MOBY_OWN_MATRIX;
                vars->held->draw_dist = 64;
                vars->held->update_dist = 0;
                vars->held->visible = 1;
            }
            break;
        case TEST_DUMMY_WAITS:
            break;
        case TEST_DUMMY_COMES_OUT:
            refresh_test_dummy_door_timer(vars->door);
            target.quad = *(u128 *)&path->points[0];
            if (move_test_dummy_toward_position_and_heading(moby, target.f, moby->rot.z)) {
                vars->timer = scale_ticks(30);
                vars->point = 1;
                vars->direction = 1;
                if (vars->kind == TEST_DUMMY_THROWS_BOMBS) {
                    moby->state = TEST_DUMMY_GOES_TO_THROW;
                } else if (vars->kind == TEST_DUMMY_CHARGES) {
                    moby->state = TEST_DUMMY_RUNS;
                } else {
                    moby->state = TEST_DUMMY_GOES_TO_SPRAY;
                }
            }
            break;
        case TEST_DUMMY_GOES_TO_THROW:
            if (fast_dec_timer(&vars->timer)) {
                target.quad = *(u128 *)&path->points[vars->point];
                if (move_test_dummy_toward_position_and_heading(
                        moby, target.f,
                        fast_atan2(path->points[vars->point].x - moby->pos.x,
                                   path->points[vars->point].y - moby->pos.y))) {
                    vars->timer = scale_ticks(30);
                    moby->state = TEST_DUMMY_THROWS;
                    if (moby->next_seq != TEST_DUMMY_ANIM_THROW) {
                        MobyBlendAnimation(moby, TEST_DUMMY_ANIM_THROW, 0, scale_ticks(30));
                    }
                    /* Only every other time, at random, it aims at who is in the room. */
                    if (random_integer_below(2)) {
                        LevelPath *room = (LevelPath *)kalebo3_path_table[vars->room_path];
                        FindNearestEligibleMoby_v(moby, &vars->lock, 12.0f, 0, 0, room->points, room->count);
                    } else {
                        vars->lock.result = LOCK_NONE;
                    }
                }
            }
            break;
        case TEST_DUMMY_THROWS:
            if (vars->lock.result == LOCK_NONE) {
                qcopy(target.f, &kalebo3_level_cuboids_m[vars->aim_places[vars->point]].pos);
            } else {
                qcopy(target.f, &vars->lock.pos);
            }
            if (moby_anim_passes_frame(moby, 15.0f) && vars->held) {
                /* Its hand lets go: a bomb on a curve that comes down on the target. */
                float speed = test_dummy_bomb_horizontal_launch_speed * g_frame_time;
                float gravity = g_frame_time_sq * 10.0f;
                target.f[2] = probe_ground_height(target.f, 0, 0.5f);
                moby_point_position(vars->held, 0, from.f);
                FastVecSub(velocity.f, target.f, from.f);
                velocity.f[2] = 0.0f;
                vec_scale_to_length(velocity.f, velocity.f, speed);
                velocity.f[2] = get_jump_rise_speed(from.f, target.f, 0, speed, -gravity);
                spawn_test_dummy_bomb_r((int)moby, from.f, velocity.f, gravity, scale_ticks(300));
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                vars->point = (vars->point + 1) & 1;
                moby->state = TEST_DUMMY_GOES_TO_THROW;
                if (moby->next_seq != TEST_DUMMY_ANIM_WALK_WITH_BOMB) {
                    MobyBlendAnimation(moby, TEST_DUMMY_ANIM_WALK_WITH_BOMB, 0, scale_ticks(30));
                }
            }
            /* Until then it faces the target, after that the other end of its path. */
            if (get_moby_anim_frame(moby) < 15.0f) {
                from.quad = *(u128 *)&moby->pos;
                move_test_dummy_toward_position_and_heading(
                    moby, from.f, fast_atan2(target.f[0] - moby->pos.x, target.f[1] - moby->pos.y));
            } else {
                int point = (vars->point + 1) & 1;
                from.quad = *(u128 *)&moby->pos;
                move_test_dummy_toward_position_and_heading(
                    moby, from.f, fast_atan2(path->points[point].x - moby->pos.x, path->points[point].y - moby->pos.y));
            }
            break;
        case TEST_DUMMY_RUNS:
            if (moby->next_seq == TEST_DUMMY_ANIM_START_RUN) {
                if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    MobyBlendAnimation(moby, TEST_DUMMY_ANIM_RUN, 0, 1);
                }
            } else {
                void *position = &moby->pos;
                Hero *hero;
                FastVecSub(target.f, &path->points[vars->point], position);
                ClampVectorLength(target.f, test_dummy_path_movement_speed_limit_gp * g_frame_time);
                FastVecAdd(position, position, target.f);
                /* What it holds hits everything within a third of a metre. */
                moby_point_position(moby, test_dummy_hold_joint, from.f);
                MobySphereHitDirectional((int)moby, 0.333f, from.f, HIT_HURTS_HERO, 1.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
                hero = &g_hero;
                if (kalebo3_coll_hit_moby == (char *)hero->moby && hero->invulnerable_frames == 0) {
                    Moby_PlaySound_i(6, 0, moby);
                }
                if (FastVecLength(target.f) < 0.0001f) {
                    if (moby->next_seq != TEST_DUMMY_ANIM_STAND) {
                        MobyBlendAnimation(moby, TEST_DUMMY_ANIM_STAND, 0, scale_ticks(20));
                    }
                    moby->state = TEST_DUMMY_TURNS;
                    vars->timer = scale_ticks(60);
                    if (vars->point == 0) {
                        vars->direction = 1;
                    } else if (vars->point == path->count - 1) {
                        vars->direction = -1;
                    }
                }
            }
            break;
        case TEST_DUMMY_TURNS: {
            float *yaw = &moby->rot.z;
            int next = vars->point + vars->direction;
            float angle = fast_atan2(path->points[next].x - moby->pos.x, path->points[next].y - moby->pos.y);
            SteerAngleWithVelocity(yaw, &vars->velocity, angle, g_frame_time_sq * DEG(720), g_frame_time_sq * DEG(720),
                                   g_frame_time * DEG(1440));
            if (fast_dec_timer(&vars->timer)) {
                vars->point = next;
                if (moby->next_seq != TEST_DUMMY_ANIM_START_RUN) {
                    MobyBlendAnimation(moby, TEST_DUMMY_ANIM_START_RUN, 0, scale_ticks(10));
                }
                moby->state = TEST_DUMMY_RUNS;
            }
            break;
        }
        case TEST_DUMMY_GOES_TO_SPRAY:
            if (fast_dec_timer(&vars->timer)) {
                target.quad = *(u128 *)&path->points[vars->point];
                if (move_test_dummy_toward_position_and_heading(moby, target.f, moby->rot.z)) {
                    vars->timer = scale_ticks(30);
                    moby->state = TEST_DUMMY_SPRAYS;
                    if (moby->next_seq != TEST_DUMMY_ANIM_SPRAY) {
                        MobyBlendAnimation(moby, TEST_DUMMY_ANIM_SPRAY, 0, scale_ticks(30));
                    }
                    if (random_integer_below(2)) {
                        LevelPath *room = (LevelPath *)kalebo3_path_table[vars->room_path];
                        FindNearestEligibleMoby_v(moby, &vars->lock, 12.0f, 0, 0, room->points, room->count);
                    } else {
                        vars->lock.result = LOCK_NONE;
                    }
                }
            }
            break;
        case TEST_DUMMY_SPRAYS:
            if (vars->lock.result != LOCK_NONE) {
                target.quad = *(u128 *)&moby->pos;
                move_test_dummy_toward_position_and_heading(
                    moby, target.f, fast_atan2(vars->lock.pos.f[0] - moby->pos.x, vars->lock.pos.f[1] - moby->pos.y));
            }
            if (vars->held) {
                FlameShots *flame;
                /* The flame goes flat over the ground, the way from the dummy to its muzzle. */
                moby_point_position(vars->held, 0, target.f);
                flame = &vars->flame;
                from.f[0] = FastCos(fast_atan2(target.f[0] - moby->pos.x, target.f[1] - moby->pos.y));
                from.f[1] = FastSin(fast_atan2(target.f[0] - moby->pos.x, target.f[1] - moby->pos.y));
                from.f[2] = 0.0f;
                fire_flame(flame, target.f, from.f, test_dummy_spray_range_gp);
                from.f[3] = HIT_PUSH_MARK;
                from.f[2] = 1.0f;
                make_hit_descriptor(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, from.f);
                hit.kind = HIT_KIND_FIRE;
                hit.strength = 1;
                hit.source_class = (u16)moby->oclass;
                hit_with_flame(flame, (int)moby, (int)&hit);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                vars->point = (vars->point + 1) & 1;
                moby->state = TEST_DUMMY_GOES_TO_SPRAY;
                if (moby->next_seq != TEST_DUMMY_ANIM_WALK_WITH_FIRE) {
                    MobyBlendAnimation(moby, TEST_DUMMY_ANIM_WALK_WITH_FIRE, 0, scale_ticks(30));
                }
            }
            break;
        case TEST_DUMMY_IS_HIT:
            target.quad = *(u128 *)&path->points[vars->point];
            move_test_dummy_toward_position_and_heading(moby, target.f, vars->hit_yaw);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = vars->after_hit.state;
                if (moby->next_seq != vars->anim_after_hit) {
                    MobyBlendAnimation(moby, vars->anim_after_hit, 0, scale_ticks(20));
                }
            }
            break;
        case TEST_DUMMY_BURSTS: {
            void *position = &moby->pos;
            void *rot = &moby->rot;
            float gravity;
            vars->info.health = 2.0f;
            vars->timer = scale_ticks(60);
            gravity = g_frame_time_sq * 12.0f;
            /* Its three pieces. */
            SpawnBreakFragment(moby, 1621, position, rot, 0, 0, gravity, kalebo3_zero_vec, kalebo3_zero_vec,
                               kalebo3_zero_vec);
            SpawnBreakFragment(moby, 1622, position, rot, 0, 0, gravity, kalebo3_zero_vec, kalebo3_zero_vec,
                               kalebo3_zero_vec);
            SpawnBreakFragment(moby, 1623, position, rot, 0, 0, gravity, kalebo3_zero_vec, kalebo3_zero_vec,
                               kalebo3_zero_vec);
            qcopy(target.f, position);
            target.f[2] += 1.2f;
            spawn_small_explosion(moby, target.f, -1, 0.5f, 10.0f);
            SetDeathBits(moby, 0, -1);
            Moby_PlaySound_i(7, 0, moby);
            vars->lives--;
            if (vars->lives != -1) {
                moby->state = TEST_DUMMY_FALLS;
                qcopy(position, &vars->home);
                vars->timer = scale_ticks(60);
            } else {
                if (vars->held) {
                    DeleteMoby(vars->held);
                }
                DeleteMoby(moby);
            }
            break;
        }
        case TEST_DUMMY_FALLS:
            if (fast_dec_timer(&vars->timer)) {
                vars->velocity = 0.0f;
                moby->state = TEST_DUMMY_COMES_OUT;
                if (moby->next_seq != TEST_DUMMY_ANIM_STAND) {
                    MobyBlendAnimation(moby, TEST_DUMMY_ANIM_STAND, 0, scale_ticks(10));
                }
                vars->info.health = 2.0f;
                moby->flags |= MOBY_IS_TARGET;
            }
            /* 3 metres in the second that it takes. */
            moby->pos.z = vars->home.f[2] + g_frame_time * 3.0f * (float)vars->timer;
            break;
    }
}

extern void update_test_dummy_group_glow_phases(Moby *);

/* What all states of a test dummy have in common: it takes hits, flashes, and carries what it holds in its hand. One
   that became a chicken is replaced by the next one, without pieces. */
void update_test_dummy_damage_and_respawn(Moby *m) {
    float matrix[16];
    int result;
    float damage;
    TestDummyVars *vars;
    char *hit;

    if (m->state == TEST_DUMMY_WAITS) {
        return;
    }
    vars = (TestDummyVars *)m->pvars;
    /* spawn_morphoray_chicken has set it. */
    if (vars->info.morph == 2) {
        vars->info.morph = 1;
        vars->info.health = 2.0f;
        vars->timer = scale_ticks(60);
        SetDeathBits(m, 0, -1);
        m->flags &= ~MOBY_IS_TARGET;
        vars->lives--;
        if (vars->lives != -1) {
            m->state = TEST_DUMMY_FALLS;
            qcopy(&m->pos, &vars->home);
            vars->timer = scale_ticks(60);
        } else {
            if (vars->held) {
                DeleteMoby(vars->held);
            }
            DeleteMoby(m);
        }
        return;
    }
    /* The first dummy of its group in this frame draws the glows of all. */
    if (vars->glow_frame != kalebo3_frame_count) {
        update_test_dummy_group_glow_phases(m);
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && m->state != TEST_DUMMY_BURSTS && m->state != TEST_DUMMY_FALLS) {
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            m->state = TEST_DUMMY_BURSTS;
        } else {
            if (m->state != TEST_DUMMY_IS_HIT) {
                vars->after_hit.word = m->state;
                vars->anim_after_hit = m->next_seq;
            }
            {
                float x = m->pos.x, y = m->pos.y;
                Hero *hero = &g_hero;
                vars->hit_yaw = fast_atan2(hero->motion.pos.f[0] - x, hero->motion.pos.f[1] - y);
            }
            m->state = TEST_DUMMY_IS_HIT;
            /* KEPT: the else branch does nothing. Without it the compiler keeps the address of `fade` over the call,
               and the function is two instructions shorter. For the same reason no variable points to `fade`. */
            if (m->next_seq != TEST_DUMMY_ANIM_HIT) {
                MobyBlendAnimation(m, TEST_DUMMY_ANIM_HIT, 2, 1);
            } else {
                hit = 0;
            }
            vars->fade.color[0] = 120;
            StartColorFade(m, &vars->fade);
        }
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->fade);
    if (vars->held) {
        moby_point_position(m, test_dummy_hold_joint, &vars->held->pos);
        get_moby_joint_matrix_in_level(m, test_dummy_hold_joint, matrix);
        copy_matrix3x4(&vars->held->rot_row0, matrix);
        vec_scale_to_length(&vars->held->rot_row0, &vars->held->rot_row0, 1.0f);
        vec_scale_to_length(&vars->held->rot_row1, &vars->held->rot_row1, 1.0f);
        vec_scale_to_length(&vars->held->rot_row2, &vars->held->rot_row2, 1.0f);
        moby_build_matrix(vars->held);
    }
    /* BUG: the second time in this frame, so its flash takes half as long as it should (assumed). */
    StepColorFade(m, &vars->fade);
}

/* Lets the test dummies of a group come out. BUG: a moby of another class in the group would be an endless loop (the
   same in update_test_dummy_group_glow_phases). There is none (measured). */
void activate_test_dummy_group(int group) {
    short *entry = (short *)kalebo3_moby_groups[group];
    if (entry != 0) {
        do {
            Moby *moby;
        again:
            moby = GROUP_MOBY(*entry);
            if (moby->oclass != MOBY_CLASS_TEST_DUMMY) {
                goto again;
            }
            {
                int state = TEST_DUMMY_COMES_OUT;
                unsigned short flags = moby->flags;
                moby->visible = 1;
                flags &= (u16)~MOBY_HIDDEN;
                moby->state = state;
                moby->flags = flags;
            }
        } while (*entry++ >= 0);
    }
}

/* Moves a test dummy to a place and turns it to an angle, both with soft starts and stops. Returns 1 when it stands
   there. */
int move_test_dummy_toward_position_and_heading(Moby *moby, void *place, float yaw) {
    float goal[4] __attribute__((aligned(16)));
    float way[4] __attribute__((aligned(16)));
    float moved;
    float distance;
    TestDummyVars *vars = (TestDummyVars *)moby->pvars;
    *(u128 *)goal = *(u128 *)place;
    SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(720),
                           g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
    moved = 0.0f;
    FastVecSub(way, goal, &moby->pos);
    distance = FastVecLength(way);
    ApproachWithVelocity_v(distance, g_frame_time_sq * 12.0f, g_frame_time_sq * 12.0f, g_frame_time * 6.0f, &moved,
                           &vars->velocity);
    vec_scale_to_length(way, way, vars->velocity);
    FastVecAdd(&moby->pos, &moby->pos, way);
    if (distance < 0.05f) {
        if (vars->velocity < 0.005f) {
            return 1;
        } else {
            return 0;
        }
    }
    return 0;
}

extern void draw_test_dummy_group_glows(Moby *);
extern float test_dummy_glow_phase_rate_degrees SDATA(test_dummy_glow_phase_rate_degrees);

/* Goes on with the pulse of the glow of every dummy in the group, and draws them all. */
void update_test_dummy_group_glow_phases(Moby *moby) {
    short *entry;
    float step;
    Moby *dummy;
    TestDummyVars *vars;
    if (moby->group != MOBY_NO_GROUP) {
        step = test_dummy_glow_phase_rate_degrees * DEG_TO_RAD * g_frame_time;
        entry = (short *)kalebo3_moby_groups[moby->group];
        do {
        again:
            dummy = (Moby *)(((*(unsigned short *)entry & 0x7FFF) << 8) + (int)kalebo3_moby_array);
            if (dummy->oclass != MOBY_CLASS_TEST_DUMMY) {
                goto again;
            }
            vars = (TestDummyVars *)dummy->pvars;
            vars->glow_frame = kalebo3_frame_count;
            vars->glow_phase = FastAddRots(vars->glow_phase, step);
        } while (*entry++ >= 0);
        AddDrawCallback(draw_test_dummy_group_glows, moby);
    }
}

extern float test_dummy_glow_quad_points[][4];
extern int test_dummy_glow_pulse_color_start SDATA(test_dummy_glow_pulse_color_start);
extern int test_dummy_glow_pulse_color_end SDATA(test_dummy_glow_pulse_color_end);

/* Draws the glow at the feet of each test dummy of the group: a small picture that faces the camera, and pulses
   between two colours. */
void draw_test_dummy_group_glows(Moby *moby) {
    WorldQuad quad;
    float to_camera[4];
    float side[4];
    float up[4];
    float pos[4];
    short *entry;
    Moby *dummy;
    TestDummyVars *vars;
    int k, id, color;
    float wave;
    float blend;

    quad.tex0 = GetEffectTex(11);
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    for (k = 0; k < 4; k++) {
        FastVecScale(quad.corner[k], test_dummy_glow_quad_points[k], 0.2f);
    }
    entry = (short *)kalebo3_moby_groups[moby->group];
    do {
        id = *entry & 0x7FFF;
        dummy = (Moby *)(kalebo3_moby_array + (id << 8));
        vars = (TestDummyVars *)dummy->pvars;
        wave = FastSin(vars->glow_phase);
        blend = (wave + 1.0f) * 0.5f;
        color = FastTweenColor(test_dummy_glow_pulse_color_start, test_dummy_glow_pulse_color_end, blend);
        quad.color[3] = color;
        quad.color[2] = color;
        quad.color[1] = color;
        quad.color[0] = color;
        if (dummy && dummy->oclass == MOBY_CLASS_TEST_DUMMY && dummy->state != MOBY_FREE &&
            dummy->state != MOBY_DELETED) {
            qcopy(pos, &dummy->pos);
            pos[2] += 0.2f;
            pos[3] = 1.0f;
            FastVecSub(to_camera, kalebo3_camera_pos, pos);
            vec_scale_to_length(to_camera, to_camera, 1.0f);
            FastVecCross(side, to_camera, &g_hero.gravity_dir);
            vec_scale_to_length(side, side, -1.0f);
            FastVecCross(up, side, to_camera);
            /* KEPT: the four vectors lie in one row on the stack, so this is the matrix of the quad. */
            draw_world_quad(&quad, to_camera, 0);
        }
    } while (*entry++ >= 0);
}


/* ---- Wall button (546) and the electric barrier (552) ---- */

typedef struct WallButtonVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 blocker; /* 0x60 number of the wall that it takes away, -1 none */
    s32 open_ticks; /* 0x64 after these it goes back; -1: it stays pressed, also when the hero comes back later */
    f32 glow_phase; /* 0x68 an angle */
    s32 timer; /* 0x6C */
} WallButtonVars;

enum WallButtonState {
    WALL_BUTTON_STARTS = 0,
    WALL_BUTTON_READY = 1, /* its glow gets brighter and darker */
    WALL_BUTTON_PRESSED = 2 /* green */
};

extern void set_wall_button_blocker_collision(Moby *, int);
extern int g_current_level_index MACRO_ADDR;
#define KALEBO3_MOBY(number) ((Moby *)(kalebo3_moby_array + ((number) << 8)))

/* Button on a wall: a hit presses it. Then Moby.command is 1, which turns the electric barrier of its group off
   (is_barrier_on), and its blocker lets the hero through. Most go back after 3 or 5 seconds; for the
   last one and a half the glow blinks. */
void wall_button_update(Moby *m) {
    WallButtonVars *vars = (WallButtonVars *)m->pvars;
    switch (m->state) {
        case WALL_BUTTON_STARTS:
            vars->glow_phase = random_angle_radians();
            vars->info.aim_height = 0.001f;
            if (((unsigned char *)(saved_mission_state + (g_current_level_index << 4)))[m->mission] == MISSION_DONE &&
                vars->open_ticks == -1) {
                m->command = 1;
                m->state = WALL_BUTTON_PRESSED;
                if (vars->blocker != -1) {
                    set_wall_button_blocker_collision(KALEBO3_MOBY(vars->blocker), 0);
                }
            } else {
                m->state = WALL_BUTTON_READY;
            }
            break;
        case WALL_BUTTON_READY: {
            int grey;
            vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(360));
            grey = truncate_float_to_s32_r((FastSin(vars->glow_phase) * 4.0f - 3.0f) * 128.0f);
            if (grey > 128) {
                grey = 128;
            } else if (grey < 32) {
                grey = 32;
            }
            m->glow_color = 0x80000000 | (grey << 16) | (grey << 8) | grey;
            if (MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0)) {
                m->state = WALL_BUTTON_PRESSED;
                m->glow_color = 0x80208020;
                m->command = 1;
                vars->glow_phase = DEG(90);
                Moby_PlaySound_i(0, 0, m);
                if (vars->blocker != -1) {
                    set_wall_button_blocker_collision(KALEBO3_MOBY(vars->blocker), 0);
                }
                if (vars->open_ticks > 0) {
                    vars->timer = scale_ticks(vars->open_ticks);
                }
            }
            break;
        }
        case WALL_BUTTON_PRESSED: {
            int green = truncate_float_to_s32_r((FastSin(vars->glow_phase) * 0.5f + 0.5f) * 128.0f);
            if (green > 128) {
                green = 128;
            } else if (green < 32) {
                green = 32;
            }
            m->glow_color = 0x80200020 | (green << 8);
            if (vars->open_ticks > 0) {
                if (fast_dec_timer(&vars->timer)) {
                    m->command = 0;
                    m->state = WALL_BUTTON_READY;
                    vars->glow_phase = DEG(90);
                    if (vars->blocker != -1) {
                        set_wall_button_blocker_collision(KALEBO3_MOBY(vars->blocker), 1);
                    }
                } else if (vars->timer < scale_ticks(90)) {
                    vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(1440));
                }
            }
            break;
        }
    }
    m->hit_slot = MOBY_NO_HIT;
}


typedef struct BarrierVars {
    Moby *partner; /* 0x00 the emitter of the same height on the other side */
    s32 drawn_frame; /* 0x04 the last frame in which this pair was drawn */
    s32 on; /* 0x08 */
    s32 voice; /* 0x0C */
} BarrierVars;

enum BarrierState { BARRIER_STARTS = 0, BARRIER_WORKS = 1 };

extern void initialize_barrier_group(Moby *);
extern int is_barrier_on(Moby *);
extern void draw_barrier_group(Moby *);

/* Emitter of an electric barrier. The first one of a group works for all: it draws the barrier between the emitters,
   with its hum, while no button of the group is pressed. What stops the hero is the blocker of the button
   (wall_button_blocker_update), not this. */
void barrier_emitter_update(Moby *moby) {
    BarrierVars *vars = (BarrierVars *)moby->pvars;
    if ((moby->flags & MOBY_NO_UPDATE) == 0) {
        unsigned char state = moby->state;
        switch (state) {
            case BARRIER_STARTS:
                if (vars->partner == 0) {
                    initialize_barrier_group(moby);
                    moby->state = BARRIER_WORKS;
                }
                break;
            case BARRIER_WORKS:
                if (is_barrier_on(moby) != 0) {
                    vars->on = state;
                    AddDrawCallback(draw_barrier_group, moby);
                    if (voice_is_playing(moby, vars->voice) == 0) {
                        vars->voice = Moby_PlaySound_i(0, VOICE_LOOPS, moby);
                    }
                } else if (vars->on != 0) {
                    int voice = vars->voice;
                    vars->on = 0;
                    if (voice != -1) {
                        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice));
                        if (row->owner == moby && row->state != VOICE_FREE) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->voice = -1;
                }
                break;
        }
    }
}

extern Moby *find_barrier_partner(Moby *);

/* Finds the partner of each emitter in the group, and turns the updates of the others off. */
void initialize_barrier_group(Moby *moby) {
    short *entry = (short *)kalebo3_moby_groups[moby->group];
    if (entry != 0) {
        do {
            Moby *other = GROUP_MOBY(*(unsigned short *)entry);
            if (other->oclass == MOBY_CLASS_BARRIER_EMITTER) {
                BarrierVars *vars;
                if (moby != other) {
                    other->flags |= MOBY_NO_UPDATE;
                }
                vars = (BarrierVars *)other->pvars;
                vars->partner = find_barrier_partner(other);
            }
        } while (*entry++ >= 0);
    }
}

/* Another emitter of the group at the same height, or 0. */
Moby *find_barrier_partner(Moby *m) {
    Moby *other;
    short *entry = (short *)kalebo3_moby_groups[m->group];
    if (!entry) {
        return 0;
    }
    for (;; entry++) {
        other = GROUP_MOBY(*(unsigned short *)entry);
        if (MOBY_CLASS_BARRIER_EMITTER == other->oclass && m != other) {
            if (absolute_float(other->pos.z - m->pos.z) < 0.1f) {
                return other;
            }
        }
        if (*entry < 0) {
            return 0;
        }
    }
}

/* Is the barrier on? Not while a button of its group is pressed. */
int is_barrier_on(Moby *m) {
    unsigned short *entry = (unsigned short *)kalebo3_moby_groups[m->group];
    if (entry == 0) {
        return 1;
    }
    for (;;) {
        Moby *other = GROUP_MOBY(*entry);
        if (other->oclass == MOBY_CLASS_WALL_BUTTON) {
            if (other->command != 0) {
                return 0;
            }
        }
        if ((short)*entry++ < 0) {
            return 1;
        }
    }
}
/* The loop of the function above, which covers these two (config/overlays/joined.tsv). */
INCLUDE_ASM("asm/overlays", func_L16_002D0B28);
INCLUDE_ASM("asm/overlays", func_L16_002D0B60);

extern void draw_barrier(Moby *, Moby *);

/* Draws the barrier between each pair of emitters of the group, once a frame. */
void draw_barrier_group(Moby *moby) {
    short *entry = (short *)kalebo3_moby_groups[moby->group];
    if (entry) {
        do {
            Moby *m = GROUP_MOBY(*(unsigned short *)entry);
            if (m->oclass == MOBY_CLASS_BARRIER_EMITTER) {
                BarrierVars *vars = (BarrierVars *)m->pvars;
                int frame = kalebo3_frame_count;
                if (vars->drawn_frame != frame) {
                    Moby *partner = vars->partner;
                    if (partner) {
                        BarrierVars *partner_vars = (BarrierVars *)partner->pvars;
                        vars->drawn_frame = frame;
                        partner_vars->drawn_frame = frame;
                        draw_barrier(m, partner);
                    }
                }
            }
        } while (*entry++ >= 0);
    }
}

extern float linked_pair_ribbon_uvs[][2];
extern float linked_pair_ribbon_vertex_positions[][4];
extern float linked_pair_ribbon_origin_z_offset SDATA(linked_pair_ribbon_origin_z_offset);
extern float linked_pair_ribbon_pass_z_step SDATA(linked_pair_ribbon_pass_z_step);
extern int linked_pair_ribbon_texture_id SDATA(linked_pair_ribbon_texture_id);
extern int linked_pair_ribbon_vertex_color SDATA(linked_pair_ribbon_vertex_color);
extern int linked_pair_ribbon_alpha_blend_a_selector SDATA(linked_pair_ribbon_alpha_blend_a_selector);
extern int linked_pair_ribbon_alpha_blend_b_selector SDATA(linked_pair_ribbon_alpha_blend_b_selector);
extern int linked_pair_ribbon_alpha_blend_c_selector SDATA(linked_pair_ribbon_alpha_blend_c_selector);
extern int linked_pair_ribbon_alpha_blend_d_selector SDATA(linked_pair_ribbon_alpha_blend_d_selector);

/* Draws the barrier between two emitters: the same picture four times, each a step higher than the last. */
void draw_barrier(Moby *moby, Moby *partner) {
    WorldQuad quad;
    float matrix[4][4]; /* to the partner, to the side, up, the place */
    int color;
    int corner;
    int pass;

    FastVecSub(matrix[0], &partner->pos, &moby->pos);
    clear_u64_value(matrix[2]);
    matrix[2][2] = 1.0f;
    FastVecCross(matrix[1], matrix[0], matrix[2]);
    qcopy(matrix[3], &moby->pos);
    matrix[3][2] += linked_pair_ribbon_origin_z_offset;
    matrix[3][3] = 1.0f;
    quad.tex0 = GetEffectTex(linked_pair_ribbon_texture_id);
    quad.alpha = (long)linked_pair_ribbon_alpha_blend_a_selector |
                 ((long)linked_pair_ribbon_alpha_blend_b_selector << 2) |
                 ((long)linked_pair_ribbon_alpha_blend_c_selector << 4) |
                 ((long)linked_pair_ribbon_alpha_blend_d_selector << 6) | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    color = linked_pair_ribbon_vertex_color;
    for (corner = 0; corner < 4; corner++) {
        quad.uv[corner][0] = linked_pair_ribbon_uvs[corner][0];
        quad.uv[corner][1] = linked_pair_ribbon_uvs[corner][1];
        quad.color[corner] = color;
        qcopy(quad.corner[corner], linked_pair_ribbon_vertex_positions[corner]);
    }
    for (pass = 0; pass < 4; pass++) {
        draw_world_quad(&quad, matrix[0], 0);
        matrix[3][2] += linked_pair_ribbon_pass_z_step;
    }
}

/* ---- Test dummies on hoverboards (556) ----

   The other racers. They work like those of Rilgar (src/overlays/l05_rilgar/sharkigator_and_faucet.c), but the
   hoverboard is a part of the model, and the hero can shoot them. */

enum HoverDummyState {
    HOVER_DUMMY_STARTS = 0,
    HOVER_DUMMY_WAITS = 1, /* hidden, until the hero is on the hoverboard */
    HOVER_DUMMY_RACES = 2,
    HOVER_DUMMY_SHOT = 3 /* gone, for 240 frames at least */
};

/* Animations of a dummy on a hoverboard; 1 to 4 are tricks. */
enum HoverDummyAnim { HOVER_DUMMY_ANIM_RIDE = 0, HOVER_DUMMY_ANIM_FIRST_TRICK = 1, HOVER_DUMMY_ANIM_JUMP = 5 };
#define HOVER_DUMMY_NO_TRICK -1

/* w of the points of the race paths. On the way round: 11 or more is 11 + the number of the branch that starts there.
   On a branch: */
#define RACE_POINT_JUMP 1.0f
#define RACE_POINT_LANDING 2.0f
#define RACE_FIRST_BRANCH 11

#define HOVER_DUMMY_GRAVITY 21.0f /* per second squared */

typedef struct HoverDummyVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    JointTurn body; /* 0x060 which joint each of the four turns: named as on Rilgar */
    JointTurn waist; /* 0x0E0 */
    JointTurn chest; /* 0x160 */
    JointTurn head; /* 0x1E0 */
    Vec4A pos; /* 0x260 of the board, without its bobbing */
    Vec4A landing; /* 0x270 where the jump ends */
    Vec4A last_pos; /* 0x280 Moby.pos in the frame before */
    s32 lap_path; /* 0x290 the way round, in kalebo3_path_table */
    s32 branch_path[7]; /* 0x294 other ways, with a jump */
    s32 start_path; /* 0x2B0 from its place in the start */
    f32 normal_speed; /* 0x2B4 per frame */
    f32 boost_speed; /* 0x2B8 */
    f32 speed; /* 0x2BC now */
    LevelPath *path; /* 0x2C0 */
    f32 turn_velocity; /* 0x2C4 */
    f32 z_velocity; /* 0x2C8 */
    s32 number; /* 0x2CC 0 to 4, the last one is the fastest */
    u8 pad_2D0[12];
    s32 boost_wait; /* 0x2DC until the next ring or pad counts */
    u8 pad_2E0[4];
    s32 jump_frames; /* 0x2E4 since the jump began, 0 on the ground */
    f32 bob_phase; /* 0x2E8 */
    u8 pad_2EC[4];
    s16 landing_point; /* 0x2F0 on the path */
    u16 gone_frames; /* 0x2F2 since it was shot */
    s16 path_point; /* 0x2F4 */
    u16 boost_timer; /* 0x2F6 runs at the start and after a ring or pad */
    f32 pitch_velocity; /* 0x2F8 */
    s16 pad_2FC;
    s16 trick; /* 0x2FE the animation of the trick, HOVER_DUMMY_NO_TRICK none */
} HoverDummyVars;

/* The place of a point of the dummy's path. */
void copy_hoverboard_dummy_path_node(Moby *moby, int point, void *out) {
    qcopy(out, &((HoverDummyVars *)moby->pvars)->path->points[point]);
}

/* Goes on to the next point of the path while the dummy is within 2 of its point, or passed it within 4. From the way
   round it takes 69 of 100 branches that it comes to; at the end of a branch, and of the start, it goes back to the way
   round, 5 points further than the nearest one. */
void advance_hoverboard_dummy_path_node(Moby *moby) {
    HoverDummyVars *vars = (HoverDummyVars *)moby->pvars;
    float target[4];
    float heading, distance;

    copy_hoverboard_dummy_path_node(moby, vars->path_point, target);
    heading = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
    for (;;) {
        LevelPath *path;
        LevelPath *lap;

        copy_hoverboard_dummy_path_node(moby, vars->path_point, target);
        distance = vec_distance_xy(target, &vars->pos);
        if ((FastDiffRots(heading, moby->rot.z) < DEG(90) || distance > 4.0f) && distance > 2.0f) {
            break;
        }
        path = vars->path;
        vars->path_point = (vars->path_point + 1) % path->count;
        lap = (LevelPath *)kalebo3_path_table[vars->lap_path];
        if (path != lap) {
            if (vars->path_point == path->count - 1) {
                vars->path = lap;
                vars->path_point = select_point_index_by_distance(&vars->pos, lap, 0.0f);
                vars->path_point = offset_path_index(vars->path, vars->path_point, 5, 1);
            }
        } else if (path->points[vars->path_point].w > 10.0f && random_integer_below(100) >= 31) {
            int branch = truncate_float_to_s32_r(vars->path->points[vars->path_point].w) - RACE_FIRST_BRANCH;

            vars->path = (LevelPath *)kalebo3_path_table[vars->branch_path[branch]];
            vars->path_point = 0;
        }
        copy_hoverboard_dummy_path_node(moby, vars->path_point, target);
        heading = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
    }
}

/* From the third second of the race on: a dummy that goes through a ring or over a boost pad of the race gets 120
   frames of boost, and the next one counts only 60 frames later. */
void collect_hoverboard_dummy_boosts(Moby *moby) {
    HoverDummyVars *vars = (HoverDummyVars *)moby->pvars;
    Hero *hero = &g_hero;
    float offset[4];
    Moby *ring;
    Moby *pad;
    Moby *board;
    HoverboardVars *board_vars;

    if (hero->race_time_frames < scale_ticks(180)) {
        return;
    }
    if (!fast_dec_timer(&vars->boost_wait)) {
        return;
    }
    board = hero->hoverboard_moby;
    if (!board) {
        return;
    }
    board_vars = (HoverboardVars *)board->pvars;
    if (board_vars->ring_group != -1) {
        get_first_moby_in_group((int *)&ring, board_vars->ring_group, 0, 0);
        while (ring) {
            if (ring->oclass == MOBY_CLASS_HOVERBOARD_RING) {
                float center[4];
                float matrix[16];
                Moby *this_ring = ring;
                qcopy(center, &vars->pos);
                center[2] += 0.8f;
                FastVecSub(offset, &this_ring->pos, center);
                if (!(8.0f < FastVecLength(offset))) {
                    /* Into the space of the ring: x is the way through it. */
                    set_identity_matrix(matrix);
                    matrix_from_basis_rows(matrix, &ring->rot_row0);
                    transform_vector(offset, offset, matrix);
                    if (absolute_float(offset[0]) < 0.5f && absolute_float(offset[1]) < 2.5f &&
                        absolute_float(offset[2]) < 2.5f) {
                        vars->boost_timer += scale_ticks(120);
                        vars->boost_wait = scale_ticks(60);
                    }
                }
            }
            get_next_moby_in_group((int *)&ring, (int)ring, 0, 0);
        }
    }
    if (board_vars->boost_pad_group != -1) {
        get_first_moby_in_group((int *)&pad, board_vars->boost_pad_group, 0, 0);
        while (pad) {
            if (pad->oclass == MOBY_CLASS_HOVERBOARD_BOOST_PAD) {
                float matrix[16];
                FastVecSub(offset, &pad->pos, &vars->pos);
                if (!(8.0f < FastVecLength(offset))) {
                    set_identity_matrix(matrix);
                    matrix_from_basis_rows(matrix, &pad->rot_row0);
                    transform_vector(offset, offset, matrix);
                    if (absolute_float(offset[0]) < 2.8f && absolute_float(offset[1]) < 1.4f &&
                        absolute_float(offset[2]) < 0.5f) {
                        vars->boost_timer += scale_ticks(120);
                        vars->boost_wait = scale_ticks(60);
                    }
                }
            }
            get_next_moby_in_group((int *)&pad, (int)pad, 0, 0);
        }
    }
}

/* At the point of the path where a jump begins it looks for the point where it ends. */
void prepare_hoverboard_dummy_path_jump(Moby *moby) {
    HoverDummyVars *vars = (HoverDummyVars *)moby->pvars;
    if (vars->z_velocity <= 0.0f) {
        int point = vars->path_point;
        LevelPath *path = vars->path;
        if (path->points[point].w == RACE_POINT_JUMP) {
            while (1) {
                if (path->points[point].w == RACE_POINT_LANDING) {
                    break;
                }
                point = offset_path_index(path, point, 1, 1);
                path = vars->path;
            }
            vars->landing_point = point;
            qcopy(&vars->landing, &vars->path->points[(short)point]);
            vars->jump_frames = 1;
        }
    }
}

extern float g_frame_scale_sq MACRO_ADDR;
/* A function of this level that only calls MobyBlendAnimation; the one of Rilgar also starts an animation on the
   hoverboard. It has the address name of a function of the first level, which has the same instructions. */
extern void blend_hoverboard_dummy_animation(Moby *, int, int, int) __asm__("func_L00_00237B70");

/* The pitch and the animations of a dummy on its hoverboard. On the ground it goes with the slope of its path. In a
   jump it takes off, does a trick when the jump is long enough, and gets ready to land; the speeds of the animations
   go by the frames that are left until it lands. */
void update_hoverboard_dummy_jump_animation_and_pitch(Moby *m) {
    float root0, root1;
    float pitch;
    HoverDummyVars *vars = (HoverDummyVars *)m->pvars;
    pitch = 0.0f;
    if (vars->jump_frames == 0) {
        int next;
        float distance;
        next = offset_path_index(vars->path, vars->path_point, 1, 1);
        distance = vec_distance_xy(&vars->path->points[vars->path_point], &vars->path->points[next]);
        /* BUG: uphill this is above 0, which turns the front down: every other pitch in this file has a minus
           (assumed). */
        pitch = fast_atan2(distance, vars->path->points[next].z - vars->path->points[vars->path_point].z);
    }
    SpringAngle_v(&m->rot.y, &vars->pitch_velocity, 0, pitch, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f,
                  g_frame_time * DEG(180));
    if (vars->jump_frames != 0) {
        float frames_left;
        float fall;
        if (m->next_seq != HOVER_DUMMY_ANIM_JUMP && scale_ticks(3) > vars->jump_frames) {
            blend_hoverboard_dummy_animation(m, HOVER_DUMMY_ANIM_JUMP, 4, scale_ticks(5));
            vars->trick = HOVER_DUMMY_NO_TRICK;
        }
        /* When does it fall to the height of the landing? 30 when there is no answer. */
        fall = g_frame_time_sq * HOVER_DUMMY_GRAVITY * -0.5f;
        frames_left = 30.0f;
        if (solve_quadratic_equation(&root0, &root1, fall, vars->z_velocity - fall, vars->pos.z - vars->landing.z) >
                0 &&
            root0 > 0.0f) {
            frames_left = truncate_float_to_s32_r(root0);
        }
        if (scale_ticks(7) < vars->jump_frames && scale_ticks(11) > vars->jump_frames &&
            m->next_seq == HOVER_DUMMY_ANIM_JUMP && (float)scale_ticks(27) < frames_left) {
            short anim;
            int trick;
            trick = random_int_between(0, 3) + HOVER_DUMMY_ANIM_FIRST_TRICK;
            vars->trick = trick;
            anim = trick;
            blend_hoverboard_dummy_animation(m, anim, 3, scale_ticks(7));
        }
        if (vars->trick != HOVER_DUMMY_NO_TRICK) {
            if (m->seq == m->next_seq) {
                float frame = get_moby_anim_frame(m);
                if (frame > 7.0f && frame < 20.0f && frames_left != 0.0f) {
                    float speed = 30.0f / frames_left;
                    if (speed > 1.7f) {
                        speed = 1.7f;
                    }
                    if (speed < 0.3f) {
                        speed = 0.3f;
                    }
                    m->anim_speed = speed;
                }
            }
            if (vars->trick != HOVER_DUMMY_NO_TRICK) {
                if (frames_left < (float)scale_ticks(5)) {
                    blend_hoverboard_dummy_animation(m, HOVER_DUMMY_ANIM_JUMP, 51, scale_ticks(5));
                    vars->trick = HOVER_DUMMY_NO_TRICK;
                } else if (m->anim_flags & MOBY_ANIM_LOOPED) {
                    blend_hoverboard_dummy_animation(m, HOVER_DUMMY_ANIM_JUMP, 28, scale_ticks(7));
                    vars->trick = HOVER_DUMMY_NO_TRICK;
                }
            }
        }
        if (m->seq == m->next_seq && m->seq == HOVER_DUMMY_ANIM_JUMP && frames_left != 0.0f) {
            /* It lands with frame 50. */
            float anim_left;
            anim_left = 50.0f;
            anim_left -= get_moby_anim_frame(m);
            anim_left /= frames_left;
            m->anim_speed = anim_left;
        }
    } else {
        m->anim_speed = 1.0f;
        if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->next_seq != HOVER_DUMMY_ANIM_RIDE) {
            blend_hoverboard_dummy_animation(m, HOVER_DUMMY_ANIM_RIDE, 0, scale_ticks(8));
        }
    }
}

extern void EaseManipulatorOffsets_v(float, float, void *, void *, int) __asm__("func_L00_00263950");
extern unsigned char gHaveHologuise NOT_SDA;
extern CameraSystem l16_camera;
extern int kalebo3_hoverboard_races_finished SDATA(kalebo3_hoverboard_races_finished);
extern int hoverboard_dummy_spray_initial_color SDATA(hoverboard_dummy_spray_initial_color);
extern int hoverboard_dummy_spray_final_color SDATA(hoverboard_dummy_spray_final_color);

/* A dummy on a hoverboard goes along its paths, slower while it is ahead of the hero and faster behind them. It leans
   in the turns, breaks the crates in its way and leaves sparks. A rocket of the hero bursts it, for 250 points; it
   comes back where it was. */
void test_dummy_on_hoverboard_update(Moby *m) {
    float pos[4], delta[4], ahead[4], impact[4], spray[4], lateral[4], dust[4];
    HoverDummyVars *vars = (HoverDummyVars *)m->pvars;
    Hero *hero;
    int i, n, next;
    /* HIT_FROM_HERO without HIT_STRONG. KEPT: one variable for both calls; with the number at each of them the compiler
       puts other things in the slots of the stack. */
    int hit_flags = HIT_FROM_MOBY | HIT_BREAKS_METAL;
    float distance, frames, target, ground, height, speed, angle, scale, turn, limit, faster, slower;

    /* KEPT: no pointers to fields in variables, the compiler makes them by itself. */
    set_joint_turn_cheat_scale(&vars->head, 2.5f);
    switch (m->state) {
        case HOVER_DUMMY_STARTS: {
            float time;
            LevelPath *path;

            m->update_dist = 24;
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            path = (LevelPath *)kalebo3_path_table[vars->start_path];
            vars->path = path;
            copy_hoverboard_dummy_path_node(m, 0, pos);
            qcopy(&m->pos, pos);
            qcopy(&vars->pos, &m->pos);
            m->rot.x = 0.0f;
            m->rot.y = 0.0f;
            m->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
            vars->info.no_aim_ahead = 1;
            time = g_frame_time;
            faster = (float)vars->number * (time * 1.55f);
            vars->normal_speed = time * 17.0f + faster;
            vars->boost_speed = time * 24.0f + faster;
            /* Easier for who has not won the Hologuise: from the sixth finished race on 0.8% slower for each, down to
               80%. */
            if (gHaveHologuise == 0) {
                slower = (float)(kalebo3_hoverboard_races_finished - 5);
                if (slower < 0.0f) {
                    slower = 0.0f;
                }
                slower = 1.0f - slower * 0.008f;
                if (slower < 0.8f) {
                    slower = 0.8f;
                }
                vars->normal_speed *= slower;
                vars->boost_speed *= slower;
            }
            vars->bob_phase = random_angle_radians();
            vars->info.wrench_sound = 0;
            m->state = HOVER_DUMMY_WAITS;
            break;
        }
        case HOVER_DUMMY_WAITS:
            if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
                m->update_dist = 255;
                m->collision = m->pclass->collision;
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->path_point = 0;
                vars->boost_timer = scale_ticks(180);
                vars->z_velocity = 0.0f;
                vars->turn_velocity = 0.0f;
                vars->jump_frames = 0;
                vars->boost_wait = 0;
                vars->speed = 0.0f;
                if (vars->number % 2 == 1) {
                    m->flags |= MOBY_MIRRORED;
                }
                m->hit_slot = MOBY_NO_HIT;
                m->state = HOVER_DUMMY_RACES;
            }
            break;
        case HOVER_DUMMY_SHOT:
            if (g_hero.state.control_mode != HERO_MODE_HOVERBOARD) {
                m->state = HOVER_DUMMY_STARTS;
            } else {
                int count = vars->gone_frames + 1;
                short gone = count;

                vars->gone_frames = count;
                if (scale_ticks(240) < gone) {
                    CameraSystem *camera = &l16_camera;

                    /* Only behind the camera. */
                    if (FastDiffRots(fast_atan2(m->pos.x - camera->pos.f[0], m->pos.y - camera->pos.f[1]),
                                     camera->rot.f[2]) > DEG(90)) {
                        m->collision = m->pclass->collision;
                        m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                        m->hit_slot = MOBY_NO_HIT;
                        m->state = HOVER_DUMMY_RACES;
                    }
                }
            }
            break;
        case HOVER_DUMMY_RACES:
            hero = &g_hero;
            if (hero->state.control_mode != HERO_MODE_HOVERBOARD) {
                m->state = HOVER_DUMMY_STARTS;
                break;
            }
            if (MobyGetHitMessage(m, hit_flags, 0)) {
                qcopy(pos, &m->pos);
                pos[2] += 0.5f;
                spawn_explosion_v(m, kalebo3_zero_vec, pos, 0.0f, 0.0f, 5, 15, 25, 2.5f, 1.5f, 4.0f, -1, 1.0f, 7.0f, 0,
                                  9, -1, 0);
                /* The three pieces of the dummy, and two of the hoverboard. */
                spawn_moby_break_fragments(m, 1621, 1, 1622, 2, 2, 0);
                spawn_moby_break_fragments(m, MOBY_CLASS_HOVERBOARD_1786, 1, 1787, 1, 1, 0);
                vars->gone_frames = 0;
                hero->race_score += 250;
                m->state = HOVER_DUMMY_SHOT;
                m->collision = 0;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                break;
            }
            m->hit_slot = MOBY_NO_HIT;
            advance_hoverboard_dummy_path_node(m);
            collect_hoverboard_dummy_boosts(m);
            prepare_hoverboard_dummy_path_jump(m);
            if (vars->jump_frames != 0) {
                vars->jump_frames++;
                if (vars->jump_frames < scale_ticks(17)) {
                    i = vars->path_point;
                    distance = 0.0f;
                    while (i < vars->landing_point) {
                        LevelPath *path;

                        next = offset_path_index(vars->path, i, 1, 1);
                        path = vars->path;
                        distance += vec_distance_xy(&path->points[i], &path->points[next]);
                        i = next;
                    }
                    {
                        short last = vars->landing_point;
                        short first = vars->path_point;
                        LevelPath *path = vars->path;
                        float rise = path->points[last].z - path->points[first].z;

                        frames = distance / vars->speed;
                        target = rise / frames + g_frame_time_sq * HOVER_DUMMY_GRAVITY * frames * 0.5f;
                    }
                    if (vars->z_velocity < 0.0f) {
                        vars->z_velocity = 0.0f;
                    }
                    ApproachValue(&vars->z_velocity, target, g_frame_time_sq * 110.0f);
                }
            }
            update_hoverboard_dummy_jump_animation_and_pitch(m);
            copy_hoverboard_dummy_path_node(m, vars->path_point, pos);
            angle = fast_atan2(pos[0] - m->pos.x, pos[1] - m->pos.y);
            SpringAngle_v(&m->rot.z, &vars->turn_velocity, 0, angle, g_frame_scale_sq * 0.035f, g_frame_scale_sq * 0.3f,
                          g_frame_time * DEG(400));
            /* It fell through the ground (assumed): back up to its path. */
            if (vars->pos.z < pos[2] - 5.0f) {
                vars->pos.z = pos[2];
            }
            delta[0] = FastCos(m->rot.z) * vars->speed;
            delta[1] = FastSin(m->rot.z) * vars->speed;
            delta[2] = 0.0f;
            FastVecAdd(&vars->pos, &vars->pos, delta);
            /* It breaks the crates that it comes to. */
            FastVecScale(ahead, delta, 3.0f);
            FastVecAdd(ahead, ahead, &vars->pos);
            ahead[2] += 0.7f;
            n = coll_sphere_mobys(0.7f, ahead, 0, m, 0);
            if (n) {
                FastVecScale(impact, delta, 7.0f);
                for (i = 0; i < n; i++) {
                    if (is_crate_moby((int)kalebo3_coll_sphere_moby_hits[i])) {
                        PostHitMessage(kalebo3_coll_sphere_moby_hits[i], (int)m, hit_flags, &vars->pos, impact, 1.0f);
                    }
                }
            }
            ground = probe_ground_height(&vars->pos, 0, 0.5f);
            height = vars->pos.z - ground;
            if (height > 0.0f || vars->z_velocity > 0.0f) {
                vars->z_velocity -= g_frame_time_sq * HOVER_DUMMY_GRAVITY;
            } else if (absolute_float(height) < 0.5f) {
                vars->z_velocity = 0.0f;
                vars->pos.z = ground;
                vars->jump_frames = 0;
            }
            vars->pos.z += vars->z_velocity;
            if (FastDecTimer(&vars->boost_timer)) { /* no boost, or it is over */
                speed = vars->normal_speed;
                if (ground < vars->pos.z) {
                    speed = g_frame_time * 19.0f;
                }
                hero = &g_hero;
                if (hero->race_time_frames < scale_ticks(700)) {
                    speed += g_frame_time * 3.0f;
                }
                /* Is it before the hero? 1 is the first place. */
                if (hero->race_rank[vars->number] < hero->race_position) {
                    speed -= g_frame_time;
                } else {
                    speed += g_frame_time;
                }
                if (speed < vars->speed) {
                    ApproachValue(&vars->speed, speed, g_frame_time_sq * 7.0f);
                } else {
                    ApproachValue(&vars->speed, speed, g_frame_time_sq * 15.0f);
                }
            } else {
                ApproachValue(&vars->speed, vars->boost_speed, g_frame_time_sq * 20.0f);
            }
            if (height < 0.2f && vars->z_velocity < 0.0f) {
                vars->pos.z = ground;
                vars->jump_frames = 0;
            }
            /* It leans into the turn. */
            turn = vars->turn_velocity;
            limit = g_frame_time * DEG(150);
            if (limit < turn) {
                turn = limit;
            } else if (turn < -limit) {
                turn = -limit;
            }
            if (m->flags & MOBY_MIRRORED) {
                turn = -turn;
            }
            {
                float scale_sq = g_frame_scale_sq;

                vars->head.yaw = turn * 30.0f;
                vars->body.yaw = turn * 20.0f;
                vars->chest.yaw = turn * 50.0f;
                vars->waist.pitch = turn * 40.0f;
                EaseManipulatorOffsets_v(scale_sq * 0.02f, scale_sq * 0.3f, m, &vars->head, 3);
            }
            EaseManipulatorOffsets_v(g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f, m, &vars->body, 0);
            EaseManipulatorOffsets_v(g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f, m, &vars->chest, 1);
            EaseManipulatorOffsets_v(g_frame_scale_sq * 0.015f, g_frame_scale_sq * 0.3f, m, &vars->waist, 2);
            qcopy(&m->pos, &vars->pos);
            {
                float time = g_frame_time;

                m->pos.z += 0.25f;
                vars->bob_phase = FastAddRots(vars->bob_phase, time * 6.108652f /* 350 degrees */);
            }
            m->pos.z += FastSin(vars->bob_phase) * 0.08f;
            FastVecSub(ahead, &m->pos, &vars->last_pos);
            qcopy(&vars->last_pos, &m->pos);
            /* The sparks, in turn from two points of the board. */
            moby_point_position(m, (kalebo3_frame_count & 1) | 4, impact);
            angle = random_angle_radians();
            scale = g_frame_time * 0.25f;
            vec_scale_to_length(spray, &m->rot_row2, scale * FastCos(angle));
            vec_scale_to_length(lateral, &m->rot_row1, scale * FastSin(angle));
            FastVecAdd(spray, spray, ahead);
            FastVecAdd(spray, spray, lateral);
            /* BUG: the random velocity that was made above is lost (the same in hoverboard_update). */
            qcopy(spray, ahead);
            spray[3] = 120000.0f;
            if (*(short *)&vars->boost_timer == 0) {
                int ticks = random_int_between(scale_ticks(10), scale_ticks(13));

                spawn_growing_spark_particle(impact, spray, hoverboard_dummy_spray_initial_color,
                                             hoverboard_dummy_spray_final_color, ticks, 15, 15, 1);
            } else {
                int ticks;

                FastVecScale(dust, ahead, 0.92f);
                ticks = random_int_between(scale_ticks(15), scale_ticks(18));
                spawn_growing_spark_particle(impact, dust, 0x5032F0D2, hoverboard_dummy_spray_final_color, ticks, 30,
                                             20, 1);
                ticks = random_int_between(scale_ticks(8), scale_ticks(17));
                spawn_spark_particle(impact, spray, hoverboard_dummy_spray_initial_color,
                                     hoverboard_dummy_spray_final_color, ticks, 1, 15000.0f);
            }
            break;
    }
}


/* ---- Doors, and the rooms of the test dummies ---- */

/* Half of a sliding door (647). */
typedef struct SlidingDoorVars {
    Vec4A home; /* 0x00 where it is when the door is shut */
    f32 velocity; /* 0x10 */
    f32 target; /* 0x14 */
    f32 slide; /* 0x18 how far it is from `home`, along its x axis */
} SlidingDoorVars;

enum SlidingDoorState { SLIDING_DOOR_STARTS = 0, SLIDING_DOOR_MOVES = 1, SLIDING_DOOR_STANDS = 2 };

/* Half of a sliding door: goes to the place that one of the next two functions gave it. */
void sliding_door_update_l16(Moby *moby) {
    SlidingDoorVars *vars = (SlidingDoorVars *)moby->pvars;
    void *pos;
    float offset[4];
    switch (moby->state) {
        case SLIDING_DOOR_STARTS:
            qcopy(&vars->home, &moby->pos);
            moby->state = SLIDING_DOOR_STANDS;
            break;
        case SLIDING_DOOR_MOVES:
            pos = &moby->pos;
            qcopy(pos, &vars->home);
            ApproachWithVelocity_v(vars->target, g_frame_time_sq * 4.0f, g_frame_time_sq * 4.0f, g_frame_time * 8.0f,
                                   &vars->slide, &vars->velocity);
            vec_scale_to_length(offset, &moby->rot_row0, vars->slide);
            FastVecAdd(pos, pos, offset);
            if (vars->slide == vars->target) {
                moby->state = SLIDING_DOOR_STANDS;
            }
            break;
        case SLIDING_DOOR_STANDS:
            break;
    }
}

extern float door_647_group_activation_value SDATA(door_647_group_activation_value);

/* Opens the sliding doors of a group (each half 1.5 aside), at once with `now`. Returns the half that is nearest to
   the camera, for the sound, or 0. */
Moby *open_sliding_doors(int group, int now) {
    short *entry = (short *)kalebo3_moby_groups[group];
    Moby *nearest = 0;
    float best = 1000.0f;
    Moby *moby;
    SlidingDoorVars *vars;
    float distance;
    float slide;
    if (!entry) {
        return 0;
    }
    while (1) {
        moby = GROUP_MOBY(*(unsigned short *)entry);
        /* BUG: a moby of another class in the group would be an endless loop, here and in the next function. */
        if (moby->oclass != MOBY_CLASS_DOOR_647) {
            continue;
        }
        distance = fast_vec_dist(kalebo3_camera_pos, &moby->pos);
        if (distance < best) {
            best = distance;
            nearest = moby;
        }
        vars = (SlidingDoorVars *)moby->pvars;
        moby->state = SLIDING_DOOR_MOVES;
        slide = door_647_group_activation_value;
        vars->target = slide;
        if (now) {
            vars->slide = slide;
        }
        if (*entry++ < 0) {
            return nearest;
        }
    }
}

/* Shuts the sliding doors of a group, at once with `now`. Returns the half that is nearest to the camera, for the
   sound, or 0. */
Moby *shut_sliding_doors(int group, int now) {
    short *entry = (short *)kalebo3_moby_groups[group];
    Moby *nearest = 0;
    float best = 1000.0f;
    Moby *moby;
    SlidingDoorVars *vars;
    float distance;
    if (!entry) {
        return 0;
    }
    while (1) {
        moby = GROUP_MOBY(*(unsigned short *)entry);
        if (moby->oclass != MOBY_CLASS_DOOR_647) {
            continue;
        }
        distance = fast_vec_dist(kalebo3_camera_pos, &moby->pos);
        vars = (SlidingDoorVars *)moby->pvars;
        if (distance < best) {
            best = distance;
            nearest = moby;
        }
        moby->state = SLIDING_DOOR_MOVES;
        vars->target = 0.0f;
        if (now) {
            vars->slide = 0.0f;
        }
        if (*entry++ < 0) {
            return nearest;
        }
    }
}

typedef struct TestDummyDoorVars {
    f32 base_z; /* 0x00 where it was placed: shut */
    f32 velocity; /* 0x04 */
    s32 timer; /* 0x08 frames until it shuts */
} TestDummyDoorVars;

/* The frame of the last sound of any of these doors: several that move together make it only once in 4 frames. */
extern int last_test_dummy_door_sound_request_frame SDATA(last_test_dummy_door_sound_request_frame);
extern float test_dummy_door_height_offset SDATA(test_dummy_door_height_offset);

/* Door that a test dummy comes out of. It goes up by 3 while a dummy that comes out calls
   refresh_test_dummy_door_timer, and else comes down again. */
void test_dummy_door_update(Moby *moby) {
    enum { TEST_DUMMY_DOOR_STARTS = 0, TEST_DUMMY_DOOR_WORKS = 1 };
    TestDummyDoorVars *vars = (TestDummyDoorVars *)moby->pvars;
    switch (moby->state) {
        case TEST_DUMMY_DOOR_STARTS:
            moby->state = TEST_DUMMY_DOOR_WORKS;
            vars->base_z = moby->pos.z;
            break;
        case TEST_DUMMY_DOOR_WORKS: {
            int done = fast_dec_timer(&vars->timer); /* 2: it ended in this frame */
            float height;
            if (done != 0) {
                if (done == 2) {
                    if (absolute_int(last_test_dummy_door_sound_request_frame - kalebo3_frame_count) >= 4) {
                        last_test_dummy_door_sound_request_frame = kalebo3_frame_count;
                        Moby_PlaySound(1, 0, (int)moby);
                    }
                }
                height = vars->base_z;
            } else {
                height = vars->base_z + test_dummy_door_height_offset;
            }
            ApproachWithVelocity_v(height, g_frame_time_sq * 10.0f, g_frame_time_sq * 10.0f, g_frame_time * 10.0f,
                                   &moby->pos.z, &vars->velocity);
            break;
        }
    }
}

/* The door of a group nearest to a place, within 37, or 0. */
void *find_nearest_test_dummy_door(int group, void *position) {
    short *entry = (short *)kalebo3_moby_groups[group];
    Moby *nearest = 0;
    float best = 37.0f;
    Moby *moby;
    float distance;
    if (!entry) {
        return 0;
    }
    while (1) {
        moby = GROUP_MOBY(*(unsigned short *)entry);
        if (moby->oclass != MOBY_CLASS_TEST_DUMMY_DOOR) {
            continue;
        }
        distance = fast_vec_dist(position, &moby->pos);
        if (distance < best) {
            best = distance;
            nearest = moby;
        }
        if (*entry++ < 0) {
            return nearest;
        }
    }
}

/* Holds the door of a test dummy open for 5 frames more. */
void refresh_test_dummy_door_timer(Moby *moby) {
    TestDummyDoorVars *vars = (TestDummyDoorVars *)moby->pvars;
    if (vars->timer == 0) {
        if (absolute_int(last_test_dummy_door_sound_request_frame - kalebo3_frame_count) >= 4) {
            last_test_dummy_door_sound_request_frame = kalebo3_frame_count;
            Moby_PlaySound(0, 0, (int)moby);
        }
    }
    vars->timer = scale_ticks(5);
}

extern void get_dummy_room_camera(Moby *, void *, float *);

/* KEPT: the hero again from &hero->motion.pos. Some functions keep only that address. */
#define HERO_OF_POS(pos) ((Hero *)((char *)(pos) - 128))

/* A room of test dummies (654): the hero has to beat all of them. */
typedef struct DummyRoomVars {
    s32 volume; /* 0x00 cuboid of the room */
    s32 door_group; /* 0x04 */
    s32 dummy_group; /* 0x08 */
    s32 camera_path; /* 0x0C the camera goes along it, between two points; -1: the normal camera, and no pause */
    s32 end_place; /* 0x10 cuboid where the hero stands after it */
    s32 wall_path; /* 0x14 the hero cannot leave it, -1 none */
    s32 number; /* 0x18 of the room, 0 to 3 */
    f32 camera_progress; /* 0x1C 0 to 1 */
    f32 camera_velocity; /* 0x20 */
    s32 timer; /* 0x24 */
} DummyRoomVars;

enum DummyRoomState {
    DUMMY_ROOM_STARTS = 0,
    DUMMY_ROOM_WAITS = 1, /* for the hero to come in */
    DUMMY_ROOM_BEGINS = 2,
    DUMMY_ROOM_FIGHT = 3,
    DUMMY_ROOM_OVER = 4,
    DUMMY_ROOM_WAITS_NO_CAMERA = 5, /* the room without a camera of its own */
    DUMMY_ROOM_FIGHT_NO_CAMERA = 6
};

/* A room of test dummies. When the hero comes in, the doors shut, the dummies come out, and a camera on a rail shows
   the room. When no dummy is left the doors open and the room is done. The moby shows only before and after the fight.
   There are four: three in the test area with a camera, and one without (measured). */
void dummy_room_update(Moby *moby) {
    float position[4], rotation[4];
    DummyRoomVars *vars = (DummyRoomVars *)moby->pvars;
    Moby *door;
    switch (moby->state) {
        case DUMMY_ROOM_STARTS:
            if (vars == 0 || vars->volume == -1) {
                DeleteMoby(moby);
                return;
            }
            if (vars->camera_path == -1) {
                moby->state = DUMMY_ROOM_WAITS_NO_CAMERA;
                moby->flags |= MOBY_HIDDEN;
                moby->visible = 0;
                moby->collision = 0;
            } else {
                moby->state = DUMMY_ROOM_WAITS;
                open_sliding_doors(vars->door_group, 1);
            }
            break;
        case DUMMY_ROOM_WAITS: {
            Vec4 *hero_pos = &g_hero.motion.pos;
            if (!is_point_in_cuboid(hero_pos, vars->volume)) {
                break;
            }
            vars->timer = scale_ticks(60);
            moby->state = DUMMY_ROOM_BEGINS;
            if (vars->wall_path >= 0) {
                HERO_OF_POS(hero_pos)->path_constrain_pending = vars->wall_path;
            }
            pose_camera_start((void *)kalebo3_camera_pos, (void *)(kalebo3_camera_pos + 16), 1, 0, 0);
            door = shut_sliding_doors(vars->door_group, 0);
            goto door_sound;
        }
        case DUMMY_ROOM_BEGINS:
            if (vars->wall_path >= 0) {
                hero_path_constrain_pending = vars->wall_path;
            }
            if (fast_dec_timer(&vars->timer)) {
                moby->state = DUMMY_ROOM_FIGHT;
                vars->timer = scale_ticks(60);
                moby->visible = 0;
                moby->flags |= MOBY_HIDDEN;
                activate_test_dummy_group(vars->dummy_group);
            }
            break;
        case DUMMY_ROOM_FIGHT:
            get_dummy_room_camera(moby, position, rotation);
            set_camera_position((char *)position);
            set_camera_rotation((char *)rotation);
            if (vars->wall_path >= 0) {
                hero_path_constrain_pending = vars->wall_path;
            }
            if (count_active_moby_group_members(vars->dummy_group, -1)) {
                break;
            }
            if (!fast_dec_timer(&vars->timer)) {
                break;
            }
            moby->visible = 1;
            moby->state = DUMMY_ROOM_OVER;
            moby->flags &= ~MOBY_HIDDEN;
            pose_camera_end(3);
            place_hero(&kalebo3_level_cuboids_m[vars->end_place].pos, &kalebo3_level_cuboids_m[vars->end_place].rot,
                       HERO_STATE_IDLE, 1);
            /* Clears what is there out of the way (assumed). */
            MobySphereHitDirectional((int)moby, 5.0f, &kalebo3_level_cuboids_m[vars->end_place].pos, HIT_FROM_MOBY,
                                     50.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
            ((Kalebo3Done *)(gSpecialItems + vars->number))->dummy_rooms[0] = 1;
            door = open_sliding_doors(vars->door_group, 0);
        door_sound:
            if (door) {
                Moby_PlaySound(1, 0, (int)door);
            }
            break;
        case DUMMY_ROOM_OVER:
            break;
        case DUMMY_ROOM_WAITS_NO_CAMERA:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->volume)) {
                shut_sliding_doors(vars->door_group, 0);
                activate_test_dummy_group(vars->dummy_group);
                moby->state = DUMMY_ROOM_FIGHT_NO_CAMERA;
            }
            break;
        case DUMMY_ROOM_FIGHT_NO_CAMERA: {
            Vec4 *hero_pos = &g_hero.motion.pos;
            if (is_point_in_cuboid(hero_pos, vars->volume) && vars->wall_path >= 0) {
                HERO_OF_POS(hero_pos)->path_constrain_pending = vars->wall_path;
            }
            if (!count_active_moby_group_members(vars->dummy_group, -1)) {
                moby->state = DUMMY_ROOM_OVER;
                door = open_sliding_doors(vars->door_group, 0);
                if (door) {
                    Moby_PlaySound(1, 0, (int)door);
                }
                ((Kalebo3Done *)(gSpecialItems + vars->number))->dummy_rooms[0] = 1;
            }
            break;
        }
    }
}

extern float triggered_scene_rotation_y SDATA(triggered_scene_rotation_y);

/* Where the camera of a dummy room is: as far along its rail as the hero is along the y axis of the room. It looks 20
   degrees down (measured), the way the moby is turned. */
void get_dummy_room_camera(Moby *moby, void *position, float *rotation) {
    DummyRoomVars *vars = (DummyRoomVars *)moby->pvars;
    float offset[4];
    LevelCuboid *room = &kalebo3_level_cuboids_m[vars->volume];
    LevelPath *rail = (LevelPath *)kalebo3_path_table[vars->camera_path];
    FastVecSub(offset, &g_hero.motion.pos, &room->pos);
    offset[3] = 0;
    transform_vector_by_basis(offset, offset, room->inverse); /* now -1 to 1 */
    ApproachWithVelocity_v((offset[1] + 1.0f) * 0.5f, g_frame_time_sq, g_frame_time_sq, g_frame_time + g_frame_time,
                           &vars->camera_progress, &vars->camera_velocity);
    lerp_vector(position, &rail->points[0], &rail->points[1], vars->camera_progress);
    clear_u64_value(rotation);
    rotation[1] = triggered_scene_rotation_y;
    rotation[2] = moby->rot.z;
}

/* ---- Small things ---- */

/* Something that breaks when the hero hits it (800): out come its bolts and two pieces. */
void breakable_prop_update_l16(Moby *moby) {
    enum { PROP_STARTS = 0, PROP_WAITS = 1, PROP_BREAKS = 2 };
    int is_hit = 0;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PROP_STARTS:
            moby->state = PROP_WAITS;
            break;
        case PROP_WAITS:
            if (hit != 0 && 0.0f < hit->damage) {
                is_hit = 1;
            }
            if (is_hit) {
                moby->state = PROP_BREAKS;
            }
            break;
        case PROP_BREAKS:
            Moby_PlaySound(0, 0, (int)moby);
            SetDeathBits(moby, 0, -1);
            spawn_proximity_gated_bolts(moby);
            spawn_moby_break_fragments(moby, 1870, 1, 1870, 1, 11, 2);
            DeleteMoby(moby);
            break;
    }
}

extern float challenge_layout_param SDATA(challenge_layout_param);

/* 76 during the race, else 100 (src/overlays/l16_kalebo3/
   gadgetron_ceo_and_env_maps.c). What reads it is not known. */
void challenge_set_layout_param(float value) {
    challenge_layout_param = value;
}

/* The vars of a teleporter as far as they are used here, and three states of it; all of them are in
   src/overlays/shared/gold_bolts_and_teleporters.c. */
typedef struct TeleporterVars {
    u8 pad_00[52];
    f32 ring_radius; /* 0x34 */
} TeleporterVars;
#define TELEPORTER_READY 1
#define TELEPORTER_OPENS 7 /* only to let something out; the hero does not go in */
#define TELEPORTER_LETS_OUT 8

/* Opens a teleporter that waits, to let a chicken out (chicken_relocator_update). */
void open_teleporter_to_release(Moby *moby) {
    int state = TELEPORTER_READY;
    if (moby->state == state) {
        Moby_PlaySound(0, 0, (int)moby);
        state = TELEPORTER_OPENS;
        moby->state = state;
    }
}

/* Does the teleporter let something out? 0 no, 1 it is about to, 2 now. */
int get_teleporter_release_status(void *target) {
    unsigned char state = *(char *)&((Moby *)target)->state;
    /* KEPT: one variable for the moby and then its vars; two take another register. */
    target = ((Moby *)target)->pvars;
    if (state == TELEPORTER_OPENS || state == TELEPORTER_LETS_OUT) {
        if (state == TELEPORTER_LETS_OUT && ((TeleporterVars *)target)->ring_radius > 0.2f) {
            return 2;
        }
        return 1;
    }
    return 0;
}
/* The end of the function above, which jumps here. */
INCLUDE_ASM("asm/overlays", func_L16_002E22DC);


/* ---- The Helpdesk lady (1377) ---- */

extern unsigned char gCheats[] MACRO_ADDR;
extern int kalebo3_game_mode SDATA(kalebo3_game_mode);
extern float help_desk_hero_reset_pose[2][4]; /* place and rotation */

typedef struct HelpdeskLadyVars {
    MobyBlocks blocks; /* 0x000 (assumed) */
    DialogState dialog; /* 0x020 */
    JointTurn head; /* 0x060 joint 0 */
    JointTurn waist; /* 0x0E0 joint 2 */
    s32 talk_volume; /* 0x160 cuboid: she talks to the hero only here */
    s32 entry_volume; /* 0x164 cuboid: the hero has come to the Helpdesk */
    s32 moving_timer; /* 0x168 she looks at the hero until it is 0 */
    s32 target_timer; /* 0x16C frames until she looks elsewhere */
    f32 target[4]; /* 0x170 the place she looks at */
} HelpdeskLadyVars;

enum HelpdeskLadyState {
    HELPDESK_LADY_STARTS = 0,
    HELPDESK_LADY_WAITS = 1,
    HELPDESK_LADY_TALKS = 2,
    HELPDESK_LADY_DONE = 3 /* she has no more to say */
};

#define HERO ((Hero *)VIA_BASE(g_hero))

/* The lady at the Helpdesk: after her scene the hero has the Map-O-Matic, and the game is saved. She looks at the hero
   while they move near her, else at random places in front of her. It also notes in gSpecialItems that the hero was
   here, and that they were on a grindrail. */
void help_desk_lady_update(Moby *moby) {

    float target[4];
    float eye[4];
    float delta[4];

    HelpdeskLadyVars *vars = (HelpdeskLadyVars *)moby->pvars;
    float rate;
    float head_rate;
    int looks;
    DialogState *dialog;
    Kalebo3Done *done;
    apply_npc_big_head_cheat((char *)moby);
    dialog = &vars->dialog;
    switch (moby->state) {
        case HELPDESK_LADY_STARTS:
            DialogRequest_Init(moby, dialog);
            moby->state = HELPDESK_LADY_WAITS;
            vars->dialog.range = 20.0f;
            moby->update_dist = 255;
            break;
        case HELPDESK_LADY_WAITS: {
            Hero *hero = HERO;
            if (hero->air_frames.s == 0 && hero->state.control_mode != HERO_MODE_GRIND &&
                hero->state.control_mode != HERO_MODE_HOVERBOARD) {
                if (is_point_in_cuboid(&hero->motion.pos, vars->talk_volume) && Npc_TryStartDialog(moby, dialog)) {
                    moby->state = HELPDESK_LADY_TALKS;
                }
            }
            break;
        }
        case HELPDESK_LADY_TALKS:
            if (kalebo3_game_mode != GAME_MODE_CUTSCENE) {
                char *hero_pos;
                moby->state = HELPDESK_LADY_WAITS;
                place_hero(help_desk_hero_reset_pose[0], help_desk_hero_reset_pose[1], HERO_STATE_IDLE, 1);
                help_request(HELP_GOT_MAP_O_MATIC, HELP_RECORD_GOT_MAP_O_MATIC);
                grant_inventory_item(ITEM_MAP_O_MATIC, 1);
                mission_set_done(moby->mission);
                hero_pos = (char *)&HERO->motion.pos;
                set_checkpoint(hero_pos, hero_pos + 16);
                memcard_Save(0, -1);
                moby->state = HELPDESK_LADY_DONE;
            }
            break;
    }
    done = (Kalebo3Done *)VIA_BASE(gSpecialItems);
    if (!done->helpdesk_entered && is_point_in_cuboid(&HERO->motion.pos, vars->entry_volume)) {
        done->helpdesk_entered = 1;
    }
    if (!((Kalebo3Done *)VIA_BASE(gSpecialItems))->on_grindrail && HERO->state.control_mode == HERO_MODE_GRIND) {
        ((Kalebo3Done *)VIA_BASE(gSpecialItems))->on_grindrail = 1;
    }
    rate = 0.02f;
    head_rate = 0.3f;
    looks = 0;
    if (moby->next_seq == 0) {
        struct HeroMotion *motion = &HERO->motion;
        looks = 1;
        if (vec_distance_xy(&moby->pos, &motion->pos) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2(HERO->motion.body_center.f[0] - moby->pos.x,
                                                 HERO->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&motion->displacement) > 0.01f) {
                vars->moving_timer = scale_ticks(120);
            } else {
                fast_dec_timer(&vars->moving_timer);
            }
        } else if (vars->moving_timer) {
            vars->moving_timer = 0;
            qcopy(vars->target, &HERO->motion.body_center);
        }
        if (fast_dec_timer(&vars->target_timer)) {
            float heading;
            vars->target_timer = truncate_float_to_s32_r(scale_by_frame_scale_sq(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(vars->target, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(vars->target, vars->target, &moby->pos);
        }
        if (vars->moving_timer) {
            qcopy(target, &HERO->motion.body_center);
            rate = 0.04f;
            head_rate = 0.3f;
        } else {
            qcopy(target, vars->target);
        }
    }
    if (looks) {
        float yaw;
        float pitch;
        qcopy(eye, &moby->pos);
        eye[2] += 1.5f;
        FastVecSub(delta, target, eye);
        yaw = FastSubRots(fast_atan2(delta[0], delta[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(delta), delta[2]);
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
        vars->waist.yaw = yaw * 0.3f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS]) {
        vars->head.scale = 2.75f;
    }
    EaseManipulatorOffsets_v(rate * g_frame_scale_sq, head_rate * g_frame_scale_sq, moby, &vars->head, 0);
    EaseManipulatorOffsets_v(rate * g_frame_scale_sq, head_rate * g_frame_scale_sq, moby, &vars->waist, 2);
}

/* ---- Blocker of a wall button (1387) ---- */


/* A wall that nobody sees. wall_button_update takes it away for a while. */
typedef struct BlockerVars {
    f32 width; /* 0x00 in metres; the model is 4 wide and high (assumed) */
    f32 height; /* 0x04 */
} BlockerVars;

/* Gives the blocker its size, once. */
void wall_button_blocker_update(Moby *moby) {
    BlockerVars *vars = (BlockerVars *)moby->pvars;
    enum { BLOCKER_STARTS = 0, BLOCKER_STANDS = 1 };
    if (moby->state == BLOCKER_STARTS) {
        vec_scale_to_length(&moby->rot_row1, &moby->rot_row1, vars->width * 0.25f);
        vec_scale_to_length(&moby->rot_row2, &moby->rot_row2, vars->height * 0.25f);
        moby->state = BLOCKER_STANDS;
        moby->flags |= MOBY_HIDDEN | MOBY_OWN_MATRIX;
        moby_build_matrix(moby);
    }
}

/* Puts the blocker there (1) or takes it away (0). */
void set_wall_button_blocker_collision(Moby *moby, int on) {
    if (moby->oclass == MOBY_CLASS_WALL_BUTTON_BLOCKER) {
        if (on != 0) {
            moby->collision = moby->pclass->collision;
        } else {
            moby->collision = 0;
        }
    }
}

/* ---- MineBot (1401) ----

   Its name is from the debug texts below. minebot_update_l14 in src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c
   is the same without the mine. Its first functions are shared: src/overlays/shared/plasmabot.c. */

#define HIT_HURTS_MINE_BOT (HIT_FROM_MOBY | HIT_ELECTRIC) /* a mask */

/* What a MineBot does. */
enum MineBotMode {
    MINE_BOT_BRINGS_MINE = 0, /* puts a mine on the way of the hero, again and again */
    MINE_BOT_COMES = 1, /* flies in and stays */
    MINE_BOT_STAYS = 2 /* where it was placed */
};

enum MineBotState {
    MINE_BOT_STARTS = 0,
    MINE_BOT_HOVERS = 1, /* and faces the hero */
    MINE_BOT_HIDES = 2, /* until the hero is in its cuboid */
    MINE_BOT_ARRIVES = 3, /* at the end of its path, and lets the mine go */
    MINE_BOT_FLIES_IN = 4,
    MINE_BOT_FLIES_OUT = 5,
    MINE_BOT_IS_HIT = 6 /* it falls until it touches something */
};

/* Animations of a MineBot. */
enum MineBotAnim {
    MINE_BOT_ANIM_FLY = 0,
    MINE_BOT_ANIM_TOUCHED = 1,
    MINE_BOT_ANIM_CARRY = 2,
    MINE_BOT_ANIM_LET_GO = 3,
    MINE_BOT_ANIM_HOVER = 4
};

typedef struct MineBotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    Knockback knock; /* 0x70 */
    s32 path_point; /* 0xD0 */
    f32 path_distance; /* 0xD4 past that point (assumed) */
    s32 fly_path; /* 0xD8 on which it comes */
    s32 exit_path; /* 0xDC on which it goes away, only for MINE_BOT_BRINGS_MINE */
    s32 volume; /* 0xE0 cuboid */
    f32 velocity[3]; /* 0xE4 */
    f32 turn_velocity; /* 0xF0 */
    Moby *mine; /* 0xF4 */
    s32 pad_F8;
    s32 mode; /* 0xFC MineBotMode */
} MineBotVars;

extern char crate_platform_no_path_msg[], crate_platform_empty_path_msg[], crate_platform_no_other_path_msg[],
    crate_platform_empty_other_path_msg[], crate_platform_no_trigger_msg[];
extern float kalebo3_path_spring_stiffness SDATA(kalebo3_path_spring_stiffness);
extern float kalebo3_path_spring_damping SDATA(kalebo3_path_spring_damping);
extern int advance_minebot_path_l16(Moby *);

/* MineBot: over the grindrails it brings mines and puts them on the rail in front of the hero. When it is hit it falls
   and explodes. */
void minebot_update_l16(Moby *m) {
    MineBotVars *vars = (MineBotVars *)m->pvars;
    char *hit;

    if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq && m->seq == MINE_BOT_ANIM_TOUCHED) {
        MobyBlendAnimation(m, MINE_BOT_ANIM_HOVER, 0, scale_ticks(5));
    }
    if ((Moby *)g_hero.coll_hit_moby == m && m->next_seq != MINE_BOT_ANIM_TOUCHED && m->seq != MINE_BOT_ANIM_TOUCHED) {
        MobyBlendAnimation(m, MINE_BOT_ANIM_TOUCHED, 0, scale_ticks(5));
    }
    hit = MobyGetHitMessage(m, HIT_HURTS_MINE_BOT, 0);
    if (!hit && vars->mine) {
        hit = MobyGetHitMessage(vars->mine, HIT_HURTS_MINE_BOT, 0);
    }
    if (hit && m->state != MINE_BOT_IS_HIT) {
        Hero *hero = &g_hero;

        vars->knock.gravity = 0.008f;
        vars->knock.drag = 0.0005f;
        vars->knock.speed = g_frame_time * 24.0f;
        vars->knock.rise_speed = g_frame_time * 12.0f;
        vars->knock.flags = 1;
        vars->knock.unk_3D = 0;
        InitKnockback_v(m, &vars->knock, 1, 1, 0,
                        fast_atan2(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]));
        /* No StartColorFade, so it does not flash (assumed: forgotten). */
        vars->fade.color[0] = 120;
        SetDeathBits(m, 0, -1);
        m->state = MINE_BOT_IS_HIT;
    }
    m->hit_slot = MOBY_NO_HIT;
    switch (m->state) {
        case MINE_BOT_STARTS:
            if (vars->mode == MINE_BOT_STAYS) {
                m->state = MINE_BOT_HOVERS;
                vars->turn_velocity = 0.0f;
                MobySetAnimation(m, MINE_BOT_ANIM_HOVER, 0);
            } else {
                if (vars->fly_path == -1) {
                    STUB_printf(crate_platform_no_path_msg, (s16)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                if (((LevelPath *)kalebo3_path_table[vars->fly_path])->count == 0) {
                    STUB_printf(crate_platform_empty_path_msg, (s16)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                if (vars->mode != MINE_BOT_COMES) {
                    if (vars->exit_path == -1) {
                        STUB_printf(crate_platform_no_other_path_msg, (s16)m->save_id);
                        DeleteMoby(m);
                        return;
                    }
                    if (((LevelPath *)kalebo3_path_table[vars->exit_path])->count == 0) {
                        STUB_printf(crate_platform_empty_other_path_msg, (s16)m->save_id);
                        DeleteMoby(m);
                        return;
                    }
                }
                if (vars->volume == -1) {
                    STUB_printf(crate_platform_no_trigger_msg, (s16)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                minebot_start_path(m);
                m->state = MINE_BOT_HIDES;
                m->update_dist = 128;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                m->collision = 0;
            }
            vars->mine = 0;
            break;
        case MINE_BOT_HOVERS: {
            Hero *hero = &g_hero;

            MobySpringTurn_v(m, fast_atan2(hero->motion.pos.f[0] - m->pos.x, hero->motion.pos.f[1] - m->pos.y),
                             &vars->turn_velocity, 0.005f, 0.2f, 0.0f);
            spawn_minebot_jet(m);
            break;
        }
        case MINE_BOT_HIDES:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->volume)) {
                if (vars->mode == MINE_BOT_COMES) {
                    MobySetAnimation(m, MINE_BOT_ANIM_FLY, 0);
                } else {
                    vars->mine = (Moby *)spawn_minebot_mine(m, (char *)&m->pos);
                    minebot_carry_mine(m);
                    MobySetAnimation(m, MINE_BOT_ANIM_CARRY, 0);
                }
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                m->collision = m->pclass->collision;
                m->state = MINE_BOT_FLIES_IN;
            }
            break;
        case MINE_BOT_FLIES_IN:
            if (vars->mode == MINE_BOT_BRINGS_MINE) {
                minebot_carry_mine(m);
            }
            if (advance_minebot_path_l16(m)) {
                m->state = MINE_BOT_ARRIVES;
                MobyBlendAnimation(m, MINE_BOT_ANIM_LET_GO, 0, 5);
            }
            spawn_minebot_jet(m);
            break;
        case MINE_BOT_ARRIVES: {
            /* KEPT: the vars again. With one variable for both the function has other registers. */
            MineBotVars *vars = (MineBotVars *)m->pvars;
            LevelPath *path = (LevelPath *)kalebo3_path_table[vars->fly_path];
            float target[4];
            float zero;

            if (vars->mode == MINE_BOT_BRINGS_MINE) {
                minebot_carry_mine(m);
            }
            qcopy(target, &path->points[path->count - 1]);
            zero = 0.0f;
            Spring(&m->pos.x, &vars->velocity[0], target[0], kalebo3_path_spring_stiffness, kalebo3_path_spring_damping,
                   zero);
            Spring(&m->pos.y, &vars->velocity[1], target[1], kalebo3_path_spring_stiffness, kalebo3_path_spring_damping,
                   zero);
            Spring(&m->pos.z, &vars->velocity[2], target[2], kalebo3_path_spring_stiffness, kalebo3_path_spring_damping,
                   zero);
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                if (vars->mode == MINE_BOT_COMES) {
                    m->state = MINE_BOT_HOVERS;
                    vars->turn_velocity = zero;
                    MobySetAnimation(m, MINE_BOT_ANIM_HOVER, 0);
                } else {
                    if (vars->mine) {
                        let_minebot_mine_go(vars->mine); /* it falls to its height over the rail */
                        vars->mine = 0;
                    }
                    m->state = MINE_BOT_FLIES_OUT;
                    MobyBlendAnimation(m, MINE_BOT_ANIM_FLY, 0, 20);
                    vars->path_distance = zero;
                    vars->path_point = 0;
                }
            }
            spawn_minebot_jet(m);
            break;
        }
        case MINE_BOT_FLIES_OUT:
            if (advance_minebot_path_l16(m)) {
                LevelPath *path;

                /* Back to the start, for the next time. */
                m->state = MINE_BOT_HIDES;
                m->collision = 0;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                vars->path_distance = 0.0f;
                vars->path_point = 0;
                vars->turn_velocity = vars->velocity[0] = vars->velocity[1] = vars->velocity[2] = vars->path_distance;
                path = (LevelPath *)kalebo3_path_table[vars->fly_path];
                qcopy(&m->pos, &path->points[0]);
                m->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
            } else {
                spawn_minebot_jet(m);
            }
            break;
        case MINE_BOT_IS_HIT:
            if (step_moby_motion(m, &vars->knock) & (KNOCK_HIT_GROUND | KNOCK_TOUCHES)) {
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

extern float minebot_path_speed_l16 SDATA(minebot_path_speed_l16);

/* Moves a MineBot softly after a point that goes along its path, and turns it that way. Returns not 0 at the end of the
   path. */
int advance_minebot_path_l16(Moby *moby) {
    float target[4];
    float offset[4];
    MineBotVars *vars = (MineBotVars *)moby->pvars;
    float step = minebot_path_speed_l16 * g_frame_time;
    int done;
    char *path;
    if (moby->state == MINE_BOT_FLIES_OUT) {
        path = kalebo3_path_table[vars->exit_path];
    } else {
        path = kalebo3_path_table[vars->fly_path];
    }
    done = sample_path(path, target, (float *)&vars->path_point, &vars->path_distance, 0, step);
    Spring(&moby->pos.x, &vars->velocity[0], target[0], kalebo3_path_spring_stiffness, kalebo3_path_spring_damping,
           0.0f);
    Spring(&moby->pos.y, &vars->velocity[1], target[1], kalebo3_path_spring_stiffness, kalebo3_path_spring_damping,
           0.0f);
    Spring(&moby->pos.z, &vars->velocity[2], target[2], kalebo3_path_spring_stiffness, kalebo3_path_spring_damping,
           0.0f);
    FastVecSub(offset, target, &moby->pos);
    if (absolute_float(offset[0]) > 0.01f) {
        if (absolute_float(offset[1]) > 0.01f) {
            MobySpringTurn_v(moby, fast_atan2(offset[0], offset[1]), &vars->turn_velocity,
                             kalebo3_path_spring_stiffness, kalebo3_path_spring_damping, 0.0f);
        }
    }
    return done;
}

/* ---- Taxi (1410) ----

   The same machine as on Rilgar (taxi_update_l05 in src/overlays/l05_rilgar/electric_gate.c), with other stops. */

#define TAXI_STOPS 3

/* The stops, by the texts that ask the hero. */
enum KaleboTaxiStop {
    TAXI_STOP_HELPDESK = 0,
    TAXI_STOP_LOBBY = 1,
    TAXI_STOP_SHIP = 2,
    TAXI_STOP_QWARK = 3,
    /* this one and the next are stops of Rilgar */ TAXI_STOP_RACEWAY = 4
};

enum TaxiState {
    TAXI_SETS_UP = 0,
    TAXI_WAITS = 1,
    TAXI_HIDES = 2, /* has no code: move_hidden_taxi_to_free_stop_l16 ends it */
    TAXI_STARTS = 3,
    TAXI_FOLLOWS_PATH = 4,
    TAXI_LANDS = 5,
    TAXI_NOT_THERE_YET = 6 /* until the hero has the Map-O-Matic */
};

typedef struct KaleboTaxiVars {
    u8 pad_00[32];
    MobyRide ride; /* 0x20 */
    Vec4A base_pos; /* 0x60 where it is, without the wobble */
    Vec4A base_rot; /* 0x70 */
    s32 stop[4]; /* 0x80 cuboid of each stop; the last one is -1 */
    s32 route[4]; /* 0x90 paths: Helpdesk to lobby, back, not used, ship to lobby */
    s32 barrier_path; /* 0xA0 round the hero in flight, -1 none */
    LevelPath *path; /* 0xA4 the route now */
    s16 pad_A8;
    s16 voice; /* 0xAA of its engine, -1 none */
    s16 start_stop; /* 0xAC where it stands, -1 none */
    s16 end_stop; /* 0xAE where it goes to */
    f32 blend; /* 0xB0 0 to 1: how far it is between stop and path, or along the path */
    f32 blend_vel; /* 0xB4 */
    f32 bob_phase; /* 0xB8 the angles of its three wobbles */
    f32 pitch_phase; /* 0xBC */
    f32 roll_phase; /* 0xC0 */
    f32 path_speed; /* 0xC4 at most, in blend per frame */
    f32 path_accel; /* 0xC8 also how it brakes */
} KaleboTaxiVars;

extern void initialize_taxi_stop_state_l16(Moby *);
extern void select_taxi_route_l16(Moby *);
extern void request_taxi_destination_help_message(Moby *);
extern int advance_taxi_path(Moby *);
extern void move_hidden_taxi_to_free_stop_l16(Moby *);
extern void apply_taxi_wobble(Moby *);
extern void lay_taxi_barrier_path_l16(Moby *);
extern void SamplePathAt_r(float, LevelPath *, int, void *, float *, int) __asm__("func_00215CA8");
extern LevelCuboid *kalebo3_level_cuboids MACRO_ADDR;
extern unsigned char gHaveMapOMatic NOT_SDA;
extern int kalebo3_help_message_selector SDATA(kalebo3_help_message_selector);

#define HELP_ASKS_TAXI 8 /* kalebo3_help_message_selector: the help text on the screen is the question of the taxi */

/* Taxi: waits for Triangle, flies along its path and lands at the next stop. The taxi that stands there hides; when
   this one has landed, that one gets the stop it came from. */
void taxi_update_l16(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    float old_pos[4], old_rot[4], step[4], from_pos[4], to_pos[4], from_rot[4], to_rot[4], hero_offset[4];
    Hero *hero;
    Hero *passenger;
    float zero;
    Moby *other;
    VoicePoolRow *row;
    LevelCuboid *cuboids;
    float *pos;
    int voice;
    int stop;
    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    set_moby_dialogue_record_value(moby, (moby->flags ^ 1) & 1);
    switch (moby->state) {
        case TAXI_SETS_UP:
            vars->voice = -1;
            initialize_taxi_stop_state_l16(moby);
            break;
        case TAXI_WAITS:
            hero = &g_hero;
            if ((Moby *)hero->ground_moby == moby && hero->air_frames.s == 0) {
                /* A whole matrix: it goes on into the three arrays after from_pos. */
                matrix_from_basis_rows(from_pos, &moby->rot_row0);
                FastVecSub(hero_offset, &hero->motion.pos, &moby->pos);
                hero_offset[3] = 0;
                transform_vector(hero_offset, hero_offset, from_pos);
                if (absolute_float(hero_offset[1]) < 1.2f) {
                    select_taxi_route_l16(moby);
                    request_taxi_destination_help_message(moby);
                    if ((pad0_pressed & PAD_TRIANGLE) && kalebo3_help_message_selector == HELP_ASKS_TAXI) {
                        moby->state = TAXI_STARTS;
                        other = find_taxi_at_stop(moby, vars->end_stop);
                        if (other != 0) {
                            other->state = TAXI_HIDES;
                            other->flags |= MOBY_HIDDEN;
                            other->visible = 0;
                            other->collision = 0;
                        }
                    }
                }
            }
            break;
        case TAXI_STARTS:
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.5f, &vars->blend,
                                   &vars->blend_vel);
            pos = from_pos;
            stop = vars->stop[vars->start_stop];
            cuboids = kalebo3_level_cuboids;
            qcopy(pos, &cuboids[stop].pos);
            qcopy(from_rot, &cuboids[stop].rot);
            zero = 0.0f;
            SamplePathAt_r(zero, vars->path, 0, to_pos, to_rot, 0);
            lerp_vector(&vars->base_pos, from_pos, to_pos, vars->blend);
            vars->base_rot.y = FastAddRots(FastSubRots(to_rot[1], from_rot[1]) * vars->blend, from_rot[1]);
            vars->base_rot.z = FastAddRots(FastSubRots(to_rot[2], from_rot[2]) * vars->blend, from_rot[2]);
            if (1.0f <= vars->blend) {
                vars->blend = zero;
                vars->blend_vel = zero;
                moby->state = TAXI_FOLLOWS_PATH;
            }
            break;
        case TAXI_FOLLOWS_PATH:
            if (advance_taxi_path(moby)) {
                *(int *)&vars->blend = 0;
                *(int *)&vars->blend_vel = 0;
                moby->state = TAXI_LANDS;
            }
            break;
        case TAXI_LANDS:
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.5f, &vars->blend,
                                   &vars->blend_vel);
            pos = to_pos;
            stop = vars->stop[vars->end_stop];
            cuboids = kalebo3_level_cuboids;
            qcopy(pos, &cuboids[stop].pos);
            qcopy(to_rot, &cuboids[stop].rot);
            sample_camera_path(vars->path, 0, from_pos, from_rot, 0, (float)vars->path->count);
            lerp_vector(&vars->base_pos, from_pos, to_pos, vars->blend);
            vars->base_rot.y = FastAddRots(FastSubRots(to_rot[1], from_rot[1]) * vars->blend, from_rot[1]);
            vars->base_rot.z = FastAddRots(FastSubRots(to_rot[2], from_rot[2]) * vars->blend, from_rot[2]);
            if (1.0f <= vars->blend) {
                *(int *)&vars->blend = 0;
                *(int *)&vars->blend_vel = 0;
                moby->state = TAXI_WAITS;
                move_hidden_taxi_to_free_stop_l16(moby);
            }
            break;
        case TAXI_NOT_THERE_YET:
            if (gHaveMapOMatic) {
                MobyClass *class = moby->pclass;
                unsigned short flags = moby->flags;
                int collision = class->collision;
                moby->visible = 1;
                moby->collision = collision;
                moby->flags = flags & (u16)~MOBY_HIDDEN;
                moby->state = TAXI_WAITS;
            }
            break;
    }
    apply_taxi_wobble(moby);
    if (moby->state >= TAXI_STARTS && moby->state <= TAXI_LANDS) {
        passenger = &g_hero;
        passenger->jump_lock_timer = 2; /* they cannot jump off */
        passenger->carried_timer = 2;
        lay_taxi_barrier_path_l16(moby);
        if (voice_is_playing(moby, vars->voice) == 0) {
            vars->voice = Moby_PlaySound_i(0, VOICE_LOOPS, moby);
        }
    } else if (voice_is_playing(moby, vars->voice) != 0) {
        voice = vars->voice;
        if (voice != -1) {
            row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice));
            if (row->owner == moby && row->state != VOICE_FREE) {
                Sound_StopSlot(voice);
            }
        }
        vars->voice = -1;
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

extern unsigned char item_available[];

/* Finds the stop the taxi stands at and puts it there. Before the hero has the Map-O-Matic only the taxi at the ship
   shows. BUG: with no stop near, start_stop stays -1, and the end reads the word before stop[]. Both taxis are placed
   at a stop (measured). */
void initialize_taxi_stop_state_l16(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    int *stops = &vars->stop[0];
    int i;
    int offset;
    char *cuboids;
    vars->start_stop = -1;
    for (i = 0; i < TAXI_STOPS; i++) {
        if (fast_vec_dist(&moby->pos, &kalebo3_level_cuboids_m[stops[i]].pos) < 1.0f) {
            vars->start_stop = i;
        }
    }
    if (item_available[ITEM_MAP_O_MATIC] != 0 || vars->start_stop == TAXI_STOP_SHIP) {
        int collision = moby->pclass->collision;
        moby->visible = 1;
        moby->collision = collision;
        moby->flags = moby->flags & ~MOBY_HIDDEN;
        moby->state = TAXI_WAITS;
    } else {
        moby->state = TAXI_NOT_THERE_YET;
        moby->visible = 0;
        moby->flags = moby->flags | MOBY_HIDDEN;
        moby->collision = 0;
    }
    {
        int *selected = stops;
        selected += vars->start_stop;
        offset = *selected * sizeof(LevelCuboid);
    }
    cuboids = (char *)kalebo3_level_cuboids_m;
    qcopy(&vars->base_pos, &((LevelCuboid *)(offset + (int)cuboids))->pos);
    qcopy(&vars->base_rot, &((LevelCuboid *)(offset + (int)cuboids))->rot);
}

/* Picks the path and the end stop for the stop the taxi stands at. */
void select_taxi_route_l16(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    LevelPath *path;
    float to_blend, speed, accel, length;
    switch (vars->start_stop) {
        case TAXI_STOP_HELPDESK:
            vars->path = (LevelPath *)kalebo3_path_table[vars->route[0]];
            vars->end_stop = TAXI_STOP_LOBBY;
            break;
        case TAXI_STOP_LOBBY:
            vars->path = (LevelPath *)kalebo3_path_table[vars->route[1]];
            vars->end_stop = TAXI_STOP_HELPDESK;
            break;
        case TAXI_STOP_SHIP:
            vars->path = (LevelPath *)kalebo3_path_table[vars->route[3]];
            vars->end_stop = TAXI_STOP_LOBBY;
            break;
    }
    /* 20 per second at most: it takes the first piece of the path as long as all others. */
    path = vars->path;
    length = fast_vec_dist(&path->points[0], &path->points[1]);
    speed = g_frame_time * 20.0f;
    accel = g_frame_time_sq * 5.0f;
    to_blend = 1.0f / (length * (float)vars->path->count);
    *(int *)&vars->blend_vel = 0;
    *(int *)&vars->blend = 0;
    vars->path_speed = speed * to_blend;
    vars->path_accel = accel * to_blend;
}

/* The taxi has landed: the one that hid there comes to the stop where this one started. */
void move_hidden_taxi_to_free_stop_l16(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    Moby *other = find_taxi_at_stop(moby, vars->end_stop);
    if (other != 0) {
        int offset = vars->stop[vars->start_stop] * sizeof(LevelCuboid);
        char *cuboids = (char *)kalebo3_level_cuboids_m;
        qcopy(&other->pos, &((LevelCuboid *)(offset + (int)cuboids))->pos);
        qcopy(&other->rot, &((LevelCuboid *)(offset + (int)cuboids))->rot);
        initialize_taxi_stop_state_l16(other);
    }
    vars->start_stop = vars->end_stop;
}

/* Moves a taxi along its route for a frame, slower at both ends. Returns 1 when it is at the end. */
int advance_taxi_path(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    LevelPath *path;
    ApproachWithVelocity_v(1.0f, vars->path_accel, vars->path_accel, vars->path_speed, &vars->blend, &vars->blend_vel);
    path = vars->path;
    sample_camera_path(path, 0, &vars->base_pos, &vars->base_rot, 0, vars->blend * (float)(path->count - 1));
    return vars->blend >= 1.0f;
}

/* Asks the hero whether they want to go to the end stop. */
void request_taxi_destination_help_message(Moby *moby) {
    switch (((KaleboTaxiVars *)moby->pvars)->end_stop) {
        case TAXI_STOP_HELPDESK:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_VISIT_HELPDESK);
            break;
        case TAXI_STOP_LOBBY:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_RETURN_TO_LOBBY);
            break;
        case TAXI_STOP_SHIP:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_GO_TO_SHIP);
            break;
        case TAXI_STOP_QWARK:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_VISIT_QWARK);
            break;
        case TAXI_STOP_RACEWAY:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_GO_TO_RACEWAY);
            break;
        default:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_TAKE_TAXI);
            break;
    }
}

/* Puts the taxi at its place and lets it float: up and down by 0.25, and to the sides by 5 degrees. */
void apply_taxi_wobble(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    float phase, value, phase_step;
    qcopy(&moby->pos, &vars->base_pos);
    qcopy(&moby->rot, &vars->base_rot);
    phase = FastAddRots(vars->bob_phase, g_frame_time * DEG(120));
    vars->bob_phase = phase;
    value = FastSin(phase);
    phase_step = g_frame_time * DEG(97);
    moby->pos.z += value * 0.25f;
    phase = FastAddRots(vars->pitch_phase, phase_step);
    vars->pitch_phase = phase;
    value = FastAddRots(moby->rot.y, FastSin(phase) * DEG(5));
    phase_step = g_frame_time * DEG(53);
    moby->rot.y = value;
    phase = FastAddRots(vars->roll_phase, phase_step);
    vars->roll_phase = phase;
    moby->rot.x = FastAddRots(moby->rot.x, FastSin(phase) * DEG(5));
    if (moby->rot.x > DEG(10)) {
        moby->rot.x = DEG(10);
    } else if (moby->rot.x < -DEG(10)) {
        moby->rot.x = -DEG(10);
    }
    if (moby->rot.y > DEG(10)) {
        moby->rot.y = DEG(10);
    } else if (moby->rot.y < -DEG(10)) {
        moby->rot.y = -DEG(10);
    }
}

extern float taxi_barrier_points_l16[7][4]; /* the points of the wall, seen from the taxi */

/* Lays a path of 7 points round the taxi. The hero cannot leave it, so they stay on the taxi in flight. */
void lay_taxi_barrier_path_l16(Moby *moby) {
    KaleboTaxiVars *vars = (KaleboTaxiVars *)moby->pvars;
    int barrier = vars->barrier_path;
    if (barrier != -1) {
        LevelPath *path = (LevelPath *)kalebo3_path_table[barrier];
        if (path->count == 7) {
            int i;
            Hero *hero;
            for (i = 0; i < 7; i++) {
                transform_vector_by_basis(&path->points[i], taxi_barrier_points_l16[i], &moby->rot_row0);
                FastVecAdd(&path->points[i], &path->points[i], &moby->pos);
            }
            hero = &g_hero;
            hero->path_constrain_pending = vars->barrier_path;
        }
    }
}


/* ---- Gates and buttons of the grindrails ----

   Moby.command of a gate or a button is 1 while it is on. grindrail_barrier_update in
   src/overlays/shared/elite_commando_and_armed_transport.c looks at them, and takes its barrier away. */

typedef struct GrindrailGateVars {
    s32 timer; /* 0x00 frames until it is off again */
} GrindrailGateVars;

enum GrindrailGateState { GRINDRAIL_GATE_STARTS = 0, GRINDRAIL_GATE_READY = 1, GRINDRAIL_GATE_ON = 2 };

/* A box round a gate, seen from it: x from and to, y, z. */
#define IN_GATE_BOX(point, box)                                                                          \
    ((box)[0] < (point)[0] && (point)[0] < (box)[1] && (box)[2] < (point)[1] && (point)[1] < (box)[3] && \
     (box)[4] < (point)[2] && (point)[2] < (box)[5])

extern float grindrail_gate_local_trigger_bounds[6];
extern int l16_grindrail_gate_command_duration_frames SDATA(l16_grindrail_gate_command_duration_frames);
extern int l16_grindrail_gate_glow_bright_color SDATA(l16_grindrail_gate_glow_bright_color);
extern int l16_grindrail_gate_glow_dim_color SDATA(l16_grindrail_gate_glow_dim_color);

/* Gate over a grindrail (1439): it is on for 600 ticks (measured) when the hero goes through it. It pulses between
   bright and dark, twice a second. */
void grindrail_gate_update(Moby *moby) {
    GrindrailGateVars *vars = (GrindrailGateVars *)moby->pvars;
    Vec4 *hero_pos;
    float matrix[16];
    float offset[4];
    float phase;
    int period = scale_ticks(30);

    phase = IntToFloat(kalebo3_frame_count % period) / IntToFloat(period);
    moby->glow_color = FastTweenColor_v(FastSin(phase * 6.28318f - 3.14159f) * 0.5f + 0.5f,
                                        l16_grindrail_gate_glow_bright_color, l16_grindrail_gate_glow_dim_color);
    switch (moby->state) {
        case GRINDRAIL_GATE_STARTS:
            moby->state = GRINDRAIL_GATE_READY;
            moby->update_dist = 255;
            break;
        case GRINDRAIL_GATE_READY:
            hero_pos = &g_hero.motion.pos;
            if (fast_vec_dist(&moby->pos, hero_pos) < 16.0f) {
                matrix_from_basis_rows(matrix, &moby->rot_row0);
                FastVecSub(offset, hero_pos, &moby->pos);
                transform_vector(offset, offset, matrix);
                if (IN_GATE_BOX(offset, grindrail_gate_local_trigger_bounds)) {
                    moby->command = 1;
                    moby->state = GRINDRAIL_GATE_ON;
                    vars->timer = scale_ticks(l16_grindrail_gate_command_duration_frames);
                    Moby_PlaySound(1, 0, (int)moby);
                }
            }
            break;
        case GRINDRAIL_GATE_ON:
            if (fast_dec_timer(&vars->timer)) {
                moby->state = GRINDRAIL_GATE_READY;
                moby->command = 0;
            }
            break;
    }
}

extern float bounds_trigger_box[6];
extern int l16_local_bounds_trigger_command_timeout_frames SDATA(l16_local_bounds_trigger_command_timeout_frames);
extern int l16_local_bounds_trigger_dim_glow_color SDATA(l16_local_bounds_trigger_dim_glow_color);
extern int l16_local_bounds_trigger_bright_glow_color SDATA(l16_local_bounds_trigger_bright_glow_color);

/* The other gate over a grindrail (1441): a little smaller, else the same. */
void small_grindrail_gate_update(Moby *moby) {
    GrindrailGateVars *vars = (GrindrailGateVars *)moby->pvars;
    Vec4 *hero_pos;
    float matrix[16];
    float offset[4];
    float phase;
    int period = scale_ticks(30);
    phase = IntToFloat(kalebo3_frame_count % period) / IntToFloat(period);
    moby->glow_color =
        FastTweenColor_v(FastSin(phase * 6.28318f - 3.14159f) * 0.5f + 0.5f, l16_local_bounds_trigger_dim_glow_color,
                         l16_local_bounds_trigger_bright_glow_color);
    switch (moby->state) {
        case GRINDRAIL_GATE_STARTS:
            moby->state = GRINDRAIL_GATE_READY;
            moby->update_dist = 255;
            break;
        case GRINDRAIL_GATE_READY:
            hero_pos = &g_hero.motion.pos;
            if (fast_vec_dist(&moby->pos, hero_pos) < 16.0f) {
                matrix_from_basis_rows(matrix, &moby->rot_row0);
                FastVecSub(offset, hero_pos, &moby->pos);
                offset[3] = 0.0f;
                transform_vector(offset, offset, matrix);
                if (IN_GATE_BOX(offset, bounds_trigger_box)) {
                    Moby_PlaySound(1, 0, (int)moby);
                    moby->command = 1;
                    moby->state = GRINDRAIL_GATE_ON;
                    vars->timer = scale_ticks(l16_local_bounds_trigger_command_timeout_frames);
                }
            }
            break;
        case GRINDRAIL_GATE_ON:
            if (fast_dec_timer(&vars->timer)) {
                moby->state = GRINDRAIL_GATE_READY;
                moby->command = 0;
            }
            break;
    }
}

typedef struct GrindrailButtonVars {
    f32 glow_phase; /* 0x00 an angle */
    s32 timer; /* 0x04 the hero can press it when this is 0; nothing here sets it */
} GrindrailButtonVars;

enum GrindrailButtonState {
    GRINDRAIL_BUTTON_STARTS = 0,
    GRINDRAIL_BUTTON_READY = 1,
    GRINDRAIL_BUTTON_PRESSED = 2 /* for good; has no code */
};

/* Hero.grind_pose while the hero leans out to one side and swings the wrench (assumed) */
#define GRIND_POSE_ONE_SIDE 2
#define GRIND_POSE_OTHER_SIDE 3

/* Four floats. KEPT: a short, for the address from $gp. */
extern short grindrail_button_local_offset;
extern void activate_grindrail_button(Moby *);

/* Button beside a grindrail (1442). The hero presses it when they pass it, leaning out to its side; a weapon also does
   it. It pulses red, then green. */
void grindrail_button_update(Moby *moby) {
    GrindrailButtonVars *vars = (GrindrailButtonVars *)moby->pvars;
    Vec4 *hero_pos;
    Hero *hero;
    float offset[4];
    float blend;
    switch (moby->state) {
        case GRINDRAIL_BUTTON_STARTS:
            moby->state = GRINDRAIL_BUTTON_READY;
            vars->glow_phase = random_angle_radians();
            break;
        case GRINDRAIL_BUTTON_READY:
            if (fast_dec_timer(&vars->timer)) {
                hero_pos = &g_hero.motion.pos;
                if (vec_distance_xy(&moby->pos, hero_pos) < 4.0f) {
                    hero = HERO_OF_POS(hero_pos);
                    if (hero->state.current == HERO_STATE_GRIND && hero->grind_pose != -1) {
                        /* The place to hit, seen from the hero: y is along the rail (assumed), x to the side. */
                        transform_vector_by_basis(offset, &grindrail_button_local_offset, &moby->rot_row0);
                        FastVecAdd(offset, offset, &moby->pos);
                        FastVecSub(offset, offset, hero_pos);
                        transform_vector_by_basis(offset, offset, (char *)hero_pos - 64); /* Hero.inv_rot_matrix */
                        if (absolute_float(offset[1]) < 0.1f) {
                            if ((offset[0] > 0.0f && hero->grind_pose == GRIND_POSE_OTHER_SIDE) ||
                                (offset[0] < 0.0f && hero->grind_pose == GRIND_POSE_ONE_SIDE)) {
                                activate_grindrail_button(moby);
                                Moby_PlaySound(1, 0, (int)moby);
                            }
                        }
                    }
                }
            }
            if (MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0)) {
                activate_grindrail_button(moby);
                Moby_PlaySound(0, 0, (int)moby);
                moby->hit_slot = MOBY_NO_HIT;
            }
            break;
    }
    vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(720));
    blend = (FastSin(vars->glow_phase) + 1.0f) * 0.5f;
    if (moby->command) {
        moby->glow_color = FastTweenColor_v(blend, 0x80208020, 0x80202020);
    } else {
        moby->glow_color = FastTweenColor_v(blend, 0x80202080, 0x80202020);
    }
}

/* Presses a grindrail button. */
void activate_grindrail_button(Moby *moby) {
    ((GrindrailButtonVars *)moby->pvars)->glow_phase = -3.1415925f;
    moby->command = 1;
    moby->state = GRINDRAIL_BUTTON_PRESSED;
}

/* ---- Chomper (1445) ---- */

/* A trap with teeth (assumed) that runs on the ground of an area and bites. */
typedef struct ChomperVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    SuckRecord suck; /* 0x060 the Suck Cannon can take it */
    ColorFade fade; /* 0x110 */
    Knockback knock; /* 0x120 */
    TargetLock lock; /* 0x180 */
    Vec4A home; /* 0x1D0 */
    u8 pad_1E0[16];
    s32 path; /* 0x1F0 round the area that it cannot leave */
    f32 turn_velocity; /* 0x1F4 */
    f32 yaw_offset; /* 0x1F8 its way is turned by this; nothing here sets it */
    u8 pad_1FC[8];
    f32 speed; /* 0x204 */
    f32 fall; /* 0x208 how far it came down in the last frame */
    u8 pad_20C[20];
    Manip jaw_scale; /* 0x220 of joint 1, for the cheat */
} ChomperVars;

enum ChomperState {
    CHOMPER_STARTS = 0,
    CHOMPER_WAITS = 1, /* at home, for somebody to come */
    CHOMPER_STATE_2 = 2, /* nothing sets this one or the next */
    CHOMPER_STATE_3 = 3,
    CHOMPER_RUNS = 4, /* at its target */
    CHOMPER_BITES = 5,
    CHOMPER_GOES_HOME = 6,
    CHOMPER_IN_SUCK_CANNON = 7, /* CarriedMobyUpdate moves it */
    CHOMPER_IS_HIT = 8 /* it flies off, and explodes when it comes down */
};

enum ChomperAnim { CHOMPER_ANIM_RUN = 0, CHOMPER_ANIM_BITE = 1, CHOMPER_ANIM_WAIT = 2 };

extern void update_chomper_hit_reaction_and_target(Moby *);
extern float move_chomper_toward_position(Moby *, void *);
/* KEPT: the floats behind the ints; the order of the arguments decides the order of the code. */
extern void collect_mobies_in_sphere_at_moby_point_v(void *, int, int, float, float, float, int, int,
                                                     int) __asm__("func_L00_0025AA20");
/* The animations for SuckRecord.anims, 8 bytes or more. KEPT: a short, for the address from $gp. */
extern short chomper_move_params;

/* Chomper: runs at the hero, a Decoy or a chicken that is in its area and within 16 of its home, and bites. */
void chomper_update(Moby *moby) {
    ChomperVars *vars = (ChomperVars *)moby->pvars;
    update_chomper_hit_reaction_and_target(moby);
    apply_big_head_cheat(2.1f, (int)moby, 1, &vars->jaw_scale);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, kalebo3_camera_pos) < 29.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 23;
    }
    switch (moby->state) {
        case CHOMPER_STARTS:
            if (vars->path == -1) {
                DeleteMoby(moby);
                return;
            }
            vars->info.max_health = 1;
            vars->info.weight = 0;
            vars->info.health = 1.0f;
            vars->suck.anims = (u8 *)&chomper_move_params;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            qcopy(&vars->home, &moby->pos);
            moby->state = CHOMPER_WAITS;
            if (moby->next_seq != CHOMPER_ANIM_WAIT) {
                MobyBlendAnimation(moby, CHOMPER_ANIM_WAIT, 0, scale_ticks(20));
            }
            vars->info.look_range = truncate_float_to_s32_r(8.0f);
            vars->info.look_height = truncate_float_to_s32_r(3.2f);
            break;
        case CHOMPER_WAITS:
            if (vars->lock.result != LOCK_NONE) {
                moby->state = CHOMPER_RUNS;
                if (moby->next_seq != CHOMPER_ANIM_RUN) {
                    MobyBlendAnimation(moby, CHOMPER_ANIM_RUN, 0, scale_ticks(20));
                }
            }
            break;
        case CHOMPER_STATE_2:
        case CHOMPER_STATE_3:
            break;
        case CHOMPER_RUNS:
            if (move_chomper_toward_position(moby, &vars->lock.pos) < 1.25f) {
                moby->state = CHOMPER_BITES;
                if (moby->next_seq != CHOMPER_ANIM_BITE) {
                    MobyBlendAnimation(moby, CHOMPER_ANIM_BITE, 0, scale_ticks(20));
                }
            } else if (vars->lock.result == LOCK_NONE) {
                moby->state = CHOMPER_GOES_HOME;
            }
            break;
        case CHOMPER_BITES: {
            float *yaw = &moby->rot.z;
            float angle = fast_atan2(vars->lock.pos.f[0] - moby->pos.x, vars->lock.pos.f[1] - moby->pos.y);
            SteerAngleWithVelocity(yaw, &vars->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
            if (moby_anim_passes_frame(moby, 13.0f)) {
                /* Its jaws hurt within 0.333. */
                collect_mobies_in_sphere_at_moby_point_v(moby, 0, HIT_HURTS_HERO, 0.333f, 1.0f, 1.0f, 0, 1, 0);
            } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) && fast_vec_dist(&moby->pos, &vars->lock.pos) > 1.5f) {
                moby->state = CHOMPER_RUNS;
                if (moby->next_seq != CHOMPER_ANIM_RUN) {
                    MobyBlendAnimation(moby, CHOMPER_ANIM_RUN, 0, scale_ticks(20));
                }
            }
            break;
        }
        case CHOMPER_GOES_HOME:
            if (move_chomper_toward_position(moby, &vars->home) < 1.0f) {
                moby->state = CHOMPER_WAITS;
                if (moby->next_seq != CHOMPER_ANIM_WAIT) {
                    MobyBlendAnimation(moby, CHOMPER_ANIM_WAIT, 0, scale_ticks(20));
                }
            } else if (vars->lock.result != LOCK_NONE) {
                moby->state = CHOMPER_RUNS;
            }
            break;
        case CHOMPER_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knock)) {
                moby->state = CHOMPER_WAITS;
                vars->suck.state = SUCK_FREE;
            }
            break;
        case CHOMPER_IS_HIT:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST)) {
                spawn_small_explosion(moby, &moby->pos, 6, 0.5f, 13.0f);
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
            }
            break;
    }
}

extern float chomper_knockback_gravity SDATA(chomper_knockback_gravity);
extern float chomper_knockback_horizontal_speed_approach_rate SDATA(chomper_knockback_horizontal_speed_approach_rate);
extern float chomper_knockback_vertical_speed SDATA(chomper_knockback_vertical_speed);
extern float chomper_knockback_horizontal_speed SDATA(chomper_knockback_horizontal_speed);

/* What all states of a chomper have in common: any hit throws it off, and it looks for a target in its area. */
void update_chomper_hit_reaction_and_target(Moby *moby) {
    ChomperVars *vars = (ChomperVars *)moby->pvars;
    HitMessage *hit;
    /* KEPT: two variables with two uses each; with four the function has other registers. */
    int height_or_path;
    int flags_or_entry;
    float scratch[8]; /* the push of the hit, then its angle */

    if (moby->state == CHOMPER_STARTS) {
        return;
    }
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit) {
        flags_or_entry = 512;
        vars->knock.radius = flags_or_entry;
        vars->knock.height = 0.5f;
        vars->knock.gravity = chomper_knockback_gravity * g_frame_time_sq;
        vars->knock.drag = chomper_knockback_horizontal_speed_approach_rate * g_frame_time_sq;
        vars->knock.speed = chomper_knockback_horizontal_speed * g_frame_time;
        vars->knock.rise_speed = chomper_knockback_vertical_speed * g_frame_time;
        height_or_path = KNOCK_DEAD | 0x9;
        vars->knock.flags = height_or_path;
        vars->knock.unk_3D = 0;
        vars->knock.end_speed = g_frame_time * 2.0f;
        moby->flags &= ~MOBY_IS_TARGET;
        *(u128 *)scratch = *(u128 *)&hit->push;
        split_hit_push(scratch, scratch + 4, &vars->knock.speed, &vars->knock.rise_speed);
        InitKnockback_v(moby, &vars->knock, 5, 1, 0, scratch[4]);
        vars->knock.top_anim_time = 8.0f;
        vars->knock.land_anim_time = 16.0f;
        moby->state = CHOMPER_IS_HIT;
        moby->collision = 0;
        vars->fade.color[0] = 120;
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
    flags_or_entry = (int)&kalebo3_path_table[vars->path];
    height_or_path = *(int *)flags_or_entry;
    if (FindNearestEligibleMoby_v(moby, &vars->lock, 16.0f, 0, 0, ((LevelPath *)height_or_path)->points,
                                  ((LevelPath *)height_or_path)->count) != LOCK_NONE) {
        /* Too far from its home, or on another floor. */
        if (vec_distance_xy(&vars->home, &vars->lock.pos) > 16.0f ||
            absolute_float(moby->pos.z - vars->lock.pos.f[2]) > 3.0f) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        Hero *hero = &g_hero;
        vars->lock.moby = hero->moby;
        qcopy(&vars->lock.pos, &hero->motion.pos);
    }
}

extern float ApproachWithVelocity_r(float *, float, float, float, float, float *) __asm__("func_00214D88");

/* Lets a chomper run at a place, but not out of its area. Returns how far away it was. */
float move_chomper_toward_position(Moby *moby, void *place) {
    float *target = place;
    ChomperVars *vars = (ChomperVars *)moby->pvars;
    float moved;
    float step[4];
    float distance;
    float old_z;
    float yaw = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
    yaw = FastAddRots(yaw, vars->yaw_offset);
    old_z = moby->pos.z;
    moved = 0.0f;
    distance = fast_vec_dist(&moby->pos, target);
    SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(720),
                           g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
    ApproachWithVelocity_r(&moved, distance, g_frame_time_sq * 8.0f, g_frame_time_sq * 12.0f, g_frame_time * 4.0f,
                           &vars->speed);
    vec_scale_to_length(step, &moby->rot_row0, vars->speed);
    /* BUG: `fall` is above 0 on the way down, so this takes the fall back instead of adding to it (assumed). */
    step[2] = vars->fall - g_frame_time_sq * 10.0f;
    MoveMobyWithCollision(moby, step, 0.5f, 0.5f, 0.0f, 16);
    /* The area: the function takes a path number in place of a pointer (assumed). */
    push_point_out_of_path(0.333f, *(void **)&vars->path, &moby->pos, &moby->pos);
    vars->fall = old_z - moby->pos.z;
    return distance;
}
