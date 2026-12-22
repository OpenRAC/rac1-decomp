/* The Plasmabot (MOBY_CLASS_PLASMABOT_28) of Oltanis and Quartu, its hatch and the pieces it leaves. After it: helpers
   of the MineBot of Oltanis and Kalebo III (its update is in the files of those levels) and its mine; the electric
   beam across a way (vendor_beam.c draws it); and the moby that keeps the plasma beams of a level. Starts at
   0x002B2A28. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "overlays/shared/follow_camera.h"
#include "asm_functions/shared_levels.h"
#include "data/level_14.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/draw_lists.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/sound_playback.h"
#include "game/render/partupd.h"
#include "asm_functions/level_14.h"
#include "overlays/shared/vendor_beam.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/frame_counts.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/path.h"
#include "structs/camera.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/level_rail.h"
#include "structs/manipulator.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/world_quad.h"
#include "pvars/electric_beam.h"
#include "enums/game_mode.h"
#include "enums/ground_type.h"
extern char hero_pos[];
extern struct Hero g_hero;
extern s32 g_hero_moby;
extern char hero_gravity_dir[];


/* ---- Plasmabot ---- */

/* All paths are numbers in the paths of the level. */
typedef struct PlasmabotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Knockback knockback; /* 0x60 */
    ColorFade color_fade; /* 0xC0 */
    TargetLock lock; /* 0xD0 */
    Manip head; /* 0x120: it turns to the target; 2.5 times as big with the cheat for big heads */
    Manip gun; /* 0x160: and the arm with the gun, which sweeps */
    u8 pad_1A0[64];
    Vec4 jet; /* 0x1E0: the light of its jet. All five are places in the level */
    Vec4 green_light; /* 0x1F0 */
    Vec4 red_light; /* 0x200 */
    Vec4 eyes[2]; /* 0x210: two blue lights, one on each side of joint 2 */
    u8 pad_230[4];
    f32 sight_range; /* 0x234 */
    s32 alarm_timer; /* 0x238: after a Taunter called it; while it runs, it sees 6 further */
    f32 turn_velocity; /* 0x23C */
    s32 path; /* 0x240: from its hatch to where it fights; -1: it stays where it was placed */
    s32 sight_path; /* 0x244: the edge of the place where it sees targets; it does not fire across it */
    s16 wait_timer; /* 0x248 */
    u8 has_hatch; /* 0x24A */
    u8 aims_down; /* 0x24B: it fires at lower targets too */
    s32 path_point; /* 0x24C */
    f32 path_dist; /* 0x250: from that point */
    f32 velocity[3]; /* 0x254: per frame; z is not used */
    s16 cooldown; /* 0x260: until it may fire again */
    s16 sweep_timer; /* 0x262 */
    s32 hatch; /* 0x264: a moby of the level */
    f32 gun_yaw; /* 0x268 */
    f32 gun_yaw_velocity; /* 0x26C */
    f32 head_yaw; /* 0x270 */
    f32 head_yaw_velocity; /* 0x274 */
    f32 sweep_yaw; /* 0x278: the middle of the sweep */
    f32 path_direction; /* 0x27C: 1 out, -1 home */
    f32 gun_pitch; /* 0x280 */
    f32 gun_pitch_velocity; /* 0x284 */
    s32 for_giant_clank; /* 0x288: it is only there while the hero is Giant Clank */
} PlasmabotVars;

/* Moby.state of the Plasmabot */
enum PlasmabotState {
    PLASMABOT_STARTS = 0,
    PLASMABOT_IN_HATCH = 1,
    PLASMABOT_JUMPS_OUT = 2,
    PLASMABOT_COMES = 3, /* along its path */
    PLASMABOT_STANDS = 4,
    PLASMABOT_RAISES_GUN = 5,
    PLASMABOT_FIRES = 6,
    PLASMABOT_LOWERS_GUN = 7,
    PLASMABOT_GOES_HOME = 8,
    PLASMABOT_GOES_IN = 9,
    PLASMABOT_THROWN = 10,
    PLASMABOT_DIES = 11,
    PLASMABOT_BURSTS = 12, /* a strong hit: it dies at once */
    PLASMABOT_WAITS_AT_HOME = 13 /* one with a path and no hatch */
};

enum PlasmabotAnim {
    PLASMABOT_ANIM_STAND = 0,
    PLASMABOT_ANIM_JUMP_OUT = 1,
    PLASMABOT_ANIM_GO_IN = 2,
    PLASMABOT_ANIM_FLY = 3,
    PLASMABOT_ANIM_RAISE_GUN = 4,
    PLASMABOT_ANIM_FIRE = 5,
    PLASMABOT_ANIM_LOWER_GUN = 6,
    PLASMABOT_ANIM_THROWN = 7,
    PLASMABOT_ANIM_DIE = 8
};

#define PLASMABOTS_FIRING 2 /* so many of one group may at the same time */
#define TURN_ACCELERATION DEG(720) /* per second and second */
#define TURN_SPEED DEG(360) /* per second */
#define GUN_REACH DEG(70) /* the head and the gun turn so far to each side */
#define VEHICLE_MODE(base) (((unsigned char *)(base))[0x2EC1]) /* hero_vehicle_mode from hero_globals_base */
#define QUICK_BOLTS 0x200 /* for SetDeathBits: they fly to the hero at once */
#define EFFECT_GLOW 11 /* number for GetEffectTex */

/* Moby.state of the debris that spawn_burning_debris makes */
#define DEBRIS_ON_PATH 0
#define DEBRIS_IS_THROWN 1

extern char hero_globals_base[];
extern int *oltanis_paths[];
extern int oltanis_game_mode MACRO_ADDR;
extern char plasmabot_missing_intro_path_format[];
extern char plasmabot_empty_intro_path_format[];
extern char plasmabot_missing_bound_path_format[];
extern char plasmabot_empty_bound_path_format[];
extern char plasmabot_missing_hatch_index_format[];
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern u8 oltanis_coll_hit_point[];
extern int plasmabot_path_traversal_delay_frames SDATA(plasmabot_path_traversal_delay_frames);
extern int l14_plasmabot_aim_sweep_duration_frames SDATA(l14_plasmabot_aim_sweep_duration_frames);
extern float l14_plasmabot_aim_sweep_half_angle SDATA(l14_plasmabot_aim_sweep_half_angle);
extern float l14_plasmabot_beam_trace_endpoint_distance SDATA(l14_plasmabot_beam_trace_endpoint_distance);
extern float l14_plasmabot_beam_origin_offset_distance SDATA(l14_plasmabot_beam_origin_offset_distance);

void update_plasmabot_hits(char *m);
void update_plasmabot_target(char *moby);
void update_plasmabot_target_range(struct Moby *m);

void plasmabot_start_path(char *moby);
extern int truncate_float_to_s32(float);

void deactivate_plasmabot(char *moby);
extern float probe_ground_height_v(float, void *, int) __asm__("func_00214358");

int request_plasmabot_hatch_open(int i);
extern int check_listed_plasmabots_not_starting_path_traversal(unsigned char *);

void activate_plasmabot(char *moby);

int follow_plasmabot_path(char *moby);

void plasmabot_glide(char *moby);
float update_plasmabot_aim_quaternion(char *moby, int flag, float x);
void update_plasmabot_aim_joint_rotation(char *a, float x);
int count_listed_plasmabots_preparing_or_sweeping_beam(int index);

void reset_listed_plasmabot_beam_cooldowns(int idx);

unsigned char *spawn_plasmabot_death_debris(char *owner, char *pos);

unsigned char *spawn_burning_debris(char *owner, float *scale, int mode);

void update_plasmabot_visual_effects(struct Moby *m);

extern float SteerAngleWithVelocity_c(float *, float, float *, float, float, float) __asm__("func_L00_0025CE58");

/* The Plasmabot waits in its hatch, or at the start of its path, until it sees a target. It flies along its path to
   where it fights and turns to the target. When the group has less than two that fire, now and then one raises its gun
   and sweeps a plasma beam from one side of the target to the other. When the target is gone it goes home. A hit throws
   it; the last one lets it explode and leave pieces. */
void plasmabot_update(Moby *m) {
    PlasmabotVars *data;
    Moby *target;
    int state;
    float place[4][4];
    float v[4];
    float beam_end[4];
    HitInfo hit_info;
    int no_speed;

    data = (PlasmabotVars *)m->pvars;
    target = (Moby *)0;
    apply_big_head_cheat(2.5f, m, 2, &data->head);
    if (data->for_giant_clank != 0) {
        if (VEHICLE_MODE(hero_globals_base) != HERO_AS_GIANT_CLANK) {
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            m->collision = 0;
            if (m->next_seq == PLASMABOT_ANIM_FIRE) {
                release_beam_slot_by_id(m);
                SetDeathBits(m, 0, -1);
                DeleteMoby(m);
                return;
            }
            m->update_dist = 255;
            m->flags &= ~MOBY_IS_TARGET;
            return;
        }
        m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        if (m->state != PLASMABOT_DIES) {
            m->collision = m->pclass->collision;
        }
        m->update_dist = 64;
        m->flags |= MOBY_IS_TARGET;
    }
    if (m->state != PLASMABOT_STARTS) {
        update_plasmabot_hits(m);
        update_plasmabot_target(m);
        update_plasmabot_target_range(m);
        target = data->lock.moby;
    }
    if (oltanis_game_mode == GAME_MODE_CUTSCENE) {
        m->visible = 0;
        m->flags |= MOBY_HIDDEN;
    } else if (m->state != PLASMABOT_IN_HATCH) {
        m->visible = 1;
        m->flags &= ~MOBY_HIDDEN;
    }
    switch (m->state) {
        case PLASMABOT_STARTS: {
            if (data->has_hatch != 0) {
                if (data->path == -1) {
                    STUB_printf(plasmabot_missing_intro_path_format, (short)m->save_id);
                    DeleteMoby(m);
                    return;
                }
                if (*oltanis_paths[data->path] == 0) {
                    STUB_printf(plasmabot_empty_intro_path_format, (short)m->save_id);
                    DeleteMoby(m);
                    return;
                }
            }
            if (data->sight_path == -1) {
                STUB_printf(plasmabot_missing_bound_path_format, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            if (*oltanis_paths[data->sight_path] == 0) {
                STUB_printf(plasmabot_empty_bound_path_format, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            if (data->has_hatch != 0 && data->hatch < 0) {
                STUB_printf(plasmabot_missing_hatch_index_format, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            if (random_integer_below(2) != 0) {
                m->flags |= MOBY_MIRRORED;
            }
            plasmabot_start_path(m);
            if (data->path != -1) {
                qcopy(&m->pos, &((LevelPath *)oltanis_paths[data->path])->points[0]);
            }
            data->info.weight = 1;
            data->info.wrench_sound = 0;
            data->info.health = 2.0f;
            data->info.aim_height = 1.25f;
            data->info.max_health = 2;
            data->info.look_range = truncate_float_to_s32(15.0f);
            data->info.look_height = truncate_float_to_s32(16.0f);
            data->path_direction = 1.0f;
            data->wait_timer = 0;
            data->turn_velocity = 0.0f;
            data->cooldown = 0;
            data->gun_yaw = 0.0f;
            data->gun_yaw_velocity = 0.0f;
            data->gun_pitch = 0.0f;
            data->gun_pitch_velocity = 0.0f;
            data->head_yaw = 0.0f;
            data->head_yaw_velocity = 0.0f;
            if (data->head.attached == 0) {
                AttachManipulator(m, 2, &data->head);
            }
            if (data->gun.attached == 0) {
                AttachManipulator(m, 3, &data->gun);
            }
            if (data->has_hatch != 0) {
                deactivate_plasmabot(m);
                m->state = PLASMABOT_IN_HATCH;
                return;
            }
            m->pos.z = probe_ground_height_v(0.5f, &m->pos, 0);
            if (data->path == -1) {
                m->state = PLASMABOT_STANDS;
            } else {
                m->state = PLASMABOT_WAITS_AT_HOME;
            }
            return;
        }
        case PLASMABOT_IN_HATCH: {
            LevelPath *path;
            if (data->lock.result == LOCK_NONE)
                return;
            if (FastDecTimer(&data->wait_timer) == 0)
                return;
            if (request_plasmabot_hatch_open(data->hatch) == 0)
                return;
            if (check_listed_plasmabots_not_starting_path_traversal((unsigned char *)m) == 0)
                return;
            data->wait_timer = scale_ticks(plasmabot_path_traversal_delay_frames);
            activate_plasmabot(m);
            m->state = PLASMABOT_JUMPS_OUT;
            MobySetAnimation(m, PLASMABOT_ANIM_JUMP_OUT, 0);
            path = (LevelPath *)oltanis_paths[data->path];
            m->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
            data->gun_yaw = 0.0f;
            data->path_direction = 1.0f;
            data->gun_yaw_velocity = 0.0f;
            data->head_yaw = 0.0f;
            data->head_yaw_velocity = 0.0f;
            data->path_point = 0;
            data->path_dist = 0.0f;
            data->velocity[2] = data->gun_yaw;
            data->velocity[1] = data->gun_yaw;
            data->velocity[0] = data->gun_yaw;
            return;
        }
        case PLASMABOT_JUMPS_OUT:
            if (get_moby_anim_frame(m) >= 3.0f) {
                follow_plasmabot_path(m);
            }
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                m->state = PLASMABOT_COMES;
                MobyBlendAnimation(m, PLASMABOT_ANIM_FLY, 0, scale_ticks(10));
                m->anim_speed = 1.0f;
            }
            break;
        case PLASMABOT_GOES_IN: {
            LevelPath *path = (LevelPath *)oltanis_paths[data->path];
            Spring(&m->pos.x, &data->velocity[0], path->points[0].x, 0.01f, 0.2f, 0.0f);
            Spring(&m->pos.y, &data->velocity[1], path->points[0].y, 0.01f, 0.2f, 0.0f);
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                MobyBlendAnimation(m, PLASMABOT_ANIM_STAND, 0, scale_ticks(10));
                m->state = PLASMABOT_IN_HATCH;
                m->anim_speed = 1.0f;
                deactivate_plasmabot(m);
                return;
            }
            break;
        }
        case PLASMABOT_WAITS_AT_HOME: {
            float yaw;
            float acceleration;
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            acceleration = g_frame_time_sq * TURN_ACCELERATION;
            SteerAngleWithVelocity_c(&m->rot.z, yaw, &data->turn_velocity, acceleration, acceleration,
                                     g_frame_time * TURN_SPEED);
            if (data->lock.result == LOCK_NONE)
                break;
            if (FastDecTimer(&data->wait_timer) == 0)
                break;
            m->state = PLASMABOT_COMES;
            MobyBlendAnimation(m, PLASMABOT_ANIM_FLY, 0, scale_ticks(10));
            m->anim_speed = 1.0f;
            data->path_dist = 0.0f;
            data->path_direction = 1.0f;
            data->path_point = 0;
            data->velocity[2] = data->path_dist;
            data->velocity[1] = data->path_dist;
            data->velocity[0] = data->path_dist;
            break;
        }
        case PLASMABOT_COMES:
            if (follow_plasmabot_path(m) != 0) {
                MobyBlendAnimation(m, PLASMABOT_ANIM_STAND, 0, scale_ticks(10));
                m->state = PLASMABOT_STANDS;
            }
            break;
        case PLASMABOT_GOES_HOME:
            if (data->has_hatch != 0) {
                request_plasmabot_hatch_open(data->hatch);
            }
            if (follow_plasmabot_path(m) != 0) {
                if (data->has_hatch != 0) {
                    MobyBlendAnimation(m, PLASMABOT_ANIM_GO_IN, 0, scale_ticks(10));
                    m->state = PLASMABOT_GOES_IN;
                } else {
                    data->wait_timer = scale_ticks(plasmabot_path_traversal_delay_frames);
                    m->state = PLASMABOT_WAITS_AT_HOME;
                }
            }
            break;
        case PLASMABOT_STANDS: {
            float yaw;
            float acceleration;
            float gun_off;
            plasmabot_glide(m);
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            acceleration = g_frame_time_sq * TURN_ACCELERATION;
            SteerAngleWithVelocity_c(&m->rot.z, yaw, &data->turn_velocity, acceleration, acceleration,
                                     g_frame_time * TURN_SPEED);
            gun_off = update_plasmabot_aim_quaternion(m, 0, m->rot.z);
            update_plasmabot_aim_joint_rotation(m, yaw);
            if (data->lock.result == LOCK_NONE) {
                if (data->path == -1)
                    break;
                m->state = PLASMABOT_GOES_HOME;
                if (m->next_seq != PLASMABOT_ANIM_FLY) {
                    MobyBlendAnimation(m, PLASMABOT_ANIM_FLY, 0, scale_ticks(20));
                }
                {
                    int last = data->path_point - 1;
                    LevelPath *path;
                    data->path_point = last;
                    path = (LevelPath *)oltanis_paths[data->path];
                    data->path_dist = path->points[last].w;
                }
                data->path_direction = -1.0f;
                data->velocity[0] = data->velocity[1] = data->velocity[2] = 0.0f;
                release_beam_slot_by_id(m);
                break;
            }
            if (FastDecTimer(&data->cooldown) == 0)
                break;
            if (count_listed_plasmabots_preparing_or_sweeping_beam(m->group) >= PLASMABOTS_FIRING)
                break;
            if (register_beam_slot(m, 1, 0) == 0)
                break;
            if (random_integer_below(4) != 0)
                break;
            if (!(FastDiffRots(m->rot.z, yaw) < DEG(1)))
                break;
            if (!(gun_off < DEG(1)))
                break;
            if (line_crosses_path(data->sight_path, &m->pos, &target->pos) != 0)
                break;
            reset_listed_plasmabot_beam_cooldowns(m->group);
            data->sweep_yaw = yaw;
            m->state = PLASMABOT_RAISES_GUN;
            MobyBlendAnimation(m, PLASMABOT_ANIM_RAISE_GUN, 0, scale_ticks(5));
            data->sweep_timer = scale_ticks(l14_plasmabot_aim_sweep_duration_frames);
            break;
        }
        case PLASMABOT_RAISES_GUN: {
            float yaw;
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            update_plasmabot_aim_quaternion(m, 0, FastSubRots(yaw, l14_plasmabot_aim_sweep_half_angle));
            update_plasmabot_aim_joint_rotation(m, yaw);
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                MobyBlendAnimation(m, PLASMABOT_ANIM_FIRE, 0, scale_ticks(10));
                m->state = PLASMABOT_FIRES;
            }
            break;
        }
        case PLASMABOT_FIRES: {
            int aim_down;
            float yaw;
            float left;
            float half;
            float gun_yaw;
            aim_down = 0;
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            left = IntToFloat(data->sweep_timer);
            left = left / IntToFloat(scale_ticks(l14_plasmabot_aim_sweep_duration_frames));
            half = l14_plasmabot_aim_sweep_half_angle;
            gun_yaw = FastSubRots(data->sweep_yaw, -half + (half + half) * left);
            if (data->aims_down != 0) {
                if (target->pos.z + 0.1f - m->pos.z < 0.0f) {
                    aim_down = 1;
                }
            }
            update_plasmabot_aim_quaternion(m, aim_down, gun_yaw);
            update_plasmabot_aim_joint_rotation(m, yaw);
            get_moby_joint_matrix_in_level(m, 0, place);
            qcopy(v, place[1]);
            if (aim_down == 0) {
                v[2] = 0.0f;
            }
            vec_scale_to_length(v, v, l14_plasmabot_beam_trace_endpoint_distance);
            FastVecAdd(beam_end, place[3], v);
            vec_scale_to_length(v, v, l14_plasmabot_beam_origin_offset_distance);
            FastVecAdd(place[3], place[3], v);
            hit_info.source = m;
            hit_info.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
            hit_info.has_push = 1;
            hit_info.damage = 1.0f;
            hit_info.push.f[0] = FastCos(m->rot.z);
            hit_info.push.f[1] = FastSin(m->rot.z);
            hit_info.push.f[2] = 1.0f;
            hit_info.push.f[3] = HIT_PUSH_MARK;
            hit_info.strength = 1;
            hit_info.source_class = (unsigned short)m->oclass;
            hit_info.kind = HIT_KIND_WRENCH;
            if (coll_line(place[3], beam_end, 0, m, &hit_info) != 0) {
                qcopy(beam_end, oltanis_coll_hit_point);
            }
            set_beam_origin_transform_and_endpoint(m, place, beam_end);
            if (FastDecTimer(&data->sweep_timer) != 0) {
                MobyBlendAnimation(m, PLASMABOT_ANIM_LOWER_GUN, 0, scale_ticks(10));
                m->state = PLASMABOT_LOWERS_GUN;
                release_beam_slot_by_id(m);
            }
            break;
        }
        case PLASMABOT_LOWERS_GUN:
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                MobyBlendAnimation(m, PLASMABOT_ANIM_STAND, 0, scale_ticks(10));
                m->state = PLASMABOT_STANDS;
            }
            break;
        case PLASMABOT_THROWN: {
            long n = m->seq;
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && (unsigned char)n == m->next_seq) {
                if ((unsigned char)n != PLASMABOT_ANIM_THROWN)
                    goto check_next;
                goto idle;
            }
            if ((unsigned char)n == PLASMABOT_ANIM_THROWN)
                break;
        check_next:
            if (m->next_seq == PLASMABOT_ANIM_THROWN)
                break;
        idle:
            MobyBlendAnimation(m, PLASMABOT_ANIM_STAND, 0, 10);
            m->state = PLASMABOT_STANDS;
            break;
        }
        case PLASMABOT_DIES: {
            if ((step_moby_motion(m, &data->knockback) & (KNOCK_LOST | KNOCK_ANIM_ENDED | KNOCK_NEVER)) == 0)
                return;
            release_beam_slot_by_id(m);
            moby_point_position(m, 2, place);
            spawn_plasmabot_death_debris(m, (char *)place);
            spawn_explosion(m, &data->info.velocity, &m->pos, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, -1, 15.0f, 1,
                            1, -1, 0);
            if (VEHICLE_MODE(hero_globals_base) == HERO_AS_GIANT_CLANK) {
                SetDeathBits(m, QUICK_BOLTS, -1);
                DeleteMoby(m);
                return;
            }
            SetDeathBits(m, 0, -1);
            DeleteMoby(m);
            return;
        }
        case PLASMABOT_BURSTS: {
            moby_point_position(m, 2, place);
            spawn_plasmabot_death_debris(m, (char *)place);
            no_speed = 0;
            ((void (*)(char *, int *, int))spawn_burning_debris)(m, &no_speed, DEBRIS_IS_THROWN);
            release_beam_slot_by_id(m);
            DeleteMoby(m);
            return;
        }
    }
    state = m->state;
    if (!(state >= PLASMABOT_STANDS && state <= PLASMABOT_LOWERS_GUN) && state != PLASMABOT_IN_HATCH) {
        update_plasmabot_aim_quaternion(m, 0, m->rot.z);
        update_plasmabot_aim_joint_rotation(m, m->rot.z);
    }
    update_plasmabot_visual_effects(m);
}
extern Vec4 oltanis_camera_pos_r __asm__("D_L14_001675C0");
extern u8 oltanis_zero_vector_r[] __asm__("D_L14_0015F660") MACRO_ADDR;
extern f32 plasmabot_nozzle_bone_x_offset_gp SDATA(plasmabot_nozzle_bone_x_offset_gp);
extern f32 plasmabot_beam_bone_x_offset_gp SDATA(plasmabot_beam_bone_x_offset_gp);
extern f32 plasmabot_beam_endpoint_bone_y_offset_gp SDATA(plasmabot_beam_endpoint_bone_y_offset_gp);
extern f32 plasmabot_beam_bone_z_offset_gp SDATA(plasmabot_beam_bone_z_offset_gp);

extern void draw_plasmabot_glow_quad_r(struct Moby *) __asm__("func_L14_002B4C70");
extern void draw_plasmabot_effect_quads_r(struct Moby *) __asm__("func_L14_002B3B78");
extern void AddDrawCallback_r(void (*)(struct Moby *), struct Moby *) __asm__("func_001F49B0");
#define add_draw_callback_before_mobys_r AddDrawCallback_r /* see draw_lists.h */
#define add_late_draw_callback_r AddDrawCallback_r
extern void moby_point_position_r(struct Moby *, s32, void *) __asm__("func_L00_00250800");
extern void get_moby_joint_matrix_in_level_r(struct Moby *, s32, void *) __asm__("func_0020DAF8");

/* The jet of the Plasmabot at its joint 1, and where its lights are; draw_plasmabot_effect_quads draws them.
   BUG (assumed): the three flames of the jet follow FLICKER_AT_PVARS_E0. That is lock.rot of a Plasmabot; its jet is at
   0x1E0.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/002b17d8.c, FUN_L14_002b2600. */
void update_plasmabot_visual_effects(struct Moby *m) {
    Vec4 pos;
    Vec4 dir;
    Vec4 vel;
    Vec4 mat[4];
    Vec4 dx;
    Vec4 dy;
    Vec4 dz;
    PlasmabotVars *data;
    Particle *p;
    FlickerData *fade;
    s32 i;
    f32 step;

    data = (PlasmabotVars *)m->pvars;
    add_draw_callback_before_mobys_r(draw_plasmabot_glow_quad_r, m);
    moby_point_position_r(m, 1, &pos);
    FastVecSub(&dir, &pos, &oltanis_camera_pos_r);
    vec_scale_to_length(&dir, &dir, -0.5f);
    FastVecAdd(&data->jet, &pos, &dir);
    random_spherical_offset(&vel, 0.005f, 0.03f);
    p = spawn_flicker_particle(&pos, &vel, 127, m);
    if (p != 0) {
        p->size = random_float_between(6000.0f, 32000.0f);
    }
    for (i = 0; i < 3; i++) {
        p = spawn_flicker_particle(&pos, oltanis_zero_vector_r, 127, m);
        if (p == 0) {
            continue;
        }
        fade = (FlickerData *)p->data;
        if (i == 2 && random_integer_below(8) == 0) {
            p->size = 180000.0f;
        } else {
            p->size = random_float_between(80000.0f, 120000.0f);
        }
        p->timer = scale_ticks(2);
        step = 1.0f / IntToFloat(p->timer);
        fade->mode = FLICKER_AT_PVARS_E0;
        fade->color = 0x7F7F7F;
        fade->inv_life = step;
    }
    moby_point_position_r(m, 6, &data->red_light);
    get_moby_joint_matrix_in_level_r(m, 7, mat);
    FastVecScale(&dx, &mat[0], plasmabot_nozzle_bone_x_offset_gp);
    FastVecAdd(&data->green_light, &mat[3], &dx);
    get_moby_joint_matrix_in_level_r(m, 2, mat);
    FastVecScale(&dx, &mat[0], plasmabot_beam_bone_x_offset_gp);
    FastVecScale(&dy, &mat[1], plasmabot_beam_endpoint_bone_y_offset_gp);
    FastVecScale(&dz, &mat[2], plasmabot_beam_bone_z_offset_gp);
    FastVecAdd(&data->eyes[0], &mat[3], &dx);
    FastVecAdd(&data->eyes[0], &data->eyes[0], &dy);
    FastVecAdd(&data->eyes[0], &data->eyes[0], &dz);
    FastVecScale(&dy, &dy, -2.0f);
    FastVecAdd(&data->eyes[1], &data->eyes[0], &dy);
    add_late_draw_callback_r(draw_plasmabot_effect_quads_r, m);
}

extern Vec4 plasmabot_effect_quad_corners[];
extern f32 plasmabot_green_glow_camera_offset SDATA(plasmabot_green_glow_camera_offset);
extern f32 plasmabot_blue_light_camera_offset SDATA(plasmabot_blue_light_camera_offset);
extern f32 plasmabot_blue_light_size SDATA(plasmabot_blue_light_size);

/* Turns `m` so that a picture at m[3] faces the camera */
#define FACE_CAMERA()                             \
    FastVecSub(&m[0], oltanis_camera_pos, &m[3]); \
    vec_scale_to_length(&m[0], &m[0], 1.0f);      \
    FastVecCross(&m[1], &m[0], hero_gravity_dir); \
    vec_scale_to_length(&m[1], &m[1], -1.0f);     \
    FastVecCross(&m[2], &m[1], &m[0])

/* Draws the five lights of a Plasmabot: white for the jet, one red, one green, and two blue ones. */
void draw_plasmabot_effect_quads(Moby *moby) {
    PlasmabotVars *data = (PlasmabotVars *)moby->pvars;
    CornerQuad quad;
    Vec4 m[4];
    Vec4 to_camera;
    char *eye_1;
    char *green_light;
    char *eye_0;
    int i;
    int j;
    int alpha;

    qcopy(&m[3], &data->jet);
    m[3].f[3] = 1.0f;
    FACE_CAMERA();
    quad.tex0 = GetEffectTex(EFFECT_GLOW);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.color[3] = 0x80FFFFFF;
    quad.color[2] = 0x80FFFFFF;
    quad.color[1] = 0x80FFFFFF;
    quad.color[0] = 0x80FFFFFF;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    for (i = 0; i < 4; i++) {
        FastVecScale(&quad.corner[i], &plasmabot_effect_quad_corners[i], 0.4f);
        transform_vector(&quad.corner[i], &quad.corner[i], &m[0]);
    }
    draw_world_quad(&quad, 0, 0);

    qcopy(&m[3], &data->red_light);
    eye_1 = (char *)&data->eyes[1];
    FastVecSub(&m[0], oltanis_camera_pos, &m[3]);
    eye_0 = (char *)&data->eyes[0];
    green_light = (char *)&data->green_light;
    vec_scale_to_length(&m[0], &m[0], 1.0f);
    FastVecCross(&m[1], &m[0], hero_gravity_dir);
    vec_scale_to_length(&m[1], &m[1], -1.0f);
    FastVecCross(&m[2], &m[1], &m[0]);
    quad.color[3] = 0x202020FF;
    quad.color[2] = 0x202020FF;
    quad.color[1] = 0x202020FF;
    quad.color[0] = 0x202020FF;
    for (j = 0; j < 4; j++) {
        FastVecScale(&quad.corner[j], &plasmabot_effect_quad_corners[j], 0.2f);
        transform_vector(&quad.corner[j], &quad.corner[j], &m[0]);
    }
    draw_world_quad(&quad, 0, 0);

    qcopy(&m[3], green_light);
    FACE_CAMERA();
    FastVecScale(&to_camera, &m[0], plasmabot_green_glow_camera_offset);
    FastVecAdd(&m[3], &m[3], &to_camera);
    quad.color[3] = 0x4020FF20;
    quad.color[2] = 0x4020FF20;
    quad.color[1] = 0x4020FF20;
    quad.color[0] = 0x4020FF20;
    alpha = 64;
    for (j = 0; j < 4; j++) {
        FastVecScale(&quad.corner[j], &plasmabot_effect_quad_corners[j], 0.2f);
        transform_vector(&quad.corner[j], &quad.corner[j], &m[0]);
    }
    draw_world_quad(&quad, 0, 0);

    qcopy(&m[3], eye_0);
    FACE_CAMERA();
    FastVecScale(&to_camera, &m[0], plasmabot_blue_light_camera_offset);
    FastVecAdd(&m[3], &m[3], &to_camera);
    quad.color[3] = (alpha << 24) | 0xFF2020;
    quad.color[2] = (alpha << 24) | 0xFF2020;
    quad.color[1] = (alpha << 24) | 0xFF2020;
    quad.color[0] = (alpha << 24) | 0xFF2020;
    for (j = 0; j < 4; j++) {
        FastVecScale(&quad.corner[j], &plasmabot_effect_quad_corners[j], plasmabot_blue_light_size);
        transform_vector(&quad.corner[j], &quad.corner[j], &m[0]);
    }
    draw_world_quad(&quad, 0, 0);

    qcopy(&m[3], eye_1);
    FACE_CAMERA();
    FastVecScale(&to_camera, &m[0], plasmabot_blue_light_camera_offset);
    FastVecAdd(&m[3], &m[3], &to_camera);
    quad.color[3] = (alpha << 24) | 0xFF2020;
    quad.color[2] = (alpha << 24) | 0xFF2020;
    quad.color[1] = (alpha << 24) | 0xFF2020;
    quad.color[0] = (alpha << 24) | 0xFF2020;
    for (j = 0; j < 4; j++) {
        FastVecScale(&quad.corner[j], &plasmabot_effect_quad_corners[j], plasmabot_blue_light_size);
        transform_vector(&quad.corner[j], &quad.corner[j], &m[0]);
    }
    draw_world_quad(&quad, 0, 0);
}
extern f32 plasmabot_target_range SDATA(plasmabot_target_range);

extern s32 truncate_float_to_s32(f32);
extern s32 fast_dec_timer_r(s32 *) __asm__("func_001F9908");

/* A call of a Taunter makes the Plasmabot see further for 180 to 240 ticks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b17d8.c, FUN_L14_002b2ed8. */
void update_plasmabot_target_range(struct Moby *m) {
    PlasmabotVars *data = (PlasmabotVars *)m->pvars;

    if (data->info.taunter != 0) {
        data->alarm_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        data->info.taunter = 0;
    }
    fast_dec_timer_r(&data->alarm_timer);
    if (data->alarm_timer != 0) {
        data->sight_range = plasmabot_target_range + 6.0f;
    } else {
        data->sight_range = plasmabot_target_range;
    }
}
extern char hero_globals_base_x[] __asm__("D_0013E633");
extern float g_frame_time_x __asm__("D_0015EE6C") MACRO_ADDR;
extern float plasmabot_knockback_lift_factor SDATA(plasmabot_knockback_lift_factor);

extern int truncate_float_to_s32(float);

#define TURRET_SHOT_CLASS 880 /* of the machine-gun turret on Umbris; its hits do nothing to a Plasmabot */

/* Takes the hits on a Plasmabot, except those of other Plasmabots. */
void update_plasmabot_hits(char *moby) {
    Moby *m = (Moby *)moby;
    PlasmabotVars *d = (PlasmabotVars *)m->pvars;
    int hit_result;
    float damage;
    struct HitMessage *hit;
    int response;
    if (m->state == PLASMABOT_STARTS || m->state == PLASMABOT_DIES) {
        if (m->state == PLASMABOT_DIES) {
            m->hit_slot = MOBY_NO_HIT;
            StepColorFade(m, &d->color_fade);
        }
        return;
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    if (hit != 0 && hit->source != 0 &&
        (((Moby *)hit->source)->oclass == m->oclass || ((Moby *)hit->source)->oclass == TURRET_SHOT_CLASS)) {
        hit = 0;
    }
    response = ComputeHitResponse(m, hit, &d->info.health, 0, &hit_result, &damage, 0, 4);
    if (hit_result != HIT_RESULT_NONE && m->state != PLASMABOT_DIES) {
        d->info.health -= damage;
        if (d->info.health <= 0.0f)
            response = HIT_KILLS;
        switch (response) {
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET: {
                Knockback *knockback = &d->knockback;
                int ticks;
                float frame, rise_speed, speed;
                release_beam_slot_by_id(m);
                m->state = PLASMABOT_THROWN;
                ticks = scale_ticks(60);
                frame = g_frame_time_x;
                rise_speed = plasmabot_knockback_lift_factor * frame;
                speed = frame * 8.0f;
                d->info.hurt_timer = ticks;
                d->knockback.speed = speed;
                d->knockback.rise_speed = rise_speed;
                d->knockback.top_anim_time = 11.0f;
                d->knockback.land_anim_time = 29.0f;
                InitKnockback(m, knockback, fast_atan2(hit->push.f[0], hit->push.f[1]), PLASMABOT_ANIM_THROWN, 1, 0);
            }
                d->color_fade.color[0] = 250;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS: {
                float yaw;
                if (hit->flags & HIT_STRONG) {
                    m->state = PLASMABOT_BURSTS;
                } else {
                    m->state = PLASMABOT_DIES;
                }
                m->flags &= ~MOBY_IS_TARGET;
                {
                    int radius = truncate_float_to_s32(d->knockback.height * 1024.0f);
                    float speed = g_frame_time_x * 10.0f;
                    d->knockback.height = 0.3f;
                    d->knockback.speed = speed;
                    d->knockback.rise_speed = speed;
                    d->knockback.top_anim_time = 9.0f;
                    d->knockback.radius = radius;
                    d->knockback.land_anim_time = 15.0f;
                }
                yaw = fast_atan2(hit->push.f[0], hit->push.f[1]);
                InitKnockback(m, &d->knockback, yaw, PLASMABOT_ANIM_DIE, scale_ticks(5), 0);
                d->color_fade.color[0] = 250;
                if (VEHICLE_MODE(hero_globals_base_x) == HERO_AS_GIANT_CLANK) {
                    SetDeathBits(m, QUICK_BOLTS, -1);
                } else {
                    SetDeathBits(m, 0, -1);
                }
                m->collision = 0;
                break;
            }
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
        }
        StartColorFade(m, &d->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &d->color_fade);
}
extern char hero_globals_base[];
extern int *oltanis_paths[];
extern int FindNearestEligibleMoby_v(char *, char *, float, int, int, int *, int) __asm__("func_L00_00260FB0");

/* Looks for the target of a Plasmabot: in the place its sight_path goes around, within sight_range. The hero when
   there is none; lock.result says so. */
void update_plasmabot_target(char *moby) {
    PlasmabotVars *data = (PlasmabotVars *)((Moby *)moby)->pvars;
    LevelPath *place = (LevelPath *)oltanis_paths[data->sight_path];
    if (FindNearestEligibleMoby_v(moby, (char *)&data->lock, data->sight_range, 0, 0, place->points, place->count) !=
        LOCK_NONE) {
        if (data->sight_range < vec_distance_xy(&((Moby *)moby)->pos, &data->lock)) {
            data->lock.result = LOCK_NONE;
        }
    }
    if (*(int *)&data->lock.moby == 0) {
        *(int *)&data->lock.moby = *(int *)(&g_hero_moby);
    }
}
/* Takes a Plasmabot out of the level while it is in its hatch. */
void deactivate_plasmabot(char *moby) {
    unsigned short *field = &((Moby *)moby)->flags;
    *field = (*field | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF ^ MOBY_IS_TARGET);
    ((Moby *)moby)->collision = 0;
}
/* And brings it back. */
void activate_plasmabot(char *moby) {
    unsigned short *field = &((Moby *)moby)->flags;
    int collision;
    *field &= 0xFFFF ^ (MOBY_HIDDEN | MOBY_NO_ANIM);
    collision = ((Moby *)moby)->pclass->collision;
    *field |= MOBY_IS_TARGET;
    ((Moby *)moby)->collision = collision;
}

/* Puts a Plasmabot at the start of its path, and works out how long each piece of the path is. */
void plasmabot_start_path(char *moby) {
    PlasmabotVars *d = (PlasmabotVars *)((Moby *)moby)->pvars;
    LevelPath *path;
    int i;
    d->path_dist = 0.0f;
    d->path_point = 0;
    d->velocity[2] = d->path_dist;
    d->velocity[1] = d->path_dist;
    d->velocity[0] = d->path_dist;
    if (d->path == -1)
        return;
    path = (LevelPath *)oltanis_paths[d->path];
    for (i = 0; i < path->count; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
    }
}

extern float SteerAngleWithVelocity_r(float *p, float a, float *v, float b, float c,
                                      float d) __asm__("func_L00_0025CE58");
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float plasmabot_path_speed SDATA(plasmabot_path_speed);

/* Flies a Plasmabot along its path, out or home; 1 at the end. A spring pulls it after the point that moves along
   the path, and it turns the way that point goes. */
int follow_plasmabot_path(char *moby) {
    float goal[4];
    float from[4];
    float along[4];
    PlasmabotVars *data = (PlasmabotVars *)((Moby *)moby)->pvars;
    int at_end = sample_path(oltanis_paths[data->path], goal, &data->path_point, &data->path_dist, 0,
                             plasmabot_path_speed * g_frame_time * data->path_direction);
    float yaw;
    float acceleration;
    float speed;
    qcopy(from, &((Moby *)moby)->pos);
    Spring(&((Moby *)moby)->pos.x, &data->velocity[0], goal[0], 0.01f, 0.2f, 0.0f);
    Spring(&((Moby *)moby)->pos.y, &data->velocity[1], goal[1], 0.01f, 0.2f, 0.0f);
    FastVecSub(along, goal, from);
    yaw = fast_atan2(along[0], along[1]);
    acceleration = g_frame_time_sq * TURN_ACCELERATION;
    speed = g_frame_time * TURN_SPEED;
    SteerAngleWithVelocity_r(&((Moby *)moby)->rot.z, yaw, &data->turn_velocity, acceleration, acceleration, speed);
    return at_end != 0;
}
extern float frame_scale MACRO_ADDR;
extern float plasmabot_planar_drag SDATA(plasmabot_planar_drag);

/* Lets a Plasmabot glide until it stands. */
void plasmabot_glide(char *moby) {
    float f = (plasmabot_planar_drag - 1.0f) * frame_scale + 1.0f;
    PlasmabotVars *d = (PlasmabotVars *)((Moby *)moby)->pvars;
    d->velocity[0] = d->velocity[0] * f;
    d->velocity[1] = d->velocity[1] * f;
    ((Moby *)moby)->pos.x = ((Moby *)moby)->pos.x + d->velocity[0];
    ((Moby *)moby)->pos.y = ((Moby *)moby)->pos.y + d->velocity[1];
}

extern float SteerAngleWithVelocity_r2(float *, float, float *, float, float, float) __asm__("func_L00_0025CE58");

/* Turns the gun of a Plasmabot to yaw `yaw`, at most GUN_REACH to a side, and with `aim_down` also up or down to
   1.5 above the feet of the target, seen from the place of the Plasmabot. Returns how far the gun still has to turn. */
float update_plasmabot_aim_quaternion(char *moby, int aim_down, float yaw) {
    PlasmabotVars *d = (PlasmabotVars *)((Moby *)moby)->pvars;
    Moby *target = d->lock.moby;
    float turn = FastSubRots(yaw, ((Moby *)moby)->rot.z);
    if (turn > GUN_REACH)
        turn = GUN_REACH;
    else if (turn < -GUN_REACH)
        turn = -GUN_REACH;
    {
        float acceleration = g_frame_time_sq * TURN_ACCELERATION;
        SteerAngleWithVelocity_r2(&d->gun_yaw, turn, &d->gun_yaw_velocity, acceleration, acceleration,
                                  g_frame_time * TURN_SPEED);
    }
    build_axis_rotation_quaternion(&d->gun.quat, 2, d->gun_yaw);
    if (aim_down) {
        float feet[4];
        float to_feet[4];
        float pitch[4];
        float *to;
        float *pitch_quat;
        struct Hero *hero;
        float steep;
        qcopy(feet, &target->pos);
        hero = &g_hero;
        if (hero->moby == target)
            feet[2] = feet[2] - hero->ground_distance;
        to = to_feet;
        FastVecSub(to, feet, &((Moby *)moby)->pos);
        to_feet[2] = to_feet[2] + 1.5f;
        steep = -fast_atan2(vector_length_xy(to), to_feet[2]);
        SteerAngleWithVelocity_r2(&d->gun_pitch, steep, &d->gun_pitch_velocity, g_frame_time_sq * TURN_ACCELERATION,
                                  g_frame_time_sq * TURN_ACCELERATION, g_frame_time * TURN_SPEED);
        pitch_quat = pitch;
        build_axis_rotation_quaternion(pitch_quat, 1, d->gun_pitch);
        multiply_quaternions(&d->gun.quat, &d->gun.quat, pitch_quat);
    }
    return FastDiffRots(turn, d->gun_yaw);
}

extern float g_frame_time MACRO_ADDR;

/* Turns the head of a Plasmabot to yaw `yaw`. The head sits on the part that the gun turns, so that turn is taken back.
   */
void update_plasmabot_aim_joint_rotation(char *moby, float yaw) {
    PlasmabotVars *d = (PlasmabotVars *)((Moby *)moby)->pvars;
    float turn = -d->gun_yaw;
    float body_turn = FastSubRots(yaw, ((Moby *)moby)->rot.z);
    turn = FastAddRots(turn, -body_turn);
    if (turn > GUN_REACH)
        turn = GUN_REACH;
    else if (turn < -GUN_REACH)
        turn = -GUN_REACH;
    {
        float acceleration = g_frame_time_sq * TURN_ACCELERATION;
        SteerAngleWithVelocity(&d->head_yaw, &d->head_yaw_velocity, turn, acceleration, acceleration,
                               g_frame_time * TURN_SPEED);
    }
    build_axis_rotation_quaternion(&d->head.quat, 2, d->head_yaw);
}
extern int plasmabot_beam_cooldown_frames SDATA(plasmabot_beam_cooldown_frames);
extern short *oltanis_moby_groups[];

#define NO_GROUP 255 /* Moby.group */
extern char *oltanis_mobys MACRO_ADDR;

/* When one Plasmabot of a group begins to raise its gun, all of them wait plasmabot_beam_cooldown_frames. The last one
   in a group has the top bit of its number set. */
void reset_listed_plasmabot_beam_cooldowns(int idx) {
    short *p;
    if (idx != -1) {
        p = oltanis_moby_groups[idx];
        if (p != 0) {
            do {
                Moby *moby = oltanis_mobys + ((*(unsigned short *)p & 0x7FFF) << 8);
                PlasmabotVars *data = (PlasmabotVars *)moby->pvars;
                if (moby->oclass == MOBY_CLASS_PLASMABOT_28) {
                    data->cooldown = scale_ticks(plasmabot_beam_cooldown_frames);
                }
            } while (*p++ >= 0);
        }
    }
}
/* How many Plasmabots of a group raise their gun or fire */
int count_listed_plasmabots_preparing_or_sweeping_beam(int index) {
    int count = 0;
    unsigned short *ids;
    char *base;
    unsigned short id;
    if (index == -1)
        return 0;
    ids = (unsigned short *)oltanis_moby_groups[index];
    if (!ids)
        return 0;
    base = oltanis_mobys;
    do {
        Moby *m;
        id = *ids;
        m = (Moby *)(base + (id & 0x7FFF) * 256);
        if (m->oclass == MOBY_CLASS_PLASMABOT_28 &&
            (unsigned char)((unsigned char)*(char *)&m->state - PLASMABOT_RAISES_GUN) <= 1)
            ++count;
        ++ids;
    } while ((short)id >= 0);
    return count;
}
INCLUDE_ASM("asm/overlays", func_L14_002B4B84);
/* 0 when another Plasmabot of the group is just coming out of the hatch, else 1. */
int check_listed_plasmabots_not_starting_path_traversal(unsigned char *m) {
    unsigned short *p;
    /* FAKEMATCH: volatile: this byte loads before the table address (15/128 bytes differ without it). */
    if (*(volatile unsigned char *)&((Moby *)m)->group == NO_GROUP ||
        (p = (unsigned short *)oltanis_moby_groups[((Moby *)m)->group]) == 0)
        return 1;
    do {
        struct Moby *moby = (struct Moby *)(oltanis_mobys + ((*p & 0x7FFF) << 8));
        if (moby->oclass == MOBY_CLASS_PLASMABOT_28 && moby->state == PLASMABOT_JUMPS_OUT)
            return 0;
    } while ((short)*p++ >= 0);
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L14_002B4C2C);
extern float plasmabot_glow_quad_vertex_offsets[4][4];
extern float plasmabot_glow_quad_size SDATA(plasmabot_glow_quad_size);
extern float plasmabot_glow_camera_pull SDATA(plasmabot_glow_camera_pull);
extern float plasmabot_glow_camera_margin SDATA(plasmabot_glow_camera_margin);
extern u32 plasmabot_glow_color SDATA(plasmabot_glow_color);

/* Draws the glow of a Plasmabot: a picture that lies at its place, but nearer to the camera by up to
   plasmabot_glow_camera_pull, so that the ground does not hide it. */
void draw_plasmabot_glow_quad(Moby *m) {
    float pos[4];
    CornerQuad pk;
    float to_camera[4];
    float pull[4];
    float distance;
    u32 color;
    int j;
    qcopy(pos, &m->pos);
    pos[2] += 0.01f;
    pos[3] = 1.0f;
    pk.tex0 = GetEffectTex(EFFECT_GLOW);
    pk.tex1 = GS_TEX1_SMOOTH;
    pk.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    pk.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    FastVecSub(to_camera, oltanis_camera_pos, pos);
    distance = FastVecLength(to_camera);
    if (0.0f < distance) {
        float s = plasmabot_glow_camera_pull;
        float f = distance - plasmabot_glow_camera_margin;
        if (f < s) {
            s = f;
            if (f < 0.0f)
                s = 0.0f;
        }
        vec_scale_to_length(pull, to_camera, s);
        FastVecAdd(pos, pos, pull);
    }
    pk.uv[0][0] = 1.0f;
    pk.uv[0][1] = 1.0f;
    pk.uv[1][0] = 0.0f;
    pk.uv[1][1] = 1.0f;
    pk.uv[2][0] = 1.0f;
    pk.uv[2][1] = 0.0f;
    pk.uv[3][0] = 0.0f;
    pk.uv[3][1] = 0.0f;
    color = plasmabot_glow_color;
    pk.color[3] = color;
    pk.color[2] = color;
    pk.color[1] = color;
    pk.color[0] = color;
    for (j = 0; j < 4; j++) {
        FastVecScale(&pk.corner[j], plasmabot_glow_quad_vertex_offsets[j], plasmabot_glow_quad_size);
        FastVecAdd(&pk.corner[j], &pk.corner[j], pos);
    }
    draw_world_quad(&pk, 0, 0);
}
extern u8 hero_vehicle_mode[];
extern Camera *oltanis_current_camera; /* the camera of Oltanis */

/* The hatch the Plasmabots come out of (MOBY_CLASS_PLASMABOT_HATCH) */
typedef struct PlasmabotHatchVars {
    s32 opens_for_race; /* 0x00: it opens while the camera shows the grind race that comes */
    s32 race_delay; /* 0x04: ticks at 60 a second before it does so */
    s32 timer; /* 0x08 */
} PlasmabotHatchVars;

enum PlasmabotHatchState {
    HATCH_IS_SHUT = 0,
    HATCH_WAITS_FOR_RACE = 1,
    HATCH_OPENS_FOR_RACE = 2,
    HATCH_OPEN_FOR_RACE = 3,
    HATCH_DONE = 4, /* after the pictures of the race it stays shut for good */
    HATCH_OPENS = 5, /* for a Plasmabot */
    HATCH_IS_OPEN = 6,
    HATCH_CLOSES = 7
};

enum PlasmabotHatchAnim { HATCH_ANIM_SHUT = 0, HATCH_ANIM_OPEN = 1, HATCH_ANIM_STAY_OPEN = 2, HATCH_ANIM_CLOSE = 3 };

/* The hatch opens when a Plasmabot asks for it (request_plasmabot_hatch_open), or as part of the pictures before
   the grind race. It is not solid while the hero is Giant Clank.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002b17d8.c, FUN_L14_002d96e0. */
void plasmabot_hatch_update(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    PlasmabotHatchVars *data = (PlasmabotHatchVars *)m->pvars;
    if (hero_vehicle_mode[0] == HERO_AS_GIANT_CLANK) {
        m->collision = 0;
    } else {
        m->collision = m->pclass->collision;
    }
    switch (m->state) {
        case HATCH_IS_SHUT:
            if (data->opens_for_race != 0 && oltanis_current_camera->id == CAMERA_ID_RACE_INTRO) {
                m->state = HATCH_WAITS_FOR_RACE;
                data->timer = scale_ticks(data->race_delay);
            }
            break;
        case HATCH_WAITS_FOR_RACE:
            if (fast_dec_timer(&data->timer) != 0) {
                m->state = HATCH_OPENS_FOR_RACE;
                MobySetAnimation(m, HATCH_ANIM_OPEN, 0);
            }
            break;
        case HATCH_OPENS_FOR_RACE:
            if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0) {
                m->state = HATCH_OPEN_FOR_RACE;
                MobySetAnimation(m, HATCH_ANIM_STAY_OPEN, 0);
            }
            break;
        case HATCH_OPEN_FOR_RACE:
            if (oltanis_current_camera->id != CAMERA_ID_RACE_INTRO) {
                MobySetAnimation(m, HATCH_ANIM_SHUT, 0);
                m->state = HATCH_DONE;
            }
            break;
        case HATCH_DONE:
            break;
        case HATCH_OPENS:
            if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0) {
                m->state = HATCH_IS_OPEN;
                MobySetAnimation(m, HATCH_ANIM_STAY_OPEN, 0);
            }
            break;
        case HATCH_IS_OPEN:
            if (fast_dec_timer(&data->timer) != 0) {
                MobySetAnimation(m, HATCH_ANIM_CLOSE, 0);
                m->state = HATCH_CLOSES;
            }
            break;
        case HATCH_CLOSES:
            if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0) {
                m->state = HATCH_IS_SHUT;
                MobySetAnimation(m, HATCH_ANIM_SHUT, 0);
            }
            break;
    }
}

/* Asks hatch number `i` to be open for one second more; opens it when it is shut. 1 when it is open. */
int request_plasmabot_hatch_open(int i) {
    Moby *hatch = (Moby *)(oltanis_mobys + i * 256);
    PlasmabotHatchVars *data = (PlasmabotHatchVars *)hatch->pvars;
    int is_open = 0;
    if (hatch->state == HATCH_IS_SHUT) {
        hatch->state = HATCH_OPENS;
        MobySetAnimation(hatch, HATCH_ANIM_OPEN, 0);
    } else {
        is_open = hatch->state == HATCH_IS_OPEN;
    }
    data->timer = scale_ticks(60);
    return is_open;
}
/* A piece of a dead Plasmabot (MOBY_CLASS_PLASMABOT_DEBRIS) */
typedef struct PlasmabotDebrisVars {
    Vec4 velocity; /* 0x00: per frame */
    f32 spin[3]; /* 0x10: per frame */
    u8 pad_1C[4];
    s32 timer; /* 0x20 */
    Moby *owner; /* 0x24: it flies through that one */
} PlasmabotDebrisVars;

/* The level lies between 0 and 1023 on each axis; what comes this close to the edge is deleted. */
#define LEVEL_EDGE_LOW 2.0f
#define LEVEL_EDGE_HIGH 1021.0f

/* Slows a part of a speed down as `drag` says, at any frame rate */
#define DRAG(speed, drag) speed *= ((drag) - 1.0f) * frame_scale + 1.0f

extern f32 g_frame_scale_sq MACRO_ADDR;
extern float plasmabot_debris_drag_min_speed SDATA(plasmabot_debris_drag_min_speed);
extern float plasmabot_debris_drag SDATA(plasmabot_debris_drag);
extern float plasmabot_debris_gravity SDATA(plasmabot_debris_gravity);

extern float oltanis_zero_vector[] MACRO_ADDR;

/* The piece flies, turns and falls. It explodes on what it touches, or at the end of its time. */
void plasmabot_death_debris_update(Moby *moby) {
    PlasmabotDebrisVars *vars = (PlasmabotDebrisVars *)moby->pvars;
    int i;
    int spin;
    int alpha;
    int color;
    float size;
    float speed;
    Particle *particle;
    DriftingGlowData *glow;

    if (random_integer_below(2) != 0) {
        add_late_draw_callback((void (*)(void))draw_spinning_debris, moby);
    }
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    speed = absolute_float(vars->velocity.f[0]);
    if (plasmabot_debris_drag_min_speed * frame_scale < speed) {
        DRAG(vars->velocity.f[0], plasmabot_debris_drag);
    }
    speed = absolute_float(vars->velocity.f[1]);
    if (plasmabot_debris_drag_min_speed * frame_scale < speed) {
        DRAG(vars->velocity.f[1], plasmabot_debris_drag);
    }
    if (vars->velocity.f[2] > 0.0f) {
        DRAG(vars->velocity.f[2], plasmabot_debris_drag);
    }
    vars->velocity.f[2] -= plasmabot_debris_gravity * g_frame_scale_sq;
    moby->rot.x = FastAddRots(moby->rot.x, vars->spin[0]);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin[1]);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin[2]);

    if (moby->pos.x < LEVEL_EDGE_LOW || LEVEL_EDGE_HIGH < moby->pos.x || moby->pos.y < LEVEL_EDGE_LOW ||
        LEVEL_EDGE_HIGH < moby->pos.y || moby->pos.z < LEVEL_EDGE_LOW || LEVEL_EDGE_HIGH < moby->pos.z) {
        DeleteMoby(moby);
        return;
    }
    if (fast_dec_timer(&vars->timer) != 0 || coll_sphere(0.5f, &moby->pos, 0, vars->owner) != 0) {
        spawn_explosion(moby, &vars->velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 1.0f, 0.5f, 9.0f, 1.0f, 0, 15.0f, 1, 5,
                        -1, 0);
        coll_sphere(1.0f, &moby->pos, 0, (void *)g_hero_moby);
        DeleteMoby(moby);
        return;
    }
    spawn_spark_particle(&moby->pos, oltanis_zero_vector, 0x4F007FFF, 0x1FFFFFFF,
                         random_int_between(scale_ticks(10), scale_ticks(20)), 1, 60000.0f);
    for (i = 0; i < 2; i++) {
        spin = random_integer_below(6);
        if (random_integer_below(2) != 0)
            spin = -spin;
        size = random_float_between(40000.0f, 100000.0f);
        color = random_int_between(48, 255);
        alpha = 0x60000000;
        particle = (Particle *)spawn_drifting_glow_particle(&moby->pos, 0.025f, 1.0f, 1.0f, spin, oltanis_zero_vector,
                                                            size, color | ((color << 16) | ((color << 8) | alpha)));
        if (particle != 0) {
            particle->blend = PART_BLENDS;
            glow = (DriftingGlowData *)particle->data;
            particle->timer = scale_ticks(60);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 96;
            glow->max_timer = particle->timer;
        }
    }
}
extern float plasmabot_debris_min_speed SDATA(plasmabot_debris_min_speed);
extern float plasmabot_debris_max_speed SDATA(plasmabot_debris_max_speed);
extern float plasmabot_debris_min_rise SDATA(plasmabot_debris_min_rise);
extern float plasmabot_debris_max_rise SDATA(plasmabot_debris_max_rise);

/* Throws a piece off `owner`, away from the hero and up, starting at `pos`. The two speeds up are named "spin" in the
   data. */
unsigned char *spawn_plasmabot_death_debris(char *owner, char *pos) {
    Moby *m = CreateMoby(MOBY_CLASS_PLASMABOT_DEBRIS);
    PlasmabotDebrisVars *d;
    char *g;
    float vec[8];
    if (m != 0) {
        d = (PlasmabotDebrisVars *)m->pvars;
        d->owner = owner;
        qcopy(&m->pos, pos);
        m->rot.z = ((Moby *)owner)->rot.z;
        m->state = 0;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        g = hero_pos;
        FastVecSub(vec, &m->pos, g);
        g = g + 0x210; /* hero_gravity_dir */
        vec[2] = 0.0f;
        vec_scale_to_length(
            vec, vec,
            random_float_between(plasmabot_debris_min_speed * frame_scale, plasmabot_debris_max_speed * frame_scale));
        FastVecCross(vec + 4, g, vec); /* KEPT: nothing uses it */
        rotate_vector_around_axis(&d->velocity, vec, g, randf_sym(DEG(20), DEG(60)));
        d->velocity.f[2] =
            random_float_between(plasmabot_debris_min_rise * frame_scale, plasmabot_debris_max_rise * frame_scale);
        d->spin[0] = randf_sym(0.0f, DEG(0.5));
        d->spin[1] = randf_sym(DEG(3), DEG(8));
        d->spin[2] = randf_sym(0.0f, DEG(1));
        d->timer = scale_ticks(200);
        moby_build_matrix(m);
    }
    return (unsigned char *)m;
}
extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_scale_sq MACRO_ADDR;
extern void spawn_burning_debris_trail_r(struct Moby *) __asm__("func_L14_002E17B8");
extern s32 g_hero_moby;
extern s32 fast_dec_timer_r2(s32 *) __asm__("func_001F9908");

extern void spawn_explosion_r(struct Moby *, void *, void *, f32, f32, s32, s32, s32, f32, f32, f32, f32, s32, f32, s32,
                              s32, s32, s32) __asm__("func_L00_0025F4A8");
extern void DeleteMoby_r(struct Moby *) __asm__("func_0020D678");

extern LevelRail *oltanis_rails MACRO_ADDR; /* the rails of the grind race */

/* A burning piece (MOBY_CLASS_BURNING_DEBRIS) */
typedef struct PathDebrisVars {
    struct Moby *owner; /* 0x00: it flies through that one */
    s32 timer; /* 0x04 */
    f32 path_speed; /* 0x08: per frame */
    s32 path; /* 0x0C: number in oltanis_rails */
    s32 path_point; /* 0x10 */
    f32 path_dist; /* 0x14: from that point */
    f32 offset_x; /* 0x18: how far it went this frame */
    f32 offset_y; /* 0x1C */
    f32 spin_x; /* 0x20: per frame */
    f32 spin_y; /* 0x24 */
    f32 spin_z; /* 0x28 */
    u8 pad2C[4];
    f32 velocity[3]; /* 0x30: per frame, of one that is thrown */
} PathDebrisVars;
extern f32 burning_debris_gravity SDATA(burning_debris_gravity);
extern f32 burning_debris_drag SDATA(burning_debris_drag);
extern f32 burning_debris_drag_min_speed SDATA(burning_debris_drag_min_speed);

/* On a path the piece slides along a rail of the grind race and explodes at the end of its time. Thrown, it flies,
   turns and falls until it touches something or its time is over.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b17d8.c, FUN_L14_002dfd10. */
void burning_debris_update(struct Moby *moby) {
    PathDebrisVars *data = (PathDebrisVars *)moby->pvars;
    Vec4 probe;
    f32 vec[4];
    f32 *velocity;
    void *points;
    f32 speed;

    if (moby->state == DEBRIS_ON_PATH) {
        points = oltanis_rails[data->path].spline;
        qcopy(&probe, &moby->pos);
        sample_path(points, &moby->pos, &data->path_point, &data->path_dist, 0, data->path_speed);
        FastVecSub(vec, &moby->pos, &probe);
        data->offset_x = vec[0];
        data->offset_y = vec[1];
        spawn_burning_debris_trail_r(moby);
        if (fast_dec_timer_r2(&data->timer) == 0)
            return;
        vec_scale_to_length(vec, vec, 0.5f);
        qcopy(&probe, &moby->pos);
        probe.f[2] += 0.25f;
        Sound_PlayClassSound(1, 0, moby, data->owner->oclass);
        spawn_explosion_r(moby, vec, &probe, 0.0f, 0.0f, 5, 2, 4, 1.0f, 0.5f, 9.0f, 1.0f, -1, 15.0f, 0, 3, -1, 0);
        coll_sphere(1.0f, &moby->pos, 0, (void *)g_hero_moby);
        DeleteMoby_r(moby);
        return;
    }
    velocity = data->velocity;
    FastVecAdd(&moby->pos, &moby->pos, velocity);
    speed = absolute_float(data->velocity[0]);
    if (burning_debris_drag_min_speed * frame_scale < speed)
        DRAG(data->velocity[0], burning_debris_drag);
    speed = absolute_float(data->velocity[1]);
    if (burning_debris_drag_min_speed * frame_scale < speed)
        DRAG(data->velocity[1], burning_debris_drag);
    if (data->velocity[2] > 0.0f)
        DRAG(data->velocity[2], burning_debris_drag);
    data->velocity[2] -= burning_debris_gravity * g_frame_scale_sq;
    moby->rot.x = FastAddRots(moby->rot.x, data->spin_x);
    moby->rot.y = FastAddRots(moby->rot.y, data->spin_y);
    moby->rot.z = FastAddRots(moby->rot.z, data->spin_z);
    if (moby->pos.x < LEVEL_EDGE_LOW || LEVEL_EDGE_HIGH < moby->pos.x || moby->pos.y < LEVEL_EDGE_LOW ||
        LEVEL_EDGE_HIGH < moby->pos.y || moby->pos.z < LEVEL_EDGE_LOW || LEVEL_EDGE_HIGH < moby->pos.z) {
        DeleteMoby_r(moby);
        return;
    }
    vec_scale_to_length(vec, &moby->rot_row2, 0.52f);
    FastVecAdd(&probe, &moby->pos, vec);
    if (fast_dec_timer_r2(&data->timer) != 0 || coll_sphere(0.5f, &probe, 0, data->owner) != 0) {
        Sound_PlayClassSound(0, 0, moby, data->owner->oclass);
        spawn_explosion_r(moby, velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 1.0f, 0.5f, 9.0f, 1.0f, -1, 15.0f, 0, 3, -1,
                          0);
        coll_sphere(1.0f, &moby->pos, 0, (void *)g_hero_moby);
        DeleteMoby_r(moby);
        return;
    }
    if (random_integer_below(2) != 0)
        spawn_burning_debris_trail_r(moby);
}

extern float burning_debris_min_speed SDATA(burning_debris_min_speed);
extern float burning_debris_max_speed SDATA(burning_debris_max_speed);
extern float burning_debris_min_rise SDATA(burning_debris_min_rise);
extern float burning_debris_max_rise SDATA(burning_debris_max_rise);

/* Throws a burning piece off `owner`. DEBRIS_ON_PATH: it slides along the rail of the racer `owner` at *scale per
   second. Other modes: it is thrown away from the hero, and `scale` is not used. */
unsigned char *spawn_burning_debris(char *owner, float *scale, int mode) {
    Moby *m = CreateMoby(MOBY_CLASS_BURNING_DEBRIS);
    unsigned char *pos;
    if (m != 0) {
        PathDebrisVars *d = (PathDebrisVars *)m->pvars;
        float vec[8];
        pos = (unsigned char *)&m->pos;
        qcopy(pos, &((Moby *)owner)->pos);
        m->rot.z = ((Moby *)owner)->rot.z;
        m->state = mode;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        d->owner = (Moby *)owner;
        if (m->state == DEBRIS_ON_PATH) {
            int index;
            LevelRail *rails;
            int *fields = (int *)d;
            d->timer = scale_ticks(90);
            rails = oltanis_rails;
            d->path_speed = *scale * g_frame_time;
            index = *(int *)(((char *)((Moby *)owner)->pvars) + 0x60); /* the rail of the racer */
            fields[5] = 0; /* path_dist, path and path_point */
            fields[3] = index;
            fields[4] = 0;
            find_nearest_path_point(rails[index].spline, pos, vec, fields + 4, fields + 5, 0, 20.0f, 5.0f,
                                    d->path_dist);
        } else {
            float angle;
            d->timer = scale_ticks(200);
            FastVecSub(vec, pos, hero_pos);
            vec[2] = 0.0f;
            vec_scale_to_length(
                vec, vec,
                random_float_between(burning_debris_min_speed * frame_scale, burning_debris_max_speed * frame_scale));
            FastVecCross(vec + 4, hero_pos + 0x210, vec); /* KEPT: nothing uses it */
            angle = randf_sym(DEG(33), DEG(80));
            rotate_vector_around_axis(d->velocity, vec, hero_pos + 0x210, angle); /* 0x210: hero_gravity_dir */
            d->velocity[2] =
                random_float_between(burning_debris_min_rise * frame_scale, burning_debris_max_rise * frame_scale);
            d->spin_x = randf_sym(0.0f, DEG(0.5));
            d->spin_y = randf_sym(DEG(3), DEG(8));
            d->spin_z = randf_sym(0.0f, DEG(1));
        }
        moby_build_matrix(m);
    }
    return (unsigned char *)m;
}
extern Particle *spawn_flicker_particle_r2(void *, void *, int, Moby *) __asm__("func_L00_002757E8");

extern void spawn_spark_particle_r(void *, void *, int, int, int, int, float) __asm__("func_L00_0026DA50");
extern Particle *spawn_drifting_glow_particle_r(void *, float, float, float, int, void *, float,
                                                int) __asm__("func_L00_0026DEA0");
extern unsigned char oltanis_zero_vector_r2[] __asm__("D_L14_0015F660") MACRO_ADDR;
extern float frame_scale_r __asm__("D_0015EE60") MACRO_ADDR;

/* The fire that a burning piece trails: flames at its place, and a spark and a cloud of smoke at its end. */
void spawn_burning_debris_trail(Moby *m) {
    Vec4 pos;
    Vec4 dir;
    Vec4 vel;
    Vec4 off;
    PathDebrisVars *data;
    Particle *p;
    Particle *smoke;
    FlickerData *fade;
    int i;
    int spin;
    int grey;
    int alpha;
    float size;

    data = (PathDebrisVars *)m->pvars;
    vec_scale_to_length(&dir, &m->rot_row2, 0.2f);
    FastVecAdd(&pos, &m->pos, &dir);
    random_spherical_offset(&vel, 0.005f, 0.03f);
    p = spawn_flicker_particle_r2(&pos, &vel, 127, m);
    if (p != 0) {
        p->size = random_float_between(6000.0f, 32000.0f);
    }
    for (i = 0; i < 3; i++) {
        float step;
        int color;
        p = spawn_flicker_particle_r2(&pos, oltanis_zero_vector_r2, 127, m);
        if (p == 0) {
            continue;
        }
        fade = (FlickerData *)p->data;
        if (i == 2 && random_integer_below(8) == 0) {
            p->size = 180000.0f;
        } else {
            p->size = random_float_between(80000.0f, 120000.0f);
        }
        p->timer = scale_ticks(2);
        step = 1.0f / IntToFloat(p->timer);
        color = 0x7F7F7F;
        fade->mode = FLICKER_AT_MOBY;
        fade->color = color;
        fade->inv_life = step;
    }
    vel.f[0] = data->offset_x;
    vel.f[1] = data->offset_y;
    vel.f[2] = 0.0f;
    vel.f[3] = 1.0f;
    if (m->state == DEBRIS_ON_PATH) {
        vec_scale_to_length(&dir, &m->rot_row2, 0.95f);
    } else {
        vec_scale_to_length(&dir, &m->rot_row2, 1.15f);
        vel.f[2] = frame_scale_r * 0.03f;
    }
    FastVecAdd(&pos, &m->pos, &dir);
    off.f[0] = FastCos(m->rot.z) * 0.3f;
    off.f[1] = FastSin(m->rot.z) * 0.3f;
    off.f[2] = 0.0f;
    FastVecAdd(&pos, &pos, &off);
    if (m->state == DEBRIS_IS_THROWN) {
        pos.f[0] += randf_sym(0.0f, 0.1f);
        pos.f[1] += randf_sym(0.0f, 0.1f);
    }
    spawn_spark_particle_r(&pos, &vel, 0x4F007FFF, 0x1FFFFFFF, random_int_between(scale_ticks(10), scale_ticks(20)), 1,
                           60000.0f);
    spin = random_integer_below(6);
    if (random_integer_below(2) != 0) {
        spin = -spin;
    }
    size = random_float_between(60000.0f, 140000.0f);
    grey = random_int_between(48, 255);
    alpha = 0x60000000;
    smoke = spawn_drifting_glow_particle_r(&pos, 0.025f, 1.0f, 1.0f, spin, &vel, size,
                                           grey | ((grey << 16) | ((grey << 8) | alpha)));
    if (smoke != 0) {
        DriftingGlowData *glow;
        glow = (DriftingGlowData *)smoke->data;
        smoke->blend = PART_BLENDS;
        smoke->timer = scale_ticks(60);
        glow->state = GLOW_FADES_OUT_FROM_MAX;
        glow->max_alpha = 96;
        glow->max_timer = smoke->timer;
    }
}

/* ---- MineBot of Oltanis and Kalebo III; its update is in the file of the level ---- */

typedef struct MineBotVars {
    u8 pad_00[208];
    s32 path_point; /* 0xD0 */
    f32 path_dist; /* 0xD4: from that point */
    s32 path; /* 0xD8: the way in, when the hero comes into its cuboid */
    s32 other_path; /* 0xDC: the way out, for one that brings a mine */
    u8 pad_E0[4];
    f32 velocity[3]; /* 0xE4: per frame */
    f32 turn_velocity; /* 0xF0 */
    Moby *mine; /* 0xF4: what it carries, 0 when it let go */
    u8 pad_F8[4];
    s32 mode; /* 0xFC: 1: it comes without a mine, and stays */
} MineBotVars;

/* Puts the MineBot at the start of its path, and works out how long each piece of its paths is. */
void minebot_start_path(Moby *moby) {
    MineBotVars *data = (MineBotVars *)moby->pvars;
    LevelPath *p;
    int i;
    p = (LevelPath *)oltanis_paths[data->path];
    for (i = 0; i < p->count - 1; i++) {
        p->points[i].w = fast_vec_dist(&p->points[i], &p->points[i + 1]);
    }
    data->path_point = 0;
    data->path_dist = 0.0f;
    qcopy(&moby->pos, &p->points[0]);
    moby->rot.z = fast_atan2(p->points[1].x - p->points[0].x, p->points[1].y - p->points[0].y);
    data->turn_velocity = data->velocity[0] = data->velocity[1] = data->velocity[2] = 0.0f;
    if (data->mode != 1) {
        p = (LevelPath *)oltanis_paths[data->other_path];
        for (i = 0; i < p->count - 1; i++) {
            p->points[i].w = fast_vec_dist(&p->points[i], &p->points[i + 1]);
        }
    }
}
extern float minebot_mine_forward SDATA(minebot_mine_forward);
extern float minebot_mine_up SDATA(minebot_mine_up);

/* Holds the mine that the MineBot carries at its place: a little in front of it and above it, along its own
   axes. */
void minebot_carry_mine(Moby *moby) {
    MineBotVars *data = (MineBotVars *)moby->pvars;
    float offset[4];
    if (data->mine != 0) {
        Vec4f *pos;
        vec_scale_to_length(offset, &moby->rot_row0, minebot_mine_forward);
        FastVecAdd(&data->mine->pos, &moby->pos, offset);
        vec_scale_to_length(offset, &moby->rot_row2, minebot_mine_up);
        pos = &data->mine->pos;
        FastVecAdd(pos, pos, offset);
    }
}
extern float oltanis_zero_vector[] MACRO_ADDR;
extern float minebot_jet_first_offset_forward SDATA(minebot_jet_first_offset_forward);
extern float minebot_jet_first_offset_up SDATA(minebot_jet_first_offset_up);
extern float minebot_jet_second_offset_forward SDATA(minebot_jet_second_offset_forward);
extern float minebot_jet_second_offset_up SDATA(minebot_jet_second_offset_up);
extern int minebot_jet_color SDATA(minebot_jet_color);

/* The lights of the jet of the MineBot, behind it and above its place: an orange cloud at one point and three white
   lights at another.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b17d8.c, FUN_L14_002feca8. */
void spawn_minebot_jet(Moby *m) {
    float off[4];
    float pos[4];
    int i;
    int j;
    int spin;
    int life;
    float size;
    FastVecScale(off, &m->rot_row0, minebot_jet_first_offset_forward);
    FastVecAdd(pos, &m->pos, off);
    FastVecScale(off, &m->rot_row2, minebot_jet_first_offset_up);
    FastVecAdd(pos, pos, off);
    for (i = 0; i < 2; i++) {
        Particle *part;
        DriftingGlowData *glow;
        spin = random_integer_below(16);
        part = spawn_drifting_glow_particle(pos, 0.2f, 1.0f, 0.9f, random_integer_below(2) == 0 ? spin : -spin,
                                            oltanis_zero_vector, 100000.0f, minebot_jet_color);
        if (part) {
            glow = (DriftingGlowData *)part->data;
            part->timer = scale_ticks(12);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = part->timer;
        }
    }
    FastVecScale(off, &m->rot_row0, minebot_jet_second_offset_forward);
    FastVecAdd(pos, &m->pos, off);
    FastVecScale(off, &m->rot_row2, minebot_jet_second_offset_up);
    FastVecAdd(pos, pos, off);
    spin = 16;
    life = scale_ticks(2);
    size = 80000.0f;
    for (j = 0; j < 3; j++) {
        Particle *part;
        DriftingGlowData *glow;
        part = spawn_drifting_glow_particle(pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (part) {
            glow = (DriftingGlowData *)part->data;
            part->timer = life;
            part->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = part->timer;
        }
        spin = -spin;
        size -= 20000.0f;
        life *= 2;
    }
}
extern struct Hero g_hero;
extern s32 g_current_level_index MACRO_ADDR;
extern f32 g_frame_scale_sq MACRO_ADDR;
/* The mine of the MineBot, MOBY_CLASS_MINE_933; some are placed in the level without a MineBot. */
typedef struct FloatMineVars {
    struct Moby *minebot; /* 0x00: who carries it, or 0 */
    f32 rest_z; /* 0x04: the height it stays at, -1 when not known yet */
    f32 z_speed; /* 0x08 */
    f32 phase; /* 0x0C: of its light, an angle */
    f32 spin[3]; /* 0x10: per frame */
} FloatMineVars;

enum FloatMineState {
    MINE_CARRIED = 0, /* or it starts */
    MINE_WAITS = 1, /* minebot_update_l14 sets it when the MineBot lets go (let_minebot_mine_go) */
    MINE_IS_GONE = 2 /* it exploded and comes back when nobody sees its place */
};

#define MINE_HEIGHT 0.7f /* over the ground */
#define MINE_LOOKS_FOR (HIT_HURTS_ENEMIES & ~0x100000)

/* A bound to tell the mines of the level from those that a MineBot brought (assumed): only the first come back. */
extern char *oltanis_mobys_end MACRO_ADDR;
extern float floating_mine_glow_phase_step_gp SDATA(floating_mine_glow_phase_step_gp);
extern float probe_ground_height_v(float, void *, int) __asm__("func_00214358");
extern void Spring_r(float *, float *, float, float, float, float) __asm__("func_L00_0025C918");
extern HitMessage *MobyGetHitMessage_r(struct Moby *, int, int) __asm__("func_L00_0025B478");

extern int ComputeHitResponse_r(struct Moby *, HitMessage *, MobyTargetInfo *, int, int *, int, int,
                                int) __asm__("func_L00_0025B4D0");

extern int FastBSphereCheck_r(float *, float) __asm__("func_L00_00200290");

/* The mine turns, glows, and explodes on a hit or when the hero touches it; then it hurts the hero too. On Kalebo III
   it floats, and one that a MineBot brought goes away when the hero is not on a rail.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b17d8.c, FUN_L14_002ff640. */
void minebot_mine_update(struct Moby *moby) {
    FloatMineVars *vars = (FloatMineVars *)moby->pvars;
    union {
        MobyTargetInfo info;
        float sphere[4];
    } scratch;
    float vel[4];
    int hit_result;
    HitMessage *hit;
    float wave;
    int red;
    int green;

    switch (moby->state) {
        case MINE_CARRIED:
            vars->rest_z = -1.0f;
            if (vars->minebot == 0) {
                moby->pos.z = probe_ground_height_v(0.5f, &moby->pos, 0) + MINE_HEIGHT;
                vars->spin[0] = random_float_between(DEG(0.6), DEG(1.2));
                vars->spin[1] = random_float_between(DEG(0.4), DEG(0.8));
                vars->spin[2] = random_float_between(DEG(0.2), DEG(0.4));
                moby->state = MINE_WAITS;
            } else if ((s8)vars->minebot->state < 0) {
                moby->state = MINE_WAITS;
            }
            break;
        case MINE_WAITS: {
            if (g_current_level_index == LEVEL_KALEBO3) {
                if (vars->rest_z < 0.0f)
                    vars->rest_z = probe_ground_height_v(0.5f, &moby->pos, 0) + MINE_HEIGHT;
                Spring_r(&moby->pos.z, &vars->z_speed, vars->rest_z, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f,
                         0.0f);
                if ((char *)moby > oltanis_mobys_end && g_hero.state.control_mode != HERO_MODE_GRIND)
                    goto remove;
            }
            hit = MobyGetHitMessage_r(moby, MINE_LOOKS_FOR, 0);
            FastMemZero16(&scratch.info, 64);
            scratch.info.max_health = 1;
            scratch.info.health = 1.0f;
            scratch.info.aim_height = 0.5f;
            scratch.info.look_height = 7;
            scratch.info.pad_3B = 255;
            ComputeHitResponse_r(moby, hit, &scratch.info, 0, &hit_result, 0, 0, 4);
            if ((hit_result >= HIT_RESULT_HIT && hit != 0 && ((Moby *)hit->source)->oclass != MOBY_CLASS_PATH_MINE) ||
                g_hero.coll_hit_moby == (u8 *)moby) {
                clear_vector(vel);
                Moby_PlaySound(0, 0, moby);
                if (g_hero.coll_hit_moby == (u8 *)moby)
                    spawn_explosion(moby, vel, &moby->pos, 3.0f, 1.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1, 15.0f, 1,
                                    1, -1, 0);
                else
                    spawn_explosion(moby, vel, &moby->pos, 0.0f, 0.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1, 15.0f, 1,
                                    1, -1, 0);
                if ((char *)moby < oltanis_mobys_end) {
                    moby->state = MINE_IS_GONE;
                    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    moby->hit_slot = MOBY_NO_HIT;
                    moby->collision = 0;
                    moby->update_dist = 255;
                    return;
                }
            remove:
                DeleteMoby(moby);
                return;
            }
            break;
        }
        case MINE_IS_GONE: {
            qcopy(scratch.sphere, &moby->pos);
            scratch.sphere[3] = 3.0f;
            if (FastBSphereCheck_r(scratch.sphere, 64.0f) == -1) {
                moby->state = MINE_WAITS;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
            }
            break;
        }
    }
    vars->phase = FastAddRots(vars->phase, floating_mine_glow_phase_step_gp);
    wave = FastSin(vars->phase);
    red = truncate_float_to_s32(wave * 48.0f) + 0xCF;
    green = truncate_float_to_s32(wave * 32.0f) + 0x30;
    moby->glow_color = green << 16 | (0xFF000000 | green << 8) | red;
    moby->rot.x = FastAddRots(moby->rot.x, vars->spin[0]);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin[1]);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin[2]);
}

/* Makes the mine that the MineBot `owner` carries. */
unsigned char *spawn_minebot_mine(Moby *owner, char *pos) {
    Moby *m = CreateMoby(MOBY_CLASS_MINE_933);
    if (m != 0) {
        FloatMineVars *d = (FloatMineVars *)m->pvars;
        d->minebot = owner;
        d->z_speed = 0.0f;
        d->phase = 0.0f;
        d->rest_z = -1.0f;
        d->spin[0] = random_float_between(DEG(0.6), DEG(1.2));
        d->spin[1] = random_float_between(DEG(0.4), DEG(0.8));
        d->spin[2] = random_float_between(DEG(0.2), DEG(0.4));
        qcopy(&m->pos, pos);
        m->rot.z = owner->rot.z;
        m->state = MINE_CARRIED;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        moby_build_matrix(m);
    }
    return m;
}
/* The MineBot lets go of its mine, so that it falls or waits: MINE_WAITS. */
void let_minebot_mine_go(Moby *moby) {
    moby->state = MINE_WAITS;
}
/* ---- Electric beam of Oltanis, Quartu and the fleet ---- */

/* ElectricBeamVars is in pvars/electric_beam.h, draw_electric_beam in vendor_beam.c. */
enum ElectricBeamState {
    BEAM_STARTS = 0,
    BEAM_ON_CALL = 1, /* waits for l14_electric_beam_pending_pulse_count; nothing known sets it */
    BEAM_IS_OFF = 2,
    BEAM_IS_ON = 3
};

/* Four switches for testing, all 0 in the game, and a number of pulses to give. */
extern short l14_electric_beam_update_disabled;
extern short electric_beam_damage_disabled_gp;
extern short l14_electric_beam_pending_pulse_count;
extern short electric_beam_anim_disabled;
extern short electric_beam_fade_end_ticks_s __asm__("D_L14_00162198");
extern short electric_beam_draw_disabled;
extern LevelCuboid *l14_cuboids_t __asm__("D_L14_001601AC") MACRO_ADDR;

extern void start_electric_beam_pulse(char *);

extern void apply_electric_beam_damage(char *);
extern void update_electric_beam_animation(char *);

/* The beam is on for some time and off for some time. It is drawn as pulses, one after the other.
   BUG (assumed): it hurts the hero while it is off too, as only the distance is looked at. */
void electric_beam_update(Moby *m) {
    ElectricBeamVars *vars = (ElectricBeamVars *)m->pvars;
    float sphere[4] __attribute__((aligned(16)));
    int state;
    int ticks;
    if (m->state != BEAM_STARTS) {
        qcopy(sphere, &m->pos);
        sphere[3] = vars->radius;
        if (FastBSphereCheck(sphere, 52.0f) < 0) {
            return;
        }
    }
    if (*(int *)&l14_electric_beam_update_disabled != 0) {
        return;
    }
    state = m->state;
    switch (state) {
        case BEAM_STARTS:
            start_electric_beam_pulse(m);
            vars->timer = scale_ticks(vars->first_off_ticks);
            m->state = BEAM_IS_OFF;
            vars->radius = FastVecLength(&l14_cuboids_t[vars->cuboid].axis[1]);
            vars->trace_up = 1;
            vars->trace_down = 1;
            break;
        case BEAM_ON_CALL:
            if (*(int *)&l14_electric_beam_pending_pulse_count != 0) {
                if (vars->pulse == 0) {
                    *(int *)&l14_electric_beam_pending_pulse_count = *(int *)&l14_electric_beam_pending_pulse_count - 1;
                    start_electric_beam_pulse(m);
                }
            }
            break;
        case BEAM_IS_OFF:
            if (FastDecTimer(&vars->timer) != 0) {
                m->state = BEAM_IS_ON;
                vars->timer = scale_ticks(vars->on_ticks);
                start_electric_beam_pulse(m);
            }
            break;
        case BEAM_IS_ON:
            if (FastDecTimer(&vars->timer) != 0) {
                if (vars->off_ticks != 0) {
                    m->state = BEAM_IS_OFF;
                    ticks = vars->off_ticks;
                } else {
                    ticks = vars->on_ticks;
                }
                vars->timer = scale_ticks(ticks);
            } else if (vars->pulse == 0) {
                start_electric_beam_pulse(m);
            }
            break;
    }
    if (*(int *)&electric_beam_damage_disabled_gp == 0) {
        if (vec_distance_xy(&m->pos, hero_pos) < 10.0f) {
            apply_electric_beam_damage(m);
        }
    }
    if (vars->pulse != 0) {
        if (*(int *)&electric_beam_anim_disabled == 0) {
            update_electric_beam_animation(m);
        }
        if (*(int *)&electric_beam_fade_end_ticks_s < vars->pulse) {
            if (*(int *)&electric_beam_draw_disabled != 0) {
                return;
            }
            add_late_draw_callback(draw_electric_beam, m);
        }
    }
}
extern int truncate_float_to_s32(float);

extern LevelCuboid *l14_cuboids MACRO_ADDR;
extern float g_frame_time;
extern int electric_beam_min_pulse_duration_frames_gp SDATA(electric_beam_min_pulse_duration_frames_gp);
extern int electric_beam_max_pulse_duration_frames_gp SDATA(electric_beam_max_pulse_duration_frames_gp);
extern float electric_beam_displacement_radius_gp SDATA(electric_beam_displacement_radius_gp);
extern float electric_beam_max_point_speed_gp SDATA(electric_beam_max_point_speed_gp);
extern int electric_beam_spark_start_color_gp SDATA(electric_beam_spark_start_color_gp);
extern int electric_beam_spark_end_color_gp SDATA(electric_beam_spark_end_color_gp);
extern float electric_beam_spark_size SDATA(electric_beam_spark_size);
extern int electric_beam_spark_tex_a SDATA(electric_beam_spark_tex_a);
extern int electric_beam_spark_tex_b SDATA(electric_beam_spark_tex_b);

void start_electric_beam_pulse(char *m);
#define BEAM_STILL 3 /* so many points at each end start on the line; the third is moved by the one after it */
#define THIRD 0.333f

/* Starts a pulse: a new crooked line along the y axis of the cuboid, with four branches. Unless the camera is nearer
   than 4, sparks fly along the line and from the ends of two branches. Everything is a place in the cuboid; each point
   drifts a little during the pulse. */
void start_electric_beam_pulse(char *moby) {
    ElectricBeamVars *beam = (ElectricBeamVars *)((Moby *)moby)->pvars;
    Vec4 path[BEAM_POINTS];
    Vec4 path_steps[BEAM_POINTS];
    Vec4 work, delta;
    Vec4 matrix[4];
    LevelCuboid *cuboid;
    float length;
    int low, high, duration;
    int i, j, k, branch;

    /* KEPT: the sum in this order as numbers; &l14_cuboids[] adds the other way round. */
    cuboid = (LevelCuboid *)((beam->cuboid << 7) + (int)l14_cuboids);
    {
        int ticks = electric_beam_min_pulse_duration_frames_gp;
        cuboid->pos.f[3] = 1.0f;
        low = scale_ticks(ticks);
    }
    high = scale_ticks(electric_beam_max_pulse_duration_frames_gp);
    duration = random_int_between(low, high);
    beam->pulse = (short)duration;
    beam->full_pulse = (short)duration;
    length = FastVecLength(&l14_cuboids[beam->cuboid].axis[1]);
    length = length + length;

    for (i = 0; i < BEAM_POINTS; i++) {
        float y_offset = IntToFloat(i);
        float last = IntToFloat(BEAM_POINTS - 1);
        float y;
        y_offset = y_offset / last;
        y_offset = (0.5f - y_offset) * length;
        if (i < BEAM_STILL || i > BEAM_POINTS - 1 - BEAM_STILL) {
            clear_vector(&path[i]);
            clear_vector(&path_steps[i]);
        } else {
            random_vector(&path[i], 0.0f, electric_beam_displacement_radius_gp);
            random_vector(&path_steps[i], 0.0f, electric_beam_max_point_speed_gp * g_frame_time);
        }
        y = path[i].f[1];
        path[i].f[3] = 1.0f;
        path[i].f[1] = y + y_offset;
    }

    for (j = 0; j < BEAM_POINTS; j++) {
        if (j == 0 || j == BEAM_POINTS - 1) {
            qcopy(&beam->point[j], &path[j]);
            qcopy(&beam->velocity[j], &path_steps[j]);
        } else {
            FastVecAdd(&work, &path[j - 1], &path[j]);
            FastVecAdd(&work, &work, &path[j + 1]);
            FastVecScale(&beam->point[j], &work, THIRD);
            FastVecAdd(&work, &path_steps[j - 1], &path_steps[j]);
            FastVecAdd(&work, &work, &path_steps[j + 1]);
            FastVecScale(&beam->velocity[j], &work, THIRD);
        }
    }

    for (branch = 0; branch < BEAM_BRANCHES; branch++) {
        int start;
        float spread = electric_beam_displacement_radius_gp;
        random_vector(&work, spread, spread);
        start = truncate_float_to_s32(random_float_between((float)branch * 6.0f, (float)(branch + 1) * 6.0f)) + 4;
        beam->branch_at[branch] = (unsigned char)start;
        qcopy(&beam->branch[0][branch], &beam->point[start]);
        qcopy(&beam->branch_velocity[0][branch], &beam->velocity[start]);
        for (k = 1; k < BEAM_BRANCH_POINTS; k++) {
            random_vector(&delta, 0.1f, 0.1f);
            random_vector(&beam->branch_velocity[k][branch], 0.0f, electric_beam_max_point_speed_gp * g_frame_time);
            FastVecAdd(&beam->branch[k][branch], &beam->branch[k - 1][branch], &work);
            FastVecAdd(&beam->branch[k][branch], &beam->branch[k][branch], &delta);
        }
    }

    if (vec_distance_xy(&l14_cuboids[beam->cuboid].pos, oltanis_camera_pos) >= 4.0f) {
        int texture;
        int l;
        euler_to_matrix(matrix, &l14_cuboids[beam->cuboid].rot);
        qcopy(&matrix[3], &l14_cuboids[beam->cuboid].pos);
        for (l = 0; l < BEAM_POINTS; l += 8) {
            int life;
            Vec4 *p = &beam->point[l];
            transform_vector(&work, p, matrix);
            qcopy(&delta, &p[BEAM_POINTS]); /* its velocity */
            delta.f[3] = electric_beam_spark_size;
            texture = random_integer_below(2) ? electric_beam_spark_tex_a : electric_beam_spark_tex_b;
            life = scale_ticks(random_integer_below(10) + 20);
            PartType02Spawn(&work, &delta, &delta, electric_beam_spark_start_color_gp, electric_beam_spark_end_color_gp,
                            l >> 1, 15, life, texture);
        }
        for (k = 0; k < 2; k++) {
            int life, unused_texture;
            transform_vector(&work, &beam->branch[3][k], matrix);
            qcopy(&delta, &beam->branch_velocity[3][k]);
            delta.f[3] = electric_beam_spark_size;
            /* KEPT: this draw of a number is not used */
            unused_texture = random_integer_below(2) ? electric_beam_spark_tex_a : electric_beam_spark_tex_b;
            life = scale_ticks(random_integer_below(10) + 20);
            PartType02Spawn(&work, &delta, &delta, electric_beam_spark_start_color_gp, electric_beam_spark_end_color_gp,
                            beam->branch_at[k] >> 1, 15, life, electric_beam_spark_tex_b);
        }
    }
}

extern int electric_beam_color_transition_countdown_gp SDATA(electric_beam_color_transition_countdown_gp);
extern int electric_beam_fade_end_ticks SDATA(electric_beam_fade_end_ticks);
extern int electric_beam_transition_color_gp SDATA(electric_beam_transition_color_gp);
extern int electric_beam_initial_color_gp SDATA(electric_beam_initial_color_gp);
extern int electric_beam_final_color_gp SDATA(electric_beam_final_color_gp);

/* One frame of the pulse: moves the points, holds the branches on the line, and works out the colour, which goes over
   three colours to nothing. */
void update_electric_beam_animation(char *moby) {
    ElectricBeamVars *d = (ElectricBeamVars *)((Moby *)moby)->pvars;
    if (d->pulse != 0) {
        int i;
        int j;
        int k;
        int branch;
        d->pulse--;
        for (i = 4; i < 27; i++) {
            FastVecAdd(&d->point[i], &d->point[i], &d->velocity[i]);
        }
        for (j = 0; j < 4.0f; j++) {
            for (k = 1; k < BEAM_BRANCH_POINTS; k++) {
                FastVecAdd(&d->branch[k][j], &d->branch[k][j], &d->branch_velocity[k][j]);
            }
        }
        for (branch = 0; branch < BEAM_BRANCHES; branch++) {
            qcopy_nc(&d->branch[0][branch], &d->point[d->branch_at[branch]]);
        }
    }
    {
        int left = d->pulse;
        if (electric_beam_color_transition_countdown_gp < left) {
            float part = IntToFloat(left - electric_beam_color_transition_countdown_gp) /
                         IntToFloat(d->full_pulse - electric_beam_color_transition_countdown_gp);
            d->color = FastTweenColor(electric_beam_transition_color_gp, electric_beam_initial_color_gp, part);
        } else if (electric_beam_fade_end_ticks < left) {
            float part = IntToFloat(left - electric_beam_fade_end_ticks) /
                         IntToFloat(electric_beam_color_transition_countdown_gp - electric_beam_fade_end_ticks);
            d->color = FastTweenColor(electric_beam_final_color_gp, electric_beam_transition_color_gp, part);
        } else {
            d->color = 0;
        }
    }
}
extern char hero_pos[];
extern LevelCuboid *l14_cuboids_r __asm__("D_L14_001601AC") MACRO_ADDR;
extern u8 oltanis_coll_hit_point_r[] __asm__("D_L14_00174660");

extern int coll_line_r(void *, void *, int, void *, void *) __asm__("func_L00_001EFFF0");

/* Hurts what stands in the beam: four lines, damage_radius from its middle to four sides. A hit pushes away from the
   beam. The beam ends at the first wall on each side of the middle; each side is looked at until a wall is found.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/vendor/003015d0.c, FUN_L14_00302538. */
void apply_electric_beam_damage(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    ElectricBeamVars *d = (ElectricBeamVars *)m->pvars;
    HitInfo hit;
    Vec4 dir, to_hero, base, end_a, end_b, from, to, off;
    f32 dot, len;

    if (d->damage_radius == 0.0f)
        return;
    hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
    hit.damage = 1.0f;
    hit.has_push = 1;
    hit.source = m;
    clear_vector(&hit);
    hit.push.f[2] = 1.0f;
    hit.strength = 1;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.kind = HIT_KIND_BLAST;
    hit.source_class = m->oclass;
    dir.f[0] = FastCos(m->rot.z);
    dir.f[1] = FastSin(m->rot.z);
    dir.f[2] = 0.0f;
    FastVecSub(&to_hero, hero_pos, &m->pos);
    to_hero.f[2] = 0.0f;
    dot = FastVecDot(&dir, &to_hero);
    if (FastVecLength(&to_hero) != 0.0f) {
        if (dot < 0.0f)
            FastVecScale(&dir, &dir, -1.0f);
        hit.push.f[0] = dir.f[0];
        hit.push.f[1] = dir.f[1];
    }
    qcopy_nc(&base, &l14_cuboids_r[d->cuboid].pos);
    if (d->trace_up) {
        FastVecAdd(&end_a, &base, &l14_cuboids_r[d->cuboid].axis[1]);
        if (coll_line_r(&base, &end_a, 0, m, 0)) {
            FastVecSub(&from, oltanis_coll_hit_point_r, &base);
            len = FastVecLength(&from);
            FastVecScale(&from, &from, len * 0.98f / len);
            FastVecAdd(&d->end[0], &base, &from);
            d->trace_up = 0;
        } else {
            qcopy(&d->end[0], &end_a);
        }
    }
    if (d->trace_down) {
        FastVecSub(&end_b, &base, &l14_cuboids_r[d->cuboid].axis[1]);
        if (coll_line_r(&base, &end_b, 0, m, 0)) {
            FastVecSub(&from, oltanis_coll_hit_point_r, &base);
            len = FastVecLength(&from);
            FastVecScale(&from, &from, len * 0.98f / len);
            FastVecAdd(&d->end[1], &base, &from);
            d->trace_down = 0;
        } else {
            qcopy(&d->end[1], &end_b);
        }
    }
    qcopy(&end_a, &d->end[0]);
    qcopy(&end_b, &d->end[1]);
    vec_scale_to_length(&off, &l14_cuboids_r[d->cuboid].axis[0], d->damage_radius);
    FastVecAdd(&from, &end_a, &off);
    FastVecAdd(&to, &end_b, &off);
    coll_line_r(&from, &to, COLL_NO_LEVEL, m, &hit);
    FastVecSub(&from, &end_a, &off);
    FastVecSub(&to, &end_b, &off);
    coll_line_r(&from, &to, COLL_NO_LEVEL, m, &hit);
    vec_scale_to_length(&off, &l14_cuboids_r[d->cuboid].axis[2], d->damage_radius);
    FastVecAdd(&from, &end_a, &off);
    FastVecAdd(&to, &end_b, &off);
    coll_line_r(&from, &to, COLL_NO_LEVEL, m, &hit);
    FastVecSub(&from, &end_a, &off);
    FastVecSub(&to, &end_b, &off);
    coll_line_r(&from, &to, COLL_NO_LEVEL, m, &hit);
}
extern int oltanis_beam_slot_owners[] MACRO_ADDR;
extern int oltanis_beam_slot_states[] MACRO_ADDR;

/* ---- Plasma beams, as Plasmabots and others fire them ---- */

/* oltanis_beam_slot_states; the rest of the slots is in follow_camera.c. */
enum BeamSlotState {
    SLOT_IS_FREE = 0,
    SLOT_IS_TAKEN = 1, /* the owner does not fire yet */
    SLOT_FIRES_FIRST = 2, /* set_beam_origin_transform_and_endpoint was called this frame, for the first time */
    SLOT_FIRES = 3, /* and again */
    SLOT_WAS_DRAWN = 4 /* when that is not called again by the next frame, the beam ends */
};

/* The moby that keeps the three plasma beams of Oltanis (Quartu has the class too): it draws those that fire, and frees
   the ones that stopped or whose owner is gone. beam_slot_controller_update does the same on the first Veldin, but does
   not look whether the owner is gone. */
void beam_slots_update(Moby *m) {
    int i;
    int j;
    int drawn;
    int state;

    switch (m->state) {
        case MOBY_STARTS:
            for (j = 0; j < 3; j++) {
                oltanis_beam_slot_states[j] = SLOT_IS_FREE;
                oltanis_beam_slot_owners[j] = 0;
            }
            m->state = MOBY_RUNS;
            m->update_dist = 255;
            break;
        case MOBY_RUNS:
            drawn = 0;
            for (i = 0; i < 3; i++) {
                state = oltanis_beam_slot_states[i];
                if (state == SLOT_IS_TAKEN) {
                    if ((signed char)((Moby *)oltanis_beam_slot_owners[i])->state < 0) {
                        oltanis_beam_slot_states[i] = SLOT_IS_FREE;
                        oltanis_beam_slot_owners[i] = 0;
                    }
                } else if (state == SLOT_WAS_DRAWN) {
                    release_beam_slot(i);
                } else if (state != SLOT_IS_FREE) {
                    drawn++;
                    update_beam_slot(oltanis_beam_slot_owners[i], i);
                    oltanis_beam_slot_states[i] = SLOT_WAS_DRAWN;
                }
            }
            if (drawn != 0) {
                add_late_draw_callback(draw_active_beam_slots, m);
            }
            break;
    }
}
