/* The space commando of the Blargs (class BLARG_SPACE_COMMANDO_1068), an enemy of the space station (level 6) and of
   Orxon (level 10), with the wave of light that it fires; bits that break off things (classes 1085 to 1089); and from
   the station: a clock on the screen, the lock that Gadgebots open (GADGEBOT_ABSORPTION_TARGET, 1302), a thing that
   breaks (1655), and a flash (1898). Starts at 0x002FF000. */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "overlays/shared/draw_lists.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "callees.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "game/render/partupd.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/frame_counts.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "enums/moby_class.h"
#include "structs/color_fade.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/world_quad.h"
#include "enums/ground_type.h"


/* ---- Space commando ---- */

extern struct Hero g_hero;
extern char g_screen_extent[];

#define WAVE_POINTS 16

/* Moby.pvars of the space commando */
typedef struct SpaceCommandoVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Knockback knockback; /* 0x60 */
    MobyWalk walk; /* 0xC0 */
    ColorFade color_fade; /* 0x110 */
    TargetLock target; /* 0x120 */
    Vec4 home; /* 0x170: where it was placed */
    s32 sight_path; /* 0x180: the edge of the place where it sees targets, in the paths of the level */
    u8 pad_184[4];
    s32 alarm_timer; /* 0x188: after a Taunter called it; while it runs, it sees further and follows the target */
    f32 turn_velocity; /* 0x18C */
    u8 pad_190[8];
    f32 range; /* 0x198 */
    s32 timer; /* 0x19C: until the next shot */
    u8 pad_1A0[4];
    s32 fence_path; /* 0x1A4: it does not walk through this one */
    s32 post_path; /* 0x1A8: its last point is where it goes when the hero comes into wake_volume; -1 none */
    s32 wake_volume; /* 0x1AC: a cuboid of the level; -1: none, or it is at its post */
    u8 pad_1B0[80];
    Vec4 old_hand; /* 0x200: where its hand was a frame ago */
    Vec4 wave_start; /* 0x210: w: frames that the wave still lives */
    Vec4 wave_up; /* 0x220: the normal of the ground at the start */
    Vec4 wave[WAVE_POINTS]; /* 0x230: w: 1 while it is whole; it goes to 0 when it hit a wall or its time is over */
    u8 pad_330[240];
    Manip head; /* 0x420: 2.5 times as big with the cheat for big heads */
} SpaceCommandoVars;

/* Moby.state of the space commando */
enum SpaceCommandoState {
    SPACE_COMMANDO_STARTS = 0,
    SPACE_COMMANDO_WAITS = 1,
    SPACE_COMMANDO_RAISES_GUN = 2,
    SPACE_COMMANDO_FIRES = 3,
    SPACE_COMMANDO_AIMS = 4, /* until the next shot */
    SPACE_COMMANDO_STRIKES = 5,
    SPACE_COMMANDO_STEPS_BACK = 6, /* after it struck; goes on with the state in Moby.command */
    SPACE_COMMANDO_FOLLOWS = 11,
    SPACE_COMMANDO_STRIKES_ON_WAY = 12, /* and follows on */
    SPACE_COMMANDO_GOES_HOME = 13,
    SPACE_COMMANDO_GOES_TO_POST = 14,
    SPACE_COMMANDO_THROWN = 15, /* by a hit */
    SPACE_COMMANDO_DIES = 16
};

/* Animations of the space commando */
enum SpaceCommandoAnim {
    SPACE_COMMANDO_ANIM_WAIT = 0,
    SPACE_COMMANDO_ANIM_WALK = 1,
    SPACE_COMMANDO_ANIM_STEP_BACK = 2,
    SPACE_COMMANDO_ANIM_RAISE_GUN = 3,
    SPACE_COMMANDO_ANIM_AIM = 4,
    SPACE_COMMANDO_ANIM_FIRE = 5,
    SPACE_COMMANDO_ANIM_STRIKE = 6,
    SPACE_COMMANDO_ANIM_THROWN = 7,
    SPACE_COMMANDO_ANIM_DIE = 9
};

/* Moby.pvars of the clock */
struct BlargTimerVars {
    u8 pad_00[180];
    s32 frames; /* 0xB4: left */
};

/* Moby.pvars of the flash */
struct ProjectedSpriteVars {
    f32 progress; /* 0x00: to 1 it grows, to 2 it fades */
    f32 rate; /* 0x04: per frame */
    s32 start_color; /* 0x08 */
    s32 end_color; /* 0x0C */
};

extern f32 g_frame_time MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;
extern f32 space_commando_scale_v SDATA(D_L06_00162038);
extern s32 space_commando_aim_ticks_v SDATA(D_L06_00162050);
extern f32 space_commando_melee_range_v SDATA(D_L06_00162054);
extern f32 space_commando_walk_speed_v SDATA(D_L06_00162058);
extern f32 space_commando_vehicle_melee_anim_speed_v SDATA(D_L06_0016205C);
extern Vec4f blarg_camera_pos;
extern s32 *blarg_paths[];
extern f32 blarg_zero_vec[] MACRO_ADDR;

extern s32 truncate_float_to_s32(f32);
extern void DeleteMoby_r(struct Moby *) __asm__("func_0020D678");

extern void moby_point_position_r(struct Moby *, s32, void *) __asm__("func_L00_00250800");
extern void MobySpringTurn_v(struct Moby *, f32, f32 *, f32, f32, f32) __asm__("func_L00_002592B0");

extern void make_hit_descriptor_v(HitInfo *, struct Moby *, s32, void *, f32) __asm__("func_L00_0025A8C0");

extern void SteerAngleWithVelocity_v(f32 *, f32, f32 *, f32, f32, f32) __asm__("func_L00_0025CE58");

extern void push_point_out_of_path_v(s32, void *, void *, f32) __asm__("func_L00_00262DF0");
extern void apply_big_head_cheat_v(struct Moby *, s32, void *, f32) __asm__("func_L00_00264B40");
extern void SpawnBreakFragment_r(struct Moby *, s32, void *, void *, s32, s32, f32, f32 *, f32 *,
                                 f32 *) __asm__("func_L00_00265050");

extern void update_space_commando_hits_and_target();
extern void start_space_commando_wave_r(struct Moby *) __asm__("func_L06_00300530");

/* The strike of its hand hurts between these frames of the animation. */
#define STRIKE_START 9.0f
#define STRIKE_END 15.0f

/* Space commando: one frame. A target in its place that is not near gets waves of light on the ground; one that is near
   gets a blow. When a Taunter calls it, it walks after the target, and home again after that. Some wait until the hero
   comes into a box of the level, and then walk to their post first.
   BUG: where it walks, MobySteerToward gets the way ahead and not the place. It takes only the distance from
   that, so the commando does not brake.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002fdbd0.c, FUN_L06_002fdbd0. */
void blarg_space_commando_update(struct Moby *moby) {
    SpaceCommandoVars *vars = (SpaceCommandoVars *)moby->pvars;
    struct Moby *target;
    LevelPath *route;
    Vec4 place;
    Vec4 other;
    Vec4 push;
    HitInfo info;
    s32 at_fence;
    s32 hit;
    f32 dist;
    f32 angle;
    f32 frame;
    f32 strike_frame;

    update_space_commando_hits_and_target(moby);
    target = vars->target.moby;
    apply_big_head_cheat_v(moby, 1, &vars->head, 2.5f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, &blarg_camera_pos) < 27.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    moby->anim_speed = 1.0f;
    switch (moby->state) {
        case SPACE_COMMANDO_STARTS:
            vars->info.weight = 1;
            vars->info.health = 2.0f;
            vars->info.aim_height = 2.0f;
            vars->info.wrench_sound = 1;
            vars->info.max_health = 2;
            vars->info.look_range = truncate_float_to_s32(12.0f);
            vars->info.look_height = truncate_float_to_s32(13.6f);
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_down = 2.0f;
            vars->walk.max_step_up = 0.5f;
            vars->walk.radius = truncate_float_to_s32(space_commando_scale_v * 307.2f);
            vars->walk.height = space_commando_scale_v * 0.3f;
            vars->walk.max_speed = space_commando_walk_speed_v * g_frame_time;
            vars->walk.flags |= WALK_OVER_EDGES;
            qcopy(&vars->home, &moby->pos);
            moby->state = SPACE_COMMANDO_WAITS;
            break;
        case SPACE_COMMANDO_WAITS:
            if (vars->wake_volume != -1 && vars->post_path != -1) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->wake_volume) != 0) {
                    moby->state = SPACE_COMMANDO_GOES_TO_POST;
                    break;
                }
                if (vec_distance_xy(&moby->pos, &target->pos) > 7.0f) {
                    break;
                }
            }
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                     g_frame_time * DEG(180));
            if (vars->target.result != LOCK_NONE) {
                if (space_commando_melee_range_v < vec_distance_xy(&moby->pos, &target->pos)) {
                    if (FastDiffRots(moby->rot.z,
                                     fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)) < DEG(10)) {
                        moby->state = SPACE_COMMANDO_RAISES_GUN;
                        if (moby->next_seq != SPACE_COMMANDO_ANIM_RAISE_GUN) {
                            MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_RAISE_GUN, 0, scale_ticks(10));
                        }
                    }
                } else {
                    moby->state = SPACE_COMMANDO_STRIKES;
                    if (moby->next_seq != SPACE_COMMANDO_ANIM_STRIKE) {
                        MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_STRIKE, 0, scale_ticks(10));
                    }
                }
            } else if (vars->alarm_timer != 0) {
                moby->state = SPACE_COMMANDO_FOLLOWS;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_WALK) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WALK, 0, scale_ticks(20));
                }
            }
            break;
        case SPACE_COMMANDO_GOES_TO_POST:
            if (moby->next_seq != SPACE_COMMANDO_ANIM_WALK) {
                MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WALK, 0, scale_ticks(12));
            }
            route = blarg_paths[vars->post_path];
            qcopy(&place, &route->points[route->count - 1]);
            dist = vec_distance_xy(&moby->pos, &place);
            if (dist < 0.25f) {
                angle = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
                MobySpringTurn_v(moby, angle, &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(320));
                if (FastDiffRots(angle, moby->rot.z) < DEG(15)) {
                    vars->turn_velocity = 0.0f;
                    vars->wake_volume = -1;
                    if (moby->next_seq != SPACE_COMMANDO_ANIM_WAIT) {
                        MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WAIT, 0, scale_ticks(18));
                    }
                    moby->state = SPACE_COMMANDO_WAITS;
                }
            } else {
                MobySpringTurn_v(moby, fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y),
                                 &vars->turn_velocity, 0.025f, 0.3f, g_frame_time * DEG(320));
                if (dist > 2.0f) {
                    dist = 2.0f;
                }
                other.f[0] = FastCos(moby->rot.z) * dist;
                other.f[1] = FastSin(moby->rot.z) * dist;
                other.f[2] = 0.0f;
                MobySteerToward(moby, &vars->walk, &other, &push, 1.0f);
            }
            break;
        case SPACE_COMMANDO_RAISES_GUN:
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                     g_frame_time * DEG(180));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                start_space_commando_wave_r(moby);
                moby->state = SPACE_COMMANDO_FIRES;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_FIRE) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_FIRE, 0, scale_ticks(10));
                }
            }
            break;
        case SPACE_COMMANDO_FIRES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->target.result != LOCK_NONE) {
                    moby->state = SPACE_COMMANDO_AIMS;
                    if (moby->next_seq != SPACE_COMMANDO_ANIM_AIM) {
                        MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_AIM, 0, scale_ticks(20));
                    }
                    vars->timer = scale_ticks(space_commando_aim_ticks_v);
                } else {
                    moby->state = SPACE_COMMANDO_WAITS;
                    if (moby->next_seq != SPACE_COMMANDO_ANIM_WAIT) {
                        MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WAIT, 0, scale_ticks(20));
                    }
                }
            }
            break;
        case SPACE_COMMANDO_AIMS:
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                     g_frame_time * DEG(180));
            if (fast_dec_timer(&vars->timer) != 0) {
                start_space_commando_wave_r(moby);
                moby->state = SPACE_COMMANDO_FIRES;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_FIRE) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_FIRE, 0, scale_ticks(5));
                }
            } else if (vec_distance_xy(&moby->pos, &target->pos) < space_commando_melee_range_v) {
                moby->state = SPACE_COMMANDO_STRIKES;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_STRIKE) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_STRIKE, 0, scale_ticks(10));
                }
            } else if (vars->alarm_timer != 0) {
                moby->state = SPACE_COMMANDO_FOLLOWS;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_WALK) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WALK, 0, scale_ticks(20));
                }
            }
            break;
        case SPACE_COMMANDO_STRIKES:
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                     g_frame_time * DEG(180));
            moby_point_position_r(moby, 0, &place);
            qcopy(&other, &moby->pos);
            other.f[2] += 0.3f;
            strike_frame = get_moby_anim_frame(moby);
            if (g_hero.vehicle_mode == HERO_AS_CLANK && strike_frame < STRIKE_START) {
                moby->anim_speed = space_commando_vehicle_melee_anim_speed_v;
            }
            if (strike_frame >= STRIKE_START && strike_frame <= STRIKE_END) {
                push.f[0] = FastCos(moby->rot.z);
                push.f[1] = FastSin(moby->rot.z);
                push.f[2] = 1.0f;
                push.f[3] = HIT_PUSH_MARK;
                make_hit_descriptor_v(&info, moby, HIT_HURTS_HERO, &push, 1.0f);
                info.kind = HIT_KIND_WRENCH;
                info.strength = 1;
                info.source_class = moby->oclass;
                sweep_line_hits(&place, &other, &vars->old_hand, &other, moby, &info, 5);
            }
            qcopy(&vars->old_hand, &place);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = SPACE_COMMANDO_STEPS_BACK;
                moby->command = SPACE_COMMANDO_WAITS;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_STEP_BACK) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_STEP_BACK, 0, scale_ticks(10));
                }
            }
            break;
        case SPACE_COMMANDO_STEPS_BACK:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_WAIT) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WAIT, 0, scale_ticks(20));
                }
            }
            break;
        case SPACE_COMMANDO_FOLLOWS:
            at_fence = 0;
            MobySpringTurn_v(moby, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                             &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            place.f[0] = 2.0f * FastCos(moby->rot.z);
            place.f[1] = 2.0f * FastSin(moby->rot.z);
            place.f[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, &place, &other, 1.0f);
            push_point_out_of_path_v(vars->fence_path, &moby->pos, &moby->pos, 0.75f);
            /* The target is behind the fence and it stands at it: it strikes there. */
            if (find_path_crossing(vars->fence_path, &moby->pos, &target->pos, &push) != 0 &&
                fast_vec_dist(&moby->pos, &push) < 0.8f) {
                at_fence = 1;
            }
            if (vars->alarm_timer == 0) {
                moby->state = SPACE_COMMANDO_GOES_HOME;
            } else if (at_fence != 0) {
                moby->state = SPACE_COMMANDO_STRIKES_ON_WAY;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_STRIKE) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_STRIKE, 0, scale_ticks(10));
                }
            } else if (vec_distance_xy(&moby->pos, &target->pos) < space_commando_melee_range_v) {
                moby->state = SPACE_COMMANDO_STRIKES_ON_WAY;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_STRIKE) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_STRIKE, 0, scale_ticks(10));
                }
            }
            break;
        case SPACE_COMMANDO_STRIKES_ON_WAY:
            moby_point_position_r(moby, 0, &place);
            qcopy(&other, &moby->pos);
            other.f[2] += 1.5f;
            frame = get_moby_anim_frame(moby);
            if (frame >= STRIKE_START && frame <= STRIKE_END) {
                push.f[0] = FastCos(moby->rot.z);
                push.f[1] = FastSin(moby->rot.z);
                push.f[2] = 1.0f;
                push.f[3] = HIT_PUSH_MARK;
                make_hit_descriptor_v(&info, moby, HIT_HURTS_HERO, &push, 1.0f);
                info.kind = HIT_KIND_WRENCH;
                info.strength = 1;
                info.source_class = moby->oclass;
                sweep_line_hits(&place, &other, &vars->old_hand, &other, moby, &info, 5);
            }
            qcopy(&vars->old_hand, &place);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = SPACE_COMMANDO_FOLLOWS;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_WALK) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WALK, 0, scale_ticks(20));
                }
            }
            break;
        case SPACE_COMMANDO_GOES_HOME:
            MobySpringTurn_v(moby, fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y),
                             &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            place.f[0] = 2.0f * FastCos(moby->rot.z);
            place.f[1] = 2.0f * FastSin(moby->rot.z);
            place.f[2] = 0.0f;
            if (FastDiffRots(moby->rot.z, fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y)) <
                DEG(45)) {
                MobySteerToward(moby, &vars->walk, &place, &other, 1.0f);
                push_point_out_of_path_v(vars->fence_path, &moby->pos, &moby->pos, 0.75f);
            }
            if (fast_vec_dist(&vars->home, &moby->pos) < 1.0f) {
                moby->state = SPACE_COMMANDO_WAITS;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_WAIT) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WAIT, 0, scale_ticks(20));
                }
            }
            break;
        case SPACE_COMMANDO_THROWN:
            hit = step_moby_motion(moby, &vars->knockback);
            if (hit & KNOCK_ANIM_ENDED) {
                moby->state = SPACE_COMMANDO_WAITS;
                if (moby->next_seq != SPACE_COMMANDO_ANIM_WAIT) {
                    MobyBlendAnimation(moby, SPACE_COMMANDO_ANIM_WAIT, 0, scale_ticks(10));
                }
            } else if (hit & (KNOCK_NEVER | KNOCK_LOST)) {
                DeleteMoby_r(moby);
            }
            break;
        case SPACE_COMMANDO_DIES:
            if (step_moby_motion(moby, &vars->knockback) & (KNOCK_NEVER | KNOCK_ANIM_ENDED | KNOCK_LOST)) {
                s32 none;

                qcopy(&place, &moby->pos);
                place.f[2] += 1.0f;
                none = -1;
                spawn_explosion(moby, &vars->info.velocity, &place, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, none, 0);
                /* its three pieces */
                SpawnBreakFragment_r(moby, MOBY_CLASS_SPACE_COMMANDO_PIECE_1702, &moby->pos, &moby->rot, 0, 0, 0.0f,
                                     blarg_zero_vec, blarg_zero_vec, blarg_zero_vec);
                SpawnBreakFragment_r(moby, MOBY_CLASS_SPACE_COMMANDO_PIECE_1703, &moby->pos, &moby->rot, 0, 0, 0.0f,
                                     blarg_zero_vec, blarg_zero_vec, blarg_zero_vec);
                SpawnBreakFragment_r(moby, MOBY_CLASS_SPACE_COMMANDO_PIECE_1704, &moby->pos, &moby->rot, 0, 0, 0.0f,
                                     blarg_zero_vec, blarg_zero_vec, blarg_zero_vec);
                DeleteMoby_r(moby);
            }
            break;
    }
}
extern void update_space_commando_wave(void *);


extern char *spawn_spinning_moby_fragment(int unused, char *pa, char *pb);

extern int *blarg_paths[];
extern float g_frame_time MACRO_ADDR;
extern int g_current_level_index SDATA(g_current_level_index);
extern float space_commando_hit_knockback_speed SDATA(space_commando_hit_knockback_speed);
extern float space_commando_hit_knockback_lift SDATA(space_commando_hit_knockback_lift);
extern float space_commando_death_knockback_speed SDATA(space_commando_death_knockback_speed);
extern float space_commando_death_knockback_lift SDATA(space_commando_death_knockback_lift);
extern float space_commando_sight_range SDATA(space_commando_sight_range);
extern unsigned char gSkillPoints[];

extern int truncate_float_to_s32(float);
extern float space_commando_scale SDATA(space_commando_scale);

#define SPACE_COMMANDO_CHIPS 10
#define ORXON_SKILL_POINT 17 /* index in gSkillPoints */
#define ORXON_FORCE_FIELD_CLASS 794 /* it has no name in moby_class.h; platforms_doors_and_bombthrower.c has it */

/* The part of the space commando's frame that is the same in all states: its wave, the hits on it, and its target. A
   hit throws it; the last one also lets ten chips fly. On Orxon a hit by a force field gives a skill
   point. After a Taunter called it, it sees 6 further for 180 to 240 ticks. KEPT: `bits`, through which some floats get
   their value, and the damage that is set as a number. */
void update_space_commando_hits_and_target(Moby *m) {
    extern unsigned char gSkillPoints[];
    SpaceCommandoVars *d;
    HitMessage *hit;
    char *p;
    LevelPath *place_path;
    int response;
    int k;
    int bits;
    float place[4];
    float velocity[4];
    int hit_result;
    float damage;
    float health;
    float lo, hi, spd, off, pull;

    d = (SpaceCommandoVars *)m->pvars;
    m->scale = m->pclass->scale * space_commando_scale;
    update_space_commando_wave(m);
    if (d->info.taunter != 0) {
        d->alarm_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        d->info.taunter = 0;
    }
    fast_dec_timer(&d->alarm_timer);
    *(int *)&damage = 0;
    hit = (HitMessage *)MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &d->info.health, 0, &hit_result, &damage, 0, 4);
    if (hit_result != HIT_RESULT_NONE && m->state != SPACE_COMMANDO_DIES) {
        if (g_current_level_index == LEVEL_ORXON && hit != 0 && hit->source != 0 &&
            ((Moby *)hit->source)->oclass == ORXON_FORCE_FIELD_CLASS && gSkillPoints[ORXON_SKILL_POINT] == 0) {
            gSkillPoints[ORXON_SKILL_POINT] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        health = d->info.health - damage;
        d->info.health = health;
        if (health <= 0.0f)
            response = HIT_KILLS;
        d->knockback.radius = 500;
        d->knockback.height = 0.5f;
        switch (response) {
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET: {
                Knockback *knockback;
                int n;
                float rise_speed, speed;
                m->state = SPACE_COMMANDO_THROWN;
                knockback = &d->knockback;
                n = scale_ticks(60);
                speed = space_commando_hit_knockback_speed * g_frame_time;
                rise_speed = space_commando_hit_knockback_lift * g_frame_time;
                d->info.hurt_timer = n;
                d->knockback.rise_speed = rise_speed;
                d->knockback.speed = speed;
                d->knockback.top_anim_time = 8.0f;
                d->knockback.land_anim_time = 15.0f;
                InitKnockback(m, knockback, fast_atan2(hit->push.f[0], hit->push.f[1]), SPACE_COMMANDO_ANIM_THROWN, 1,
                              0);
                d->color_fade.color[0] = 250;
                break;
            }
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS: {
                Knockback *knockback;
                float speed, rise_speed;
                m->state = SPACE_COMMANDO_DIES;
                knockback = &d->knockback;
                speed = space_commando_death_knockback_speed * g_frame_time;
                rise_speed = space_commando_death_knockback_lift * g_frame_time;
                m->flags &= ~MOBY_IS_TARGET;
                d->knockback.speed = speed;
                d->knockback.rise_speed = rise_speed;
                d->knockback.top_anim_time = 9.0f;
                d->knockback.land_anim_time = 18.0f;
                bits = 0;
                lo = *(float *)&bits;
                bits = 0x3E4CCCCD;
                hi = *(float *)&bits;
                speed = fast_atan2(hit->push.f[0], hit->push.f[1]);
                bits = 0x40400000;
                off = *(float *)&bits;
                InitKnockback(m, knockback, speed, SPACE_COMMANDO_ANIM_DIE, 1, 0);
                bits = 0x40E00000;
                pull = *(float *)&bits;
                for (k = 0; k < SPACE_COMMANDO_CHIPS; k++) {
                    float ang;
                    qcopy(place, &m->pos);
                    place[2] = place[2] + 2.5f;
                    place[0] = place[0] + randf_sym(lo, hi);
                    place[1] = place[1] + randf_sym(lo, hi);
                    place[2] = place[2] + randf_sym(lo, hi);
                    ang = random_angle_radians();
                    spd = random_float_between(off, 5.7f) * g_frame_time;
                    velocity[0] = FastCos(ang) * spd;
                    velocity[1] = FastSin(ang) * spd;
                    velocity[2] = lo;
                    velocity[0] =
                        velocity[0] + FastCos(fast_atan2(hit->push.f[0], hit->push.f[1])) * (g_frame_time * pull);
                    velocity[1] =
                        velocity[1] + FastSin(fast_atan2(hit->push.f[0], hit->push.f[1])) * (g_frame_time * pull);
                    velocity[2] = random_float_between(off, 8.5f) * g_frame_time;
                    p = spawn_spinning_moby_fragment((int)m, (char *)place, (char *)velocity);
                    if (p != 0) {
                        ((Moby *)p)->scale = ((Moby *)p)->scale * 0.4f;
                    }
                }
                d->color_fade.color[0] = 250;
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
    if (d->alarm_timer != 0) {
        d->range = space_commando_sight_range + 6.0f;
    } else {
        d->range = space_commando_sight_range;
    }
    {
        TargetLock *lock = &d->target;
        place_path = (LevelPath *)blarg_paths[d->sight_path];
        if (FindNearestEligibleMoby(d->range, m, lock, 0, 0, place_path->points, place_path->count) != LOCK_NONE) {
            if (d->range < vec_distance_xy(&d->home, &d->target)) {
                d->target.result = LOCK_NONE;
            } else if (3.0f < absolute_float(m->pos.z - d->target.pos.f[2])) {
                d->target.result = LOCK_NONE;
            }
        }
    }
    if (d->target.moby == 0) {
        *(int *)&d->target.moby = *(int *)&g_hero.moby;
    }
}

extern char blarg_coll_hit_normal[];
extern float space_commando_beam_fan_degrees SDATA(space_commando_beam_fan_degrees);
extern int space_commando_beam_ticks SDATA(space_commando_beam_ticks);
/* KEPT: some functions reach the wave with byte offsets. */
#define WAVE_START_OFFSET 0x210
#define WAVE_OFFSET 0x230

/* Starts the wave of a space commando: 16 points in an arc of space_commando_beam_fan_degrees, 0.2 before its gun and
   0.15 above the ground. The first and the last one are faded from the start. */
void start_space_commando_wave(Moby *m) {
    SpaceCommandoVars *d = (SpaceCommandoVars *)m->pvars;
    float offset[4];
    int i;
    probe_ground_height(&m->pos, 0, 0.5f);
    vec_scale_to_length(&d->wave_up, blarg_coll_hit_normal, 1.0f);
    moby_point_position(m, 0, &d->wave_start);
    d->wave_start.f[2] = m->pos.z;
    for (i = 0; i < WAVE_POINTS; i++) {
        float angle = IntToFloat(i) * (1.0f / WAVE_POINTS) - 0.5f;
        angle = angle * (space_commando_beam_fan_degrees * DEG_TO_RAD);
        offset[0] = FastCos(FastAddRots(angle, m->rot.z)) * 0.2f;
        offset[1] = FastSin(FastAddRots(angle, m->rot.z)) * 0.2f;
        offset[2] = 0.15f;
        FastVecAdd((float *)((char *)d + (WAVE_OFFSET + i * 16)), &d->wave_start, offset);
        if (i == 0 || i == WAVE_POINTS - 1) {
            float *w = (float *)((char *)d + (WAVE_OFFSET + 12 + i * 16));
            *w = *w = 0.0f;
        } else {
            *(float *)((char *)d + (WAVE_OFFSET + 12 + i * 16)) = 1.0f;
        }
    }
    d->wave_start.f[3] = (float)scale_ticks(space_commando_beam_ticks);
}

extern void draw_space_commando_wave(char *moby);
extern void spawn_space_commando_wave_sparks(char *moby);
extern float space_commando_beam_spread_speed SDATA(space_commando_beam_spread_speed);

#define WAVE_FADED 0.98f /* a point below 1 goes to 0 at 2 per second */
#define WAVE_FADE_FRAMES 20 /* not scaled: all points fade when so many frames are left */
#define WAVE_HURTS 0.6f /* a piece hurts while both its points are at least this whole */

/* The wave of a space commando: one frame. The points spread out over the ground, for Clank at half the speed, and stay
   0.3 to 0.4 above it; one that hits a wall fades. The pieces between them hit what they touch; the hero is hurt only
   by a piece that is whole. KEPT: the points are reached through a pointer that is moved by whole points (wave[0] of
   `from`). */
void update_space_commando_wave(void *arg) {
    Moby *moby = arg;
    SpaceCommandoVars *data = (SpaceCommandoVars *)moby->pvars;
    int frames;
    float point[4];
    float from_commando[4];
    HitInfo info;
    float step;
    float height;
    int i, j, k, flags;
    int n;

    frames = truncate_float_to_s32(data->wave_start.f[3]);
    fast_dec_timer((s32 *)&frames);
    data->wave_start.f[3] = (float)frames;
    if (frames == 0) {
        return;
    }
    if (frames == WAVE_FADE_FRAMES) {
        SpaceCommandoVars *from = data;
        for (n = WAVE_POINTS - 1; n >= 0; n--) {
            if (1.0f <= from->wave[0].f[3]) {
                from->wave[0].f[3] = WAVE_FADED;
            }
            from = (SpaceCommandoVars *)((char *)from + sizeof(Vec4));
        }
    }

    for (i = 0; i < WAVE_POINTS; i++) {
        SpaceCommandoVars *from;
        if (g_hero.vehicle_mode == HERO_AS_CLANK) {
            step = (space_commando_beam_spread_speed * g_frame_time) * 0.5f;
        } else {
            step = space_commando_beam_spread_speed * g_frame_time;
        }
        FastVecSub(point, &data->wave[i], &data->wave_start);
        point[2] = 0.0f;
        vec_scale_to_length(point, point, step);
        FastVecAdd(point, (float *)&data->wave[i], point);
        FastVecSub(from_commando, point, &moby->pos);
        height = FastVecDot(from_commando, &data->wave_up);
        if (0.4f < height) {
            point[2] = point[2] - (g_frame_time + g_frame_time);
        } else if (height < 0.3f) {
            point[2] = point[2] + (g_frame_time + g_frame_time);
        }
        from = (SpaceCommandoVars *)((char *)data + i * sizeof(Vec4));
        if (1.0f <= from->wave[0].f[3] && coll_line(&data->wave[i], point, COLL_NO_SHAPES, 0, 0)) {
            point[3] = WAVE_FADED;
        } else if (point[3] < 1.0f) {
            ApproachValue(&point[3], 0.0f, g_frame_time + g_frame_time);
        }
        qcopy(&data->wave[i], point);
    }

    j = 0;
    do {
        SpaceCommandoVars *from = (SpaceCommandoVars *)((char *)data + j * sizeof(Vec4));
        SpaceCommandoVars *next;
        k = j + 1;
        if (WAVE_HURTS <= from->wave[0].f[3]) {
            next = (SpaceCommandoVars *)((char *)data + k * sizeof(Vec4));
            if (WAVE_HURTS <= next->wave[0].f[3]) {
                point[0] = FastCos(moby->rot.z);
                point[1] = FastSin(moby->rot.z);
                point[2] = 1.0f;
                point[3] = HIT_PUSH_MARK;
                flags = HIT_FROM_MOBY;
                if (1.0f <= from->wave[0].f[3] && 1.0f <= next->wave[0].f[3]) {
                    flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
                }
                make_hit_descriptor_v(&info, moby, flags, point, 1.0f);
                info.source_class = moby->oclass;
                info.kind = HIT_KIND_WRENCH;
                info.strength = 1;
                coll_line(&data->wave[j], &data->wave[j + 1], 0, moby, &info);
            }
        }
        j = k;
    } while (j < WAVE_POINTS - 1);

    AddDrawCallback((void *)draw_space_commando_wave, moby);
    spawn_space_commando_wave_sparks(moby);
}
extern s32 beam_blend_minuend_selector_gp SDATA(beam_blend_minuend_selector_gp);
extern s32 beam_blend_subtrahend_selector_gp SDATA(beam_blend_subtrahend_selector_gp);
extern s32 beam_blend_alpha_multiplier_selector_gp SDATA(beam_blend_alpha_multiplier_selector_gp);
extern s32 beam_blend_addend_selector_gp SDATA(beam_blend_addend_selector_gp);
extern s32 beam_blend_fixed_alpha_gp SDATA(beam_blend_fixed_alpha_gp);
extern s32 space_commando_beam_texture SDATA(space_commando_beam_texture);
extern s32 space_commando_beam_outer_color_a SDATA(space_commando_beam_outer_color_a);
extern s32 space_commando_beam_outer_color_b SDATA(space_commando_beam_outer_color_b);
extern s32 space_commando_beam_inner_color_a SDATA(space_commando_beam_inner_color_a);
extern s32 space_commando_beam_inner_color_b SDATA(space_commando_beam_inner_color_b);
extern f32 beam_quad_corner_uvs[4][2];

extern u64 GetEffectTex_v(s32) __asm__("func_001F4868");

extern u32 FastTweenColor_r(f32, s32, s32) __asm__("func_001FA8A8");

/* Draws the wave of a space commando, a draw callback. Each piece between two points is drawn twice: its inner side,
   half a unit nearer to the start, once an eighth below and once an eighth above the outer one. The texture jumps at
   random. An enemy of Gemlik uses it too.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002fdbd0.c, FUN_L06_002ff680. */
void draw_space_commando_wave(char *moby) {
    char *data = ((char *)((Moby *)moby)->pvars);
    WorldQuad quads[2]; /* the second one is filled in, but not drawn */
    f32 matrix[4][4];
    f32 inwards[4];
    s32 i;
    s32 j;
    s32 off;
    f32 *corner;
    u64 regs;

    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(128) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    i = 0;
    quads[0].tex0 = GetEffectTex_v((space_commando_beam_texture));
    quads[1].tex0 = GetEffectTex_v((space_commando_beam_texture));
    regs = (beam_blend_minuend_selector_gp);
    regs |= (u64)(beam_blend_subtrahend_selector_gp) << 2;
    regs |= (u64)(beam_blend_alpha_multiplier_selector_gp) << 4;
    regs |= (u64)(beam_blend_addend_selector_gp) << 6;
    regs |= (u64)(beam_blend_fixed_alpha_gp) << 32;
    /* KEPT: the order of these. */
    quads[1].tex1 = 0x0000FF9000000260ULL;
    quads[0].tex1 = 0x0000FF9000000260ULL;
    quads[1].clamp = 0;
    quads[0].clamp = 0;
    quads[1].alpha = regs;
    quads[0].alpha = regs;
    set_identity_matrix(matrix);
    do {
        beam_quad_corner_uvs[1][1] = beam_quad_corner_uvs[3][1];
        beam_quad_corner_uvs[3][1] = random_float_between(0.0f, 0.2f);
        for (j = 0; j < 4; j++) {
            corner = quads[0].corner[j];
            off = (i + j / 2) * 16;
            /* KEPT: &data[...], not data + off + ... */
            qcopy(corner, &data[off + WAVE_OFFSET]);
            /* KEPT: the call for the colour in both branches. */
            if (j & 1) {
                FastVecSub(inwards, corner, data + WAVE_START_OFFSET);
                vec_scale_to_length(inwards, inwards, 0.5f);
                FastVecSub(corner, corner, inwards);
                corner[2] -= 0.125f;
                quads[0].color[j] =
                    FastTweenColor_r(*(f32 *)(data + off + WAVE_OFFSET + 12), (space_commando_beam_inner_color_a),
                                     (space_commando_beam_inner_color_b));
            } else {
                quads[0].color[j] =
                    FastTweenColor_r(*(f32 *)(data + off + WAVE_OFFSET + 12), (space_commando_beam_outer_color_a),
                                     (space_commando_beam_outer_color_b));
            }
            quads[0].uv[j][0] = beam_quad_corner_uvs[j][0];
            quads[0].uv[j][1] = beam_quad_corner_uvs[j][1];
            quads[1].uv[j][0] = beam_quad_corner_uvs[j][0];
            quads[1].uv[j][1] = beam_quad_corner_uvs[j][1];
        }
        draw_world_quad(quads, matrix, 0);
        for (j = 0; j < 4; j++) {
            corner = quads[0].corner[j];
            if (j & 1) {
                corner[2] += 0.25f;
            }
        }
        i++;
        draw_world_quad(quads, matrix, 0);
    } while (i < WAVE_POINTS - 1);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}


/* KEPT: these are floats and numbers of 32 bits. As `short` the compiler loads them in the way the bytes need. */
extern short space_commando_beam_spark_start_color_gp, space_commando_beam_spark_end_color_gp,
    space_commando_beam_spark_start_size, space_commando_beam_spark_end_size, space_commando_beam_spark_in_ticks_min,
    space_commando_beam_spark_in_ticks_max;
extern short space_commando_beam_spark_mid_ticks_min, space_commando_beam_spark_mid_ticks_max,
    space_commando_beam_spark_out_ticks_min, space_commando_beam_spark_out_ticks_max,
    space_commando_beam_spark_speed_min, space_commando_beam_spark_speed_max;
extern short space_commando_beam_spark_lift_min, space_commando_beam_spark_lift_max, space_commando_beam_spark_chance,
    space_commando_beam_spark_texture_gp;

/* Sparks along the wave of a space commando: for each piece with an end that is still whole, by chance, one that starts
   on it, goes one way and then another. BUG: lerp_vector gets the same point twice, so the sparks are at the
   points and not between them. */
void spawn_space_commando_wave_sparks(char *moby) {
    char *data = ((char *)((Moby *)moby)->pvars);
    int i, next;
    for (i = 0; i < WAVE_POINTS - 1; i = next) {
        float yaw, second_yaw;
        int first_time, middle_time, last_time;
        int place[4];
        float way[4], second_way[4];
        char *p;
        int off = i * 16;
        next = i + 1;
        /* KEPT: the double minus. */
        if (*(float *)(data + off + WAVE_OFFSET + 12) < 0.99f &&
            *(float *)(data - (-(next * 16)) + WAVE_OFFSET + 12) < 0.99f) {
            continue;
        }
        if (*(float *)&space_commando_beam_spark_chance < random_float_between(0.0f, 1.0f)) {
            continue;
        }
        yaw = random_angle_radians();
        second_yaw = random_angle_radians();
        way[0] = FastCos(yaw) * random_float_between(*(float *)&space_commando_beam_spark_speed_min,
                                                     *(float *)&space_commando_beam_spark_speed_max);
        way[1] = FastSin(yaw) * random_float_between(*(float *)&space_commando_beam_spark_speed_min,
                                                     *(float *)&space_commando_beam_spark_speed_max);
        way[2] = 0;
        second_way[0] = FastCos(second_yaw) * random_float_between(*(float *)&space_commando_beam_spark_speed_min,
                                                                   *(float *)&space_commando_beam_spark_speed_max);
        second_way[1] = FastSin(second_yaw) * random_float_between(*(float *)&space_commando_beam_spark_speed_min,
                                                                   *(float *)&space_commando_beam_spark_speed_max);
        second_way[2] = 0;
        way[2] = random_float_between(*(float *)&space_commando_beam_spark_lift_min,
                                      *(float *)&space_commando_beam_spark_lift_max);
        second_way[2] = random_float_between(*(float *)&space_commando_beam_spark_lift_min,
                                             *(float *)&space_commando_beam_spark_lift_max);
        first_time = truncate_float_to_s32(scale_frames(random_float_between(
            *(float *)&space_commando_beam_spark_in_ticks_min, *(float *)&space_commando_beam_spark_in_ticks_max)));
        middle_time = truncate_float_to_s32(scale_frames(random_float_between(
            *(float *)&space_commando_beam_spark_mid_ticks_min, *(float *)&space_commando_beam_spark_mid_ticks_max)));
        last_time = truncate_float_to_s32(scale_frames(random_float_between(
            *(float *)&space_commando_beam_spark_out_ticks_min, *(float *)&space_commando_beam_spark_out_ticks_max)));
        FastVecScale(way, way, 1.0f / (float)first_time);
        way[3] = *(float *)&space_commando_beam_spark_start_size;
        FastVecScale(second_way, second_way, 1.0f / (float)last_time);
        second_way[3] = *(float *)&space_commando_beam_spark_end_size;
        p = data + (off + WAVE_OFFSET);
        lerp_vector(place, p, p, random_float_between(0.0f, 1.0f));
        PartType02Spawn(place, way, second_way, *(int *)&space_commando_beam_spark_start_color_gp,
                        *(int *)&space_commando_beam_spark_end_color_gp, first_time, middle_time, last_time,
                        *(int *)&space_commando_beam_spark_texture_gp);
    }
}

extern float g_frame_time_sq MACRO_ADDR;
extern float spinning_fragment_scale_factor_gp SDATA(spinning_fragment_scale_factor_gp);

/* ---- Bits that break off ---- */

#define FIRST_CHIP_CLASS MOBY_CLASS_GLASS_SHARD_1085
#define LAST_CHIP_CLASS 1089

/* Moby.pvars of a bit that broke off. All of it per frame. */
typedef struct FallingSpinVars {
    Vec4f vel; /* 0x00 */
    Vec4f rot_vel; /* 0x10 */
} FallingSpinVars;

/* A bit that broke off: one frame. It falls and turns, through everything, until its time (Moby.command) is over.
   BUG: it turns by rot_vel twice in a frame, first as numbers and then as angles. */
void falling_spinning_moby_update(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    FallingSpinVars *data;
    float vertical_velocity_decrement = g_frame_time_sq * 15.0f;
    m->scale = m->pclass->scale * spinning_fragment_scale_factor_gp;
    data = (FallingSpinVars *)m->pvars;
    data->vel.z -= vertical_velocity_decrement;
    FastVecAdd(&m->pos.x, &m->pos.x, &data->vel.x);
    FastVecAdd(&m->rot.x, &m->rot.x, &data->rot_vel.x);
    m->rot.x = FastAddRots(m->rot.x, data->rot_vel.x);
    m->rot.y = FastAddRots(m->rot.y, data->rot_vel.y);
    m->rot.z = FastAddRots(m->rot.z, data->rot_vel.z);
    if (--m->command == 0) {
        DeleteMoby(moby);
    }
}
typedef int u128 __attribute__((mode(TI)));

extern float g_frame_time MACRO_ADDR;

/* Makes a bit that breaks off something, for 60 to 120 ticks. Which of the first four classes it is, and how it turns,
   is random. Space commandos, Gadgebot containers and tubes of the station use it. */
char *spawn_spinning_moby_fragment(int unused, char *pos, char *velocity) {
    /* KEPT: both are copied first. */
    float pos_copy[4];
    float velocity_copy[4];
    float *from = pos_copy;
    float *way = velocity_copy;
    Moby *m;
    struct FallingSpinVars *data;
    *(u128 *)pos_copy = *(u128 *)pos;
    *(u128 *)velocity_copy = *(u128 *)velocity;
    m = (Moby *)CreateMoby(
        truncate_float_to_s32(random_float_between((float)FIRST_CHIP_CLASS, (float)LAST_CHIP_CLASS)));
    if (m != 0) {
        m->scale = m->pclass->scale * spinning_fragment_scale_factor_gp;
        m->update_dist = 255;
        m->draw_dist = 126;
        m->visible = 1;
        data = (struct FallingSpinVars *)m->pvars;
        qcopy(&m->pos, from);
        qcopy(&data->vel, way);
        data->rot_vel.x = random_float_between(-360.0f, 360.0f) * DEG_TO_RAD * g_frame_time;
        data->rot_vel.y = random_float_between(-360.0f, 360.0f) * DEG_TO_RAD * g_frame_time;
        data->rot_vel.z = random_float_between(-360.0f, 360.0f) * DEG_TO_RAD * g_frame_time;
        m->command = truncate_float_to_s32(scale_frames(random_float_between(60.0f, 120.0f)));
        moby_build_matrix(m);
    }
    return (char *)m;
}
/* ---- Clock ---- */

extern int blarg_frame_count MACRO_ADDR;
extern short timer_text_center_x_gp;
extern short timer_text_y_gp;
extern short timer_text_color_at_zero_blend_gp;
extern short timer_text_color_at_unit_blend_gp;
extern short timer_frame_top_offset;
extern short timer_frame_bottom_offset;
extern short timer_frame_left_x_addend_gp;
extern short timer_frame_right_x_addend_gp;
extern short timer_frame_alpha;


/* KEPT: they are numbers of 32 bits, declared as `short` for the way the bytes load them. */
#define W(x) (*(int *)&(x))

/* Draws the clock of the station: a frame, and "0M:SS:tH" in a colour that beats once in 60 frames. The last digit,
   hundredths, is random. */
void draw_pulsing_timer_display(Moby *moby) {
    char text[8];
    struct BlargTimerVars *data = (struct BlargTimerVars *)moby->pvars;
    float blend;
    int color;

    DrawUIFrame(W(timer_frame_top_offset) + W(timer_text_y_gp), W(timer_frame_bottom_offset) + W(timer_text_y_gp),
                W(timer_frame_left_x_addend_gp) + W(timer_text_center_x_gp),
                W(timer_frame_right_x_addend_gp) + W(timer_text_center_x_gp), W(timer_frame_alpha));
    blend = FastSin(IntToFloat(blarg_frame_count % 60) / 60.0f * 6.28318f /* a turn */) * 3.0f + 0.5f;
    if (blend > 1.0f) {
        blend = 1.0f;
    } else if (blend < 0.0f) {
        blend = 0.0f;
    }
    color = FastTweenColor(W(timer_text_color_at_zero_blend_gp), W(timer_text_color_at_unit_blend_gp), blend);
    text[0] = '0';
    text[1] = data->frames / scale_ticks(3600) + '0';
    text[2] = ':';
    text[3] = data->frames % scale_ticks(3600) / scale_ticks(600) + '0';
    text[4] = data->frames % scale_ticks(600) / scale_ticks(60) + '0';
    text[5] = ':';
    text[6] = data->frames % scale_ticks(60) / scale_ticks(6) + '0';
    text[7] = truncate_float_to_s32((float)random_integer_below(10)) + '0';
    FontPrintCenterLarge(W(timer_text_center_x_gp), W(timer_text_y_gp), color, (int)text, sizeof(text));
}
/* Sets the state of a moby to 2: a rocket of Oltanis flies then, and a shuttle of the Blarg station is armed. */
void set_moby_state_two(char *moby) {
    ((Moby *)moby)->state = 2;
}
/* ---- Lock for Gadgebots ---- */

#define LOCK_TARGETS 4

/* Moby.pvars of the lock */
typedef struct BotDoorLockVars {
    s32 targets[LOCK_TARGETS]; /* 0x00: what it opens, in the mobys of the level, -1 none */
    s32 needed; /* 0x10: how many Gadgebots it takes */
    s32 missing; /* 0x14: how many it still needs; what counts it down is not in this file */
    f32 bob; /* 0x18: angle for the number that goes up and down */
    f32 scroll; /* 0x1C: of the texture of the glow, 0 to 1 */
    f32 ring; /* 0x20: 0 to 1: a second picture rises, grows and fades */
    f32 size; /* 0x24: of the glow; 0 when the camera is far or the lock is open */
    f32 pulse; /* 0x28: angle for the colour */
} BotDoorLockVars;

/* KEPT: WorldQuad with an alignment of 16. */
typedef struct {
    float pos[4][4];
    int col[4];
    float uv[8];
    long tag[4]; /* clamp, tex0, tex1, alpha */
} LockQuad __attribute__((aligned(16)));

#define CAMERA_YAW 86 /* of l06_camera, in floats (gCamera.rot z) */

extern char l06_camera[];
extern int door_lock_glow_quad_corner_indices[][4];
extern float door_lock_glow_corner_uvs[][2];
extern char door_lock_glow_corner_vertices[];
extern int door_lock_glow_corner_colors[];

/* Draws the glow of a lock, a draw callback: four quads around it that turn with the camera, and a picture that rises
   from it, grows and fades, again and again. */
void draw_bot_door_lock_glow(char *o) {
    LockQuad pk;
    float v[4][4] __attribute__((aligned(16)));
    float axis[4] __attribute__((aligned(16)));
    float mat[12] __attribute__((aligned(16)));
    float w[4][4] __attribute__((aligned(16)));
    Moby *m = (Moby *)o;
    BotDoorLockVars *data = (BotDoorLockVars *)m->pvars;
    float f;
    int i, col;
    float *g = (float *)l06_camera;
    float *g2;

    axis[2] = g[CAMERA_YAW];
    axis[0] = 0.0f;
    axis[1] = 0.0f;
    euler_rotation_basis(mat, axis);
    f = data->scroll + 0.01f;
    data->scroll = f;
    if (1.0f < f) {
        data->scroll = f - 1.0f;
    }
    pk.tag[2] = 1;
    pk.tag[3] = 0x4000000044L;
    pk.tag[0] = 0;
    pk.tag[1] = GetEffectTex_v(24);
    for (i = 0; i < 4; i++) {
        transform_vector_by_basis(v[0], door_lock_glow_corner_vertices + door_lock_glow_quad_corner_indices[i][0] * 16,
                                  mat);
        transform_vector_by_basis(v[1], door_lock_glow_corner_vertices + door_lock_glow_quad_corner_indices[i][1] * 16,
                                  mat);
        transform_vector_by_basis(v[2], door_lock_glow_corner_vertices + door_lock_glow_quad_corner_indices[i][2] * 16,
                                  mat);
        transform_vector_by_basis(v[3], door_lock_glow_corner_vertices + door_lock_glow_quad_corner_indices[i][3] * 16,
                                  mat);
        pk.pos[0][0] = m->pos.x + v[0][0] * data->size;
        pk.pos[0][1] = m->pos.y + v[0][1] * data->size;
        pk.pos[0][2] = m->pos.z + v[0][2];
        pk.pos[1][0] = m->pos.x + v[1][0] * data->size;
        pk.pos[1][1] = m->pos.y + v[1][1] * data->size;
        pk.pos[1][2] = m->pos.z + v[1][2];
        pk.pos[2][0] = m->pos.x + v[2][0] * data->size;
        pk.pos[2][1] = m->pos.y + v[2][1] * data->size;
        pk.pos[2][2] = m->pos.z + v[2][2];
        pk.pos[3][0] = m->pos.x + v[3][0] * data->size;
        pk.pos[3][1] = m->pos.y + v[3][1] * data->size;
        pk.pos[3][2] = m->pos.z + v[3][2];
        pk.col[0] = door_lock_glow_corner_colors[door_lock_glow_quad_corner_indices[i][0]];
        pk.col[1] = door_lock_glow_corner_colors[door_lock_glow_quad_corner_indices[i][1]];
        pk.col[2] = door_lock_glow_corner_colors[door_lock_glow_quad_corner_indices[i][2]];
        pk.col[3] = door_lock_glow_corner_colors[door_lock_glow_quad_corner_indices[i][3]];
        pk.uv[0] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][0]][0];
        pk.uv[1] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][0]][1] + data->scroll;
        pk.uv[2] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][1]][0];
        pk.uv[3] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][1]][1] + data->scroll;
        pk.uv[4] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][2]][0];
        pk.uv[5] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][2]][1] + data->scroll;
        pk.uv[6] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][3]][0];
        pk.uv[7] = door_lock_glow_corner_uvs[door_lock_glow_quad_corner_indices[i][3]][1] + data->scroll;
        draw_world_quad(&pk, 0, 1);
    }
    pk.tag[1] = GetEffectTex_v(27);
    f = data->ring + 0.01f;
    data->ring = f;
    if (1.0f < f) {
        *(int *)&data->ring = 0;
    }
    {
        float c[4][4] __attribute__((aligned(16)));
        /* KEPT: these registers; the compiler takes them the other way round. */
        register float k14 __asm__("$f5") = 1.4f;
        register float k11 __asm__("$f4") = 1.1f;
        *(u128 *)c[0] = 0;
        c[0][0] = (-data->ring * 1.2f) * data->size;
        c[0][1] = (-data->ring * 1.2f) * data->size;
        c[0][2] = data->ring * k14 + k11;
        *(u128 *)c[1] = 0;
        c[1][0] = (data->ring * 1.2f) * data->size;
        c[1][1] = (-data->ring * 1.2f) * data->size;
        c[1][2] = data->ring * k14 + k11 - 0.2f;
        *(u128 *)c[2] = 0;
        c[2][0] = (-data->ring * 1.2f) * data->size;
        c[2][1] = (data->ring * 1.2f) * data->size;
        c[2][2] = data->ring * k14 + k11;
        *(u128 *)c[3] = 0;
        c[3][0] = (data->ring * 1.2f) * data->size;
        c[3][1] = (data->ring * 1.2f) * data->size;
        c[3][2] = data->ring * k14 + k11 - 0.2f;
        *(u128 *)w[0] = *(u128 *)c[0];
        *(u128 *)w[1] = *(u128 *)c[1];
        *(u128 *)w[2] = *(u128 *)c[2];
        *(u128 *)w[3] = *(u128 *)c[3];
    }
    g2 = (float *)l06_camera;
    axis[2] = g2[CAMERA_YAW];
    axis[0] = 0.0f;
    axis[1] = 0.0f;
    euler_rotation_basis(mat, axis);
    transform_vector_by_basis(v[0], w[0], mat);
    transform_vector_by_basis(v[1], w[1], mat);
    transform_vector_by_basis(v[2], w[2], mat);
    transform_vector_by_basis(v[3], w[3], mat);
    pk.pos[0][0] = m->pos.x + v[0][0];
    pk.pos[0][1] = m->pos.y + v[0][1];
    pk.pos[0][2] = m->pos.z + v[0][2];
    pk.pos[1][0] = m->pos.x + v[1][0];
    pk.pos[1][1] = m->pos.y + v[1][1];
    pk.pos[1][2] = m->pos.z + v[1][2];
    pk.pos[2][0] = m->pos.x + v[2][0];
    pk.pos[2][1] = m->pos.y + v[2][1];
    pk.pos[2][2] = m->pos.z + v[2][2];
    pk.pos[3][0] = m->pos.x + v[3][0];
    pk.pos[3][1] = m->pos.y + v[3][1];
    pk.pos[3][2] = m->pos.z + v[3][2];
    col = (int)((1.0f - data->ring) * 128.0f);
    col = (col << 24) | 0x808080;
    pk.col[0] = col;
    pk.col[1] = col;
    pk.col[2] = col;
    pk.col[3] = col;
    pk.uv[0] = 0.0f;
    pk.uv[1] = 0.0f;
    pk.uv[2] = 1.0f;
    pk.uv[3] = 0.0f;
    pk.uv[4] = 0.0f;
    pk.uv[5] = 1.0f;
    pk.uv[6] = 1.0f;
    pk.uv[7] = 1.0f;
    draw_world_quad(&pk, 0, 1);
}

/* The states of these things, as in their own files: enum LabDoorState and GunState of Orxon, DrawbridgeState of Blarg.
   The drawbridge does nothing in the state that it gets here. */
#define LOCKED_DOOR_IS_SHUT 2
#define LOCKED_DOOR_OPENS 3
#define LOCKED_BRIDGE_WAITS 1
#define LOCKED_BRIDGE_STATE_2 2
#define LOCKED_GUN_FIRES 2

/* Opens or starts one thing that belongs to a lock: a door, a bridge or a gun. For the gun the mission of the lock is
   done too. */
void activate_bot_door_lock_target(unsigned char *lock, unsigned char *target) {
    Moby *m = (Moby *)target;
    switch (m->oclass) {
        case MOBY_CLASS_LAB_DOOR:
        case MOBY_CLASS_FLAME_DOOR:
            if (m->state == LOCKED_DOOR_IS_SHUT) {
                m->state = LOCKED_DOOR_OPENS;
                Moby_PlaySound(0, 0, (int)m);
            }
            break;
        case MOBY_CLASS_DRAWBRIDGE:
            if (m->state == LOCKED_BRIDGE_WAITS)
                m->state = LOCKED_BRIDGE_STATE_2;
            break;
        case MOBY_CLASS_GUN_1346:
            m->state = LOCKED_GUN_FIRES;
            Sound_PlayClassSound(0, 0, (int)m, 1076);
            m->update_dist = 255;
            mission_set_done(((Moby *)lock)->mission);
            break;
    }
}
void activate_bot_door_lock_target(unsigned char *a, unsigned char *m);
extern void draw_bot_door_lock_glow(char *);
extern float bot_door_lock_number_bob_amplitude_gp SDATA(bot_door_lock_number_bob_amplitude_gp);
extern float bot_door_lock_number_bob_period_gp SDATA(bot_door_lock_number_bob_period_gp);
extern float bot_door_lock_color_pulse_period_gp SDATA(bot_door_lock_color_pulse_period_gp);
extern float bot_door_lock_number_color_pulse_amplitude_gp SDATA(bot_door_lock_number_color_pulse_amplitude_gp);
extern float bot_door_lock_max_effect_horizontal_scale_gp SDATA(bot_door_lock_max_effect_horizontal_scale_gp);
extern unsigned char hero_vehicle_mode NOT_SDA;
extern unsigned char gCheats[] MACRO_ADDR;
extern unsigned char saved_mission_state[];
extern int g_current_level_index SDATA(g_current_level_index);
extern int blarg_mobys SDATA(blarg_mobys);
extern int truncate_float_to_s32(float);

/* Return color with blue placed in the blue channel. */
static inline unsigned int or_blue_channel_p(int blue, unsigned int color) {
    return blue * 0x10000 | color;
}

/* Moby.state of the lock */
enum BotDoorLockState { LOCK_STARTS = 0, LOCK_COUNTS = 1, LOCK_OPEN = 2 };

#define NUMBER_ALPHA 0x20000000U

/* Lock for Gadgebots: one frame. Clank sees above it how many it still needs. With enough, or when its mission is done,
   it opens what belongs to it. Its glow grows when the camera is within 32 and goes away beyond 36. A number of two
   digits is two particles; which comes first depends on whether the level is mirrored. add_vectors adds to its second
   argument and does not use the first.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/00307578.c, FUN_L06_00307d30. */
void bot_door_lock_update(Moby *moby) {
    BotDoorLockVars *data = (BotDoorLockVars *)moby->pvars;
    float pos[4];
    float offset[3];
    float result[4];
    float angle;
    int value;
    unsigned int color;
    unsigned int color_channels;
    int i;

    if (data->targets[0] == -1)
        return;
    data->pulse =
        FastAddRots(data->pulse, (360.0f / (bot_door_lock_color_pulse_period_gp)) * DEG_TO_RAD * g_frame_time);
    *(unsigned int *)&moby->glow_color = ((unsigned int (*)(float, int, int))FastTweenColor)(
        (FastCos(data->pulse) + 1.0f) * 0.5f, 0x80464646, 0x80828282);
    switch (moby->state) {
        case LOCK_STARTS:
            data->missing = data->needed;
            data->bob = random_angle_radians();
            data->pulse = random_angle_radians();
            moby->state = LOCK_COUNTS;
            data->size = (bot_door_lock_max_effect_horizontal_scale_gp);
            return;
        case LOCK_COUNTS:
            *(u128 *)pos = *(u128 *)&moby->pos;
            pos[2] += 2.75f;
            if (fast_vec_dist(((float *)&blarg_camera_pos), &moby->pos) < 32.0f) {
                float max_size = (bot_door_lock_max_effect_horizontal_scale_gp);
                data->size += g_frame_time + g_frame_time;
                if (max_size < data->size)
                    data->size = max_size;
            } else if (36.0f < fast_vec_dist(((float *)&blarg_camera_pos), &moby->pos)) {
                data->size -= g_frame_time + g_frame_time;
                if (data->size < 0.0f)
                    data->size = 0.0f;
            }
            if (0.0f < data->size) {
                add_late_draw_callback((void *)draw_bot_door_lock_glow, moby);
                data->bob =
                    FastAddRots(data->bob, (360.0f / (bot_door_lock_number_bob_period_gp)) * DEG_TO_RAD * g_frame_time);
                pos[2] += (bot_door_lock_number_bob_amplitude_gp)*FastCos(data->bob);
                value = truncate_float_to_s32((bot_door_lock_number_color_pulse_amplitude_gp)*FastCos(data->pulse));
                color_channels = (value / 2 + 120) * 0x100 | NUMBER_ALPHA;
                color_channels = or_blue_channel_p(value / 3 + 13, color_channels);
                color = color_channels | (value + 150U);
                if (hero_vehicle_mode == HERO_AS_CLANK) {
                    if (data->missing < 10) {
                        spawn_number_particle(pos, moby, data->missing + 2, color, 127, 4, 255, 0.5f);
                    } else {
                        if (gCheats[CHEAT_MIRRORED_LEVELS]) {
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[0] = FastCos(angle) * 0.15f;
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[1] = FastSin(angle) * 0.15f;
                            offset[2] = 0.0f;
                            add_vectors(result, offset, pos);
                            spawn_number_particle(offset, moby, data->missing / 10 + 2, color, 127, 4, 255, 0.5f);
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[0] = FastCos(angle) * -0.4f;
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[1] = FastSin(angle) * -0.4f;
                            offset[2] = 0.0f;
                            add_vectors(result, offset, pos);
                            spawn_number_particle(offset, moby, data->missing % 10 + 2, color, 127, 4, 255, 0.5f);
                        } else {
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[0] = FastCos(angle) * -0.4f;
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[1] = FastSin(angle) * -0.4f;
                            offset[2] = 0.0f;
                            add_vectors(result, offset, pos);
                            spawn_number_particle(offset, moby, data->missing / 10 + 2, color, 127, 4, 255, 0.5f);
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[0] = FastCos(angle) * 0.15f;
                            angle = FastAddRots(moby->rot.z, DEG(90));
                            offset[1] = FastSin(angle) * 0.15f;
                            offset[2] = 0.0f;
                            add_vectors(result, offset, pos);
                            spawn_number_particle(offset, moby, data->missing % 10 + 2, color, 127, 4, 255, 0.5f);
                        }
                    }
                }
            }
            if (data->missing < 1 ||
                saved_mission_state[moby->mission + (g_current_level_index) * 16] == MISSION_DONE) {
                for (i = 0; i < LOCK_TARGETS; i++) {
                    if (data->targets[i] != -1)
                        activate_bot_door_lock_target((unsigned char *)moby,
                                                      (unsigned char *)((blarg_mobys) + data->targets[i] * 256));
                }
                moby->state = LOCK_OPEN;
            }
            break;
        case LOCK_OPEN:
            data->size -= g_frame_time + g_frame_time;
            if (data->size < 0.0f)
                data->size = 0.0f;
            if (0.0f < data->size)
                add_late_draw_callback((void *)draw_bot_door_lock_glow, moby);
            return;
        default:
            return;
    }
}

extern float blarg_zero_vec[] MACRO_ADDR;

/* ---- Thing that breaks ---- */

/* Moby.state of the thing that breaks */
#define BREAKABLE_FOOT_CLASS 1656

enum BreakableState { BREAKABLE_STARTS = 0, BREAKABLE_STANDS = 1, BREAKABLE_BREAKS = 2 };

/* A thing of the station that one hit breaks: into three pieces, with bolts, and another moby stays
   where it stood: its lower half. */
void station_breakable_update(Moby *moby) {
    HitMessage *hit;
    int is_hit;
    float zero;
    char *pos;
    char *rot;
    Moby *foot;
    float *still;
    is_hit = 0;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case BREAKABLE_STARTS:
            moby->state = BREAKABLE_STANDS;
            break;
        case BREAKABLE_STANDS:
            if (hit != 0 && hit->damage > 0.0f) {
                is_hit = 1;
            }
            if (is_hit != 0) {
                moby->state = BREAKABLE_BREAKS;
            }
            break;
        case BREAKABLE_BREAKS:
            zero = 0.0f;
            Moby_PlaySound(0, 0, (int)moby);
            still = blarg_zero_vec;
            spawn_proximity_gated_bolts(moby);
            pos = (char *)&moby->pos;
            rot = (char *)&moby->rot;
            SpawnBreakFragment(moby, MOBY_CLASS_STATION_BREAKABLE_PIECE_1657, pos, rot, 0, 0, zero, still, still,
                               still);
            SpawnBreakFragment(moby, MOBY_CLASS_STATION_BREAKABLE_PIECE_1658, pos, rot, 0, 0, zero, still, still,
                               still);
            SpawnBreakFragment(moby, MOBY_CLASS_STATION_BREAKABLE_PIECE_1659, pos, rot, 0, 0, zero, still, still,
                               still);
            foot = (Moby *)CreateMoby(BREAKABLE_FOOT_CLASS);
            if (foot != 0) {
                foot->visible = 1;
                foot->draw_dist = 255;
                qcopy(&foot->pos, pos);
                qcopy(&foot->rot, rot);
                foot->light = moby->light;
                moby_build_matrix(foot);
            }
            DeleteMoby(moby);
            break;
    }
}

/* ---- Flash ---- */


extern void draw_projected_fading_quad(char *);

enum FlashState { FLASH_NOT_STARTED = 0, FLASH_SHINES = 1 };

/* A flash: one frame. One that nobody started goes at once. */
void flash_update(Moby *m) {
    struct ProjectedSpriteVars *d = (struct ProjectedSpriteVars *)m->pvars;
    switch (m->state) {
        case FLASH_NOT_STARTED:
            DeleteMoby(m);
            break;
        case FLASH_SHINES:
            AddDrawCallback(draw_projected_fading_quad, m);
            d->progress = d->progress + d->rate;
            if (2.0f < d->progress) {
                DeleteMoby(m);
            }
            break;
    }
}

/* Makes a flash at a place, for `ticks` frames. In the second half it goes from the first colour to the second.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_00307578.c, FUN_L06_0030bef8. */
void spawn_timed_projected_sprite_effect(char *pos, int ticks, int start_color, int end_color) {
    u128 place;
    char *from = (char *)&place;
    Moby *m;
    place = *(u128 *)pos;
    m = (Moby *)CreateMoby(MOBY_CLASS_FLASH);
    if (m) {
        struct ProjectedSpriteVars *e = (struct ProjectedSpriteVars *)m->pvars;
        float frames;
        qcopy(&m->pos, from);
        frames = IntToFloat(ticks);
        e->end_color = end_color;
        e->start_color = start_color;
        e->rate = 2.0f / frames;
        m->update_dist = 255;
        m->state = FLASH_SHINES;
    }
}

extern void draw_screen_quad(void *, void *, void *, u64, int);
extern s32 projected_quad_texture_gp SDATA(projected_quad_texture_gp);
extern s32 projected_quad_base_radius_gp SDATA(projected_quad_base_radius_gp);
extern s32 projected_quad_top_right_uv_gp SDATA(projected_quad_top_right_uv_gp);
extern s32 projected_quad_top_left_uv_gp SDATA(projected_quad_top_left_uv_gp);
extern s32 projected_quad_bottom_right_uv_gp SDATA(projected_quad_bottom_right_uv_gp);
extern s32 projected_quad_bottom_left_uv_gp SDATA(projected_quad_bottom_left_uv_gp);

/* Draws a flash, a draw callback: a flat picture on the screen, at the place of the moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/00307578.c, FUN_L06_0030bfa8.
   */
void draw_projected_fading_quad(char *moby) {
    struct ProjectedSpriteVars *d = (struct ProjectedSpriteVars *)((Moby *)moby)->pvars;
    Vec4f pos;
    s64 corners[4];
    u32 colors[4];
    s32 uvs[4];
    float screen[4];
    float size;
    float fade;
    s32 y, x, radius;
    s32 raw_x;
    u64 texture;
    u32 color;
    s32 *screen_center;
    float screen_offset;

    qcopy(&pos, &((Moby *)moby)->pos);
    size = d->progress;
    if (1.0f < size)
        size = 1.0f;
    fade = d->progress - 1.0f;
    if (1.0f < fade)
        fade = 1.0f;
    else if (fade < 0.0f)
        fade = 0.0f;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(128) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    project_to_screen(screen, &pos);
    screen_center = (s32 *)g_screen_extent;
    raw_x = truncate_float_to_s32(screen[0] - (float)screen_center[4]);
    screen_offset = (float)screen_center[4];
    y = truncate_float_to_s32(screen[1] - screen_offset);
    x = raw_x - 4096;
    y -= 4096;
    uvs[0] = projected_quad_top_right_uv_gp;
    uvs[1] = projected_quad_top_left_uv_gp;
    uvs[2] = projected_quad_bottom_right_uv_gp;
    uvs[3] = projected_quad_bottom_left_uv_gp;
    color = FastTweenColor_r(fade, d->start_color, d->end_color);
    colors[3] = color;
    colors[2] = color;
    colors[1] = color;
    colors[0] = color;
    radius = truncate_float_to_s32((float)(projected_quad_base_radius_gp << 4) * size);
    corners[3] = 0xfffff080008000LL;
    corners[2] = 0xfffff080008000LL;
    corners[1] = 0xfffff080008000LL;
    corners[0] = 0xfffff080008000LL;
    corners[0] += (y - radius) << 16;
    corners[0] += x + radius;
    corners[1] += (y - radius) << 16;
    corners[1] += x - radius;
    corners[2] += (y + radius) << 16;
    corners[2] += x + radius;
    corners[3] += (y + radius) << 16;
    corners[3] += x - radius;
    texture = GetEffectTex_v(projected_quad_texture_gp);
    draw_screen_quad(corners, uvs, colors, texture, 1);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}
extern char *blarg_camera_descriptors MACRO_ADDR;

/* ---- Camera ---- */

#define CAMERA_OF_BOSS 18 /* Camera.id: the camera of the fights with the Blarg queen and Drek */

/* Sets a word in the settings of a camera to 1; the camera sets it to 0 when it starts, and nothing found reads it.
   Only for one kind of them. The bosses call this when they are dead. */
void release_moby_camera_control(Camera *camera) {
    if (camera->id == CAMERA_OF_BOSS) {
        *(int *)((char *)((CameraDef *)blarg_camera_descriptors)[camera->def_index].info + 80) = 1;
    }
}
