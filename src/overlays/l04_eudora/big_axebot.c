/* The robots and the machines of Eudora (level 4), and its butterflies: butterfly swarms, a moby that plays an
   animation now and then, the Big Axebot with its axe, the circular saw robots, the Blarg trooper, the bridge that
   comes out when its bolt crank is turned, and the platform booster. The robots of the second half of the level are
   in snow_plow_and_woodcut_bot.c. See docs/game/eudora.md. Starts at 0x0029FCF0 (was vendor_0029FCF0.c).

   In this file, in order:
     Butterflies: next_path_point
     Big Axebot: blend_big_axebot_and_axe_animation
     Circular saw robot: update_circular_saw_engine_sound
     Blarg trooper: destroy_blarg_trooper
     Bridge: eudora_bridge_update
     Platform booster: platform_booster_update */
#include "common.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/color_fade.h"
#include "structs/knockback.h"
#include "structs/leg_rig.h"
#include "structs/manipulator.h"
#include "structs/path.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/camera.h"
#include "structs/voice.h"
#include "structs/moby_motion.h"
#include "structs/suck_record.h"
#include "structs/joint_turn.h"
#include "pvars/eudora.h"
#include "game/moby/mobyutil.h"
#include "overlays/l04_eudora/walker_rig_gait.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/smoke_puff_projectiles.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/radial_particle_burst.h"
#include "overlays/l04_eudora/polygon_edge_collision.h"
#include "overlays/l04_eudora/snow_plow_and_woodcut_bot.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/moby_anim.h"
#include "enums/ground_type.h"

extern void *libc_memset(void *, int, unsigned int);
extern int truncate_float_to_s32(float);

extern Hero g_hero;
extern LevelPath *eudora_paths[];
extern Vec4 eudora_camera_pos;
extern int eudora_game_mode MACRO_ADDR;
extern Moby *eudora_updated_mobys MACRO_ADDR;
extern float eudora_zero_vector[] MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern u8 voice_pool[];

typedef int Quad __attribute__((mode(TI)));

/* ---- Butterflies ---- */

/* The point after point i of a path that is a ring, in direction `dir`. */
static inline s32 next_path_point(LevelPath *path, s32 i, s32 dir) {
    if (i == path->count - 1) {
        return dir > 0 ? 0 : path->count - 2;
    }
    if (i == 0) {
        return dir > 0 ? i + 1 : path->count - 1;
    }
    return i + dir;
}

/* Moves a moby `dist` metres along a path that is a ring, from the piece that starts at point i, and puts it on the
   path. Returns the point it is after now.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/entities/0029eb20.c, FUN_L04_0029eb20. */
s32 Path_AdvanceMoby(Moby *moby, LevelPath *path, s32 i, s32 dir, f32 dist) {
    Vec4 way;
    Vec4 rel;
    s32 next;
    f32 length;
    f32 along;

    next = next_path_point(path, i, dir);
    FastVecSub(&way, &path->points[next], &path->points[i]);
    length = FastVecLength(&way);
    vec_scale_to_length(&way, &way, 1.0f);
    FastVecSub(&rel, &moby->pos, &path->points[i]);
    along = FastVecDot(&rel, &way) + dist;
    if (length < along) {
        i = next;
        next = next_path_point(path, i, dir);
        FastVecSub(&way, &path->points[next], &path->points[i]);
        along = along - length;
        vec_scale_to_length(&way, &way, 1.0f);
    }
    vec_scale_to_length(&way, &way, along);
    FastVecAdd(&moby->pos, &way, &path->points[i]);
    return i;
}

/* pvars of SWARM_CONTROLLER_CLASS */
typedef struct SwarmVars {
    Vec4f origin; /* 0x00 where it was placed */
    Moby *members[32]; /* 0x10 */
    s32 count; /* 0x90 how many butterflies it makes (data: 5) */
    s32 started; /* 0x94 */
    f32 angle; /* 0x98 without a path it goes round `origin` */
    f32 radius; /* 0x9C of that circle; also makes the butterflies faster */
    s32 path; /* 0xA0 -1 none */
    s32 path_point; /* 0xA4 */
    s32 butterflies; /* 0xA8 how many there are in the level */
} SwarmVars;

extern SwarmGains eudora_swarm_gains;
extern int eudora_swarm_initialized SDATA(eudora_swarm_initialized);

/* How far the butterflies of a swarm fly in a frame, before the speed of their wings. */
#define SWARM_SPEED(vars) ((((vars)->radius * 7.753f) / 1800.0f) * frame_scale)
#define SWARM_PLACE_GAIN 2.073f /* for each butterfly of the level */

/* The middle of a swarm: makes its butterflies, flies a circle of 12 degrees per second or along its path, and moves
   the butterflies around itself. On a path it goes on only when a butterfly comes closer than 3 m. */
void butterfly_swarm_update(Moby *moby) {
    SwarmVars *vars = (SwarmVars *)moby->pvars;
    Moby **members;
    Moby *other;
    f32 distance;
    f32 angle;
    f32 angle2;
    f32 way;
    f32 size;
    SwarmGains gains;

    if (eudora_swarm_initialized == 0) {
        SwarmGains *shared = &eudora_swarm_gains;
        libc_memset(&gains, 0, sizeof(gains));
        gains.place = IntToFloat(vars->butterflies) * SWARM_PLACE_GAIN;
        gains.wall = 2.0f;
        gains.radius = 1.0f;
        gains.unk_14 = 1.0f;
        eudora_swarm_initialized = 1;
        __builtin_memcpy(shared, &gains, sizeof(gains));
    }
    if (vars->started == 0) {
        qcopy(&vars->origin, &moby->pos);
        vars->angle = 0.0f;
    } else if (vars->butterflies == 0) {
        for (other = eudora_updated_mobys; other != 0; other = other->next) {
            if ((s8)other->state >= 0 && other->oclass == MOBY_CLASS_BUTTERFLY) {
                vars->butterflies++;
            }
        }
        eudora_swarm_gains.place = IntToFloat(vars->butterflies) * SWARM_PLACE_GAIN;
    }
    if (vars->path == -1) {
        vars->angle = FastAddRots(vars->angle, frame_scale * 0.0034906587f); /* DEG(0.2) */
        moby->pos.x = vars->origin.x + vars->radius * FastCos(vars->angle);
        moby->pos.y = vars->origin.y + vars->radius * FastSin(vars->angle);
    } else if (vars->started != 0) {
        s32 i;
        distance = 10000.0f;
        for (i = 0; i < vars->count; i++) {
            f32 d = vec_distance_xy(&moby->pos, &vars->members[i]->pos);
            if (d < distance) {
                distance = d;
            }
        }
        way = 0.0f;
        if (distance < 3.0f) {
            way = 3.0f - distance;
        }
        vars->path_point = Path_AdvanceMoby(moby, eudora_paths[vars->path], vars->path_point, 1, way);
    }
    if (vars->started == 0) {
        s32 i;
        Moby *butterfly;
        vars->started = 1;
        vars->butterflies = 0;
        for (i = 0; i < vars->count; i++) {
            vars->members[i] = 0;
            butterfly = (Moby *)CreateMoby(MOBY_CLASS_BUTTERFLY);
            if (butterfly != 0) {
                SwarmMember *member = (SwarmMember *)butterfly->pvars;
                vars->members[i] = butterfly;
                butterfly->update_dist = 127;
                butterfly->draw_dist = 127;
                butterfly->scale *= random_float_between(0.7f, 1.3f);
                butterfly->rot.z = random_angle_radians();
                butterfly->anim_speed = random_float_between(0.6f, 1.2f);
                clear_vector(&member->velocity);
                member->drift_timer = 0;
                member->sight = 10.0f;
                qcopy(&butterfly->pos, &moby->pos);
                angle = random_angle_radians();
                angle2 = random_angle_radians();
                size = random_float_between(0.6f, 0.9f);
                butterfly->pos.x += FastCos(angle) * FastSin(angle2) * size;
                butterfly->pos.y += FastSin(angle) * FastSin(angle2) * size;
                butterfly->pos.z += FastCos(angle2) * size;
                member->leader = 0;
                member->place = (Vec4 *)&moby->pos;
                member->unk_58 = 0;
                member->avoid_weight[0] = 1.694f;
                member->avoid_weight[1] = 1.694f;
                member->climb = 1.056f;
                member->area_path = -1;
                member->drift_size = 0.003f;
                member->avoid_count = 2;
                member->avoid_class[0] = MOBY_CLASS_BUTTERFLY;
                member->avoid_distance[0] = 1.0f;
                member->avoid_class[1] = MOBY_CLASS_LOG_SHIP_1;
                member->avoid_distance[1] = 5.0f;
                moby_build_matrix(butterfly);
            }
        }
    } else {
        s32 i;
        Moby *butterfly;
        for (i = 0; i < vars->count; i++) {
            SwarmMember *member;
            members = vars->members;
            butterfly = members[i];
            member = (SwarmMember *)butterfly->pvars;
            eudora_swarm_gains.pull = SWARM_SPEED(vars) * ((butterfly->anim_speed + 1.0f) * 0.5f) * 0.05f *
                                      g_frame_scale_sq * ((butterfly->anim_speed + 1.0f) * 0.5f);
            eudora_swarm_gains.speed = SWARM_SPEED(vars) * ((butterfly->anim_speed + 1.0f) * 0.5f);
            steer_swarm_member(members, vars->count, butterfly, member, &eudora_swarm_gains);
            move_swarm_member(butterfly, member, &eudora_swarm_gains, 0.0f);
        }
    }
}

/* Animations (Moby.seq). */
#define INTERVAL_ANIM_RESTS 0
#define INTERVAL_ANIM_PLAYS 1

/* Plays animation 1 once, then stands until 0 to 255 ticks are over. For the moby class 161 of the list of updates;
   none is placed on Eudora (data). */
void random_interval_animation_update(Moby *moby) {
    int *timer;
    if (moby != 0) {
        moby->collision = 0;
        timer = (int *)moby->pvars;
        if (*timer == 0) {
            if (moby->next_seq != INTERVAL_ANIM_PLAYS) {
                MobyBlendAnimation(moby, INTERVAL_ANIM_PLAYS, 0, scale_ticks(3));
            }
            *timer = scale_ticks((rand() + 30) & 0xFF);
        }
        if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != INTERVAL_ANIM_RESTS) {
            MobyBlendAnimation(moby, INTERVAL_ANIM_RESTS, 0, scale_ticks(3));
        }
        *timer = *timer - 1;
        refresh_moby_spatial_bounds_from_basis(moby);
    }
}

/* ---- Big Axebot ---- */

/* Moby.state of the Big Axebot */
enum BigAxebotState {
    AXEBOT_STARTS = 0,
    AXEBOT_STANDS = 1,
    AXEBOT_NOTICES = 2, /* the hero */
    AXEBOT_WAITS = 3, /* starts here with BigAxebotVars.starts_waiting; no one on Eudora does (data) */
    AXEBOT_FOLLOWS_PATH = 4,
    /* Nothing sets one of these but the three themselves. */
    AXEBOT_CHASES = 5,
    AXEBOT_GOES_HOME = 6,
    AXEBOT_TURNS_BACK = 9, /* at the edge of its area */

    AXEBOT_SWINGS = 7,
    AXEBOT_STAGGERS = 8,
    AXEBOT_DIES = 10
};

/* Its animations. The axe has the same ones. */
enum BigAxebotAnim {
    AXEBOT_ANIM_STAND = 0,
    AXEBOT_ANIM_FIDGET = 1,
    AXEBOT_ANIM_NOTICE = 2,
    AXEBOT_ANIM_WALK = 3,
    AXEBOT_ANIM_SWING = 4,
    AXEBOT_ANIM_STAGGER = 5,
    AXEBOT_ANIM_KNOCKED_DOWN = 6,
    AXEBOT_ANIM_JUMP_BACK = 8,
    AXEBOT_ANIM_CHASE = 9,
    AXEBOT_ANIM_WAIT_START = 10,
    AXEBOT_ANIM_WAIT = 11,
    AXEBOT_ANIM_READY = 13 /* stands and has seen the hero */
};

/* Moby.command of it */
enum BigAxebotCommand {
    AXEBOT_NOTICED = 0x1, /* it notices only once */
    AXEBOT_SWINGS_NEXT = 0x4, /* after it staggered */
    AXEBOT_RESET_LEGS = 0x8,
    AXEBOT_TURNS_HOME = 0x10
};

/* pvars */
typedef struct BigAxebotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 morph 1: the Morph-o-Ray may change it. The ray sets 2, and then it goes */
    u8 pad_60[80];
    ColorFade color; /* 0xB0 */
    Knockback knockback; /* 0xC0 */
    Manip head; /* 0x120 leans back when it is hit */
    Manip waist; /* 0x160 turns the whole upper body to the target */
    LegRig legs; /* 0x1A0 only for the states that it never comes to */
    Vec4 home; /* 0x3F0 where it was placed */
    u8 starts_waiting; /* 0x400 */
    u8 last_state; /* 0x401 only written: the state before it staggered */
    s16 wait; /* 0x402 it does not attack until this is 0 */
    s16 steady_timer; /* 0x404 while it runs, hits hurt it and do not move it */
    u8 alert_timer; /* 0x406 while it runs, it sees twice as far */
    u8 sound_timer; /* 0x407 */
    f32 lean; /* 0x408 angle of `head` */
    u8 pad_40C[4];
    f32 turn_velocity; /* 0x410 */
    f32 walk_yaw; /* 0x414 */
    f32 jump_speed; /* 0x418 over the ground */
    s32 area_path; /* 0x41C it chases the hero inside this path, -1 everywhere */
    f32 fall_speed; /* 0x420 */
    Moby *axe; /* 0x424 */
    f32 waist_yaw; /* 0x428 */
    f32 push_speed; /* 0x42C a hit pushes it away from the hero, slower and slower */
    s32 start_cuboid; /* 0x430 the hero in here makes it follow the path, -1 none */
    s32 path; /* 0x434 -1 none */
    s16 path_point; /* 0x438 */
    s16 path_started; /* 0x43A it follows the path only once */
    f32 range; /* 0x43C how far it sees (data: 14 m) */
    s32 unk_440; /* 0x440 2 (data); nothing reads it */
    s32 unk_444; /* 0x444 5 (data); nothing reads it */
    s32 lean_timer; /* 0x448 while it runs, a new hit does not lean it again */
} BigAxebotVars;

#define AXEBOT_SWING_RANGE 4.5f
/* The target is as close as it can see. Twice as far when it was hit or a Taunter calls it. */
#define AXEBOT_SEES(vars, alert, dist) ((alert) ? (dist) < (vars)->range * 2.0f : (dist) < (vars)->range)
#define AXEBOT_CANNOT_SEE(vars, alert, dist) ((alert) ? (vars)->range * 2.0f < (dist) : (vars)->range < (dist))

/* The axe plays the same animation as its owner. */
void blend_big_axebot_and_axe_animation(Moby *moby, int anim, int frame, int ticks) {
    BigAxebotVars *vars = (BigAxebotVars *)moby->pvars;
    Moby *axe;
    MobyBlendAnimation(moby, anim, frame, ticks);
    axe = vars->axe;
    if (axe != 0) {
        MobyBlendAnimation(axe, anim, frame, ticks);
    }
}

/* As blend_big_axebot_and_axe_animation, for the speed of the animation. */
void set_big_axebot_and_axe_animation_speed(Moby *moby, float speed) {
    BigAxebotVars *vars = (BigAxebotVars *)moby->pvars;
    moby->anim_speed = speed;
    if (vars->axe != 0) {
        vars->axe->anim_speed = speed;
    }
}

/* The explosion of a robot that breaks, at its joint 6. */
void big_axebot_explode(Moby *moby) {
    float pos[4];
    float velocity[4];
    clear_vector(velocity);
    moby_point_position(moby, 6, pos);
    spawn_explosion(moby, velocity, pos, 0.0f, 0.0f, 10, 3, 4, 2.0f, 1.0f, 100000.0f, 1.5f, -1, 15.0f, 1, 1, -1, 0);
}

/* The Big Axebot. It stands until the hero is near, and swings its axe when they are within 4.5 m (a swing is 1
   damage). When the hero comes into its cuboid, or a hit or a Taunter makes it alert, it runs along its path once,
   and then stands there. It has 3 health. A hit makes it stagger, and for 70 ticks after that another one only
   hurts. */
void big_axebot_update(Moby *moby) {
    BigAxebotVars *vars = (BigAxebotVars *)moby->pvars;
    TargetLock lock;
    Vec4 old_pos;
    Vec4 unused_pos;
    Vec4 target_pos;
    Vec4 v;
    int alert = 0;
    float old_yaw;
    Moby *target;
    float dist;
    float target_yaw;
    float frame;

    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    apply_big_head_cheat(moby, 0, &vars->head, 2.5f);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, &eudora_camera_pos) < 27.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 21;
        }
    }
    FindNearestTargetMoby(moby, alert ? vars->range * 2.0f : vars->range, &lock);
    target = lock.moby;
    old_yaw = moby->rot.z;
    dist = vec_distance_xy(&moby->pos, &lock);
    target_yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
    frame = get_moby_anim_frame(moby);
    if (eudora_game_mode == GAME_MODE_CUTSCENE) {
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        if (vars->axe != 0) {
            vars->axe->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
    } else if (moby->flags & MOBY_HIDDEN) {
        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        if (vars->axe != 0) {
            vars->axe->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        }
    }
    qcopy(&old_pos, &moby->pos);
    qcopy(&unused_pos, &moby->pos);
    qcopy(&target_pos, &lock.pos);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, &eudora_camera_pos) < 32.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 26;
        }
    }
    FastDecTimer(&vars->steady_timer);
    if (moby->state != AXEBOT_DIES && moby->state != AXEBOT_STARTS) {
        int result;
        float damage;
        HitMessage *hit;
        int response;
        float push_yaw;

        damage = 0.0f;
        hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0);
        response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
        if (hit != 0 && damage != 0.0f && moby->state != AXEBOT_STARTS) {
            if (hit->source != 0) {
                /* What the hero holds in their hand hits from where the hero stands. */
                Hero *hero = &g_hero;
                if ((Moby *)hit->source != hero->items[0].moby) {
                    push_yaw = fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x,
                                          moby->pos.y - ((Moby *)hit->source)->pos.y);
                } else {
                    push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
                }
            } else {
                Hero *hero = &g_hero;
                push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
            }
            vars->knockback.drag = g_frame_time_sq * 12.0f;
            vars->knockback.gravity = g_frame_time_sq * 35.0f;
            vars->knockback.speed = g_frame_time * 7.0f;
            vars->knockback.flags = 9;
            vars->knockback.unk_3D = 0;
            vars->info.health -= damage;
            if (vars->info.health <= 0.0f) {
                response = HIT_KILLS;
            }
            if (vars->steady_timer != 0 && response != HIT_KILLS) {
                if (vars->lean_timer <= 0) {
                    vars->lean = -DEG(30);
                }
                vars->lean_timer = scale_ticks(30);
                vars->color.color[0] = 120;
                StartColorFade(moby, &vars->color);
            } else {
                switch (response) {
                    case HIT_NOTHING:
                        break;
                    case HIT_THROWS:
                    case HIT_DROPS:
                    case HIT_SHAKES_UP:
                        Moby_PlaySound(11, 0, moby);
                        if (vars->lean_timer <= 0) {
                            vars->lean = -DEG(30);
                        }
                        vars->lean_timer = scale_ticks(30);
                        /* The wrench or more than 1 damage makes it stagger, but not while the axe comes down. */
                        if ((((Moby *)hit->source)->oclass == MOBY_CLASS_RATCHET || hit->damage > 1.0f) &&
                            (moby->seq != AXEBOT_ANIM_SWING || frame < 17.0f || frame > 20.0f)) {
                            moby->command |= AXEBOT_SWINGS_NEXT | AXEBOT_NOTICED;
                            blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_STAGGER, 0, scale_ticks(6));
                            set_big_axebot_and_axe_animation_speed(moby, 2.0f);
                            moby->state = AXEBOT_STAGGERS;
                        }
                        vars->push_speed = 3.4f / scale_frames(7.0f) * 0.5f;
                        vars->color.color[0] = 120;
                        StartColorFade(moby, &vars->color);
                        vars->steady_timer = scale_ticks(70);
                        vars->alert_timer = scale_ticks(240);
                        break;
                    case HIT_SHAKES:
                        Moby_PlaySound(11, 0, moby);
                        if (vars->lean_timer <= 0) {
                            vars->lean = -DEG(30);
                        }
                        vars->lean_timer = scale_ticks(30);
                        moby->command |= AXEBOT_SWINGS_NEXT | AXEBOT_NOTICED;
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_STAGGER, 0, scale_ticks(6));
                        set_big_axebot_and_axe_animation_speed(moby, 2.0f);
                        moby->state = AXEBOT_STAGGERS;
                        InitKnockback(moby, &vars->knockback, push_yaw, AXEBOT_ANIM_STAGGER, 1, 0);
                        vars->knockback.top_anim_time = 5.0f;
                        vars->knockback.land_anim_time = 10.0f;
                        vars->push_speed = 3.4f / scale_frames(7.0f);
                        vars->color.color[0] = 120;
                        StartColorFade(moby, &vars->color);
                        vars->steady_timer = scale_ticks(70);
                        vars->alert_timer = scale_ticks(240);
                        break;
                    case HIT_THROWS_UP:
                    case HIT_THROWS_FAR:
                        Moby_PlaySound(11, 0, moby);
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_KNOCKED_DOWN, 2, scale_ticks(4));
                        vars->wait = scale_ticks(40);
                        moby->state = AXEBOT_STANDS;
                        vars->push_speed = 3.4f / scale_frames(7.0f);
                        vars->color.color[0] = 120;
                        StartColorFade(moby, &vars->color);
                        vars->steady_timer = scale_ticks(70);
                        vars->alert_timer = scale_ticks(240);
                        break;
                    case HIT_KILLS:
                        vars->knockback.height = 1.0f;
                        vars->knockback.radius = 1024;
                        set_knockback_arc(&vars->knockback, 5.7f, 4.0f);
                        *(Quad *)&v = *(Quad *)&hit->push;
                        split_hit_push(&v, &push_yaw, &vars->knockback.speed, &vars->knockback.rise_speed);
                        InitKnockback(moby, &vars->knockback, push_yaw, 7, 1, 0);
                        vars->knockback.top_anim_time = 12.0f;
                        vars->knockback.land_anim_time = 25.0f;
                        moby->state = AXEBOT_DIES;
                        vars->color.color[0] = 120;
                        StartColorFade(moby, &vars->color);
                        SetDeathBits(moby, 0, -1);
                        break;
                    case HIT_KILLS_AND_THROWS:
                    case HIT_FLASHES:
                    case HIT_FLASHES_TARGET:
                    case HIT_IGNORED:
                        break;
                }
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(240);
    }
    vars->info.taunter = 0;
    fast_dec_byte_timer(&vars->alert_timer);
    if (moby->state != AXEBOT_STARTS && vars->info.morph != 1) {
        if (vars->axe != 0) {
            DeleteMoby(vars->axe);
        }
        DeleteMoby(moby);
        return;
    }
    FastDecTimer(&vars->wait);
    switch (moby->state) {
        /* Once: its values, the joints it turns, and how it starts. */
        case AXEBOT_STARTS:
            vars->info.health = 3.0f;
            vars->info.max_health = 3;
            vars->info.weight = 2;
            vars->info.morph = 1;
            vars->info.wrench_sound = 0;
            vars->info.aim_height = 1.5f;
            moby->command = 0;
            vars->fall_speed = 0.0f;
            vars->axe = 0;
            vars->sound_timer = 0;
            qcopy(&vars->home, &moby->pos);
            if (vars->head.attached == 0) {
                AttachManipulator(moby, 0, &vars->head);
            }
            AttachManipulator(moby, 12, &vars->waist);
            vars->waist_yaw = moby->rot.z;
            vars->info.look_range = 10;
            vars->info.look_height = 12;
            if (vars->starts_waiting != 0) {
                moby->state = AXEBOT_WAITS;
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_WAIT_START, 0, scale_ticks(12));
            } else {
                moby->state = AXEBOT_STANDS;
            }
            break;
        /* Breathes and fidgets. Follows its path once when the hero comes into start_cuboid or it is alert. Else it
           swings at a near target, or notices one that it sees for the first time. */
        case AXEBOT_STANDS: {
            if (moby->next_seq == AXEBOT_ANIM_KNOCKED_DOWN && vars->wait == scale_ticks(37)) {
                Moby_PlaySound(2, 0, moby);
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && AXEBOT_CANNOT_SEE(vars, alert, dist)) {
                int anims[6];

                libc_memset(anims, 0, sizeof(anims));
                anims[5] = AXEBOT_ANIM_FIDGET;
                blend_big_axebot_and_axe_animation(moby, anims[random_integer_below(6)], 0, scale_ticks(24));
            } else if (moby->next_seq != AXEBOT_ANIM_READY &&
                       (moby->next_seq != AXEBOT_ANIM_KNOCKED_DOWN || (moby->anim_flags & MOBY_ANIM_LOOPED))) {
                if (AXEBOT_SEES(vars, alert, dist)) {
                    blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_READY, 0, scale_ticks(24));
                }
            }
            if (vars->start_cuboid != -1 && vars->path != -1 && vars->path_started == 0 &&
                (alert || is_point_in_cuboid(&g_hero.motion.pos, vars->start_cuboid) != 0)) {
                moby->state = AXEBOT_FOLLOWS_PATH;
                moby->command |= AXEBOT_NOTICED;
                vars->path_started = 1;
            } else {
                if (moby->seq == AXEBOT_ANIM_READY && fast_dec_byte_timer(&vars->sound_timer) != 0) {
                    Moby_PlaySound(10, 0, moby);
                    vars->sound_timer = scale_ticks(180);
                }
                if (vars->wait == 0) {
                    if (dist < AXEBOT_SWING_RANGE) {
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_SWING, 4, scale_ticks(12));
                        moby->state = AXEBOT_SWINGS;
                    } else if (AXEBOT_SEES(vars, alert, dist)) {
                        int is_new = (moby->command & AXEBOT_NOTICED) == 0;
                        if (is_new) {
                            blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_NOTICE, 0, scale_ticks(12));
                            moby->state = AXEBOT_NOTICES;
                            moby->command |= AXEBOT_NOTICED;
                        }
                    }
                }
            }
            break;
        }
        /* After the animation it stands again. */
        case AXEBOT_NOTICES:
            if (moby->seq == AXEBOT_ANIM_NOTICE && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                blend_big_axebot_and_axe_animation(
                    moby, AXEBOT_SEES(vars, alert, dist) ? AXEBOT_ANIM_READY : AXEBOT_ANIM_STAND, 0, scale_ticks(12));
                moby->state = AXEBOT_STANDS;
            }
            break;
        /* As AXEBOT_STANDS, without the path. */
        case AXEBOT_WAITS:
            if (moby->seq != AXEBOT_ANIM_STAND && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_WAIT, 0, scale_ticks(12));
            }
            if (vars->wait == 0) {
                if (dist < AXEBOT_SWING_RANGE) {
                    blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_SWING, 4, scale_ticks(12));
                    moby->state = AXEBOT_SWINGS;
                } else if (AXEBOT_SEES(vars, alert, dist)) {
                    int is_new = (moby->command & AXEBOT_NOTICED) == 0;
                    if (is_new) {
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_NOTICE, 0, scale_ticks(12));
                        moby->state = AXEBOT_NOTICES;
                        moby->command |= AXEBOT_NOTICED;
                    }
                }
            }
            break;
        /* Walks from point to point at 6 a second. Swings when the target is near; at the end of the path it stands. */
        case AXEBOT_FOLLOWS_PATH: {
            LevelPath *path = eudora_paths[vars->path];
            float yaw;

            if (moby->next_seq != AXEBOT_ANIM_WALK) {
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_WALK, 0, scale_ticks(12));
            }
            if (dist < AXEBOT_SWING_RANGE) {
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_SWING, 4, scale_ticks(12));
                moby->state = AXEBOT_SWINGS;
            }
            if (vec_distance_xy(&path->points[vars->path_point], &moby->pos) < 1.0f) {
                vars->path_point++;
                if (vars->path_point == path->count) {
                    if (AXEBOT_CANNOT_SEE(vars, alert, dist)) {
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_STAND, 0, scale_ticks(24));
                    } else {
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_READY, 0, scale_ticks(24));
                    }
                    moby->state = AXEBOT_STANDS;
                    break;
                }
            }
            yaw = fast_atan2(path->points[vars->path_point].x - moby->pos.x,
                             path->points[vars->path_point].y - moby->pos.y);
            moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(720),
                                     g_frame_time_sq * DEG(360), g_frame_time * DEG(180));
            v.f[0] = FastCos(moby->rot.z) * (g_frame_time * 6.0f);
            v.f[1] = FastSin(moby->rot.z) * (g_frame_time * 6.0f);
            v.f[2] = 0.0f;
            FastVecAdd(&v, &v, &moby->pos);
            move_moby_xy_with_collision_constraints(moby, &moby->pos, &v, 0.25f, 1.5f, 0.75f, DEG(50), 1);
            break;
        }
        /* Walks to the target on its leg rig, and swings when it is near. */
        case AXEBOT_CHASES:
            if (moby->command & AXEBOT_RESET_LEGS) {
                moby->command &= ~AXEBOT_RESET_LEGS;
                reset_leg_rig_from_animation(moby, &vars->legs);
            }
            vars->walk_yaw = SpringTurn(moby->rot.z, target_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(360),
                                        g_frame_time_sq * DEG(7200), g_frame_time * DEG(720));
            leg_walker_update(moby, &vars->legs, g_frame_time * 4.0f, vars->walk_yaw, g_frame_time_sq * 20.0f);
            if (dist < AXEBOT_SWING_RANGE) {
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_SWING, 4, scale_ticks(12));
                moby->state = AXEBOT_SWINGS;
            } else if (vars->area_path != -1) {
                /* Two metres before the edge of its area it stops, and goes home when the target is outside. */
                v.f[0] = FastCos(moby->rot.z) * 2.0f;
                v.f[1] = FastSin(moby->rot.z) * 2.0f;
                v.f[2] = 0.0f;
                FastVecAdd(&v, &v, &moby->pos);
                if (point_in_path_xy(&v, eudora_paths[vars->area_path]->points, eudora_paths[vars->area_path]->count) ==
                    0) {
                    vars->turn_velocity = 0.0f;
                    blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_JUMP_BACK, 0, scale_ticks(12));
                    moby->state = AXEBOT_TURNS_BACK;
                }
                if (point_in_path_xy(&target_pos, eudora_paths[vars->area_path]->points,
                                     eudora_paths[vars->area_path]->count) == 0) {
                    moby->state = AXEBOT_GOES_HOME;
                }
            }
            break;
        /* Walks home at 4 a second and stands there, or when the target is in its area. */
        case AXEBOT_GOES_HOME:
            if (dist < AXEBOT_SWING_RANGE) {
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_SWING, 4, scale_ticks(12));
                moby->state = AXEBOT_SWINGS;
            } else {
                float yaw;

                if (moby->command & AXEBOT_RESET_LEGS) {
                    moby->command &= ~AXEBOT_RESET_LEGS;
                    reset_leg_rig_from_animation(moby, &vars->legs);
                }
                yaw = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);
                vars->walk_yaw = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(360),
                                            g_frame_time_sq * DEG(7200), g_frame_time * DEG(720));
                leg_walker_update(moby, &vars->legs, g_frame_time * 4.0f, vars->walk_yaw, g_frame_time_sq * 20.0f);
                if (vec_distance_xy(&moby->pos, &vars->home) < 2.0f) {
                    moby->state = AXEBOT_STANDS;
                }
                if (vars->area_path != -1) {
                    v.f[0] = FastCos(moby->rot.z) * 2.0f;
                    v.f[1] = FastSin(moby->rot.z) * 2.0f;
                    v.f[2] = 0.0f;
                    FastVecAdd(&v, &v, &moby->pos);
                    if (point_in_path_xy(&v, eudora_paths[vars->area_path]->points,
                                         eudora_paths[vars->area_path]->count) == 0) {
                        vars->turn_velocity = 0.0f;
                        blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_JUMP_BACK, 0, scale_ticks(12));
                        moby->state = AXEBOT_TURNS_BACK;
                        moby->command |= AXEBOT_TURNS_HOME;
                    }
                    if (point_in_path_xy(&target_pos, eudora_paths[vars->area_path]->points,
                                         eudora_paths[vars->area_path]->count) != 0) {
                        moby->state = AXEBOT_STANDS;
                    }
                }
            }
            break;
        /* The axe hits in the frames 17 to 19. After the swing it stands, and does nothing for 1.5 seconds. */
        case AXEBOT_SWINGS:
            if (moby->seq == moby->next_seq && get_moby_anim_frame(moby) >= 17.0f &&
                get_moby_anim_frame(moby) < 20.0f && absolute_float(moby->pos.z - lock.pos.f[2]) < 2.0f &&
                vec_distance_xy(&moby->pos, &lock) < AXEBOT_SWING_RANGE) {
                float pos[4];

                v.f[0] = FastCos(target_yaw) * 0.2f;
                v.f[1] = FastSin(target_yaw) * 0.2f;
                v.f[2] = 0.0f;
                qcopy(pos, &lock.pos);
                pos[2] += 0.75f;
                if (target != 0) {
                    PostHitMessage(target, (int)moby, HIT_HURTS_HERO, pos, &v, 1.0f);
                }
            }
            /* After a stagger the swing began at 1.5 times the speed. */
            if (frame > 20.0f) {
                if (moby->anim_speed > 1.0f) {
                    float speed = moby->anim_speed - g_frame_time * 3.0f;

                    if (speed < 1.0f) {
                        speed = 1.0f;
                    }
                    set_big_axebot_and_axe_animation_speed(moby, speed);
                }
            }
            if (moby->seq == AXEBOT_ANIM_SWING && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                vars->wait = scale_ticks(90);
                blend_big_axebot_and_axe_animation(
                    moby, AXEBOT_SEES(vars, alert, dist) ? AXEBOT_ANIM_READY : AXEBOT_ANIM_STAND, 0, scale_ticks(12));
                moby->state = AXEBOT_STANDS;
            }
            break;
        /* After frame 13 it swings back, a bit faster than usual. */
        case AXEBOT_STAGGERS:
            if (!(moby->next_seq == AXEBOT_ANIM_STAGGER && (moby->seq != moby->next_seq || frame <= 13.0f))) {
                if (moby->command & AXEBOT_SWINGS_NEXT) {
                    moby->command &= ~AXEBOT_SWINGS_NEXT;
                    blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_SWING, 4, scale_ticks(6));
                    set_big_axebot_and_axe_animation_speed(moby, 1.5f);
                    moby->state = AXEBOT_SWINGS;
                } else if (moby->next_seq == AXEBOT_ANIM_JUMP_BACK && (frame < 28.0f || moby->seq != moby->next_seq)) {
                    /* The rest is a jump back, which nothing starts in this state. */
                    float max_speed = frame_scale * 0.11111111f;

                    if (vars->jump_speed < max_speed) {
                        vars->jump_speed += g_frame_time_sq * 20.0f;
                    } else {
                        vars->jump_speed = max_speed;
                    }
                    BuildSphericalOffset(&v, vars->jump_speed, vars->walk_yaw, moby->rot.y);
                    FastVecAdd(&moby->pos, &moby->pos, &v);
                    moby->rot.z = SpringTurn(moby->rot.z, target_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(180),
                                             g_frame_time_sq * DEG(360), g_frame_time * DEG(240));
                } else if (vars->jump_speed > 0.0f) {
                    vars->jump_speed -= g_frame_time_sq * 200.0f;
                    BuildSphericalOffset(&v, vars->jump_speed, vars->walk_yaw, moby->rot.y);
                    FastVecAdd(&moby->pos, &moby->pos, &v);
                    moby->rot.z = SpringTurn(moby->rot.z, target_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(180),
                                             g_frame_time_sq * DEG(360), g_frame_time * DEG(240));
                } else {
                    moby->state = AXEBOT_STANDS;
                    vars->wait = 0;
                }
            }
            break;
        /* Turns while it jumps, then chases again. */
        case AXEBOT_TURNS_BACK:
            if (moby->seq == AXEBOT_ANIM_JUMP_BACK && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                moby->state = AXEBOT_CHASES;
                moby->command = (moby->command | AXEBOT_RESET_LEGS) & ~AXEBOT_TURNS_HOME;
                blend_big_axebot_and_axe_animation(moby, AXEBOT_ANIM_CHASE, 0, scale_ticks(12));
            } else if (moby->command & AXEBOT_TURNS_HOME) {
                float yaw = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);

                moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(180),
                                         g_frame_time_sq * DEG(360), g_frame_time * DEG(240));
            } else {
                moby->rot.z = SpringTurn(moby->rot.z, target_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(180),
                                         g_frame_time_sq * DEG(360), g_frame_time * DEG(240));
            }
            break;
        /* Thrown by the last hit. When that is over it explodes into three pieces. */
        case AXEBOT_DIES:
            if ((step_moby_motion(moby, &vars->knockback) & KNOCK_ANIM_ENDED) || moby->pos.z < 1.0f) {
                big_axebot_explode(moby);
                if (vars->axe != 0) {
                    DeleteMoby(vars->axe);
                }
                SetDeathBits(moby, 0, -1);
                /* Three pieces of it. */
                SpawnBreakFragment(moby, MOBY_CLASS_BIG_AXEBOT_PIECE_1944, &moby->pos, &moby->rot, 0, 0, 0.0f,
                                   eudora_zero_vector, eudora_zero_vector, eudora_zero_vector);
                SpawnBreakFragment(moby, MOBY_CLASS_BIG_AXEBOT_PIECE_1945, &moby->pos, &moby->rot, 0, 0, 0.0f,
                                   eudora_zero_vector, eudora_zero_vector, eudora_zero_vector);
                SpawnBreakFragment(moby, MOBY_CLASS_BIG_AXEBOT_PIECE_1946, &moby->pos, &moby->rot, 0, 0, 0.0f,
                                   eudora_zero_vector, eudora_zero_vector, eudora_zero_vector);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    StepColorFade(moby, &vars->color);
    /* The push of a hit and the lean of its body die away. */
    if (vars->push_speed > 0.0f) {
        Hero *hero = &g_hero;

        v.f[0] = FastCos(fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1])) *
                 vars->push_speed;
        v.f[1] = FastSin(fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1])) *
                 vars->push_speed;
        v.f[2] = 0.0f;
        FastVecAdd(&v, &v, &moby->pos);
        if (vars->fall_speed == 0.0f) {
            vars->push_speed += -3.4f / (scale_frames(7.0f) * scale_frames(7.0f));
        }
        move_moby_xy_with_collision_constraints(moby, &moby->pos, &v, 0.25f, 1.5f, 0.75f, DEG(50), 1);
    }
    vars->lean *= 0.96f;
    fast_dec_timer(&vars->lean_timer);
    build_axis_rotation_quaternion(&v, 1, vars->lean);
    build_axis_rotation_quaternion(&vars->head.quat, 2, 0.0f);
    multiply_quaternions(&vars->head.quat, &vars->head.quat, &v);
    if (moby->state != AXEBOT_STAGGERS) {
        vars->last_state = moby->state;
    }
    /* It falls, and stands on ground that is at most 2 m higher. */
    vars->fall_speed += g_frame_time_sq * 29.8f;
    moby->pos.z -= vars->fall_speed - 2.0f;
    {
        float ground = probe_ground_height(&moby->pos, 0, 0.5f);

        moby->pos.z -= 2.0f;
        if (moby->pos.z < ground) {
            moby->pos.z = ground;
            vars->fall_speed = 0.0f;
        }
    }
    if (moby->pos.z < vars->home.f[2] - 8.0f) {
        big_axebot_explode(moby);
        if (vars->axe != 0) {
            DeleteMoby(vars->axe);
        }
        DeleteMoby(moby);
        return;
    }
    if (moby->state != AXEBOT_STARTS) {
        float turn[4];
        float matrix[4][4];
        float unused[4];
        {
            /* The upper body turns with the target, from where it looked before. */
            vars->waist_yaw = FastAddRots(vars->waist_yaw, FastSubRots(moby->rot.z, old_yaw));
            get_moby_joint_matrix_in_level(moby, 12, matrix);
            matrix_to_euler(matrix, unused);
            build_axis_rotation_quaternion(turn, 2, FastSubRots(target_yaw, vars->waist_yaw));
            vars->waist_yaw = target_yaw;
            multiply_quaternions(&vars->waist.quat, &vars->waist.quat, turn);
        }
    }
    if (vars->axe != 0) {
        float matrix[4][4];
        {
            Moby *axe;

            /* The axe is in its hand, joint 13. */
            get_moby_joint_matrix_in_level(moby, 13, matrix);
            axe = vars->axe;
            qcopy(&axe->pos, matrix[3]);
            MobyAnimAdvance(axe);
            moby_build_matrix(vars->axe);
            copy_matrix3x4(&vars->axe->rot_row0, matrix);
            normalize_vector_triplet(&vars->axe->rot_row0);
            refresh_moby_spatial_bounds_from_basis(vars->axe);
            vars->axe->flags |= MOBY_NO_BOUNDS | MOBY_NO_UPDATE;
        }
    } else {
        float pos[4];

        moby_point_position(moby, 11, pos);
        vars->axe = spawn_axe_moby(moby, pos);
    }
}

/* ---- Circular saw robot ---- */

/* Moby.state of it */
enum CircularSawState {
    SAW_STARTS = 0,
    SAW_WANDERS = 1, /* around its home, until it sees the hero */
    /* it falls, then wanders. The ship of Novalis that drops robots sets it (stationary_ship_update), but has no such
       robot; nothing on Eudora does */
    SAW_IS_DROPPED = 2,
    SAW_CHASES = 3,
    SAW_PATROLS = 4, /* along a path */
    SAW_WORKS = 5, /* saws at a cuboid of its patrol */
    SAW_IS_HIT = 6,
    SAW_ATTACKS = 7,
    SAW_DIES = 8, /* nothing sets it: a robot without health breaks at once */
    SAW_IN_CANNON = 9 /* the Suck Cannon took it */
};

/* Its animations. The ones of the Suck Cannon are in circular_saw_suck_anims. */
enum CircularSawAnim {
    SAW_ANIM_STAND = 0,
    SAW_ANIM_WALK = 1, /* forwards; walk_side chooses one of the four (eudora_circular_saw_walk_anims) */
    SAW_ANIM_WALK_BACK = 2,
    SAW_ANIM_WALK_RIGHT = 3,
    SAW_ANIM_WALK_LEFT = 4,
    SAW_ANIM_5 = 5,
    SAW_ANIM_NOTICE = 6,
    SAW_ANIM_ATTACK = 7,
    SAW_ANIM_HIT = 8
};

/* CircularSawVars.work_step */
enum CircularSawWork { SAW_WORK_GOES_THERE = 0, SAW_WORK_SAWS = 1, SAW_WORK_TURNS_AWAY = 2 };

/* CircularSawVars.flags */
#define SAW_NOTICED 1 /* it notices the hero only once */
#define SAW_ATTACKED 2 /* only written */

/* pvars */
typedef struct CircularSawVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 morph 1: the Morph-o-Ray may change it. The ray sets 2, and then it goes */
    MobyWalk walk; /* 0x60 only its fall_speed is used after the start */
    ColorFade color; /* 0xB0 */
    Knockback knockback; /* 0xC0 filled in and never started; the Suck Cannon uses it */
    Vec4 home; /* 0x120 where it was placed */
    f32 turn_velocity; /* 0x130 */
    u8 pad_134[2];
    s16 alert_timer; /* 0x136 while it runs, it sees twice as far and chases what is outside of its area too */
    s32 area_path; /* 0x138 it stays inside this path, -1 everywhere */
    f32 push_speed; /* 0x13C a hit pushes it back, slower and slower */
    f32 range; /* 0x140 how far it sees (data: 16 m) */
    s16 walk_anim_timer; /* 0x144 until it may change its walking animation */
    s16 timer; /* 0x146 it does not attack until this is 0 */
    f32 unk_148; /* 0x148 4 or 0 (data); nothing reads it */
    u8 walk_side; /* 0x14C which way it walks: forwards 0, or 1 to 3 quarter turns from that */
    u8 hit_timer; /* 0x14D no new hit counts while it runs */
    u16 flags; /* 0x14E */
    s32 patrol_path; /* 0x150 -1 none */
    s32 patrol_point; /* 0x154 */
    s16 work_cuboid; /* 0x158 */
    s16 work_step; /* 0x15A CircularSawWork */
    u8 pad_15C[4];
    s32 work_cuboids[4]; /* 0x160 where it saws on its patrol, -1 none */
    s32 unk_170[2]; /* 0x170 1 (data); nothing reads them */
    u8 pad_178[8];
    SuckRecord suck; /* 0x180 */
    f32 engine_volume; /* 0x230 */
    f32 engine_pitch; /* 0x234 */
    s32 engine_voice; /* 0x238 -1 none */
    u8 pad_23C[4];
    Vec4 wander_home; /* 0x240 from here on what update_object_wander_movement gets */
    f32 unk_250; /* 0x250 0.4 (data); not read, as WanderState.radius */
    f32 wander_speed; /* 0x254 */
    f32 wander_turn; /* 0x258 */
    f32 wander_radius; /* 0x25C */
    u8 pad_260[16];
    Manip turn_joint; /* 0x270 for joint 7; only the big head cheat attaches it */
} CircularSawVars;

/* The target is as close as it can see. Twice as far when it was hit or a Taunter calls it. */
#define SAW_SEES(vars, alert, dist) ((alert) ? (dist) < (vars)->range * 2.0f : (dist) < (vars)->range)
#define SAW_IN_AREA(vars, pos)  \
    ((vars)->area_path == -1 || \
     point_in_path_xy(pos, eudora_paths[(vars)->area_path]->points, eudora_paths[(vars)->area_path]->count) != 0)
#define SAW_SPEED 3.0f /* metres per second, in a chase; 2 at work */

/* KEPT: with a `long` for the moby GCC 2.95 loads the arguments in the order that matches. */
extern int voice_is_playing_v(long moby, int voice) __asm__("func_L00_0028EB98");

/* The sound of its engine, which goes up and down with the animation. No sound in the Suck Cannon.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/entities/0029eb20.c, FUN_L04_002c1b80. */
void update_circular_saw_engine_sound(Moby *moby) {
    CircularSawVars *vars = (CircularSawVars *)moby->pvars;
    f32 volume;
    f32 pitch;

    if (moby->state != SAW_IN_CANNON) {
        if (voice_is_playing_v((long)moby, vars->engine_voice) == 0 && moby->next_seq < 8) {
            vars->engine_voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            vars->engine_volume = IntToFloat(VOICE_MAX_VOLUME);
            vars->engine_pitch = 0;
        }
        switch (moby->next_seq) {
            case SAW_ANIM_STAND:
                pitch = 0.0f;
                volume = IntToFloat(VOICE_MAX_VOLUME) * 0.6f;
                break;
            case SAW_ANIM_WALK:
                pitch = 3.0f;
                volume = IntToFloat(VOICE_MAX_VOLUME);
                break;
            case SAW_ANIM_WALK_BACK:
                pitch = -2.0f;
                volume = IntToFloat(VOICE_MAX_VOLUME);
                break;
            case SAW_ANIM_WALK_RIGHT:
            case SAW_ANIM_WALK_LEFT:
                pitch = 4.0f;
                volume = IntToFloat(VOICE_MAX_VOLUME);
                break;
            case SAW_ANIM_5:
            case SAW_ANIM_NOTICE:
            case SAW_ANIM_ATTACK:
                pitch = 0.0f;
                volume = IntToFloat(VOICE_MAX_VOLUME) * 0.8f;
                break;
            default:
                goto release;
        }
    } else {
    release:
        if (vars->engine_voice != -1) {
            VoicePoolRow *voice = VOICE_ROW(vars->engine_voice);
            if (voice->owner == moby && voice->state != VOICE_FREE) {
                Sound_StopSlot(vars->engine_voice);
            }
        }
        vars->engine_voice = -1;
        return;
    }
    ApproachValue(&vars->engine_volume, volume, IntToFloat(VOICE_MAX_VOLUME) * g_frame_time * 2.0f);
    ApproachValue(&vars->engine_pitch, pitch, g_frame_time * 8.0f);
    Sound_SetVolume(vars->engine_voice, truncate_float_to_s32(vars->engine_volume));
    Sound_SetPitchBend(vars->engine_voice, truncate_float_to_s32(vars->engine_pitch));
}

/* What is left of it: stops the engine, drops its bolts and explodes. The caller deletes it. */
void spawn_circular_saw_destruction_effects(Moby *moby) {
    float pos[4];
    float velocity[4];
    CircularSawVars *vars = (CircularSawVars *)moby->pvars;
    int voice;
    int none;

    clear_vector(velocity);
    voice = vars->engine_voice;
    if (voice != -1) {
        VoicePoolRow *row = VOICE_ROW(voice);
        if (row->owner == moby) {
            if (row->state != VOICE_FREE) {
                Sound_StopSlot(voice);
            }
        }
    }
    none = -1;
    vars->engine_voice = none;
    SetDeathBits(moby, 0, -1);
    moby_point_position(moby, 5, pos);
    spawn_explosion(moby, velocity, pos, 0.0f, 0.0f, 10, 3, 4, 2.0f, 1.0f, 100000.0f, 1.0f, -1, 15.0f, 1, 1, none, 0);
    Moby_PlaySound(1, 0, moby);
}

/* May this saw begin to attack? Returns 1 when no other saw, whatever it does, is within 3 m of this one or closer to
   the target. (One that is within 1.5 m of the hero, or that they run into, does not ask.) */
int check_circular_saw_melee_attack_spacing(Moby *moby) {
    CircularSawVars *vars = (CircularSawVars *)moby->pvars;
    TargetLock lock;
    float dist;
    float range;
    Moby *other;
    int alert = 0;
    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    if (alert) {
        float x = vars->range;
        range = x + x;
    } else {
        range = vars->range;
    }
    FindNearestTargetMoby(moby, range, &lock);
    dist = vec_distance_xy(&moby->pos, &lock);
    for (other = eudora_updated_mobys; other != 0; other = other->next) {
        if (other != moby && other->oclass == MOBY_CLASS_CIRCULAR_SAW_ENEMY) {
            Vec4f *pos = &other->pos;
            if (vec_distance_xy(&moby->pos, pos) < 3.0f || vec_distance_xy(pos, &lock) < dist) {
                return 0;
            }
        }
    }
    return 1;
}

extern float eudora_circular_saw_separation_weight SDATA(eudora_circular_saw_separation_weight);

/* Where a robot in a chase goes (`out`): the closest one to the target itself, the others to a ring of 4.5 to 5.5 m
   around it, and 3 m away from each other. Returns the direction to face. `range` is worked out again here. */
float compute_circular_saw_flock_steering(Moby *moby, float *out, float range) {
    float way[4];
    TargetLock lock;
    CircularSawVars *vars = (CircularSawVars *)moby->pvars;
    Moby *other;
    float dist;
    float weights;
    int closest;
    int alert = 0;
    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    if (alert) {
        range = vars->range + vars->range;
    } else {
        range = vars->range;
    }
    FindNearestTargetMoby(moby, range, &lock);
    dist = vec_distance_xy(&moby->pos, &lock);
    clear_vector(out);
    closest = 1;
    other = eudora_updated_mobys;
    weights = 0.0f;
    for (; other != 0; other = other->next) {
        if (other == moby || other->oclass != moby->oclass) {
            continue;
        }
        if (vec_distance_xy(&other->pos, &moby->pos) < 3.0f) {
            FastVecSub(way, &moby->pos, &other->pos);
            FastVecScale(way, way, eudora_circular_saw_separation_weight);
            FastVecAdd(out, out, way);
            weights += eudora_circular_saw_separation_weight;
        }
        if (vec_distance_xy(&other->pos, &lock) < dist) {
            closest = 0;
        }
    }
    if (!closest) {
        float away;
        FastVecSub(way, &moby->pos, &lock);
        if (dist < 4.5f) {
            away = 5.0f;
        } else if (5.5f < dist) {
            away = -5.0f;
        } else {
            away = 0.0f;
        }
        vec_scale_to_length(way, way, away * 10.0f);
        weights += 10.0f;
        FastVecAdd(out, out, way);
        FastVecScale(out, out, 1.0f / weights);
        FastVecAdd(out, out, &moby->pos);
    } else {
        /* BUG: what the others add to it is lost here (assumed). */
        qcopy(out, &lock);
    }
    if (vec_distance_xy(&moby->pos, out) < 1.0f) {
        qcopy(out, &moby->pos);
        return fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
    }
    return fast_atan2(out[0] - moby->pos.x, out[1] - moby->pos.y);
}

typedef struct FourInts {
    int v[4];
} FourInts;

extern FourInts eudora_circular_saw_hit_joints; /* the middle of its two saws, and its two shoulders */
extern FourInts eudora_circular_saw_walk_anims; /* by walk_side */
extern u8 circular_saw_suck_anims; /* the first of SuckRecord.anims; KEPT: not an array */
extern CollisionHit eudora_coll_hit;
extern LevelCuboid *eudora_cuboids MACRO_ADDR;

/* A circular saw robot. It wanders around its home, or patrols a path and saws at the cuboids on it. When it sees the
   hero it chases them together with the others (compute_circular_saw_flock_steering); the saw does 1 damage. One hit
   breaks it. */
void circular_saw_enemy_update(Moby *moby) {
    CircularSawVars *vars = (CircularSawVars *)moby->pvars;
    TargetLock lock;
    Vec4 old_pos;
    Vec4 goal;
    int alert = 0;
    float yaw = moby->rot.z;
    Moby *target;
    float frame;
    float dist;
    float target_yaw;

    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    apply_big_head_cheat(moby, 7, &vars->turn_joint, 2.9f);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, &eudora_camera_pos) < 27.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 21;
        }
    }
    FindNearestTargetMoby(moby, alert ? vars->range * 2.0f : vars->range, &lock);
    target = lock.moby;
    frame = get_moby_anim_frame(moby);
    dist = vec_distance_xy(&moby->pos, &lock);
    qcopy(&old_pos, &moby->pos);
    qcopy(&goal, &moby->pos);
    moby->update_dist = 32;
    update_circular_saw_engine_sound(moby);
    /* It attacks the hero when they are right in front of it or within 1.5. */
    if (moby->state == SAW_WANDERS || moby->state == SAW_CHASES) {
        Hero *hero = &g_hero;
        if ((Moby *)hero->moby_ahead == moby || fast_vec_dist(&moby->pos, &hero->motion.pos) < 1.5f) {
            MobyBlendAnimation(moby, SAW_ANIM_ATTACK, 0, scale_ticks(10));
            vars->timer = scale_ticks(60);
            moby->state = SAW_ATTACKS;
        }
    }
    fast_dec_byte_timer(&vars->hit_timer);
    if (moby->state != SAW_DIES && moby->state != SAW_STARTS) {
        int result;
        float damage;
        HitMessage *hit;
        int response;
        float push_yaw;

        damage = 0.0f;
        hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0);
        response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
        if (hit != 0 && moby->state != SAW_STARTS && vars->hit_timer == 0) {
            if (hit->source != 0) {
                Hero *hero = &g_hero;
                if ((Moby *)hit->source != hero->items[0].moby) {
                    push_yaw = fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x,
                                          moby->pos.y - ((Moby *)hit->source)->pos.y);
                } else {
                    push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
                }
            } else {
                Hero *hero = &g_hero;
                push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
            }
            vars->knockback.gravity = 0.008f;
            vars->knockback.drag = 0.0005f;
            vars->knockback.speed = g_frame_time * 4.0f;
            vars->knockback.flags = 9;
            vars->knockback.unk_3D = 0;
            if (((Moby *)hit->source)->oclass == MOBY_CLASS_PYROCITOR ||
                ((Moby *)hit->source)->oclass == MOBY_CLASS_TESLA_CLAW) {
                hit->damage = 1.0f;
                damage = 1.0f;
            }
            vars->info.health -= damage;
            if (vars->info.health <= 0.0f) {
                response = HIT_KILLS;
            }
            vars->alert_timer = scale_ticks(240);
            switch (response) {
                case HIT_NOTHING:
                    break;
                case HIT_KILLS:
                case HIT_KILLS_AND_THROWS:
                    spawn_circular_saw_destruction_effects(moby);
                    DeleteMoby(moby);
                    return;
                case HIT_THROWS:
                case HIT_THROWS_UP:
                case HIT_THROWS_FAR:
                case HIT_DROPS:
                    MobyBlendAnimation(moby, SAW_ANIM_HIT, 0, scale_ticks(5));
                    if (((Moby *)hit->source)->oclass == MOBY_CLASS_BLASTER_SHOT ||
                        ((Moby *)hit->source)->oclass == MOBY_CLASS_PYROCITOR) {
                        vars->push_speed = 10.0f / scale_frames(15.0f) * 0.5f;
                    } else {
                        vars->push_speed = 10.0f / scale_frames(15.0f);
                    }
                    moby->state = SAW_IS_HIT;
                    moby->rot.z = FastAddRots(DEG(180), push_yaw);
                    vars->color.color[0] = 120;
                    StartColorFade(moby, &vars->color);
                    vars->hit_timer = scale_ticks(20);
                    vars->color.color[0] = 120;
                    StartColorFade(moby, &vars->color);
                    vars->hit_timer = scale_ticks(20);
                    break;
                case HIT_SHAKES:
                case HIT_SHAKES_UP:
                case HIT_FLASHES:
                case HIT_FLASHES_TARGET:
                case HIT_IGNORED:
                    break;
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(240);
    }
    vars->info.taunter = 0;
    FastDecTimer(&vars->alert_timer);
    /* While it attacks, four balls on its saw hit what they touch. */
    if (moby->state == SAW_ATTACKS && moby->seq == SAW_ANIM_ATTACK && frame > 15.0f && frame < 44.0f) {
        int i;
        for (i = 0; i < 4; i++) {
            HitInfo blow;
            Vec4 pos;
            FourInts joints = eudora_circular_saw_hit_joints;
            {
                moby_point_position(moby, joints.v[i], &pos);
                blow.source = moby;
                blow.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
                blow.damage = 1.0f;
                FastVecSub(&blow.push, &g_hero.motion.pos, &moby->pos);
                vec_scale_to_length(&blow.push, &blow.push, g_frame_time * 10.0f);
                blow.has_push = 1;
                coll_sphere_mobys(&pos, 0.5f, COLL_BOTH_SIDES, moby, &blow);
                if ((Moby *)eudora_coll_hit.moby == target) {
                    vars->timer = vars->timer < scale_ticks(60) ? vars->timer : scale_ticks(60);
                }
            }
        }
    }
    if (moby->state != SAW_STARTS && vars->info.morph != 1) {
        int voice = vars->engine_voice;
        if (voice != -1) {
            VoicePoolRow *row = VOICE_ROW(voice);
            if (row->owner == moby) {
                if (row->state != VOICE_FREE) {
                    Sound_StopSlot(voice);
                }
            }
        }
        vars->engine_voice = -1;
        DeleteMoby(moby);
        return;
    }
    FastDecTimer(&vars->timer);
    switch (moby->state) {
        /* Once: its values, then it wanders, or patrols when it has a path. */
        case SAW_STARTS: {
            float per_second;
            vars->info.health = 1.0f;
            vars->info.max_health = 1;
            vars->info.weight = 0;
            vars->info.morph = 1;
            vars->info.wrench_sound = 0;
            vars->info.aim_height = 0.75f;
            vars->info.look_range = 8;
            vars->info.look_height = 6;
            MoveCtl_Init(&vars->walk);
            per_second = g_frame_time;
            vars->walk.max_step_up = 0.15f;
            vars->walk.max_step_down = 0.25f;
            vars->walk.radius = 512;
            vars->walk.max_speed = per_second * 3.0f;
            vars->walk.height = 1.0f;
            vars->walk.flags = WALK_BY_YAW;
            qcopy(&vars->wander_home, &moby->pos);
            vars->wander_radius = 2.0f;
            vars->wander_speed = per_second * 2.0f;
            vars->wander_turn = per_second * DEG(170);
            qcopy(&vars->home, &moby->pos);
            vars->timer = scale_ticks(60);
            vars->suck.anims = &circular_saw_suck_anims;
            vars->alert_timer = 0;
            vars->walk_anim_timer = 0;
            if (vars->patrol_path == -1) {
                moby->state = SAW_WANDERS;
            } else {
                moby->state = SAW_PATROLS;
            }
            break;
        }
        /* Goes around near its home and does not leave its area. The first sight of a target gives the animation of
           noticing it. A second later it chases, or attacks when the target is near. */
        case SAW_WANDERS: {
            Vec4 before;
            {
                qcopy(&before, &moby->pos);
                update_object_wander_movement((char *)moby, (char *)&vars->wander_home, 0.35f, 0.25f);
                if (vars->area_path != -1) {
                    if (point_in_path_xy(&moby->pos, eudora_paths[vars->area_path]->points,
                                         eudora_paths[vars->area_path]->count) == 0) {
                        qcopy(&moby->pos, &before);
                    }
                }
                if (moby->seq != SAW_ANIM_STAND && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    MobyBlendAnimation(moby, SAW_ANIM_STAND, 0, scale_ticks(5));
                }
                if (SAW_SEES(vars, alert, dist)) {
                    if (alert || SAW_IN_AREA(vars, &lock)) {
                        int is_new = (vars->flags & SAW_NOTICED) == 0;
                        if (is_new) {
                            vars->flags |= SAW_NOTICED;
                            MobyBlendAnimation(moby, SAW_ANIM_NOTICE, 0, scale_ticks(10));
                            vars->timer = scale_ticks(60);
                        }
                        target_yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
                        if (dist < 2.0f && vars->timer == 0 && check_circular_saw_melee_attack_spacing(moby) != 0) {
                            MobyBlendAnimation(moby, SAW_ANIM_ATTACK, 0, scale_ticks(10));
                            vars->timer = scale_ticks(60);
                            moby->state = SAW_ATTACKS;
                        } else if (SAW_SEES(vars, alert, dist)) {
                            if (vars->timer == 0) {
                                MobyBlendAnimation(moby, SAW_ANIM_WALK, 0, scale_ticks(10));
                                vars->walk_side = 0;
                                moby->state = SAW_CHASES;
                            }
                        }
                    }
                }
            }
            break;
        }
        /* Falls. Wanders at the end of the animation. */
        case SAW_IS_DROPPED:
            if (moby->next_seq != SAW_ANIM_5) {
                MobyBlendAnimation(moby, SAW_ANIM_5, 0, scale_ticks(5));
                vars->walk.fall_speed = -(g_frame_time * 7.668f);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, SAW_ANIM_STAND, 0, scale_ticks(10));
                moby->state = SAW_WANDERS;
            }
            break;
        /* Goes to its place among the others and attacks when it is near. Without a target it goes home and wanders
           there. */
        case SAW_CHASES:
            if (SAW_SEES(vars, alert, dist) && (alert || SAW_IN_AREA(vars, &lock))) {
                yaw = compute_circular_saw_flock_steering(moby, goal.f, alert ? vars->range * 2.0f : vars->range);
                if (dist < 2.0f && vars->timer == 0 && check_circular_saw_melee_attack_spacing(moby) != 0) {
                    MobyBlendAnimation(moby, SAW_ANIM_ATTACK, 0, scale_ticks(10));
                    vars->timer = scale_ticks(60);
                    moby->state = SAW_ATTACKS;
                }
            } else if (alert == 0) {
                qcopy(&goal, &vars->home);
                if (vec_distance_xy(&moby->pos, &vars->home) < 1.0f) {
                    MobyBlendAnimation(moby, SAW_ANIM_STAND, 0, scale_ticks(10));
                    moby->state = SAW_WANDERS;
                }
            }
            MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(60), g_frame_time_sq * DEG(180),
                           g_frame_time * DEG(180));
            break;
        /* Walks along its path in a circle. It chases and attacks as in SAW_WANDERS. In a cuboid of its work it
           starts to work. */
        case SAW_PATROLS: {
            LevelPath *path = eudora_paths[vars->patrol_path];
            int i;
            float *turn_velocity;

            if (SAW_SEES(vars, alert, dist)) {
                if (alert || SAW_IN_AREA(vars, &lock)) {
                    int is_new = (vars->flags & SAW_NOTICED) == 0;
                    if (is_new) {
                        vars->flags |= SAW_NOTICED;
                        MobyBlendAnimation(moby, SAW_ANIM_NOTICE, 0, scale_ticks(10));
                        vars->timer = scale_ticks(60);
                    }
                    target_yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
                    if (dist < 2.0f && vars->timer == 0 && check_circular_saw_melee_attack_spacing(moby) != 0) {
                        MobyBlendAnimation(moby, SAW_ANIM_ATTACK, 0, scale_ticks(10));
                        vars->timer = scale_ticks(60);
                        moby->state = SAW_ATTACKS;
                    } else if (SAW_SEES(vars, alert, dist)) {
                        if (vars->timer == 0) {
                            MobyBlendAnimation(moby, SAW_ANIM_WALK, 0, scale_ticks(10));
                            vars->walk_side = 0;
                            moby->state = SAW_CHASES;
                        }
                    }
                }
            }
            /* The next point, also when this one is behind it. */
            if (vec_distance_xy(&path->points[vars->patrol_point], &moby->pos) < 1.0f ||
                FastDiffRots(moby->rot.z, fast_atan2(path->points[vars->patrol_point].x - moby->pos.x,
                                                     path->points[vars->patrol_point].y - moby->pos.y)) > DEG(135)) {
                vars->patrol_point++;
                if (vars->patrol_point == path->count) {
                    vars->patrol_point = 0;
                }
            }
            i = 0;
            turn_velocity = &vars->turn_velocity;
            for (; i < 4; i++) {
                if (vars->timer == 0 && vars->work_cuboids[i] != -1 &&
                    is_point_in_cuboid(&moby->pos, vars->work_cuboids[i]) != 0) {
                    vars->work_cuboid = vars->work_cuboids[i];
                    moby->state = SAW_WORKS;
                    vars->work_step = SAW_WORK_GOES_THERE;
                    break;
                }
            }
            {
                int n = vars->patrol_point;
                qcopy(&goal, &path->points[n]);
                target_yaw = fast_atan2(path->points[n].x - moby->pos.x, path->points[n].y - moby->pos.y);
                MobySpringTurn(moby, target_yaw, turn_velocity, g_frame_time_sq * DEG(60), g_frame_time_sq * DEG(180),
                               g_frame_time * DEG(180));
            }
            break;
        }
        /* Works at the cuboid in three steps, but goes for a target as in SAW_WANDERS. */
        case SAW_WORKS: {
            LevelPath *path = eudora_paths[vars->patrol_path];

            if (SAW_SEES(vars, alert, dist)) {
                if (alert || SAW_IN_AREA(vars, &lock)) {
                    int is_new = (vars->flags & SAW_NOTICED) == 0;
                    if (is_new) {
                        vars->flags |= SAW_NOTICED;
                        MobyBlendAnimation(moby, SAW_ANIM_NOTICE, 0, scale_ticks(10));
                        vars->timer = scale_ticks(60);
                    }
                    target_yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
                    if (dist < 2.0f && vars->timer == 0 && check_circular_saw_melee_attack_spacing(moby) != 0) {
                        MobyBlendAnimation(moby, SAW_ANIM_ATTACK, 0, scale_ticks(10));
                        vars->timer = scale_ticks(60);
                        moby->state = SAW_ATTACKS;
                        vars->turn_velocity = 0.0f;
                    } else if (SAW_SEES(vars, alert, dist)) {
                        if (vars->timer == 0) {
                            MobyBlendAnimation(moby, SAW_ANIM_WALK, 0, scale_ticks(10));
                            vars->walk_side = 0;
                            moby->state = SAW_CHASES;
                        }
                    }
                }
            }
            switch (vars->work_step) {
                /* Goes to the middle and turns as the cuboid does. */
                case SAW_WORK_GOES_THERE: {
                    LevelCuboid *cuboids = eudora_cuboids;
                    int n = vars->work_cuboid;
                    qcopy(&goal, &cuboids[n].pos);
                    MobySpringTurn(moby, cuboids[n].rot.f[2], &vars->turn_velocity, g_frame_time_sq * DEG(60),
                                   g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
                    if (moby->next_seq != SAW_ANIM_WALK) {
                        MobyBlendAnimation(moby, SAW_ANIM_WALK, 0, scale_ticks(10));
                    }
                    if (vec_distance_xy(&moby->pos, &goal) < 1.0f) {
                        if (FastDiffRots(moby->rot.z, eudora_cuboids[vars->work_cuboid].rot.f[2]) < DEG(10)) {
                            vars->work_step = SAW_WORK_SAWS;
                        }
                    }
                    break;
                }
                /* Saws for one round of the animation. */
                case SAW_WORK_SAWS:
                    qcopy(&goal, &eudora_cuboids[vars->work_cuboid].pos);
                    if (moby->next_seq != SAW_ANIM_ATTACK) {
                        MobyBlendAnimation(moby, SAW_ANIM_ATTACK, 0, scale_ticks(10));
                    } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                        MobyBlendAnimation(moby, SAW_ANIM_STAND, 0, scale_ticks(10));
                        vars->turn_velocity = 0.0f;
                        vars->work_step = SAW_WORK_TURNS_AWAY;
                    }
                    break;
                /* Turns to its next point, then goes on with the patrol. For 4 seconds it does not start to work
                   again. */
                case SAW_WORK_TURNS_AWAY: {
                    qcopy(&goal, &eudora_cuboids[vars->work_cuboid].pos);
                    target_yaw = fast_atan2(path->points[vars->patrol_point].x - moby->pos.x,
                                            path->points[vars->patrol_point].y - moby->pos.y);
                    MobySpringTurn(moby, target_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(60),
                                   g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
                    if (FastDiffRots(moby->rot.z, fast_atan2(path->points[vars->patrol_point].x - moby->pos.x,
                                                             path->points[vars->patrol_point].y - moby->pos.y)) <
                        DEG(10)) {
                        moby->state = SAW_PATROLS;
                        vars->timer = scale_ticks(240);
                    }
                    break;
                }
            }
            break;
        }
        /* Follows the target with the saw until the timer is over, then wanders. */
        case SAW_ATTACKS:
            yaw = compute_circular_saw_flock_steering(moby, goal.f, alert ? vars->range * 2.0f : vars->range);
            if (vars->timer == 0 && (frame > 44.0f || (moby->anim_flags & MOBY_ANIM_LOOPED))) {
                MobyBlendAnimation(moby, SAW_ANIM_STAND, 0, scale_ticks(5));
                vars->timer = scale_ticks(120);
                moby->state = SAW_WANDERS;
                vars->flags |= SAW_ATTACKED;
            }
            MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(60), g_frame_time_sq * DEG(180),
                           g_frame_time * DEG(180));
            break;
        /* Pushed back by a hit. Then it wanders. */
        case SAW_IS_HIT:
            if ((moby->seq == SAW_ANIM_HIT && get_moby_anim_frame(moby) > 30.0f) ||
                (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, SAW_ANIM_STAND, 0, scale_ticks(10));
                moby->state = SAW_WANDERS;
                vars->timer = 0;
            }
            break;
        /* After the animation it breaks. */
        case SAW_DIES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                spawn_circular_saw_destruction_effects(moby);
                DeleteMoby(moby);
                return;
            }
            break;
        /* The Suck Cannon has it. When that is over it starts anew. */
        case SAW_IN_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knockback) != 0) {
                moby->state = SAW_STARTS;
                vars->suck.state = SUCK_FREE;
            }
            break;
    }
    if (vars->push_speed > 0.0f) {
        Vec4 to;
        {
            to.f[0] = FastCos(FastAddRots(moby->rot.z, DEG(180))) * vars->push_speed;
            to.f[1] = FastSin(FastAddRots(moby->rot.z, DEG(180))) * vars->push_speed;
            to.f[2] = 0.0f;
            FastVecAdd(&to, &to, &moby->pos);
            vars->push_speed += -10.0f / (scale_frames(15.0f) * scale_frames(15.0f));
            move_moby_xy_with_collision_constraints(moby, &moby->pos, &to, 0.25f, 0.57f, 0.5f, DEG(30), 1);
        }
    }
    if (moby->state == SAW_IN_CANNON) {
        return;
    }
    /* From here on the move of this frame, by state. In all of them it does not leave its area. */
    if (moby->state == SAW_PATROLS) {
        Vec4 to;
        Vec4 pos;
        {
            if (moby->next_seq != SAW_ANIM_WALK) {
                MobyBlendAnimation(moby, SAW_ANIM_WALK, 0, scale_ticks(10));
            }
            to.f[0] = FastCos(moby->rot.z) * (g_frame_time * 2.0f);
            to.f[1] = FastSin(moby->rot.z) * (g_frame_time * 2.0f);
            to.f[2] = 0.0f;
            FastVecAdd(&to, &to, &moby->pos);
            qcopy(&pos, &moby->pos);
            move_moby_xy_with_collision_constraints(moby, &pos, &to, 0.25f, 0.57f, 0.5f, DEG(30), 0);
            if (SAW_IN_AREA(vars, &pos)) {
                qcopy(&moby->pos, &pos);
            }
        }
    } else if (moby->state == SAW_CHASES) {
        Vec4 to;
        Vec4 pos;
        float goal_yaw = fast_atan2(goal.f[0] - moby->pos.x, goal.f[1] - moby->pos.y);
        int anim = moby->next_seq;
        FourInts anims = eudora_circular_saw_walk_anims;
        int moved;
        {
            if (vec_distance_xy(&moby->pos, &goal) >= g_frame_time * SAW_SPEED * 2.0f) {
                /* It walks forwards, sideways or backwards, whatever goes towards the goal. */
                float rel = FastSubRots(goal_yaw, moby->rot.z);
                float turned = FastAddRots(rel, DEG(22.5));
                float side;
                if (turned < 0.0f) {
                    turned += DEG(360);
                }
                if (FastDiffRots(FastNormalizeAngle(FastNormalizeAngle(IntToFloat(vars->walk_side) * DEG(90))), rel) >
                    DEG(100)) {
                    vars->walk_side = truncate_float_to_s32(turned * 1.999f / DEG(180));
                    anim = anims.v[vars->walk_side];
                }
                side = FastNormalizeAngle(IntToFloat(vars->walk_side) * DEG(90));
                to.f[0] = FastCos(FastAddRots(moby->rot.z, side)) * (g_frame_time * SAW_SPEED);
                to.f[1] = FastSin(FastAddRots(moby->rot.z, side)) * (g_frame_time * SAW_SPEED);
                to.f[2] = 0.0f;
                FastVecAdd(&to, &to, &moby->pos);
            } else {
                qcopy(&to, &moby->pos);
                anim = SAW_ANIM_STAND;
            }
            qcopy(&pos, &moby->pos);
            moved = move_moby_xy_with_collision_constraints(moby, &pos, &to, 0.25f, 0.57f, 0.5f, DEG(30), 0);
            if (SAW_IN_AREA(vars, &pos)) {
                qcopy(&moby->pos, &pos);
                if (moved == 0) {
                    anim = SAW_ANIM_STAND;
                }
            } else {
                anim = SAW_ANIM_STAND;
            }
            if (FastDecTimer(&vars->walk_anim_timer) != 0 && anim != moby->next_seq) {
                MobyBlendAnimation(moby, anim, 0, scale_ticks(10));
                vars->walk_anim_timer = scale_ticks(15);
            }
        }
    } else if (moby->state == SAW_WORKS ||
               (moby->state == SAW_ATTACKS && moby->seq == SAW_ANIM_ATTACK && frame > 15.0f)) {
        if (vec_distance_xy(&moby->pos, &goal) > g_frame_time * 2.0f) {
            Vec4 to;
            Vec4 pos;
            {
                to.f[0] = FastCos(fast_atan2(goal.f[0] - moby->pos.x, goal.f[1] - moby->pos.y)) * (g_frame_time * 2.0f);
                to.f[1] = FastSin(fast_atan2(goal.f[0] - moby->pos.x, goal.f[1] - moby->pos.y)) * (g_frame_time * 2.0f);
                to.f[2] = 0.0f;
                FastVecAdd(&to, &to, &moby->pos);
                qcopy(&pos, &moby->pos);
                move_moby_xy_with_collision_constraints(moby, &pos, &to, 0.25f, 1.25f, 0.5f, DEG(30), 0);
                if (SAW_IN_AREA(vars, &pos)) {
                    qcopy(&moby->pos, &pos);
                }
            }
        }
    } else if (moby->state != SAW_IS_HIT && moby->state != SAW_DIES) {
        Vec4 to;
        {
            qcopy(&to, &moby->pos);
            move_moby_xy_with_collision_constraints(moby, &moby->pos, &to, 0.25f, 0.57f, 0.5f, DEG(30), 0);
        }
    }
    vars->walk.fall_speed += g_frame_time_sq * 9.8f;
    moby->pos.z -= vars->walk.fall_speed - 2.0f;
    {
        float ground = probe_ground_height(&moby->pos, 0, 0.5f);
        moby->pos.z -= 2.0f;
        if (moby->pos.z < ground) {
            moby->pos.z = ground;
            vars->walk.fall_speed = 0.0f;
        }
    }
    if (moby->pos.z < vars->home.f[2] - 5.0f) {
        spawn_circular_saw_destruction_effects(moby);
        DeleteMoby(moby);
        return;
    }
    if (vec_distance_xy(&moby->pos, &eudora_camera_pos) < 20.0f) {
        Vec4 velocity;
        Vec4 pos; /* the velocity in the moby first, then the place */
        int is_flame;
        {
            /* The exhaust: grey smoke, or a short red flame. */
            *(Quad *)&pos = 0;
            pos.f[0] = random_float_between(1.0f, -1.0f) * (g_frame_time * 0.1f);
            pos.f[1] = random_float_between(1.0f, -1.0f) * (g_frame_time * 0.1f);
            pos.f[2] = random_float_between(0.8f, 1.2f) * (g_frame_time * -2.5f);
            *(Quad *)&velocity = *(Quad *)&pos;
            is_flame = random_integer_below(100) & 1;
            moby_point_position(moby, 0, &pos);
            transform_vector_by_basis(&velocity, &velocity, &moby->rot_row0);
            spawn_growing_particle(&pos, &velocity, is_flame ? 0x400F0F7F : 0x407F7F7F, 0x272727,
                                   random_float_between(75000.0f, 100000.0f),
                                   scale_ticks(is_flame ? random_int_between(10, 15) : random_int_between(20, 30)));
        }
    }
    StepColorFade(moby, &vars->color);
}

/* The `fire` hook of the Suck Cannon (SuckHooks). While the shot flies the robot is in SAW_IN_CANNON. */
int launch_circular_saw_enemy_from_suck_cannon(Moby *moby, float *velocity, Moby *target, float aim_height) {
    SuckRecord *suck = get_moby_suck_cannon_record(moby);
    int flies = launch_suck_cannon_projectile(moby, velocity, target, aim_height);
    if (flies != 0) {
        moby->state = SAW_IN_CANNON;
    } else if (moby->state == SAW_IN_CANNON) {
        moby->state = SAW_WANDERS;
    }
    if (suck->state == SUCK_ROLLS) {
        Moby_PlaySound(1, 0, moby);
    }
    return flies;
}

/* The `get_record` hook of the Suck Cannon. */
SuckRecord *get_circular_saw_enemy_suck_cannon_record(Moby *moby) {
    if (moby != 0) {
        if (moby->pvars != 0) {
            return &((CircularSawVars *)moby->pvars)->suck;
        }
        return 0;
    }
    return 0;
}

/* What spawn_smoke_puff_trail_with_endpoint_bursts changes in the particle that spawn_drifting_glow_particle makes: a
   part of a Particle and of its DriftingGlowData (effect_particle_updates.c). */
typedef struct PuffFade {
    u8 pad_0[4];
    s32 state; /* 0x04 */
    u8 pad_8[2];
    u8 max_alpha; /* 0x0A */
    u8 max_timer; /* 0x0B */
} PuffFade;

typedef struct Puff {
    u8 pad_0[3];
    u8 blend; /* 0x03 */
    s32 color; /* 0x04 */
    u8 pad_8[2];
    s16 timer; /* 0x0A */
    u8 pad_C[20];
    PuffFade fade; /* 0x20 */
} Puff;
#define PUFF_FADES_OUT 2 /* GLOW_FADES_OUT_FROM_MAX */

extern f32 eudora_smoke_puff_rise_speed SDATA(eudora_smoke_puff_rise_speed);
extern f32 smoke_trail_puff_position_jitter_scale_gp SDATA(smoke_trail_puff_position_jitter_scale_gp);

/* Lays `count` smoke puffs between two places, from size `from_size` to `to_size` in metres, and a spark at each end.
   It is the trail of a shot in overlays/shared/smoke_puff_projectiles.c.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/entities/0029eb20.c, FUN_L04_002c41e0. */
void spawn_smoke_puff_trail_with_endpoint_bursts(Moby *owner, void *from, void *to, int count, float from_size,
                                                 float to_size) {
    Vec4 step;
    Vec4 pos;
    Vec4 velocity;
    float growth;
    int i;
    int alpha;
    int grey;
    float size_factor;
    Puff *puff;
    PuffFade *fade;
    int spin;

    FastVecSub(&step, to, from);
    FastVecScale(&step, &step, 1.0f / (float)count);
    growth = (to_size - from_size) / (float)count;
    velocity.q = 0;
    velocity.f[3] = 1.0f;
    velocity.f[2] = 0.01f;
    for (i = 0; i < count; i++) {
        FastVecScale(&pos, &step, IntToFloat(i));
        FastVecAdd(&pos, from, &pos);
        velocity.f[0] = randf_sym(0.0f, 0.005f);
        velocity.f[1] = randf_sym(0.0f, 0.005f);
        velocity.f[2] = random_float_between((eudora_smoke_puff_rise_speed) * 0.1f, (eudora_smoke_puff_rise_speed));
        alpha = random_int_between(64, 112);
        grey = random_int_between(64, 127);
        grey = grey | (grey << 16 | grey << 8);
        size_factor = random_float_between(1.0f, 1.02f);
        spin = random_int_between(-2, 2);
        /* BUG: `growth` is not multiplied by i, so all puffs have nearly the same size. */
        puff = spawn_drifting_glow_particle(&pos, (smoke_trail_puff_position_jitter_scale_gp), 1.0f, size_factor, spin,
                                            &velocity, growth + from_size * 210000.0f, alpha << 24 | grey);
        if (puff != 0) {
            fade = &puff->fade;
            if (random_integer_below(2) != 0) {
                puff->blend = 126;
                grey = random_int_between(96, 224);
                grey = grey | (grey << 16 | grey << 8);
                puff->color = alpha << 24 | grey;
            }
            puff->timer = scale_ticks(90);
            fade->state = PUFF_FADES_OUT;
            fade->max_alpha = alpha;
            fade->max_timer = scale_ticks(90);
        }
    }
    velocity.f[0] = FastCos(random_angle_radians()) * 0.05f;
    velocity.f[1] = FastSin(random_angle_radians()) * 0.05f;
    velocity.f[2] = 0.0f;
    velocity.f[2] = random_float_between(0.01f, 0.03f);
    spawn_spark_particle(from, &velocity, 0x4F007FFF, 0x1FFFFFFF, random_int_between(scale_ticks(10), scale_ticks(20)),
                         1, 10000.0f);
    velocity.f[0] = FastCos(random_angle_radians()) * 0.05f;
    velocity.f[1] = FastSin(random_angle_radians()) * 0.05f;
    velocity.f[2] = 0.0f;
    velocity.f[2] = random_float_between(0.01f, 0.03f);
    spawn_spark_particle(to, &velocity, 0x4F007FFF, 0x1FFFFFFF, random_int_between(scale_ticks(10), scale_ticks(20)), 1,
                         20000.0f);
}

/* ---- Blarg trooper ---- */

/* Moby.state of it */
enum BlargTrooperState {
    TROOPER_STARTS = 0,
    TROOPER_STANDS = 1,
    TROOPER_WALKS = 2, /* away from the hero, when they are far */
    TROOPER_RUNS = 3, /* away from the hero; to the hero while it is alert */
    TROOPER_IS_DROPPED = 4, /* it falls, then stands. Nothing on Eudora sets it: as SAW_IS_DROPPED */
    TROOPER_AIMS = 5,
    TROOPER_FIRES = 6,
    TROOPER_STRIKES = 7, /* with the gun */
    TROOPER_IS_HIT = 8,
    TROOPER_STATE_9 = 9, /* nothing sets it */
    TROOPER_IS_KNOCKED_DOWN = 10,
    TROOPER_DIES = 11
};

/* Its animations */
enum BlargTrooperAnim {
    TROOPER_ANIM_STAND = 0,
    TROOPER_ANIM_FIDGET = 1,
    TROOPER_ANIM_2 = 2,
    TROOPER_ANIM_RAISE_GUN = 3,
    TROOPER_ANIM_AIM = 4,
    TROOPER_ANIM_FIRE = 5,
    TROOPER_ANIM_LOWER_GUN = 6,
    TROOPER_ANIM_STRIKE = 7,
    TROOPER_ANIM_HIT = 8,
    TROOPER_ANIM_9 = 9,
    TROOPER_ANIM_WALK = 10,
    TROOPER_ANIM_RUN = 11,
    TROOPER_ANIM_KNOCKED_DOWN = 12,
    TROOPER_ANIM_DIE = 13
};

/* pvars */
typedef struct BlargTrooperVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 morph 1: the Morph-o-Ray may change it. The ray sets 2, and then it goes */
    ColorFade color; /* 0x60 */
    Knockback knockback; /* 0x70 */
    f32 fall_speed; /* 0xD0 */
    f32 home_z; /* 0xD4 */
    f32 last_frame; /* 0xD8 of the animation, a game frame ago */
    f32 range; /* 0xDC how far it sees (data: 16 m) */
    s32 paths[2]; /* 0xE0 it keeps away from the target along one of them; alert, it stays inside its area */
    s16 on_first_path; /* 0xE8 1: paths[0], 0: paths[1]; the other one after each hit */
    u8 pad_EA[2];
    f32 turn_velocity; /* 0xEC */
    s16 hit_timer; /* 0xF0 no new hit counts while it runs; nothing starts it */
    s16 attack_timer; /* 0xF2 */
    f32 push_speed; /* 0xF4 a hit pushes it back, slower and slower */
    Moby *gun; /* 0xF8 */
    u8 starts_aiming; /* 0xFC */
    u8 shots; /* 0xFD left of this salvo */
    u8 alert_timer; /* 0xFE while it runs, it sees twice as far and comes to the hero */
    u8 anim_timer; /* 0xFF until it may change between running and standing */
    s32 unk_100[2]; /* 0x100 1 and 3 (data); nothing reads them */
    s32 run_timer; /* 0x108 it does not run away again until this is 0 */
    u8 pad_10C[4];
    JointTurn head; /* 0x110 joint 5 */
    JointTurn chest; /* 0x190 joint 6 */
} BlargTrooperVars;

#define TROOPER_FIRE_RANGE 14.0f
#define TROOPER_STRIKE_RANGE 2.5f
#define TROOPER_SHOT_SPEED 10.0f /* metres per second */

/* Deletes it with its gun, in a cloud of puffs. */
void destroy_blarg_trooper(Moby *moby) {
    BlargTrooperVars *vars = (BlargTrooperVars *)moby->pvars;
    Moby *gun = vars->gun;
    if (gun != 0) {
        DeleteMoby(gun);
    }
    spawn_puffs_along_edges(moby);
    DeleteMoby(moby);
}

extern Moby *eudora_mobys MACRO_ADDR;
extern char blarg_trooper_missing_path_fields_format[];
extern Moby *eudora_coll_hit_moby;
extern CameraSystem eudora_camera;

/* A Blarg soldier with a gun, on a rooftop. It keeps away from the hero: it goes to the point of its path that is
   farthest from them, stops there and fires salvos of three shots. When the target comes within 2.5 m it swings the
   gun, which hits within 1 m for 1 damage. When it was hit it runs after the hero for 4 seconds. Two damage kill it. */
void BlargTrooperUpdate(Moby *moby) {
    struct {
        TargetLock lock;
        float target_pos[4];
        float far_point[4];
        union {
            float matrix[4][4];
            struct {
                float a[4];
                float b[4];
                float c[4];
                HitInfo blow;
            } v;
        } u;
    } st;
    int result;
    float damage;
    float throw_yaw;
    float push_yaw;
    float rise;
    BlargTrooperVars *vars;
    int alert;
    float *pos;
    Moby *target;
    float dist;
    float frame;
    float way;
    float range;
    int path_0;
    int path_1;
    int farthest;
    int i;
    LevelPath *path;
    HitMessage *hit;
    int response;

    alert = 0;
    vars = (BlargTrooperVars *)moby->pvars;
    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    pos = (float *)&moby->pos;
    set_joint_turn_cheat_scale(&vars->head, 3.0f);
    if (moby->visible != 0) {
        if (fast_vec_dist(pos, &eudora_camera_pos) < 27.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 21;
        }
    }
    if (alert) {
        float x = vars->range;
        range = x + x;
    } else {
        range = vars->range;
    }
    FindNearestTargetMoby(moby, range, &st.lock);
    target = st.lock.moby;
    dist = vec_distance_xy(pos, &st.lock);
    damage = 0.0f;
    frame = get_moby_anim_frame(moby);
    if (moby->state != TROOPER_STARTS && vars->info.morph != 1) {
        Moby *gun = vars->gun;
        if (gun != 0) {
            DeleteMoby(gun);
        }
        DeleteMoby(moby);
        return;
    }
    path_0 = vars->paths[0];
    if (path_0 == -1 || (path_1 = vars->paths[1], path_1 == -1)) {
        STUB_printf(blarg_trooper_missing_path_fields_format,
                    truncate_float_to_s32((float)(((char *)moby - (char *)eudora_mobys) >> 8)));
        destroy_blarg_trooper(moby);
        return;
    }
    /* The point of its path that is farthest from the target. */
    farthest = -1;
    way = 0.0f;
    qcopy(st.target_pos, &st.lock.ground_point);
    path = eudora_paths[vars->on_first_path != 0 ? path_0 : path_1];
    for (i = 0; i < path->count; i++) {
        float d = vec_distance_xy(st.target_pos, &path->points[i]);
        if (d > way) {
            way = d;
            farthest = i;
        }
    }
    if (farthest != -1) {
        qcopy(st.far_point, &path->points[farthest]);
        way = vec_distance_xy(st.far_point, pos);
    } else {
        qcopy(st.far_point, pos);
        way = 0.0f;
    }
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    FastDecTimer(&vars->hit_timer);
    FastDecTimer(&vars->attack_timer);
    if (hit != 0 && moby->state < TROOPER_DIES && vars->hit_timer == 0) {
        Moby *source;
        float health;
        source = (Moby *)hit->source;
        rise = 1.0f;
        if (source != 0) {
            Hero *hero = &g_hero;
            if (source != hero->items[0].moby) {
                push_yaw = fast_atan2(moby->pos.x - source->pos.x, moby->pos.y - source->pos.y);
            } else {
                push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
            }
        } else {
            Hero *hero = &g_hero;
            push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
        }
        health = vars->info.health - damage;
        vars->info.health = health;
        if (health <= 0.0f) {
            response = HIT_KILLS;
        }
        vars->alert_timer = scale_ticks(240);
        switch (response) {
            case HIT_NOTHING:
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->flags &= ~MOBY_IS_TARGET;
                vars->color.color[0] = 250;
                {
                    float gravity = g_frame_time_sq * 37.0f;
                    float speed = g_frame_time * 17.0f;
                    float drag = g_frame_time_sq * 20.0f;
                    float rise_speed = g_frame_time * 13.0f;
                    vars->knockback.gravity = gravity;
                    vars->knockback.speed = speed;
                    vars->knockback.drag = drag;
                    vars->knockback.rise_speed = rise_speed;
                }
                *(Quad *)st.u.v.a = *(Quad *)&hit->push;
                split_hit_push(st.u.v.a, &throw_yaw, &vars->knockback.speed, &vars->knockback.rise_speed);
                InitKnockback(moby, &vars->knockback, throw_yaw, TROOPER_ANIM_DIE, 1, 0);
                vars->knockback.top_anim_time = 12.0f;
                vars->knockback.land_anim_time = 25.0f;
                moby->state = TROOPER_DIES;
                SetDeathBits(moby, 0, -1);
                break;
            case HIT_THROWS:
            case HIT_DROPS: {
                int source_class;
                vars->color.color[0] = 150;
                MobyBlendAnimation(moby, TROOPER_ANIM_HIT, 0, scale_ticks(5));
                moby->state = TROOPER_IS_HIT;
                source_class = ((Moby *)hit->source)->oclass;
                if (source_class == MOBY_CLASS_BLASTER_SHOT || source_class == MOBY_CLASS_PYROCITOR) {
                    vars->push_speed = 2.0f / scale_frames(15.0f) * 0.5f;
                } else {
                    vars->push_speed = 2.0f / scale_frames(15.0f);
                }
                *(Quad *)st.u.v.a = *(Quad *)&hit->push;
                split_hit_push(st.u.v.a, &push_yaw, &vars->push_speed, &rise);
                moby->rot.z = FastAddRots(DEG(180), push_yaw);
                break;
            }
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
                vars->color.color[0] = 250;
                MobyBlendAnimation(moby, TROOPER_ANIM_KNOCKED_DOWN, 0, scale_ticks(5));
                moby->state = TROOPER_IS_KNOCKED_DOWN;
                vars->push_speed = 2.0f / scale_frames(15.0f);
                *(Quad *)st.u.v.a = *(Quad *)&hit->push;
                split_hit_push(st.u.v.a, &push_yaw, &vars->push_speed, &rise);
                moby->rot.z = FastAddRots(DEG(180), push_yaw);
                break;
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
            case HIT_IGNORED:
                break;
        }
        StartColorFade(moby, &vars->color);
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(240);
    }
    vars->info.taunter = 0;
    fast_dec_byte_timer(&vars->alert_timer);
    fast_dec_timer(&vars->run_timer);
    switch (moby->state) {
        /* Once: its values. It begins with the gun up, or stands. */
        case TROOPER_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            vars->info.health = 2.0f;
            vars->info.max_health = 2;
            vars->info.weight = 1;
            vars->info.morph = 1;
            vars->info.wrench_sound = 1;
            vars->hit_timer = 0;
            vars->alert_timer = 0;
            vars->anim_timer = 0;
            vars->fall_speed = 0.0f;
            {
                float z = moby->pos.z;
                vars->info.look_range = 8;
                vars->home_z = z;
                vars->info.look_height = 10;
            }
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            if (vars->starts_aiming != 0) {
                MobyBlendAnimation(moby, TROOPER_ANIM_RAISE_GUN, 0, scale_ticks(10));
                moby->state = TROOPER_AIMS;
            } else {
                MobyBlendAnimation(moby, (rand() ^ 1) & 1, 0, scale_ticks(10));
                moby->state = TROOPER_STANDS;
            }
            break;
        /* Turns to the target. Runs when it is alert, walks or runs away when it can get farther, aims when it has a
           clear view, and strikes when the target is close. */
        case TROOPER_STANDS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, (rand() ^ 1) & 1, 0, scale_ticks(10));
            }
            {
                float yaw = fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y);
                MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f,
                               g_frame_time * DEG(420));
            }
            if (alert) {
                MobyBlendAnimation(moby, TROOPER_ANIM_RUN, 0, scale_ticks(8));
                moby->state = TROOPER_RUNS;
                break;
            }
            if (dist > TROOPER_STRIKE_RANGE && way > 1.0f) {
                if (dist > TROOPER_FIRE_RANGE) {
                    MobyBlendAnimation(moby, TROOPER_ANIM_WALK, 0, scale_ticks(8));
                    moby->state = TROOPER_WALKS;
                    break;
                }
                if (dist < 8.0f && vars->run_timer == 0) {
                    MobyBlendAnimation(moby, TROOPER_ANIM_RUN, 0, scale_ticks(8));
                    moby->state = TROOPER_RUNS;
                    break;
                }
            }
            if (dist < TROOPER_FIRE_RANGE && dist >= TROOPER_STRIKE_RANGE &&
                absolute_float(moby->pos.z - st.lock.pos.f[2]) < 8.0f) {
                if (vars->attack_timer == 0) {
                    /* Aim when nothing stands between the two. */
                    *(Quad *)st.u.v.c = 0;
                    st.u.v.c[2] = 0.5f;
                    FastVecAdd(st.u.v.a, pos, st.u.v.c);
                    FastVecAdd(st.u.v.b, st.target_pos, st.u.v.c);
                    if (coll_line(st.u.v.a, st.u.v.b, 0, moby, 0) != 0 && eudora_coll_hit_moby == target) {
                        moby->state = TROOPER_AIMS;
                        MobyBlendAnimation(moby, TROOPER_ANIM_RAISE_GUN, 0, scale_ticks(7));
                    }
                }
            } else if (dist <= TROOPER_STRIKE_RANGE) {
                int wait = vars->attack_timer;
                if (wait <= 0) {
                    moby->state = TROOPER_STRIKES;
                    MobyBlendAnimation(moby, TROOPER_ANIM_STRIKE, 0, scale_ticks(7));
                } else if (scale_ticks(20) < wait) {
                    vars->attack_timer = scale_ticks(20);
                }
            }
            break;
        /* Walks to the farthest point of its path. Stands when it is there or when the target is within 13. */
        case TROOPER_WALKS:
            if (dist < 13.0f || way < 1.0f) {
                MobyBlendAnimation(moby, TROOPER_ANIM_STAND, 0, scale_ticks(10));
                moby->state = TROOPER_STANDS;
            } else {
                float lean;
                {
                    float yaw = fast_atan2(st.far_point[0] - moby->pos.x, st.far_point[1] - moby->pos.y);
                    MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f,
                                   g_frame_time * DEG(270));
                }
                /* It looks into the turn. */
                lean = vars->turn_velocity * 30.0f;
                if (lean > DEG(45)) {
                    lean = DEG(45);
                } else if (lean < -DEG(45)) {
                    lean = -DEG(45);
                }
                vars->head.yaw = lean * 0.7f;
                vars->chest.yaw = lean * 0.4f;
                st.u.v.a[0] = FastCos(moby->rot.z) * (g_frame_time * 2.5f);
                st.u.v.a[1] = FastSin(moby->rot.z) * (g_frame_time * 2.5f);
                st.u.v.a[2] = 0.0f;
                FastVecAdd(st.u.v.a, st.u.v.a, pos);
                move_moby_xy_with_collision_constraints(moby, pos, st.u.v.a, 0.5f, 1.0f, 0.5f, DEG(30), 0);
            }
            break;
        /* Alert, it runs at the target but not out of its path, and strikes or aims. Else it runs to the farthest
           point, and aims from more than 9 away. */
        case TROOPER_RUNS:
            vars->run_timer = scale_ticks(100);
            if (alert) {
                int anim;
                {
                    float yaw = fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y);
                    MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f,
                                   g_frame_time * DEG(280));
                }
                st.u.v.a[0] = FastCos(moby->rot.z) * (g_frame_time * 6.0f);
                st.u.v.a[1] = FastSin(moby->rot.z) * (g_frame_time * 6.0f);
                st.u.v.a[2] = 0.0f;
                FastVecAdd(st.u.v.a, st.u.v.a, pos);
                qcopy(st.u.v.b, pos);
                if (move_moby_xy_with_collision_constraints(moby, st.u.v.b, st.u.v.a, 0.5f, 1.0f, 0.5f, DEG(30), 0) !=
                    0) {
                    if (point_in_path_xy(st.u.v.b, path->points, path->count) != 0) {
                        qcopy(pos, st.u.v.b);
                        anim = TROOPER_ANIM_RUN;
                    } else {
                        anim = TROOPER_ANIM_STAND;
                    }
                } else {
                    anim = TROOPER_ANIM_STAND;
                }
                if (fast_dec_byte_timer(&vars->anim_timer) != 0 && anim != moby->next_seq) {
                    MobyBlendAnimation(moby, anim, 0, scale_ticks(10));
                    vars->anim_timer = scale_ticks(15);
                }
                if (vars->attack_timer == 0) {
                    if (dist < 1.0f &&
                        FastDiffRots(fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y),
                                     moby->rot.z) < DEG(15)) {
                        moby->state = TROOPER_STRIKES;
                        MobyBlendAnimation(moby, TROOPER_ANIM_STRIKE, 0, scale_ticks(7));
                        vars->anim_timer = 0;
                    } else if (dist < TROOPER_FIRE_RANGE) {
                        moby->state = TROOPER_AIMS;
                        MobyBlendAnimation(moby, TROOPER_ANIM_RAISE_GUN, 0, scale_ticks(7));
                        vars->anim_timer = 0;
                    }
                }
            } else {
                if (dist < 1.0f &&
                    FastDiffRots(fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y),
                                 moby->rot.z) < DEG(15)) {
                    moby->state = TROOPER_STRIKES;
                    MobyBlendAnimation(moby, TROOPER_ANIM_STRIKE, 0, scale_ticks(7));
                } else if (dist > 9.0f) {
                    moby->state = TROOPER_AIMS;
                    MobyBlendAnimation(moby, TROOPER_ANIM_RAISE_GUN, 0, scale_ticks(7));
                } else if (way < 1.0f) {
                    MobyBlendAnimation(moby, TROOPER_ANIM_STAND, 0, scale_ticks(10));
                    moby->state = TROOPER_STANDS;
                } else {
                    {
                        float yaw = fast_atan2(st.far_point[0] - moby->pos.x, st.far_point[1] - moby->pos.y);
                        MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.035f,
                                       g_frame_scale_sq * 0.3f, g_frame_time * DEG(270));
                    }
                    st.u.v.a[0] = FastCos(moby->rot.z) * (g_frame_time * 6.0f);
                    st.u.v.a[1] = FastSin(moby->rot.z) * (g_frame_time * 6.0f);
                    st.u.v.a[2] = 0.0f;
                    FastVecAdd(st.u.v.a, st.u.v.a, pos);
                    move_moby_xy_with_collision_constraints(moby, pos, st.u.v.a, 0.5f, 1.0f, 0.5f, DEG(30), 0);
                }
            }
            break;
        /* Falls. Stands at the end of the animation. */
        case TROOPER_IS_DROPPED:
            if (moby->next_seq != TROOPER_ANIM_2) {
                MobyBlendAnimation(moby, TROOPER_ANIM_2, 0, scale_ticks(7));
                vars->fall_speed = -(g_frame_time * 7.668f);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, TROOPER_ANIM_STAND, 0, scale_ticks(10));
                moby->state = TROOPER_STANDS;
            }
            break;
        /* Turns to the target with the gun up. Walks, runs or strikes as when it stands, or fires. */
        case TROOPER_AIMS: {
            float yaw = fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f,
                           g_frame_time * DEG(320));
        }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->seq != TROOPER_ANIM_AIM) {
                MobyBlendAnimation(moby, TROOPER_ANIM_AIM, 0, scale_ticks(7));
            }
            if (!alert && dist > TROOPER_STRIKE_RANGE && way > 1.0f) {
                if (dist > TROOPER_FIRE_RANGE) {
                    MobyBlendAnimation(moby, TROOPER_ANIM_WALK, 0, scale_ticks(9));
                    moby->state = TROOPER_WALKS;
                    break;
                }
                if (dist < 8.0f && vars->run_timer == 0) {
                    MobyBlendAnimation(moby, TROOPER_ANIM_RUN, 0, scale_ticks(5));
                    moby->state = TROOPER_RUNS;
                    break;
                }
            }
            if (dist < TROOPER_STRIKE_RANGE) {
                moby->state = TROOPER_STRIKES;
                MobyBlendAnimation(moby, TROOPER_ANIM_STRIKE, 0, scale_ticks(7));
                break;
            }
            /* It does not fire from outside of the picture. */
            if (vars->attack_timer == 0 && dist < TROOPER_FIRE_RANGE &&
                absolute_float(moby->pos.z - st.lock.pos.f[2]) < 4.0f) {
                CameraSystem *camera = &eudora_camera;
                if (FastDiffRots(camera->rot.f[2], fast_atan2(moby->pos.x - camera->pos.f[0],
                                                              moby->pos.y - camera->pos.f[1])) < DEG(35) &&
                    FastDiffRots(moby->rot.z, fast_atan2(st.target_pos[0] - moby->pos.x,
                                                         st.target_pos[1] - moby->pos.y)) < DEG(45)) {
                    moby->state = TROOPER_FIRES;
                    MobyBlendAnimation(moby, TROOPER_ANIM_FIRE, 0, scale_ticks(7));
                    vars->attack_timer = scale_ticks(30);
                    vars->shots = 3;
                    break;
                }
            }
            if (dist > TROOPER_FIRE_RANGE) {
                moby->state = alert ? TROOPER_RUNS : TROOPER_STANDS;
                MobyBlendAnimation(moby, TROOPER_ANIM_LOWER_GUN, 0, scale_ticks(10));
                vars->attack_timer = scale_ticks(30);
            }
            break;
        /* Three shots, then it aims again for 3 seconds before the next salvo. Strikes when the target comes close. */
        case TROOPER_FIRES: {
            Moby *gun;
            {
                float yaw =
                    fast_atan2(st.lock.ground_point.f[0] - moby->pos.x, st.lock.ground_point.f[1] - moby->pos.y);
                MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f,
                               g_frame_time * DEG(270));
            }
            if (dist < TROOPER_STRIKE_RANGE) {
                moby->state = TROOPER_STRIKES;
                MobyBlendAnimation(moby, TROOPER_ANIM_STRIKE, 0, scale_ticks(7));
            }
            /* A shot at frame 2 of each round of the animation. */
            if (moby->next_seq == TROOPER_ANIM_FIRE && vars->last_frame < 2.0f && frame >= 2.0f &&
                (gun = vars->gun) != 0) {
                float yaw;
                moby_point_position(gun, 0, st.u.v.a);
                FastVecSub(st.u.v.b, st.target_pos, st.u.v.a);
                yaw = fast_atan2(st.u.v.b[0], st.u.v.b[1]);
                yaw = (FastDiffRots(yaw, moby->rot.z) > DEG(15)) ? moby->rot.z : yaw;
                {
                    float pitch = fast_atan2(vector_length_xy(st.u.v.b), st.u.v.b[2]);
                    BuildSphericalOffset(st.u.v.b, g_frame_time * TROOPER_SHOT_SPEED, yaw, pitch);
                }
                Moby_PlaySound(7, 0, moby);
                spawn_blarg_trooper_projectile(
                    moby, st.u.v.a, st.u.v.b,
                    truncate_float_to_s32(TROOPER_FIRE_RANGE / (g_frame_time * TROOPER_SHOT_SPEED)));
                fast_dec_byte_timer(&vars->shots);
            } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) && vars->attack_timer == 0 && vars->shots == 0) {
                vars->attack_timer = scale_ticks(180);
                moby->state = TROOPER_AIMS;
                MobyBlendAnimation(moby, TROOPER_ANIM_AIM, 0, scale_ticks(10));
            }
            break;
        }
        /* One blow at frame 12, then it aims. */
        case TROOPER_STRIKES: {
            float yaw = fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f,
                           g_frame_time * DEG(320));
        }
            if (moby->seq == moby->next_seq && frame >= 12.0f && frame < 13.0f &&
                absolute_float(moby->pos.z - st.lock.pos.f[2]) < 2.0f && vec_distance_xy(pos, st.target_pos) < 1.0f &&
                FastDiffRots(fast_atan2(st.target_pos[0] - moby->pos.x, st.target_pos[1] - moby->pos.y), moby->rot.z) <
                    DEG(15)) {
                st.u.v.blow.push.f[0] = FastCos(moby->rot.z) * 0.2f;
                st.u.v.blow.push.f[1] = FastSin(moby->rot.z) * 0.2f;
                st.u.v.blow.push.f[2] = 0.0f;
                st.u.v.blow.source = moby;
                st.u.v.blow.flags = HIT_HURTS_HERO;
                st.u.v.blow.damage = 1.0f;
                vec_set_length_xy(&st.u.v.blow, &st.u.v.blow, 1.0f);
                st.u.v.blow.push.f[2] = 1.0f;
                st.u.v.blow.push.f[3] = HIT_PUSH_MARK;
                st.u.v.blow.strength = 1;
                st.u.v.blow.source_class = moby->oclass;
                st.u.v.blow.kind = HIT_KIND_WRENCH;
                qcopy(st.u.v.a, st.target_pos);
                st.u.v.a[2] = st.u.v.a[2] + 0.75f;
                if (target != 0) {
                    record_moby_hit(target, &st.u.v.blow);
                }
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = TROOPER_AIMS;
                vars->attack_timer = scale_ticks(20);
                MobyBlendAnimation(moby, TROOPER_ANIM_AIM, 0, scale_ticks(7));
            }
            break;
        /* Pushed back, slower and slower. Then it stands and goes to the other one of its two paths. */
        case TROOPER_IS_HIT:
        case TROOPER_STATE_9:
        case TROOPER_IS_KNOCKED_DOWN:
            if (vars->push_speed > 0.0f) {
                st.u.v.a[0] = FastCos(FastAddRots(moby->rot.z, DEG(180))) * vars->push_speed;
                st.u.v.a[1] = FastSin(FastAddRots(moby->rot.z, DEG(180))) * vars->push_speed;
                st.u.v.a[2] = 0.0f;
                FastVecAdd(st.u.v.a, st.u.v.a, pos);
                vars->push_speed = vars->push_speed + -2.0f / (scale_frames(15.0f) * scale_frames(15.0f));
                move_moby_xy_with_collision_constraints(moby, pos, st.u.v.a, 0.5f, 1.0f, 0.5f, DEG(30), 1);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                vars->on_first_path ^= 1;
                MobyBlendAnimation(moby, moby->state == TROOPER_STATE_9 ? TROOPER_ANIM_9 : TROOPER_ANIM_STAND, 0,
                                   scale_ticks(9));
                moby->state = TROOPER_STANDS;
                vars->run_timer = scale_ticks(120);
            }
            break;
        /* Thrown by the last hit. When that is over it is gone. */
        case TROOPER_DIES:
            if (step_moby_motion(moby, &vars->knockback) & (KNOCK_ANIM_ENDED | KNOCK_NEVER)) {
                destroy_blarg_trooper(moby);
                return;
            }
            break;
    }
    StepColorFade(moby, &vars->color);
    {
        int state = moby->state;
        if (state == TROOPER_STANDS || state == TROOPER_RUNS || state == TROOPER_IS_DROPPED || state == TROOPER_AIMS ||
            state == TROOPER_FIRES) {
            /* Its chest and its head turn to the target, 55 degrees at most. */
            Moby *seen = target;
            if (seen == 0) {
                seen = g_hero.moby;
            }
            if (vec_distance_xy(pos, &seen->pos) < 24.0f) {
                float turn = FastSubRots(fast_atan2(seen->pos.x - moby->pos.x, seen->pos.y - moby->pos.y), moby->rot.z);
                if (turn > DEG(55)) {
                    turn = DEG(55);
                } else if (turn < -DEG(55)) {
                    turn = -DEG(55);
                }
                vars->head.yaw = turn * 0.5f;
                vars->chest.yaw = turn * 0.5f;
            }
        }
    }
    if (moby->flags & MOBY_MIRRORED) {
        vars->head.yaw = -vars->head.yaw;
        vars->chest.yaw = -vars->chest.yaw;
    }
    update_joint_turn(moby, &vars->head, 5, g_frame_scale_sq * 0.018f, g_frame_scale_sq * 0.3f);
    update_joint_turn(moby, &vars->chest, 6, g_frame_scale_sq * 0.024f, g_frame_scale_sq * 0.3f);
    if (vars->gun != 0) {
        /* The gun is in its hand, joint 1. */
        Moby *gun;
        get_moby_joint_matrix_in_level(moby, 1, st.u.matrix);
        gun = vars->gun;
        qcopy(&gun->pos, st.u.matrix[3]);
        MobyAnimAdvance(gun);
        moby_build_matrix(vars->gun);
        copy_matrix3x4(&vars->gun->rot_row0, st.u.matrix);
        normalize_vector_triplet(&vars->gun->rot_row0);
        {
            Moby *shown = vars->gun;
            if (moby->flags & MOBY_HIDDEN) {
                shown->flags |= (MOBY_HIDDEN | MOBY_NO_ANIM);
            } else {
                shown->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
        }
        refresh_moby_spatial_bounds_from_basis(vars->gun);
        vars->gun->flags |= (MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
    } else {
        moby_point_position(moby, 1, st.u.matrix);
        vars->gun = spawn_gun(moby, st.u.matrix);
    }
    vars->fall_speed = vars->fall_speed + g_frame_time_sq * 9.8f;
    moby->pos.z = moby->pos.z - (vars->fall_speed - 2.0f);
    {
        float ground = probe_ground_height(pos, 0, 0.5f);
        moby->pos.z = moby->pos.z - 2.0f;
        if (moby->pos.z < ground) {
            moby->pos.z = ground;
            vars->fall_speed = 0.0f;
        }
    }
    if (moby->pos.z < vars->home_z - 5.0f) {
        SetDeathBits(moby, 0, -1);
        destroy_blarg_trooper(moby);
        return;
    }
    vars->last_frame = frame;
}

/* ---- Bridge ---- */

/* Moby.state of the bridge */
enum BridgeState { BRIDGE_STARTS = 0, BRIDGE_FOLLOWS_CRANK = 1, BRIDGE_IS_OUT = 2 };

/* pvars */
typedef struct BridgeVars {
    s32 crank; /* 0x00 number of its bolt crank, -1 none */
    s32 voice; /* 0x04 the sound while it moves, -1 none */
} BridgeVars;

/* The part of the pvars of a bolt crank that others read and write (BoltCrankVars in
   overlays/shared/water_pool_and_sand_mouse.c). */
typedef struct CrankLink {
    f32 progress; /* 0x00 0 to 1 */
    u8 pad_04[20];
    f32 angle; /* 0x18 how far it was turned */
    u8 pad_1C[20];
    f32 turns; /* 0x30 how many whole turns it needs */
} CrankLink;
#define CRANK_TURNS 3 /* Moby.state: the hero pushes it */

extern u8 eudora_class_slot[];
extern MobyClass *eudora_moby_class_headers[];

/* A half of a bridge. How far it is out goes with its bolt crank: Moby.anim_time is the progress of the crank. While it
   moves it is of MOBY_CLASS_BRIDGE_1052, the same model with a simpler collision; when it is out it gets its own class
   again and stays.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/entities/0029eb20.c, FUN_L04_002c6858. */
void eudora_bridge_update(Moby *moby) {
    BridgeVars *vars = (BridgeVars *)moby->pvars;
    f32 old_time = moby->anim_time;
    Moby *crank;
    CrankLink *link;
    f32 progress;

    if (vars == 0) {
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case BRIDGE_STARTS:
            MobyBlendAnimation(moby, 1, 0, scale_ticks(300));
            moby->state = BRIDGE_FOLLOWS_CRANK;
            moby->anim_speed = 0;
            vars->voice = -1;
            if (moby->oclass == MOBY_CLASS_EUDORA_BRIDGE) {
                moby->oclass = MOBY_CLASS_BRIDGE_1052;
                moby->class_slot = eudora_class_slot[MOBY_CLASS_BRIDGE_1052];
                moby->pclass = eudora_moby_class_headers[moby->class_slot];
                moby->bounds_frame = 255;
                moby->scale = moby->pclass->scale;
                update_moby_animation_state(moby);
                moby->lod_dist = moby->pclass->lod_dist;
                moby->collision = moby->pclass->collision;
                refresh_moby_spatial_bounds_from_basis(moby);
            }
            break;
        case BRIDGE_FOLLOWS_CRANK:
            if (vars->crank == -1) {
                break;
            }
            crank = &eudora_mobys[vars->crank];
            if (crank->oclass != MOBY_CLASS_BOLT_CRANK) {
                break;
            }
            link = (CrankLink *)crank->pvars;
            progress = link->progress;
            moby->anim_time = progress;
            if (progress != old_time) {
                if (link->progress == 1.0f || link->progress == 0.0f) {
                    if (voice_is_playing(moby, vars->voice)) {
                        s32 voice = vars->voice;
                        if (voice != -1) {
                            VoicePoolRow *row = VOICE_ROW(voice);
                            if (row->owner == moby && row->state != VOICE_FREE) {
                                Sound_StopSlot(voice);
                            }
                        }
                        vars->voice = -1;
                    }
                    Moby_PlaySound(1, 0, moby);
                    if (moby->oclass == MOBY_CLASS_BRIDGE_1052 && link->progress == 1.0f) {
                        moby->oclass = MOBY_CLASS_EUDORA_BRIDGE;
                        moby->class_slot = eudora_class_slot[MOBY_CLASS_EUDORA_BRIDGE];
                        moby->pclass = eudora_moby_class_headers[moby->class_slot];
                        moby->bounds_frame = 255;
                        moby->scale = moby->pclass->scale;
                        update_moby_animation_state(moby);
                        moby->lod_dist = moby->pclass->lod_dist;
                        moby->collision = moby->pclass->collision;
                        refresh_moby_spatial_bounds_from_basis(moby);
                        moby->state = BRIDGE_IS_OUT;
                    }
                } else if (!voice_is_playing(moby, vars->voice)) {
                    vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
                }
            } else {
                if (voice_is_playing(moby, vars->voice)) {
                    s32 voice = vars->voice;
                    if (voice != -1) {
                        VoicePoolRow *row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != VOICE_FREE) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->voice = -1;
                }
            }
            break;
        case BRIDGE_IS_OUT:
            if (voice_is_playing(moby, vars->voice)) {
                s32 voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
            }
            break;
    }
}

/* ---- Platform booster ---- */

/* Moby.state of the booster */
enum BoosterState {
    BOOSTER_STARTS = 0,
    BOOSTER_FOLLOWS_CRANK = 1,
    BOOSTER_RISES = 2 /* by itself, and turns the crank back */
};

/* pvars */
typedef struct BoosterVars {
    s32 crank; /* 0x00 number of its bolt crank, -1 none */
    s32 platform; /* 0x04 number of the moby that it carries, -1 none */
    s32 voice; /* 0x08 the sound while it moves, -1 none */
    s32 stays; /* 0x0C not 0: it does not go by itself when the hero stands on the platform */
} BoosterVars;

/* The arm that lifts a floating platform. While the hero turns the crank it goes down; when they let the
   crank go before the end, or stand on the platform, it goes back in 2 seconds and takes the crank with it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/entities/0029eb20.c, FUN_L04_002c6bb8. */
void platform_booster_update(Moby *moby) {
    BoosterVars *vars = (BoosterVars *)moby->pvars;
    f32 old_time;
    Moby *crank;
    CrankLink *link;
    VoicePoolRow *voice;

    old_time = moby->anim_time;
    if (vars == 0) {
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case BOOSTER_STARTS:
            MobyBlendAnimation(moby, 1, 0, scale_ticks(300));
            moby->state = BOOSTER_FOLLOWS_CRANK;
            moby->anim_speed = 0;
            vars->voice = -1;
            break;
        case BOOSTER_FOLLOWS_CRANK:
            if (vars->crank == -1) {
                break;
            }
            crank = &eudora_mobys[vars->crank];
            if (crank->oclass != MOBY_CLASS_BOLT_CRANK) {
                break;
            }
            link = (CrankLink *)crank->pvars;
            if (crank->state == CRANK_TURNS) {
                moby->anim_time = 1.0f - link->progress;
            } else if (link->progress != 1.0f || (vars->platform != -1 && vars->stays == 0 &&
                                                  ((u32)g_hero.state.control_mode <= HERO_MODE_RUN ||
                                                   g_hero.state.control_mode == HERO_MODE_NO_CONTROL ||
                                                   g_hero.state.control_mode == HERO_MODE_CROUCH) &&
                                                  g_hero.ground_moby == &eudora_mobys[vars->platform])) {
                moby->state = BOOSTER_RISES;
            }
            if (moby->anim_time != old_time) {
                if (link->progress != 1.0f && link->progress != 0.0f) {
                    if (voice_is_playing(moby, vars->voice) == 0) {
                        vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
                    }
                } else {
                    if (voice_is_playing(moby, vars->voice) != 0) {
                        if (vars->voice != -1) {
                            voice = VOICE_ROW(vars->voice);
                            if (voice->owner == moby && voice->state != VOICE_FREE) {
                                Sound_StopSlot(vars->voice);
                            }
                        }
                        vars->voice = -1;
                    }
                    Moby_PlaySound(1, 0, moby);
                }
            } else if (voice_is_playing(moby, vars->voice) != 0) {
                if (vars->voice != -1) {
                    voice = VOICE_ROW(vars->voice);
                    if (voice->owner == moby && voice->state != VOICE_FREE) {
                        Sound_StopSlot(vars->voice);
                    }
                }
                vars->voice = -1;
            }
            break;
        case BOOSTER_RISES: {
            Moby *turned;
            CrankLink *turned_link;

            moby->anim_time = old_time + g_frame_time * 0.5f;
            if (1.0f < moby->anim_time) {
                moby->anim_time = 1.0f;
            }
            if (vars->crank == -1) {
                break;
            }
            turned = &eudora_mobys[vars->crank];
            if (turned->oclass != MOBY_CLASS_BOLT_CRANK) {
                break;
            }
            turned_link = (CrankLink *)turned->pvars;
            if (turned->state == CRANK_TURNS) {
                moby->anim_time = 1.0f - turned_link->progress;
                moby->state = BOOSTER_FOLLOWS_CRANK;
            } else {
                turned_link->progress = 1.0f - moby->anim_time;
                turned_link->angle = turned_link->progress * (turned_link->turns * DEG(360));
            }
            if (moby->anim_time != old_time) {
                if (turned_link->progress == 1.0f || turned_link->progress == 0.0f) {
                    if (voice_is_playing(moby, vars->voice) != 0) {
                        if (vars->voice != -1) {
                            voice = VOICE_ROW(vars->voice);
                            if (voice->owner == moby && voice->state != VOICE_FREE) {
                                Sound_StopSlot(vars->voice);
                            }
                        }
                        vars->voice = -1;
                    }
                    Moby_PlaySound(1, 0, moby);
                } else if (voice_is_playing(moby, vars->voice) == 0) {
                    vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
                }
            } else if (voice_is_playing(moby, vars->voice) != 0) {
                if (vars->voice != -1) {
                    voice = VOICE_ROW(vars->voice);
                    if (voice->owner == moby && voice->state != VOICE_FREE) {
                        Sound_StopSlot(vars->voice);
                    }
                }
                vars->voice = -1;
            }
            break;
        }
    }
    if (vars->platform != -1) {
        moby_point_position(moby, 0, &eudora_mobys[vars->platform].pos);
    }
}
