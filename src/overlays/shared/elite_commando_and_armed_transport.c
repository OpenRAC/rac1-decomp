/* Enemies of Kalebo III (16) and of the second visit to Veldin (18): the elite commando of the Blargs (class
   BLARG_ELITE_COMMANDO, 638) that flies with a jet pack, and the transport (ARMED_TRANSPORT, 1356) that brings up to
   four of them and fires rockets. Also their rockets (classes 49 and 50), and the barrier of a grind rail
   (GRINDRAIL_BARRIER, 1443). Starts at 0x002A1B58. */
#include "common.h"
#include "callees.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "asm_functions/shared_levels.h"
#include "data/level_16.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/level.h"
#include "enums/moby_class.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/partupd.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/sentrybot.h"
#include "overlays/l16_kalebo3/gadgetron_ceo_and_env_maps.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/cheat.h"
#include "structs/hit_message.h"
#include "structs/color_fade.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/moby_anim.h"
#include "structs/path.h"
#include "pvars/rocket.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "enums/game_mode.h"

#define PI_SHORT 3.14159f /* half a turn; DEG(180) is another float */
#define NO_GROUP 255 /* Moby.group */
#define KALEBO3_PATH(number) ((LevelPath *)kalebo3_path_table[number])

extern char gSkillPoints[];
extern Hero g_hero;
extern char voice_pool[];

/* Moby.pvars of the elite commando */
typedef struct EliteCommandoVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Knockback knockback; /* 0x70 */
    TargetLock target; /* 0xD0 */
    s32 path; /* 0x120: it flies between the first two points, in the paths of the level; below 0 it stays */
    f32 range; /* 0x124: it does not see a target farther away, unless pursuit_timer runs */
    s32 is_passenger; /* 0x128: an armed transport brings it */
    s32 sight_path; /* 0x12C: the edge of the place where it sees targets, in the same paths; below 0: anywhere */
    JointTurn joints[3]; /* 0x130: two that turn the body to the target, each half the way, and the arm with the gun */
    Vec4A goal; /* 0x2B0: where it flies after it left the transport; w: its height with the sway */
    Vec4A base_pos; /* 0x2C0: where it is without the sway; for a passenger, in the transport, and w is its yaw there */
    Moby *transport; /* 0x2D0 */
    f32 speed; /* 0x2D4: per frame */
    f32 turn_velocity; /* 0x2D8 */
    s16 timer; /* 0x2DC */
    u16 shots; /* 0x2DE: loops of the animation of shooting */
    s32 pursuit_timer; /* 0x2E0: after a hit on one of its group; while it runs, it sees the target from anywhere */
    f32 sway_rate_z; /* 0x2E4: how far each sway goes on in a frame; the names say which axis moves */
    f32 sway_z; /* 0x2E8 */
    f32 sway_size; /* 0x2EC */
    f32 sway_rate_x; /* 0x2F0 */
    f32 sway_x; /* 0x2F4 */
    f32 sway_rate_y; /* 0x2F8 */
    f32 sway_y; /* 0x2FC */
    s16 node; /* 0x300: the point of the path it flies to */
    s16 move_timer; /* 0x302: while it has no target, until it flies to the other point */
    s32 voice; /* 0x304: of the sound of its flight */
    s32 only_wrench; /* 0x308: 1: nothing but the wrench has hit it */
} EliteCommandoVars;

/* Moby.state of the elite commando */
enum EliteCommandoState {
    COMMANDO_STARTS = 0,
    COMMANDO_JUMPS_OFF = 1, /* out of the transport, and to its place */
    COMMANDO_HOVERS = 2,
    COMMANDO_MOVES = 3, /* to the other point of its path, without a target */
    COMMANDO_AIMS = 4,
    COMMANDO_FIRES = 5,
    COMMANDO_STATE_6 = 6, /* does nothing; nothing sets it */
    COMMANDO_MOVES_TO_FIRE = 7,
    COMMANDO_HIT = 8,
    COMMANDO_FALLS_DEAD = 9,
    COMMANDO_IS_PASSENGER = 10
};

/* Animations of the elite commando */
enum EliteCommandoAnim {
    COMMANDO_ANIM_HOVER = 0,
    COMMANDO_ANIM_FLY = 1,
    COMMANDO_ANIM_AIM = 2,
    COMMANDO_ANIM_FIRE = 3,
    COMMANDO_ANIM_FLY_LEFT = 4, /* right when it is mirrored */
    COMMANDO_ANIM_FLY_RIGHT = 5,
    COMMANDO_ANIM_HIT = 6,
    COMMANDO_ANIM_DIE = 7
};

/* Moby.pvars of the rocket of the armed transport */
struct HomingProjectileVars {
    Vec4A velocity; /* 0x00: as it was fired, per frame */
    Vec4A target_pos; /* 0x10 */
    s32 timer; /* 0x20: until it flies its own way to the target */
    f32 speed; /* 0x24: per frame */
    f32 yaw_offset; /* 0x28: it flies so far beside the way to the target, by chance */
    f32 pitch_offset; /* 0x2C */
    s32 timer_start; /* 0x30 */
    s32 passed_camera; /* 0x34: 1: it has made its sound near the camera */
};

#define TRANSPORT_SEATS 4

/* Moby.pvars of the armed transport */
struct ArmedTransportVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    TargetLock target; /* 0x70 */
    s32 passengers[TRANSPORT_SEATS]; /* 0xC0: elite commandos, in the mobys of the level, below 0 none */
    s32 fight_path; /* 0xD0: the edge of the place where it sees targets; -1: it does not fight. See path_out */
    s32 wake_path; /* 0xD4: the edge of the place where the hero makes it come, -1: at once */
    s32 path_in; /* 0xD8: -1: it is there from the start. All four are in the paths of the level */
    s32 path_out; /* 0xDC: -1: it stays */
    JointTurn door_turn; /* 0xE0 */
    s32 crash_timer; /* 0x160 */
    s32 fire_timer; /* 0x164 */
    s32 path_node; /* 0x168 */
    f32 node_part; /* 0x16C: 0 to 1, how far it is from that point to the next */
    f32 speed; /* 0x170: per frame */
    f32 node_length; /* 0x174: of the first piece of the path, used for all */
    f32 turn_velocity; /* 0x178 */
    f32 door_angle; /* 0x17C: joint 2: assumed to be a door, it opens for the passengers */
    f32 door_velocity; /* 0x180 */
    s32 unload_timer; /* 0x184 */
    f32 tilt_velocity; /* 0x188: a hit tilts it */
    f32 sway; /* 0x18C */
    s32 voice; /* 0x190: of the sound of its flight, -1 none */
    f32 base_z; /* 0x194: its height without the sway */
};

/* Moby.state of the armed transport */
enum ArmedTransportState {
    TRANSPORT_STARTS = 0,
    TRANSPORT_WAITS = 1, /* hidden, until the hero comes */
    TRANSPORT_FLIES_IN = 2,
    TRANSPORT_UNLOADS = 3,
    TRANSPORT_TURNS = 4, /* to the way out */
    TRANSPORT_FLIES_OUT = 5,
    TRANSPORT_AIMS = 6,
    TRANSPORT_FIRES = 7,
    TRANSPORT_CRASHES = 8
};

/* Moby.pvars of the barrier of a grind rail */
struct GrindrailBarrierVars {
    u8 pad_00[8];
    f32 yaw; /* 0x08: of the ring */
    f32 phase; /* 0x0C: where the light on the ring is, 0 to 1 */
    f32 beam_angles[4]; /* 0x10: of the four quads inside */
    s32 trigger_group; /* 0x20: the buttons that switch it off, a group of mobys of the level, -1 none */
    s32 voice; /* 0x24 */
};

/* ---- Rockets ---- */

/* Makes a rocket (class ROCKET_49) for an elite commando, hidden in its first frame. `velocity` is per frame.
   Its update is in sentrybot.c. */
char *spawn_blarg_elite_commando_rocket(char *owner, float *velocity, char *pos) {
    Moby *moby = CreateMoby(MOBY_CLASS_ROCKET_49);
    if (moby != 0) {
        RocketVars *data;
        float flat_speed;
        float pitch;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        moby->spawn_frame = ((Moby *)owner)->spawn_frame;
        moby->scale = moby->scale * 3.0f;
        qcopy(&moby->pos, pos);
        data = (RocketVars *)moby->pvars;
        qcopy(&data->velocity, velocity);
        data->life = scale_ticks(240);
        data->owner = (Moby *)owner;
        data->sound_played = 0;
        moby->rot.z = fast_atan2(velocity[0], velocity[1]);
        flat_speed = vector_length_xy(velocity);
        pitch = fast_atan2(flat_speed, velocity[2]);
        moby->rot.y = -pitch;
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    }
    return moby;
}

extern void spawn_explosion_v(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");

extern char kalebo3_camera_pos[];
#define ROCKET_MAX_PITCH DEG(70)

/* Rocket of the armed transport (class ROCKET_50): one frame. It leaves the way it was fired and turns in timer_start
   frames to the way to the target, which is where that was when it was fired. It explodes at the target or at what it
   hits first. Once, near the camera, it makes a sound. */
void armed_transport_rocket_update(Moby *m) {
    float desired[4], next[4], delta[4], blend[4];
    struct HomingProjectileVars *d = (struct HomingProjectileVars *)m->pvars;
    void *remaining;
    float yaw, pitch;
    if (d->passed_camera == 0 && fast_vec_dist(&m->pos, kalebo3_camera_pos) < 15.0f) {
        d->passed_camera = 1;
        Sound_PlayClassSound(5, 0, (int)m, MOBY_CLASS_ARMED_TRANSPORT);
    }
    if (m->state != 0)
        return;
    spawn_rocket_trail(m);
    FastVecSub(delta, &d->target_pos, &m->pos);
    yaw = fast_atan2(delta[0], delta[1]);
    pitch = fast_atan2(vector_length_xy(delta), delta[2]);
    yaw = FastAddRots(yaw, d->yaw_offset);
    pitch = FastAddRots(pitch, d->pitch_offset);
    if (pitch > ROCKET_MAX_PITCH)
        pitch = ROCKET_MAX_PITCH;
    else if (pitch < -ROCKET_MAX_PITCH)
        pitch = -ROCKET_MAX_PITCH;
    BuildSphericalOffset(desired, d->speed, yaw, pitch);
    if (fast_dec_timer(&d->timer) == 0) {
        float left = IntToFloat(d->timer);
        float whole = IntToFloat(d->timer_start);
        lerp_vector(blend, desired, &d->velocity, left / whole);
        FastVecAdd(next, &m->pos, blend);
        m->rot.z = fast_atan2(blend[0], blend[1]);
        m->rot.y = -fast_atan2(vector_length_xy(blend), blend[2]);
    } else {
        FastVecAdd(next, &m->pos, desired);
        m->rot.z = yaw;
        m->rot.y = pitch;
    }
    remaining = delta;
    if (coll_line(&m->pos, next, 0, m, 0) != 0 || FastVecLength(remaining) < d->speed) {
        if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK)
            MobySphereHitDirectional((int)m, 2.0f, &m->pos, HIT_HURTS_HERO | 2, 2.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
        Sound_PlayClassSound(4, 0, (int)m, MOBY_CLASS_ARMED_TRANSPORT);
        spawn_explosion_v(m, &d->velocity, &m->pos, 4.0f, 4.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, -1, 1.0f, 15.0f, 1, 1, -1,
                          0);
        DeleteMoby(m);
    } else
        qcopy(&m->pos, next);
}

extern float rocket_50_spawn_max_yaw_deg SDATA(rocket_50_spawn_max_yaw_deg);
extern float rocket_50_spawn_max_pitch_deg SDATA(rocket_50_spawn_max_pitch_deg);

/* Makes a rocket for the armed transport, hidden in its first frame. `velocity` is how it is fired, per frame; it needs
   `time` frames to turn to the target. How far beside the straight way it flies is random. */
char *spawn_rocket_50_moby(char *owner, char *velocity, void *pos, void *target, int time) {
    Moby *m = CreateMoby(MOBY_CLASS_ROCKET_50);
    struct HomingProjectileVars *d;
    float speed, max_yaw, yaw, max_pitch;
    if (m) {
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = 0;
        m->spawn_frame = ((Moby *)owner)->spawn_frame;
        m->scale = m->scale * 3.0f;
        qcopy(&m->pos, pos);
        d = (struct HomingProjectileVars *)m->pvars;
        qcopy(&d->velocity, velocity);
        qcopy(&d->target_pos, target);
        d->timer_start = time;
        d->timer = time;
        speed = FastVecLength(velocity);
        max_yaw = rocket_50_spawn_max_yaw_deg;
        d->speed = speed;
        yaw = random_float_between(-max_yaw, max_yaw) * DEG_TO_RAD;
        max_pitch = rocket_50_spawn_max_pitch_deg;
        d->yaw_offset = yaw;
        d->pitch_offset = random_float_between(0.0f, max_pitch) * DEG_TO_RAD;
        d->passed_camera = 0;
        m->rot.z = fast_atan2(*(float *)velocity, *(float *)(velocity + 4));
        m->rot.y = -fast_atan2(vector_length_xy(velocity), *(float *)(velocity + 8));
        m->visible = 0;
        m->flags |= MOBY_HIDDEN;
    }
    return m;
}

extern void emit_blarg_elite_commando_death_particles();
extern void update_blarg_elite_commando_joint_aim();
extern void emit_blarg_elite_commando_joint_sparks();
extern void update_blarg_elite_commando_damage_and_pursuit(char *);

extern int truncate_float_to_s32(float);

extern float advance_blarg_elite_commando_base_position_update(char *, void *, int) __asm__("func_L16_002D5280");

extern void select_blarg_elite_commando_movement_animation(char *);

extern char *spawn_blarg_elite_commando_rocket(char *, float *, char *);

extern int Moby_PlaySound_update(int, int, void *) __asm__("func_0022ED80");

extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int kalebo3_game_mode MACRO_ADDR;
extern int kalebo3_cutscene_scene_id;

/* Switches of three parts of the update; nothing in this file changes them. */
extern int blarg_elite_commando_bobbing_and_voice_enabled_gp SDATA(blarg_elite_commando_bobbing_and_voice_enabled_gp);
extern int blarg_elite_commando_joint_aim_enabled_gp SDATA(blarg_elite_commando_joint_aim_enabled_gp);
extern int blarg_elite_commando_joint_sparks_enabled_gp SDATA(blarg_elite_commando_joint_sparks_enabled_gp);

/* ---- Elite commando ---- */

#define COMMANDO_FLY_SPEED 5.0f /* per second */
#define COMMANDO_ROCKET_SPEED 20.0f
#define COMMANDO_LOOPS 3 /* of the animation of shooting, three rockets each; it stops early in the third one */

/* Elite commando: one frame. It hovers with a soft sway. With a target it flies to the other point of its path, or
   stays where it has none, and fires seven rockets. Without one it flies from point to point now and then. Those that
   come in the armed transport wait in it until that lets them out. On Veldin it goes when scene 3, 4 or 5 plays. */
void blarg_elite_commando_update(char *moby) {
    Moby *m = (Moby *)moby;
    float target[4], temp[4], delta[4];
    EliteCommandoVars *d = (EliteCommandoVars *)m->pvars;
    Moby *enemy;
    float distance, angle;
    float *heading, *movement;
    int ticks;
    int cls;
    update_blarg_elite_commando_damage_and_pursuit(moby);
    enemy = d->target.moby;
    cls = enemy->oclass;
    if (cls == MOBY_CLASS_RATCHET || cls == MOBY_CLASS_GIANT_CLANK) {
        qcopy(target, &g_hero.motion.near_ground_point);
    } else {
        qcopy(target, &enemy->pos);
    }
    if (gCheats[CHEAT_BIG_HEAD_ENEMIES])
        set_joint_turn_cheat_scale(&d->joints[0], 2.5f);
    switch (m->state) {
        case COMMANDO_STARTS:
            *(int *)&d->sway_size = 0;
            d->info.wrench_sound = 1;
            d->info.max_health = 3;
            d->info.weight = 2;
            d->info.aim_height = 1.5f;
            d->info.health = 3.0f;
            d->sway_x = random_angle_radians();
            d->sway_y = random_angle_radians();
            d->sway_z = random_angle_radians();
            d->sway_rate_x = random_float_between(90.0f, 180.0f) * DEG_TO_RAD * g_frame_time;
            d->sway_rate_y = random_float_between(90.0f, 180.0f) * DEG_TO_RAD * g_frame_time;
            d->sway_rate_z = random_float_between(90.0f, 180.0f) * DEG_TO_RAD * g_frame_time;
            d->move_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(180.0f, 360.0f)));
            if (random_integer_below(2))
                m->flags |= MOBY_MIRRORED;
            else
                m->flags &= 0xFFFF ^ MOBY_MIRRORED;
            {
                char *position = &m->pos;
                if (d->path >= 0) {
                    int node =
                        truncate_float_to_s32(random_float_between(0.0f, (float)(KALEBO3_PATH(d->path)->count - 1)));
                    d->node = node;
                    qcopy(position, &KALEBO3_PATH(d->path)->points[(short)node]);
                }
                d->only_wrench = 1;
                qcopy(&d->base_pos, position);
                qcopy(&d->goal, position);
            }
            if (d->is_passenger) {
                m->state = COMMANDO_IS_PASSENGER;
                m->visible = 0;
                m->flags = (m->flags | MOBY_HIDDEN) & (0xFFFF ^ MOBY_IS_TARGET);
                *(int *)&m->collision = 0;
                if (m->next_seq != COMMANDO_ANIM_FLY) {
                    MobyBlendAnimation(m, COMMANDO_ANIM_FLY, 0, scale_ticks(20));
                }
            } else
                goto idle;
            break;
        case COMMANDO_IS_PASSENGER:
            if (d->transport) {
                m->visible = 1;
                m->flags &= ~MOBY_HIDDEN;
                movement = temp;
                transform_vector_by_basis(movement, &d->base_pos, &d->transport->rot_row0);
                FastVecAdd(&m->pos, movement, &d->transport->pos);
                m->rot.z = FastAddRots(d->transport->rot.z, d->base_pos.w);
            }
            break;
        case COMMANDO_JUMPS_OFF:
            if (!FastDecTimer(&d->timer)) {
                /* First straight on, out of the transport. */
                vec_scale_to_length(temp, &m->rot_row0, d->timer * 0.1f);
                FastVecAdd(temp, temp, &m->pos);
                advance_blarg_elite_commando_base_position_update(m, temp, 1);
            } else {
                heading = (float *)(&m->rot.z);
                angle = fast_atan2(d->goal.x - m->pos.x, d->goal.y - m->pos.y);
                SteerAngleWithVelocity(heading, &d->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                       g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
                distance = advance_blarg_elite_commando_base_position_update(m, &d->goal, 1);
                if (m->next_seq != COMMANDO_ANIM_HOVER)
                    MobyBlendAnimation(m, COMMANDO_ANIM_HOVER, 0, scale_ticks(10));
                if (distance < 1.0f)
                    m->state = COMMANDO_HOVERS;
            }
            break;
        case COMMANDO_HOVERS:
            FastDecTimer(&d->timer);
            if (d->target.result != LOCK_NONE) {
                if (d->timer == 0) {
                    if (d->path >= 0) {
                        m->state = COMMANDO_MOVES_TO_FIRE;
                        d->timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(30.0f, 90.0f)));
                        d->node = (d->node + 1) % 2;
                        select_blarg_elite_commando_movement_animation(m);
                    } else if (!random_integer_below(20)) {
                        m->state = COMMANDO_AIMS;
                        if (m->next_seq != COMMANDO_ANIM_AIM) {
                            MobyBlendAnimation(m, COMMANDO_ANIM_AIM, 0, scale_ticks(10));
                        }
                    }
                }
            } else if (FastDecTimer(&d->move_timer)) {
                if (d->path >= 0) {
                    d->node = (d->node + 1) % 2;
                    m->state = COMMANDO_MOVES;
                    d->move_timer = scale_ticks(180);
                    select_blarg_elite_commando_movement_animation(m);
                }
            }
            break;
        case COMMANDO_MOVES: {
            float path_distance =
                advance_blarg_elite_commando_base_position_update(m, &KALEBO3_PATH(d->path)->points[d->node], 1);
            if (path_distance < 0.01f) {
                m->state = COMMANDO_HOVERS;
                if (m->next_seq != COMMANDO_ANIM_HOVER)
                    MobyBlendAnimation(m, COMMANDO_ANIM_HOVER, 0, scale_ticks(10));
                d->move_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(180.0f, 360.0f)));
            } else if (FastDecTimer(&d->move_timer)) {
                m->state = COMMANDO_HOVERS;
                if (m->next_seq != COMMANDO_ANIM_HOVER)
                    MobyBlendAnimation(m, COMMANDO_ANIM_HOVER, 0, scale_ticks(10));
                d->move_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(180.0f, 360.0f)));
            }
            if (d->speed < 2.0f * g_frame_time && path_distance < 0.5f) {
                if (m->next_seq != COMMANDO_ANIM_HOVER) {
                    ticks = 30;
                    goto animate_idle;
                }
            }
            break;
        }
        case COMMANDO_AIMS:
            heading = (float *)(&m->rot.z);
            angle = fast_atan2(target[0] - m->pos.x, target[1] - m->pos.y);
            SteerAngleWithVelocity(heading, &d->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = COMMANDO_FIRES;
                if (m->next_seq != COMMANDO_ANIM_FIRE) {
                    MobyBlendAnimation(m, COMMANDO_ANIM_FIRE, 0, scale_ticks(10));
                }
            }
            break;
        case COMMANDO_FIRES:
            heading = (float *)(&m->rot.z);
            angle = fast_atan2(target[0] - m->pos.x, target[1] - m->pos.y);
            SteerAngleWithVelocity(heading, &d->turn_velocity, angle, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
            if (moby_anim_passes_frame(m, 2.0f) || moby_anim_passes_frame(m, 17.0f) ||
                moby_anim_passes_frame(m, 32.0f)) {
                moby_point_position(m, 0, temp);
                FastVecSub(delta, target, temp);
                vec_scale_to_length(delta, delta, g_frame_time * COMMANDO_ROCKET_SPEED);
                spawn_blarg_elite_commando_rocket(m, delta, (char *)temp);
            } else if (moby_anim_passes_frame(m, 10.0f)) {
                int count = d->shots + 1;
                d->shots = count;
                if ((short)count >= COMMANDO_LOOPS) {
                    m->state = COMMANDO_HOVERS;
                    if (m->next_seq != COMMANDO_ANIM_HOVER)
                        MobyBlendAnimation(m, COMMANDO_ANIM_HOVER, 0, scale_ticks(10));
                    d->timer = scale_ticks(60);
                    d->shots = 0;
                }
            }
            break;
        case COMMANDO_MOVES_TO_FIRE:
            distance = advance_blarg_elite_commando_base_position_update(m, &KALEBO3_PATH(d->path)->points[d->node], 1);
            FastDecTimer(&d->timer);
            if (distance < 0.01f || d->timer == 0) {
                m->state = COMMANDO_AIMS;
                if (m->next_seq != COMMANDO_ANIM_AIM)
                    MobyBlendAnimation(m, COMMANDO_ANIM_AIM, 0, scale_ticks(30));
            }
            if (distance < 0.5f && d->speed < 2.0f * g_frame_time) {
                if (m->next_seq != COMMANDO_ANIM_AIM) {
                    MobyBlendAnimation(m, COMMANDO_ANIM_AIM, 0, scale_ticks(30));
                }
            }
            break;
        case COMMANDO_HIT:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
            idle:
                m->state = COMMANDO_HOVERS;
                if (m->next_seq != COMMANDO_ANIM_HOVER) {
                    ticks = 10;
                animate_idle:
                    MobyBlendAnimation(m, COMMANDO_ANIM_HOVER, 0, scale_ticks(ticks));
                }
            } else {
                vec_scale_to_length(temp, &m->rot_row0, -g_frame_time);
                FastVecAdd(&m->pos, &m->pos, temp);
            }
            break;
        case COMMANDO_FALLS_DEAD: {
            char *position;
            movement = temp;
            position = &m->pos;
            qcopy(movement, position);
            if (step_moby_motion(m, &d->knockback) & (KNOCK_NEVER | KNOCK_ANIM_ENDED | KNOCK_LOST)) {
                emit_blarg_elite_commando_death_particles(m, position);
                Moby_PlaySound_update(0, 0, m);
                DeleteMoby(m);
                return;
            }
            FastVecSub(movement, position, movement);
            FastVecAdd(&d->base_pos, &d->base_pos, movement);
        } break;
        case COMMANDO_STATE_6:
        default:
            break;
    }
    if (blarg_elite_commando_bobbing_and_voice_enabled_gp) {
        d->goal.w = m->pos.z;
        if (m->state != COMMANDO_STARTS && m->state != COMMANDO_IS_PASSENGER) {
            ApproachValue(&d->sway_size, 0.25f, g_frame_time * 0.25f);
            d->sway_x = FastAddRots(d->sway_x, d->sway_rate_x);
            d->sway_y = FastAddRots(d->sway_y, d->sway_rate_y);
            d->sway_z = FastAddRots(d->sway_z, d->sway_rate_z);
            m->pos.x = d->base_pos.x + d->sway_size * FastSin(d->sway_x);
            m->pos.y = d->base_pos.y + d->sway_size * FastSin(d->sway_y);
            m->pos.z = d->base_pos.z + d->sway_size * FastSin(d->sway_z);
        }
        if (fast_vec_dist(&m->pos, kalebo3_camera_pos) < 32.0f && !voice_is_playing(m, d->voice))
            d->voice = Moby_PlaySound_update(7, 4, m);
    }
    if (blarg_elite_commando_joint_aim_enabled_gp)
        update_blarg_elite_commando_joint_aim(m);
    if (blarg_elite_commando_joint_sparks_enabled_gp && g_hero.state.control_mode != HERO_MODE_HOVERBOARD)
        emit_blarg_elite_commando_joint_sparks(m);
    if (g_current_level_index == LEVEL_VELDIN2 && kalebo3_game_mode == GAME_MODE_CUTSCENE &&
        (unsigned int)(kalebo3_cutscene_scene_id - 3) < 3U)
        DeleteMoby(m);
}

extern void randomize_blarg_elite_commando_group_pursuit_timers(void *, int, int);
extern int truncate_float_to_s32(float);

extern void InitKnockback_v(float, void *, void *, int, int, int) __asm__("func_L00_0025D5B0");

extern int FindNearestTargetMoby_v(float, char *, void *) __asm__("func_L00_00260D30");

extern int elite_commando_reward_hit_count SDATA(elite_commando_reward_hit_count);

#define WRENCH_KILLS_FOR_SKILL_POINT 10

/* KEPT: gSkillPoints as a struct, for the one skill point that is used here. */
typedef struct SkillPointsTo29 {
    u8 pad00[29];
    u8 wrench_on_veldin; /* 0x1D: 1: the player has it */
} SkillPointsTo29;

typedef struct CommandoHitWork {
    VecQuad push;
    s32 result;
    f32 damage;
    f32 yaw;
    f32 dead_yaw;
} CommandoHitWork;

/* The part of the elite commando's frame that is the same in all states: it takes hits and looks for its target. Its
   own rockets do not hurt it. A hit makes its whole group see the hero from anywhere for 300 to 360 ticks. Else it sees
   the hero within `range`, and a Decoy or a chicken within 24 too; only in its place (sight_path) when it has one. It
   sees nobody on a hoverboard. Ten of them killed on Veldin with nothing but the wrench give a skill point. */
void update_blarg_elite_commando_damage_and_pursuit(char *moby) {
    Moby *m = (Moby *)moby;
    CommandoHitWork work;
    EliteCommandoVars *d = (EliteCommandoVars *)m->pvars;
    HitMessage *hit;
    unsigned int response;
    float range;
    float gravity;
    m->scale = m->pclass->scale;
    work.damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    if (hit) {
        if (hit->source) {
            char *source = hit->source;
            hit = ((Moby *)source)->oclass != MOBY_CLASS_ROCKET_49 ? hit : 0;
        }
    }
    response = ComputeHitResponse(m, hit, &d->info.health, 0, &work.result, &work.damage, 0, 4);
    if (work.result != HIT_RESULT_NONE && m->state != COMMANDO_FALLS_DEAD) {
        randomize_blarg_elite_commando_group_pursuit_timers(m, 300, 360);
        if (hit && hit->source && ((Moby *)hit->source)->oclass != MOBY_CLASS_WRENCH) {
            d->only_wrench = 0;
        }
        d->info.health -= work.damage;
        if (d->info.health <= 0.0f)
            response = HIT_KILLS;
        d->knockback.radius = truncate_float_to_s32(512.0f);
        d->knockback.gravity = g_frame_time_sq * 20.0f;
        d->knockback.height = 0.5f;
        d->knockback.drag = 0.0f;
        d->knockback.flags = 1;
        d->knockback.unk_3D = 0;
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
            case HIT_SHAKES_UP: {
                float speed = g_frame_time * 6.0f;
                char *source;
                d->knockback.top_anim_time = -1.0f;
                d->knockback.land_anim_time = -1.0f;
                d->knockback.speed = speed;
                d->knockback.rise_speed = speed;
                source = hit->source;
                {
                    float yaw = fast_atan2(m->pos.x - ((Moby *)source)->pos.x, m->pos.y - ((Moby *)source)->pos.y);
                    work.push = hit->push.q;
                    work.yaw = yaw;
                }
                split_hit_push(&work.push, &work.yaw, &d->knockback.speed, &d->knockback.rise_speed);
                InitKnockback_v(work.yaw, m, &d->knockback, COMMANDO_ANIM_HIT, 1, 0);
                m->state = COMMANDO_HIT;
                d->color_fade.color[0] = 120;
                break;
            }
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS: {
                char *source;
                if (g_current_level_index == LEVEL_VELDIN2 && d->only_wrench) {
                    ++elite_commando_reward_hit_count;
                    if (elite_commando_reward_hit_count >= WRENCH_KILLS_FOR_SKILL_POINT) {
                        if (((SkillPointsTo29 *)gSkillPoints)->wrench_on_veldin == 0) {
                            ((SkillPointsTo29 *)gSkillPoints)->wrench_on_veldin = 1;
                            allocate_voice_for_bank_entry(1, 0, 0);
                            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                        }
                    }
                }
                gravity = g_frame_time_sq * 20.0f;
                m->flags &= ~MOBY_IS_TARGET;
                d->knockback.gravity = gravity;
                if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
                    float speed = g_frame_time;
                    m->anim_speed = 0.5f;
                    d->knockback.speed = speed * 24.0f;
                    d->knockback.rise_speed = speed * 8.0f;
                } else {
                    float speed = g_frame_time * 8.0f;
                    d->knockback.speed = speed;
                    d->knockback.rise_speed = speed;
                }
                d->knockback.top_anim_time = -1.0f;
                d->knockback.land_anim_time = -1.0f;
                source = hit->source;
                {
                    float yaw = fast_atan2(m->pos.x - ((Moby *)source)->pos.x, m->pos.y - ((Moby *)source)->pos.y);
                    work.push = hit->push.q;
                    work.dead_yaw = yaw;
                }
                split_hit_push(&work.push, &work.dead_yaw, &d->knockback.speed, &d->knockback.rise_speed);
                InitKnockback_v(work.dead_yaw, m, &d->knockback, COMMANDO_ANIM_DIE, 1, 0);
                m->state = COMMANDO_FALLS_DEAD;
                d->color_fade.color[0] = 240;
                SetDeathBits(m, 0, -1);
                break;
            }
            case HIT_NOTHING:
            case HIT_IGNORED:
            default:
                break;
        }
        StartColorFade(m, &d->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &d->color_fade);
    fast_dec_timer(&d->pursuit_timer);
    if (d->info.taunter) {
        d->pursuit_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(180.0f, 240.0f)));
    }
    d->info.taunter = 0;
    range = 255.0f;
    if (d->pursuit_timer == 0)
        range = d->range;
    if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        d->target.result = LOCK_NONE;
    } else if (d->sight_path >= 0 && d->pursuit_timer == 0) {
        LevelPath *path = KALEBO3_PATH(d->sight_path);
        FindNearestEligibleMoby(24.0f, m, &d->target, 0, 0, path->points, path->count);
    } else {
        FindNearestTargetMoby_v(24.0f, m, &d->target);
    }
    if (range < vec_distance_xy(&m->pos, &d->target))
        d->target.result = LOCK_NONE;
    if (d->target.moby == 0) {
        Hero *hero = &g_hero;
        *(int *)&d->target.moby = *(int *)&hero->moby;
    }
}
/* Puts an elite commando in a transport: `position` and the yaw in `rotation` are as the transport sees them. */
void put_elite_commando_in_transport(Moby *moby, void *owner, void *position, char *rotation) {
    EliteCommandoVars *data = (EliteCommandoVars *)moby->pvars;
    *(void **)&data->transport = owner;
    qcopy(&data->base_pos, position);
    data->base_pos.w = ((Vec4 *)rotation)->f[2];
}

/* Lets an elite commando out of its transport. It flies straight on for `ticks` frames, then to its place. */
void let_elite_commando_out(Moby *moby, int ticks) {
    EliteCommandoVars *d = (EliteCommandoVars *)moby->pvars;
    if (moby->state == COMMANDO_IS_PASSENGER) {
        moby->state = COMMANDO_JUMPS_OFF;
        if (moby->next_seq != COMMANDO_ANIM_FLY) {
            MobyBlendAnimation(moby, COMMANDO_ANIM_FLY, 0, scale_ticks(20));
        }
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
        moby->collision = moby->pclass->collision;
        moby->flags |= MOBY_IS_TARGET;
        d->timer = ticks;
        d->goal.w = moby->pos.z;
        qcopy(&d->base_pos, &moby->pos);
        d->speed = g_frame_time * COMMANDO_FLY_SPEED;
    }
}

/* Flies an elite commando on to a place, slower when it is near, and returns how far away that was. Only base_pos
   moves; the update puts the moby there, with its sway. */
float advance_blarg_elite_commando_base_position(Moby *moby, float *target) {
    EliteCommandoVars *data = (EliteCommandoVars *)moby->pvars;
    char *base = (char *)&data->base_pos;
    float distance = fast_vec_dist(base, target);
    float acceleration = g_frame_time_sq * 4.0f;
    int none[1];
    float step[4];
    none[0] = 0;
    ApproachWithVelocity((float *)none, &data->speed, distance, acceleration, acceleration,
                         g_frame_time * COMMANDO_FLY_SPEED);
    FastVecSub(step, target, base);
    vec_scale_to_length(step, step, data->speed);
    FastVecAdd(base, base, step);
    return distance;
}
extern short *kalebo3_moby_groups[];
extern char *kalebo3_moby_array MACRO_ADDR;

/* The last entry of a group has the top bit set. */
#define GROUP_MOBY_INDEX 0x7FFF

/* Makes the group of an elite commando see its target from anywhere for a random number of ticks. All of the group must
   be elite commandos. */
void randomize_blarg_elite_commando_group_pursuit_timers(void *arg, int lower, int upper) {
    Moby *m = arg;
    EliteCommandoVars *d;
    short *p;
    if (m->group == NO_GROUP) {
        d = (EliteCommandoVars *)m->pvars;
        d->pursuit_timer =
            truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between((float)lower, (float)upper)));
    } else {
        Moby *other;
        p = kalebo3_moby_groups[m->group];
    next:
        other = (Moby *)(((*(unsigned short *)p & GROUP_MOBY_INDEX) << 8) + (int)kalebo3_moby_array);
        if ((s8)other->state >= 0) {
            d = (EliteCommandoVars *)other->pvars;
            d->pursuit_timer =
                truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between((float)lower, (float)upper)));
        }
        if (*p++ >= 0)
            goto next;
    }
}

/* Picks the animation of an elite commando that flies to its next point: forward within 45 degrees, else left or right.
   KEPT: `target` is one point early, and 16 is added where it is read. */
void select_blarg_elite_commando_movement_animation(char *m) {
    EliteCommandoVars *data = (EliteCommandoVars *)((Moby *)m)->pvars;
    Moby *moby = (Moby *)m;
    char *target = kalebo3_path_table[data->path] + (data->node << 4);
    float angle = fast_atan2(*(float *)(target + 16) - moby->pos.x, *(float *)(target + 20) - moby->pos.y);
    float delta = FastSubRots(angle, moby->rot.z);
    if (delta < DEG(45) && -DEG(45) < delta) {
        if (moby->next_seq != COMMANDO_ANIM_FLY) {
            MobyBlendAnimation(moby, COMMANDO_ANIM_FLY, 0, scale_ticks(20));
        }
    } else if (delta < 0.0f) {
        if (moby->flags & MOBY_MIRRORED) {
            if (moby->next_seq != COMMANDO_ANIM_FLY_LEFT)
                MobyBlendAnimation(moby, COMMANDO_ANIM_FLY_LEFT, 0, scale_ticks(20));
        } else {
            if (moby->next_seq != COMMANDO_ANIM_FLY_RIGHT)
                MobyBlendAnimation(moby, COMMANDO_ANIM_FLY_RIGHT, 0, scale_ticks(20));
        }
    } else if (moby->flags & MOBY_MIRRORED) {
        if (moby->next_seq != COMMANDO_ANIM_FLY_RIGHT)
            MobyBlendAnimation(moby, COMMANDO_ANIM_FLY_RIGHT, 0, scale_ticks(20));
    } else {
        if (moby->next_seq != COMMANDO_ANIM_FLY_LEFT)
            MobyBlendAnimation(moby, COMMANDO_ANIM_FLY_LEFT, 0, scale_ticks(20));
    }
}

extern void spawn_fire_particle(void *, void *, int, int, int, int, int, int, float, float);

extern float blarg_elite_commando_extra_glow_gate SDATA(blarg_elite_commando_extra_glow_gate);
#define DEATH_COLORS 6

typedef struct {
    int values[DEATH_COLORS];
} L16ParticleChoices;
extern L16ParticleChoices elite_commando_death_spark_start_colors, elite_commando_death_spark_end_colors;
/* A dead elite commando bursts: fire of six random colours and soft glows at its joint 2. Near the camera there is less
   fire, and it lives shorter. The end_colors argument that the update gives is not used. */
void emit_blarg_elite_commando_death_particles(void *m) {
    float delta[4], velocity[4], position[4];
    L16ParticleChoices start_colors, end_colors;
    float distance, too_near, rise;
    int count;
    void *origin;
    float *joint = position;
    void *movement;
    moby_point_position(m, 2, joint);
    FastVecSub(delta, kalebo3_camera_pos, joint);
    clear_u64_value(velocity);
    distance = FastVecLength(delta);
    if (distance < 8.0f)
        count = truncate_float_to_s32(distance) + 2;
    else
        count = 10;
    too_near = 0.0f;
    if (distance < 7.0f)
        too_near = 7.0f - distance;
    origin = position;
    movement = velocity;
    if (count > 0) {
        int remaining = count;
        do {
            float speed;
            int *start_color, *end_color, duration1, duration2;
            remaining--;
            speed = random_float_between(8.0f, 10.0f);
            start_colors = elite_commando_death_spark_start_colors;
            end_colors = elite_commando_death_spark_end_colors;
            rise = speed * g_frame_time - too_near * g_frame_time;
            start_color = &start_colors.values[random_integer_below(DEATH_COLORS)];
            end_color = &end_colors.values[random_integer_below(DEATH_COLORS)];
            {
                int lo = scale_ticks(15), hi = scale_ticks(20);
                duration1 = random_int_between(lo, hi);
            }
            {
                int lo = scale_ticks(25), hi = scale_ticks(30);
                duration2 = random_int_between(lo, hi);
            }
            spawn_fire_particle(origin, movement, *start_color, *end_color, duration1, duration2, 0, 0, 400000.0f,
                                rise);
        } while (remaining != 0);
    }
    if (blarg_elite_commando_extra_glow_gate < 0.95f && distance > 9.0f) {
        spawn_glow_particle(m, origin, movement, 4.0f, scale_ticks(15), 127, 127, 127, 32);
        spawn_glow_particle(m, origin, movement, 4.0f, scale_ticks(24), 127, 32, 0, 32);
    }
    spawn_glow_particle(m, origin, movement, 4.0f, scale_ticks(20), 127, 64, 0, 48);
    spawn_glow_particle(m, origin, movement, 3.5f, scale_ticks(27), 96, 16, 0, 64);
    spawn_glow_particle(m, origin, movement, 3.0f, scale_ticks(29), 32, 0, 0, 32);
}

extern float g_frame_scale_sq MACRO_ADDR;
/* Turns the body of an elite commando to its target: two joints one after the other, each half of the way, up to 45
   degrees together. While it aims or fires, the arm turns too, from where the gun is, up to 20 degrees to the side. */
void update_blarg_elite_commando_joint_aim(Moby *m) {
    float position[4], target[4], matrix[16], delta[4], aim[4], aimDelta[4], velocity[4];
    EliteCommandoVars *d = (EliteCommandoVars *)m->pvars;
    if (d->target.result != LOCK_NONE) {
        float *savedTarget, *savedMatrix;
        float yaw, pitch;
        qcopy(position, &m->pos);
        position[2] += 2.0f;
        if (d->target.moby->oclass == MOBY_CLASS_RATCHET)
            qcopy(target, &g_hero.motion.body_center);
        else
            qcopy(target, &d->target.pos);
        savedTarget = target;
        matrix_from_basis_rows(matrix, &m->rot_row0);
        FastVecSub(delta, savedTarget, position);
        transform_vector_by_basis(delta, delta, matrix);
        yaw = fast_atan2(delta[0], delta[1]);
        pitch = -fast_atan2(vector_length_xy(delta), delta[2]);
        if (yaw > DEG(45))
            yaw = DEG(45);
        else if (yaw < -DEG(45))
            yaw = -DEG(45);
        if (pitch > DEG(45))
            pitch = DEG(45);
        else if (pitch < -DEG(45))
            pitch = -DEG(45);
        {
            float halfYaw = yaw * 0.5f, halfPitch = pitch * 0.5f;
            d->joints[0].yaw = halfYaw;
            d->joints[0].pitch = halfPitch;
            d->joints[1].yaw = halfYaw;
            d->joints[1].pitch = halfPitch;
        }
        if ((unsigned int)(m->state - COMMANDO_AIMS) <= COMMANDO_FIRES - COMMANDO_AIMS) {
            float yaw2, pitch2, bound;
            vec_scale_to_length(aim, &m->rot_row0, 1.0f);
            vec_scale_to_length(velocity, &m->rot_row1, 0.5f);
            FastVecAdd(aim, aim, position);
            FastVecAdd(aim, aim, velocity);
            FastVecSub(aimDelta, savedTarget, aim);
            savedMatrix = matrix;
            transform_vector_by_basis(aimDelta, aimDelta, savedMatrix);
            pitch2 = -fast_atan2(vector_length_xy(aimDelta), aimDelta[2]);
            yaw2 = -fast_atan2(aimDelta[0], aimDelta[1]);
            bound = DEG(45);
            if (pitch2 > bound || pitch2 < (bound = -DEG(45)))
                pitch2 = bound;
            if (yaw2 > DEG(20))
                yaw2 = DEG(20);
            else if (yaw2 < -DEG(20))
                yaw2 = -DEG(20);
            d->joints[2].pitch = pitch2;
            d->joints[2].yaw = yaw2;
        }
    }
    update_joint_turn(m, (char *)d->joints, 1, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f);
    update_joint_turn(m, (char *)&d->joints[1], 2, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f);
    update_joint_turn(m, (char *)&d->joints[2], 3, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f);
}

#define COMMANDO_JETS 2
#define COMMANDO_FIRST_JET 4 /* joint */

/* The fire of the two jets of an elite commando, at its joints 4 and 5: three times in four a particle each frame. */
void emit_blarg_elite_commando_joint_sparks(char *moby) {
    Moby *m = (Moby *)moby;
    float matrix[16], velocity[4], acceleration[4], scatter[4];
    int i;
    if (m->visible == 0 || m->state == COMMANDO_IS_PASSENGER)
        return;
    for (i = 0; i < COMMANDO_JETS; i++) {
        float speed, z;
        int color1, color2, time1, time2, time3;
        if (random_float_between(0.0f, 1.0f) > 0.75f)
            continue;
        get_moby_joint_matrix_in_level(m, i + COMMANDO_FIRST_JET, matrix);
        speed = (random_float_between(-0.2f, 0.2f) + 1.0f) * -3.0f * g_frame_time;
        vec_scale_to_length(velocity, matrix + 8, speed);
        {
            float component = (random_float_between(-0.2f, 0.2f) + 1.0f) * -2.0f;
            z = component * g_frame_time;
        }
        clear_u64_value(acceleration);
        acceleration[2] = z;
        z = random_float_between(-1.5f, 1.5f) * g_frame_time;
        random_vector(scatter, z, z);
        FastVecAdd(acceleration, acceleration, scatter);
        velocity[3] = random_float_between(0.2f, 0.2f);
        acceleration[3] = random_float_between(0.4f, 0.4f);
        color1 = FastTweenColor(0x801010FF, 0x801080FF, random_float_between(0.0f, 1.0f));
        color2 = FastTweenColor(0x400000C0, 0x4030FFFF, random_float_between(0.0f, 1.0f));
        time1 = truncate_float_to_s32(scale_by_frame_scale_sq((random_float_between(-0.1f, 0.1f) + 1.0f) * 5.0f));
        time2 = truncate_float_to_s32(scale_by_frame_scale_sq((random_float_between(-0.1f, 0.1f) + 1.0f) * 20.0f));
        time3 = truncate_float_to_s32(scale_by_frame_scale_sq((random_float_between(-0.1f, 0.1f) + 1.0f) * 20.0f));
        PartType02Spawn(matrix + 12, velocity, acceleration, color1, color2, time1, time2, time3, -1);
    }
}
extern void update_armed_transport_damage_and_targeting(char *);
extern void compute_armed_transport_path_headings(void *);
extern int advance_armed_transport_along_path(char *, char *);
extern void update_armed_transport_joint_animation(char *);

/* ---- Armed transport ---- */

extern float hero_pos[];
extern unsigned char hero_vehicle_mode[];
extern float armed_transport_passenger_attachment_offset[4];
extern float kalebo3_zero_vec[] MACRO_ADDR;
/* KEPT: these are floats and, for the barrier, numbers of 32 bits. As `short` the compiler loads them in the way the
   bytes need. */
extern short armed_transport_spawn_direction_scale, armed_transport_max_path_speed,
    armed_transport_bob_phase_speed_degrees, armed_transport_bob_amplitude;

/* Armed transport: one frame. It waits, hidden, until the hero comes into a place of the level. Then it flies in along
   a path, lets its elite commandos out one by one, and flies out along another path or stays. Where it has a place to
   fight it stays too, and fires a rocket each 180 ticks. Destroyed, it sinks for 90 ticks and breaks into three pieces;
   for Giant Clank it does so at once. */
void armed_transport_update(Moby *m) {
    Vec4 vector, rotation;
    struct ArmedTransportVars *d = (struct ArmedTransportVars *)m->pvars;

    update_armed_transport_damage_and_targeting(m);
    switch (m->state) {
        case TRANSPORT_STARTS: {
            LevelPath *path;
            float speed;

            m->draw_dist = 255;
            m->update_dist = 255;
            d->info.health = 12.0f;
            d->info.max_health = 12;
            d->info.weight = 3;
            if (d->path_in != -1)
                compute_armed_transport_path_headings(kalebo3_path_table[d->path_in]);
            if (d->path_out != -1)
                compute_armed_transport_path_headings(kalebo3_path_table[d->path_out]);
            speed = *(float *)&armed_transport_max_path_speed * g_frame_time;
            *(int *)&d->node_part = 0;
            d->path_node = 0;
            d->speed = speed;
            d->base_z = m->pos.z;
            if (d->path_in == -1) {
                m->state = TRANSPORT_AIMS;
                break;
            }
            path = KALEBO3_PATH(d->path_in);
            d->node_length = fast_vec_dist(&path->points[0], &path->points[1]);
            qcopy(&m->pos, &path->points[0]);
            m->state = TRANSPORT_WAITS;
            m->visible = 0;
            m->collision = 0;
            m->flags = (m->flags | MOBY_HIDDEN) & (0xFFFF ^ MOBY_IS_TARGET);
            break;
        }
        case TRANSPORT_WAITS: {
            int i;

            if (kalebo3_game_mode == GAME_MODE_PLAY &&
                (d->wake_path == -1 ||
                 point_in_path_xy(hero_pos, KALEBO3_PATH(d->wake_path)->points, KALEBO3_PATH(d->wake_path)->count))) {
                m->state = TRANSPORT_FLIES_IN;
                m->flags &= ~MOBY_HIDDEN;
                m->visible = 1;
                m->collision = m->pclass->collision;
                m->flags |= MOBY_IS_TARGET;
                vector.q = 0;
                vector.f[2] = PI_SHORT;
                for (i = 0; i < TRANSPORT_SEATS; i++) {
                    if ((&d->passengers[0])[i] >= 0) {
                        put_elite_commando_in_transport(kalebo3_moby_array + ((&d->passengers[0])[i] << 8), m,
                                                        armed_transport_passenger_attachment_offset, (char *)vector.f);
                    }
                }
            }
            break;
        }
        case TRANSPORT_FLIES_IN: {
            int i, loaded = 0;
            LevelPath *path;

            for (i = 0; i < TRANSPORT_SEATS; i++) {
                if ((&d->passengers[0])[i] >= 0)
                    loaded = 1;
            }
            path = KALEBO3_PATH(d->path_in);
            /* 16 before the end of the path the door begins to open. */
            if (loaded && (float)(path->count - d->path_node) * d->node_length < 16.0f) {
                ApproachWithVelocity(&d->door_angle, &d->door_velocity, DEG(90), g_frame_time_sq * DEG(720),
                                     g_frame_time_sq * DEG(720), g_frame_time * DEG(360));
            }
            if (advance_armed_transport_along_path(m, path)) {
                if (loaded) {
                    m->state = TRANSPORT_UNLOADS;
                } else if (d->path_out == -1) {
                    m->state = TRANSPORT_AIMS;
                } else {
                    m->state = TRANSPORT_TURNS;
                }
            }
            break;
        }
        case TRANSPORT_UNLOADS: {
            int i, *slot;

            if (!fast_dec_timer(&d->unload_timer))
                break;
            slot = &d->passengers[0];
            for (i = 0; i < TRANSPORT_SEATS; i++, slot++) {
                if ((&d->passengers[0])[i] >= 0) {
                    char *passenger = kalebo3_moby_array + ((&d->passengers[0])[i] << 8);

                    clear_u64_value(rotation.f);
                    rotation.f[2] = FastAddRots(m->rot.z, PI_SHORT);
                    transform_vector_by_basis(vector.f, armed_transport_passenger_attachment_offset, &m->rot_row0);
                    FastVecAdd(vector.f, vector.f, &m->pos);
                    let_elite_commando_out(passenger, scale_ticks(90));
                    *slot = -1;
                    d->unload_timer = scale_ticks(30);
                    break;
                }
                if (i == TRANSPORT_SEATS - 1) {
                    if (d->path_out != -1) {
                        m->state = TRANSPORT_TURNS;
                    } else {
                        m->state = TRANSPORT_AIMS;
                    }
                }
            }
            break;
        }
        case TRANSPORT_TURNS: {
            float heading = KALEBO3_PATH(d->path_out)->points[0].w;

            ApproachWithVelocity(&m->rot.z, &d->turn_velocity, heading, g_frame_time_sq * DEG(360),
                                 g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            if (FastDiffRots(m->rot.z, heading) < 0.01f) {
                m->state = TRANSPORT_FLIES_OUT;
                d->path_node = 0;
                *(int *)&d->node_part = 0;
            }
            break;
        }
        case TRANSPORT_FLIES_OUT:
            ApproachWithVelocity(&d->door_angle, &d->door_velocity, 0.0f, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time * DEG(360));
            if (advance_armed_transport_along_path(m, kalebo3_path_table[d->path_out])) {
                if (d->fight_path == -1) {
                    DeleteMoby(m);
                    return;
                }
                m->state = TRANSPORT_AIMS;
            }
            break;
        case TRANSPORT_AIMS: {
            float *yaw = &m->rot.z;
            float bearing;

            ApproachWithVelocity(&d->door_angle, &d->door_velocity, 0.0f, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time * DEG(360));
            bearing = fast_atan2(d->target.pos.f[0] - m->pos.x, d->target.pos.f[1] - m->pos.y);
            ApproachWithVelocity(yaw, &d->turn_velocity, bearing, g_frame_time_sq * DEG(180),
                                 g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
            ApproachWithVelocity(&m->rot.x, &d->tilt_velocity, 0.0f, g_frame_time_sq * DEG(90),
                                 g_frame_time_sq * DEG(90), g_frame_time * DEG(360));
            if (fast_dec_timer(&d->fire_timer) && d->target.result != LOCK_NONE)
                m->state = TRANSPORT_FIRES;
            break;
        }
        case TRANSPORT_FIRES:
            moby_point_position(m, 1, vector.f);
            FastVecSub(rotation.f, &d->target.pos, vector.f);
            vec_scale_to_length(rotation.f, rotation.f,
                                *(float *)&armed_transport_spawn_direction_scale * g_frame_time);
            Moby_PlaySound_update(1, 0, m);
            spawn_rocket_50_moby(m, (char *)rotation.f, vector.f, &d->target.pos, scale_ticks(45));
            m->state = TRANSPORT_AIMS;
            d->fire_timer = scale_ticks(180);
            break;
        case TRANSPORT_CRASHES: {
            float dt = g_frame_time;

            d->base_z -= dt + dt;
            m->rot.x += dt * DEG(15);
            if (fast_dec_timer(&d->crash_timer) || hero_vehicle_mode[0] == HERO_AS_GIANT_CLANK) {
                spawn_explosion_v(m, kalebo3_zero_vec, &m->pos, 0.0f, 0.0f, 20, 12, 8, 4.0f, 2.5f, 9.0f, -1, 2.0f, 0.0f,
                                  0, 0, -1, 0);
                /* its three pieces */
                SpawnBreakFragment(m, MOBY_CLASS_ARMED_TRANSPORT_PIECE_1588, &m->pos.x, &m->rot, 0, 0, 0.0f,
                                   kalebo3_zero_vec, kalebo3_zero_vec, kalebo3_zero_vec);
                SpawnBreakFragment(m, MOBY_CLASS_ARMED_TRANSPORT_PIECE_1589, &m->pos.x, &m->rot, 0, 0, 0.0f,
                                   kalebo3_zero_vec, kalebo3_zero_vec, kalebo3_zero_vec);
                SpawnBreakFragment(m, MOBY_CLASS_ARMED_TRANSPORT_PIECE_1590, &m->pos.x, &m->rot, 0, 0, 0.0f,
                                   kalebo3_zero_vec, kalebo3_zero_vec, kalebo3_zero_vec);
                SetDeathBits(m, 0, -1);
                DeleteMoby(m);
                return;
            }
            break;
        }
    }
    d->sway = FastAddRots(d->sway, *(float *)&armed_transport_bob_phase_speed_degrees * DEG_TO_RAD * g_frame_time);
    m->pos.z = d->base_z + *(float *)&armed_transport_bob_amplitude * FastSin(d->sway);
    update_armed_transport_joint_animation(m);
}

extern int Moby_PlaySound_r(int, int, void *) __asm__("func_0022ED80");

extern float armed_transport_scale SDATA(armed_transport_scale);
typedef struct {
    int result;
    float damage;
} TransportHitWork;
/* The part of the transport's frame that is the same in all states: its sound while it moves, the hits on it, and its
   target. A shot of Giant Clank for 2 or more destroys it. The elite commandos still in it go with it. */
void update_armed_transport_damage_and_targeting(char *moby) {
    Moby *m = (Moby *)moby;
    TransportHitWork work;
    struct ArmedTransportVars *d = (struct ArmedTransportVars *)m->pvars;
    float zero;
    char *record;
    int response;
    m->scale = m->pclass->scale * armed_transport_scale;
    if ((unsigned int)(m->state - TRANSPORT_FLIES_IN) <= TRANSPORT_FLIES_OUT - TRANSPORT_FLIES_IN) {
        if (!voice_is_playing(m, d->voice))
            d->voice = Moby_PlaySound_r(0, 4, m);
    } else if (voice_is_playing(m, d->voice)) {
        int slot = d->voice;
        if (slot != -1) {
            VoicePoolRow *s = (VoicePoolRow *)(voice_pool + slot * sizeof(((VoicePoolRow *)0)->before_slot));
            if (s->owner == m && s->state != 0)
                Sound_StopSlot(slot);
        }
        d->voice = -1;
    }
    work.damage = zero = 0.0f;
    record = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, record, &d->info.health, 0, &work.result, &work.damage, 0, 4);
    if (work.result != HIT_RESULT_NONE && m->state != TRANSPORT_CRASHES) {
        d->info.health -= work.damage;
        if (d->info.health <= zero || (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK && work.damage >= 2.0f))
            response = HIT_KILLS;
        if (response > HIT_NOTHING) {
            if (response >= HIT_THROWS) {
                if (response < HIT_FLASHES) {
                    Moby_PlaySound_r(3, 0, m);
                    d->color_fade.color[0] = 120;
                    d->tilt_velocity = randf_sym(30.0f, 50.0f) * DEG_TO_RAD * g_frame_time;
                }
            } else {
                Moby_PlaySound_r(3, 0, m);
                if (g_hero.vehicle_mode != HERO_AS_GIANT_CLANK)
                    Moby_PlaySound_r(2, 0, m);
                {
                    int *child = &d->passengers[0], count = TRANSPORT_SEATS - 1;
                    do {
                        char *pool = kalebo3_moby_array;
                        if (*child >= 0)
                            DeleteMoby(pool + (*child << 8));
                        child++;
                    } while (--count >= 0);
                }
                m->state = TRANSPORT_CRASHES;
                d->crash_timer = scale_ticks(90);
                d->color_fade.color[0] = 120;
            }
        }
        StartColorFade(m, &d->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &d->color_fade);
    if (d->fight_path != -1 && g_hero.state.control_mode != HERO_MODE_HOVERBOARD) {
        LevelPath *path = KALEBO3_PATH(d->fight_path);
        FindNearestEligibleMoby(128.0f, m, &d->target, 0, 0, path->points, path->count);
    } else
        d->target.result = LOCK_NONE;
    if (d->target.moby == 0) {
        Hero *hero = &g_hero;
        d->target.moby = *(Moby **)&hero->moby;
        qcopy(&d->target, &hero->motion.pos);
    }
}
extern void SamplePathAt_v(float, void *, int, void *, void *, int) __asm__("func_00215CA8");

extern float ApproachWithVelocity_path42(float, float, float, float, float *, float *) __asm__("func_00214D88");
extern short armed_transport_path_acceleration_coefficient_gp, armed_transport_max_path_speed;
/* Flies the transport on along a path, slower when the end is near. 1 when it is there. Each piece takes as long as the
   first one, whatever its length. */
int advance_armed_transport_along_path(char *m, char *path) {
    struct ArmedTransportVars *d = (struct ArmedTransportVars *)((Moby *)m)->pvars;
    LevelPath *points = (LevelPath *)path;
    float progress = (float)d->path_node + d->node_part + d->speed / d->node_length;
    int index = truncate_float_to_s32(progress);
    float none;
    float distance, rate;
    Vec4f *position;
    d->path_node = index;
    d->node_part = progress - (float)index;
    if (index < points->count - 1) {
        position = &((Moby *)m)->pos;
        SamplePathAt_v(progress, path, 0, position, &((Moby *)m)->rot, 0);
        d->base_z = ((Moby *)m)->pos.z;
        none = 0.0f;
        distance = fast_vec_dist(position, &points->points[points->count - 1]);
        rate = *(float *)&armed_transport_path_acceleration_coefficient_gp * g_frame_time_sq;
        ApproachWithVelocity_path42(distance, rate, rate, *(float *)&armed_transport_max_path_speed * g_frame_time,
                                    &none, &d->speed);
        return 0;
    }
    return 1;
}
/* KEPT: LevelPath as the next function needs it, with floats for the points. */
typedef struct HeadingPoint {
    float x, y, z, yaw;
} HeadingPoint;

typedef struct HeadingPath {
    int count;
    int pad04[3];
    HeadingPoint points[1];
} HeadingPath;

/* Puts in the w of each point of a path the yaw to the next point; the last one gets the same as the one before.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/002e22d8.c, FUN_L16_002e2fa0. */
void compute_armed_transport_path_headings(void *arg) {
    HeadingPath *path = arg;
    int i;
    int count;
    for (i = 0; i < path->count - 1; i++) {
        HeadingPoint *p = path->points;
        path->points[i].yaw = fast_atan2(path->points[i + 1].x - path->points[i].x, p[i + 1].y - path->points[i].y);
    }
    count = path->count;
    if (count >= 2) {
        HeadingPath *from = (HeadingPath *)((char *)path + (count - 2) * sizeof(HeadingPoint));
        HeadingPath *to = (HeadingPath *)((char *)path + (count - 1) * sizeof(HeadingPoint));
        to->points[0].yaw = from->points[0].yaw;
    }
}

/* Turns the door of the transport (assumed; joint 2) to door_angle. */
void update_armed_transport_joint_animation(char *moby) {
    float ticks = g_frame_scale_sq;
    float a = ticks * 0.03f;
    float b = ticks * 0.3f;
    struct ArmedTransportVars *data = (struct ArmedTransportVars *)((Moby *)moby)->pvars;
    data->door_turn.pitch = data->door_angle;
    update_joint_turn(moby, (char *)&data->door_turn, 2, a, b);
}
/* ---- Barrier of a grind rail ---- */

extern float grindrail_barrier_ring_rotation_speed SDATA(grindrail_barrier_ring_rotation_speed);
extern float grindrail_barrier_ring_phase_speed SDATA(grindrail_barrier_ring_phase_speed);
extern short grindrail_barrier_accent_rotation_speeds;

extern int Moby_PlaySound_r(int, int, void *) __asm__("func_0022ED80");

extern void draw_grindrail_barrier_effect();
extern int check_grindrail_barrier_release_condition(int);
extern void group_trigger_nearest(int);

/* Moby.state of the barrier */
enum GrindrailBarrierState { BARRIER_STARTS = 0, BARRIER_ON = 1, BARRIER_OFF = 2 };

/* Barrier of a grind rail: one frame. A ring of light that turns, with four quads inside. It is off, and does not stop
   the hero, while all buttons of its group are pressed. The nearest of them makes a sound when it is switched off. */
void grindrail_barrier_update(unsigned char *m) {
    struct Moby *barrier_moby = (struct Moby *)m;
    struct GrindrailBarrierVars *barrier_data = (struct GrindrailBarrierVars *)barrier_moby->pvars;
    float cycle;
    int i;
    float *beam_angles;
    switch (barrier_moby->state) {
        case BARRIER_STARTS:
            barrier_moby->state = BARRIER_ON;
            barrier_moby->update_dist = 255;
            break;
        case BARRIER_ON:
            cycle = barrier_data->phase + grindrail_barrier_ring_phase_speed * g_frame_time;
            barrier_data->phase = cycle;
            if (cycle > 1.0f)
                barrier_data->phase = cycle - 1.0f;
            if (voice_is_playing(barrier_moby, barrier_data->voice) == 0) {
                barrier_data->voice = Moby_PlaySound_r(0, 4, barrier_moby);
            }
            barrier_data->yaw =
                FastAddRots(barrier_data->yaw, grindrail_barrier_ring_rotation_speed * DEG_TO_RAD * g_frame_time);
            beam_angles = &barrier_data->beam_angles[0];
            for (i = 0; i < 4; i++) {
                beam_angles[i] = FastAddRots(beam_angles[i], ((float *)&grindrail_barrier_accent_rotation_speeds)[i] *
                                                                 DEG_TO_RAD * g_frame_time);
            }
            if (barrier_moby->visible)
                AddDrawCallback(draw_grindrail_barrier_effect, barrier_moby);
            if (barrier_data->trigger_group != -1 &&
                check_grindrail_barrier_release_condition(barrier_data->trigger_group)) {
                barrier_moby->collision = 0;
                barrier_moby->state = BARRIER_OFF;
                group_trigger_nearest(barrier_data->trigger_group);
            }
            break;
        case BARRIER_OFF:
            if (!check_grindrail_barrier_release_condition(barrier_data->trigger_group)) {
                barrier_moby->state = BARRIER_ON;
                barrier_moby->collision = barrier_moby->pclass->collision;
            }
            break;
    }
}
typedef struct {
    float position[4][4];
    int color[4];
    float uv[4][2];
    unsigned long flags, texture, giftag, primitive;
} RingQuad;

extern float grindrail_barrier_ring_uvs[4][2], grindrail_barrier_accent_uvs[4][2];
extern float grindrail_barrier_ring_vertex_positions[4][4], grindrail_barrier_accent_vertex_positions[4][4];
extern short grindrail_barrier_ring_blend_start_color, grindrail_barrier_ring_base_color,
    grindrail_barrier_accent_color;
extern short grindrail_barrier_blend_minuend_selector, grindrail_barrier_blend_subtrahend_selector,
    grindrail_barrier_blend_multiplier_selector, grindrail_barrier_blend_addend_selector;
extern short grindrail_barrier_ring_texture_id, grindrail_barrier_accent_texture_id, grindrail_barrier_ring_quad_count;

#define BARRIER_WAVES 3.0f

/* Draws a barrier: a ring of quads that lie around the x axis, on which three waves of light go round, and four quads
   with another texture that turn each at its own speed. A draw callback. */
void draw_grindrail_barrier_effect(Moby *m) {
    RingQuad quad;
    float transform[4][4], rotation[4];
    struct GrindrailBarrierVars *data = (struct GrindrailBarrierVars *)m->pvars;
    float scale = m->scale / m->pclass->scale;
    float *u, *v;
    float *angles;
    int *color_base;
    float phase, angle_step, phase_step;
    int i;
    qcopy(rotation, &m->rot);
    qcopy(transform[3], &m->pos);
    quad.texture = GetEffectTex(*(int *)&grindrail_barrier_ring_texture_id);
    u = &quad.uv[0][0];
    v = &quad.uv[0][1];
    quad.giftag = 0xFF9000000260UL;
    quad.primitive = (unsigned long)*(int *)&grindrail_barrier_blend_minuend_selector |
                     ((unsigned long)*(int *)&grindrail_barrier_blend_subtrahend_selector << 2) |
                     ((unsigned long)*(int *)&grindrail_barrier_blend_multiplier_selector << 4) |
                     ((unsigned long)*(int *)&grindrail_barrier_blend_addend_selector << 6) | 0x8000000000UL;
    quad.flags = 0;
    color_base = quad.color;
    {
        int k;
        for (k = 0; k < 4; ++k) {
            u[k * 2] = grindrail_barrier_ring_uvs[k][0];
            v[k * 2] = grindrail_barrier_ring_uvs[k][1];
            color_base[k] = *(int *)&grindrail_barrier_ring_base_color;
            qcopy(quad.position[k], grindrail_barrier_ring_vertex_positions[k]);
            FastVecScale(quad.position[k], quad.position[k], scale);
        }
    }
    angles = data->beam_angles;
    angle_step = DEG(360) / IntToFloat(*(int *)&grindrail_barrier_ring_quad_count);
    phase_step = BARRIER_WAVES / IntToFloat(*(int *)&grindrail_barrier_ring_quad_count);
    phase = data->phase;
    while (phase < 0.0f)
        phase += 1.0f;
    while (phase > 1.0f)
        phase -= 1.0f;
    for (i = 0; i < *(int *)&grindrail_barrier_ring_quad_count;) {
        float blend;
        int color, j;
        rotation[0] = FastAddRots(data->yaw, (float)i * angle_step);
        euler_rotation_basis(transform, rotation);
        if (phase > 0.5f)
            blend = (-phase + 1.0f) + (-phase + 1.0f);
        else
            blend = phase + phase;
        ++i;
        color = FastTweenColor(*(int *)&grindrail_barrier_ring_blend_start_color,
                               *(int *)&grindrail_barrier_ring_base_color, blend);
        for (j = 1; j >= 0; --j)
            color_base[j] = color;
        phase += phase_step;
        if (phase > 1.0f)
            phase -= 1.0f;
        draw_world_quad(&quad, transform, 0);
    }
    quad.texture = GetEffectTex(*(int *)&grindrail_barrier_accent_texture_id);
    {
        int k;
        int solid_color = *(int *)&grindrail_barrier_accent_color;
        for (k = 0; k < 4; ++k) {
            u[k * 2] = grindrail_barrier_accent_uvs[k][0];
            v[k * 2] = grindrail_barrier_accent_uvs[k][1];
            color_base[k] = solid_color;
            qcopy(quad.position[k], grindrail_barrier_accent_vertex_positions[k]);
        }
    }
    {
        int count;
        for (count = 3; count >= 0; --count) {
            rotation[0] = angles[3 - count];
            euler_rotation_basis(transform, rotation);
            draw_world_quad(&quad, transform, 0);
        }
    }
}
/* 1 when every moby of a group has a command: all buttons are pressed. It is three entries in the list of functions
   (config/overlays/joined.tsv). */
int check_grindrail_barrier_release_condition(int group) {
    short *p = kalebo3_moby_groups[group];
    if (p == 0)
        return 0;
    do {
        if (((Moby *)(((*(unsigned short *)p & GROUP_MOBY_INDEX) << 8) + (int)kalebo3_moby_array))->command == 0)
            return 0;
    } while (*p++ >= 0);
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L16_002E7160);

/* Plays the first sound of the moby of a group that is nearest to the hero. Barriers do not count. */
void group_trigger_nearest(int group) {
    short *p = kalebo3_moby_groups[group];
    char *nearest = 0;
    float nearest_distance = 50000.0f;
    if (p != 0) {
        do {
            Moby *m = kalebo3_moby_array + ((*(unsigned short *)p & GROUP_MOBY_INDEX) << 8);
            if (m->oclass != MOBY_CLASS_GRINDRAIL_BARRIER) {
                float distance = fast_vec_dist(&g_hero.motion.pos, &m->pos);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = m;
                }
            }
        } while (*p++ >= 0);
        if (nearest != 0) {
            Moby_PlaySound(0, 0, (int)nearest);
        }
    }
}

/* ---- Reflections ---- */

/* A moby that only draws: from its second frame on it asks for the reflections of the level to be drawn. */
void draw_only_moby_update(unsigned char *m) {
    Moby *moby = (Moby *)m;
    switch (moby->state) {
        case MOBY_STARTS:
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            AddDrawCallback(draw_level16_reflection_mesh_batch, moby);
            break;
    }
}
