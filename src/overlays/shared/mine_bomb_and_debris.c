/* What three weapons send out, and what explosions leave behind: the mine (class MINE_74), the bomb (BOMB_121), the
   missile of the Devastator (GOLD_DEVASTATOR_MISSILE, for the normal one too) with the smoke of its shot, burning
   pieces (FALLING_SPARK), balls of light (GLOW_PARTICLE) and the pieces of crates.

   The gloves in trespasser_and_throwing_gloves.c make and throw the mine and the bomb; the Devastator in
   visibomb_and_pyrocitor.c fires the missile. docs/game/weapons.md tells it all together. Starts at 0x002AB910. */
#include "common.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/collision.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/fast_vector_math.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "structs/level_records.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/render/partupd.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "overlays/shared/frame_counts.h"
#include "structs/pad.h"
#include "enums/ground_type.h"
#include "enums/item_id.h"
#include "enums/game_mode.h"
#include "pvars/bomb.h"
#include "pvars/mine.h"
#include "pvars/missile.h"
#include "structs/camera.h"
#include "structs/flash_light.h"
#include "structs/gs_packet.h"
#include "structs/target_info.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "structs/moby_anim.h"
#include "structs/hit_response.h"
#include "structs/particle.h"

extern Hero g_hero;
extern CameraSystem gCameraLvl;
extern CollisionHit coll_hit_result;
extern int pad_held; /* g_controller_state.held */
extern char voice_pool[];

extern FlashLight mine_flash;
extern FlashLight gold_mine_flash;
extern unsigned char gold_weapon_purchased[]; /* by ItemId */
extern Moby *g_coll_hit_moby; /* coll_hit_result.moby */
extern float level_coll_hit_point_z[]; /* coll_hit_result.point, its z */
extern char level_coll_resolved_pos[]; /* coll_hit_result.pushed */

extern float frame_scale MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int level_frame_count MACRO_ADDR;
extern PoolTile *level_pool_draw_tiles SDATA(level_pool_draw_tiles);
extern int level_pool_draw_count SDATA(level_pool_draw_count);
extern int mine_force_burst SDATA(mine_force_burst);
extern float mine_bounce_ramp_duration SDATA(mine_bounce_ramp_duration);
extern s32 level_camera_pos[]; /* gCameraLvl.pos */
extern Moby *coll_sphere_moby_hits[];
extern Moby *active_mobies[];
extern short thrown_mine_list[];
extern unsigned char *part_type_textures[];

/* KEPT: the next ones take their floats in another order than the headers say. */
extern void make_hit_descriptor_v(void *, void *, int, void *, float) __asm__("func_L00_0025A8C0");
extern int coll_sphere_mobys_v(void *, int, void *, void *, float) __asm__("func_L00_001F2BE8");
extern int move_moby_xy_with_collision_constraints_v(void *, void *, void *, float, float, float, float,
                                                     int) __asm__("func_L00_002594C8");

/* tween_color with its arguments in another order. */
extern int blend_color(int, int, float) __asm__("func_L00_00237B70");

extern int truncate_float_to_s32(float);

#define HIT_MOBY ((Moby *)coll_hit_result.moby)

/* KEPT: both, with the test for 0 inside: the compiler makes other code of !IS_GONE, or of that test outside. */
#define IS_THERE(moby) ((moby) != 0 && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED)
#define IS_GONE(moby) ((moby) == 0 || (moby)->state == MOBY_FREE || (moby)->state == MOBY_DELETED)

/* The camera shakes less, the further away the blast is; from 20 on it stays the same. */
#define BLAST_SHAKE(distance, far) ((distance) < 20.0f ? 0.4f - (distance) * 0.0175f : (far))

/* Stops the sound of the chase. */
#define STOP_MINE_VOICE                                                          \
    voice = vars->voice;                                                         \
    if (voice != -1) {                                                           \
        char *pool = voice_pool;                                                 \
        VoicePoolRow *row = (VoicePoolRow *)(pool + voice * sizeof(SoundVoice)); \
        if (row->owner == m && row->state != 0) {                                \
            Sound_StopSlot(voice);                                               \
        }                                                                        \
    }

/* A way in any direction: each part from -1 to 1. */
#define RANDOM_WAY(way)                             \
    (way).q = 0;                                    \
    (way).f[0] = random_float_between(-1.0f, 1.0f); \
    (way).f[1] = random_float_between(-1.0f, 1.0f); \
    (way).f[2] = random_float_between(-1.0f, 1.0f);

typedef float V[4] __attribute__((aligned(16)));

/* ---- Mine ---- */

/* Animations (Moby.seq). */
#define MINE_ANIM_RESTS 0
#define MINE_ANIM_WAKES 1
#define MINE_ANIM_CHASES 2

/* Mine: one frame. In the hand it hangs on the glove and shows where it would come down. Thrown, it flies and bounces;
   a hard fall, or something that can be hit, sets it off. In water it sinks slowly. It is armed when it lies still on
   ground that does not move, or 120 ticks after the throw; one that is still in the air then goes off. Armed, it goes
   off when any active moby is within 1.5, also a crate, and goes after the nearest target within 4 (8 for the gold one,
   three times that when a Taunter calls it). While it chases, it also goes off near the hero, and after ten seconds.
   The blast depends on where it is: splashes in water, a ball of fire in the air, else dirt and smoke. */
void mine_update(Moby *m) {
    FlashLight flash = mine_flash;
    FlashLight gold_flash = gold_mine_flash;
    Vec4 thrown_back;
    Vec4 old;
    Vec4 up;
    MineVars *vars;
    Moby *link; /* pvars link of the ground: not 0 if it moves */
    int state;

    link = 0;
    old.q = 0;
    up.q = 0;
    /* For thrown_back: 2 a second upwards. */
    old.f[2] = g_frame_time + g_frame_time;
    up.f[2] = 1.0f;
    thrown_back.q = old.q;
    vars = (MineVars *)m->pvars;
    /* In the hand (state 0) it hides with the hero, and goes with the glove. */
    if ((g_hero.hide_hero != 0 || g_hero.hide_item != 0) && m->state == 0) {
        m->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
    } else {
        m->flags &= ~(MOBY_NO_ANIM | MOBY_HIDDEN);
    }
    if ((g_hero.items[0].moby == 0 || g_hero.items[0].moby->oclass != MOBY_CLASS_MINE_GLOVE) && m->state == 0) {
        DeleteMoby(m);
        return;
    }
    if (g_hero.vehicle_mode != 0 && m->state == 0) {
        DeleteMoby(m);
        return;
    }
    if (IS_THERE(vars->owner) && vars->owner->oclass == MOBY_CLASS_MINE_GLOVE && vars->released == 0 &&
        0.0f < FastVecLength(&vars->velocity)) {
        /* On ground that moves, first try a landing on it; else show the mark on ground that stands still. */
        if (g_hero.ground_moby == 0 || get_moby_ride(g_hero.ground_moby) == 0) {
            predict_mine_impact(vars, m, PREDICT_ANY);
        } else if (predict_mine_impact(vars, m, PREDICT_MOVING_GROUND) == 0) {
            predict_mine_impact(vars, m, PREDICT_HIDE_ON_MOVING_GROUND);
        }
    }
    state = m->state;
    if (state == 0) {
        if (g_hero.items[0].moby != 0 && g_hero.items[0].moby->oclass == MOBY_CLASS_MINE_GLOVE) {
            float turn[4][4];
            float hand[4][4];
            Vec4 rot;
            {
                /* It takes the turn of the hand, upside down. */
                rot.q = 0;
                rot.f[0] = DEG(180);
                euler_to_matrix(turn, &rot);
                get_moby_joint_matrix_in_level(vars->owner, 0, hand);
                multiply_matrix(turn, hand, turn);
                copy_matrix3x4(&m->rot_row0, turn);
                m->collision = 0;
                m->flags |= MOBY_OWN_MATRIX;
            }
            return;
        }
        DeleteMoby(m);
        return;
    }
    {
        HitInfo hit;
        {
            float bob;
            float distance;
            float ground_z;

            m->flags &= ~MOBY_OWN_MATRIX;
            qcopy(&old, &m->pos);
            /* Its fall; ten times slower under water, with a bubble now and then. */
            if (!(state & MINE_RESTS)) {
                FastVecAdd(&m->pos, &m->pos, &vars->velocity);
                if (vars->under_water == 0) {
                    vars->velocity.f[2] -= g_frame_time_sq * 9.8f;
                } else {
                    vars->velocity.f[2] -= g_frame_time_sq * 9.8f / 10.0f;
                    if (random_integer_below(scale_ticks(6) - 1) == 0) {
                        float water_z = resolve_camera_surface_height((float *)&m->pos, &hit);

                        FastVecScale(&hit, &vars->velocity, 0.25f);
                        spawn_bubble_particle(&m->pos, &hit, random_float_between(0.05f, 0.1f) * PART_SIZE_ONE,
                                              water_z);
                    }
                }
            }
            /* What it falls on gets 3 damage. */
            hit.flags = HIT_FROM_HERO;
            hit.damage = 3.0f;
            hit.source = m;
            hit.has_push = 1;
            qcopy(&hit, &vars->velocity);
            vec_set_length_xy(&hit, &hit, 1.0f);
            hit.kind = HIT_KIND_BOMB;
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.strength = 1;
            hit.source_class = m->oclass;
            /* Moby.pos is 0.4 above the place that the tests need. */
            m->pos.z -= 0.4f;
            hit.push.f[2] = 1.0f;
            /* The height of the bobbing is not part of the place that the tests below work with. */
            bob = IntToFloat(level_frame_count - vars->bob_start);
            bob = bob / scale_frames(mine_bounce_ramp_duration);
            if (1.0f < bob) {
                bob = 1.0f;
            } else if (bob < 0.0f) {
                bob = 0.0f;
            }
            m->pos.z -= vars->bob_height * FastSin(vars->bob_phase) * bob;
            if (!(m->state & MINE_RESTS) && coll_line(&old, &m->pos, COLL_BOTH_SIDES, (int)m, (int)&hit) != 0) {
                if (vars->under_water == 0 && CollType() == GROUND_WATER && vars->velocity.f[2] < 0.0f) {
                    V splash_pos;
                    V drop_velocity;
                    {
                        int i;
                        Moby *splash;

                        /* Into the water: waves, a splash and drops. */
                        pool_splash(level_pool_draw_tiles, level_pool_draw_count, 1, m->pos.x, m->pos.y, 0.5f, -0.35f);
                        vars->under_water = 1;
                        clear_vector(&vars->velocity);
                        vars->velocity.f[2] = g_frame_time * -1.5f;
                        splash_pos[0] = m->pos.x;
                        splash_pos[1] = m->pos.y;
                        splash_pos[2] = level_coll_hit_point_z[0];
                        splash = (Moby *)spawn_burst_moby(splash_pos, 2.0f);
                        if (splash != 0) {
                            splash->alpha = 112;
                        }
                        for (i = 0; i < 16; i++) {
                            float angle = random_angle_radians();
                            float radius = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
                            int life;

                            drop_velocity[0] = FastCos(angle) * radius;
                            drop_velocity[1] = FastSin(angle) * radius;
                            drop_velocity[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
                            life = random_int_between(90, 120);
                            spawn_drop_particle(splash_pos, drop_velocity, random_integer_below(2), life);
                        }
                    }
                } else if (vars->under_water != 0 || CollType() != GROUND_WATER) {
                    V off_ground;
                    V normal;
                    V slope;
                    V old_velocity;
                    {
                        /* Something that can be hit: it goes off. */
                        if (HIT_MOBY != 0 &&
                            (is_crate_moby(coll_hit_result.moby) != 0 ||
                             (HIT_MOBY->flags & (MOBY_IS_TARGET | MOBY_TAKES_HITS))) &&
                            HIT_MOBY->oclass != m->oclass && HIT_MOBY != g_hero.moby && HIT_MOBY != vars->owner) {
                            m->command = MINE_GOES_OFF;
                            if (m->state != MINE_THROWN) {
                                qcopy(&m->pos, &coll_hit_result.point);
                                m->pos.z = probe_ground_height(&m->pos, 0, 0.5f);
                            }
                        } else if (HIT_MOBY != 0 && HIT_MOBY->oclass == m->oclass) {
                            /* On another mine: it bounces off, or goes off when it falls faster than 9.8 a second. */
                            FastVecSub(&coll_hit_result.normal, &m->pos, &HIT_MOBY->pos);
                            if (vars->velocity.f[2] < g_frame_time * -9.8f) {
                                m->command = MINE_GOES_OFF;
                                qcopy(&m->pos, &coll_hit_result.point);
                                reflect_vector(&thrown_back, &vars->velocity, &coll_hit_result.normal);
                                vec_scale_to_length(&thrown_back, &thrown_back, g_frame_time + g_frame_time);
                                vec_scale_to_length(&up, &coll_hit_result.normal, 1.0f);
                            } else {
                                qcopy(&m->pos, &coll_hit_result.point);
                                vec_scale_to_length(off_ground, &coll_hit_result.normal, g_frame_time_sq * 9.7f);
                                FastVecAdd(&m->pos, &m->pos, off_ground);
                                reflect_vector(&vars->velocity, &vars->velocity, &coll_hit_result.normal);
                                FastVecScale(&vars->velocity, &vars->velocity, 0.4f);
                                vec_scale_to_length(off_ground, &coll_hit_result.normal, 1.0f);
                                FastVecDot(off_ground, &up);
                                qcopy(normal, &coll_hit_result.normal);
                                goto orient;
                            }
                        } else if ((HIT_MOBY != 0 && HIT_MOBY != g_hero.moby && HIT_MOBY != vars->owner) ||
                                   coll_hit_result.surface > 0) {
                            /* On the ground: a hard fall sets it off, and any touch under water. */
                            if (vars->under_water != 0 || CollType() == GROUND_WATER ||
                                vars->velocity.f[2] < g_frame_time * -9.8f) {
                                m->command = MINE_GOES_OFF;
                                qcopy(&m->pos, &coll_hit_result.point);
                                reflect_vector(&thrown_back, &vars->velocity, &coll_hit_result.normal);
                                vec_scale_to_length(&thrown_back, &thrown_back, g_frame_time + g_frame_time);
                                vec_scale_to_length(&up, &coll_hit_result.normal, 1.0f);
                            } else {
                                if (HIT_MOBY != 0) {
                                    link = (Moby *)get_moby_ride(HIT_MOBY);
                                }
                                qcopy(&m->pos, &coll_hit_result.point);
                                vec_scale_to_length(off_ground, &coll_hit_result.normal, g_frame_time_sq * 9.7f);
                                FastVecAdd(&m->pos, &m->pos, off_ground);
                                *(Vec4 *)old_velocity = vars->velocity;
                                reflect_vector(&vars->velocity, &vars->velocity, &coll_hit_result.normal);
                                FastVecScale(&vars->velocity, &vars->velocity, 0.6f);
                                vars->velocity.f[2] *= 0.5f;
                                if (vars->bob_height == 0.0f) {
                                    float phase;

                                    /* The first bounce sets how high it bobs. */
                                    vars->bob_height = absolute_float(old_velocity[2]) * 2.0f;
                                    phase = -DEG(135);
                                    if (0.0f < old_velocity[2]) {
                                        phase = DEG(45);
                                    }
                                    vars->bob_phase = phase;
                                    vars->bob_start = level_frame_count;
                                }
                                vec_scale_to_length(off_ground, &coll_hit_result.normal, 1.0f);
                                /* Ground flatter than 45 degrees. When it is nearly still, or on moving ground, it
                                   rests. */
                                if (0.707f < FastVecDot(off_ground, &up) && old_velocity[2] < 0.0f) {
                                    float ground = probe_ground_height(&m->pos, 0, 0.5f);

                                    if (m->pos.z < ground) {
                                        m->pos.z = ground;
                                    }
                                    vars->velocity.f[2] = -vars->velocity.f[2];
                                    if (FastVecLength(&vars->velocity) < g_frame_time * 0.5f || link != 0) {
                                        clear_vector(&vars->velocity);
                                        m->state |= MINE_RESTS;
                                        m->collision = m->pclass->collision;
                                        if (HIT_MOBY != 0 && link != 0) {
                                            vars->carrier = HIT_MOBY;
                                        }
                                    }
                                }
                                qcopy(normal, &coll_hit_result.normal);
                            orient: {
                                /* It leans with the slope, 3 degrees a frame. */
                                slope[0] = normal[0] * FastCos(m->rot.z) + normal[1] * FastSin(m->rot.z);
                                slope[1] = normal[1] * FastCos(m->rot.z) - normal[0] * FastSin(m->rot.z);
                                slope[2] = normal[2];
                                m->rot.x = step_rotation_toward_target(
                                    m->rot.x,
                                    -fast_atan2(square_root(slope[0] * slope[0] + slope[2] * slope[2]), slope[1]),
                                    DEG(3));
                                m->rot.y =
                                    step_rotation_toward_target(m->rot.y, fast_atan2(slope[2], slope[0]), DEG(3));
                            }
                            }
                        }
                    }
                }
            } else if (m->state & MINE_RESTS) {
                float ground = probe_ground_height(&m->pos, 0, 0.5f);

                if (vars->carrier != 0) {
                    /* On moving ground: goes and turns with it, goes off when the ground is gone. */
                    if (!IS_THERE(vars->carrier)) {
                        m->command = MINE_GOES_OFF;
                        vars->carrier = 0;
                    } else if (g_coll_hit_moby != 0) {
                        link = (Moby *)get_moby_ride(g_coll_hit_moby);
                        if (link != 0) {
                            RotateWithMoby(m, vars->carrier, &m->pos, &m->rot.x, &m->pos, &m->rot.x);
                        }
                    }
                    if (link == 0) {
                        int voice;

                        /* It falls again, and is armed again two seconds later. */
                        m->state = MINE_THROWN;
                        STOP_MINE_VOICE
                        vars->velocity.f[2] = 0.0f;
                        vars->voice = -1;
                        vars->arm_timer = scale_ticks(120);
                        vars->carrier = 0;
                    }
                } else if (!(m->state & MINE_CHASES)) {
                    /* Nothing carries it: is the ground still there? */
                    if (m->pos.z - ground < g_frame_time_sq * 40.0f) {
                        m->pos.z = ground;
                        vars->arm_timer = 0;
                        if (HIT_MOBY != 0 && get_moby_ride(HIT_MOBY) != 0) {
                            vars->carrier = HIT_MOBY;
                        }
                    } else {
                        int voice;

                        m->state = MINE_THROWN;
                        STOP_MINE_VOICE
                        vars->velocity.f[2] = 0.0f;
                        vars->voice = -1;
                        vars->arm_timer = scale_ticks(120);
                    }
                }
                /* The target is gone: it stops. */
                if ((IS_GONE(vars->target) || !(vars->target->flags & MOBY_IS_TARGET)) && (m->state & MINE_CHASES)) {
                    int voice;

                    m->state = MINE_THROWN;
                    STOP_MINE_VOICE
                    vars->velocity.f[2] = 0.0f;
                    vars->target = 0;
                    vars->voice = -1;
                    vars->arm_timer = scale_ticks(120);
                    if (m->next_seq != MINE_ANIM_RESTS) {
                        MobyBlendAnimation(m, MINE_ANIM_RESTS, 0, 10);
                    }
                }
                if (vars->target != 0 && (m->state & MINE_CHASES)) {
                    V step;
                    V old_pos;
                    HitInfo chase_hit;
                    Vec4 probe;
                    Vec4 push_out;
                    {
                        float speed;
                        float fastest;
                        int hop;

                        *(Vec4 *)old_pos = *(Vec4 *)&m->pos;
                        /* The chase: up to 4 a second, with a hop at the start. */
                        if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == MINE_ANIM_WAKES &&
                            m->next_seq != MINE_ANIM_CHASES) {
                            MobyBlendAnimation(m, MINE_ANIM_CHASES, 0, 10);
                        }
                        if (voice_is_playing(m, vars->voice) == 0) {
                            vars->voice = Moby_PlaySound(1, 4, (int)m);
                        }
                        speed = vars->chase_speed + g_frame_time_sq * 15.0f;
                        fastest = g_frame_time * 4.0f;
                        vars->chase_speed = speed;
                        if (fastest < speed) {
                            vars->chase_speed = fastest;
                        }
                        hop = vars->hop;
                        if (hop == 1) {
                            m->pos.z += frame_scale * 0.05f;
                            if (fast_dec_timer(&vars->hop_timer) != 0) {
                                vars->hop_timer = scale_ticks(7);
                                vars->hop = 2;
                            }
                        } else if (hop == 2) {
                            m->pos.z -= frame_scale * 0.05f;
                            if (fast_dec_timer(&vars->hop_timer) != 0) {
                                vars->hop = 0;
                            }
                        }
                        FastVecSub(step, &vars->target->pos, &m->pos);
                        vec_scale_to_length(step, step, vars->chase_speed);
                        FastVecAdd(&m->pos, &m->pos, step);
                        /* It goes off on any moby but a few: other mines, and 867 and 869, which no level has. */
                        make_hit_descriptor_v(&chase_hit, m, HIT_FROM_MOBY, step, 1.0f);
                        qcopy(&probe, &m->pos);
                        probe.f[2] += 0.35f;
                        if (coll_sphere_mobys_v(&probe, COLL_BOTH_SIDES, m, &chase_hit, 0.35f) != 0 &&
                            g_coll_hit_moby != 0 && g_coll_hit_moby->oclass != 867 &&
                            g_coll_hit_moby->oclass != MOBY_CLASS_MINE_74 &&
                            g_coll_hit_moby->oclass != MOBY_CLASS_MINE_1112 && g_coll_hit_moby->oclass != 869 &&
                            g_coll_hit_moby->oclass != MOBY_CLASS_MINE_GROUP) {
                            m->command = MINE_GOES_OFF;
                        }
                        qcopy(&probe, &m->pos);
                        probe.f[2] += 0.25f;
                        /* Out of walls. */
                        if (coll_sphere(0.25f, &probe, 0, m) != 0) {
                            FastVecSub(&push_out, level_coll_resolved_pos, &probe);
                            FastVecAdd(&m->pos, &m->pos, &push_out);
                        }
                        if (fast_dec_timer(&vars->chase_frames) != 0) {
                            m->command = MINE_GOES_OFF;
                        }
                    }
                }
                wobble_moby(m, &vars->sway_phase_a, &vars->sway_phase_b, DEG(30), g_frame_time * DEG(30),
                            g_frame_time * DEG(17));
                if (m->state & MINE_RESTS) {
                    V moved;
                    {
                        FastVecSub(moved, &m->pos, &old);
                        vars->velocity = *(Vec4 *)moved;
                    }
                }
            }
            /* It starts to look for targets. */
            if (!(m->state & MINE_ARMED) && FastDecTimer(&vars->arm_timer) != 0) {
                m->state |= MINE_ARMED;
                vars->target = 0;
            }
            {
                /* A hit sets it off, from anything but another mine. */
                HitMessage *message = (HitMessage *)MobyGetHitMessage(m, HIT_FROM_HERO, 0);

                if (message != 0 && (Moby *)message->source != 0 && ((Moby *)message->source)->oclass != m->oclass) {
                    m->command = MINE_GOES_OFF;
                }
            }
            m->hit_slot = MOBY_NO_HIT;
            if (m->state & MINE_ARMED) {
                /* Armed: in the air it goes off, and near the hero when it chases. */
                if (!(m->state & MINE_RESTS) ||
                    (vec_distance_xy(&g_hero.moby->pos, &m->pos) < 0.75f &&
                     absolute_float(m->pos.z - g_hero.motion.pos.f[2]) < 0.25f && (m->state & MINE_CHASES))) {
                    m->command = MINE_GOES_OFF;
                } else if (fast_vec_dist(&g_hero.moby->pos, &m->pos) < 0.75f) {
                    V away;
                    V goal;
                    V place;
                    {
                        /* The hero pushes it away, so that it stays 0.75 from them. */
                        FastVecSub(place, &m->pos, &g_hero.moby->pos);
                        *(Vec4 *)away = *(Vec4 *)place;
                        vec_scale_to_length(away, away, 0.75f);
                        FastVecAdd(place, &g_hero.moby->pos, away);
                        *(Vec4 *)goal = *(Vec4 *)place;
                        move_moby_xy_with_collision_constraints_v(m, &m->pos, goal, 0.4f, 0.25f, 0.25f, DEG(30), 0);
                    }
                } else {
                    /* Look for the nearest target. Any active moby within 1.5, also a crate, sets it off. */
                    Moby *best = 0;
                    float range = (IntToFloat(gold_weapon_purchased[ITEM_MINE_GLOVE]) + 1.0f) * 4.0f;
                    int i;
                    Moby *other;

                    if (vars->taunter != 0) {
                        range *= 3.0f;
                    }
                    i = 0;
                    other = active_mobies[i];
                    while (other != 0) {
                        float reach;
                        MobyTargetInfo *info;

                        if (30.0f < fast_vec_dist(&m->pos, &other->pos)) {
                            goto next;
                        }
                        if (fast_vec_dist(&m->pos, &other->pos) < 1.5f) {
                            m->command = MINE_GOES_OFF;
                            break;
                        }
                        if (is_crate_moby((int)other) != 0) {
                            goto next;
                        }
                        /* In range, counted from its edge, and less than 2 higher or lower. */
                        reach = range;
                        info = get_moby_target_info_lvl(other);
                        if (info != 0) {
                            reach = range + IntToFloat(info->radius) * 0.125f;
                        }
                        if (!(vec_distance_xy(&m->pos, &other->pos) < reach)) {
                            goto next;
                        }
                        if (!(absolute_float(other->pos.z - m->pos.z) < 2.0f)) {
                            goto next;
                        }
                        if (IS_THERE(vars->target)) {
                            goto next;
                        }
                        if (best != 0) {
                            float d1 = vec_distance_xy(&m->pos, &other->pos);

                            if (!(d1 < vec_distance_xy(&m->pos, &best->pos))) {
                                goto next;
                            }
                        }
                        /* After this one, for ten seconds at most. */
                        m->state |= MINE_CHASES;
                        best = other;
                        MobyBlendAnimation(m, MINE_ANIM_WAKES, 0, scale_ticks(3));
                        Moby_PlaySound(0, 0, (int)m);
                        vars->chase_speed = 0.0f;
                        vars->chase_frames = scale_ticks(600);
                        vars->hop = 1;
                        vars->hop_timer = scale_ticks(7);
                    next:
                        i++;
                        other = active_mobies[i];
                    }
                    if (best != 0) {
                        vars->target = best;
                    }
                }
            }
            vars->taunter = 0;
            /* There are too many of them. */
            if (vars->spawn_frame < 0 || mine_force_burst != 0) {
                spawn_small_explosion(m, &m->pos, -1, 0.33f, 13.0f);
                moby_index_list_remove(m, thrown_mine_list);
                DeleteMoby(m);
            }
            {
                float height = vars->bob_height;

                /* It bobs less and less. */
                if (0.05f < height) {
                    float lower = frame_scale * -0.012000024f * height + height;

                    vars->bob_height = lower;
                    if (lower < 0.05f) {
                        vars->bob_height = 0.05f;
                    }
                }
            }
            bob = IntToFloat(level_frame_count - vars->bob_start);
            bob = bob / scale_frames(mine_bounce_ramp_duration);
            if (1.0f < bob) {
                bob = 1.0f;
            } else if (bob < 0.0f) {
                bob = 0.0f;
            }
            vars->bob_phase = FastAddRots(vars->bob_phase, g_frame_time * DEG(360));
            m->pos.z = m->pos.z + vars->bob_height * FastSin(vars->bob_phase) * bob + 0.4f;
            if (m->command != 0) {
                /* The blast (kind 4): 3 damage within 2, within 3 for the gold one. Under water there is
                   none; only what the mine touches is hurt. */
                distance = vec_distance_xy(&m->pos, level_camera_pos);
                if (vars->under_water == 0) {
                    V blast_pos;
                    {
                        float s = IntToFloat(gold_weapon_purchased[ITEM_MINE_GLOVE]) * 0.5f + 1.0f;
                        int hit_count = coll_sphere_mobys_v(&m->pos, COLL_BOTH_SIDES, m, 0, s + s);

                        *(Vec4 *)blast_pos = *(Vec4 *)&m->pos;
                        SendRadialMessageToMobys(m, blast_pos, coll_sphere_moby_hits, hit_count, 0, HIT_FROM_BLAST, 4,
                                                 1, 3.0f, 0.25f, 1.5f);
                    }
                }
                ground_z = probe_ground_height_under_water(&m->pos);
                if (vars->under_water != 0) {
                    V above;
                    V velocity;
                    V place;
                    {
                        float water_z;
                        int i;
                        int j;
                        int l;
                        int blue;
                        int green;
                        int red;

                        *(Vec4 *)above = *(Vec4 *)&m->pos;
                        /* Under water: 150 bubbles, 150 drops above the water, and 20 clouds of spray. */
                        above[2] += 3.5f;
                        water_z = probe_ground_height(above, 0, 0.5f);
                        for (i = 0; i < 150; i++) {
                            ((Vec4 *)place)->q = 0;
                            place[0] = random_float_between(-1.0f, 1.0f);
                            place[1] = random_float_between(-1.0f, 1.0f);
                            place[2] = random_float_between(-0.5f, -2.0f);
                            *(Vec4 *)velocity = *(Vec4 *)place;
                            vec_scale_to_length(velocity, velocity,
                                                random_float_between(g_frame_time * 4.0f, g_frame_time * 8.0f));
                            spawn_bubble_particle(&m->pos, velocity, random_float_between(0.05f, 0.1f) * PART_SIZE_ONE,
                                                  water_z);
                        }
                        red = 96;
                        green = 96;
                        blue = 127;
                        for (j = 0; j < 150; j++) {
                            float radius;
                            float angle;

                            ((Vec4 *)place)->q = 0;
                            place[0] = random_float_between(g_frame_time * -0.75f, g_frame_time * 0.75f);
                            place[1] = random_float_between(g_frame_time * -0.75f, g_frame_time * 0.75f);
                            place[2] = random_float_between(g_frame_time * 4.0f, g_frame_time * 16.0f);
                            *(Vec4 *)velocity = *(Vec4 *)place;
                            radius = random_float_between(0.0f, 0.35f);
                            angle = random_angle_radians();
                            place[0] = FastCos(angle) * radius;
                            place[1] = FastSin(angle) * radius;
                            place[2] = 0.0f;
                            FastVecAdd(place, place, &m->pos);
                            place[2] = water_z + 0.5f;
                            velocity[2] -= radius * g_frame_time * 8.0f;
                            spawn_ember_particle(place, velocity, 0, random_float_between(0.35f, 1.25f), water_z,
                                                 g_frame_time_sq * 20.0f,
                                                 (22 << 24) | (blue << 16) | (green << 8) | red,
                                                 (blue << 16) | (green << 8) | red, 1);
                        }
                        for (l = 0; l < 20; l++) {
                            /* KEPT: here `velocity` holds the place and `place` the velocity; with vectors of their
                               own the code is longer. */
                            int color = blend_color(0x7F000000, (127 << 24) | (blue << 16) | (green << 8) | red,
                                                    random_float_between(0.25f, 1.0f));
                            int color_end = blend_color(0, ((blue / 2) << 16) | ((green / 2) << 8) | (red / 2),
                                                        random_float_between(0.5f, 1.0f));
                            float size;
                            int life;

                            place[0] = random_float_between(-3.0f, 3.0f);
                            place[1] = random_float_between(-3.0f, 3.0f);
                            place[2] = random_float_between(g_frame_time * 4.0f, g_frame_time * 14.0f);
                            vec_scale_to_length(place, place, random_float_between(1.5f, 3.0f) * g_frame_time);
                            place[2] = random_float_between(3.0f, 6.0f) * g_frame_time;
                            *(Vec4 *)velocity = *(Vec4 *)&m->pos;
                            velocity[2] = water_z;
                            color = swap_packed_color_channels(color, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                            color_end = swap_packed_color_channels(color_end, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                            size = random_float_between(31500.002f, 52500.0f);
                            life = random_int_between(scale_ticks(90), scale_ticks(150));
                            spawn_falling_spark_particle(velocity, place, color, color_end, size, life, 1,
                                                         part_type_textures[11][0], -1);
                        }
                    }
                } else if (ground_z + 2.0f < m->pos.z) {
                    V zero;
                    {
                        /* More than 2 above the ground: the common ball of fire. */
                        clear_vector(zero);
                        spawn_explosion(m, zero, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1, -1,
                                        gold_weapon_purchased[ITEM_MINE_GLOVE]);
                    }
                } else {
                    float scale = IntToFloat(gold_weapon_purchased[ITEM_MINE_GLOVE]) * 0.5f + 1.0f;
                    int count = truncate_float_to_s32(distance * 15.0f);
                    int i;

                    for (i = 0; i < count; i++) {
                        int kind = random_integer_below(4);
                        /* On the ground: dirt that flies up. More pieces, the further away the camera is. */
                        float fastest_up[4] = {g_frame_time * 14.0f, g_frame_time * 22.0f, g_frame_time * 12.0f, 0.0f};
                        V velocity;
                        V place;
                        {
                            float radius;
                            float angle;

                            ((Vec4 *)place)->q = 0;
                            place[0] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f) * scale;
                            place[1] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f) * scale;
                            place[2] = random_float_between(g_frame_time * 4.0f, fastest_up[kind]) * scale;
                            *(Vec4 *)velocity = *(Vec4 *)place;
                            radius = random_float_between(0.0f, kind == 1 ? 0.5f : 0.25f) * scale;
                            angle = random_angle_radians();
                            place[0] = FastCos(angle) * radius;
                            place[1] = FastSin(angle) * radius;
                            place[2] = 0.0f;
                            FastVecAdd(place, place, &m->pos);
                            place[2] -= radius * FastCos(0.785398f);
                            velocity[2] -= radius * g_frame_time * 8.0f;
                            switch (kind) {
                                /* Smoke that stays. */
                                case 0: {
                                    int color =
                                        swap_packed_color_channels(0x1F101820, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    float size = random_float_between(200000.0f, 300000.0f) * scale;
                                    int life = random_int_between(scale_ticks(180), scale_ticks(240));

                                    spawn_debris_particle(place, velocity, color, 0x101010, size, life, 0);
                                    break;
                                }
                                /* A wider ring of low smoke. */
                                case 1: {
                                    int color =
                                        swap_packed_color_channels(0x3F081020, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    int color_end =
                                        swap_packed_color_channels(0x0F081020, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    float size = random_float_between(50000.0f, 100000.0f) * scale;

                                    spawn_debris_particle(place, velocity, color, color_end, size, scale_ticks(180), 1);
                                    break;
                                }
                                /* Short bright pieces. */
                                case 2: {
                                    int color = swap_packed_color_channels(random_integer_below(100) < 40 ? 0x5FF8F8F8
                                                                                                          : 0x2F486078,
                                                                           gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    int color_end;
                                    float size;
                                    int life;

                                    color_end =
                                        swap_packed_color_channels(0x0F000020, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    size = scale * 150000.0f;
                                    life = random_int_between(scale_ticks(30), scale_ticks(45));
                                    spawn_debris_particle(place, velocity, color, color_end, size, life, 2);
                                    break;
                                }
                                /* A slow cloud. */
                                case 3: {
                                    int color = blend_color(0x7F000000, 0x7F182030, random_float_between(0.25f, 1.0f));
                                    int color_end = blend_color(0, 0x5F5F5F, random_float_between(0.5f, 1.0f));
                                    float size;
                                    int life;

                                    color = swap_packed_color_channels(color, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    color_end =
                                        swap_packed_color_channels(color_end, gold_weapon_purchased[ITEM_MINE_GLOVE]);
                                    BuildSphericalOffset(velocity, random_float_between(0.0f, 1.0f) * g_frame_time,
                                                         angle, random_angle_radians());
                                    size = random_float_between(200000.0f, 300000.0f) * scale;
                                    life = random_int_between(scale_ticks(240), scale_ticks(300));
                                    spawn_debris_particle(place, velocity, color, color_end, size, life, 3);
                                    break;
                                }
                            }
                        }
                    }
                }
                m->command = 0;
                /* Its sound, the shake of the camera and the flash. */
                if (gold_weapon_purchased[ITEM_MINE_GLOVE] != 0) {
                    Moby_PlaySound(3, 0, (int)m);
                } else {
                    Moby_PlaySound(2, 0, (int)m);
                }
                gCameraLvl.shake[0].amplitude = BLAST_SHAKE(distance, 0.050000012f);
                gCameraLvl.shake[0].frames = scale_ticks(25);
                fast_vec_dist(&m->pos, g_hero.motion.pos.f);
                if (gold_weapon_purchased[ITEM_MINE_GLOVE] != 0) {
                    spawn_flash_light(&gold_flash, &m->pos, 0, 0);
                } else {
                    spawn_flash_light(&flash, &m->pos, 0, 0);
                }
                moby_index_list_remove(m, thrown_mine_list);
                DeleteMoby(m);
            } else {
                add_ground_shadow(m, 0.25f);
            }
        }
    }
}

/* ---- Ball of light ---- */

/* GlowParticle: the ball of light of an explosion */
typedef struct GlowParticleVars {
    Vec4A velocity; /* 0x00 nothing here uses it */
    void *owner; /* 0x10 */
    s32 life; /* 0x14 frames that it lasts */
    f32 full_scale; /* 0x18 */
    s16 timer; /* 0x1C frames left */
    s16 alpha; /* 0x1E */
} GlowParticleVars;

/* Makes a ball of light at `pos` that grows and then fades out. */
char *spawn_glow_particle(void *owner, void *pos, void *vel, float scale, int life, unsigned char red,
                          unsigned char green, unsigned char blue, unsigned char alpha) {
    Moby *m = CreateMoby(MOBY_CLASS_GLOW_PARTICLE);
    if (m != 0) {
        GlowParticleVars *vars = (GlowParticleVars *)m->pvars;
        Vec4 rot;
        Vec4 random;
        int timer;
        random.q = 0;
        random.f[0] = random_float_between(-DEG(180), DEG(180));
        random.f[1] = random_float_between(-DEG(180), DEG(180));
        random.f[2] = random_float_between(-DEG(180), DEG(180));
        rot = random;
        m->state = 0;
        m->alpha = alpha;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        set_moby_color(m, red, green, blue);
        vars->full_scale = m->scale * scale;
        m->scale = 0.0f;
        vars->owner = owner;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, vel);
        qcopy(&m->rot, &rot);
        vars->life = life;
        /* It starts as if it were four ticks old. */
        timer = *(unsigned short *)&vars->life - scale_ticks(4);
        vars->timer = timer;
        m->scale = IntToFloat(vars->life - (short)timer) * vars->full_scale / IntToFloat(vars->life);
        vars->alpha = alpha;
        moby_build_matrix(m);
    }
    return (char *)m;
}

/* GlowParticle: one frame. It turns half a turn a second and grows; in the second half of its life it fades out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002aa670.c, FUN_L00_002acad8. */
void glow_particle_update(Moby *m) {
    GlowParticleVars *vars = (GlowParticleVars *)m->pvars;
    float age, life;
    int half;
    age = IntToFloat(vars->life - vars->timer);
    life = IntToFloat(vars->life);
    m->scale = age * vars->full_scale / life;
    m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(180));
    m->rot.y = FastAddRots(m->rot.y, g_frame_time * DEG(180));
    m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(180));
    if (FastDecTimer(&vars->timer)) {
        DeleteMoby(m);
        return;
    }
    half = vars->life / 2;
    if (vars->timer < half) {
        m->alpha = vars->timer * vars->alpha / half;
    }
}

/* ---- Bomb ---- */

extern int level_game_mode MACRO_ADDR;

/* Draws the mark on the ground where the bomb in the hand would come down: two pictures that turn in opposite ways, one
   turn in three seconds. */
void draw_bomb_landing_marker(Moby *moby) {
#define LANDING_VARS BombVars
#include "overlays/shared/landing_marker.inc"
#undef LANDING_VARS
}

/* Makes the bomb that the glove holds.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002aa670.c, FUN_L00_002ace70. */
char *spawn_bomb(int owner, void *pos) {
    Moby *m = CreateMoby(MOBY_CLASS_BOMB_121);
    if (m) {
        Vec4 rot, random;
        BombVars *vars = (BombVars *)m->pvars;
        Hero *hero;
        float spin;
        random.q = 0;
        random.f[0] = random_float_between(-DEG(180), DEG(180));
        random.f[1] = random_float_between(-DEG(180), DEG(180));
        random.f[2] = random_float_between(-DEG(180), DEG(180));
        rot.q = random.q;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = BOMB_IN_HAND;
        vars->owner = (Moby *)owner;
        vars->released = 0;
        vars->glow_timer = 0;
        vars->target = 0;
        hero = &g_hero;
        vars->yaw = fast_atan2(hero->facing_x, hero->facing_y);
        vars->target_frames = 0;
        qcopy(&m->pos, pos);
        clear_vector(&vars->velocity);
        qcopy(&m->rot, &rot);
        spin = random_float_between(g_frame_time * DEG(60), g_frame_time * DEG(180));
        {
            float second = g_frame_time;
            vars->spin_a = spin;
            vars->spin_b = random_float_between(second * DEG(60), second * DEG(180));
        }
        moby_build_matrix(m);
    }
    return (char *)m;
}

extern char level_coll_hit_point[]; /* coll_hit_result.point */

#define BOMB_GRAVITY 11.0f

/* The glove lets go of the bomb at `pos` with `velocity`. If the ground of the hero moves, that speed is added. If the
   throw was going to hit something that moves, it is aimed at where that will be, mixed with 1/3 of the old throw; but
   never behind the hero. If a wall is in the way, the bomb starts at the wall and goes off. The gold one flies further
   when the player aims. */
void launch_bomb(float *pos, Moby *m, float *velocity) {
    BombVars *vars = (BombVars *)m->pvars;
    float away[4] __attribute__((aligned(16)));
    float goal[4] __attribute__((aligned(16)));
    float lead[4] __attribute__((aligned(16)));
    float work[4] __attribute__((aligned(16)));
    float in_front[4] __attribute__((aligned(16)));
    Hero *hero;
    Hero *hero2;
    Hero *hero3;
    Vec4A *bomb_pos;
    unsigned char *gold;
    unsigned char *gold2;
    float *out;
    float away_speed, speed, frames, angle, range, total;

    vars->glow_timer = scale_ticks(30);
    m->state = BOMB_FLIES;
    qcopy(&vars->velocity, velocity);
    hero = &g_hero;
    if (hero->state.control_mode == HERO_MODE_GRIND) {
        FastVecAdd(&vars->velocity, &vars->velocity, &hero->motion.displacement);
    } else if (hero->ground_moby != 0 && get_moby_ride(hero->ground_moby) != 0) {
        FastVecAdd(&vars->velocity, &vars->velocity, &hero->motion.displacement);
    } else if (vars->target != 0) {
        /* Two big ones (1390, which no level has, and the robot of Drek): only their speed is added. */
        short oclass = vars->target->oclass;
        if (oclass == 1390 || oclass == MOBY_CLASS_DREK_FINAL_BOSS_ROBOT) {
            FastVecAdd(&vars->velocity, &vars->velocity, &vars->target_velocity);
        } else if (vars->target_frames != 0) {
            /* `away` points from the target to the hero, so away_speed is how fast the target comes closer. How long
               will it fly? Where will the target be then? Two ways to work that out. */
            speed = vector_length_xy(velocity);
            FastVecSub(away, &g_hero.motion.pos, &vars->target->pos);
            vec_scale_to_length(away, away, 1.0f);
            away_speed = FastVecDot(away, &vars->target_velocity);
            total = away_speed + speed;
            frames = vec_distance_xy(pos, &vars->target->pos) / total;
            if (away_speed > 0.0f) {
                FastVecScale(goal, away, frames * away_speed);
                FastVecAdd(work, goal, &vars->target->pos);
                *(Vec4 *)goal = *(Vec4 *)work;
            } else {
                FastVecScale(goal, &vars->target_velocity, frames);
                FastVecAdd(work, goal, &vars->target->pos);
                *(Vec4 *)goal = *(Vec4 *)work;
            }
            hero2 = &g_hero;
            {
                float yaw = fast_atan2(hero2->facing_x, hero2->facing_y);
                float goal_yaw = fast_atan2(goal[0] - hero2->motion.pos.f[0], goal[1] - hero2->motion.pos.f[1]);
                angle = FastDiffRots(yaw, goal_yaw);
            }
            /* That place is behind the hero: take one in front of them, half as far. */
            if (angle > DEG(90)) {
                work[0] = FastCos(fast_atan2(hero2->facing_x, hero2->facing_y)) *
                          vec_distance_xy(&hero2->motion.pos, goal) * 0.5f;
                angle = FastSin(fast_atan2(hero2->facing_x, hero2->facing_y));
                work[1] = angle * vec_distance_xy(&hero2->motion.pos, goal) * 0.5f;
                work[2] = 0.0f;
                FastVecAdd(in_front, work, &hero2->motion.pos);
                *(Vec4 *)goal = *(Vec4 *)in_front;
            }
            /* A throw to that place, and 0.65 of it with 0.35 of the old one. */
            total = g_frame_time_sq * BOMB_GRAVITY;
            out = lead;
            if (pad_held & (PAD_L2 | PAD_L1)) {
                gold = gold_weapon_purchased;
                range = IntToFloat(gold[ITEM_BOMB_GLOVE]) * 2.5f + 8.5f;
            } else {
                range = 8.5f;
            }
            aim_throw_arc(pos, goal, out, total, 0.00001f, range);
            FastVecScale(lead, lead, 0.65f);
            FastVecScale(&vars->velocity, &vars->velocity, 0.35f);
            FastVecAdd(work, &vars->velocity, lead);
            vars->velocity = *(Vec4 *)work;
        }
    }
    bomb_pos = (Vec4A *)&m->pos;
    vars->fuse = scale_ticks(300);
    qcopy(bomb_pos, pos);
    hero3 = &g_hero;
    /* A wall between the hero and the hand. */
    *(Vec4 *)away = *(Vec4 *)&hero3->moby->pos;
    away[2] = pos[2];
    if (coll_line(away, pos, 0, (int)hero3->moby, 0) != 0) {
        m->command = BOMB_GOES_OFF;
        qcopy(bomb_pos, level_coll_hit_point);
    }
    gold2 = gold_weapon_purchased;
    if (gold2[ITEM_BOMB_GLOVE] != 0 && hero3->state.current == HERO_STATE_LOOK) {
        float z = vars->velocity.f[2];
        FastVecScale(&vars->velocity, &vars->velocity, 1.5f);
        vars->velocity.f[2] = z / 1.5f;
    }
}

extern unsigned char screen_globals_base[];
extern void draw_bomb_landing_marker(Moby *moby);

/* The throw would hit the moby that the last test found: that is the target now. If it was already, this works out how
   fast it moves. */
#define TRACK_TARGET                                                          \
    {                                                                         \
        CollisionHit *hit = &coll_hit_result;                                 \
        if (vars->target != (Moby *)hit->moby) {                              \
            vars->target_frames = 0;                                          \
            vars->target = (Moby *)hit->moby;                                 \
            vars->target_pos = *(Vec4 *)&((Moby *)hit->moby)->pos;            \
        } else {                                                              \
            vars->target_frames++;                                            \
            FastVecSub(&moved, &((Moby *)hit->moby)->pos, &vars->target_pos); \
            vars->target_velocity = moved;                                    \
            vars->target_pos = *(Vec4 *)&((Moby *)hit->moby)->pos;            \
        }                                                                     \
    }

/* Works out where the bomb comes down, ten frames of flight at a time, lets the mark there be drawn and finds
   what it would hit. Still in the hand it starts next to the hero, else where it is. Returns 1 if it found the
   place. */
int predict_throw_landing(BombVars *vars, Moby *bomb, int mode) {
    Vec4 pos, velocity, last_pos, start, probe, moved;
    int timer, found = 0, hits_moby = 0, i;
    Hero *hero = &g_hero;
    Moby *last;
    Moby *hero_moby;
    Hero *hero2;

    if (hero->state.current == HERO_STATE_STAND_STILL)
        return 0;
    if (level_game_mode != 0)
        return 0;
    qcopy(&last_pos, &bomb->pos);
    if (bomb->state == BOMB_IN_HAND) {
        /* In the hand: from where the glove will let go. */
        pos.f[0] = FastCos(FastAddRots(-0.36196801f, fast_atan2(hero->facing_x, hero->facing_y))) * 0.85903901f;
        pos.f[1] = FastSin(FastAddRots(-0.36196801f, fast_atan2(hero->facing_x, hero->facing_y))) * 0.85903901f;
        pos.f[2] = 0.0f;
        FastVecAdd(&pos, &pos, &hero->motion.pos);
        pos.f[2] += 0.49082f;
        qcopy(&velocity, &vars->velocity);
        if (hero->state.control_mode == HERO_MODE_GRIND)
            FastVecAdd(&velocity, &velocity, &hero->motion.displacement);
        if (hero->ground_moby != 0 && get_moby_ride(hero->ground_moby) && mode != PREDICT_MOVING_GROUND)
            FastVecAdd(&velocity, &velocity, &hero->motion.displacement);
        timer = scale_ticks(300);
    } else {
        /* On its way: with what is left of its fuse. */
        char *owner_vars = (char *)vars->owner->pvars;
        int released;
        qcopy(&pos, &bomb->pos);
        qcopy(&velocity, &vars->velocity);
        released = *(int *)(owner_vars + 80); /* GloveVars.held */
        timer = vars->fuse;
        if (released)
            vars->released = 1;
    }
    hero2 = &g_hero;
    hero_moby = hero2->moby;
    start = *(Vec4 *)&hero_moby->pos;
    start.f[2] = pos.f[2];
    /* A wall between the hero and the hand: the mark goes there. */
    if (coll_line(&start, &pos, COLL_BOTH_SIDES, (int)hero_moby, 0) && (CollType() || 0.0f < velocity.f[2])) {
        if (HIT_MOBY != 0 && coll_hit_result.surface <= 0) {
            if ((HIT_MOBY != hero2->moby && HIT_MOBY != vars->owner) || timer < scale_ticks(300) - scale_ticks(10)) {
                probe = (Vec4){{0.0f, 0.0f, 0.0f, 0.0f}};
                probe.f[2] = 0.5f;
                TRACK_TARGET
                hits_moby = 1;
                qcopy(&vars->landing, &HIT_MOBY->pos);
                found = 1;
                FastVecAdd(&probe, &probe, &vars->landing);
                probe_ground_height(&probe, 0, 0.5f);
            }
        } else if (coll_hit_result.surface > 0) {
            qcopy(&vars->landing, &coll_hit_result.point);
            found = 1;
        }
    }
    if (screen_globals_base[1232] != 0) { /* KEPT: gold_weapon_purchased[ITEM_BOMB_GLOVE] */
        Hero *hero3 = &g_hero;
        if (hero3->state.current == HERO_STATE_LOOK) {
            float z = velocity.f[2];
            FastVecScale(&velocity, &velocity, 1.5f);
            velocity.f[2] = z / 1.5f;
        }
    }
    start = pos;
    /* The flight: ten frames for each turn of the loop. The hero and the glove are no obstacle in the first ten
       turns. */
    while (!fast_dec_timer(&timer) && !found) {
        qcopy(&last_pos, &pos);
        for (i = 9; i >= 0; i--) {
            FastVecAdd(&pos, &pos, &velocity);
            velocity.f[2] -= g_frame_time_sq * BOMB_GRAVITY;
        }
        if (!coll_line(&last_pos, &pos, COLL_BOTH_SIDES, (int)bomb, 0))
            continue;
        if (CollType() == GROUND_WATER && 0.0f < velocity.f[2])
            continue;
        if (HIT_MOBY != 0 && coll_hit_result.surface <= 0) {
            if (!(pos.f[2] - start.f[2] < 2.0f))
                goto check_surface;
            {
                Hero *hero3 = &g_hero;
                if ((HIT_MOBY == hero3->moby || HIT_MOBY == vars->owner) && timer >= scale_ticks(300) - scale_ticks(10))
                    continue;
            }
            probe = (Vec4){{0.0f, 0.0f, 0.0f, 0.0f}};
            probe.f[2] = 0.5f;
            TRACK_TARGET
            hits_moby = 1;
            qcopy(&vars->landing, &HIT_MOBY->pos);
            FastVecAdd(&probe, &probe, &vars->landing);
            probe_ground_height(&probe, 0, 0.5f);
            break;
        }
    check_surface:
        if (coll_hit_result.surface > 0) {
            qcopy(&vars->landing, &coll_hit_result.point);
            break;
        }
    }
    if (timer && (mode != PREDICT_MOVING_GROUND || (g_coll_hit_moby && get_moby_ride(g_coll_hit_moby)))) {
        if (mode != PREDICT_HIDE_ON_MOVING_GROUND || !g_coll_hit_moby || !get_moby_ride(g_coll_hit_moby))
            AddDrawCallback((void *)draw_bomb_landing_marker, bomb);
        if (!hits_moby && vars->target) {
            /* The old target stays if it is still there and was aimed at for no more than half a second. */
            last = vars->target;
            if (last->state == MOBY_FREE) {
                vars->target_frames = 0;
            } else if (last->state == MOBY_DELETED) {
                vars->target_frames = 0;
            } else if (!(last->flags & MOBY_IS_TARGET)) {
                vars->target_frames = 0;
            } else {
                if (vars->target_frames <= scale_ticks(30))
                    goto keep_target;
                vars->target_frames = 0;
            }
            vars->target = 0;
        }
    keep_target:
        /* A bit towards the camera, so that the ground does not hide the mark. */
        vars->landing_normal = *(Vec4 *)&coll_hit_result.normal;
        FastVecSub(&last_pos, &vars->landing, level_camera_pos);
        FastVecScale(&last_pos, &last_pos, 0.95f);
        FastVecAdd(&vars->landing, &last_pos, level_camera_pos);
        return 1;
    }
    return 0;
}

/* KEPT: the colours of a fire as a struct: the code copies all of them to the stack each time. */
typedef struct BlastColors {
    int color[6];
} BlastColors;
extern FlashLight bomb_flash;
extern BlastColors bomb_blast_colors;
extern BlastColors bomb_blast_fade_colors;
extern int bomb_hit_skip_update_fn MACRO_ADDR; /* a bomb flies through the mobys with this update */
extern int free_moby_slot_count MACRO_ADDR;
extern float bomb_trail_spark_gravity SDATA(bomb_trail_spark_gravity);
extern float bomb_trail_spark_speed_scale SDATA(bomb_trail_spark_speed_scale);
extern float bomb_trail_spark_jitter SDATA(bomb_trail_spark_jitter);
extern int bomb_trail_spark_in_ticks SDATA(bomb_trail_spark_in_ticks);
extern int bomb_trail_spark_mid_ticks SDATA(bomb_trail_spark_mid_ticks);
extern int bomb_trail_spark_out_ticks SDATA(bomb_trail_spark_out_ticks);
extern float bomb_trail_spark_time_jitter SDATA(bomb_trail_spark_time_jitter);
extern float bomb_trail_spark_start_size_min SDATA(bomb_trail_spark_start_size_min);
extern float bomb_trail_spark_start_size_max SDATA(bomb_trail_spark_start_size_max);
extern float bomb_trail_spark_end_size_min SDATA(bomb_trail_spark_end_size_min);
extern float bomb_trail_spark_end_size_max SDATA(bomb_trail_spark_end_size_max);
extern int bomb_trail_spark_start_color_a SDATA(bomb_trail_spark_start_color_a);
extern int bomb_trail_spark_start_color_b SDATA(bomb_trail_spark_start_color_b);
extern int bomb_trail_spark_end_color_a SDATA(bomb_trail_spark_end_color_a);
extern int bomb_trail_spark_end_color_b SDATA(bomb_trail_spark_end_color_b);
extern int bomb_trail_spark_count SDATA(bomb_trail_spark_count);
extern int bomb_trail_spark_texture SDATA(bomb_trail_spark_texture);

/* Bomb: one frame. In the hand it hangs on the glove, glows slowly and shows where it would come down. Thrown, it spins
   and turns red, and leaves sparks behind. It goes off on what it hits, or after five seconds; in water it sinks first.
   The blast throws burning pieces, fire and light, or splashes if it is under water, and hurts what is round it for
   another 15 ticks in a ball that grows to 2.5 (5.5 for the gold one). */
void bomb_update(Moby *m) {
    FlashLight flash = bomb_flash;
    Vec4 delta;
    Vec4 last_pos;
    Vec4 blast_velocity;
    Vec4 away;
    Vec4 part;
    BombVars *vars;

    /* The way of the blast: up, or later off the wall that it hits. */
    away.q = 0;
    away.f[2] = g_frame_time * 2.0f;
    blast_velocity.q = away.q;
    away.q = 0;
    away.f[2] = 1.0f;
    vars = (BombVars *)m->pvars;
    /* In the hand it goes with the glove, and hides with the hero. */
    if ((g_hero.items[0].moby == 0 || g_hero.items[0].moby->oclass != MOBY_CLASS_BOMB_GLOVE) &&
        m->state == BOMB_IN_HAND) {
        DeleteMoby(m);
        return;
    }
    if (g_hero.vehicle_mode != 0 && m->state == BOMB_IN_HAND) {
        DeleteMoby(m);
        return;
    }
    if ((g_hero.hide_hero != 0 || g_hero.hide_item != 0) && m->state == BOMB_IN_HAND) {
        m->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
    } else {
        m->flags &= ~(MOBY_NO_ANIM | MOBY_HIDDEN);
    }
    if (vars->owner->oclass == MOBY_CLASS_BOMB_GLOVE && vars->released == 0 && FastVecLength(&vars->velocity) > 0.0f) {
        /* On ground that moves, first try a landing on it; else show the mark on ground that stands still. */
        if (g_hero.ground_moby == 0 || get_moby_ride(g_hero.ground_moby) == 0) {
            predict_throw_landing(vars, m, PREDICT_ANY);
        } else if (predict_throw_landing(vars, m, PREDICT_MOVING_GROUND) == 0) {
            predict_throw_landing(vars, m, PREDICT_HIDE_ON_MOVING_GROUND);
        }
    }
    if (m->state == BOMB_FLIES) {
        Vec4 pale;
        float left;
        int red;
        int green;
        int blue;

        /* In half a second it turns from grey to red. */
        pale.q = 0;
        pale.f[0] = 128.0f;
        pale.f[1] = 128.0f;
        pale.f[2] = 128.0f;
        pale.f[3] = 255.0f;
        FastDecTimer(&vars->glow_timer);
        left = IntToFloat(vars->glow_timer) / IntToFloat(scale_ticks(30));
        red = truncate_float_to_s32((pale.f[0] - 255.0f) * left + 255.0f);
        green = truncate_float_to_s32((pale.f[1] - 64.0f) * left + 64.0f);
        blue = truncate_float_to_s32((pale.f[2] - 64.0f) * left + 64.0f);
        m->glow_color = (blue << 16) | (0xFF << 24) | (green << 8) | red;
        if (vars->water_frames == 0) {
            if ((level_frame_count & 7) == 0) {
                int i;

                /* Every eighth frame, sparks behind it. */
                for (i = 0; i < bomb_trail_spark_count; i++) {
                    Vec4 velocity;
                    Vec4 velocity2;
                    Vec4 jitter;
                    int color;
                    int color_end;
                    int frames_a;
                    int frames_b;
                    int frames_c;

                    FastVecScale(&velocity, &vars->velocity, bomb_trail_spark_speed_scale);
                    random_vector(jitter.f, 0.0f, bomb_trail_spark_jitter * g_frame_time);
                    FastVecAdd(&velocity, &jitter, &velocity);
                    clear_vector(velocity2.f);
                    velocity.f[3] =
                        random_float_between(bomb_trail_spark_start_size_min, bomb_trail_spark_start_size_max);
                    velocity2.f[3] = random_float_between(bomb_trail_spark_end_size_min, bomb_trail_spark_end_size_max);
                    color = FastTweenColor(bomb_trail_spark_start_color_a, bomb_trail_spark_start_color_b,
                                           random_float_between(0.0f, 1.0f));
                    color_end = FastTweenColor(bomb_trail_spark_end_color_a, bomb_trail_spark_end_color_b,
                                               random_float_between(0.0f, 1.0f));
                    frames_a = truncate_float_to_s32(
                        scale_frames((float)bomb_trail_spark_in_ticks * random_float_between(0.0f, 1.0f) + 1.0f));
                    frames_b = truncate_float_to_s32(scale_frames(
                        (float)bomb_trail_spark_mid_ticks *
                        (random_float_between(-bomb_trail_spark_time_jitter, bomb_trail_spark_time_jitter) + 1.0f)));
                    frames_c = truncate_float_to_s32(scale_frames(
                        (float)bomb_trail_spark_out_ticks *
                        (random_float_between(-bomb_trail_spark_time_jitter, bomb_trail_spark_time_jitter) + 1.0f)));
                    velocity2.f[2] -= bomb_trail_spark_gravity * g_frame_time_sq * (float)frames_b;
                    PartType02Spawn(&m->pos, &velocity, &velocity2, color, color_end, frames_a, frames_b, frames_c,
                                    bomb_trail_spark_texture);
                }
            }
        }
        {
            HitInfo hit;

            m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(120));
            m->rot.y = FastAddRots(m->rot.y, g_frame_time * DEG(450));
            qcopy_nc(&last_pos, &m->pos);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            /* Its fall; ten times slower under water, with a bubble now and then. */
            if (vars->water_frames == 0) {
                vars->velocity.f[2] -= g_frame_time_sq * BOMB_GRAVITY;
            } else {
                vars->velocity.f[2] -= g_frame_time_sq * BOMB_GRAVITY / 10.0f;
                if (random_integer_below(scale_ticks(6) - 1) == 0) {
                    float surface = resolve_camera_surface_height((float *)&m->pos, &hit);

                    FastVecScale(&hit, &vars->velocity, 0.25f);
                    spawn_bubble_particle(&m->pos, &hit, random_float_between(0.05f, 0.1f) * PART_SIZE_ONE, surface);
                }
            }
            hit.source = m;
            hit.flags = HIT_FROM_HERO;
            if (vars->fuse < scale_ticks(300) - scale_ticks(10)) {
                /* By now it can also hurt the hero. */
                hit.flags |= HIT_HURTS_HERO;
            }
            hit.has_push = 1;
            /* A direct hit does 2 damage. */
            hit.damage = 2.0f;
            qcopy(&hit, &vars->velocity);
            vec_set_length_xy(&hit, &hit, 1.0f);
            hit.push.f[2] = 1.0f;
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.kind = HIT_KIND_BOMB;
            hit.source_class = m->oclass;
            hit.strength = 1;
            if (vars->water_frames != 0) {
                vars->water_frames++;
            }
            if (coll_line(&last_pos, &m->pos, COLL_BOTH_SIDES, (int)m, (int)&hit)) {
                if (vars->water_frames == 0 && CollType() == GROUND_WATER && vars->velocity.f[2] < 0.0f) {
                    Vec4 splash_pos;
                    Vec4 drop_velocity;
                    Moby *splash;
                    int i;

                    /* Into the water: waves, a splash and drops. */
                    pool_splash(level_pool_draw_tiles, level_pool_draw_count, 1, m->pos.x, m->pos.y, 0.5f, -0.35f);
                    vars->water_frames = 1;
                    clear_vector(vars->velocity.f);
                    vars->velocity.f[2] = g_frame_time * -1.5f;
                    splash_pos.f[0] = m->pos.x;
                    splash_pos.f[1] = m->pos.y;
                    splash_pos.f[2] = level_coll_hit_point_z[0];
                    splash = (Moby *)spawn_burst_moby(&splash_pos, 2.0f);
                    if (splash != 0) {
                        splash->alpha = 112;
                    }
                    for (i = 0; i < 16; i++) {
                        float angle = random_angle_radians();
                        float speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
                        int life;

                        drop_velocity.f[0] = FastCos(angle) * speed;
                        drop_velocity.f[1] = FastSin(angle) * speed;
                        drop_velocity.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
                        life = random_int_between(90, 120);
                        spawn_drop_particle(&splash_pos, &drop_velocity, random_integer_below(2), life);
                    }
                } else if (vars->water_frames != 0 || CollType() != GROUND_WATER) {
                    if (HIT_MOBY != 0) {
                        /* A moby, but not the hero or the glove in the first ten ticks: it goes off. */
                        if ((HIT_MOBY != g_hero.moby && HIT_MOBY != vars->owner) ||
                            vars->fuse < scale_ticks(300) - scale_ticks(10)) {
                            if ((int)HIT_MOBY->update != bomb_hit_skip_update_fn ||
                                HIT_MOBY->oclass == MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
                                CollisionHit *found = &coll_hit_result;

                                m->command = BOMB_GOES_OFF;
                                qcopy(&m->pos, &found->point);
                                reflect_vector(&blast_velocity, &vars->velocity, &found->normal);
                                vec_scale_to_length(&blast_velocity, &blast_velocity, g_frame_time * 2.0f);
                                vec_scale_to_length(&away, &found->normal, 1.0f);
                            }
                        }
                    } else if (coll_hit_result.surface > 0) {
                        CollisionHit *found = &coll_hit_result;

                        m->command = BOMB_GOES_OFF;
                        qcopy(&m->pos, &found->point);
                        reflect_vector(&blast_velocity, &vars->velocity, &found->normal);
                        vec_scale_to_length(&blast_velocity, &blast_velocity, g_frame_time * 2.0f);
                        vec_scale_to_length(&away, &found->normal, 1.0f);
                    }
                }
            } else if (FastDecTimer(&vars->fuse)) {
                m->command = BOMB_GOES_OFF;
                FastVecAdd(&blast_velocity, &blast_velocity, &vars->velocity);
            }
            if (m->command != 0) {
                /* The blast. Under water for less than 20 ticks it still counts as in the air. */
                float scale = IntToFloat(gold_weapon_purchased[ITEM_BOMB_GLOVE]) + 1.0f;
                float distance;
                Vec4 way;
                int i;

                FastVecScale(&blast_velocity, &blast_velocity, scale);
                FastVecSub(&delta, level_camera_pos, &m->pos);
                distance = FastVecLength(&delta);
                /* 2 damage at once within 0.5, 1 for the gold one; BOMB_BLAST does the rest. */
                if (vars->water_frames < scale_ticks(20)) {
                    int hit_count;

                    hit_count = coll_sphere_mobys_v(&m->pos, COLL_BOTH_SIDES, m, 0, scale * 0.5f);
                    way = *(Vec4 *)&m->pos;
                    SendRadialMessageToMobys(m, &way, coll_sphere_moby_hits, hit_count, 0, HIT_FROM_HERO, HIT_KIND_BOMB,
                                             1, 2.0f, 1.0f, 1.0f);
                    m->state = BOMB_BLAST;
                }
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1) /* there it always throws all of them */
                if (free_moby_slot_count > 50)
#endif
                {
                    int k;

                    for (k = 0; k < 10; k++) {
                        Vec4 random;
                        float along;

                        /* Pieces that fly along the wall and off it. */
                        random.q = 0;
                        random.f[0] = random_float_between(-1.0f, 1.0f);
                        random.f[1] = random_float_between(-1.0f, 1.0f);
                        way.q = random.q;
                        along = FastVecDot(&way, &away);
                        vec_scale_to_length(&part, &away, along);
                        FastVecSub(&way, &way, &part);
                        vec_scale_to_length(&part, &away, random_float_between(0.0f, 1.0f));
                        FastVecAdd(&way, &way, &part);
                        vec_scale_to_length(&way, &way, scale * random_float_between(3.5f, 6.5f) * g_frame_time);
                        FastVecAdd(&way, &way, &blast_velocity);
                        SpawnFallingSpark((char *)&m->pos, (char *)&way,
                                          random_int_between(scale_ticks(60), scale_ticks(120)), 0,
                                          gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    }
                }
                if (vars->water_frames < scale_ticks(20)) {
                    Vec4 random;
                    float slower_near;
                    int red;
                    int green;
                    int blue;
                    int count;

#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                    if (free_moby_slot_count > 20)
#endif
                    {
                        int k;

                        for (k = 0; k < 4; k++) {
                            float along;

                            random.q = 0;
                            random.f[0] = random_float_between(-1.0f, 1.0f);
                            random.f[1] = random_float_between(-1.0f, 1.0f);
                            way.q = random.q;
                            along = FastVecDot(&way, &away);
                            vec_scale_to_length(&part, &away, along);
                            FastVecSub(&way, &way, &part);
                            vec_scale_to_length(&part, &away, random_float_between(0.0f, 1.0f));
                            FastVecAdd(&way, &way, &part);
                            vec_scale_to_length(&way, &way, scale * random_float_between(6.5f, 10.0f) * g_frame_time);
                            FastVecAdd(&way, &way, &blast_velocity);
                            SpawnFallingSpark((char *)&m->pos, (char *)&way,
                                              random_int_between(scale_ticks(60), scale_ticks(90)), 1,
                                              gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                        }
                    }
                    random.q = 0;
                    random.f[0] = random_float_between(-1.0f, 1.0f);
                    random.f[1] = random_float_between(-1.0f, 1.0f);
                    random.f[2] = random_float_between(-1.0f, 1.0f);
                    way.q = random.q;
                    /* One piece that flies past the camera. */
                    delta.f[2] += distance * 0.5f;
                    vec_scale_to_length(&way, &way, distance / 5.0f * g_frame_time);
                    vec_scale_to_length(&delta, &delta, distance * 2.0f * g_frame_time);
                    FastVecAdd(&way, &way, &delta);
                    clamp_vec_length(&way, &way, g_frame_time * 10.0f);
                    SpawnFallingSpark((char *)&m->pos, (char *)&way,
                                      random_int_between(scale_ticks(60), scale_ticks(90)), 1,
                                      gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    /* Fire: less of it and slower close to the camera. */
                    if (distance < 6.0f) {
                        count = truncate_float_to_s32(distance) + 1;
                    } else {
                        count = 4;
                    }
                    slower_near = 0.0f;
                    if (distance < 7.0f) {
                        slower_near = 7.0f - distance;
                    }
                    for (i = 0; i < count; i++) {
                        float speed =
                            scale * random_float_between(8.0f, 10.0f) * g_frame_time - slower_near * g_frame_time;
                        BlastColors colors = bomb_blast_colors;
                        BlastColors end_colors = bomb_blast_fade_colors;

                        spawn_fire_particle(&m->pos, &blast_velocity,
                                            swap_packed_color_channels(colors.color[random_integer_below(6)],
                                                                       gold_weapon_purchased[ITEM_BOMB_GLOVE]),
                                            swap_packed_color_channels(end_colors.color[random_integer_below(6)],
                                                                       gold_weapon_purchased[ITEM_BOMB_GLOVE]),
                                            scale * 400000.0f, random_int_between(scale_ticks(15), scale_ticks(20)),
                                            random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, speed);
                    }
                    /* Balls of light in five shades, two of them only far away. */
                    if (distance > 9.0f) {
                        int red;
                        int green;
                        int blue;

                        spawn_blast_glow(m, &m->pos, &blast_velocity, scale * 4.0f, scale_ticks(15), 127, 127, 127, 32);
                        red = 127;
                        green = 32;
                        blue = 0;
                        swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                        spawn_blast_glow(m, &m->pos, &blast_velocity, scale * 4.0f, scale_ticks(24), red, green, blue,
                                         32);
                    }
                    red = 127;
                    green = 63;
                    blue = 0;
                    swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    spawn_blast_glow(m, &m->pos, &blast_velocity, scale * 4.0f, scale_ticks(20), red, green, blue, 48);
                    red = 96;
                    green = 16;
                    blue = 0;
                    swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    spawn_blast_glow(m, &m->pos, &blast_velocity, scale * 3.5f, scale_ticks(27), red, green, blue, 64);
                    red = 32;
                    green = 0;
                    blue = 0;
                    swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    spawn_blast_glow(m, &m->pos, &blast_velocity, scale * 3.0f, scale_ticks(29), red, green, blue, 32);
                }
                if (vars->water_frames >= scale_ticks(20)) {
                    float surface;

                    /* Deep under water: 150 bubbles. */
                    m->pos.z += 1.0f;
                    surface = resolve_camera_surface_height((float *)&m->pos, &way);
                    m->pos.z -= 1.0f;
                    {
                        int i;

                        for (i = 0; i < 150; i++) {
                            Vec4 bubble_velocity;
                            Vec4 random;

                            random.q = 0;
                            random.f[0] = random_float_between(-1.0f, 1.0f);
                            random.f[1] = random_float_between(-1.0f, 1.0f);
                            random.f[2] = random_float_between(-0.5f, 2.0f);
                            bubble_velocity.q = random.q;
                            vec_scale_to_length(&bubble_velocity, &bubble_velocity,
                                                scale * random_float_between(g_frame_time * 4.0f, g_frame_time * 8.0f));
                            spawn_bubble_particle(&m->pos, &bubble_velocity,
                                                  random_float_between(0.05f, 0.1f) * PART_SIZE_ONE, surface);
                        }
                    }
                }
                vars->velocity.f[0] = 0.0f;
                m->command = 0;
                if (vars->water_frames >= scale_ticks(20)) {
                    Sound_PlayClassSound(22, 0, (int)m, 0);
                } else if (gold_weapon_purchased[ITEM_BOMB_GLOVE] != 0) {
                    Moby_PlaySound(1, 0, (int)m);
                } else {
                    Moby_PlaySound(0, 0, (int)m);
                }
                if (vars->water_frames != 0) {
                    float water_z;
                    float ground_z;
                    /* The colour of water. */
                    int red = 96;
                    int green = 96;
                    int blue = 127;
                    /* KEPT: the third argument of the splash, as a variable: it is one more instruction when GCSE sizes
                       its expression table, and that size orders the stack slots of five cached addresses. With a
                       plain 0 at the call those slots change places (39 bytes). */
                    int delay = 0;

                    way = *(Vec4 *)&m->pos;
                    way.f[2] += 3.5f;
                    water_z = probe_ground_height(&way, 0, 0.5f);
                    ground_z = probe_ground_height_under_water(&way);
                    /* In shallow water: 100 drops and 20 clouds of spray above it. */
                    if (water_z != ground_z && water_z - ground_z < 1.2f) {
                        Vec4 velocity2;
                        Vec4 place;
                        int i;
                        int j;

                        for (i = 0; i < 100; i++) {
                            float radius;
                            float angle;

                            place.q = 0;
                            place.f[0] = random_float_between(g_frame_time * -0.75f, g_frame_time * 0.75f);
                            place.f[1] = random_float_between(g_frame_time * -0.75f, g_frame_time * 0.75f);
                            place.f[2] = random_float_between(g_frame_time * 4.0f, g_frame_time * 14.0f);
                            velocity2.q = place.q;
                            radius = random_float_between(0.0f, 0.35f);
                            angle = random_angle_radians();
                            place.f[0] = FastCos(angle) * radius;
                            place.f[1] = FastSin(angle) * radius;
                            place.f[2] = 0.0f;
                            FastVecAdd(&place, &place, &m->pos);
                            place.f[2] = water_z + 0.5f;
                            velocity2.f[2] -= radius * g_frame_time * 8.0f;
                            spawn_ember_particle(&place, &velocity2, delay, random_float_between(0.25f, 1.0f), water_z,
                                                 g_frame_time_sq * 20.0f,
                                                 (22 << 24) | (blue << 16) | (green << 8) | red,
                                                 (blue << 16) | (green << 8) | red, 1);
                        }
                        for (j = 0; j < 20; j++) {
                            /* KEPT: here `velocity2` holds the place and `place` the velocity. */
                            int color = blend_color(127 << 24, (127 << 24) | (blue << 16) | (green << 8) | red,
                                                    random_float_between(0.25f, 1.0f));
                            int color_end = blend_color(0, ((blue / 2) << 16) | ((green / 2) << 8) | (red / 2),
                                                        random_float_between(0.5f, 1.0f));
                            float size;
                            int life;

                            place.f[0] = random_float_between(-3.0f, 3.0f);
                            place.f[1] = random_float_between(-3.0f, 3.0f);
                            place.f[2] = random_float_between(g_frame_time * 4.0f, g_frame_time * 14.0f);
                            vec_scale_to_length(&place, &place, random_float_between(1.5f, 3.0f) * g_frame_time);
                            place.f[2] = random_float_between(3.0f, 6.0f) * g_frame_time;
                            velocity2 = *(Vec4 *)&m->pos;
                            velocity2.f[2] = water_z;
                            size = random_float_between(31500.002f, 52500.0f);
                            life = random_int_between(scale_ticks(90), scale_ticks(150));
                            spawn_falling_spark_particle(&velocity2, &place, color, color_end, size, life, 1,
                                                         part_type_textures[11][0], -1);
                        }
                    }
                }
                gCameraLvl.shake[0].amplitude = BLAST_SHAKE(distance, 0.4f - 20.0f * 0.0175f);
                gCameraLvl.shake[0].frames = scale_ticks(25);
                fast_vec_dist(&m->pos, g_hero.motion.pos.f);
                spawn_flash_light(&flash, &m->pos, 0, 0);
                if (m->state != BOMB_BLAST) {
                    DeleteMoby(m);
                    return;
                }
            }
        }
    } else if (m->state != BOMB_BLAST) {
        int light;

        /* In the hand its light goes up and down. */
        vars->glow_timer++;
        light = truncate_float_to_s32(FastSin(normalize_angle((float)vars->glow_timer * 0.068f)) * 96.0f) + 159;
        m->glow_color = (light << 16) | (0xFF << 24) | (light << 8) | light;
    }
    if (m->state == BOMB_BLAST) {
        Vec4 blast_pos;
        float radius;
        int hit_count;

        m->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
        /* The ball gets wider for 15 ticks, which Moby.command counts. All in it get a hit each frame;
           MobyTargetInfo.hit_timer lets only one of them count. */
        radius = lerp_float(0.5f, (IntToFloat(gold_weapon_purchased[ITEM_BOMB_GLOVE]) + 1.0f) * 3.0f - 0.5f,
                            IntToFloat(m->command) / (float)scale_ticks(15));
        hit_count = coll_sphere_mobys_v(&m->pos, COLL_BOTH_SIDES, m, 0, radius);
        blast_pos = *(Vec4 *)&m->pos;
        SendRadialMessageToMobys(m, &blast_pos, coll_sphere_moby_hits, hit_count, 0, HIT_FROM_HERO, HIT_KIND_BOMB, 1,
                                 2.0f, 1.0f, 1.0f);
        if (++m->command > scale_ticks(15)) {
            DeleteMoby(m);
        }
    }
}

/* ---- Pieces of explosions and crates ---- */

/* FallingSpark: a burning piece of an explosion */
typedef struct FallingSparkVars {
    Vec4A velocity; /* 0x00 per frame */
    float spin_x; /* 0x10 */
    float spin_y; /* 0x14 */
    short timer; /* 0x18 frames left */
    short life; /* 0x1A */
    float full_scale; /* 0x1C */
} FallingSparkVars;

/* FallingSpark: Moby.command */
#define SPARK_HAS_TRAIL 1
#define SPARK_IS_GOLD 2 /* other colours */

/* Makes a burning piece at `pos`. The ones without a trail are smaller. */
char *SpawnFallingSpark(char *pos, char *velocity, int life, int has_trail, int gold) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_FALLING_SPARK);
    FallingSparkVars *vars;
    if (m) {
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->alpha = 128;
        vars = (FallingSparkVars *)m->pvars;
        set_moby_color(m, 127, 127, 127);
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->spin_x = random_float_between(g_frame_time * DEG(360), g_frame_time * DEG(720));
        vars->spin_y = random_float_between(g_frame_time * DEG(360), g_frame_time * DEG(720));
        vars->timer = life;
        vars->life = life;
        if (has_trail == 0) {
            m->scale = m->scale * random_float_between(0.5f, 0.75f);
        }
        vars->full_scale = m->scale;
        m->command = has_trail | (gold << 1);
        moby_build_matrix(m);
    }
    return (char *)m;
}

/* KEPT: as BlastColors. */
typedef struct SparkColors {
    int color[4];
} SparkColors;
extern SparkColors debris_spark_colors;

/* FallingSpark: one frame. It falls and spins, leaves fire behind if it has a trail, gets smaller in the last quarter
   of its life, and goes when that is over or when it leaves the level.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002aa670.c, FUN_L00_002af5b8. */
void debris_update(Moby *m) {
    FallingSparkVars *vars = (FallingSparkVars *)m->pvars;
    SparkColors colors;
    Vec4 way;
    Vec4 random;
    int i;
    float left;
    if (m->command & SPARK_HAS_TRAIL) {
        for (i = 0; i < 1; i++) {
            colors = debris_spark_colors;
            RANDOM_WAY(random)
            way = random;
            vec_scale_to_length(&way, &way, g_frame_time);
            if (m->command & 0xFE) {
                int color = swap_packed_color_channels(colors.color[random_integer_below(4)], m->command >> 1);
                int color_end = swap_packed_color_channels(20479, m->command >> 1);
                spawn_growing_spark_particle(&m->pos, &way, color, color_end, scale_ticks(45), 50, 120, 1);
            } else {
                spawn_growing_spark_particle(&m->pos, &way, colors.color[random_integer_below(4)], 20479,
                                             scale_ticks(45), 50, 120, 1);
            }
        }
    }
    m->rot.x = FastAddRots(m->rot.x, vars->spin_x);
    m->rot.y = FastAddRots(m->rot.y, vars->spin_y);
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    vars->velocity.z -= g_frame_time_sq * 14.6f;
    if (m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f) {
        DeleteMoby(m);
        return;
    }
    if (vars->timer < vars->life / 4) {
        left = IntToFloat(vars->timer);
        m->scale = vars->full_scale * left / IntToFloat(vars->life / 4);
    }
    if (FastDecTimer(&vars->timer))
        DeleteMoby(m);
}
extern float crate_fragment_spin_min_degrees_gp SDATA(crate_fragment_spin_min_degrees_gp);
extern float crate_fragment_spin_max_degrees_gp SDATA(crate_fragment_spin_max_degrees_gp);

/* CrateDebris: a piece of a broken crate */
typedef struct CrateDebrisVars {
    Moby *owner; /* 0x00 what it is a piece of */
    float start_z; /* 0x04 */
    float radius; /* 0x08 */
    short bounces; /* 0x0C how often it still bounces */
    short timer; /* 0x0E frames in which it does not */
    float velocity[4]; /* 0x10 per frame */
    union {
        s32 spin_x_bits; /* KEPT: set to 0 as an int */
        float spin[3]; /* 0x20 */
    } u;
} CrateDebrisVars;

/* Makes a piece of class `type` in the colour of the light on `owner`, with a size from `smallest` to `largest` times
   the normal one.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002aa670.c, FUN_L00_002af8b0. */
unsigned char *spawn_crate_debris(Moby *owner, void *velocity, void *pos, void *rot, int type, int bounces,
                                  float smallest, float largest) {
    Moby *m = (Moby *)CreateMoby(type);
    if (m) {
        CrateDebrisVars *vars = (CrateDebrisVars *)m->pvars;
        float size;
        vars->owner = owner;
        m->update_dist = 255;
        m->draw_dist = 126;
        m->visible = 1;
        *(long *)&m->light = *(long *)&owner->light;
        m->state = 0;
        m->rot.x = random_angle_radians();
        m->rot.y = random_angle_radians();
        m->rot.z = random_angle_radians();
        qcopy(&m->pos, pos);
        qcopy(&m->rot, rot);
        qcopy(vars->velocity, velocity);
        vars->start_z = m->pos.z;
        {
            short timer = scale_ticks(20);
            float slowest = crate_fragment_spin_min_degrees_gp;
            float fastest = crate_fragment_spin_max_degrees_gp;
            float spin;
            vars->u.spin_x_bits = 0;
            vars->timer = timer;
            spin = randf_sym(slowest, fastest) * DEG_TO_RAD * g_frame_time;
            slowest = crate_fragment_spin_min_degrees_gp;
            fastest = crate_fragment_spin_max_degrees_gp;
            vars->u.spin[1] = spin;
            vars->u.spin[2] = randf_sym(slowest, fastest) * DEG_TO_RAD * g_frame_time;
        }
        size = random_float_between(smallest, largest);
        m->scale *= size;
        vars->bounces = bounces;
        vars->radius = size * 0.25f;
        moby_build_matrix(m);
    }
    return (unsigned char *)m;
}
extern float crate_fragment_shrink_factor_gp SDATA(crate_fragment_shrink_factor_gp);
/* KEPT: one number with two names: it is compared as an int and subtracted as a byte. */
extern int crate_fragment_fade_step_gp SDATA(crate_fragment_fade_step_gp);
extern unsigned char crate_fragment_fade_step_byte __asm__("D_L00_00161544__gp") MACRO_ADDR;
extern char coll_hit_normal[]; /* coll_hit_result.normal */

/* A piece of a crate: one frame. It falls and spins, and bounces a few times with 3/4 of its speed. When it is 3 below
   where it began it gets smaller, fades out and goes. */
void crate_debris_update(Moby *m) {
    float last_pos[4];
    Vec4A *pos = (Vec4A *)&m->pos;
    CrateDebrisVars *vars = (CrateDebrisVars *)m->pvars;
    float *velocity;
    qcopy(last_pos, pos);
    velocity = vars->velocity;
    vars->velocity[2] = vars->velocity[2] - g_frame_time_sq * 20.0f;
    FastVecAdd(pos, pos, velocity);
    m->rot.x = FastAddRots(m->rot.x, vars->u.spin[0]);
    m->rot.y = FastAddRots(m->rot.y, vars->u.spin[1]);
    m->rot.z = FastAddRots(m->rot.z, vars->u.spin[2]);
    switch (m->state) {
        case MOBY_STARTS:
            if (m->pos.z < vars->start_z - 3.0f) {
                m->state = MOBY_RUNS;
            } else if (FastDecTimer(&vars->timer) != 0 && vars->bounces != 0) {
                if (coll_sphere(vars->radius, pos, COLL_NO_SHAPES, 0) != 0) {
                    char *normal = coll_hit_normal;
                    float zero;
                    if (FastVecDot(velocity, normal) < (zero = 0.0f)) {
                        qcopy(pos, normal - 16); /* KEPT: coll_hit_result.pushed */
                        *(unsigned short *)&vars->bounces = *(unsigned short *)&vars->bounces - 1;
                        reflect_vector(velocity, velocity, normal);
                        FastVecScale(velocity, velocity, 0.75f);
                        vars->u.spin[0] = zero;
                        vars->u.spin[1] =
                            randf_sym(crate_fragment_spin_min_degrees_gp, crate_fragment_spin_max_degrees_gp) *
                            DEG_TO_RAD * g_frame_time;
                        vars->u.spin[2] =
                            randf_sym(crate_fragment_spin_min_degrees_gp, crate_fragment_spin_max_degrees_gp) *
                            DEG_TO_RAD * g_frame_time;
                    }
                }
            }
            break;
        case MOBY_RUNS: {
            int alpha;
            m->scale = m->scale * crate_fragment_shrink_factor_gp;
            alpha = m->alpha;
            if (alpha < crate_fragment_fade_step_gp) {
                DeleteMoby(m);
            } else {
                m->alpha = alpha - crate_fragment_fade_step_byte;
            }
            break;
        }
    }
}

/* ---- Missile of the Devastator ---- */

/* The Devastator fires a missile at `target`, or straight ahead if that is 0: first the way that `yaw` and `pitch` say,
   later towards aim_yaw and aim_pitch. A target that asks for a fast missile also gets one that flies twice as far. If
   a wall is between the weapon and `pos`, it starts at the wall and bursts at once.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002aa670.c, FUN_L00_002afc70. */
unsigned char *spawn_devastator_missile(Moby *owner, Vec4 *pos, Moby *target, float aim_yaw, float aim_pitch,
                                        float aim_height, float yaw, float pitch) {
    Vec4 from;
    Moby *m;
    MissileVars *vars;
    MobyTargetInfo *info;
    float speed;
    int frames;
    float ground_speed;

    m = (Moby *)CreateMoby(MOBY_CLASS_GOLD_DEVASTATOR_MISSILE);
    if (m != 0) {
        vars = (MissileVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->rot.z = yaw;
        m->rot.y = pitch;
        m->state = 0;
        vars->owner = owner;
        qcopy(&m->pos, pos);
        speed = g_frame_time * 20.0f;
        vars->aims_ahead = 1;
        vars->range = 70.0f;
        vars->full_speed = speed;
        vars->yaw_velocity = 0.0f;
        vars->pitch_velocity = 0.0f;
        vars->target = target;
        vars->speed = speed / 3.0f;
        if (target != 0) {
            info = get_moby_target_info_lvl(target);
            if (info != 0) {
                /* The target can see it coming. */
                info->flags |= MOBY_INFO_MISSILE_COMES;
                if (info->no_aim_ahead) {
                    vars->aims_ahead = 0;
                }
                if (info->missile_speed) {
                    vars->full_speed = (float)info->missile_speed * g_frame_time;
                }
                if (g_frame_time * 20.0f < vars->full_speed) {
                    vars->range = 140.0f;
                }
            }
        }
        vars->yaw = aim_yaw;
        vars->pitch = aim_pitch;
        vars->life = scale_ticks(300);
        if (target != 0) {
            qcopy(&vars->aim_pos, &target->pos);
            vars->aim_height = aim_height;
            vars->aim_pos.z += aim_height;
        }
        /* On ground that moves it goes along with the hero for a second, else for 15 ticks. */
        ground_speed = FastVecLength(&g_hero.motion.platform_carry);
        frames = scale_ticks(g_frame_time * 0.1f < ground_speed ? 60 : 15);
        vars->carry_frames = frames;
        vars->carry_timer = frames;
        /* A wall between the weapon and the start. */
        if (owner != 0 && owner->state != MOBY_FREE && owner->state != MOBY_DELETED) {
            from.q = ((Vec4 *)&owner->pos)->q;
        } else {
            qcopy(&from, &g_hero.motion.pos);
            from.f[2] += 0.6f;
        }
        from.f[2] = pos->f[2];
        if (coll_line(&from, pos, 0, (int)g_hero.moby, 0)) {
            m->command = MISSILE_HIT_WALL;
            qcopy(&m->pos, level_coll_hit_point);
        }
        moby_build_matrix(m);
        moby_index_list_add((int)m, active_homing_missiles, 31);
        m->scale += m->scale;
    }
    return (unsigned char *)m;
}
extern float g_frame_scale_sq MACRO_ADDR;

/* How far something gets in n frames that eases from rest to the speed of the Devastator missile. */
float calculate_eased_step_sum(int n) {
    float way = 0.0f;
    float speed = 0.0f;
    int i;
    for (i = 0; i < n; i++) {
        speed = speed + (g_frame_time * 20.0f - speed) / 10.0f * g_frame_scale_sq;
        way = way + speed;
    }
    return way;
}


/* After it bounced, the gold missile looks for another target: the nearest creature within 40 with no wall between
   it and the camera, apart from `skip`, the one it just hit. One within 2.5 of the missile that is in front of the hero
   ends the search: then an earlier one of the list stays the target, if there was one.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002aa670.c, FUN_L00_002affa8. */
void select_gold_devastator_missile_target(Moby *missile, MissileVars *vars, Moby *skip) {
    Vec4 pos;
    Vec4 ahead;
    Moby *other;
    s32 info;
    s32 i;
    s32 aims_ahead;
    f32 nearest, yaw, pitch, distance, angle, z, other_yaw, other_pitch;
    Vec4f *missile_pos;
    Vec4f *other_pos;
    Hero *hero;

    i = 0;
    nearest = 10000.0f;
    yaw = missile->rot.z;
    pitch = missile->rot.y;
    other = active_mobies[i];
    if (other == 0)
        return;
    hero = &g_hero;
    while (other != 0) {
        if (*(s8 *)&other->state < 0)
            goto next;
        if (other == skip)
            goto next;
        qcopy(&pos, &other->pos);
        missile_pos = &missile->pos;
        other_pos = &other->pos;
        if (40.0f < fast_vec_dist(&pos, missile_pos))
            goto next;
        info = get_moby_target_info_lvl(other);
        if (info == 0)
            goto no_info;
        if (info <= 0x100000)
            goto no_info;
        if (0x3FFFFF < info)
            goto no_info;
        {
            f32 aim_height = ((MobyTargetInfo *)info)->aim_height;
            z = pos.f[2] + aim_height;
        }
        goto has_z;
    no_info:
        info = 0;
        z = pos.f[2] + 0.5f;
    has_z:
        pos.f[2] = z;
        if (other == 0)
            goto next;
        if (other->pclass == 0)
            goto next;
        if (other->pclass->type != MOBY_TYPE_CREATURE)
            goto next;
        other_yaw = fast_atan2(pos.f[0] - missile->pos.x, pos.f[1] - missile->pos.y);
        other_pitch = fast_atan2(vec_distance_xy(missile_pos, &pos), pos.f[2] - missile->pos.z);
        distance = fast_vec_dist(missile_pos, &pos);
        /* A creature close to the missile and in front of the hero ends the search. */
        if (distance < 2.5f) {
            Moby *hero_moby = hero->moby;
            if (FastDiffRots(hero_moby->rot.z, fast_atan2(other->pos.x - hero->motion.pos.f[0],
                                                          other->pos.y - hero->motion.pos.f[1])) < DEG(60)) {
                if (absolute_float(other_pitch) < DEG(45))
                    return;
            }
        }
        if (nearest < distance)
            goto next;
        /* Works out angles that nothing uses. */
        angle = IntToFloat(gold_weapon_purchased[ITEM_DEVASTATOR]) * DEG(40);
        BuildSphericalOffset(&ahead, distance, yaw, pitch + hero->ground_pitch.f * 0.5f);
        FastVecAdd(&ahead, &ahead, missile_pos);
        z = FastArcSin(fast_vec_dist(&ahead, &pos) / (distance + distance));
        angle = angle + DEG(90);
        if (angle < z + z && info != 0) {
            angle = IntToFloat(((MobyTargetInfo *)info)->radius << 3) * 0.125f;
            FastArcSin(angle / distance);
        }
        aims_ahead = 1;
        if (coll_line(level_camera_pos, &pos, COLL_NO_SHAPES | COLL_MOVES, missile, 0) != 0) {
            Moby *hit = HIT_MOBY;
            if (hit == 0 || hit != other)
                aims_ahead = 0;
        } else {
            nearest = distance;
            pitch = -other_pitch;
            yaw = other_yaw;
            /* Each target gets only one missile. */
            if (find_homing_missile_by_target(other) != 0)
                goto next;
            z = 0.5f;
            vars->target = other;
            if (info != 0)
                z = ((MobyTargetInfo *)info)->aim_height;
            vars->yaw = other_yaw;
            vars->aims_ahead = aims_ahead;
            vars->pitch = pitch;
            vars->yaw_velocity = 0.0f;
            vars->pitch_velocity = 0.0f;
            vars->speed = 0.0f;
            qcopy(&vars->aim_pos, other_pos);
            vars->aim_height = z;
        }
    next:
        i++;
        other = active_mobies[i];
    }
}


/* What the missile works with, on one piece of the stack: first where the target is, then the hit that it sends out. */
typedef union MissileWork {
    HitInfo hit;
    struct {
        Vec4 direction;
        Vec4 relative;
        Vec4 target;
    } vectors;
} MissileWork;
extern FlashLight devastator_flash;
extern FlashLight gold_devastator_flash;
extern BlastColors l00_devastator_missile_impact_color_palette;
extern BlastColors l00_devastator_missile_impact_fade_palette;
extern float cpu_frame_load MACRO_ADDR;
extern float level_draw_frame_load MACRO_ADDR;
extern Vec4 devastator_default_normal MACRO_ADDR;
extern Vec4 devastator_default_surface_motion MACRO_ADDR;

extern unsigned char *spawn_cloud_particle_r(void *, void *, int, int, int, int, float, float, float, float,
                                             float) __asm__("func_L00_00272158");

extern int coll_line_v(void *, void *, int, void *, void *) __asm__("func_L00_001EFFF0");

extern void spawn_smoke_particle_r(void *, void *, int, int, float, int) __asm__("func_L00_0026B368");

/* Missile of the Devastator: one frame. It speeds up and turns towards its target, or towards the point where the two
   will meet if the target allows that. For 15 ticks it also moves along with the hero, for 60 if their ground moves. It
   bursts on what it hits, or when it is too old or too far away (then the normal one just goes). The gold one bursts
   twice as big, bounces off and looks for another target, until its third burst within 90 ticks. When the console is
   busy there is less of everything. KEPT: the three early ends are written out in full; with one shared end the code is
   different. */
void devastator_missile_update(Moby *m) {
    FlashLight effect = devastator_flash;
    FlashLight gold_effect = gold_devastator_flash;
    Vec4 camera_delta;
    Vec4 previous;
    Vec4 blast_velocity;
    Vec4 normal;
    Vec4 smoke_position;
    Vec4 motion;
    Vec4 surface_motion;
    Vec4 hero_vel;
    MissileWork phase;
    Vec4 predicted;
    float basis[4][4];
    float basis_squared[4][4];
    float rotation[4][4];
    float diagonal[4][4];
    float rotation_part[4][4];
    Moby *skip = 0;
    int reduced = 0;
    MissileVars *vars;
    Moby *target;
    float size, yaw, pitch;
    normal.q = 0;
    normal.f[2] = g_frame_time * 8.0f;
    blast_velocity = normal;
    normal.q = 0;
    normal.f[2] = 1.0f;
    vars = (MissileVars *)m->pvars;
    target = vars->target;
    /* The console is busy: fewer pictures. */
    if (cpu_frame_load > 0.9f || level_draw_frame_load > 0.9f)
        reduced = 1;
    vars->speed = vars->speed + (vars->full_speed - vars->speed) / 10.0f * g_frame_scale_sq;
    FastDecTimer(&vars->carry_timer);
    {
        float turn = IntToFloat(vars->carry_timer);
        turn = turn / IntToFloat(vars->carry_frames);
        FastVecAdd(&phase.hit.push, &g_hero.motion.platform_carry, &g_hero.motion.displacement);
        hero_vel = phase.vectors.direction;
        FastVecScale(&hero_vel, &hero_vel, turn);
    }
    /* The gold one has twice the size. */
    size = IntToFloat(gold_weapon_purchased[ITEM_DEVASTATOR]) + 1.0f;
    if (target && vars->life < scale_ticks(300) - scale_ticks(5) && (signed char)target->state >= 0) {
        float time = 0.0f;
        /* Where to turn: not in the first 5 ticks. Then to the target, or to where the two will meet. */
        qcopy(&phase.vectors.target, &target->pos);
        phase.vectors.target.f[2] += vars->aim_height;
        FastVecSub(&phase.hit.push, &phase.vectors.target, &m->pos);
        if (vars->aims_ahead) {
            /* When do the two meet, if neither changes its way? Of two answers that are to come, the later one. */
            float b, a, root, t1, t2, denominator, negative_b;
            FastVecSub(&phase.vectors.relative, &phase.vectors.target, &vars->aim_pos);
            vec3_sub_in_place_second_arg(&predicted, &phase.vectors.relative, &hero_vel);
            qcopy(&vars->aim_pos, &phase.vectors.target);
            a = lensq_cc2e8(&phase.vectors.relative);
            b = (phase.vectors.relative.f[0] * phase.hit.push.f[0] + phase.vectors.relative.f[1] * phase.hit.push.f[1] +
                 phase.vectors.relative.f[2] * phase.hit.push.f[2]) *
                -2.0f;
            a = vars->speed * vars->speed - a;
            root = square_root(b * b - a * 4.0f * -lensq_cc2e8(&phase.hit.push));
            negative_b = -b;
            denominator = a + a;
            t1 = (negative_b + root) / denominator;
            t2 = (negative_b - root) / denominator;
            if (t1 > 0.0f && t2 > 0.0f) {
                if (t2 < t1)
                    time = t1;
                else
                    time = t2;
            } else {
                if (t1 > 0.0f)
                    time = t1;
                else {
                    time = -1.0f;
                    if (t2 > 0.0f)
                        time = t2;
                }
            }
        }
        if (time > 0.0f && time < (float)scale_ticks(300)) {
            FastVecScale(&predicted, &phase.vectors.relative, time);
            FastVecAdd(&predicted, &predicted, &phase.hit.push);
            yaw = fast_atan2(predicted.f[0], predicted.f[1]);
            pitch = -fast_atan2(vector_length_xy(&predicted), predicted.f[2]);
        } else {
            yaw = fast_atan2(phase.hit.push.f[0], phase.hit.push.f[1]);
            pitch = -fast_atan2(vector_length_xy(&phase.hit.push), phase.hit.push.f[2]);
        }
    } else {
        /* No target: the way that the weapon gave. */
        if (vars->life < scale_ticks(300) - scale_ticks(5)) {
            yaw = vars->yaw;
            pitch = vars->pitch;
        } else {
            yaw = m->rot.z;
            pitch = m->rot.y;
        }
    }
    if (target) {
        m->rot.z = SpringTurn(&vars->yaw_velocity, m->rot.z, yaw, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
        m->rot.y = SpringTurn(&vars->pitch_velocity, m->rot.y, pitch, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
    } else {
        m->rot.z = SpringTurn(&vars->yaw_velocity, m->rot.z, yaw, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(270));
        m->rot.y = SpringTurn(&vars->pitch_velocity, m->rot.y, pitch, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(270));
    }
    /* coll_hit_result.normal: what it bounces off when it hits nothing. */
    BuildSphericalOffset(&motion, vars->speed, m->rot.z, -m->rot.y);
    vec_scale_to_length(&coll_hit_result.normal, &motion, 1.0f);
    FastVecScale(&coll_hit_result.normal, &coll_hit_result.normal, -1.0f);
    /* A cloud, a flame and a spark behind it. */
    if (!reduced || !(level_frame_count & 1)) {
        unsigned char *p;
        phase.vectors.relative.q = 0;
        phase.vectors.relative.f[0] = random_float_between(-1.0f, 1.0f);
        phase.vectors.relative.f[1] = random_float_between(-1.0f, 1.0f);
        phase.vectors.relative.f[2] = random_float_between(-1.0f, 1.0f);
        phase.vectors.direction = phase.vectors.relative;
        vec_scale_to_length(&phase.hit.push, &phase.hit.push, random_float_between(0.1f, 0.2f) * g_frame_time);
        vec_scale_to_length(&smoke_position, &motion, -random_float_between(g_frame_time * 0.1f, g_frame_time));
        FastVecAdd(&phase.hit.push, &phase.hit.push, &smoke_position);
        vec_scale_to_length(&smoke_position, &motion, random_float_between(0.0f, 1.0f) * vars->speed);
        FastVecAdd(&smoke_position, &smoke_position, &m->pos);
        p = spawn_cloud_particle_r(&smoke_position, &phase.hit.push, scale_ticks(40), 50, 0x505050, 3, 40000.0f,
                                   1000.0f, 1.0f, -0.0002f, 0.0f);
        if (p) {
            unsigned char texture = *part_type23_textures;
            p[3] = PART_BLENDS;
            p[2] = texture;
        }
        spawn_cloud_particle_r(&m->pos, &phase.hit.push, scale_ticks(7), 127, 0xB0B0B0, 3, 40000.0f, 1000.0f, 1.0f,
                               -0.0004f, 0.0f);
        phase.vectors.relative.q = 0;
        phase.vectors.relative.f[2] = 0.02f;
        transform_vector_by_basis(&phase.vectors.relative, &phase.vectors.relative, &m->rot_row0);
        rotate_vector_around_axis(&phase.vectors.relative, &phase.vectors.relative, &m->rot_row0,
                                  random_angle_radians());
        {
            int color = swap_packed_color_channels(0x4F007FFF, gold_weapon_purchased[ITEM_DEVASTATOR]);
            spawn_spark_particle(&smoke_position, &phase.vectors.relative, color, 0x1FFFFFFF, scale_ticks(15), 1,
                                 25000.0f);
        }
    }
    qcopy(&previous, &m->pos);
    add_vectors(&phase.hit.push, &motion, &hero_vel);
    FastVecAdd(&m->pos, &m->pos, &motion);
    if (m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f) {
        moby_index_list_remove(m, active_homing_missiles);
        DeleteMoby(m);
        return;
    }
    /* A direct hit does 3 damage. */
    phase.hit.source = m;
    phase.hit.flags = HIT_FROM_HERO;
    phase.hit.damage = 3.0f;
    phase.hit.has_push = 1;
    qcopy(&phase.hit.push, &motion);
    vec_set_length_xy(&phase.hit.push, &phase.hit.push, 1.0f);
    phase.hit.push.f[2] = 1.0f;
    phase.hit.push.f[3] = HIT_PUSH_MARK;
    phase.hit.kind = HIT_KIND_BLAST;
    phase.hit.source_class = m->oclass;
    phase.hit.strength = 1;
    if (coll_line_v(&previous, &m->pos, 0, g_hero.moby, &phase.hit)) {
        CollisionHit *hit = &coll_hit_result;
        Vec4 *hit_normal;
        if (hit->moby) {
            /* A moby: not the hero, nor the one that it bounced off. */
            if ((Moby *)hit->moby != g_hero.moby && (Moby *)hit->moby != vars->owner) {
                m->command = MISSILE_HIT_MOBY;
                qcopy(&m->pos, &hit->point);
                FastVecSub(&surface_motion, &hit->corner_0, &hit->corner_1);
                hit_normal = &hit->normal;
                skip = m;
                vec_scale_to_length(&surface_motion, &surface_motion, 1.0f);
                reflect_vector(&blast_velocity, &motion, hit_normal);
                vec_scale_to_length(&blast_velocity, &blast_velocity, g_frame_time + g_frame_time);
                vec_scale_to_length(&normal, hit_normal, 1.0f);
            }
        } else if (hit->surface > 0) {
            m->command = MISSILE_HIT_WALL;
            qcopy(&m->pos, &hit->point);
            FastVecSub(&surface_motion, &hit->corner_0, &hit->corner_1);
            hit_normal = &hit->normal;
            vec_scale_to_length(&surface_motion, &surface_motion, 1.0f);
            reflect_vector(&blast_velocity, &motion, hit_normal);
            vec_scale_to_length(&blast_velocity, &blast_velocity, g_frame_time + g_frame_time);
            vec_scale_to_length(&normal, hit_normal, 1.0f);
        }
    } else if (fast_dec_timer(&vars->life) || vars->range < vec_distance_xy(&m->pos, &g_hero.motion.pos.f[0])) {
        qcopy(&normal, &devastator_default_normal);
        qcopy(&surface_motion, &devastator_default_surface_motion);
        transform_vector_by_basis(&surface_motion, &surface_motion, &m->rot_row0);
        transform_vector_by_basis(&normal, &normal, &m->rot_row0);
        if (!gold_weapon_purchased[ITEM_DEVASTATOR]) {
            moby_index_list_remove(m, active_homing_missiles);
            DeleteMoby(m);
            return;
        }
        m->command = MISSILE_HIT_WALL;
        FastVecAdd(&blast_velocity, &blast_velocity, &motion);
    }
    if (m->command != MISSILE_FLIES) {
        float distance, near_adjust;
        int particles;
        int particle_reduction;
        int i, j;
        /* The blast: 3 damage within 2, 4 for the gold one; not for the missile itself (`skip`). */
        int hit_count = coll_sphere_mobys_v(&m->pos, COLL_BOTH_SIDES, m, 0, (size + size));
        particles = 10;
        predicted = *(Vec4 *)&m->pos;
        SendRadialMessageToMobys(m, &predicted, coll_sphere_moby_hits, hit_count, (int)skip, HIT_FROM_HERO, 3, 1, 3.0f,
                                 1.0f, 1.0f);
        particle_reduction = 0;
        /* Turned about the normal of what it hit, for a ring of particles. */
        basis[0][0] = 0.0f;
        basis[1][0] = -normal.f[2];
        basis[2][0] = normal.f[1];
        basis[3][0] = 0.0f;
        basis[0][1] = normal.f[2];
        basis[1][1] = 0.0f;
        basis[2][1] = -normal.f[0];
        basis[3][1] = 0.0f;
        basis[0][2] = -normal.f[1];
        basis[1][2] = normal.f[0];
        basis[2][2] = 0.0f;
        basis[3][2] = 0.0f;
        basis[0][3] = 0.0f;
        basis[1][3] = 0.0f;
        basis[2][3] = 0.0f;
        basis[3][3] = 0.0f;
        multiply_matrix(basis_squared, basis, basis);
        if (reduced) {
            particle_reduction = 1;
            particles /= 3;
        }
        {
            int remaining;
            /* Sparks: a ring along the wall, or all round after a moby. */
            for (remaining = 0; remaining < particles; remaining++) {
                if (m->command == MISSILE_HIT_WALL) {
                    float angle = random_angle_radians();
                    matrix4_scale(rotation_part, basis_squared, 1.0f - FastCos(angle));
                    matrix4_scale(diagonal, basis, FastSin(angle));
                    matrix4_add(diagonal, diagonal, rotation_part);
                    set_identity_matrix(rotation_part);
                    matrix4_add(rotation, diagonal, rotation_part);
                    transform_vector(&predicted, &surface_motion, rotation);
                    vec_scale_to_length(&predicted, &predicted,
                                        random_float_between(8.5f, 16.5f) * g_frame_time * size);
                } else {
                    float speed = random_float_between(8.5f, 16.5f) * g_frame_time * size;
                    float yaw = random_angle_radians();
                    BuildSphericalOffset(&predicted, speed, yaw, random_angle_radians());
                }
                predicted.f[2] += g_frame_time * 5.0f;
                FastVecAdd(&predicted, &predicted, &blast_velocity);
                {
                    int color = swap_packed_color_channels(0x4F007FFF, gold_weapon_purchased[ITEM_DEVASTATOR]);
                    int fade = swap_packed_color_channels(0x1F00007F, gold_weapon_purchased[ITEM_DEVASTATOR]);
                    int life;
                    float particle_scale;
                    if (FastVecLength(&predicted) > 1.0f)
                        vec_scale_to_length(&predicted, &predicted, g_frame_time * 8.0f);
                    particle_scale = size * 40000.0f;
                    life = random_int_between(scale_ticks(60), scale_ticks(120)) - particle_reduction * 35;
                    spawn_falling_spark_particle(&m->pos, &predicted, color, fade, particle_scale, life, 1, -1, -1);
                }
            }
        }
        {
            Vec4 random;
            random.q = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            predicted = random;
        }
        FastVecSub(&camera_delta, level_camera_pos, &m->pos);
        distance = FastVecLength(&camera_delta);
        /* One piece that flies past the camera. */
        camera_delta.f[2] += distance * 0.5f;
        vec_scale_to_length(&predicted, &predicted, distance / 5.0f * g_frame_time * size);
        vec_scale_to_length(&camera_delta, &camera_delta, (distance + distance) * g_frame_time);
        FastVecAdd(&predicted, &predicted, &camera_delta);
        clamp_vec_length(&predicted, &predicted, g_frame_time * 10.0f);
        SpawnFallingSpark((char *)&m->pos, (char *)&predicted, random_int_between(scale_ticks(60), scale_ticks(90)), 0,
                          0);
        /* Fire: less of it and slower close to the camera. */
        if (distance < 6.0f)
            j = truncate_float_to_s32(distance) / 2;
        else
            j = 3;
        near_adjust = 0.0f;
        if (distance < 7.0f)
            near_adjust = 7.0f - distance;
        if (reduced)
            j /= 2;
        for (i = 0; i < j; i++) {
            float speed = random_float_between(8.0f, 10.0f) * size * g_frame_time - near_adjust * g_frame_time;
            BlastColors start_palette = l00_devastator_missile_impact_color_palette;
            BlastColors end_palette = l00_devastator_missile_impact_fade_palette;
            int color_start = swap_packed_color_channels(start_palette.color[random_integer_below(6)],
                                                         gold_weapon_purchased[ITEM_DEVASTATOR]);
            int color_end = swap_packed_color_channels(end_palette.color[random_integer_below(6)],
                                                       gold_weapon_purchased[ITEM_DEVASTATOR]);
            int life = random_int_between(scale_ticks(15), scale_ticks(20)) - particle_reduction * 7;
            int end = random_int_between(scale_ticks(25), scale_ticks(30)) - particle_reduction * 10;
            int white_life, white_end;
            spawn_fire_particle(&m->pos, &blast_velocity, color_start, color_end, 400000.0f, life, end, 0, 0, speed);
            white_life = random_int_between(scale_ticks(5), scale_ticks(10)) - particle_reduction * 5;
            white_end = random_int_between(scale_ticks(15), scale_ticks(20)) - particle_reduction * 7;
            spawn_fire_particle(&m->pos, &blast_velocity, 0x7FFFFFFF, 0xFFFFFF, 400000.0f, white_life, white_end, 0, 0,
                                speed * 0.5f);
        }
        for (i = 0; i < particles; i++) {
            BlastColors start_palette = l00_devastator_missile_impact_color_palette;
            BlastColors end_palette = l00_devastator_missile_impact_fade_palette;
            Vec4 velocity;
            int color_start, color_end, life;
            float debris_scale;
            {
                Vec4 random;
                random.q = 0;
                random.f[0] = random_float_between(-1.0f, 1.0f);
                random.f[1] = random_float_between(-1.0f, 1.0f);
                random.f[2] = random_float_between(-1.0f, 1.0f);
                velocity = random;
            }
            vec_scale_to_length(&velocity, &velocity, random_float_between(0.0f, 3.0f) * g_frame_time * size);
            color_start = swap_packed_color_channels(start_palette.color[random_integer_below(6)],
                                                     gold_weapon_purchased[ITEM_DEVASTATOR]);
            color_end = swap_packed_color_channels(end_palette.color[random_integer_below(6)],
                                                   gold_weapon_purchased[ITEM_DEVASTATOR]);
            /* Dots of fire around it. */
            debris_scale = size * 200000.0f;
            life = random_int_between(scale_ticks(20), scale_ticks(35)) - particle_reduction * 10;
            spawn_smoke_particle_r(&m->pos, &velocity, color_start, color_end, debris_scale, life);
        }
        /* Balls of light, two of them only far away. */
        if (cpu_frame_load < 0.95f && distance > 9.0f) {
            int red = 127, blue = 127;
            if (gold_weapon_purchased[ITEM_DEVASTATOR]) {
                red = 60;
                blue = 60;
            }
            spawn_glow_particle(m, &m->pos, &blast_velocity, size * 4.0f, scale_ticks(15), red, 127, blue, 32);
            spawn_glow_particle(m, &m->pos, &blast_velocity, size * 4.0f, scale_ticks(24), red, 127, blue, 32);
        }
        {
            unsigned char red = 127;
            int life;
            float flash_scale = size * 4.0f;
            if (gold_weapon_purchased[ITEM_DEVASTATOR])
                red = 32;
            life = scale_ticks(20);
            spawn_glow_particle(m, &m->pos, &blast_velocity, flash_scale, life, red, 127, 0, 48);
        }
        if (!reduced)
            spawn_glow_particle(m, &m->pos, &blast_velocity, (size + size), scale_ticks(19), 255, 255, 255, 32);
        motion.f[0] = 0.0f;
        m->command = 0;
        gCameraLvl.shake[0].amplitude = BLAST_SHAKE(distance, 0.4f - 20.0f * 0.0175f);
        gCameraLvl.shake[0].frames = scale_ticks(25);
        Moby_PlaySound(0, 0, (int)m);
        if (!reduced) {
            if (gold_weapon_purchased[ITEM_DEVASTATOR])
                spawn_flash_light(&gold_effect, &m->pos, 0, 0);
            else
                spawn_flash_light(&effect, &m->pos, 0, 0);
        }
        /* The normal one is over. The gold one bursts three times; the count starts again 90 ticks after
           the first burst. */
        vars->bounce_count++;
        if (!gold_weapon_purchased[ITEM_DEVASTATOR] || vars->bounce_count == 3) {
            moby_index_list_remove(m, active_homing_missiles);
            DeleteMoby(m);
            return;
        }
        {
            Vec4 bounce[2];
            /* It bounces, from just off the wall, and looks for the next target. */
            vars->target = 0;
            m->command = 0;
            vec_scale_to_length(&coll_hit_result.normal, &coll_hit_result.normal, 1.0f);
            reflect_vector(&bounce[0], &motion, &coll_hit_result.normal);
            m->rot.z = fast_atan2(bounce[0].f[0], bounce[0].f[1]);
            m->rot.y = -fast_atan2(vector_length_xy(&bounce[0]), bounce[0].f[2]);
            vars->yaw_velocity = 0.0f;
            vars->pitch_velocity = 0.0f;
            vec_scale_to_length(&bounce[1], &coll_hit_result.normal, 0.05f);
            FastVecAdd(&m->pos, &m->pos, &bounce[1]);
            if (HIT_MOBY)
                vars->owner = (Moby *)coll_hit_result.moby;
            if (!vars->bounce_timer)
                vars->bounce_timer = scale_ticks(90);
            select_gold_devastator_missile_target(m, vars, HIT_MOBY);
            Moby_PlaySound(1, 0, (int)m);
        }
    }
    if (fast_dec_timer(&vars->bounce_timer))
        vars->bounce_count = 0;
}

/* ---- Smoke of the Devastator ---- */

/* Adds `share` of how the hero moves to `way`: by itself, and with the ground that it stands on. */
#define SMOKE_WITH_MOTION(way, share)                           \
    FastVecScale(&ahead, &g_hero.motion.displacement, share);   \
    ahead.f[2] = 0.0f;                                          \
    FastVecAdd(&way, &way, &ahead);                             \
    FastVecScale(&ahead, &g_hero.motion.platform_carry, share); \
    ahead.f[2] = 0.0f;                                          \
    FastVecAdd(&way, &way, &ahead);

/* For a moment after a shot (Moby.command frames) smoke and sparks come out of the Devastator, along with the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002aa670.c, FUN_L00_002b1af0. */
void emit_devastator_smoke(Moby *m) {
    Vec4 ahead;
    Vec4 offset;
    Vec4 pos;
    Vec4 velocity;
    int i, j;
    int frame;
    if (m->command == MISSILE_FLIES)
        return;
    offset.q = 0;
    ahead.q = 0;
    offset.f[0] = 0.23f;
    offset.f[1] = 0.18f;
    ahead.f[1] = 1.0f;
    ahead.f[3] = 1.0f;
    offset.f[3] = 1.0f;
    fast_dec_byte_timer(&m->command);
    transform_vector_by_basis(&offset, &offset, &m->rot_row0);
    FastVecAdd(&pos, &m->pos, &offset);
    transform_vector_by_basis(&ahead, &ahead, &m->rot_row0);
    for (i = 1; i >= 0; i--) {
        vec_scale_to_length(&velocity, &ahead, random_float_between(0.01f, 0.06f));
        SMOKE_WITH_MOTION(velocity, 0.7f)
        frame = truncate_float_to_s32(randf_sym(0.0f, 6.0f));
        spawn_cloud_particle(&pos, &velocity, scale_ticks(30), 127, 0xFFFFFF, frame, 25000.0f, 300.0f, 0.98f, 0.0f,
                             0.85f);
    }
    for (j = 0; j >= 0; j--) {
        vec_scale_to_length(&velocity, &ahead, random_float_between(0.01f, 0.06f));
        SMOKE_WITH_MOTION(velocity, 0.55f)
        frame = scale_ticks(20);
        spawn_spark_particle(&pos, &velocity, 0x4F007FFF, 0x1FFFFFFF, random_int_between(frame, scale_ticks(40)), 1,
                             10000.0f);
    }
}

extern Vec4 hero_basis_up; /* g_hero.basis[2] */

/* KEPT: the next ones by way of basis[2]. */
#define HERO_BASIS_0 ((char *)&hero_basis_up - 32)
#define HERO_DISPLACEMENT ((char *)&hero_basis_up - 1376)
#define HERO_GROUNDED_FRAMES (*(int *)((char *)&hero_basis_up - 864))

/* The flash at the back of the Devastator as it fires: 24 clouds of smoke in a ring and 6 sparks. It also starts the
   smoke of emit_devastator_smoke, for five frames.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002aa670.c, FUN_L00_002b1de0. */
void spawn_devastator_shot_flash(Moby *m) {
    Vec4 velocity;
    Vec4 offset;
    Vec4 pos;
    Vec4 motion;
    int i;
    int j;
    int frame;
    float angle;

    offset.q = 0;
    offset.f[0] = 0.3f;
    offset.f[1] = -1.2f;
    offset.f[3] = 1.0f;
    transform_vector_by_basis(&offset, &offset, &m->rot_row0);
    FastVecAdd(&pos, &m->pos, &offset);
    for (i = 0; i < truncate_float_to_s32(24.0f); i++) {
        angle = randf_sym(0.0f, DEG(7.5));
        rotate_vector_around_axis(&velocity, &hero_basis_up, HERO_BASIS_0, (float)i * DEG(15) + angle);
        vec_scale_to_length(&velocity, &velocity, random_float_between(0.05f, 0.1f));
        frame = random_int_between(0, 3);
        if (random_integer_below(2) != 0)
            frame = -frame;
        if (HERO_GROUNDED_FRAMES != 0) {
            FastVecScale(&motion, HERO_DISPLACEMENT, 1.7f);
            FastVecAdd(&velocity, &velocity, &motion);
        }
        {
            int shortest = scale_ticks(30);
            int longest = scale_ticks(90);
            spawn_cloud_particle(&pos, &velocity, random_int_between(shortest, longest), 30, 0xFFFFFF, frame, 60000.0f,
                                 3000.0f, 0.85f, -0.001f, 0.0f);
        }
    }
    for (j = 0; j < truncate_float_to_s32(6.0f); j++) {
        angle = random_float_between(0.0f, DEG(45));
        rotate_vector_around_axis(&velocity, &hero_basis_up, HERO_BASIS_0, (float)j * DEG(60) + angle);
        vec_scale_to_length(&velocity, &velocity, random_float_between(0.05f, 0.1f));
        {
            int shortest = scale_ticks(20);
            int longest = scale_ticks(60);
            spawn_spark_particle(&pos, &velocity, 0x4F007FFF, 0x1FFFFFFF, random_int_between(shortest, longest), 1,
                                 10000.0f);
        }
    }
    m->command = scale_ticks(5);
}
