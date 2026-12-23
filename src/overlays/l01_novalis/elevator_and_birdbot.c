/*
 * Novalis (level 1): the birdbots, the peckbots, the ships over the valley, and the first water layers.
 *
 * About in the order of the file, with the class of each moby:
 *   the scrolling water layers, and the particle emitter of the ships (27)
 *   birdbot (459), a robot that flies from place to place and shoots
 *   peckbot (577), a small robot that hunts in groups
 *   water current (613), which pulls the hero along while they swim
 *   the door of a cave (641) and the halves of another one (665), both opened with Bolt Cranks (280)
 *   a fighter ship (660), a ship that drops birdbots (666) and a jet that shoots at the ground (688)
 *   water lily (695), an emitter of falling pieces (700), three rocks that fall when the hero comes near (701)
 *   and platforms that go up and down by themselves (703, 715)
 *
 * The game calls each *_update function once per frame for each moby of its class. The other functions are local to
 * the level. The rest of the level is in rocks_and_sandmouse.c. docs/game/novalis.md tells how it all fits together.
 *
 * In this file, in order:
 *   Layers of water: update_and_draw_scrolling_overlay_layers
 *   Particle emitter (27): spark_particle_emitter_update
 *   Birdbot (459): spawn_birdbot_movement_particles
 *   Peckbot (577): peckbot_update
 *   Water current (613): water_current_update
 *   Cave door (641): cave_door_update
 *   Fighter ship (660): fighter_jet_update
 *   Door half (665): door_half_update
 *   Ship that drops birdbots (666): stationary_ship_update
 *   More layers of water: update_and_draw_level01_scrolling_layers
 *   Shot of the ships (686): spawn_explosive_shot
 *   Jet that shoots at the ground (688): bomber_jet_update
 *   Water lily (695): SpringStepToward
 *   Emitter of falling pieces (700): falling_debris_emitter_update
 *   Falling rock (701): apply_falling_rock_camera_overrides
 *   Platform that goes up and down (703, 715): piston_platform_update
 */
#include "common.h"
#include "callees.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/twin_names.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/shared_levels.h"
#include "data/level_01.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/game_mode.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/l01_novalis/hero_idle_and_items.h"
#include "asm_functions/level_01.h"
#include "overlays/l01_novalis/spark_particles.h"
#include "overlays/l01_novalis/rocks_and_sandmouse.h"
#include "overlays/l01_novalis/range_centered_on_value.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/gs_packet.h"
#include "structs/target_info.h"
#include "structs/color_fade.h"
#include "structs/knockback.h"
#include "structs/moby_motion.h"
#include "structs/target_lock.h"
#include "structs/path.h"
#include "structs/manipulator.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/cuboid.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/voice.h"
#include "structs/hit_response.h"
#include "structs/suck_record.h"
#include "structs/moby_ride.h"
#include "pvars/camera_trigger.h"
#include "pvars/novalis.h"
#include "pvars/path_follower.h"

/* A box or a place of the level; novalis_cuboids is the table of all of them. */
#define CUBOID(n) ((LevelCuboid *)(novalis_cuboids + ((n) << 7)))

extern struct Hero g_hero;
extern int level_moby_killed[][64];

/* ---- Layers of water ---- */

extern union PacketCursor l01_packet MACRO_ADDR;
extern u8 water_setup_dma_block[];

/* Moves the textures of `count` layers, and draws those that are in view: the registers for the two textures, then the
   mesh. Each offset wraps round at -1 and 1.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/gameplay/entities/002b96e0.c, FUN_L01_002b96e0. */
void update_and_draw_scrolling_overlay_layers(s32 count, ScrollLayer *layer) {
    struct DmaTag *tag;
    u64 *words;
    s32 in_view;
    s32 i;

    for (i = 0; i < count; i++, layer++) {
        layer->u0 += layer->du0 * layer->rate0;
        layer->v0 += layer->dv0 * layer->rate0;
        if (layer->u0 > 1.0f) {
            layer->u0 -= 1.0f;
        } else if (layer->u0 < -1.0f) {
            layer->u0 += 1.0f;
        }
        if (layer->v0 > 1.0f) {
            layer->v0 -= 1.0f;
        } else if (layer->v0 < -1.0f) {
            layer->v0 += 1.0f;
        }
        layer->u1 += layer->du1 * layer->rate1;
        layer->v1 += layer->dv1 * layer->rate1;
        if (layer->u1 > 1.0f) {
            layer->u1 -= 1.0f;
        } else if (layer->u1 < -1.0f) {
            layer->u1 += 1.0f;
        }
        if (layer->v1 > 1.0f) {
            layer->v1 -= 1.0f;
        } else if (layer->v1 < -1.0f) {
            layer->v1 += 1.0f;
        }
        layer->frame = (layer->frame + layer->frame_step) & 0xFFFFFF;
        in_view = FastBSphereCheck(layer->bounds, 400.0f);
        if (in_view == -1) {
            continue;
        }
        l01_packet.tag->tag = DMA_REF(7);
        l01_packet.tag->addr = (u32)water_setup_dma_block;
        l01_packet.tag->vif0 = 0;
        l01_packet.tag->vif1 = VIF_DIRECT(7);
        l01_packet.tag++;
        l01_packet.tag->tag = DMA_CNT(5);
        l01_packet.tag->addr = 0;
        l01_packet.tag->vif0 = 0;
        l01_packet.tag->vif1 = VIF_DIRECT(5);
        tag = l01_packet.tag;
        words = (u64 *)(tag + 1);
        l01_packet.tag = tag + 1;
        /* Four pairs of a value and its register, once; the last tag of the packet. */
        words[0] = 0x4000000000008001;
        words[1] = 0xEEEE;
        words[2] = ((u64)layer->alpha0 << 32) | GS_BLEND_MIX_FIXED;
        words[3] = GS_REG_ALPHA;
        words[4] = ((u64)layer->alpha1 << 32) | GS_BLEND_MIX_FIXED;
        words[5] = GS_REG_ALPHA_2;
        words[6] = GetEffectTex(layer->tex0);
        words[7] = GS_REG_TEX0;
        words[8] = GetEffectTex(layer->tex1);
        words[9] = GS_REG_TEX0_2;
        l01_packet.tag = tag + 6;
        build_overlay_layer_wave_vertices(layer);
        emit_textured_strip_packet(layer->count, SCRATCHPAD, (SCRATCHPAD + 12288), (SCRATCHPAD + 4096),
                                   (SCRATCHPAD + 8192), 1 - in_view);
    }
}
LINKER_REMNANT("asm/overlays", func_L01_002BABE8);

/* ---- Particle emitter (27) ---- */

/* SparkEmitterVars.config.flags; the others are CONF_* */
#define EMITTER_VEL_IS_ANGLES 0x1000 /* vel_range is degrees: how far the direction may turn */
#define EMITTER_SPREAD_TURNS 0x2000 /* with the moby */
#define EMITTER_VEL_TURNS 0x4000 /* with the moby */

/* On Novalis each of the ten fighter ships has one of these at its engine (PathFollowerVars.attached). */
typedef struct SparkEmitterVars {
    ParticleConfig config; /* 0x00 for all particles it makes */
    Vec4 vel; /* 0x80 */
    f32 vel_range[4]; /* 0x90 */
    f32 spin_min; /* 0xA0 */
    f32 spin_max; /* 0xA4 */
    f32 size_min; /* 0xA8 */
    f32 size_max; /* 0xAC */
    f32 color[4]; /* 0xB0 red, green, blue, alpha: 0 to 1 */
    s32 life; /* 0xC0 in ticks */
    u8 count; /* 0xC4 how many at once */
    u8 delay; /* 0xC5 frames between them */
    u8 layer; /* 0xC6 its lowest bit is the blend */
    u8 texture; /* 0xC7 number in novalis_part_type_textures */
    s32 timer; /* 0xC8 */
    f32 spread[3]; /* 0xCC how far from the moby they start */
} SparkEmitterVars;

typedef struct EmitterMatrix {
    Vec4 rows[4];
} EmitterMatrix;

extern s32 g_current_level_index MACRO_ADDR;
extern f32 frame_scale MACRO_ADDR;

/* Makes `count` configured particles every `delay` + 1 frames, unless it is out of view on Novalis. The direction is
   `vel` turned by random angles, or a random vector between `vel` and `vel_range`.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/unclassified_002b96e0.c, FUN_L01_002bd100. */
void spark_particle_emitter_update(Moby *moby) {
    SparkEmitterVars *vars;
    Vec4 velocity;
    Vec4 pos;
    Vec4 offset;
    union {
        struct {
            EmitterMatrix matrix;
            Vec4 angles;
        } turned;
        struct {
            Vec4 vel;
            EmitterMatrix matrix;
        } straight;
    } u;
    f32 size;
    s32 i;

    vars = (SparkEmitterVars *)moby->pvars;
    if (g_current_level_index == LEVEL_NOVALIS) {
        pos.q = *(VecQuad *)&moby->pos;
        pos.f[3] = 20.0f;
        if (FastBSphereCheck(&pos, 240.0f) == -1) {
            return;
        }
    }
    vars->config.moby = moby;
    if (vars->timer <= 0) {
        vars->timer = vars->delay;
        for (i = 0; i < vars->count; i++) {
            pos.q = *(VecQuad *)&moby->pos;
            offset.f[0] = random_float_between(-vars->spread[0], vars->spread[0]);
            /* BUG: the lower end is that of y, the upper one that of z. */
            offset.f[1] = random_float_between(-vars->spread[1], vars->spread[2]);
            offset.f[2] = random_float_between(-vars->spread[2], vars->spread[2]);
            if (vars->config.flags & EMITTER_SPREAD_TURNS) {
                euler_to_matrix(&u.turned.matrix, &moby->rot);
                transform_vector(&offset, &offset, &u.turned.matrix);
            }
            FastVecAdd(&pos, &pos, &offset);
            if (vars->config.flags & EMITTER_VEL_IS_ANGLES) {
                u.turned.angles.f[0] =
                    random_float_between(-vars->vel_range[0], vars->vel_range[0]) * DEG(180) / 180.0f;
                u.turned.angles.f[1] =
                    random_float_between(-vars->vel_range[1], vars->vel_range[1]) * DEG(180) / 180.0f;
                u.turned.angles.f[2] =
                    random_float_between(-vars->vel_range[2], vars->vel_range[2]) * DEG(180) / 180.0f;
                if (vars->config.flags & EMITTER_VEL_TURNS) {
                    /* BUG: all three start from the angle about x. */
                    u.turned.angles.f[0] = FastAddRots(u.turned.angles.f[0], moby->rot.x);
                    u.turned.angles.f[1] = FastAddRots(u.turned.angles.f[0], moby->rot.y);
                    u.turned.angles.f[2] = FastAddRots(u.turned.angles.f[0], moby->rot.z);
                }
                euler_to_matrix(&u.turned.matrix, &u.turned.angles);
                transform_vector(&velocity, &vars->vel, &u.turned.matrix);
                size = random_float_between(vars->size_min, vars->size_max);
                spawn_configured_particle(vars, &pos, velocity.f[0], velocity.f[1], velocity.f[2], size,
                                          random_float_between(vars->spin_min, vars->spin_max), vars->color[0],
                                          vars->color[1], vars->color[2], vars->color[3], vars->life, vars->layer,
                                          vars->texture, 255);
            } else {
                u.straight.vel.f[0] = random_float_between(vars->vel.f[0], vars->vel_range[0]) * frame_scale;
                u.straight.vel.f[1] = random_float_between(vars->vel.f[1], vars->vel_range[1]) * frame_scale;
                u.straight.vel.f[2] = random_float_between(vars->vel.f[2], vars->vel_range[2]) * frame_scale;
                if (vars->config.flags & EMITTER_VEL_TURNS) {
                    euler_to_matrix(&u.straight.matrix, &moby->rot);
                    transform_vector(&u.straight.vel, &u.straight.vel, &u.straight.matrix);
                }
                size = random_float_between(vars->size_min, vars->size_max);
                spawn_configured_particle(vars, &pos, u.straight.vel.f[0], u.straight.vel.f[1], u.straight.vel.f[2],
                                          size, random_float_between(vars->spin_min, vars->spin_max), vars->color[0],
                                          vars->color[1], vars->color[2], vars->color[3], vars->life, vars->layer,
                                          vars->texture, 255);
            }
        }
    } else {
        vars->timer--;
    }
}

/* ---- Birdbot (459) ---- */

typedef struct SplashColors {
    unsigned int c[6];
} SplashColors;
extern SplashColors novalis_birdbot_engine_inner_colors;
extern SplashColors novalis_birdbot_engine_outer_colors;
extern float g_frame_time MACRO_ADDR;

/* Three fire particles out of the engine of a birdbot, straight down as it is turned. They also get what the moby moved
   by since `old_pos`.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002b96e0.c, FUN_L01_002e6518. */
void spawn_birdbot_movement_particles(Moby *moby, VecQuad *old_pos) {
    Vec4 old;
    Vec4 vel;
    Vec4 place;
    Vec4 moved;
    SplashColors inner;
    SplashColors outer;
    Vec4 *old_ptr;
    unsigned int *inner_color;
    unsigned int *outer_color;
    float size;
    int i;

    old.q = *old_pos;
    old_ptr = &old;
    for (i = 2; i >= 0; i--) {
        place.q = 0;
        place.f[0] = random_float_between(1.0f, -1.0f) * (g_frame_time * 0.2f);
        place.f[1] = random_float_between(1.0f, -1.0f) * (g_frame_time * 0.2f);
        place.f[2] = random_float_between(0.8f, 1.2f) * (g_frame_time * -7.0f);
        vel.q = place.q;
        inner = novalis_birdbot_engine_inner_colors;
        outer = novalis_birdbot_engine_outer_colors;
        moby_point_position(moby, 1, &place);
        transform_vector_by_basis(&vel, &vel, &moby->rot_row0);
        FastVecSub(&moved, &moby->pos, old_ptr);
        FastVecAdd(&vel, &vel, &moved);
        inner_color = &inner.c[random_integer_below(6)];
        outer_color = &outer.c[random_integer_below(6)];
        size = random_float_between(105000.0f, 157500.0f);
        spawn_growing_particle(&place, &vel, *inner_color, *outer_color, size, scale_ticks(random_int_between(5, 15)));
    }
}

enum BirdbotState {
    BIRDBOT_STARTS = 0,
    BIRDBOT_STANDS = 1, /* turns to its target */
    BIRDBOT_HIDES = 2, /* until the hero comes near, or the ship drops it */
    BIRDBOT_ARRIVES = 3,
    BIRDBOT_5 = 5, /* nothing starts it */
    BIRDBOT_SHOOTS = 6,
    BIRDBOT_RESTS = 7, /* after its shots */
    BIRDBOT_TAKES_OFF = 9,
    BIRDBOT_FLIES = 10,
    BIRDBOT_LANDS = 11,
    BIRDBOT_KNOCKED = 12,
    BIRDBOT_DIES = 14
};

enum BirdbotAnim {
    BIRDBOT_ANIM_STAND = 0,
    BIRDBOT_ANIM_SHOOT = 4,
    BIRDBOT_ANIM_REST = 5,
    BIRDBOT_ANIM_FLY = 8,
    BIRDBOT_ANIM_DIE = 9,
    BIRDBOT_ANIM_LAND = 10,
    BIRDBOT_ANIM_HIT = 11,
    BIRDBOT_ANIM_THROWN = 12,
    BIRDBOT_ANIM_THROWN_FAR = 14
};

/* Its place on a path. */
typedef struct BirdbotPathWalk {
    s32 point; /* 0x00 */
    s8 direction; /* 0x04 1 or -1 */
    u8 pad_05[11];
    LevelPath *path; /* 0x10 */
    s32 path_number; /* 0x14 -1 none */
    u8 pad_18[24];
} BirdbotPathWalk;

typedef struct BirdbotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its hurt_timer is a time: no hit counts while it runs */
    ColorFade hit_flash; /* 0x60 */
    Knockback knock; /* 0x70 */
    MobyWalk walk; /* 0xD0 only fall_speed is used */
    BirdbotPathWalk entry; /* 0x120 the path it comes in on */
    BirdbotPathWalk main; /* 0x150 the points it flies to in the fight */
    Vec4 aim_point; /* 0x180 */
    s32 shot_wait; /* 0x190 frames until it may shoot again */
    f32 turn_velocity; /* 0x194 */
    f32 aim_distance; /* 0x198 */
    u8 pad_19C[4];
    f32 sight_range; /* 0x1A0 twice as much when it is alert */
    s16 shots; /* 0x1A4 */
    s16 next_point; /* 0x1A6 the point it flies to now, on the way to main.point */
    f32 wake_range; /* 0x1A8 */
    s16 one_way; /* 0x1AC it takes the points in their order, and stays at the last one */
    s16 has_stops; /* 0x1AE some points have w 1: it only stops there */
    u8 pad_1B0[4];
    s32 starts_low; /* 0x1B4 0: without an entry path it starts 20 above its first point */
    f32 path_speed; /* 0x1B8 */
    f32 pitch_velocity; /* 0x1BC */
    s32 wake_cuboid; /* 0x1C0 */
    s32 wake_camera; /* 0x1C4 cuboid for a camera that shows how it wakes, -1 none */
    s32 scene_timer; /* 0x1C8 */
    f32 last_frame; /* 0x1CC of its animation */
    Vec4 drop_velocity; /* 0x1D0 set by stationary_ship_update */
    u16 placed_dist; /* 0x1E0 Moby.draw_dist as placed; only written */
    s16 alert_timer; /* 0x1E2 after a hit or a call of the Taunter */
    s32 drop_cuboid; /* 0x1E4 it flies there when the ship drops it, -1 none */
    s32 dropped; /* 0x1E8 set by the ships: wakes it up */
    s16 drop_timer; /* 0x1EC until it comes down less fast */
    s16 stops_at_once; /* 0x1EE it does not slide on when it lands */
    u8 pad_1F0[16];
    Manip head; /* 0x200 the cheat with big heads */
} BirdbotVars;
typedef char birdbot_vars_size[(sizeof(BirdbotVars) == 576) ? 1 : -1];

/*
 * Which point of its path the birdbot should fly to now; true when it is another one than the nearest.
 *
 * It only looks at the nearest point and at its two neighbours. An alert birdbot takes the one that is nearest to its
 * target. Else it takes the one that it sees farthest away from the direction of the target, up to a right angle. A
 * point beyond a right angle counts by its distance: the nearest that is at least 12 away. The points are compared one
 * after the other, so their order counts too. With `one_way` it takes the next stop, and the answer is always true.
 *
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l01/gameplay/entities/002b96e0.c, FUN_L01_002e6790. */
int select_birdbot_path_node(void *birdbot, int *point) {
    Moby *moby = birdbot;
    TargetLock target;
    Vec4 place;
    BirdbotVars *vars;
    BirdbotPathWalk *walk;
    s32 alert;
    s32 prev;
    s32 next;
    s32 best;
    s32 last;
    s32 i;
    f32 dist;
    f32 angle;
    f32 best_dist;
    f32 best_angle;
    f32 range;
    f32 xy_dist;

    vars = (BirdbotVars *)moby->pvars;
    alert = 0;
    walk = &vars->main;
    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    range = alert ? vars->sight_range * 2.0f : vars->sight_range;
    prev = 0;
    next = 0;
    FindNearestTargetMoby(moby, range, &target);
    best_dist = 10000.0f;
    best_angle = 0.0f;
    best = 0;
    if (vars->one_way != 0) {
        do {
            if (*point < walk->path->count - 1) {
                *point = (*point + walk->path->count + walk->direction) % walk->path->count;
            }
            if (*point == walk->path->count - 1) {
                break;
            }
        } while (walk->path->points[*point].w != 1.0f);
        return 1;
    }
    last = 0;
    for (i = 0; i < walk->path->count; i++) {
        if (vars->has_stops == 0 || walk->path->points[i].w == 1.0f) {
            xy_dist = vec_distance_xy(&walk->path->points[i], &moby->pos);
            if (xy_dist < best_dist) {
                prev = last;
                best_dist = xy_dist;
                best = i;
            } else if (last == best) {
                next = i;
            }
            last = i;
        }
    }
    i = best;
    if (i == walk->path->count - 1) {
        next = 0;
    } else if (i == 0) {
        prev = walk->path->count - 1;
    }
    best_dist = 0.0f;
    best = 0;
    if (alert) {
        best_dist = 10000.0f;
    }
    *point = 0;
    for (;;) {
        if (*point == prev || *point == i || *point == next) {
            if (alert) {
                qcopy(&place, &walk->path->points[*point]);
                dist = fast_vec_dist(&target, &place);
                if ((vars->has_stops == 0 || place.f[3] == 1.0f) && dist < best_dist) {
                    best = *point;
                    best_dist = dist;
                }
            } else {
                qcopy(&place, &walk->path->points[*point]);
                angle = FastDiffRots(fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y),
                                     fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y));
                dist = fast_vec_dist(&moby->pos, &place);
                if (vars->has_stops == 0 || place.f[3] == 1.0f) {
                    if (angle < DEG(90)) {
                        if (best_angle < angle) {
                            best = *point;
                            best_dist = dist;
                            best_angle = angle;
                        }
                    } else if ((dist >= 12.0f && (dist < best_dist || best_dist < 12.0f)) ||
                               (dist < 12.0f && best_dist < dist)) {
                        best = *point;
                        best_dist = dist;
                        best_angle = angle;
                    }
                }
            }
        }
        *point = (*point + walk->path->count + walk->direction) % walk->path->count;
        if (*point == 0) {
            *point = best;
            break;
        }
    }
    /* KEPT: the result goes into i. In a variable of its own, or returned at once, the code differs. */
    i = best != i;
    return i;
}
extern float g_frame_time_sq MACRO_ADDR;
extern char *novalis_cuboids MACRO_ADDR;
extern int novalis_letterbox_enabled MACRO_ADDR;
extern float novalis_zero_vec[] MACRO_ADDR;
extern char birdbot_missing_path_format[];

extern float birdbot_projectile_speed_gp SDATA(birdbot_projectile_speed_gp);
extern float birdbot_path_speed_scale_gp SDATA(birdbot_path_speed_scale_gp);
extern float birdbot_take_off_animation_speed_gp SDATA(birdbot_take_off_animation_speed_gp);

extern int truncate_float_to_s32(float);

/* The birdbot hides until the hero comes near or a ship drops it, then it flies to points of its path and shoots at the
   hero from there, four shots at a time. A hit makes it alert for 600 ticks. It has 2 health, and water below it kills
   it. */
void birdbot_update(Moby *moby) {
    BirdbotVars *vars;
    Vec4 old;
    TargetLock target;
    /* Each state uses these three for vectors of its own. */
    Vec4 vec1;
    Vec4 vec2;
    Vec4 vec3;
    int point;
    int sound;
    float damage;
    float push_yaw;
    int alert;
    int has_better_point;
    float frame;
    HitMessage *hit;
    int response;
    float ground;
    float range;

    alert = 0;
    has_better_point = 0;
    vars = (BirdbotVars *)moby->pvars;
    point = vars->main.point;
    frame = get_moby_anim_frame(moby);
    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    apply_big_head_cheat(moby, 2, &vars->head, 2.5f);
    qcopy(&old, &moby->pos);
    if (vars->scene_timer > 0) {
        vars->scene_timer--;
    }
    if (moby->state != BIRDBOT_STARTS) {
        has_better_point = select_birdbot_path_node(moby, &point);
    }
    range = alert ? vars->sight_range * 2.0f : vars->sight_range;
    FindNearestTargetMoby(moby, range, &target);
    hit = MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0);
    response = ComputeHitResponse(moby, hit, &vars->info.health, 0, &sound, &damage, 0, HIT_WEIGHT_OF_TARGET);
    FastDecTimer(&vars->info.hurt_timer);
    if (hit != 0 && vars->info.hurt_timer == 0) {
        /* Away from what hit it; away from the hero when that was the wrench. */
        if (((Moby *)hit->source) != 0) {
            Hero *hero = &g_hero;

            if (((Moby *)hit->source) != ((struct Moby *)hero->items[0].moby)) {
                push_yaw =
                    fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x, moby->pos.y - ((Moby *)hit->source)->pos.y);
            } else {
                push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
            }
        } else {
            Hero *hero = &g_hero;

            push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
        }
        vars->alert_timer = scale_ticks(600);
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        /* What the hit does: it kills, or throws the birdbot in one of two ways. */
        switch (response) {
            case HIT_NOTHING:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
            case HIT_IGNORED:
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                vars->knock.height = 0.3f;
                vars->knock.drag = g_frame_time_sq * 10.0f;
                vars->knock.gravity = g_frame_time_sq * 40.0f;
                vars->knock.speed = square_root(vars->knock.drag * 2.0f * 10.0f);
                vars->knock.rise_speed = g_frame_time * 15.0f;
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                vars->knock.flags = 1;
                vars->knock.unk_3D = 0;
                vec1 = hit->push;
                split_hit_push(&vec1, &push_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, push_yaw, BIRDBOT_ANIM_DIE, scale_ticks(2), 0);
                vars->hit_flash.color[0] = 180;
                moby->state = BIRDBOT_DIES;
                moby->flags &= ~MOBY_IS_TARGET;
                StartColorFade(moby, &vars->hit_flash);
                vars->info.hurt_timer = scale_ticks(60);
                break;
            case HIT_THROWS:
            case HIT_DROPS:
                vars->knock.radius = 512;
                vars->hit_flash.color[0] = 120;
                vars->knock.height = 0.5f;
                vars->knock.gravity = 0.008f;
                vars->knock.speed = square_root(vars->knock.drag * 2.0f * 1.5f);
                vars->knock.flags = 1;
                vars->knock.top_anim_time = 5.0f;
                vars->knock.rise_speed = g_frame_time * 8.5f;
                vars->knock.land_anim_time = 10.0f;
                vars->knock.unk_3D = 0;
                vec1 = hit->push;
                split_hit_push(&vec1, &push_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, push_yaw, BIRDBOT_ANIM_THROWN, 6, 0);
                if (moby->next_seq != BIRDBOT_ANIM_HIT) {
                    MobyBlendAnimation(moby, BIRDBOT_ANIM_HIT, 0, scale_ticks(6));
                }
                moby->state = BIRDBOT_KNOCKED;
                StartColorFade(moby, &vars->hit_flash);
                break;
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
                vars->knock.radius = 512;
                vars->hit_flash.color[0] = 250;
                vars->knock.gravity = 0.008f;
                vars->knock.speed = square_root(vars->knock.drag * 2.0f * 1.5f);
                vars->knock.flags = 1;
                vars->knock.rise_speed = g_frame_time * 5.0f;
                vars->knock.top_anim_time = 7.0f;
                vars->knock.land_anim_time = 13.5f;
                vars->knock.unk_3D = 0;
                vec1 = hit->push;
                split_hit_push(&vec1, &push_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, push_yaw, BIRDBOT_ANIM_THROWN_FAR, 6, 0);
                moby->state = BIRDBOT_KNOCKED;
                StartColorFade(moby, &vars->hit_flash);
                break;
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(600);
    }
    vars->info.taunter = 0;
    FastDecTimer(&vars->alert_timer);
    switch (moby->state) {
        /* Once: goes to the start of its path, or of the one on which it arrives, and hides if that is above the
           ground. */
        case BIRDBOT_STARTS: {
            BirdbotPathWalk *walk;
            int i;
            float max_speed;
            float acceleration;

            walk = &vars->main;
            if (vars->main.path_number == -1) {
                STUB_printf(birdbot_missing_path_format, moby->oclass, (*(short *)&moby->save_id));
                DeleteMoby(moby);
                return;
            }
            vars->main.path = (LevelPath *)novalis_paths[vars->main.path_number];
            walk->point = 0;
            if (vars->entry.path_number >= 0) {
                vars->entry.path = (LevelPath *)novalis_paths[vars->entry.path_number];
                vars->entry.point = 0;
                qcopy(&moby->pos, &vars->entry.path->points[0]);
            } else {
                qcopy(&moby->pos, &vars->main.path->points[0]);
                if (vars->starts_low == 0) {
                    vars->entry.path = 0;
                    moby->pos.z += 20.0f;
                }
            }
            vars->has_stops = 0;
            for (i = 0; i < walk->path->count; i++) {
                if (walk->path->points[i].w == 1.0f) {
                    vars->has_stops = 1;
                }
            }
            moby->flags |= MOBY_IS_TARGET;
            vars->info.wrench_sound = 0;
            (*(long *)&moby->light) = (*(long *)&((struct Moby *)g_hero.moby)->light);
            vars->info.look_range = 8;
            vars->info.look_height = 8;
            MoveCtl_Init(&vars->walk);
            acceleration = g_frame_time_sq * 5.0f;
            max_speed = birdbot_path_speed_scale_gp * g_frame_time;
            vars->walk.turn_accel = 0.03f;
            vars->walk.turn_damping = 0.3f;
            vars->walk.turn_max = 0.25f;
            vars->walk.acceleration = acceleration;
            vars->walk.max_speed = max_speed;
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->info.health = 2.0f;
            vars->info.max_health = truncate_float_to_s32(vars->info.health);
            vars->info.wrench_sound = 0;
            vars->info.weight = 1;
            clear_vector(&vars->info.velocity);
            vars->scene_timer = -1;
            if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(5));
            }
            vars->placed_dist = (*(unsigned short *)&moby->draw_dist);
            if (moby->pos.z - probe_ground_height(&moby->pos, 0, 0.5f) > 0.5f) {
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            moby->state = BIRDBOT_HIDES;
            break;
        }
        /* Turns to the target. Shoots when it looks at the target and nothing is in the way. When it is alert, or
           the target is within 4, it flies to a better point of its path. */
        case BIRDBOT_STANDS: {
            BirdbotPathWalk *walk;
            float distance;
            float to_target;

            walk = &vars->main;
            to_target = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, to_target, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            fast_dec_timer(&vars->shot_wait);
            distance = vec_distance_xy(&moby->pos, &target);
            if ((alert ? distance < vars->sight_range * 2.0f : distance < vars->sight_range) &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 2.0f && moby->visible != 0 &&
                (!alert || has_better_point == 0) && vars->shot_wait == 0 &&
                FastDiffRots(moby->rot.z, fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y)) <
                    DEG(5)) {
                moby_point_position(moby, 0, &vec1);
                vec2 = (*(Vec4 *)&moby->pos);
                vec2.f[2] = vec1.f[2];
                if (coll_line(&vec2, &vec1, 0, moby, 0) == 0) {
                    vars->shots = 0;
                    vars->aim_distance = 4.0f;
                    moby->state = BIRDBOT_SHOOTS;
                    if (moby->next_seq != BIRDBOT_ANIM_SHOOT) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_SHOOT, 0, scale_ticks(6));
                    }
                    vars->shot_wait = 0;
                } else {
                    vars->shot_wait = scale_ticks(60);
                }
            } else if (alert || (vec_distance_xy(&moby->pos, &target) < 4.0f &&
                                 absolute_float(moby->pos.z - target.pos.f[2]) < 6.0f)) {
                if (has_better_point != 0 && fast_vec_dist(&moby->pos, &walk->path->points[point]) > 0.25f) {
                    if (vars->one_way == 0 || walk->point < walk->path->count - 1) {
                        int i;
                        float anim_speed;

                        if (moby->next_seq != BIRDBOT_ANIM_FLY) {
                            MobyBlendAnimation(moby, BIRDBOT_ANIM_FLY, 0, scale_ticks(10));
                        }
                        i = point;
                        anim_speed = birdbot_take_off_animation_speed_gp;
                        walk->point = i;
                        moby->anim_speed = anim_speed;
                        moby->state = BIRDBOT_TAKES_OFF;
                    }
                }
            }
            if (vars->scene_timer == 0 && vars->wake_camera != -1) {
                pose_camera_end(0);
                l01_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                novalis_letterbox_enabled = 0;
                vars->wake_camera = -1;
            }
            break;
        }
        case BIRDBOT_HIDES:
            /* A camera can show how it wakes, for 360 ticks. No birdbot on Novalis has one (data). */
            if (vec_distance_xy(&moby->pos, &target) < vars->wake_range ||
                is_point_in_cuboid(&g_hero.motion.pos, vars->wake_cuboid) != 0 || vars->dropped != 0) {
                if (vars->wake_camera != -1) {
                    char *cuboid;

                    l01_HeroEnterMoveState(HERO_STATE_STAND_STILL_31, 0);
                    cuboid = novalis_cuboids + (vars->wake_camera << 7);
                    pose_camera_start(&((LevelCuboid *)cuboid)->pos, &((LevelCuboid *)cuboid)->rot, 0, 0, 0);
                    novalis_letterbox_enabled = 1;
                    vars->scene_timer = scale_ticks(360);
                }
                moby->collision = (u32)(moby->pclass->collision);
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                if (moby->next_seq != BIRDBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, BIRDBOT_ANIM_FLY, 0, scale_ticks(10));
                }
                moby->state = BIRDBOT_ARRIVES;
            }
            break;
        case BIRDBOT_ARRIVES:
            /* Three ways to come: along its entry path, to the cuboid of the ship, or straight down. */
            if (vars->entry.path != 0) {
                BirdbotPathWalk *walk;
                LevelPath *path;
                int next;
                float to_target;

                walk = &vars->entry;
                next = (walk->point + walk->path->count + walk->direction) % walk->path->count;
                to_target =
                    fast_atan2(walk->path->points[next].x - moby->pos.x, walk->path->points[next].y - moby->pos.y);
                MobySpringTurn((char *)moby, to_target, &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
                path = walk->path;
                qcopy(&vec2, &path->points[next]);
                if (walk->point == path->count - 1) {
                    if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(5));
                    }
                    moby->state = BIRDBOT_STANDS;
                } else {
                    FastVecSub(&vec1, &vec2, &moby->pos);
                    vec_scale_to_length(&vec1, &vec1, g_frame_time * 5.0f);
                    FastVecAdd(&moby->pos, &moby->pos, &vec1);
                    if (fast_vec_dist(&vec2, &moby->pos) < 0.5f) {
                        walk->point = next;
                    }
                }
            } else if (vars->drop_cuboid != -1) {
                char *cuboid;
                float to_target;
                float speed;
                float fall_speed;

                cuboid = (char *)((vars->drop_cuboid << 7) + (int)novalis_cuboids);
                to_target = fast_atan2(((LevelCuboid *)cuboid)->pos.f[0] - moby->pos.x,
                                       ((LevelCuboid *)cuboid)->pos.f[1] - moby->pos.y);
                MobySpringTurn((char *)moby, to_target, &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
                /* It leaves the ship with the speed of the ship, bends towards the cuboid, and ends up between 5 and
                   10 per second. Its fall only slows down after drop_timer. */
                speed = FastVecLength(&vars->drop_velocity);
                fall_speed = vars->drop_velocity.f[2];
                vec_scale_to_length(&vars->drop_velocity, &vars->drop_velocity, speed * 0.95f);
                FastVecSub(&vec2, &((LevelCuboid *)(novalis_cuboids + (vars->drop_cuboid << 7)))->pos, &moby->pos);
                vec_scale_to_length(&vec2, &vec2, speed * 0.05f);
                FastVecAdd(&vars->drop_velocity, &vars->drop_velocity, &vec2);
                if (g_frame_time * 10.0f < speed) {
                    vec_scale_to_length(&vec2, &vars->drop_velocity, -(g_frame_time_sq * 10.0f));
                    FastVecAdd(&vars->drop_velocity, &vars->drop_velocity, &vec2);
                } else if (speed < g_frame_time * 5.0f) {
                    vec_scale_to_length(&vec2, &vars->drop_velocity, g_frame_time_sq * 5.0f);
                    FastVecAdd(&vars->drop_velocity, &vars->drop_velocity, &vec2);
                }
                if (FastDecTimer(&vars->drop_timer) == 0) {
                    vars->drop_velocity.f[2] = fall_speed;
                }
                FastVecAdd(&moby->pos, &moby->pos, &vars->drop_velocity);
                if (fast_vec_dist(&moby->pos, &((LevelCuboid *)(novalis_cuboids + (vars->drop_cuboid << 7)))->pos) <
                    g_frame_time * 10.0f) {
                    if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(5));
                    }
                    moby->state = BIRDBOT_STANDS;
                }
            } else {
                clear_vector(&vec1);
                vec1.f[2] = probe_ground_height(&moby->pos, 0, 0.5f) - moby->pos.z;
                if (vec1.f[2] < -(g_frame_time * 10.0f)) {
                    vec1.f[2] = -(g_frame_time * 10.0f);
                }
                FastVecAdd(&moby->pos, &moby->pos, &vec1);
                if (FastVecLength(&vec1) < g_frame_time) {
                    if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(5));
                    }
                    moby->state = BIRDBOT_STANDS;
                }
            }
            spawn_birdbot_movement_particles(moby, (VecQuad *)&old);
            break;
        case BIRDBOT_SHOOTS:
            /* The shot leaves at frame 14. It flies level, up to 5 degrees beside where the birdbot looks. */
            if (vars->last_frame < 14.0f && frame >= 14.0f) {
                float aim_yaw;
                float yaw;
                float pitch;

                aim_yaw = moby->rot.z;
                moby_point_position(moby, 0, &vec1);
                qcopy(&vars->aim_point, &vec1);
                if (FastDiffRots(fast_atan2(target.pos.f[0] - vec1.f[0], target.pos.f[1] - vec1.f[1]), aim_yaw) <
                    DEG(5)) {
                    aim_yaw = fast_atan2(target.pos.f[0] - vec1.f[0], target.pos.f[1] - vec1.f[1]);
                }
                vars->aim_point.f[0] += FastCos(aim_yaw) * vars->aim_distance;
                vars->aim_point.f[1] += FastSin(aim_yaw) * vars->aim_distance;
                FastVecSub(&vec2, &vars->aim_point, &vec1);
                vec_scale_to_length(&vec2, &vec2, birdbot_projectile_speed_gp * g_frame_time);
                vec2.f[2] += 0.0f;
                vec3 = (*(Vec4 *)&moby->pos);
                vec3.f[2] = vec1.f[2];
                if (coll_line(&vec3, &vec1, 0, moby, 0) == 0) {
                    yaw = fast_atan2(vec2.f[0], vec2.f[1]);
                    pitch = fast_atan2(vector_length_xy(&vec2), vec2.f[2]);
                    spawn_birdbot_projectile(moby, &vec1, &vec2, yaw, pitch,
                                             truncate_float_to_s32(scale_frames(10.0f)));
                    vars->shots++;
                } else {
                    if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(5));
                    }
                    moby->state = BIRDBOT_STANDS;
                    break;
                }
            }
            /* At the start of the animation: go on? */
            if (frame < 2.0f) {
                if (vars->shots >= 4 ||
                    vec_distance_xy(&moby->pos, &target) > (alert ? vars->sight_range * 2.0f : vars->sight_range) ||
                    absolute_float(moby->pos.z - target.pos.f[2]) > 6.0f) {
                    if (moby->next_seq != BIRDBOT_ANIM_REST) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_REST, 5, scale_ticks(10));
                    }
                    moby->anim_speed = 0.5f;
                    moby->state = BIRDBOT_RESTS;
                }
            }
            break;
        /* The pause after the shots. Then it flies to a better point, shoots again, or stands. */
        case BIRDBOT_RESTS: {
            float to_target;

            to_target = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, to_target, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            if (moby->next_seq == BIRDBOT_ANIM_STAND) {
                if (fast_dec_timer(&vars->shot_wait) != 0) {
                    if (moby->next_seq != BIRDBOT_ANIM_REST) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_REST, 0, scale_ticks(15));
                    }
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->anim_speed = 1.0f;
                if ((alert || (vec_distance_xy(&moby->pos, &target) < 8.0f &&
                               absolute_float(moby->pos.z - target.pos.f[2]) < 6.0f)) &&
                    has_better_point != 0 && fast_vec_dist(&moby->pos, &vars->main.path->points[point]) > 0.25f) {
                    vars->main.point = point;
                    if (moby->next_seq != BIRDBOT_ANIM_FLY) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_FLY, 0, scale_ticks(10));
                    }
                    moby->anim_speed = birdbot_take_off_animation_speed_gp;
                    moby->state = BIRDBOT_TAKES_OFF;
                } else {
                    float distance;

                    distance = vec_distance_xy(&moby->pos, &target);
                    if ((alert ? distance < vars->sight_range * 2.0f : distance < vars->sight_range) &&
                        absolute_float(moby->pos.z - target.pos.f[2]) < 2.0f && moby->visible != 0 &&
                        (!alert || has_better_point == 0) && vars->shot_wait == 0 &&
                        FastDiffRots(moby->rot.z, fast_atan2(target.pos.f[0] - moby->pos.x,
                                                             target.pos.f[1] - moby->pos.y)) < DEG(5)) {
                        moby_point_position(moby, 0, &vec1);
                        vec2 = (*(Vec4 *)&moby->pos);
                        vec2.f[2] = vec1.f[2];
                        if (coll_line(&vec2, &vec1, 0, moby, 0) == 0) {
                            vars->shots = 0;
                            vars->aim_distance = 4.0f;
                            moby->state = BIRDBOT_SHOOTS;
                            if (moby->next_seq != BIRDBOT_ANIM_SHOOT) {
                                MobyBlendAnimation(moby, BIRDBOT_ANIM_SHOOT, 0, scale_ticks(6));
                            }
                            vars->shot_wait = 0;
                            break;
                        }
                        vars->shot_wait = scale_ticks(60);
                    }
                    if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(5));
                    }
                    moby->state = BIRDBOT_STANDS;
                }
            }
            break;
        }
        /* One frame, in which the speeds of the flight start at 0. */
        case BIRDBOT_TAKES_OFF:
            moby->anim_speed = 1.0f;
            vars->path_speed = 0.0f;
            vars->pitch_velocity = 0.0f;
            moby->state = BIRDBOT_FLIES;
            spawn_birdbot_movement_particles(moby, (VecQuad *)&old);
            break;
        /* Flies to the point it chose, until it is within 0.25 of it. */
        case BIRDBOT_FLIES: {
            BirdbotPathWalk *walk;
            float above;

            walk = &vars->main;
            /* With stops it flies along the points in between, else straight to the goal. */
            if (vars->has_stops != 0) {
                int i;
                int best;
                float best_distance;

                best_distance = 1e11f;
                best = 0;
                for (i = 0; i < walk->path->count; i++) {
                    float distance;

                    distance = fast_vec_dist(&walk->path->points[i], &moby->pos);
                    if (distance < best_distance) {
                        best_distance = distance;
                        best = i;
                    }
                }
                vars->next_point = walk->point < best ? best - 1 : best < walk->point ? best + 1 : walk->point;
            } else {
                vars->next_point = walk->point;
            }
            qcopy(&vec1, &walk->path->points[vars->next_point]);
            above = 0.8f;
            vec1.f[2] += above;
            MobySpringTurn((char *)moby, fast_atan2(vec1.f[0] - moby->pos.x, vec1.f[1] - moby->pos.y),
                           &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                           g_frame_time * DEG(360));
            if (FastDiffRots(moby->rot.z, fast_atan2(vec1.f[0] - moby->pos.x, vec1.f[1] - moby->pos.y)) < DEG(45)) {
                if (vars->path_speed < birdbot_path_speed_scale_gp * g_frame_time) {
                    vars->path_speed = vars->path_speed + birdbot_path_speed_scale_gp * g_frame_time_sq;
                }
                BuildSphericalOffset(&vec2, vars->path_speed, moby->rot.z,
                                     fast_atan2(vec_distance_xy(&moby->pos, &vec1), vec1.f[2] - moby->pos.z));
                FastVecAdd(&moby->pos, &moby->pos, &vec2);
                moby->rot.y =
                    SpringTurn(moby->rot.y, vars->path_speed / (birdbot_path_speed_scale_gp * g_frame_time) * DEG(30),
                               &vars->pitch_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                               g_frame_time * DEG(270));
            }
            qcopy(&vec1, &walk->path->points[walk->point]);
            vec1.f[2] += above;
            if (fast_vec_dist(&moby->pos, &vec1) < 0.25f) {
                moby->state = BIRDBOT_LANDS;
            }
            spawn_birdbot_movement_particles(moby, (VecQuad *)&old);
            break;
        }
        /* Slows down, turns to the target and lands. Then it stands. */
        case BIRDBOT_LANDS:
            if (vars->path_speed > 0.0f && vars->stops_at_once == 0) {
                vars->path_speed -= birdbot_path_speed_scale_gp * 3.0f * g_frame_time_sq;
                vec1.f[0] = FastCos(moby->rot.z) * vars->path_speed;
                vec1.f[1] = FastSin(moby->rot.z) * vars->path_speed;
                vec1.f[2] = 0.0f;
                FastVecAdd(&moby->pos, &moby->pos, &vec1);
                /* It leans forward up to 30 degrees at full speed. */
                moby->rot.y =
                    SpringTurn(moby->rot.y, vars->path_speed / (birdbot_path_speed_scale_gp * g_frame_time) * DEG(30),
                               &vars->pitch_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                               g_frame_time * DEG(360));
            } else {
                float to_target;
                float full_speed;

                to_target = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
                MobySpringTurn((char *)moby, to_target, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
                full_speed = birdbot_path_speed_scale_gp * g_frame_time;
                vars->path_speed = 0.0f;
                moby->rot.y =
                    SpringTurn(moby->rot.y, vars->path_speed / full_speed * DEG(30), &vars->pitch_velocity,
                               g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
            }
            if (moby->next_seq != BIRDBOT_ANIM_LAND && vars->path_speed <= 0.0f &&
                FastDiffRots(moby->rot.z, fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y)) <
                    DEG(2)) {
                vars->path_speed = 0.0f;
                if (moby->next_seq != BIRDBOT_ANIM_LAND) {
                    MobyBlendAnimation(moby, BIRDBOT_ANIM_LAND, 0, scale_ticks(3));
                }
            } else if (moby->seq == BIRDBOT_ANIM_LAND && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(6));
                }
                moby->state = BIRDBOT_STANDS;
            }
            spawn_birdbot_movement_particles(moby, (VecQuad *)&old);
            break;
        /* Thrown by a hit. When that is over it flies back to a point of its path, or stands when it is at one.
           Outside of the level it blows up. */
        case BIRDBOT_KNOCKED:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_ANIM_ENDED) {
                if (fast_vec_dist(&moby->pos, &vars->main.path->points[point]) > 0.25f) {
                    int i;
                    float anim_speed;

                    if (moby->next_seq != BIRDBOT_ANIM_FLY) {
                        MobyBlendAnimation(moby, BIRDBOT_ANIM_FLY, 0, scale_ticks(10));
                    }
                    i = point;
                    anim_speed = birdbot_take_off_animation_speed_gp;
                    vars->main.point = i;
                    moby->anim_speed = anim_speed;
                    moby->state = BIRDBOT_TAKES_OFF;
                    return;
                }
                if (moby->next_seq != BIRDBOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BIRDBOT_ANIM_STAND, 0, scale_ticks(6));
                }
                moby->state = BIRDBOT_STANDS;
            }
            if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
                moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
                spawn_explosion(moby, &vars->info.velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 4,
                                15.0f, 1, 1, -1, 0);
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* Thrown by the hit that killed it. It blows up into four pieces when it touches something or leaves the
           level. */
        case BIRDBOT_DIES:
            moby->flags &= ~MOBY_IS_TARGET;
            if ((step_moby_motion(moby, &vars->knock) & (KNOCK_TOUCHES | 4)) || moby->pos.x < 2.0f ||
                moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f || moby->pos.z < 2.0f ||
                moby->pos.z > 1021.0f) {
                spawn_explosion(moby, &vars->info.velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 4,
                                15.0f, 1, 1, -1, 0);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1736, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1737, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1738, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1770, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    StepColorFade(moby, &vars->hit_flash);
    vars->last_frame = frame;
    /* Standing, it falls to the ground. */
    if (moby->state == BIRDBOT_STANDS || moby->state == BIRDBOT_5 || moby->state == BIRDBOT_SHOOTS ||
        moby->state == BIRDBOT_RESTS || moby->state == BIRDBOT_LANDS) {
        vars->walk.fall_speed += g_frame_time_sq * 9.8f;
        moby->pos.z -= vars->walk.fall_speed - 2.0f;
        ground = probe_ground_height(&moby->pos, 0, 0.5f);
        moby->pos.z -= 2.0f;
        if (moby->pos.z < ground) {
            moby->pos.z = ground;
            vars->walk.fall_speed = 0.0f;
        }
    } else {
        ground = probe_ground_height(&moby->pos, 0, 0.5f);
    }
    set_moby_height_range_around((char *)moby, ground);
    /* Water less than 1 below it kills it. */
    if (CollType() == GROUND_WATER && moby->pos.z < ground + 1.0f) {
        spawn_explosion(moby, &vars->info.velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 4, 15.0f,
                        1, 1, -1, 0);
        SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1736, (float *)&moby->pos, &moby->rot, 0, 0, 0.0f,
                           novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
        SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1737, (float *)&moby->pos, &moby->rot, 0, 0, 0.0f,
                           novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
        SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1738, (float *)&moby->pos, &moby->rot, 0, 0, 0.0f,
                           novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
        SpawnBreakFragment((char *)moby, MOBY_CLASS_BIRDBOT_PIECE_1770, (float *)&moby->pos, &moby->rot, 0, 0, 0.0f,
                           novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
        SetDeathBits(moby, 0, -1);
        DeleteMoby(moby);
    }
}

/* ---- Peckbot (577) ---- */

enum PeckbotState {
    PECKBOT_STARTS = 0,
    PECKBOT_STANDS = 1,
    PECKBOT_NOTICES = 2, /* it saw the target */
    PECKBOT_CHASES = 3,
    PECKBOT_PECKS = 4,
    PECKBOT_GOES_HOME = 5,
    PECKBOT_KNOCKED = 6,
    PECKBOT_CARRIED = 7, /* by the Suck Cannon */
    PECKBOT_WAITS_LOW = 8, /* as STANDS, then it rises by 1 (nothing starts it) */
    PECKBOT_WAITS_TO_JUMP = 10, /* away from its home; nothing starts it */
    PECKBOT_JUMPS = 11, /* to its home, only from WAITS_TO_JUMP */
    PECKBOT_BLOCKED = 12,
    PECKBOT_FOLLOWS = 13, /* nothing starts it */
    PECKBOT_HOVERS = 14,
    PECKBOT_DRIFTS = 15, /* to another place in the air */
    PECKBOT_FLIES_UP = 16,
    PECKBOT_COMES_DOWN = 17,
    PECKBOT_DIES = 99
};

enum PeckbotAnim {
    PECKBOT_ANIM_FLY = 0,
    PECKBOT_ANIM_TOUCH_DOWN = 1,
    PECKBOT_ANIM_RUN = 2,
    PECKBOT_ANIM_PECK = 3,
    PECKBOT_ANIM_STAND = 4,
    PECKBOT_ANIM_LOOK = 5,
    PECKBOT_ANIM_THROWN = 6,
    PECKBOT_ANIM_DIE = 7
};

/* Moby.command, as one of a group tells it to the others (set_group_command) */
#define PECKBOT_COMMAND_CHASE 1
#define PECKBOT_COMMAND_JUMP 2

typedef struct PeckbotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its hurt_timer is a time in which the Pyrocitor and the Tesla Claw do nothing to it */
    SuckRecord suck; /* 0x60 */
    ColorFade hit_flash; /* 0x110 */
    Knockback knock; /* 0x120 */
    MobyWalk walk; /* 0x180 */
    Vec4 home; /* 0x1D0 where it was placed */
    Vec4 hover_goal; /* 0x1E0 */
    f32 turn_velocity; /* 0x1F0 */
    f32 zigzag_yaw; /* 0x1F4 how far it runs beside the direction of the target now */
    f32 zigzag_angle; /* 0x1F8 degrees */
    f32 sight_range; /* 0x1FC */
    f32 unk_200; /* 0x200 20 in the data, not read */
    f32 speed; /* 0x204 per second */
    s16 unk_208; /* 0x208 counts down from 0; nothing uses it */
    s16 on_ground; /* 0x20A 0: it starts in the air, and flies up again when the target is gone */
    s32 hover_timer; /* 0x20C until it drifts */
    s32 zigzag_timer; /* 0x210 until it changes sides */
    s16 taunt_timer; /* 0x214 it sees farther after the call of the Taunter */
    s16 leader_range; /* 0x216 */
    Moby *leader; /* 0x218 for PECKBOT_FOLLOWS */
    s32 path; /* 0x21C the points it can walk on, -1 none */
    s32 unk_220[2]; /* 0x220 1 and 1 in the level; nothing reads them */
    s32 rest_timer; /* 0x228 it stays in the air until this ends */
    u8 pad_22C[4];
    Manip head; /* 0x230 the cheat with big heads */
} PeckbotVars;
typedef char peckbot_vars_size[(sizeof(PeckbotVars) == 624) ? 1 : -1];

extern int novalis_game_mode MACRO_ADDR;
extern Moby *novalis_updated_mobys MACRO_ADDR;
extern int novalis_peckbot_explosion_slots[] MACRO_ADDR;
extern float peckbot_nonfatal_knockback_vertical_speed_gp SDATA(peckbot_nonfatal_knockback_vertical_speed_gp);
extern float peckbot_nonfatal_knockback_horizontal_speed_gp SDATA(peckbot_nonfatal_knockback_horizontal_speed_gp);
extern float peckbot_home_jump_speed SDATA(peckbot_home_jump_speed);
extern float peckbot_home_jump_gravity SDATA(peckbot_home_jump_gravity);
extern short novalis_peckbot_suck_anims;

/* The peckbot stands, or hovers 6 above the ground, until the target is near; then it tells its group, runs at the
   target in a zigzag and pecks. It goes home when the target is far away, and flies up from water and when it is stuck
   too far away. One hit kills it. While the Suck Cannon carries it, CarriedMobyUpdate moves it. */
void peckbot_update(Moby *moby) {
    PeckbotVars *vars;
    Vec4 old;
    TargetLock target;
    /* Each state uses these three for vectors of its own. */
    Vec4 vec1;
    Vec4 vec2;
    Vec4 vec3;
    int result;
    float damage;
    float push_yaw;
    float time;
    HitMessage *hit;
    void *target_moby;

    vars = (PeckbotVars *)moby->pvars;
    apply_big_head_cheat(moby, 0, &vars->head, 1.5f);
    /* Hidden while a scene plays. */
    if (novalis_game_mode == GAME_MODE_CUTSCENE) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    moby->collision = moby->pclass->collision;
    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    FindNearestTargetMoby(moby, vars->sight_range + 4.0f, &target);
    target_moby = target.moby;
    qcopy(&old, &moby->pos);
    if (vars->info.taunter != 0) {
        vars->taunt_timer = scale_ticks(240);
    }
    vars->info.taunter = 0;
    FastDecTimer(&vars->unk_208);
    if (FastDecTimer(&vars->taunt_timer) != 0) {
        vars->sight_range = 12.0f;
    } else {
        vars->sight_range = 24.0f;
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info.health, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    FastDecTimer(&vars->info.hurt_timer);
    /* A new hit counts 15 ticks after the last one. */
    if (vars->info.hurt_timer < scale_ticks(45) && hit != 0 && moby->state != PECKBOT_DIES) {
        if ((*(unsigned short *)&((Moby *)hit->source)->oclass) >= MOBY_CLASS_PYROCITOR &&
            (*(unsigned short *)&((Moby *)hit->source)->oclass) <= MOBY_CLASS_TESLA_CLAW &&
            vars->info.hurt_timer != 0) {
            hit->damage = 0.0f;
        }
        if (moby->group != MOBY_NO_GROUP) {
            set_group_command(moby->group, PECKBOT_COMMAND_CHASE);
        }
        if (hit->damage != 0.0f) {
            push_yaw = fast_atan2(moby->pos.x - target.pos.f[0], moby->pos.y - target.pos.f[1]);
            vars->info.health -= hit->damage;
            vars->knock.gravity = 0.008f;
            vars->knock.drag = 0.0005f;
            vars->knock.speed = peckbot_nonfatal_knockback_horizontal_speed_gp * g_frame_time;
            vars->knock.rise_speed = peckbot_nonfatal_knockback_vertical_speed_gp * g_frame_time;
            vars->knock.flags = 9;
            vars->knock.unk_3D = 0;
            if (vars->info.health <= 0.0f) {
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.speed = g_frame_time * 11.0f;
                vars->knock.rise_speed = g_frame_time * 11.0f;
                vec1 = hit->push;
                split_hit_push(&vec1, &push_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, push_yaw, PECKBOT_ANIM_DIE, 1, 0);
                vars->knock.top_anim_time = 11.0f;
                vars->knock.land_anim_time = 18.0f;
                moby->state = PECKBOT_DIES;
                vars->hit_flash.color[0] = 120;
                StartColorFade(moby, &vars->hit_flash);
                SetDeathBits(moby, 0, -1);
            } else {
                vec1 = hit->push;
                split_hit_push(&vec1, &push_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, push_yaw, PECKBOT_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                moby->state = PECKBOT_KNOCKED;
                vars->hit_flash.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->hit_flash);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    switch (moby->state) {
        /* Once: its home is where the level puts it. It stands there, or hovers 6 above it. */
        case PECKBOT_STARTS:
            qcopy(&vars->home, &moby->pos);
            vars->info.wrench_sound = 0;
            if (vars->on_ground != 0) {
                moby->state = PECKBOT_STANDS;
                if (moby->next_seq != PECKBOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_STAND, 0, 0);
                }
            } else {
                moby->state = PECKBOT_HOVERS;
                moby->pos.z += 6.0f;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, 0);
                }
            }
            vars->taunt_timer = 0;
            vars->unk_208 = 0;
            vars->info.health = 1.0f;
            vars->info.max_health = 1;
            vars->info.look_range = 8;
            vars->info.look_height = 4;
            MoveCtl_Init(&vars->walk);
            vars->walk.radius = 909;
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.max_speed = vars->speed * g_frame_time;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            vars->suck.anims = &novalis_peckbot_suck_anims;
            break;
        case PECKBOT_HOVERS:
            /* It comes down when it sees the target or when its group does, else it drifts from time to time. */
            FastVecSub(&vec1, &target, &moby->pos);
            if (fast_dec_timer(&vars->rest_timer) != 0 && FastVecLength(&vec1) < vars->sight_range + 4.0f &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f && random_integer_below(19) == 0) {
                moby->state = PECKBOT_COMES_DOWN;
            } else if (vars->rest_timer == 0 && moby->command == PECKBOT_COMMAND_CHASE &&
                       random_integer_below(19) == 0) {
                if (random_integer_below(0x100) & 1) {
                    vars->zigzag_angle = -vars->zigzag_angle;
                }
                vars->zigzag_yaw = vars->zigzag_angle * DEG_TO_RAD;
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                moby->state = PECKBOT_COMES_DOWN;
                clear_vector(&vars->info.velocity);
                moby->command = 0;
            } else if (fast_dec_timer(&vars->hover_timer) != 0) {
                float far;
                float yaw;

                vars->hover_timer = scale_ticks(120);
                far = random_float_between(0.0f, 3.0f);
                yaw = random_angle_radians();
                vec2.f[0] = FastCos(yaw) * far;
                vec2.f[1] = FastSin(yaw) * far;
                vec2.f[2] = 0.0f;
                vec2.f[2] = random_float_between(5.0f, 7.0f);
                FastVecAdd(&vars->hover_goal, &vec2, &vars->home);
                moby->state = PECKBOT_DRIFTS;
            }
            break;
        /* Flies to hover_goal at up to 4 a second. Hovers again when it is there or meets something. */
        case PECKBOT_DRIFTS: {
            float yaw;

            yaw = fast_atan2(vars->hover_goal.f[0] - moby->pos.x, vars->hover_goal.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            FastVecSub(&vars->info.velocity, &vars->hover_goal, &moby->pos);
            ClampVectorLength(&vars->info.velocity, g_frame_time * 4.0f);
            FastVecAdd(&vec1, &vars->info.velocity, &moby->pos);
            if (coll_sphere(&vec1, 0.4f, 0, moby) != 0) {
                clear_vector(&vars->info.velocity);
                moby->state = PECKBOT_HOVERS;
            } else {
                qcopy(&moby->pos, &vec1);
            }
            if (FastVecLength(&vars->info.velocity) == 0.0f) {
                moby->state = PECKBOT_HOVERS;
            }
            break;
        }
        /* Flies down, and starts the chase on the ground. */
        case PECKBOT_COMES_DOWN: {
            float ground;

            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            ApproachValue(&vars->info.velocity.z, -(g_frame_time * 8.0f), g_frame_time_sq * 10.8f);
            moby->pos.z += vars->info.velocity.z;
            if (moby->next_seq != PECKBOT_ANIM_TOUCH_DOWN &&
                moby->pos.z - ground <= g_frame_time * 8.0f * scale_frames(45.0f) &&
                moby->next_seq != PECKBOT_ANIM_TOUCH_DOWN) {
                MobyBlendAnimation(moby, PECKBOT_ANIM_TOUCH_DOWN, 0, scale_ticks(5));
            }
            if (moby->pos.z <= ground) {
                moby->pos.z = ground;
                if (random_integer_below(0x100) & 1) {
                    vars->zigzag_angle = -vars->zigzag_angle;
                }
                vars->zigzag_yaw = vars->zigzag_angle * DEG_TO_RAD;
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                moby->state = PECKBOT_CHASES;
                clear_vector(&vars->info.velocity);
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
            }
            break;
        }
        /* Flies up to 6 above the ground, then hovers, for at least 180 ticks. */
        case PECKBOT_FLIES_UP: {
            float ground;

            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            ApproachValue(&vars->info.velocity.z, g_frame_time * 8.0f, g_frame_time_sq * 10.8f);
            moby->pos.z += vars->info.velocity.z;
            if (ground + 6.0f <= moby->pos.z) {
                moby->pos.z = ground + 6.0f;
                moby->state = PECKBOT_HOVERS;
                vars->rest_timer = scale_ticks(180);
                clear_vector(&vars->info.velocity);
            }
            break;
        }
        /* On the ground. Notices a target that is near, joins the chase of its group, or flies up again when the
           target is far away; one that belongs on the ground stays there. */
        case PECKBOT_STANDS:
            FastVecSub(&vec1, &target, &moby->pos);
            if (FastVecLength(&vec1) < vars->sight_range + 4.0f &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f && random_integer_below(19) == 0) {
                moby->state = PECKBOT_NOTICES;
                if (moby->next_seq != PECKBOT_ANIM_LOOK) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_LOOK, 0, scale_ticks(3));
                }
            } else if (moby->command == PECKBOT_COMMAND_CHASE && random_integer_below(19) == 0) {
                if (random_integer_below(0x100) & 1) {
                    vars->zigzag_angle = -vars->zigzag_angle;
                }
                vars->zigzag_yaw = vars->zigzag_angle * DEG_TO_RAD;
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
                moby->command = 0;
            } else if (FastVecLength(&vec1) > vars->sight_range + 6.0f && vars->on_ground == 0) {
                moby->state = PECKBOT_FLIES_UP;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            break;
        /* Waits until a target is near. That has to come closer than in PECKBOT_STANDS. */
        case PECKBOT_WAITS_LOW:
            FastVecSub(&vec1, &target, &moby->pos);
            if (FastVecLength(&vec1) < vars->sight_range - 4.0f &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f && random_integer_below(19) == 0) {
                moby->state = PECKBOT_NOTICES;
                moby->pos.z += 1.0f;
                if (moby->next_seq != PECKBOT_ANIM_LOOK) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_LOOK, 0, scale_ticks(3));
                }
            }
            break;
        /* Turns to its home, and jumps there when the target is near that home or the group jumps. */
        case PECKBOT_WAITS_TO_JUMP: {
            float yaw;

            yaw = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            FastVecSub(&vec1, &target, &vars->home);
            if ((FastVecLength(&vec1) < vars->sight_range &&
                 absolute_float(vars->home.f[2] - target.pos.f[2]) < 8.0f) ||
                moby->command == PECKBOT_COMMAND_JUMP) {
                if (moby->group != MOBY_NO_GROUP) {
                    set_group_command(moby->group, PECKBOT_COMMAND_JUMP);
                }
                if (moby->next_seq != PECKBOT_ANIM_THROWN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_THROWN, 0, scale_ticks(3));
                }
                vars->knock.drag = 0.0f;
                vars->knock.gravity = peckbot_home_jump_gravity;
                vars->knock.speed = peckbot_home_jump_speed * g_frame_time;
                vars->knock.rise_speed = get_jump_rise_speed(
                    &moby->pos, &vars->home, &time, peckbot_home_jump_speed * g_frame_time, -peckbot_home_jump_gravity);
                vars->knock.flags = KNOCK_NO_TURN | 8 | 1; /* what 8 and 1 do is not known */
                vars->knock.unk_3D = 0;
                InitKnockback(moby, &vars->knock, moby->rot.z, PECKBOT_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                moby->state = PECKBOT_JUMPS;
            }
            break;
        }
        /* In the air. It chases when it lands, and is removed when it falls below 5. */
        case PECKBOT_JUMPS:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                moby->state = PECKBOT_CHASES;
                if (random_integer_below(0x100) & 1) {
                    vars->zigzag_angle = -vars->zigzag_angle;
                }
                vars->zigzag_yaw = vars->zigzag_angle * DEG_TO_RAD;
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 8, scale_ticks(3));
                }
                return;
            } else if (moby->pos.z < 5.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* After a short time by chance it tells its group and chases. The yaw it turns to is the one away from the
           target. */
        case PECKBOT_NOTICES: {
            float yaw;

            yaw = fast_atan2(moby->pos.x - target.pos.f[0], moby->pos.y - target.pos.f[1]);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            FastVecSub(&vec1, &target, &moby->pos);
            if (FastVecLength(&vec1) < vars->sight_range && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                if (moby->group != MOBY_NO_GROUP) {
                    set_group_command(moby->group, PECKBOT_COMMAND_CHASE);
                }
                if (random_integer_below(0x100) & 1) {
                    vars->zigzag_angle = -vars->zigzag_angle;
                }
                vars->zigzag_yaw = vars->zigzag_angle * DEG_TO_RAD;
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
                moby->command = 0;
            } else if (moby->command == PECKBOT_COMMAND_CHASE && random_integer_below(19) == 0) {
                if (random_integer_below(0x100) & 1) {
                    vars->zigzag_angle = -vars->zigzag_angle;
                }
                vars->zigzag_yaw = vars->zigzag_angle * DEG_TO_RAD;
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
                moby->command = 0;
            } else if (FastVecLength(&vec1) > vars->sight_range + 6.0f && vars->on_ground == 0) {
                moby->state = PECKBOT_FLIES_UP;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            if (moby->next_seq == PECKBOT_ANIM_LOOK && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, PECKBOT_ANIM_STAND, 0, scale_ticks(3));
            }
            break;
        }
        /* Runs at the target, or along its path to it. Pecks within 1.5; goes home when the target is far from the
           home and the group does not chase. */
        case PECKBOT_CHASES: {
            /* zigzag_yaw changes its sign every 30 to 90 ticks. `slope` is how steep the way to the target is. */
            float slope;
            int walked;
            float yaw;

            slope = absolute_float(moby->pos.z - target.pos.f[2]);
            slope = slope / vec_distance_xy(&moby->pos, &target);
            if (vars->path != -1) {
                select_list_point_toward_target(moby, novalis_paths[vars->path], &target, &vec2);
            } else {
                qcopy(&vec2, &target);
            }
            yaw = fast_atan2(vec2.f[0] - moby->pos.x, vec2.f[1] - moby->pos.y) + vars->zigzag_yaw;
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            vec1.f[0] = FastCos(moby->rot.z) * 2.0f;
            vec1.f[1] = FastSin(moby->rot.z) * 2.0f;
            vec1.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &vec1, &vec2, 1.0f);
            if (fast_dec_timer(&vars->zigzag_timer) != 0) {
                vars->zigzag_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                vars->zigzag_yaw = -vars->zigzag_yaw;
            }
            FastVecSub(&vec3, &target, &vars->home);
            if (vec_distance_xy(&moby->pos, &target) < 1.5f && !(walked & WALK_BLOCKED)) {
                moby->state = PECKBOT_PECKS;
                if (moby->next_seq != PECKBOT_ANIM_PECK) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_PECK, 0, scale_ticks(3));
                }
            } else if (slope > 1.0f || (walked & WALK_BLOCKED)) {
                moby->pos.x = old.f[0];
                moby->pos.y = old.f[1];
                moby->state = PECKBOT_BLOCKED;
                if (moby->next_seq != PECKBOT_ANIM_LOOK) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_LOOK, 0, scale_ticks(3));
                }
            } else if (FastVecLength(&vec3) < vars->sight_range + 4.0f &&
                       absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f) {
                if (moby->group != MOBY_NO_GROUP) {
                    set_group_command(moby->group, PECKBOT_COMMAND_CHASE);
                }
            } else if (moby->command != PECKBOT_COMMAND_CHASE) {
                moby->state = PECKBOT_GOES_HOME;
            }
            probe_ground_height(&moby->pos, 0, 0.5f);
            if (CollType() == GROUND_WATER || CollType() == GROUND_SLIPPERY) {
                moby->state = PECKBOT_FLIES_UP;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            moby->command = 0;
            break;
        }
        /* Pecks until the target is more than 1.5 away, then chases again. */
        case PECKBOT_PECKS: {
            float yaw;
            float ground;

            yaw = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            /* The peck hits at frame 13, for 1. */
            if (moby->seq == moby->next_seq && get_moby_anim_frame(moby) == 13.0f &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 0.5f && vec_distance_xy(&moby->pos, &target) < 2.0f &&
                FastDiffRots(fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y), moby->rot.z) <
                    DEG(15)) {
                vec1.f[0] = FastCos(moby->rot.z) * 0.2f;
                vec1.f[1] = FastSin(moby->rot.z) * 0.2f;
                vec1.f[2] = 0.0f;
                qcopy(&vec2, &target);
                vec2.f[2] += 0.75f;
                if (target_moby != 0) {
                    PostHitMessage(target_moby, (int)moby, HIT_HURTS_HERO, &vec2, &vec1, 1.0f);
                }
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && vec_distance_xy(&moby->pos, &target) > 1.5f) {
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
            }
            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            vars->walk.fall_speed -= g_frame_time_sq * 9.8f;
            moby->pos.z += vars->walk.fall_speed;
            if (moby->pos.z < ground) {
                vars->walk.fall_speed = 0.0f;
                moby->pos.z = ground;
            }
            break;
        }
        /* Runs home and stands there. Chases again when the target comes near the home, or when the group does. */
        case PECKBOT_GOES_HOME: {
            int walked;
            float yaw;

            if (vars->path != -1) {
                select_list_point_toward_target(moby, novalis_paths[vars->path], &vars->home, &vec2);
            } else {
                qcopy(&vec2, &vars->home);
            }
            yaw = fast_atan2(vec2.f[0] - moby->pos.x, vec2.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            vec1.f[0] = FastCos(moby->rot.z) * 2.0f;
            vec1.f[1] = FastSin(moby->rot.z) * 2.0f;
            vec1.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &vec1, &vec2, 1.0f);
            if (vec_distance_xy(&moby->pos, &vars->home) < 2.0f) {
                moby->state = PECKBOT_STANDS;
                if (moby->next_seq != PECKBOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_STAND, 0, scale_ticks(3));
                }
            }
            FastVecSub(&vec3, &target, &vars->home);
            if (FastVecLength(&vec3) < vars->sight_range) {
                if (moby->group != MOBY_NO_GROUP) {
                    set_group_command(moby->group, PECKBOT_COMMAND_CHASE);
                }
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
            } else if (moby->command == PECKBOT_COMMAND_CHASE) {
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
            } else if (walked & WALK_BLOCKED) {
                moby->pos.x = old.f[0];
                moby->pos.y = old.f[1];
                moby->state = PECKBOT_BLOCKED;
                if (moby->next_seq != PECKBOT_ANIM_LOOK) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_LOOK, 0, scale_ticks(3));
                }
            }
            probe_ground_height(&moby->pos, 0, 0.5f);
            if (CollType() == GROUND_WATER || CollType() == GROUND_SLIPPERY) {
                moby->state = PECKBOT_FLIES_UP;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            moby->command = 0;
            break;
        }
        /* Thrown by a hit that did not kill. Chases when it lands. */
        case PECKBOT_KNOCKED:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                moby->state = PECKBOT_CHASES;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
                return;
            } else if (moby->pos.z < 5.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* The Suck Cannon has it. When that is over it hovers. */
        case PECKBOT_CARRIED:
            if (CarriedMobyUpdate(moby, &vars->knock) != 0) {
                moby->state = PECKBOT_HOVERS;
                vars->rest_timer = scale_ticks(180);
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, 0);
                }
                vars->suck.state = SUCK_FREE;
            }
            break;
        /* Thrown by the hit that killed it, then it blows up into three pieces. */
        case PECKBOT_DIES: {
            int ticks;

            moby->flags &= ~MOBY_IS_TARGET;
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST)) {
                clear_vector(&vec1);
                ticks = (int)((float)scale_ticks(1) * 60.0f);
                if (reserve_expired_frame_slot(novalis_peckbot_explosion_slots, 3, ticks) >= 0) {
                    spawn_small_explosion(moby, &moby->pos, 4, 0.5f, 13.0f);
                }
                SpawnBreakFragment((char *)moby, MOBY_CLASS_PECKBOT_PIECE_1747, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_PECKBOT_PIECE_1748, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_PECKBOT_PIECE_1749, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                DeleteMoby(moby);
                return;
            } else if (moby->pos.z < 0.0f) {
                SpawnBreakFragment((char *)moby, MOBY_CLASS_PECKBOT_PIECE_1747, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_PECKBOT_PIECE_1748, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                SpawnBreakFragment((char *)moby, MOBY_CLASS_PECKBOT_PIECE_1749, (float *)&moby->pos, &moby->rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                DeleteMoby(moby);
                return;
            }
            break;
        }
        case PECKBOT_BLOCKED: {
            /* It tries the way home until it is free, and looks around. */
            float slope;
            int walked;
            float yaw;

            slope = absolute_float(moby->pos.z - target.pos.f[2]);
            slope = slope / vec_distance_xy(&moby->pos, &target);
            if (vars->path != -1) {
                select_list_point_toward_target(moby, novalis_paths[vars->path], &vars->home, &vec2);
            } else {
                qcopy(&vec2, &vars->home);
            }
            yaw = fast_atan2(vec2.f[0] - moby->pos.x, vec2.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            vec1.f[0] = FastCos(moby->rot.z) * 2.0f;
            vec1.f[1] = FastSin(moby->rot.z) * 2.0f;
            vec1.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &vec1, &vec2, 1.0f);
            FastVecSub(&vec3, &target, &vars->home);
            if (vec_distance_xy(&moby->pos, &target) < 1.5f && slope <= 1.0f) {
                moby->state = PECKBOT_PECKS;
                if (moby->next_seq != PECKBOT_ANIM_PECK) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_PECK, 0, scale_ticks(3));
                }
            } else if (slope <= 1.0f && !(walked & WALK_BLOCKED)) {
                moby->state = PECKBOT_GOES_HOME;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
            } else if (vec_distance_xy(&moby->pos, &target) > vars->sight_range + 6.0f) {
                moby->state = PECKBOT_FLIES_UP;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, scale_ticks(3));
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                int anim;

                anim = PECKBOT_ANIM_LOOK;
                random_integer_below(4); /* the result is not used */
                if (random_integer_below(4) != 0) {
                    anim = PECKBOT_ANIM_STAND;
                }
                MobyBlendAnimation(moby, anim, 0, scale_ticks(3));
            }
            probe_ground_height(&moby->pos, 0, 0.5f);
            if (CollType() == GROUND_WATER || CollType() == GROUND_SLIPPERY) {
                moby->state = PECKBOT_FLIES_UP;
                if (moby->next_seq != PECKBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            moby->command = 0;
            break;
        }
        case PECKBOT_FOLLOWS: {
            /* Runs straight on and turns away from the others, until it is too far from its leader. */
            Moby *other;
            float ground;

            if (moby->seq != PECKBOT_ANIM_RUN && moby->next_seq != PECKBOT_ANIM_RUN) {
                MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
            }
            vec1.f[0] = FastCos(moby->rot.z) * (vars->speed * g_frame_time);
            vec1.f[1] = FastSin(moby->rot.z) * (vars->speed * g_frame_time);
            vec1.f[2] = 0.0f;
            FastVecAdd(&vec2, &moby->pos, &vec1);
            for (other = novalis_updated_mobys; other != 0; other = other->next) {
                if (other == moby) {
                    continue;
                }
                if ((s8)other->state < 0) {
                    continue;
                }
                if (other->oclass && other->oclass != MOBY_CLASS_PECKBOT) {
                    continue;
                }
                if (vec_distance_xy(&vec2, &other->pos) < 2.0f) {
                    float height;
                    float yaw;
                    float turn;

                    height = moby->pos.z;
                    yaw = fast_atan2(other->pos.x - moby->pos.x, other->pos.y - moby->pos.y);
                    yaw = FastSubRots(moby->rot.z, yaw);
                    turn = g_frame_time * DEG(90);
                    if (!(yaw > 0.0f)) {
                        turn = -turn;
                    }
                    moby->rot.z = FastAddRots(moby->rot.z, turn);
                    FastVecSub(&vec2, &moby->pos, &other->pos);
                    vec_scale_to_length(&vec2, &vec2, 2.0f);
                    FastVecAdd(&vec2, &vec2, &other->pos);
                    vec2.f[2] = height;
                }
            }
            qcopy(&moby->pos, &vec2);
            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            vars->walk.fall_speed -= g_frame_time_sq * 9.8f;
            moby->pos.z += vars->walk.fall_speed;
            if (moby->pos.z < ground) {
                vars->walk.fall_speed = 0.0f;
                moby->pos.z = ground;
            }
            if (vars->leader == 0 || vec_distance_xy(&moby->pos, &vars->leader->pos) > IntToFloat(vars->leader_range)) {
                moby->state = PECKBOT_GOES_HOME;
                if (moby->next_seq != PECKBOT_ANIM_RUN) {
                    MobyBlendAnimation(moby, PECKBOT_ANIM_RUN, 0, scale_ticks(3));
                }
            }
            moby->command = 0;
            break;
        }
    }
    StepColorFade(moby, &vars->hit_flash);
    set_ground_height_band(moby);
}

/* ---- Water current (613) ---- */

typedef struct WaterCurrentVars {
    Vec4 velocity; /* 0x00 of the hero in it, per frame */
    u8 pad_10[16];
    s32 path; /* 0x20 -1 none */
    f32 max_speed; /* 0x24 per frame */
    f32 radius; /* 0x28 it takes the hero this close to the path */
    s16 pulls_in; /* 0x2C 1: also towards the path */
    s16 ready; /* 0x2E */
} WaterCurrentVars;

/* HERO_MODE_SWIM or HERO_MODE_WATER_SURFACE */
#define HERO_IN_WATER(mode) ((u32)((mode) - HERO_MODE_SWIM) < 2)
/* HERO_MODE_JUMP or HERO_MODE_GLIDE */
#define HERO_IN_JUMP(mode) ((u32)((mode) - HERO_MODE_JUMP) < 2)

/* Takes a hero who swims near its path along with it, faster and faster up to max_speed; the nearest of all currents
   wins. After the end of the path, and when the hero jumps out of the water, the speed goes down slowly.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/gameplay/entities/002b96e0.c, FUN_L01_002f3120. */
void water_current_update(Moby *moby) {
    WaterCurrentVars *vars;
    LevelPath *path;
    Vec4 nearest;
    Vec4 ahead;
    Vec4 dir;
    Vec4 pull;
    f32 fraction;
    s32 segment;
    s32 at_end;
    f32 dist;
    f32 max_pull;
    f32 length;
    f32 max_ground_speed;
    s32 i;

    vars = (void *)moby->pvars;
    if (vars == 0 || vars->path == -1) {
        return;
    }
    path = (LevelPath *)novalis_paths[vars->path];
    if (vars->ready == 0) {
        /* The w of each point gets the length of the piece that starts there. */
        vars->ready = 1;
        for (i = 0; i < path->count - 1; i++) {
            path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
        }
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[0]);
        moby->update_dist = 255;
    }

    if (!HERO_IN_WATER(g_hero.state.control_mode) && g_hero.state.prev_control_mode != HERO_MODE_SWIM &&
        g_hero.state.prev_control_mode != HERO_MODE_WATER_SURFACE && g_hero.state.current != HERO_STATE_WATER_JUMP &&
        g_hero.state.prev != HERO_STATE_WATER_JUMP) {
        return;
    }
    find_nearest_path_point(path, &g_hero.motion.pos, &nearest, &fraction, &segment, 0, 999.0f, 5.0f, 0.0f);
    at_end = sample_path(path, &ahead, &fraction, &segment, 0, 2.0f);
    dist = vec_distance_xy(&g_hero.motion.pos, &nearest);
    if (vars->radius < dist) {
        return;
    }

    if (HERO_IN_WATER(g_hero.state.control_mode)) {
        if (g_hero.current_path_dist < dist) {
            return;
        }
        g_hero.current_path_dist = dist;
        if (at_end == 0) {
            FastVecSub(&dir, &ahead, &nearest);
            vec_scale_to_length(&dir, &dir, g_frame_time_sq * 7.0f);
            FastVecAdd(vars, vars, &dir);
            vars->velocity.f[2] = 0.0f;
            if (vars->max_speed < FastVecLength(vars)) {
                vec_scale_to_length(vars, vars, vars->max_speed);
            }
            qcopy(&g_hero.motion.platform_delta, vars);
            if (vars->pulls_in != 0) {
                FastVecSub(&pull, &nearest, &g_hero.motion.pos);
                pull.f[2] = 0.0f;
                max_pull = vars->max_speed * 0.4f;
                if (max_pull < FastVecLength(&pull)) {
                    vec_scale_to_length(&pull, &pull, max_pull);
                }
                FastVecAdd(&g_hero.motion.platform_delta, &g_hero.motion.platform_delta, &pull);
            }
        } else {
            /* KEPT: this is 1 - 0.005 for each 60th of a second, as the compiler worked it out. */
            length = FastVecLength(vars);
            vec_scale_to_length(vars, vars, frame_scale * -0.004999995231628418f * length + length);
            qcopy(&g_hero.motion.platform_delta, vars);
        }
        if (g_hero.state.control_mode == HERO_MODE_WATER_SURFACE && g_hero.state.prev == g_hero.state.control_mode) {
            /* `prev` is a state and not a mode: 0x12 is HERO_STATE_WATER_JUMP. So after a jump out of the water only
               the current moves them for 3 ticks. */
            if (g_hero.state_timer < scale_ticks(3)) {
                max_ground_speed = g_frame_time * 1.5f;
                if (max_ground_speed < g_hero.ground_speed) {
                    g_hero.ground_speed = max_ground_speed;
                }
                clear_vector(&g_hero.motion.momentum);
            }
        }
    } else if ((g_hero.state.prev_control_mode == HERO_MODE_WATER_SURFACE ||
                g_hero.state.prev2_control_mode == HERO_MODE_WATER_SURFACE) &&
               HERO_IN_JUMP(g_hero.state.control_mode)) {
        length = FastVecLength(vars);
        vec_scale_to_length(vars, vars, frame_scale * -0.014999985694885254f * length + length);
        qcopy(&g_hero.motion.platform_delta, vars);
        if (g_hero.jump_lockout_timer < scale_ticks(35)) {
            g_hero.jump_lockout_timer = scale_ticks(35);
        }
    }
}

extern char *novalis_mobys MACRO_ADDR;

/* ---- Cave door (641) ---- */

enum CaveDoorState { CAVE_DOOR_STATE_INITIALIZE = 0, CAVE_DOOR_STATE_UPDATE_ROTATION = 1 };

typedef struct CaveDoorVars {
    s32 crank; /* 0x00 number of its Bolt Crank, -1 none */
    f32 closed_angle; /* 0x04 */
    f32 open_angle; /* 0x08 degrees in the data */
} CaveDoorVars;

/* Turns the door about x: from the way it was placed (progress 0 of its Bolt Crank) to `open_angle` (1). */
void cave_door_update(Moby *moby) {
    Moby *door = moby; /* KEPT: a second pointer */
    CaveDoorVars *vars;
    Moby *crank;
    f32 *progress;

    vars = (CaveDoorVars *)door->pvars;
    switch (door->state) {
        case CAVE_DOOR_STATE_INITIALIZE:
            vars->closed_angle = door->rot.x;
            vars->open_angle = vars->open_angle * DEG_TO_RAD;
            door->state = CAVE_DOOR_STATE_UPDATE_ROTATION;
            break;
        case CAVE_DOOR_STATE_UPDATE_ROTATION:
            if (vars->crank != -1) {
                crank = &(*(Moby **)&novalis_mobys)[vars->crank];
                if (crank->oclass == MOBY_CLASS_BOLT_CRANK) {
                    progress = (f32 *)crank->pvars;
                    crank->update_dist = 255;
                    door->rot.x = FastAddRots(
                        vars->closed_angle,
                        FastNormalizeAngle(FastAddRots(vars->open_angle, -vars->closed_angle) * progress[0]));
                }
            }
            break;
    }
}

/* ---- Fighter ship (660) ---- */

/* Moby.state when it is shot down; else PATH_FOLLOWER_* */
#define FIGHTER_JET_DEAD 101

typedef struct FighterJetVars {
    union {
        struct {
            MobyBlocks blocks; /* 0x00 */
            MobyTargetInfo info; /* 0x20 */
        };
        PathFollowerVars path; /* 0x00 */
    };
    u8 pad_150[32];
    f32 base_scale; /* 0x170 */
    f32 base_speed; /* 0x174 */
} FighterJetVars;

extern short novalis_fighter_jet_min_scale, novalis_fighter_jet_far_distance, novalis_fighter_jet_near_distance;
extern unsigned char special_item_veldin2_red_lock_down[] NOT_SDA;

/* The fighter ship follows its path and only looks far away: it gets smaller and slower with its distance to the
   camera, and is not seen above a height of 175. When it is shot down it gives a skill point, and goes in one explosion
   with the emitters it has. */
void fighter_jet_update(Moby *moby) {
    float push[4];
    float moved[4];
    FighterJetVars *vars = (FighterJetVars *)moby->pvars;
    void *hit = MobyGetHitMessage(moby, HIT_FROM_BLAST & ~HIT_FROM_MOBY, 0);
    float size;
    moby->hit_slot = MOBY_NO_HIT;
    if (moby->state == PATH_FOLLOWER_STARTS) {
        vars->base_scale = moby->scale;
        vars->base_speed = vars->path.speed;
    }
    {
        float distance = fast_vec_dist(&moby->pos, novalis_camera_pos);
        float min_size = *(float *)&novalis_fighter_jet_min_scale;
        float near_distance = *(float *)&novalis_fighter_jet_near_distance;
        float slope = -((1.0f - min_size) / (*(float *)&novalis_fighter_jet_far_distance - near_distance));
        size = slope * distance + (1.0f - slope * near_distance);
        if (1.0f < size) {
            size = 1.0f;
        }
        if (size < min_size) {
            size = min_size;
        }
    }
    moby->scale = vars->base_scale * size;
    vars->path.speed = vars->base_speed * size;
    if (hit != 0) {
        int i;
        int *attached;
        if (moby->state == FIGHTER_JET_DEAD) {
            return;
        }
        if (VIA_BASE(gSkillPoints)[0] == 0) {
            VIA_BASE(gSkillPoints)[0] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        FastVecSub(moved, &vars->path.next_pos, &vars->path.pos);
        moby->state = FIGHTER_JET_DEAD;
        *(VecQuad *)push = *(VecQuad *)moved;
        spawn_explosion(moby, push, &moby->pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, 1, 15.0f, 1, 1, -1,
                        0);
        spawn_burning_piece(moby, push, size);
        attached = &vars->path.attached[0];
        for (i = 0; i < 4; i++) {
            if (attached[i] != -1) {
                DeleteMoby(&(*(Moby **)&novalis_mobys)[attached[i]]);
            }
        }
        DeleteMoby(moby);
        return;
    }
    if (moby->state == FIGHTER_JET_DEAD) {
        return;
    }
    follow_smooth_path(moby);
    moby->flags |= MOBY_IS_TARGET;
    vars->info.no_aim_ahead = 1;
    vars->info.missile_speed = 100;
    if (175.0f <= moby->pos.z) {
        moby->alpha = 0;
    } else if (125.0f < moby->pos.z && moby->pos.z < 175.0f) {
        moby->alpha = truncate_float_to_s32((175.0f - moby->pos.z) * 128.0f / 50.0f);
    } else if (moby->pos.z <= 125.0f) {
        moby->alpha = 128;
    }
}
/* KEPT: as another type here. */
extern Moby *novalis_mobys_r __asm__("D_L01_00160058") MACRO_ADDR;

/* ---- Door half (665) ---- */

typedef struct DoorHalfVars {
    s32 crank; /* 0x00 number of its Bolt Crank, -1 none */
    f32 closed_x; /* 0x04 */
    f32 closed_y; /* 0x08 */
    f32 open_x; /* 0x0C 0: it does nothing */
    f32 open_y; /* 0x10 */
    s32 sound; /* 0x14 voice of the sound while it moves, -1 none */
    f32 last_progress; /* 0x18 */
} DoorHalfVars;

extern SoundVoices voice_pool;

/* Moves the half between its closed and its open place as its Bolt Crank turns, with a sound while it moves and another
   one when it stops at an end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/gameplay/entities/002b96e0.c, FUN_L01_002f4710. */
void door_half_update(Moby *moby) {
    DoorHalfVars *vars;
    Moby *crank;
    f32 *progress;
    s32 voice;
    VoicePoolRow *row;

    vars = (DoorHalfVars *)moby->pvars;
    switch (moby->state) {
        case MOBY_STARTS:
            vars->closed_x = moby->pos.x;
            vars->closed_y = moby->pos.y;
            vars->sound = -1;
            vars->last_progress = 0.0f;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (vars->crank == -1 || vars->open_x == 0.0f || vars->open_y == 0.0f) {
                break;
            }
            crank = &novalis_mobys_r[vars->crank];
            if (crank->oclass != MOBY_CLASS_BOLT_CRANK) {
                break;
            }

            progress = (f32 *)(crank->pvars);
            moby->pos.x = vars->closed_x + (vars->open_x - vars->closed_x) * progress[0];
            moby->pos.y = vars->closed_y + (vars->open_y - vars->closed_y) * progress[0];
            if (progress[0] != vars->last_progress) {
                if (progress[0] == 1.0f || progress[0] == 0.0f) {
                    /* It is at an end. */
                    if (voice_is_playing(moby, vars->sound)) {
                        voice = vars->sound;
                        if (voice != -1) {
                            row = VOICE_ROW(voice);
                            if (row->owner == moby && row->state != VOICE_FREE) {
                                Sound_StopSlot(voice);
                            }
                        }
                        vars->sound = -1;
                    }
                    Moby_PlaySound(1, 0, moby);
                } else if (!voice_is_playing(moby, vars->sound)) {
                    vars->sound = Moby_PlaySound(0, 4, moby);
                }
            } else {
                /* It does not move. */
                if (voice_is_playing(moby, vars->sound)) {
                    voice = vars->sound;
                    if (voice != -1) {
                        row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != VOICE_FREE) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->sound = -1;
                }
            }
            vars->last_progress = progress[0];
            break;
    }
}

/* ---- Ship that drops birdbots (666) ---- */

extern f32 g_frame_time MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;

/* StationaryShipVars.state. Moby.state is that of follow_smooth_path. */
enum StationaryShipState {
    STATIONARY_SHIP_STARTS = 0,
    STATIONARY_SHIP_WAITS = 1, /* hidden, until the hero is in `cuboid` */
    STATIONARY_SHIP_FLIES = 2
};

enum StationaryShipAnim {
    STATIONARY_SHIP_ANIM_CLOSED = 0,
    STATIONARY_SHIP_ANIM_OPEN = 2,
    STATIONARY_SHIP_ANIM_PARKED = 5
};

typedef struct StationaryShipVars {
    PathFollowerVars path; /* 0x00 */
    s32 riders[8]; /* 0x150 numbers of mobys, -1 none */
    s32 cuboid; /* 0x170 -1: it is only scenery */
    s16 state; /* 0x174 STATIONARY_SHIP_* */
    s16 timer; /* 0x176 until the next rider drops */
    s32 at_stop; /* 0x178 */
    s32 stop; /* 0x17C the first point of the path with w 1 */
    s32 camera; /* 0x180 number of a camera trigger that watches it, -1 none */
    s32 keep; /* 0x184 0: it is deleted at the end of the path; nothing sets it */
    f32 seconds; /* 0x188 that the camera watches it */
    f32 camera_turn_velocity; /* 0x18C */
    f32 max_camera_turn; /* 0x190 degrees from the direction of the camera cuboid */
    s32 unk_194; /* 0x194 only set to -1 */
} StationaryShipVars;

/* Moby.state of a robot of Eudora when a ship drops it: SAW_IS_DROPPED and TROOPER_IS_DROPPED in
   src/overlays/l04_eudora/big_axebot.c */
#define DROPPED_SAW_STATE 2
#define DROPPED_TROOPER_STATE 4

typedef struct RiderOffsets {
    Vec4 v[8];
} RiderOffsets;
extern CameraSystem l01_camera;
extern RiderOffsets l01_carrier_rider_local_offsets;

/* Waits hidden until the hero is in its cuboid, then flies along its path with up to eight robots on it. A camera
   follows it for some seconds. It turns from the yaw of its cuboid to one side only, by max_camera_turn at most. At the
   marked point of the path the ship opens and drops the robots one after the other, birdbots with the speed of the
   ship. It is gone at the end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/gameplay/entities/002b96e0.c, FUN_L01_002f4960. */
void stationary_ship_update(Moby *moby) {
    StationaryShipVars *vars;
    CameraTriggerVars *camera;
    LevelPath *path;
    Moby *mobys;
    BirdbotVars *birdbot;
    RiderOffsets offsets;
    s32 i;
    s32 j;
    s32 number;
    s32 point;
    f32 yaw;
    f32 turn;

    vars = (StationaryShipVars *)moby->pvars;
    number = vars->cuboid;
    if (number == -1) {
        if (moby->next_seq != STATIONARY_SHIP_ANIM_PARKED) {
            MobyBlendAnimation(moby, STATIONARY_SHIP_ANIM_PARKED, 0, 0);
        }
        return;
    }
    switch (vars->state) {
        case STATIONARY_SHIP_STARTS:
            vars->unk_194 = -1;
            vars->state = STATIONARY_SHIP_WAITS;
            vars->at_stop = 0;
            vars->keep = 0;
            moby->update_dist = 255;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            return;
        case STATIONARY_SHIP_WAITS:
            if (is_point_in_cuboid(&g_hero.motion.pos, number) != 0) {
                vars->state = STATIONARY_SHIP_FLIES;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                if (vars->camera != -1) {
                    camera = (CameraTriggerVars *)novalis_mobys_r[vars->camera].pvars;
                    camera->duration = scale_ticks(truncate_float_to_s32(vars->seconds * 60.0f));
                    novalis_mobys_r[vars->camera].command = CAMERA_TRIGGER_STARTS;
                }
                if (vars->path.walk.path_number != -1) {
                    path = (LevelPath *)novalis_paths[vars->path.walk.path_number];
                    for (number = 0; number < path->count; number++) {
                        if (path->points[number].w == 1.0f) {
                            vars->stop = number;
                            break;
                        }
                    }
                }
            }
            break;
        case STATIONARY_SHIP_FLIES:
            follow_smooth_path(moby);
            if (vars->camera != -1) {
                camera = (CameraTriggerVars *)novalis_mobys_r[vars->camera].pvars;
                yaw = fast_atan2(moby->pos.x - l01_camera.pos.f[0], moby->pos.y - l01_camera.pos.f[1]);
                turn = FastSubRots(((LevelCuboid *)novalis_cuboids)[camera->camera_cuboid].rot.f[2], yaw);
                if (turn < 0.0f) {
                    yaw = ((LevelCuboid *)novalis_cuboids)[camera->camera_cuboid].rot.f[2];
                } else if (vars->max_camera_turn * DEG_TO_RAD < turn) {
                    yaw = FastAddRots(((LevelCuboid *)novalis_cuboids)[camera->camera_cuboid].rot.f[2],
                                      -vars->max_camera_turn * DEG_TO_RAD);
                }
                camera->camera_rot.f[0] = ((LevelCuboid *)novalis_cuboids)[camera->camera_cuboid].rot.f[0];
                camera->camera_rot.f[1] = ((LevelCuboid *)novalis_cuboids)[camera->camera_cuboid].rot.f[1];
                camera->camera_rot.f[2] =
                    SpringTurn(l01_camera.rot.f[2], yaw, &vars->camera_turn_velocity, g_frame_time_sq * DEG(720),
                               g_frame_time_sq * DEG(7200), g_frame_time * DEG(180));
            }
            if (vars->path.walk.path_number != -1) {
                path = (LevelPath *)novalis_paths[vars->path.walk.path_number];
                point = vars->path.walk.point;
                if (point == vars->stop && vars->at_stop == 0) {
                    if (moby->next_seq != STATIONARY_SHIP_ANIM_OPEN) {
                        MobyBlendAnimation(moby, STATIONARY_SHIP_ANIM_OPEN, 0, scale_ticks(20));
                    }
                    vars->timer = 0;
                    vars->at_stop = 1;
                } else if (point == path->count - 2 && vars->keep == 0) {
                    DeleteMoby(moby);
                    return;
                }
            }
            break;
    }
    FastDecTimer(&vars->timer);
    /* The riders stay on the ship, and look backwards. */
    if (vars->at_stop == 0 || vars->timer != 0 || moby->seq != STATIONARY_SHIP_ANIM_OPEN) {
        for (i = 0; i < 8; i++) {
            offsets = l01_carrier_rider_local_offsets;
            if (vars->riders[i] != -1) {
                if (vars->state != STATIONARY_SHIP_WAITS) {
                    novalis_mobys_r[vars->riders[i]].flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                }
                transform_vector_by_basis(&offsets.v[i], &offsets.v[i], &moby->rot_row0);
                FastVecAdd(&novalis_mobys_r[vars->riders[i]].pos, &moby->pos, &offsets.v[i]);
                qcopy_nc(&novalis_mobys_r[vars->riders[i]].rot, &moby->rot);
                novalis_mobys_r[vars->riders[i]].rot.z = FastAddRots(novalis_mobys_r[vars->riders[i]].rot.z, DEG(180));
                MobyAnimAdvance(&novalis_mobys_r[vars->riders[i]]);
                moby_build_matrix(&novalis_mobys_r[vars->riders[i]]);
                novalis_mobys_r[vars->riders[i]].flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
            }
        }
        return;
    }
    /* One rider drops. The other two classes are left over from other levels: this ship only has birdbots (data). */
    for (j = 0; j < 8; j++) {
        if (vars->riders[j] != -1) {
            mobys = novalis_mobys_r;
            mobys[vars->riders[j]].flags &= ~(MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
            clear_vector(&mobys[vars->riders[j]].rot);
            novalis_mobys_r[vars->riders[j]].rot.z =
                fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
            switch (novalis_mobys_r[vars->riders[j]].oclass) {
                case MOBY_CLASS_CIRCULAR_SAW_ENEMY:
                    novalis_mobys_r[vars->riders[j]].state = DROPPED_SAW_STATE;
                    break;
                case MOBY_CLASS_BLARG_TROOPER_427:
                    novalis_mobys_r[vars->riders[j]].state = DROPPED_TROOPER_STATE;
                    break;
                case MOBY_CLASS_BIRDBOT:
                    birdbot = (BirdbotVars *)novalis_mobys_r[vars->riders[j]].pvars;
                    birdbot->dropped = 1;
                    birdbot->drop_timer = scale_ticks(30);
                    FastVecSub(&birdbot->drop_velocity, &vars->path.next_pos, &moby->pos);
                    break;
            }
            vars->riders[j] = -1;
            /* Frames, not ticks: the time between two riders is longer at 50 Hz. */
            vars->timer = random_int_between(20, 30);
            return;
        }
    }
    if (moby->next_seq != STATIONARY_SHIP_ANIM_CLOSED) {
        MobyBlendAnimation(moby, STATIONARY_SHIP_ANIM_CLOSED, 0, scale_ticks(20));
    }
}
/* ---- More layers of water ---- */

extern void call_through_wrapper(void *);

extern char l01_scrolling_overlay_layers[];

/* The eight layers that need no moby (l01_scrolling_overlay_layers). `moby` comes in $a0 and is not used. */
void update_and_draw_level01_scrolling_layers(void *moby) {
    prepare_strip_drawing(moby);
    update_and_draw_scrolling_overlay_layers(8, l01_scrolling_overlay_layers);
}
extern ScrollLayer bounded_scroll_layers[];

/* The two layers of the moby 678. */
void draw_bounded_scroll_layers(void *moby) {
    prepare_strip_drawing(moby);
    update_and_draw_scrolling_overlay_layers(2, bounded_scroll_layers);
}
extern s32 bounded_scroll_layers_bounds_computed SDATA(bounded_scroll_layers_bounds_computed);

/* Works out the ball around each of its two layers once: the middle of the corners, and in w how far the farthest one
   is. Then it lets the frame draw them.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/unclassified_002b96e0.c, FUN_L01_002f6180. */
void bounded_scroll_layers_update(void *moby) {
    Vec4 ball;
    Vec4 from_middle;
    Vec4 *corner;
    s32 i;
    s32 j;
    s32 k;
    f32 radius;

    if (bounded_scroll_layers_bounds_computed == 0) {
        bounded_scroll_layers_bounds_computed = 1;
        for (i = 0; i < 2; i++) {
            qzero(&ball);
            corner = (Vec4 *)(bounded_scroll_layers + i)->verts;
            for (j = 0; j < (bounded_scroll_layers + i)->count; j++) {
                FastVecAdd(&ball, &ball, corner);
                corner++;
            }
            FastVecScale(&ball, &ball, 1.0f / IntToFloat((bounded_scroll_layers + i)->count));
            ball.f[3] = 0.0f;
            corner = (Vec4 *)(bounded_scroll_layers + i)->verts;
            for (k = 0; k < (bounded_scroll_layers + i)->count; k++) {
                FastVecSub(&from_middle, &ball, corner);
                radius = FastVecLength(&from_middle);
                if (ball.f[3] < radius) {
                    ball.f[3] = radius;
                }
                corner++;
            }
            qcopy((bounded_scroll_layers + i)->bounds, &ball);
        }
    }
    AddDrawCallback(draw_bounded_scroll_layers, moby);
}

/* ---- Shot of the ships (686) ---- */

/* Makes a shot that flies from `pos` by `velocity` per frame and explodes at `target`. 0 when there is no room for a
   moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002b96e0.c, FUN_L01_002f68a0. */
Moby *spawn_explosive_shot(void *owner, VecQuad *pos, VecQuad *velocity, VecQuad *target, int near_hero) {
    Vec4 start;
    Vec4 move;
    Vec4 goal;
    Moby *shot;
    ExplosiveShotVars *vars;
    Vec4 *start_ptr;
    Vec4 *move_ptr;
    Vec4 *goal_ptr;

    start_ptr = &start;
    move_ptr = &move;
    goal_ptr = &goal;
    start.q = *pos;
    move.q = *velocity;
    goal.q = *target;
    shot = CreateMoby(MOBY_CLASS_EXPLOSIVE_SHOT);
    if (shot != 0) {
        vars = (ExplosiveShotVars *)shot->pvars;
        vars->owner = owner;
        *(s32 *)&shot->rot.x = 0;
        shot->update_dist = 255;
        shot->draw_dist = 255;
        shot->visible = 1;
        shot->scale = shot->scale * 0.25f;
        shot->rot.y = -fast_atan2(vector_length_xy(move_ptr), ((float *)move_ptr)[2]);
        shot->rot.z = fast_atan2(((float *)&move)[0], ((float *)move_ptr)[1]);
        qcopy(&shot->pos, start_ptr);
        qcopy(&vars->velocity, move_ptr);
        qcopy(&vars->target, goal_ptr);
        vars->near_hero = near_hero;
        vars->speed = FastVecLength(move_ptr);
        spawn_glow_on_moby_particle(420000.0f, shot, 0x2F4F7F7F, scale_ticks(120), -1);
        spawn_glow_on_moby_particle(210000.0f, shot, 0x4F6F7F7F, scale_ticks(120), -1);
        Moby_PlaySound(0, 0, shot);
        moby_build_matrix(shot);
    }
    return shot;
}

/* ---- Emitter of falling pieces (700): used by the jet, its own function is below ---- */

typedef struct DebrisEmitterVars {
    s32 timer; /* 0x00 frames left of a burst; an explosion near it starts it */
    s16 rest_timer; /* 0x04 it cannot start again until this ends */
    s16 piece_timer; /* 0x06 counts down from 0; nothing starts it */
    s32 cuboid; /* 0x08 it only starts when the hero and the camera are in it */
    f32 height; /* 0x0C of the ceiling the pieces fall from */
} DebrisEmitterVars;

/* ---- Jet that shoots at the ground (688) ---- */

typedef struct NumberList {
    s32 v[4];
} NumberList;

#define JET_SCENE_TICKS 510

typedef struct BomberJetVars {
    union {
        struct {
            MobyBlocks blocks; /* 0x00 */
            MobyTargetInfo info; /* 0x20 */
        };
        PathFollowerVars path; /* 0x00 */
    };
    u8 pad_150[28];
    s32 last_point; /* 0x16C of its path where it shot, -1 none */
    s32 cuboid; /* 0x170 the hero starts its scene here; -1: it flies all the time */
    s32 camera; /* 0x174 cuboid of the camera of the scene, -1 none */
    f32 base_scale; /* 0x178 */
    f32 base_speed; /* 0x17C */
    u8 fire_points[4]; /* 0x180 points of its path with w 1: it shoots there */
    s16 side; /* 0x184 0 or 1: the gun it used last */
    s16 scene_timer; /* 0x186 -1 no scene */
    s32 no_fire_cuboid; /* 0x188 it does not shoot while the camera is in it, -1 none */
    s32 near_cuboid; /* 0x18C the hero in it counts as near to the explosions, -1 none */
    s32 targets[4][4]; /* 0x190 cuboids to shoot at from each fire point, -1 none */
    s32 emitters[8]; /* 0x1D0 numbers of the emitters (700) near its targets, -1 none */
    s32 birdbots[4]; /* 0x1F0 it wakes them up at the end of the scene, -1 none */
} BomberJetVars;

extern float novalis_bomber_jet_min_scale SDATA(novalis_bomber_jet_min_scale);
extern float novalis_bomber_jet_far_distance SDATA(novalis_bomber_jet_far_distance);
extern float novalis_bomber_jet_near_distance SDATA(novalis_bomber_jet_near_distance);
extern NumberList novalis_bomber_jet_no_targets;
extern char novalis_bomber_jet_no_path_msg[];
extern LevelState novalis_checkpoint_level_state;
extern CollisionHit novalis_coll_hit;
extern int level_moby_killed[][64];

/* KEPT: spawn_explosive_shot takes five arguments, but the jet passes a sixth one. */
extern Moby *spawn_explosive_shot_r(void *, void *, void *, void *, int, int) __asm__("func_L01_002F7C78");

/* One jet flies round and round and shoots at places on the ground when it passes the marked points of its path; the
   other does so once, in a scene of 510 ticks that starts when the hero comes near, and wakes up birdbots at its
   end. The save remembers that the scene is over. Shot down, it gives a skill point. It looks far away, as the
   fighter ship. */
void bomber_jet_update(Moby *moby) {
    BomberJetVars *vars = (void *)moby->pvars;
    PathWalk *walk = &vars->path.walk;
    float size;
    void *hit;
    int i;
    int j;
    /* First two vectors for a hit, then two lists of targets. */
    NumberList list;
    NumberList seen;
    Vec4 velocity;
    Vec4 pos;
    Vec4 target;
    {
        float distance = fast_vec_dist(&moby->pos, novalis_camera_pos);
        float near_distance = novalis_bomber_jet_near_distance;
        float k = -((1.0f - novalis_bomber_jet_min_scale) / (novalis_bomber_jet_far_distance - near_distance));
        size = k * distance + (1.0f - k * near_distance);
    }
    hit = MobyGetHitMessage(moby, HIT_FROM_BLAST & ~HIT_FROM_MOBY, 0);
    moby->hit_slot = MOBY_NO_HIT;
    if (hit != 0) {
        if (VIA_BASE(gSkillPoints)[0] == 0) {
            VIA_BASE(gSkillPoints)[0] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        FastVecSub(&seen, &vars->path.next_pos, &vars->path.pos);
        *(VecQuad *)&list = *(VecQuad *)&seen;
        spawn_explosion(moby, &list, &moby->pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, 1, 15.0f, 1, 1, -1,
                        0);
        spawn_burning_piece(moby, &list, size * 2.0f);
        for (i = 0; i < 4; i++) {
            if (vars->path.attached[i] != -1) {
                DeleteMoby(&novalis_mobys_r[vars->path.attached[i]]);
            }
        }
        DeleteMoby(moby);
        return;
    }
    /* In the first frame of the scene it does 120 ticks at once, so the scene starts with the jet on its way. */
    do {
        if (moby->state == PATH_FOLLOWER_STARTS) {
            if (walk->path_number != -1) {
                LevelPath *path = (LevelPath *)novalis_paths[walk->path_number];
                j = 0;
                vars->path.speed = vars->path.speed * 2.0f;
                if (fast_vec_dist(&path->points[0], &path->points[path->count - 1]) < 0.5f) {
                    path->count--;
                }
                for (i = 0; i < path->count; i++) {
                    if (path->points[i].w == 1.0f) {
                        vars->fire_points[j] = i;
                        j++;
                        if (j >= 4) {
                            break;
                        }
                    }
                }
                vars->side = 0;
                vars->last_point = -1;
                vars->scene_timer = -1;
                vars->base_scale = moby->scale;
                vars->base_speed = vars->path.speed;
            } else {
                STUB_printf(novalis_bomber_jet_no_path_msg, moby->oclass,
                            truncate_float_to_s32((float)(moby - novalis_mobys_r)));
            }
            moby->update_dist = 255;
            moby->draw_dist = 255;
        }
        if (1.0f < size) {
            size = 1.0f;
        }
        if (size < novalis_bomber_jet_min_scale) {
            size = novalis_bomber_jet_min_scale;
        }
        moby->scale = vars->base_scale * size;
        vars->path.speed = vars->base_speed * size;
        if (175.0f <= moby->pos.z) {
            moby->alpha = 0;
        } else if (125.0f < moby->pos.z && moby->pos.z < 175.0f) {
            moby->alpha = truncate_float_to_s32((175.0f - moby->pos.z) * 128.0f / 50.0f);
        } else if (moby->pos.z <= 125.0f) {
            moby->alpha = 128;
        }
        if (vars->cuboid != -1) {
            if (moby->state == PATH_FOLLOWER_STARTS) {
                follow_smooth_path(moby);
            }
            if (vars->scene_timer == -1 && is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid)) {
                if (novalis_checkpoint_level_state.collected[(short)moby->save_id] != 0 ||
                    (level_moby_killed[g_current_level_index][(short)moby->save_id >> 5] >> (moby->save_id & 0x1F)) &
                        1) {
                    /* The scene was seen before: only the birdbots come. */
                    for (j = 0; j < 4; j++) {
                        if (vars->birdbots[j] != -1) {
                            Moby *other = &novalis_mobys_r[vars->birdbots[j]];
                            if (other != 0 && other->oclass == MOBY_CLASS_BIRDBOT && other->state != MOBY_FREE &&
                                other->state != MOBY_DELETED) {
                                BirdbotVars *birdbot = (void *)other->pvars;
                                birdbot->dropped = 1;
                                birdbot->drop_timer = scale_ticks(2);
                            }
                        }
                    }
                    DeleteMoby(moby);
                    return;
                }
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                if (vars->camera != -1) {
                    l01_HeroEnterMoveState(HERO_STATE_STAND_STILL, 0);
                    pose_camera_start(&CUBOID(vars->camera)->pos, &CUBOID(vars->camera)->rot, 0, 0, 0);
                    novalis_letterbox_enabled = 1;
                    moby->collision = 0;
                    moby->flags &= ~MOBY_IS_TARGET;
                    vars->scene_timer = scale_ticks(JET_SCENE_TICKS);
                }
            } else if (vars->scene_timer != -1) {
                if (FastDecTimer(&vars->scene_timer)) {
                    pose_camera_end(0);
                    l01_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    novalis_letterbox_enabled = 0;
                    level_moby_killed[g_current_level_index][(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
                    novalis_moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
                    DeleteMoby(moby);
                    return;
                }
                /* The birdbots come out near the end. */
                if (vars->scene_timer == scale_ticks(60)) {
                    for (j = 0; j < 4; j++) {
                        if (vars->birdbots[j] != -1) {
                            /* KEPT: the sum in this order, not &novalis_mobys_r[n]; also below. */
                            Moby *other = (Moby *)((vars->birdbots[j] << 8) + (s32)novalis_mobys_r);
                            if (other->oclass == MOBY_CLASS_BIRDBOT) {
                                BirdbotVars *birdbot = (void *)other->pvars;
                                birdbot->dropped = 1;
                                birdbot->drop_timer = scale_ticks(2);
                            }
                        }
                    }
                }
                follow_smooth_path(moby);
            } else {
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                break;
            }
        } else {
            follow_smooth_path(moby);
        }
        moby->flags |= MOBY_IS_TARGET;
        vars->info.no_aim_ahead = 1;
        vars->info.missile_speed = 47;
        if (vars->last_point != vars->path.walk.point) {
            int fire_point = -1;
            for (i = 0; i < 4; i++) {
                unsigned char *points = vars->fire_points;
                if (vars->path.walk.point == points[i]) {
                    fire_point = i;
                }
            }
            if (fire_point != -1) {
                int seen_count;
                list = novalis_bomber_jet_no_targets;
                j = 0;
                seen = novalis_bomber_jet_no_targets;
                seen_count = 0;
                for (i = 0; i < 4; i++) {
                    if (vars->targets[fire_point][i] != -1) {
                        list.v[j] = vars->targets[fire_point][i];
                        j++;
                        seen.v[seen_count] = vars->targets[fire_point][i];
                        seen_count++;
                    }
                }
                if (j == 0) {
                    break;
                }
                if (is_point_in_cuboid(novalis_camera_pos, vars->no_fire_cuboid)) {
                    break;
                }
                /* BUG: it stops at the first target that is hidden; the ones before it are not tested. */
                for (i = j - 1; i >= 0; i--) {
                    if (coll_line(novalis_camera_pos, &CUBOID(list.v[i])->pos,
                                  COLL_NO_SHAPES | COLL_MOVES | COLL_SKIPS_OPEN, moby, 0)) {
                        if (novalis_coll_hit.moby == 0 || novalis_coll_hit.moby != (s32)moby) {
                            seen.v[i] = -1;
                            seen_count--;
                            break;
                        }
                    }
                }
                /* When none of them can be seen it takes any of them. */
                if (seen_count != 0) {
                    int k = 0;
                    for (i = 0; i < j; i++) {
                        if (seen.v[i] != -1) {
                            list.v[k] = seen.v[i];
                            k++;
                        }
                    }
                    j = seen_count;
                }
                if (j != 0) {
                    Moby *shot;
                    i = list.v[random_integer_below(j)];
                    vars->side ^= 1;
                    moby_point_position(moby, vars->side, &pos);
                    FastVecSub(&velocity, &CUBOID(i)->pos, &pos);
                    vec_scale_to_length(&velocity, &velocity, g_frame_time * 160.0f);
                    target.q = *(VecQuad *)&((LevelCuboid *)((i << 7) + (int)novalis_cuboids))->pos;
                    shot = spawn_explosive_shot_r(moby, &pos, &velocity, &target,
                                                  is_point_in_cuboid(&g_hero.motion.pos, vars->near_cuboid),
                                                  vars->cuboid != -1);
                    if (shot != 0) {
                        int k = 0;
                        int *out = ((ExplosiveShotVars *)shot->pvars)->emitters;
                        {
                            unsigned char *points = vars->fire_points;
                            vars->last_point = points[fire_point];
                        }
                        /* The explosion starts up to four of its emitters that are ready. The chance is 100 of 100. */
                        for (i = 0; i < 8; i++) {
                            if (vars->emitters[i] != -1) {
                                Moby *other = (Moby *)((vars->emitters[i] << 8) + (s32)novalis_mobys_r);
                                if (other->oclass == MOBY_CLASS_DEBRIS_EMITTER) {
                                    DebrisEmitterVars *emitter = (void *)other->pvars;
                                    if (emitter->rest_timer == 0 && emitter->timer == 0 &&
                                        random_integer_below(100) < 100 &&
                                        is_point_in_cuboid(&g_hero.motion.pos, emitter->cuboid) &&
                                        is_point_in_cuboid(novalis_camera_pos, emitter->cuboid)) {
                                        out[k] = vars->emitters[i];
                                        k++;
                                    }
                                    if (k >= 4) {
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    } while (vars->scene_timer > scale_ticks(JET_SCENE_TICKS) - scale_ticks(120));
}
extern float frame_scale MACRO_ADDR;

/* ---- Water lily (695) ---- */

/* Moves *value towards `target` with *velocity. `pull` is how strongly, less within near_distance, and `drag` is the
   part of the speed that goes in each 60th of a second. Returns how far it is from the target then. */
float SpringStepToward(float target, float pull, float drag, float near_distance, float *value, float *velocity) {
    float distance_sq;
    near_distance = near_distance * near_distance;
    *velocity = *velocity * ((1.0f - drag - 1.0f) * frame_scale + 1.0f);
    distance_sq = (*value - target) * (*value - target);
    if (near_distance < distance_sq) {
        distance_sq = near_distance;
    }
    distance_sq = distance_sq * pull / near_distance;
    if (target < *value) {
        *velocity = *velocity - distance_sq;
    } else {
        *velocity = *velocity + distance_sq;
    }
    *value = *value + *velocity;
    return absolute_float(target - *value);
}

enum WaterLilyState { WATER_LILY_STARTS = 0, WATER_LILY_FLOATS = 1 };

typedef struct WaterLilyVars {
    Vec4 home; /* 0x00 */
    f32 velocity[2]; /* 0x10 x and y, towards its home */
} WaterLilyVars;
extern float water_lily_spring_velocity_adjustment_scale SDATA(water_lily_spring_velocity_adjustment_scale);
extern float water_lily_spring_damping SDATA(water_lily_spring_damping);
extern float water_lily_hero_separation_radius SDATA(water_lily_hero_separation_radius);
extern float water_lily_max_horizontal_speed SDATA(water_lily_max_horizontal_speed);
extern float water_lily_collision_radius SDATA(water_lily_collision_radius);
/* KEPT: the arguments in another order. */
extern f32 SpringStepToward_r(f32 *, f32, f32 *, f32, f32, f32) __asm__("func_L01_002F95A0");

/* The lily floats back to its home by a spring, is pushed away by a hero who is within hero_separation_radius of it,
   and goes round what is in its way. Its height follows the surface of the water, at most 3 per second.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002b96e0.c, FUN_L01_002f8268. */
void water_lily_update(Moby *moby) {
    WaterLilyVars *vars;
    Hero *pl;
    Vec4 old;
    Vec4 place;
    Vec4 step;
    Vec4 moved;
    f32 angle;
    f32 rise;
    f32 max_rise;

    old.q = *(VecQuad *)&moby->pos;
    vars = (WaterLilyVars *)moby->pvars;
    place.q = old.q;
    if (vars == 0) {
        return;
    }
    switch (moby->state) {
        case WATER_LILY_STARTS:
            vars->home.q = old.q;
            moby->state = WATER_LILY_FLOATS;
            break;
        case WATER_LILY_FLOATS:
            SpringStepToward_r(&moby->pos.x, vars->home.f[0], &vars->velocity[0],
                               water_lily_spring_velocity_adjustment_scale * g_frame_time_sq, water_lily_spring_damping,
                               3.0f);
            SpringStepToward_r(&moby->pos.y, vars->home.f[1], &vars->velocity[1],
                               water_lily_spring_velocity_adjustment_scale * g_frame_time_sq, water_lily_spring_damping,
                               3.0f);
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < water_lily_hero_separation_radius) {
                if (absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < 0.7f) {
                    angle = fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]);
                    moby->pos.x = FastCos(angle) * water_lily_hero_separation_radius;
                    moby->pos.y = FastSin(angle) * water_lily_hero_separation_radius;
                    moby->pos.x += g_hero.motion.pos.f[0];
                    moby->pos.y += g_hero.motion.pos.f[1];
                }
            }
            move_moby_xy_with_collision_constraints(moby, &place, &moby->pos, 0.1f, water_lily_collision_radius, 600.0f,
                                                    DEG(90), 3);
            moby->pos.x = place.f[0];
            moby->pos.y = place.f[1];
            moby->pos.z = old.f[2];
            if (fast_vec_dist(&old, &moby->pos) > water_lily_max_horizontal_speed * g_frame_time) {
                FastVecSub(&moved, &moby->pos, &old);
                step.q = moved.q;
                vec_scale_to_length(&step, &step, water_lily_max_horizontal_speed * g_frame_time);
                FastVecAdd(&moved, &old, &step);
                *(VecQuad *)&moby->pos = moved.q;
            }
            rise = resolve_camera_surface_height(&moby->pos, 0) - moby->pos.z;
            max_rise = g_frame_time * 3.0f;
            if (rise > max_rise) {
                rise = max_rise;
            } else if (rise < -max_rise) {
                rise = -max_rise;
            }
            moby->pos.z += rise;
            break;
    }
}

/* ---- Emitter of falling pieces (700) ---- */

typedef struct ThreeNumbers {
    unsigned int c[3];
} ThreeNumbers;
extern ThreeNumbers novalis_falling_emitter_debris_classes; /* classes 696 to 698 */
extern ThreeNumbers novalis_rising_debris_kinds;

extern void spawn_debris_moby(void *, void *, unsigned int, int, float, float, float, float, int);

/* While its timer runs, dust and now and then a piece of rock (696 to 698) fall from the ceiling above it. After that
   it rests for 120 ticks.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002b96e0.c, FUN_L01_002f8c58. */
void falling_debris_emitter_update(Moby *moby) {
    DebrisEmitterVars *vars;
    ThreeNumbers numbers;
    Vec4 velocity;
    Vec4 pos;
    Vec4 dust;
    Particle *particle;
    float radius;
    float angle;
    float size;
    int life;
    int i;

    vars = (DebrisEmitterVars *)moby->pvars;
    FastDecTimer(&vars->rest_timer);
    FastDecTimer(&vars->piece_timer);
    if (vars->timer == 0) {
        return;
    }
    if (fast_dec_timer(&vars->timer)) {
        vars->rest_timer = scale_ticks(120);
    }
    if (vars->piece_timer == 0 && random_integer_below(100) < 5) {
        numbers = novalis_falling_emitter_debris_classes;
        pos.q = 0;
        pos.f[0] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
        pos.f[1] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
        velocity.q = pos.q;
        radius = random_float_between(0.0f, 0.25f);
        angle = random_angle_radians();
        pos.f[0] = FastCos(angle) * radius;
        pos.f[1] = FastSin(angle) * radius;
        pos.f[2] = 0.0f;
        FastVecAdd(&pos, &pos, &moby->pos);
        pos.f[2] += vars->height;
        spawn_debris_moby(&pos, &velocity, numbers.c[random_integer_below(3)], random_int_between(180, 300), 0.05f,
                          1.0f, 1.0f, 0.75f, 0);
    }
    for (i = 0; i < 2; i++) {
        numbers = novalis_rising_debris_kinds;
        dust.q = 0;
        dust.f[0] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
        dust.f[1] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
        dust.f[2] = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
        velocity.q = dust.q;
        radius = random_float_between(0.0f, 0.25f);
        angle = random_angle_radians();
        dust.f[0] = FastCos(angle) * radius;
        dust.f[1] = FastSin(angle) * radius;
        dust.f[2] = 0.0f;
        FastVecAdd(&dust, &dust, &moby->pos);
        radius *= g_frame_time;
        radius *= 8.0f;
        dust.f[2] += vars->height;
        velocity.f[2] += radius;
        size = random_float_between(70000.0f, 140000.0f);
        life = scale_ticks(180);
        particle = (Particle *)spawn_debris_particle((char *)&dust, (char *)&velocity, 0x0F081020, 0x00081020, size,
                                                     life, numbers.c[random_integer_below(3)]);
        if (particle != 0) {
            /* DebrisData.vel: its w is the height where the piece lands. */
            ((Vec4f *)particle->data)->w = moby->pos.z - 0.5f;
        }
    }
}
extern char *novalis_cuboids MACRO_ADDR;
extern float novalis_falling_rock_cam_angle SDATA(novalis_falling_rock_cam_angle);
extern float novalis_falling_rock_cam_distance SDATA(novalis_falling_rock_cam_distance);
extern float novalis_falling_rock_cam_height SDATA(novalis_falling_rock_cam_height);
extern float novalis_falling_rock_cam_look_height SDATA(novalis_falling_rock_cam_look_height);
extern float novalis_falling_rock_cam_stiffness SDATA(novalis_falling_rock_cam_stiffness);

/* ---- Falling rock (701) ---- */

#define FALLING_ROCK_DEPTH 20.0f /* how far it falls */

typedef struct FallingRockVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Vec4 velocity; /* 0x60 */
    Vec4 home; /* 0x70 */
    s32 cuboid; /* 0x80 the hero starts it within 10 of this place */
    s16 debris_timer; /* 0x84 pieces of rock fall until this ends */
    s16 fall_timer; /* 0x86 it falls at least this long */
    s16 shake_ticks; /* 0x88 from the start until it falls; differs for the three rocks */
    s16 shake_timer; /* 0x8A */
    s32 camera; /* 0x8C 24 for one of them and -1 for the others (data): not -1 ends a scene, but none is started */
} FallingRockVars;

/* Asks the follow camera to look along the x axis of the cuboid of the falling rocks, 7 away and 2.5 high. */
void apply_falling_rock_camera_overrides(Moby *moby) {
    float direction[4];
    u8 *cuboid = novalis_cuboids + (((FallingRockVars *)moby->pvars)->cuboid << 7);

    rotate_vector_around_axis(direction, &((LevelCuboid *)cuboid)->axis[0], &((LevelCuboid *)cuboid)->axis[2],
                              novalis_falling_rock_cam_angle);
    set_follow_camera_angle_blend_from_direction(direction, DEG(8), 0.0f);
    follow_camera_set_distance(novalis_falling_rock_cam_distance, novalis_falling_rock_cam_stiffness, 0);
    follow_camera_set_height(novalis_falling_rock_cam_height, novalis_falling_rock_cam_stiffness);
    follow_camera_set_look_height(0, novalis_falling_rock_cam_look_height, novalis_falling_rock_cam_stiffness);
}
extern ThreeNumbers novalis_falling_rock_debris_classes; /* classes 696 to 698 */
extern float g_frame_time_sq MACRO_ADDR;

/* When the hero walks near its cuboid, the camera shakes, and after shake_ticks the rock falls by 20 and stays there;
   the save remembers it. Three of them lie one behind the other and fall one after the other.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002b96e0.c, FUN_L01_002f9080. */
void falling_rock_update(Moby *moby) {
    enum {
        FALLING_ROCK_STATE_INITIALIZE = 0,
        FALLING_ROCK_STATE_WAIT_FOR_TRIGGER = 1,
        FALLING_ROCK_STATE_WAIT_BEFORE_FALL = 2,
        FALLING_ROCK_STATE_FALLING = 3,
        FALLING_ROCK_STATE_FALLEN = 4
    };
    FallingRockVars *vars;
    LevelCuboid *cuboid;

    vars = (FallingRockVars *)moby->pvars;
    if (moby->state != FALLING_ROCK_STATE_WAIT_FOR_TRIGGER && !FastDecTimer(&vars->debris_timer) &&
        random_integer_below(100) < 5) {
        ThreeNumbers classes;
        Vec4 velocity;
        Vec4 pos;
        f32 radius;
        f32 angle;

        classes = novalis_falling_rock_debris_classes;
        pos.q = 0;
        pos.f[0] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
        pos.f[1] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
        velocity.q = pos.q;
        radius = random_float_between(2.0f, 3.0f);
        angle = random_angle_radians();
        pos.f[0] = FastCos(angle) * radius;
        pos.f[1] = FastSin(angle) * radius;
        pos.f[2] = 0.0f;
        FastVecAdd(&pos, &pos, &vars->home);
        spawn_debris_moby(&pos, &velocity, classes.c[random_integer_below(3)], random_int_between(180, 300), 0.05f,
                          1.0f, 1.0f, 0.75f, 0);
    }
    switch (moby->state) {
        case FALLING_ROCK_STATE_INITIALIZE:
            vars->info.health = 0;
            vars->info.max_health = 0;
            vars->info.weight = 4;
            vars->info.flags = MOBY_INFO_LEDGE | 4;
            qcopy(&vars->home, &moby->pos);
            moby->state = FALLING_ROCK_STATE_WAIT_FOR_TRIGGER;
            if (novalis_checkpoint_level_state.collected[(short)moby->save_id] != 0 ||
                (*(int *)((char *)&level_moby_killed +
                          (((short)moby->save_id >> 5) * 4 + (g_current_level_index << 8))) >>
                 (moby->save_id & 0x1F)) &
                    1) {
                clear_vector(&vars->velocity);
                moby->state = FALLING_ROCK_STATE_FALLEN;
                moby->pos.z = vars->home.f[2] - FALLING_ROCK_DEPTH;
                vars->camera = -1;
            }
            break;
        case FALLING_ROCK_STATE_WAIT_FOR_TRIGGER:
            if (vars->cuboid != -1) {
                cuboid = (LevelCuboid *)(vars->cuboid * 128 + (int)novalis_cuboids);
                if (g_hero.motion.pos.f[2] >= cuboid->pos.f[2] &&
                    vec_distance_xy(&g_hero.motion.pos, &cuboid->pos) < 10.0f &&
                    ((u32)g_hero.state.control_mode <= HERO_MODE_RUN ||
                     g_hero.state.control_mode == HERO_MODE_NO_CONTROL)) {
                    vars->debris_timer = random_int_between(scale_ticks(300), scale_ticks(600));
                    vars->shake_timer = scale_ticks(vars->shake_ticks);
                    moby->state = FALLING_ROCK_STATE_WAIT_BEFORE_FALL;
                    l01_camera.shake[0].amplitude = 0.4f;
                    l01_camera.shake[0].frames = scale_ticks(30);
                    Moby_PlaySound(1, 0, moby);
                }
            }
            break;
        case FALLING_ROCK_STATE_WAIT_BEFORE_FALL:
            apply_falling_rock_camera_overrides(moby);
            if (FastDecTimer(&vars->shake_timer)) {
                clear_vector(&vars->velocity);
                vars->fall_timer = scale_ticks(45);
                moby->state = FALLING_ROCK_STATE_FALLING;
            }
            break;
        case FALLING_ROCK_STATE_FALLING: {
            Vec3f old;

            apply_falling_rock_camera_overrides(moby);
            moby->pos.z -= 0.0f; /* KEPT: the code has this empty step, and the one below */
            qcopy(&old, &moby->pos);
            vars->velocity.f[2] -= g_frame_time_sq * 30.0f;
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            if (FastDecTimer(&vars->fall_timer) && FALLING_ROCK_DEPTH < vars->home.f[2] - moby->pos.z) {
                l01_camera.shake[0].amplitude = 0.1f;
                l01_camera.shake[0].frames = scale_ticks(20);
                clear_vector(&vars->velocity);
                moby->state = FALLING_ROCK_STATE_FALLEN;
                Moby_PlaySound(0, 0, moby);
                moby->pos.z = vars->home.f[2] - FALLING_ROCK_DEPTH;
                *(int *)((char *)&level_moby_killed + (((short)moby->save_id >> 5) * 4 +
                                                       (g_current_level_index << 8))) |= 1 << (moby->save_id & 0x1F);
                novalis_moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
            }
            moby->pos.z += 0.0f;
            break;
        }
        case FALLING_ROCK_STATE_FALLEN:
            if (vars->debris_timer == 0 && vars->camera != -1) {
                pose_camera_end(0);
                l01_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                novalis_letterbox_enabled = 0;
                vars->camera = -1;
            }
            break;
    }
}

/* ---- Platform that goes up and down (703, 715) ---- */

/* Moby.command. At an end it waits for 120 ticks. */
enum PistonPlatformCommand { PISTON_AT_TOP = 0, PISTON_AT_BOTTOM = 1, PISTON_MOVES = 2 };

typedef struct PistonPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 carries what stands on it */
    f32 home_z; /* 0xA0 */
    u8 home_end; /* 0xA4 the end where it was placed: PISTON_AT_TOP or PISTON_AT_BOTTOM */
    u8 pad_A5;
    s16 timer; /* 0xA6 until it starts or arrives */
    f32 travel; /* 0xA8 how far it goes */
    f32 speed; /* 0xAC per frame, below 0 up */
    f32 seconds; /* 0xB0 for the way */
    s32 unk_B4; /* 0xB4 only set to -1 */
} PistonPlatformVars;

/* Goes up and down between two heights without an end, and tells what stands on it how it moved.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002b96e0.c, FUN_L01_002f95c0. */
void piston_platform_update(Moby *moby) {
    PistonPlatformVars *vars;
    float old[4] __attribute__((aligned(16)));
    float step[4] __attribute__((aligned(16)));
    float *step_ptr;

    vars = (PistonPlatformVars *)moby->pvars;
    qcopy(old, &moby->pos);
    FastDecTimer(&vars->timer);
    if (moby->state == MOBY_STARTS) {
        vars->info.weight = 4;
        vars->info.flags = MOBY_INFO_LEDGE | 4 | MOBY_INFO_NO_WALK_GROUND;
        vars->info.health = 0;
        vars->info.max_health = 0;
        vars->home_z = moby->pos.z;
        moby->command = vars->home_end;
        vars->timer = scale_ticks(120);
        moby->state = MOBY_RUNS;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        vars->unk_B4 = -1;
    }
    switch (moby->command) {
        case PISTON_AT_TOP:
            if (vars->timer == 0) {
                moby->command = PISTON_MOVES;
                vars->speed = vars->travel / IntToFloat(scale_ticks(truncate_float_to_s32(vars->seconds * 60.0f)));
                vars->timer = scale_ticks(truncate_float_to_s32(vars->seconds * 60.0f));
                Moby_PlaySound(0, 0, moby);
            }
            break;
        case PISTON_AT_BOTTOM:
            if (vars->timer == 0) {
                moby->command = PISTON_MOVES;
                vars->speed = -(vars->travel / IntToFloat(scale_ticks(truncate_float_to_s32(vars->seconds * 60.0f))));
                vars->timer = scale_ticks(truncate_float_to_s32(vars->seconds * 60.0f));
                Moby_PlaySound(1, 0, moby);
            }
            break;
        case PISTON_MOVES:
            moby->pos.z -= vars->speed;
            if (vars->timer == 0) {
                if (vars->speed < 0.0f) {
                    moby->command = PISTON_AT_TOP;
                } else {
                    moby->command = PISTON_AT_BOTTOM;
                }
                /* No error of rounding may add up. */
                if (moby->command == vars->home_end) {
                    moby->pos.z = vars->home_z;
                }
                vars->timer = scale_ticks(120);
            }
            break;
    }
    step_ptr = step;
    FastVecSub(step_ptr, &moby->pos, old);
    get_moby_ride_from_poses(&vars->ride, step_ptr, &moby->rot, &moby->rot);
}
