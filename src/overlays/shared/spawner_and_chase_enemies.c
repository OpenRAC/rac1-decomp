/* Enemies of Gaspar (level 9) and of the levels that use the same code: the seeker (class SEEKER) that hovers after the
   hero and blows itself up, the chomper (CHOMPER_193) that lives on the ground, the spawner (SPAWNER_1885) that throws
   eggs (SPAWNER_EGG) with enemies in them, and the shot of a turret (class 1258). Starts at 0x002C6B30. */
#include "common.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/math/fastfunc.h"
#include "structs/collision.h"
#include "enums/moby_class.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "structs/voice.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/random_scaled_vectors.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/frame_counts.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#include "structs/moby_anim.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"

/* KEPT: no brackets around them: with brackets the compiler makes one test of the two. */
#define MOBY_IS_GONE(moby) (moby)->state == MOBY_FREE || (moby)->state == MOBY_DELETED
#define MOBY_IS_THERE(moby) (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED

#define NO_GROUP 255 /* Moby.group */
#define COMMAND_ALARM 1 /* Moby.command: another of its group saw or felt the hero */

/* ---- Seeker ---- */

/* Moby.pvars of the seeker */
typedef struct SeekerVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Knockback knockback; /* 0x70 */
    MobyWalk walk; /* 0xD0 */
    TargetLock target; /* 0x120 */
    u8 pad170[16];
    s32 path; /* 0x180: the edge of the place where it looks for targets, in the paths of the level */
    s32 fuse_timer; /* 0x184: it blows up at the end; 0: not lit */
    f32 range; /* 0x188 */
    f32 turn_velocity; /* 0x18C */
    s32 alarm_timer; /* 0x190: while it runs, it looks further and leaves its place */
    s32 voice; /* 0x194: of the sound of its flight, -1 none */
    s32 moves; /* 0x198 */
    u8 pad19C[228];
    Manip size_manip; /* 0x280 */
} SeekerVars;

/* Moby.state of the seeker */
enum SeekerState {
    SEEKER_STARTS = 0,
    SEEKER_WAITS = 1,
    SEEKER_COMES = 2,
    SEEKER_LIGHTS_FUSE = 3,
    SEEKER_CHASES = 4, /* the fuse burns */
    SEEKER_THROWN = 5, /* by a hit */
    SEEKER_FALLS_DEAD = 6,
    SEEKER_BLOWS_UP = 7
};

/* Animations of the seeker */
enum SeekerAnim { SEEKER_ANIM_WAIT = 1, SEEKER_ANIM_WAIT_2 = 2, SEEKER_ANIM_LIGHT = 3, SEEKER_ANIM_CHASE = 4 };

#define SEEKER_FUSE 180 /* ticks */

extern Hero g_hero;
extern u8 voice_pool[];
extern f32 frame_scale_r __asm__("D_0015EE60") MACRO_ADDR;
extern f32 g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern f32 g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern s32 gaspar_game_mode MACRO_ADDR;
extern Vec4f gaspar_camera_pos_r __asm__("D_L09_00166FC0");
extern u8 seeker_invalid_bound_path_format[];

extern void STUB_printf_r(void *, s16) __asm__("func_001E9730");

extern void clear_vector_r(Vec4 *) __asm__("func_001F9BC0");
extern f32 FastVecLength_r(Vec4 *) __asm__("func_001F9CB8");

extern s32 truncate_float_to_s32_r(f32) __asm__("func_001FA898");
extern void DeleteMoby_r(struct Moby *) __asm__("func_0020D678");
extern void MobyBlendAnimation_r(struct Moby *, s32, s32, s32) __asm__("func_00213DE0");

extern s32 Moby_PlaySound_r(s32, s32, struct Moby *) __asm__("func_0022ED80");
extern void SetDeathBits_r(struct Moby *, s32, s32) __asm__("func_L00_002584A8");

extern void MoveMobyWithCollision_v(struct Moby *, Vec4 *, s32, f32, f32, f32) __asm__("func_L00_00259868");
extern void set_ground_height_band_r(struct Moby *) __asm__("func_L00_0025B178");
extern void SteerAngleWithVelocity_v(f32 *, f32, f32 *, f32, f32, f32) __asm__("func_L00_0025CE58");
extern s32 step_moby_motion_r(struct Moby *, Vec4 *) __asm__("func_L00_0025D6F0");
extern void spawn_explosion_v(struct Moby *, Vec4 *, void *, s32, f32, f32, f32, f32, f32, f32, f32, s32, s32, s32, s32,
                              s32, s32, s32) __asm__("func_L00_0025F4A8");

extern void apply_big_head_cheat_r(struct Moby *, s32, void *, f32) __asm__("func_L00_00264B40");

extern void update_seeker_damage_and_target_r(struct Moby *) __asm__("func_L09_002C73D0");

/* Seeker: one frame. It hovers and waits until there is a target in its place. Then it comes, 0.8 above the feet of the
   hero, and within 6 it lights a fuse: 180 ticks (scaled) later it blows up, wherever it is. A hit that does not kill
   it throws it, and lights the fuse too. A dead one falls and bursts when it hits the ground.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/002c5990.c, FUN_L09_002c5990. */
void seeker_update(struct Moby *moby) {
    SeekerVars *vars = (SeekerVars *)moby->pvars;
    struct Moby *target;
    Vec4 step;
    s32 mode;
    s32 voice;
    f32 dist;
    f32 z;
    f32 height;
    f32 limit;
    f32 diff;
    VoicePoolRow *slot;

    update_seeker_damage_and_target_r(moby);
    target = vars->target.moby;
    apply_big_head_cheat_r(moby, 0, &vars->size_manip, 2.7f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, &gaspar_camera_pos_r) < 29.0f) {
        set_ground_height_band_r(moby);
        moby->shadow_range = 23;
    }
    mode = gaspar_game_mode;
    if (mode == GAME_MODE_CUTSCENE) {
        return;
    }
    switch (moby->state) {
        case SEEKER_STARTS:
            vars->info.health = 3.0f;
            vars->info.max_health = 3;
            vars->info.weight = 2;
            vars->info.look_height = 6;
            vars->info.look_range = 8;
            if (vars->path == -1) {
                STUB_printf_r(seeker_invalid_bound_path_format, moby->save_id);
                DeleteMoby_r(moby);
                break;
            }
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 0.5f;
            vars->walk.max_step_down = 0.5f;
            vars->walk.radius = truncate_float_to_s32_r(512.0f);
            vars->walk.max_speed = g_frame_time_r * 7.75f;
            moby->state = SEEKER_WAITS;
            if (moby->next_seq != SEEKER_ANIM_WAIT) {
                MobyBlendAnimation_r(moby, SEEKER_ANIM_WAIT, 0, scale_ticks(10));
            }
            vars->voice = -1;
            break;
        case SEEKER_WAITS:
            moby->pos.z += (probe_ground_height(&moby->pos, 0, 0.5f) + 0.5f - moby->pos.z) * 0.1f;
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq_r * DEG(500), g_frame_time_sq_r * DEG(500),
                                     g_frame_time_r * DEG(720));
            /* One time in 19 it plays the second waiting animation. */
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (random_integer_below(19) == 0) {
                    if (moby->next_seq != SEEKER_ANIM_WAIT_2) {
                        MobyBlendAnimation_r(moby, SEEKER_ANIM_WAIT_2, 0, random_int_between(7, 12));
                    }
                } else if (moby->next_seq != SEEKER_ANIM_WAIT) {
                    MobyBlendAnimation_r(moby, SEEKER_ANIM_WAIT, 0, random_int_between(7, 14));
                }
                moby->anim_speed = random_float_between(0.95f, 1.05f);
            }
            if (vars->target.result != LOCK_NONE) {
                if (moby->group != NO_GROUP) {
                    set_group_command(moby->group, COMMAND_ALARM);
                }
                if (vars->voice == -1) {
                    vars->voice = Moby_PlaySound_r(1, 4, moby);
                }
                vars->moves = 1;
                moby->state = SEEKER_COMES;
            }
            break;
        case SEEKER_LIGHTS_FUSE:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->group != NO_GROUP) {
                    set_group_command(moby->group, COMMAND_ALARM);
                }
                vars->moves = 1;
                moby->state = SEEKER_CHASES;
                if (vars->voice == -1) {
                    vars->voice = Moby_PlaySound_r(1, 4, moby);
                }
                if (moby->next_seq != SEEKER_ANIM_CHASE) {
                    MobyBlendAnimation_r(moby, SEEKER_ANIM_CHASE, 0, scale_ticks(10));
                }
                if (vars->fuse_timer == 0) {
                    vars->fuse_timer = scale_ticks(SEEKER_FUSE);
                }
            }
            break;
        case SEEKER_COMES:
        case SEEKER_CHASES:
            z = moby->pos.z;
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq_r * DEG(500), g_frame_time_sq_r * DEG(500),
                                     g_frame_time_r * DEG(720));
            /* It stops within 1.4 of the target, and goes on when that is 1.9 away. */
            dist = vec_distance_xy(&moby->pos, &target->pos);
            if (dist > 1.9f) {
                vars->moves = 1;
            }
            if (dist < 1.4f) {
                vars->moves = 0;
            }
            if (vars->moves != 0) {
                step.f[0] = FastCos(moby->rot.z) * vars->walk.max_speed;
                step.f[1] = FastSin(moby->rot.z) * vars->walk.max_speed;
                step.f[2] = 0.0f;
                diff = g_hero.motion.pos.f[2] + 0.8f - z;
                if (moby->pos.z < g_hero.motion.pos.f[2] + 0.8f) {
                    diff *= 0.1f;
                } else {
                    diff *= 0.05f;
                }
                step.f[2] += diff;
                limit = frame_scale_r * 0.3f;
                if (step.f[2] > limit) {
                    step.f[2] = limit;
                } else {
                    limit = frame_scale_r * -0.3f;
                    if (step.f[2] < limit) {
                        step.f[2] = limit;
                    }
                }
                MoveMobyWithCollision_v(moby, &step, 0, 0.0f, 0.5f, 0.0f);
            } else {
                qzero(&step);
                diff = g_hero.motion.pos.f[2] + 0.2f - z;
                if (moby->pos.z < g_hero.motion.pos.f[2] + 0.2f) {
                    diff *= 0.1f;
                } else {
                    diff *= 0.05f;
                }
                step.f[2] += diff;
                limit = frame_scale_r * 0.3f;
                if (step.f[2] > limit) {
                    step.f[2] = limit;
                } else {
                    limit = frame_scale_r * -0.3f;
                    if (step.f[2] < limit) {
                        step.f[2] = limit;
                    }
                }
                MoveMobyWithCollision_v(moby, &step, 0, 0.0f, 0.5f, 0.0f);
            }
            if (dist < 6.0f && moby->state == SEEKER_COMES) {
                moby->state = SEEKER_LIGHTS_FUSE;
                if (moby->next_seq != SEEKER_ANIM_LIGHT) {
                    MobyBlendAnimation_r(moby, SEEKER_ANIM_LIGHT, 0, scale_ticks(10));
                }
            }
            break;
        case SEEKER_THROWN:
            /* The hit moves it over the ground only. */
            height = moby->pos.z;
            step_moby_motion_r(moby, &vars->knockback.velocity);
            moby->pos.z = height;
            vars->knockback.velocity.f[2] = 0.0f;
            if (FastVecLength_r(&vars->knockback.velocity) < g_frame_time_r * 2.0f) {
                if (vars->voice == -1) {
                    vars->voice = Moby_PlaySound_r(1, 4, moby);
                }
                vars->moves = 1;
                moby->state = SEEKER_CHASES;
                if (vars->fuse_timer == 0) {
                    vars->fuse_timer = scale_ticks(SEEKER_FUSE);
                }
            }
            break;
        case SEEKER_FALLS_DEAD:
            voice = vars->voice;
            if (voice != -1) {
                slot = (VoicePoolRow *)(voice_pool + voice * sizeof(((VoicePoolRow *)0)->before_slot));
                if (slot->owner == moby && slot->state != 0) {
                    Sound_StopSlot(voice);
                }
            }
            vars->voice = -1;
            if (step_moby_motion_r(moby, &vars->knockback.velocity) & (KNOCK_HIT_GROUND | KNOCK_NEVER | KNOCK_LOST)) {
                spawn_small_explosion(moby, &moby->pos, 0, 0.5f, 13.0f);
                DeleteMoby_r(moby);
            }
            break;
        case SEEKER_BLOWS_UP:
            SetDeathBits_r(moby, 0, -1);
            voice = vars->voice;
            if (voice != -1) {
                slot = (VoicePoolRow *)(voice_pool + voice * sizeof(((VoicePoolRow *)0)->before_slot));
                if (slot->owner == moby && slot->state != 0) {
                    Sound_StopSlot(voice);
                }
            }
            vars->voice = -1;
            clear_vector_r(&step);
            spawn_explosion_v(moby, &step, &moby->pos, 10, 2.0f, 1.0f, 4.0f, 2.0f, 9.0f, 1.0f, 15.0f, 3, 16, 0, 0, 0,
                              -1, 0);
            DeleteMoby_r(moby);
            break;
    }
}
extern int truncate_float_to_s32(float);

extern int FindNearestEligibleMoby_r(void *, void *, float, int, int, void *, int) __asm__("func_L00_00260FB0");

extern float g_frame_time_sq_r2 __asm__("D_0015EE70") MACRO_ADDR;
extern float g_frame_time_r2 __asm__("D_0015EE6C") MACRO_ADDR;
extern LevelPath *gaspar_paths[];
extern float seeker_scale_v SDATA(D_L09_00161494);
extern float seeker_knockback_gravity_scale_v SDATA(D_L09_00161480);
extern float seeker_hurt_knockback_xy_scale_v SDATA(D_L09_00161488);
extern float seeker_fatal_knockback_xy_scale_v SDATA(D_L09_00161490);
extern float seeker_fatal_knockback_z_scale_v SDATA(D_L09_0016148C);

/* The part of the seeker's frame that is the same in all states: it burns its fuse and flashes with it, takes hits, and
   one frame in four looks for a target. It looks 12 far and only in its place. For 180 to 240 ticks after an alarm of
   its group, or when a Taunter calls it, it sees the hero anywhere, and a Decoy or a chicken within 24. KEPT: `target`
   and `none` are set in each branch. */
void update_seeker_damage_and_target(Moby *m) {
    char push[16];
    int hit_result;
    float damage;
    float yaw;
    float dead_yaw;
    SeekerVars *d;
    HitMessage *hit;
    int response;
    int result;
    int none;

    d = (SeekerVars *)m->pvars;
    if (m->state == SEEKER_STARTS) {
        return;
    }
    m->scale = m->scale + ((m->pclass->scale * seeker_scale_v) - m->scale) * 0.1f;
    if (fast_dec_timer(&d->fuse_timer) == 2) {
        m->state = SEEKER_BLOWS_UP;
        return;
    }
    if (d->fuse_timer == scale_ticks(10) || d->fuse_timer == scale_ticks(20) || d->fuse_timer == scale_ticks(40) ||
        d->fuse_timer == scale_ticks(60) || d->fuse_timer == scale_ticks(120) ||
        d->fuse_timer == scale_ticks(SEEKER_FUSE - 1)) {
        d->color_fade.color[0] = 240;
        StartColorFade(m, &d->color_fade);
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &d->info.health, 0, &hit_result, &damage, 0, 4);
    if (hit_result != HIT_RESULT_NONE && m->state != SEEKER_FALLS_DEAD) {
        d->info.health = d->info.health - damage;
        if (d->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        d->knockback.radius = truncate_float_to_s32(512.0f);
        d->knockback.gravity = seeker_knockback_gravity_scale_v * g_frame_time_sq_r2;
        d->knockback.drag = g_frame_time_sq_r2 * 30.0f;
        d->knockback.height = 0.0f;
        d->knockback.flags = 1; /* not known what this does */
        d->knockback.unk_3D = 0;
        Moby_PlaySound(8, 0, m);

        switch (response) {
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                d->color_fade.color[0] = 250;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                d->knockback.top_anim_time = 3.0f;
                d->knockback.land_anim_time = 6.0f;
                d->knockback.speed = seeker_hurt_knockback_xy_scale_v * g_frame_time_r2;
                d->knockback.rise_speed = 0.0f;
                yaw = fast_atan2(m->pos.x - ((Moby *)hit->source)->pos.x, m->pos.y - ((Moby *)hit->source)->pos.y);
                *(VecQuad *)push = hit->push.q;
                split_hit_push(push, &yaw, &d->knockback.speed, &d->knockback.rise_speed);
                InitKnockback(m, &d->knockback, yaw, 4, 1, 0);
                m->state = SEEKER_THROWN;
                if (m->group != NO_GROUP) {
                    set_group_command(m->group, COMMAND_ALARM);
                }
                d->color_fade.color[0] = 120;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                m->flags &= ~MOBY_IS_TARGET;
                d->knockback.gravity = seeker_knockback_gravity_scale_v * g_frame_time_sq_r2;
                d->knockback.speed = seeker_fatal_knockback_xy_scale_v * g_frame_time_r2;
                d->knockback.rise_speed = seeker_fatal_knockback_z_scale_v * g_frame_time_r2;
                d->knockback.top_anim_time = 14.0f;
                d->knockback.land_anim_time = 28.0f;
                dead_yaw = fast_atan2(m->pos.x - ((Moby *)hit->source)->pos.x, m->pos.y - ((Moby *)hit->source)->pos.y);
                *(VecQuad *)push = hit->push.q;
                split_hit_push(push, &dead_yaw, &d->knockback.speed, &d->knockback.rise_speed);
                InitKnockback(m, &d->knockback, dead_yaw, 4, 1, 0);
                SetDeathBits(m, 0, -1);
                m->state = SEEKER_FALLS_DEAD;
                d->color_fade.color[0] = 240;
                break;
            case HIT_NOTHING:
            case HIT_IGNORED:
            default:
                break;
        }
        StartColorFade(m, &d->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &d->color_fade);
    if (d->info.taunter != 0 || m->command == COMMAND_ALARM) {
        d->alarm_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        d->info.taunter = 0;
        m->command = 0;
    }
    fast_dec_timer(&d->alarm_timer);
    if (random_integer_below(4) == 0) {
        TargetLock *target;
        if (d->alarm_timer != 0) {
            d->range = 24.0f;
            target = &d->target;
            result = FindNearestTargetMoby(m, target, 24.0f);
            none = LOCK_NONE;
        } else {
            LevelPath *place;
            d->range = 12.0f;
            place = gaspar_paths[d->path];
            target = &d->target;
            result = FindNearestEligibleMoby_r(m, target, 12.0f, 0, 0, place->points, place->count);
            none = LOCK_NONE;
        }
        if (result != none && d->alarm_timer == 0) {
            /* The search finds the hero at any distance. More than 3 above or below is no good.
               */
            if (d->range < vec_distance_xy(&m->pos, target)) {
                d->target.result = none;
            } else if (3.0f < absolute_float(m->pos.z - d->target.pos.f[2])) {
                d->target.result = none;
            }
        }
    } else {
        Moby *q = d->target.moby;
        if (q != 0 && MOBY_IS_THERE(q)) {
            qcopy(&d->target, &q->pos);
        } else {
            d->target.moby = 0;
            d->target.result = LOCK_NONE;
        }
    }
    if (d->target.moby == 0) {
        d->target.moby = *(Moby **)&g_hero.moby;
    }
}

/* ---- Chomper ---- */

/* Moby.pvars of the chomper */
typedef struct ChomperVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20: hurt_timer counts down after a hit */
    SuckRecord suck; /* 0x60 */
    ColorFade color_fade; /* 0x110 */
    Knockback knockback; /* 0x120 */
    MobyWalk walk; /* 0x180 */
    Vec4A home; /* 0x1D0: where it was placed */
    u8 pad1E0[16];
    f32 turn_velocity; /* 0x1F0 */
    f32 side_angle; /* 0x1F4: it runs this much beside the way to its goal, now left, now right */
    f32 side_degrees; /* 0x1F8 */
    f32 range; /* 0x1FC: how far it looks for a Decoy or a chicken, and how far from home it goes */
    u8 pad200[4];
    f32 max_speed; /* 0x204: per second */
    s32 unk_208; /* 0x208: a timer that nothing here reads */
    u8 pad20C[4];
    s32 side_timer; /* 0x210: until it changes the side */
    s16 taunt_timer; /* 0x214: while it runs, it looks further */
    s16 leash; /* 0x216: CHOMPER_RUNS_OUT ends so far from `anchor` */
    Moby *anchor; /* 0x218 */
    s32 path; /* 0x21C: the way through its place, in the paths of the level, -1 none */
    u8 pad220[4];
    s32 think_timer; /* 0x224: after it gave up, until it may chase again */
    s32 only_for_giant; /* 0x228: it is there only for Giant Clank */
    u8 pad22C[4];
    Manip size_manip; /* 0x230 */
} ChomperVars;

/* Moby.state of the chomper */
enum ChomperState {
    CHOMPER_STARTS = 0,
    CHOMPER_WAITS = 1,
    CHOMPER_NOTICES = 2, /* the target is near: it turns to it. 8, 10 and 11 do the same */
    CHOMPER_CHASES = 3,
    CHOMPER_BITES = 4,
    CHOMPER_GOES_HOME = 5,
    CHOMPER_THROWN = 6, /* by a hit */
    CHOMPER_SUCKED = 7, /* the Suck Cannon has it */
    CHOMPER_NOTICES_8 = 8,
    CHOMPER_GETS_UP = 9,
    CHOMPER_NOTICES_10 = 10,
    CHOMPER_NOTICES_11 = 11,
    CHOMPER_BLOCKED = 12, /* it cannot get home, and stands there */
    CHOMPER_RUNS_OUT = 13, /* straight on, until it is far enough from `anchor` */
    CHOMPER_DEAD = 99 /* thrown by the last hit */
};

/* Animations of the chomper */
enum ChomperAnim {
    CHOMPER_ANIM_RUN = 0,
    CHOMPER_ANIM_BITE = 1,
    CHOMPER_ANIM_WAIT = 2,
    CHOMPER_ANIM_GET_UP = 3,
    CHOMPER_ANIM_NOTICE = 4,
    CHOMPER_ANIM_DIE = 5,
    CHOMPER_ANIM_THROWN = 6
};

#define CHOMPER_BITE_FRAME 13.0f /* of CHOMPER_ANIM_BITE: here it hits */
#define CHOMPER_RANGE 12.0f /* ChomperVars.range */
#define CHOMPER_TAUNTED_RANGE 20.0f

/* Starts an animation unless it plays already. Each one blends in for 10 to 13 ticks, by chance. */
#define CHOMPER_PLAY(anim)     \
    if (m->next_seq != (anim)) \
    MobyBlendAnimation(m, anim, 0, scale_ticks(random_int_between(10, 13)))

extern float gaspar_camera_pos_r2[] __asm__("D_L09_00166FC0");
extern Moby *gaspar_updated_mobys MACRO_ADDR;
extern float chomper_hit_rise_v SDATA(D_L09_00161948);
extern float chomper_hit_speed_v SDATA(D_L09_0016194C);
extern unsigned char chomper_suck_anims_v SDATA(D_L09_00161958);

/* KEPT: here with the float first. */
extern void apply_big_head_cheat_v(float, Moby *, int, void *) __asm__("func_L00_00264B40");


extern void MobySpringTurn_v(Moby *, float, void *, float, float, float) __asm__("func_L00_002592B0");


/* Chomper: one frame. It waits at home until a target comes near, turns to it, and runs after it in curves; near
   enough, it bites. It goes home when the target is too far from there or cannot be reached. It tells its group when it
   chases. The Pyrocitor and the Tesla Claw hurt it once in 60 ticks, for 1. Only hits count while the hero is 40 away;
   nearer than that it always notices them, if they are less than 8 higher or lower. */
void chomper_update_l09(Moby *m) {
    Vec4A previous;
    TargetLock lock;
    Vec4A step;
    Vec4A goal;
    Vec4A away;
    int hit_result;
    float damage;
    ChomperVars *d = (ChomperVars *)m->pvars;
    int found = LOCK_NONE;
    int expired;
    float ground;

    if (m->state != CHOMPER_DEAD && m->state != CHOMPER_SUCKED) {
        HitMessage *hit;
        damage = 0.0f;
        /* BUG (assumed): `lock` is set only further down, so a hit throws it away from whatever is in that memory. */
        hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
        ComputeHitResponse(m, hit, &d->info.health, 0, &hit_result, &damage, 0, 4);
        FastDecTimer(&d->info.hurt_timer);
        if (d->info.hurt_timer < scale_ticks(45) && hit != 0) {
            if ((unsigned short)(((Moby *)hit->source)->oclass - MOBY_CLASS_PYROCITOR) <=
                MOBY_CLASS_TESLA_CLAW - MOBY_CLASS_PYROCITOR) {
                if (d->info.hurt_timer != 0)
                    hit->damage = 0.0f;
                else
                    hit->damage = 1.0f;
            }
            if (m->group != NO_GROUP)
                set_group_command(m->group, COMMAND_ALARM);
            if (hit->damage != 0.0f) {
                float health = d->info.health - hit->damage;
                float speed = chomper_hit_speed_v * g_frame_time_r2;
                float rise_speed = chomper_hit_rise_v * g_frame_time_r2;
                d->knockback.flags = 9;
                d->knockback.gravity = 0.008f;
                d->knockback.drag = 0.0005f;
                d->info.health = health;
                d->knockback.speed = speed;
                d->knockback.rise_speed = rise_speed;
                d->knockback.unk_3D = 0;
                if (health <= 0.0f) {
                    float dead_speed = g_frame_time_r2 * 8.0f;
                    float dead_rise_speed = g_frame_time_r2 * 10.0f;
                    m->flags &= ~MOBY_IS_TARGET;
                    d->knockback.speed = dead_speed;
                    d->knockback.rise_speed = dead_rise_speed;
                    if ((unsigned short)hit->source_class == MOBY_CLASS_WALLOPER) {
                        d->knockback.speed = dead_speed * 1.35f;
                        d->knockback.rise_speed = dead_rise_speed * 1.35f;
                    }
                    InitKnockback(m, &d->knockback, fast_atan2(m->pos.x - lock.pos.f[0], m->pos.y - lock.pos.f[1]),
                                  CHOMPER_ANIM_DIE, 1, 0);
                    d->knockback.top_anim_time = 11.0f;
                    d->knockback.land_anim_time = 18.0f;
                    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK)
                        SetDeathBits(m, 512, -1);
                    else
                        SetDeathBits(m, 0, -1);
                    m->collision = 0;
                    m->state = CHOMPER_DEAD;
                    d->color_fade.color[0] = 120;
                    StartColorFade(m, &d->color_fade);
                } else {
                    if ((unsigned short)hit->source_class == MOBY_CLASS_WALLOPER) {
                        d->knockback.speed = speed * 1.35f;
                        d->knockback.rise_speed = rise_speed * 1.35f;
                    }
                    InitKnockback(m, &d->knockback, fast_atan2(m->pos.x - lock.pos.f[0], m->pos.y - lock.pos.f[1]),
                                  CHOMPER_ANIM_THROWN, 1, 0);
                    d->knockback.top_anim_time = 5.0f;
                    d->knockback.land_anim_time = 10.0f;
                    m->state = CHOMPER_THROWN;
                    d->color_fade.color[0] = 250;
                    d->info.hurt_timer = scale_ticks(60);
                    StartColorFade(m, &d->color_fade);
                }
            }
        }
        m->hit_slot = MOBY_NO_HIT;
        apply_big_head_cheat_v(2.1f, m, 0, &d->size_manip);
        if (m->visible != 0 && fast_vec_dist(&m->pos, gaspar_camera_pos_r2) < 38.0f) {
            set_ground_height_band(m);
            m->shadow_range = 30;
        }
        if (vec_distance_xy(&m->pos, &g_hero.motion.pos) > 40.0f)
            return;
        if (d->only_for_giant != 0) {
            if (g_hero.vehicle_mode != HERO_AS_GIANT_CLANK) {
                m->update_dist = 255;
                m->collision = 0;
                m->flags = (m->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF ^ MOBY_IS_TARGET);
                return;
            }
            m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            m->collision = *(int *)&m->pclass->collision;
            m->update_dist = 64;
            m->flags |= MOBY_IS_TARGET;
        }
        if (d->info.taunter != 0)
            d->taunt_timer = scale_ticks(240);
        d->info.taunter = 0;
        fast_dec_timer(&d->unk_208);
        if (FastDecTimer(&d->taunt_timer))
            d->range = CHOMPER_RANGE;
        else
            d->range = CHOMPER_TAUNTED_RANGE;
        found = FindNearestTargetMoby(m, &lock, d->range);
    }
    qcopy(&previous, &m->pos);
    expired = fast_dec_timer(&d->think_timer) != 0;
    ground = -1.0f;
    switch (m->state) {
        case CHOMPER_STARTS:
            qcopy(&d->home, &m->pos);
            m->state = CHOMPER_WAITS;
            d->info.wrench_sound = 0;
            d->info.health = 1.0f;
            d->info.max_health = 1;
            d->info.look_height = 2;
            d->info.look_range = 8;
            d->taunt_timer = 0;
            d->unk_208 = 0;
            MoveCtl_Init(&d->walk);
            d->walk.radius = 909;
            d->walk.max_step_down = d->walk.max_step_up = 2.0f;
            d->walk.max_speed = d->max_speed * g_frame_time_r2;
            if (rand() & 1)
                m->flags |= MOBY_MIRRORED;
            d->suck.anims = &chomper_suck_anims_v;
            CHOMPER_PLAY(CHOMPER_ANIM_WAIT);
            ground = m->pos.z = probe_ground_height(&m->pos, 0, 0.5f);
            break;
        case CHOMPER_WAITS:
            FastVecSub(&step, &lock, &m->pos);
            if ((found < LOCK_NONE || FastVecLength(&step) < d->range + 4.0f) &&
                absolute_float(m->pos.z - lock.pos.f[2]) < 8.0f && !random_integer_below(19)) {
                m->state = CHOMPER_NOTICES;
                CHOMPER_PLAY(CHOMPER_ANIM_NOTICE);
            } else if (m->command == COMMAND_ALARM && !random_integer_below(19)) {
                if (random_integer_below(256) & 1)
                    d->side_degrees = -d->side_degrees;
                d->side_angle = d->side_degrees * DEG_TO_RAD;
                d->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
                m->command = 0;
            }
            break;
        case CHOMPER_NOTICES:
        case CHOMPER_NOTICES_8:
        case CHOMPER_NOTICES_10:
        case CHOMPER_NOTICES_11:
            MobySpringTurn_v(m, fast_atan2(lock.pos.f[0] - m->pos.x, lock.pos.f[1] - m->pos.y), &d->turn_velocity,
                             0.02f, 0.3f, 0.1f);
            FastVecSub(&step, &lock, &m->pos);
            if ((found < LOCK_NONE || FastVecLength(&step) < d->range) &&
                absolute_float(m->pos.z - lock.pos.f[2]) < 8.0f && !random_integer_below(19)) {
                if (m->group != NO_GROUP)
                    set_group_command(m->group, COMMAND_ALARM);
                if (random_integer_below(256) & 1)
                    d->side_degrees = -d->side_degrees;
                d->side_angle = d->side_degrees * DEG_TO_RAD;
                d->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
                m->command = 0;
            } else if (m->command == COMMAND_ALARM && !random_integer_below(19)) {
                if (random_integer_below(256) & 1)
                    d->side_degrees = -d->side_degrees;
                d->side_angle = d->side_degrees * DEG_TO_RAD;
                d->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
                m->command = 0;
            }
            if (m->next_seq == CHOMPER_ANIM_NOTICE && (m->anim_flags & MOBY_ANIM_LOOPED))
                MobyBlendAnimation(m, CHOMPER_ANIM_WAIT, 0, scale_ticks(random_int_between(10, 13)));
            break;
        case CHOMPER_CHASES: {
            int flags;
            float steep;
            steep = absolute_float(m->pos.z - lock.pos.f[2]);
            steep /= vec_distance_xy(&m->pos, &lock);
            if (d->path != -1)
                select_list_point_toward_target(m, gaspar_paths[d->path], &lock, &goal);
            else
                qcopy(&goal, &lock);
            MobySpringTurn_v(m, fast_atan2(goal.x - m->pos.x, goal.y - m->pos.y) + d->side_angle, &d->turn_velocity,
                             0.05f, 0.3f, 0.2f);
            step.x = 2.0f * FastCos(m->rot.z);
            step.y = 2.0f * FastSin(m->rot.z);
            step.z = 0.0f;
            FastVecAdd(&goal, &m->pos, &step);
            flags = MobySteerToward(m, &d->walk, &goal, &step, 1.0f);
            if (fast_dec_timer(&d->side_timer)) {
                d->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                d->side_angle = -d->side_angle;
            }
            FastVecSub(&away, &lock, &d->home);
            if ((flags & WALK_ARRIVED) || (vec_distance_xy(&m->pos, &lock) < 1.5f && !(flags & WALK_BLOCKED))) {
                m->state = CHOMPER_BITES;
                CHOMPER_PLAY(CHOMPER_ANIM_BITE);
            } else if (d->walk.speed < g_frame_time_r2 || 1.0f < steep || (flags & WALK_BLOCKED)) {
                d->think_timer = scale_ticks(50);
                m->state = CHOMPER_GOES_HOME;
            } else if (FastVecLength(&away) < d->range + 4.0f && absolute_float(m->pos.z - lock.pos.f[2]) < 8.0f) {
                if (m->group != NO_GROUP)
                    set_group_command(m->group, COMMAND_ALARM);
            } else if (m->command != COMMAND_ALARM) {
                m->state = CHOMPER_GOES_HOME;
            }
            m->command = 0;
            break;
        }
        case CHOMPER_BITES:
            MobySpringTurn_v(m, fast_atan2(lock.pos.f[0] - m->pos.x, lock.pos.f[1] - m->pos.y), &d->turn_velocity,
                             0.05f, 0.3f, 0.2f);
            if (m->seq == m->next_seq && get_moby_anim_frame(m) == CHOMPER_BITE_FRAME &&
                absolute_float(m->pos.z - lock.pos.f[2]) < 0.5f && vec_distance_xy(&m->pos, &lock) < 2.0f &&
                FastDiffRots(fast_atan2(lock.pos.f[0] - m->pos.x, lock.pos.f[1] - m->pos.y), m->rot.z) < DEG(15)) {
                step.x = FastCos(m->rot.z) * 0.2f;
                step.y = FastSin(m->rot.z) * 0.2f;
                step.z = 0.0f;
                qcopy(&goal, &lock);
                goal.z += 0.75f;
                PostHitMessage(lock.moby, m, HIT_HURTS_HERO, &goal, &step, 1.0f);
            }
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && vec_distance_xy(&m->pos, &lock) > 1.5f) {
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
            }
            ground = probe_ground_height(&m->pos, 0, 0.5f);
            d->walk.fall_speed = d->walk.fall_speed - g_frame_time_sq_r2 * 9.8f;
            m->pos.z = m->pos.z + d->walk.fall_speed;
            if (m->pos.z < ground) {
                d->walk.fall_speed = 0.0f;
                m->pos.z = ground;
            }
            break;
        case CHOMPER_GOES_HOME: {
            int flags;
            if (d->path != -1)
                select_list_point_toward_target(m, gaspar_paths[d->path], &d->home, &goal);
            else
                qcopy(&goal, &d->home);
            MobySpringTurn_v(m, fast_atan2(goal.x - m->pos.x, goal.y - m->pos.y), &d->turn_velocity, 0.02f, 0.3f, 0.1f);
            step.x = 2.0f * FastCos(m->rot.z);
            step.y = 2.0f * FastSin(m->rot.z);
            step.z = 0.0f;
            FastVecAdd(&goal, &m->pos, &step);
            flags = MobySteerToward(m, &d->walk, &goal, &step, 1.0f);
            if (vec_distance_xy(&m->pos, &d->home) < 2.0f) {
                m->state = CHOMPER_WAITS;
                CHOMPER_PLAY(CHOMPER_ANIM_WAIT);
            }
            FastVecSub(&away, &lock, &d->home);
            if (expired && FastVecLength(&away) < d->range) {
                if (m->group != NO_GROUP)
                    set_group_command(m->group, COMMAND_ALARM);
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
            } else if (expired && m->command == COMMAND_ALARM) {
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
            } else if (flags & WALK_BLOCKED) {
                m->pos.x = previous.x;
                m->pos.y = previous.y;
                m->state = CHOMPER_BLOCKED;
                CHOMPER_PLAY(CHOMPER_ANIM_NOTICE);
            }
            m->command = 0;
            break;
        }
        case CHOMPER_THROWN:
            if (step_moby_motion(m, &d->knockback) & KNOCK_HIT_GROUND) {
                m->state = CHOMPER_GETS_UP;
                CHOMPER_PLAY(CHOMPER_ANIM_GET_UP);
                return;
            }
            if (m->pos.z < 0.0f) {
                DeleteMoby(m);
                return;
            }
            break;
        case CHOMPER_SUCKED:
            if (CarriedMobyUpdate(m, &d->knockback)) {
                m->state = CHOMPER_WAITS;
                if (m->next_seq != CHOMPER_ANIM_WAIT)
                    MobyBlendAnimation(m, CHOMPER_ANIM_WAIT, 0, 0);
                d->suck.state = SUCK_FREE;
            }
            break;
        case CHOMPER_GETS_UP:
            if (get_moby_anim_frame(m) > 29.0f) {
                m->state = CHOMPER_CHASES;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
                return;
            }
            break;
        case CHOMPER_DEAD:
            if (step_moby_motion(m, &d->knockback) & KNOCK_ANIM_ENDED) {
                clear_vector(&step);
                spawn_small_explosion(m, &m->pos, 6, 0.5f, 13.0f);
                DeleteMoby(m);
                return;
            }
            if (m->pos.z < 0.0f) {
                DeleteMoby(m);
                return;
            }
            break;
        case CHOMPER_BLOCKED: {
            int flags;
            float steep;
            steep = absolute_float(m->pos.z - lock.pos.f[2]);
            steep /= vec_distance_xy(&m->pos, &lock);
            if (d->path != -1)
                select_list_point_toward_target(m, gaspar_paths[d->path], &d->home, &goal);
            else
                qcopy(&goal, &d->home);
            MobySpringTurn_v(m, fast_atan2(goal.x - m->pos.x, goal.y - m->pos.y), &d->turn_velocity, 0.05f, 0.3f, 0.2f);
            step.x = 2.0f * FastCos(m->rot.z);
            step.y = 2.0f * FastSin(m->rot.z);
            step.z = 0.0f;
            FastVecAdd(&goal, &m->pos, &step);
            flags = MobySteerToward(m, &d->walk, &goal, &step, 1.0f);
            FastVecSub(&away, &lock, &d->home);
            if ((flags & WALK_ARRIVED) || (vec_distance_xy(&m->pos, &lock) < 1.5f && steep <= 1.0f)) {
                m->state = CHOMPER_BITES;
                CHOMPER_PLAY(CHOMPER_ANIM_BITE);
            } else if (steep <= 1.0f && !(flags & WALK_BLOCKED)) {
                m->state = CHOMPER_GOES_HOME;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
            } else if ((flags & WALK_BLOCKED) && expired) {
                m->state = CHOMPER_WAITS;
                CHOMPER_PLAY(CHOMPER_ANIM_WAIT);
            } else if (m->anim_flags & MOBY_ANIM_LOOPED) {
                int a;
                random_integer_below(4); /* its number is not used */
                a = random_integer_below(4) ? CHOMPER_ANIM_WAIT : CHOMPER_ANIM_NOTICE;
                MobyBlendAnimation(m, a, 0, scale_ticks(random_int_between(10, 13)));
            }
            m->command = 0;
            break;
        }
        case CHOMPER_RUNS_OUT: {
            Moby *o;
            if (m->seq != CHOMPER_ANIM_RUN && m->next_seq != CHOMPER_ANIM_RUN)
                MobyBlendAnimation(m, CHOMPER_ANIM_RUN, 0, scale_ticks(random_int_between(10, 13)));
            step.x = FastCos(m->rot.z) * (d->max_speed * g_frame_time_r2);
            step.y = FastSin(m->rot.z) * (d->max_speed * g_frame_time_r2);
            step.z = 0.0f;
            FastVecAdd(&goal, &m->pos, &step);
            for (o = gaspar_updated_mobys; o != 0; o = o->next) {
                if (o != m && (signed char)o->state >= 0 &&
                    (o->oclass == MOBY_CLASS_RATCHET || o->oclass == MOBY_CLASS_CHOMPER_193)) {
                    /* It turns away from the hero and from other chompers, and keeps 2 away from them. */
                    if (vec_distance_xy(&goal, &o->pos) < 2.0f) {
                        float z = m->pos.z;
                        float a = fast_atan2(o->pos.x - m->pos.x, o->pos.y - m->pos.y);
                        float dl = FastSubRots(m->rot.z, a);
                        float t = g_frame_time_r2 * DEG(90);
                        if (!(dl > 0.0f))
                            t = -t;
                        m->rot.z = FastAddRots(m->rot.z, t);
                        FastVecSub(&goal, &m->pos, &o->pos);
                        vec_scale_to_length(&goal, &goal, 2.0f);
                        FastVecAdd(&goal, &goal, &o->pos);
                        goal.z = z;
                    }
                }
            }
            qcopy(&m->pos, &goal);
            ground = probe_ground_height(&m->pos, 0, 0.5f);
            d->walk.fall_speed = d->walk.fall_speed - g_frame_time_sq_r2 * 9.8f;
            m->pos.z = m->pos.z + d->walk.fall_speed;
            if (m->pos.z < ground) {
                d->walk.fall_speed = 0.0f;
                m->pos.z = ground;
            }
            if (d->anchor == 0 || vec_distance_xy(&m->pos, &d->anchor->pos) > IntToFloat(d->leash)) {
                m->state = CHOMPER_GOES_HOME;
                CHOMPER_PLAY(CHOMPER_ANIM_RUN);
            }
            m->command = 0;
            break;
        }
    }
    if (ground == -1.0f)
        ground = probe_ground_height(&m->pos, 0, 0.5f);
    if (ground != 0.0f && m->pos.z - ground < 0.1f && CollType() == GROUND_BURNING) {
        spawn_small_explosion(m, &m->pos, 6, 0.5f, 13.0f);
        DeleteMoby(m);
        return;
    }
    StepColorFade(m, &d->color_fade);
}

/* ---- Shot of a turret ---- */

/* Moby.pvars of the shot */
typedef struct TurretShotVars {
    Vec4 velocity; /* 0x00: per frame */
    f32 spin; /* 0x10: random, not used here */
    s32 unk_14; /* 0x14 only set to 0 */
    void *owner; /* 0x18: what fired it; it does not hit that */
    s16 life; /* 0x1C: frames left */
    s16 life_max; /* 0x1E */
    f32 hero_distance; /* 0x20: a frame ago */
    s32 came_nearer; /* 0x24: 1: it has come nearer to the hero */
    s32 passed; /* 0x28: 1: it played the sound of flying past */
} TurretShotVars;

#define SHOT_SPARKS 5

extern Vec4 hero_pos;

extern f32 fast_vec_dist_r2(Vec4 *, Vec4 *) __asm__("func_001F9D10");
extern u8 *spawn_glow_on_moby_particle_v(f32, struct Moby *, u32, s32, s32) __asm__("func_L00_0026E940");

/* Makes a shot with its place, its velocity per frame and its life in frames, and two lights on it. 0: no room.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/00307ba8.c, FUN_L09_00307ba8. */
struct Moby *spawn_turret_shot(void *owner, Vec4 *pos, Vec4 *vel, s32 life) {
    Vec4 p;
    Vec4 v;
    Vec4 *pp = &p;
    Vec4 *vp = &v;
    struct Moby *m;
    TurretShotVars *vars;
    f32 max_spin;
    s32 glow_life;

    p.q = pos->q;
    v.q = vel->q;
    m = CreateMoby(MOBY_CLASS_TURRET_SHOT);
    if (m != 0) {
        vars = (TurretShotVars *)m->pvars;
        vars->owner = owner;
        m->rot.x = 0.0f;
        m->scale *= 4.0f;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->rot.y = -fast_atan2(vector_length_xy(vp), vp->f[2]);
        m->rot.z = fast_atan2(v.f[0], vp->f[1]);
        qcopy(&m->pos, pp);
        qcopy(&vars->velocity, vp);
        max_spin = g_frame_time_r * DEG(90);
        vars->spin = random_float_between(-max_spin, max_spin);
        vars->unk_14 = 0;
        vars->life = life;
        vars->life_max = life;
        vars->hero_distance = fast_vec_dist_r2((Vec4 *)&m->pos, &hero_pos);
        vars->came_nearer = 0;
        vars->passed = 0;
        glow_life = life * 5 / 4; /* until the end of SHOT_FADES */
        m->flags |= MOBY_FADES;
        m->alpha = 64;
        spawn_glow_on_moby_particle_v(400000.0f, m, 0x2F7F4F4F, glow_life, -1);
        spawn_glow_on_moby_particle_v(160000.0f, m, 0x4F7F7F7F, glow_life, -1);
        moby_build_matrix(m);
    }
    return m;
}
extern Vec4 gaspar_camera_pos_r3 __asm__("D_L09_00166FC0");
extern Vec4 gaspar_coll_hit_point;
extern u8 gaspar_coll_hit_normal[];

extern s32 Moby_PlaySound_r3(s32, s32, void *) __asm__("func_0022ED80");
extern void DeleteMoby_r2(struct Moby *) __asm__("func_0020D678");
extern s32 FastDecTimer_r(s16 *) __asm__("func_001F9938");
extern s32 coll_line_r(void *, void *, s32, void *, HitInfo *) __asm__("func_L00_001EFFF0");

extern void spawn_explosion_r(void *, void *, void *, f32, f32, s32, s32, s32, f32, f32, f32, s32, f32, f32, s32, s32,
                              s32, s32) __asm__("func_L00_0025F4A8");

/* Moby.command of the shot */
enum TurretShotCommand { SHOT_HARMS = 0, SHOT_FADES = 1 };

/* Shot of a turret: one frame. It flies straight and makes a sound when it goes past the hero within 3. It stops at the
   edge of the level, or when it hits something. For the first part of its life that hit does harm and makes sparks;
   when its time is over it flies on for a quarter of that time, and then a hit is only a flash.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/00307ba8.c, FUN_L09_00307d68. */
void turret_shot_update(struct Moby *m) {
    Vec4 old;
    HitInfo info;
    Vec4 spark;
    Vec4 back;
    TurretShotVars *vars = (TurretShotVars *)m->pvars;
    HitInfo *hit;
    f32 distance;
    s32 i;

    distance = fast_vec_dist(&m->pos, &hero_pos);
    qcopy(&old, &m->pos);
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    if (vars->passed == 0 && vars->came_nearer != 0 && vars->hero_distance < distance && distance < 3.0f) {
        Moby_PlaySound_r3(0, 0, m);
        vars->passed = 1;
    }
    if (distance < vars->hero_distance)
        vars->came_nearer = 1;
    vars->hero_distance = distance;
    if (m->pos.x < 2.0f || 1021.0f < m->pos.x || m->pos.y < 2.0f || 1021.0f < m->pos.y || m->pos.z < 2.0f ||
        1021.0f < m->pos.z || 255.0f < vec_distance_xy(&m->pos, &gaspar_camera_pos_r3)) {
        DeleteMoby_r2(m);
        return;
    }

    hit = 0;
    if (m->command == SHOT_HARMS) {
        info.flags = HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_FROM_GUN | HIT_HURTS_HERO;
        info.damage = 3.0f;
        info.source = m;
        info.has_push = 1;
        qcopy(&info.push, &vars->velocity);
        FastVecSub(&info.push, &m->pos, &hero_pos);
        vec_set_length_xy(&info.push, &info.push, 1.0f);
        hit = &info;
        info.push.f[2] = 1.0f;
        info.push.f[3] = HIT_PUSH_MARK;
        info.kind = HIT_KIND_SHOT;
        info.strength = 3;
        info.source_class = m->oclass;
    }
    if (FastDecTimer_r(&vars->life) && m->command == SHOT_HARMS) {
        m->command = SHOT_FADES;
        vars->life = vars->life_max / 4;
    } else if (vars->life <= 0 && m->command != SHOT_HARMS) {
        DeleteMoby_r2(m);
        return;
    }
    if (coll_line_r(&old, &m->pos, 0, vars->owner, hit) == 0)
        return;

    qcopy(&m->pos, &gaspar_coll_hit_point);
    if (m->command == SHOT_HARMS) {
        for (i = 0; i < SHOT_SPARKS; i++) {
            /* A random way, half as fast as the shot, added to the way it bounces off. */
            back.q = 0;
            back.f[0] = random_float_between(-1.0f, 1.0f);
            back.f[1] = random_float_between(-1.0f, 1.0f);
            back.f[2] = random_float_between(-1.0f, 1.0f);
            spark.q = back.q;
            reflect_vector(&back, vars, gaspar_coll_hit_normal);
            vec_scale_to_length(&spark, &spark, FastVecLength(&back) * 0.5f);
            FastVecAdd(&spark, &back, &spark);
            vec_scale_to_length(&spark, &spark, random_float_between(g_frame_time_r * 3.0f, g_frame_time_r * 6.0f));
            spawn_fading_particle(&m->pos, &spark, 0x7F2F4F6F, random_int_between(scale_ticks(10), scale_ticks(15)),
                                  60000.0f);
        }
    }
    spawn_explosion_r(m, vars, 0, 0.0f, 0.0f, 4, 3, 6, 1.1f, 0.6f, 1.0f, -1, 0.9f, 0.0f, 0, 1, -1, 0);
    coll_sphere_mobys(1.1f, &m->pos, COLL_BOTH_SIDES, m, hit);
    DeleteMoby_r2(m);
}


extern void STUB_printf_r2(char *, s32, s32) __asm__("func_001E9730");
extern char gaspar_spawner_no_respawn_moby_fmt[];
extern s32 gaspar_frame_count MACRO_ADDR;


/* ---- Spawner ---- */

#define SPAWNER_CHILDREN 20
#define SPAWNER_PLACES 4

/* Moby.pvars of the spawner */
struct SpawnerVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    u8 explosion_pos[16]; /* 0x70: goes to spawn_explosion as the way it blows (assumed) */
    f32 range; /* 0x80: how far it looks for a Decoy or a chicken; it sees the hero at any distance */
    s32 safe_cuboid; /* 0x84: meant as a box in which it sees no target, -1 none; see spawner_1885_update */
    s32 path; /* 0x88: the edge of the place where it sees targets, -1 none */
    s16 egg_ticks; /* 0x8C: between two eggs */
    s16 egg_timer; /* 0x8E */
    u8 max_count; /* 0x90 */
    u8 count; /* 0x91: eggs, and enemies out of them */
    u8 near_hero; /* 0x92: of its places it takes the one nearest to the hero, not a random one */
    u8 child_grows; /* 0x93: the enemy is small when it comes out, and grows */
    s32 group; /* 0x94: the enemies that it throws */
    u8 pad_98[8];
    s32 places[SPAWNER_PLACES]; /* 0xA0: cuboids of the level where the eggs land, -1 none */
    Moby *eggs[SPAWNER_CHILDREN]; /* 0xB0 */
    TargetLock target; /* 0x100 */
};

/* Moby.state of the spawner */
enum SpawnerState { SPAWNER_STARTS = 0, SPAWNER_THROWS = 1, SPAWNER_BREAKS = 2 };

/* Moby.pvars of the egg */
struct SpawnerEggVars {
    Vec4 velocity; /* 0x00: per frame */
    Moby *owner; /* 0x10: the spawner */
    Moby *child; /* 0x14: the enemy that came out, 0 none */
    s16 life; /* 0x18: frames left of its flight */
    u8 child_grows; /* 0x1A: as in SpawnerVars */
    u8 sound_timer; /* 0x1B: until it may make its sound again */
    u8 slot; /* 0x1C: index in SpawnerVars.eggs */
};

/* Moby.state of the egg */
enum SpawnerEggState { EGG_FLIES = 0, EGG_OPENS = 1, EGG_SHRINKS = 2 };

/* Takes a dead enemy of the group of a spawner, and puts it back at a place as new. The spawner gives it some of its
   own bolts, as long as it has any. Returns it, or 0 when all of them live.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/00307ba8.c, FUN_L09_0030a778.
   */
struct Moby *respawn_spawner_child(struct Moby *owner, Vec4 *pos) {
    struct Moby *m;
    SuckRecord *suck;
    struct SpawnerVars *owner_vars;
    MobyTargetInfo *info;
    s32 left;
    Vec4 pos_copy;
    Vec4 *pos_ptr;
    struct Moby *result;

    pos_ptr = &pos_copy;
    pos_copy.q = pos->q;

    if (owner == 0)
        return 0;
    owner_vars = (struct SpawnerVars *)owner->pvars;
    m = 0;
    result = 0;
    if (get_first_moby_in_group(&m, owner_vars->group, 1, 1) == 0) {
        owner_vars->count = owner_vars->count + 1;
        qcopy_nc(&m->pos, pos_ptr);
        m->pos.w = 0.0f;
        m->state = 0;
        m->command = 0;
        m->flags = m->pclass->flags;
        m->scale = m->pclass->scale;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        if (m->pclass->glow_color != 0)
            m->flags |= MOBY_GLOWS;
        if (m->pclass->has_shadow != 0)
            m->flags |= MOBY_HAS_SHADOW;
        m->occlusion = 32640;
        m->bounds_frame = 255;
        m->lod_dist = 255;
        m->hit_slot = MOBY_NO_HIT;
        if (owner_vars->child_grows != 0)
            m->scale = m->pclass->scale * 0.1f;
        MobySetAnimation(m, 0, 0);
        suck = (SuckRecord *)get_moby_suck_cannon_record(m);
        if (suck != 0) {
            suck->life = 0;
            suck->state = SUCK_FREE;
            *(s32 *)&suck->progress = 0;
        }
        if (owner->bolts < m->bolts)
            m->bolts = owner->bolts;
        if (m->bolts < 1)
            m->bolts = 1;
        left = (u16)owner->bolts - (u16)m->bolts;
        owner->bolts = left;
        if ((s16)left < 0)
            owner->bolts = 1;
        m->collision = m->pclass->collision;
        copy_hero_light(m);
        moby_build_matrix(m);
        result = m;
        info = (MobyTargetInfo *)get_moby_target_info_lvl(result);
        if (info != 0) {
            info->unk_34 = 0.0f;
            info->unk_30 = 0.0f;
            info->health = info->max_health;
        }
    } else {
        STUB_printf_r2(gaspar_spawner_no_respawn_moby_fmt, (s16)owner->save_id, gaspar_frame_count);
    }
    return result;
}

extern int g_current_level_index MACRO_ADDR;

/* The hits on a spawner: it flashes, and with no health left it breaks. SetDeathBits gets another argument (512) where
   the hero is at one height of Gemlik (level 13): what that does is said at the function. The US and PAL v1.00 games
   do not have that case. */
void handle_spawner_hits(char *moby, char *vars) {
    struct SpawnerVars *d = (struct SpawnerVars *)vars;
    int hit_result;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_SUCK_CANNON | HIT_FROM_HERO, 0);
    ComputeHitResponse(moby, hit, &d->info, 0, &hit_result, 0, 0, HIT_WEIGHT_OF_TARGET);
    if (hit_result >= HIT_RESULT_HIT) {
        float health = d->info.health - hit->damage;
        d->info.health = health;
        if (health > 0.0f) {
            d->color_fade.color[0] = 90;
            StartColorFade(moby, &d->color_fade);
        } else {
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
            if (g_current_level_index == LEVEL_GEMLIK && absolute_float(g_hero.motion.pos.f[2] - 248.0f) < 4.0f) {
                SetDeathBits(moby, 512, -1);
            } else
#endif
                SetDeathBits(moby, 0, -1);
            ((Moby *)moby)->state = SPAWNER_BREAKS;
            d->color_fade.color[0] = 120;
            StartColorFade(moby, &d->color_fade);
        }
    }
    ((Moby *)moby)->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &d->color_fade);
}

/* Counts what a spawner has out: the enemies of its group that live, and its eggs. Returns a free place for an egg, or
   -1. `moby` is not used. */
int refresh_spawner_population_and_find_free_slot(int moby, char *vars) {
    struct SpawnerVars *d = (struct SpawnerVars *)vars;
    int free_slot = -1;
    int i;
    Moby **slot;
    d->count = count_active_moby_group_members(d->group, -1);
    for (i = 0, slot = d->eggs; i < SPAWNER_CHILDREN; i++, slot++) {
        Moby *egg = *slot;
        if (egg != 0 && egg->oclass == MOBY_CLASS_SPAWNER_EGG && MOBY_IS_THERE(egg)) {
            d->count++;
        } else {
            free_slot = i;
        }
    }
    return free_slot;
}


extern int FindNearestEligibleMoby_r2(void *, void *, float, void *, int, void *, int) __asm__("func_L00_00260FB0");


/* How much of a frame the drawing and the CPU needed (gaspar_draw_frame_load, gaspar_cpu_frame_load). Only below 0.85
   in both a spawner throws one more egg while it has something out. */
extern float effect_load_2 SDATA(D_L09_0015F6B8);
extern float effect_load SDATA(D_L09_0015F6B4);
extern LevelCuboid *l09_cuboids_v SDATA(D_L09_0016016C);
extern float gaspar_zero_vec[] MACRO_ADDR;

extern char *spawn_spawner_egg(int owner, void *pos, void *rot, unsigned char a, unsigned char b);
#define SPAWNER_EGG_SPEED 0.6f /* this part of the way over the ground in a second */

/* Spawner: one frame. Its enemies are placed in the level, and wait as dead ones from its start. While there is a
   target it throws an egg each egg_ticks, as long as less than max_count are out. The egg flies to one of its places,
   or, without those, 3 toward the target (with a range of 3 or less half the way, but at least 3) or anywhere near. One
   frame in seven it looks for a new target. KEPT: `free_slot` in a block opened at its call, and d->count read at each
   use: both decide only the order in which the compiler makes its registers, which is the order of four of the values
   it keeps on the stack. */
void spawner_1885_update(Moby *moby) {
    struct SpawnerVars *d = (struct SpawnerVars *)moby->pvars;
    float landing[4];
    float way[4];
    float start[4];
    float offset[4];

    handle_spawner_hits((char *)moby, (char *)d);
    switch (moby->state) {
        case SPAWNER_STARTS: {
            Moby *child = 0;
            while (get_first_moby_in_group(&child, d->group, 0, 0) == 0) {
                DeleteMoby(child);
            }
            moby->state = SPAWNER_THROWS;
            return;
        }
        case SPAWNER_THROWS: {
            handle_spawner_hits((char *)moby, (char *)d);
            if (!FastDecTimer(&d->egg_timer))
                return;
            if (random_integer_below(7) == 0) {
                int *cuboids = 0;
                int cuboids_end = 0;
                Vec4A *points = 0;
                int point_count = 0;
                if (d->safe_cuboid != -1) {
                    cuboids = &d->safe_cuboid;
                    /* BUG (assumed): the search looks at one cuboid less than this, so at none; and it leaves out the
                       test with the path. */
                    cuboids_end = 1;
                }
                if (d->path != -1) {
                    LevelPath *place = gaspar_paths[d->path];
                    point_count = place->count;
                    points = place->points;
                }
                FindNearestEligibleMoby_r2(moby, &d->target, d->range, cuboids, cuboids_end, points, point_count);
            } else {
                Moby *target = d->target.moby;
                if (target != 0 && MOBY_IS_THERE(target)) {
                    qcopy(&d->target, &target->pos);
                } else {
                    *(int *)&d->target.moby = 0;
                    d->target.result = LOCK_NONE;
                }
            }
            if (d->target.result == LOCK_NONE)
                return;
            {
                int free_slot = refresh_spawner_population_and_find_free_slot((int)moby, (char *)d);
                LevelCuboid *place;
                if (d->count >= d->max_count)
                    return;
                if (free_slot == -1)
                    return;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                if (d->count != 0) {
                    if (!(effect_load_2 < 0.85f))
                        return;
                    if (!(effect_load < 0.85f))
                        return;
                }
#endif
                place = 0;
                if (d->near_hero != 0) {
                    int i;
                    float best = 100000.0f;
                    for (i = 0; i < 4; i++) {
                        int cuboid_number = d->places[i];
                        if (cuboid_number != -1) {
                            LevelCuboid *cuboid = &l09_cuboids_v[cuboid_number];
                            float distance = fast_vec_dist(&g_hero.motion.pos, &cuboid->pos);
                            if (distance < best) {
                                place = cuboid;
                                best = distance;
                            }
                        }
                    }
                    if (place == 0) {
                        FastVecSub(landing, &d->target, &moby->pos);
                        FastVecScale(landing, landing, 0.5f);
                        if (3.0f < d->range)
                            clamp_vec_length(landing, landing, 3.0f);
                        if (FastVecLength(landing) < 3.0f)
                            vec_scale_to_length(landing, landing, 3.0f);
                        FastVecAdd(landing, landing, &moby->pos);
                    } else {
                        qcopy(landing, &place->pos);
                    }
                } else {
                    int first = random_int_between(0, 3);
                    int i;
                    for (i = 0; i < 4; i++) {
                        int k = (i + first) % 4;
                        int cuboid_number = d->places[k];
                        if (cuboid_number != -1) {
                            place = &l09_cuboids_v[cuboid_number];
                            break;
                        }
                    }
                    if (place == 0) {
                        float range = d->range;
                        if (range < 3.0f)
                            range = 3.0f;
                        generate_random_scaled_vector2(landing, range);
                        FastVecAdd(landing, landing, &moby->pos);
                    } else {
                        qcopy(landing, &place->pos);
                    }
                }
                /* A random point in that box. */
                if (place != 0) {
                    FastVecScale(way, &place->axis[0], random_float_between(-1.0f, 1.0f));
                    FastVecAdd(landing, landing, way);
                    FastVecScale(way, &place->axis[1], random_float_between(-1.0f, 1.0f));
                    FastVecAdd(landing, landing, way);
                }
                {
                    float ground = probe_ground_height(landing, 0, 0.5f);
                    if (ground != 0.0f)
                        landing[2] = ground;
                }
                /* `way` becomes the velocity: over the ground, and the rise that brings the egg there. */
                FastVecSub(way, landing, &moby->pos);
                {
                    float len = FastVecLength(way);
                    float speed = len * (g_frame_time_r2 * SPAWNER_EGG_SPEED);
                    vec_scale_to_length(way, way, speed);
                    moby_point_position(moby, 0, start);
                    vec_scale_to_length(offset, way, 0.05f);
                    add_random_offset_to_vector_xyz(offset, 0.025f);
                    FastVecAdd(start, start, offset);
                    way[2] = get_jump_rise_speed(start, landing, 0, speed, -(g_frame_time_sq_r2 * 9.8f));
                }
                d->eggs[free_slot] = spawn_spawner_egg((int)moby, start, way, d->child_grows, (unsigned char)free_slot);
                d->egg_timer = scale_ticks(d->egg_ticks);
                d->count++;
            }
            return;
        }
        case SPAWNER_BREAKS:
            spawn_explosion(moby, d->explosion_pos, 0, 0.0f, 0.0f, 30, 8, 20, 8.0f, 4.0f, 18.0f, 1.0f, 1, 15.0f, 1, 1,
                            -1, 0);
            /* its three pieces */
            SpawnBreakFragment(moby, MOBY_CLASS_SPAWNER_PIECE_1733, &moby->pos, &moby->rot, 0, 0, 0.0f, gaspar_zero_vec,
                               gaspar_zero_vec, gaspar_zero_vec);
            SpawnBreakFragment(moby, MOBY_CLASS_SPAWNER_PIECE_1734, &moby->pos, &moby->rot, 0, 0, 0.0f, gaspar_zero_vec,
                               gaspar_zero_vec, gaspar_zero_vec);
            SpawnBreakFragment(moby, MOBY_CLASS_SPAWNER_PIECE_1735, &moby->pos, &moby->rot, 0, 0, 0.0f, gaspar_zero_vec,
                               gaspar_zero_vec, gaspar_zero_vec);
            DeleteMoby(moby);
            return;
        default:
            return;
    }
}

/* Makes an egg of a spawner, at three tenths of its size; it goes in the place `slot` of SpawnerVars.eggs.
   FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
char *spawn_spawner_egg(int owner, void *pos, void *velocity, unsigned char child_grows, unsigned char slot) {
    Moby *m = CreateMoby(MOBY_CLASS_SPAWNER_EGG);
    if (m) {
        struct SpawnerEggVars *d = (struct SpawnerEggVars *)m->pvars;
        *(int *)&d->owner = owner;
        qcopy(&m->pos, pos);
        qcopy(&d->velocity, velocity);
        m->rot.x = random_float_between(-DEG(180), DEG(180));
        m->rot.y = random_float_between(-DEG(180), DEG(180));
        *(int *)&d->child = 0;
        d->life = scale_ticks(500);
        m->update_dist = 255;
        m->draw_dist = 64;
        m->visible = 1;
        m->state = EGG_FLIES;
        m->scale = m->pclass->scale * 0.3f;
        d->slot = slot;
        d->child_grows = child_grows;
        d->sound_timer = 0;
        moby_build_matrix(m);
    }
    return m;
}

/* Takes an egg out of the list of its spawner, if that is still there, and deletes it. */
void remove_spawner_egg(void *moby, char *vars) {
    struct SpawnerEggVars *d = (struct SpawnerEggVars *)vars;
    Moby *owner = d->owner;
    if (owner != 0 && owner->oclass == MOBY_CLASS_SPAWNER_1885 && MOBY_IS_THERE(owner)) {
        /* KEPT: this is eggs[d->slot] = 0. */
        int slot = d->slot;
        u8 *vars_at_slot = owner->pvars;
        vars_at_slot += slot * 4;
        *(int *)&((struct SpawnerVars *)vars_at_slot)->eggs[0] = 0;
    }
    DeleteMoby(moby);
}

extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;
extern CollisionHit gaspar_coll_hit;

extern struct Moby *respawn_spawner_child(struct Moby *, Vec4 *);
/* The egg bounces off what it hit. On flat ground of the level it loses half its speed, until it is slow and opens;
   mobys throw it off faster; other eggs only change how fast it falls. */
static inline void bounce_egg(struct Moby *moby, struct SpawnerEggVars *vars) {
    CollisionHit *hit = &gaspar_coll_hit;

    if (hit->moby == 0) {
        reflect_vector(&vars->velocity, &vars->velocity, &hit->normal.f[0]);
        if (fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal.f[0])) < DEG(40) && CollType() == GROUND_NONE) {
            FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
            if (FastVecLength(&vars->velocity) < 0.025f) {
                moby->state = EGG_OPENS;
            }
        }
    } else if (((struct Moby *)hit->moby)->oclass != MOBY_CLASS_SPAWNER_EGG) {
        reflect_vector(&vars->velocity, &vars->velocity, &hit->normal.f[0]);
        if (fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal.f[0])) < DEG(40) && CollType() == GROUND_NONE) {
            FastVecScale(&vars->velocity, &vars->velocity, 1.2f);
        }
    } else {
        vars->velocity.f[2] *= random_float_between(0.9f, 1.1f);
    }
    if (vars->sound_timer == 0) {
        Moby_PlaySound(0, 0, moby);
        vars->sound_timer = 12;
    }
}

/* Egg of a spawner: one frame. It grows to its size, flies and bounces. When it lies still it opens: an enemy of the
   spawner stands there, and the egg shrinks away. One that has flown for 500 ticks (scaled) goes without an enemy.
   Eggs of the same spawner keep 1.8 away from each other.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/00307ba8.c, FUN_L09_0030b3b0. */
void spawner_egg_update(struct Moby *moby) {
    struct SpawnerEggVars *vars = (struct SpawnerEggVars *)moby->pvars;
    Vec4 prev;
    Vec4 step;
    Vec4 away;
    struct SpawnerVars *owner;
    struct Moby *other;
    struct Moby *child;
    s32 i;
    f32 dist;
    f32 rate;

    fast_dec_byte_timer(&vars->sound_timer);
    qcopy(&prev, &moby->pos);
    switch (moby->state) {
        case EGG_FLIES:
            moby->scale += (moby->pclass->scale - moby->scale) * (frame_scale * 0.05f);
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            vec_scale_to_length(&step, &vars->velocity, 0.2f);
            FastVecAdd(&step, &step, &moby->pos);
            /* The test of its way must not find the egg itself or the spawner. */
            moby->collision = 0;
            vars->owner->collision = 0;
            if (coll_line(&prev, &step, COLL_MOVES, moby, 0) != 0) {
                FastVecSub(&step, &gaspar_coll_hit.point, &step);
                vec_scale_to_length(&step, &step, 0.215f);
                FastVecAdd(&moby->pos, &moby->pos, &step);
                bounce_egg(moby, vars);
            }
            if (coll_sphere(0.2f, &moby->pos, COLL_MOVES, moby) != 0) {
                FastVecSub(&step, &gaspar_coll_hit.point, gaspar_coll_hit.pushed.f);
                vec_scale_to_length(&step, &step, 0.015f);
                FastVecAdd(&moby->pos, gaspar_coll_hit.pushed.f, &step);
                bounce_egg(moby, vars);
            }
            owner = (struct SpawnerVars *)vars->owner->pvars;
            for (i = 0; i < SPAWNER_CHILDREN; i++) {
                other = owner->eggs[i];
                if (other != moby && other != 0 && other->oclass == MOBY_CLASS_SPAWNER_EGG && MOBY_IS_THERE(other)) {
                    FastVecSub(&away, &moby->pos, &other->pos);
                    away.f[2] = 0.0f;
                    dist = FastVecLength(&away);
                    if (dist < 1.8f) {
                        FastVecScale(&away, &away, (1.8f - dist) * (frame_scale * -0.5f + 1.0f));
                        FastVecAdd(&moby->pos, &moby->pos, &away);
                    }
                }
            }
            if (FastDecTimer(&vars->life) != 0) {
                moby->state = EGG_SHRINKS;
            }
            /* BUG (assumed): the speed itself goes into the angles, not the way that it rolls; so it hardly turns. */
            moby->rot.x = normalize_angle(vars->velocity.f[0]);
            moby->rot.y = normalize_angle(vars->velocity.f[1]);
            moby->collision = moby->pclass->collision;
            vars->owner->collision = vars->owner->pclass->collision;
            vars->velocity.f[2] -= g_frame_time_sq * 9.8f;
            moby->rot.x += frame_scale * 0.01f;
            moby->rot.y += frame_scale * 0.02f;
            break;
        case EGG_OPENS:
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f) + 0.2f;
            moby->pos.w = 0.0f;
            step.q = ((Vec4 *)&moby->pos)->q;
            vars->child = respawn_spawner_child(vars->owner, &step);
            moby->state = EGG_SHRINKS;
            break;
        case EGG_SHRINKS:
            rate = frame_scale * 0.05f;
            moby->scale -= moby->scale * rate;
            if (vars->child != 0 && vars->child_grows != 0) {
                vars->child->scale += (vars->child->pclass->scale - vars->child->scale) * rate;
            }
            if (moby->scale < moby->pclass->scale * (frame_scale * 0.05f)) {
                moby->scale = 0.0001f;
                child = vars->child;
                if (child == 0 || MOBY_IS_GONE(child) || vars->child_grows == 0 ||
                    child->pclass->scale - 0.01f <= child->scale) {
                    remove_spawner_egg(moby, (char *)vars);
                }
            }
            break;
    }
    add_ground_shadow(moby, moby->scale * 0.3f / moby->pclass->scale);
    if (moby->pos.z < 5.0f || moby->pos.z > 500.0f) {
        remove_spawner_egg(moby, (char *)vars);
        return;
    }
    if (moby->pos.x < 5.0f) {
        moby->pos.x = 5.0f;
    }
    if (moby->pos.x > 1018.0f) {
        moby->pos.x = 1018.0f;
    }
    if (moby->pos.y < 5.0f) {
        moby->pos.y = 5.0f;
    }
    if (moby->pos.y > 1018.0f) {
        moby->pos.y = 1018.0f;
    }
    if (moby->pos.z < 5.0f) {
        moby->pos.z = 5.0f;
    }
    if (moby->pos.z > 1018.0f) {
        moby->pos.z = 1018.0f;
    }
}
