/* What many mobys use: the bolts that they drop, walking about, the paths of the level (walls, and ways to go along),
   the trail of copies, turning and scaling a joint, bobbing, auto-aim, the height map, some particles, messages, and
   the pieces that they break into. Starts at 0x00261B00 (was mobyutil_00261B00.c). docs/game/mobys.md. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/wander.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "structs/gs_packet.h"
#include "structs/joint_turn.h"
#include "structs/mission.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/world_quad.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/ui/hud.h"
#include "game/system/stub.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "overlays/shared/particle_type_registry.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/frame_counts.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"
#include "enums/ground_type.h"

extern struct Hero g_hero;
extern LevelPath *level_paths[]; /* the paths of the level */

typedef int OvlQuad __attribute__((mode(TI)));

extern int find_path_crossing(int, void *, void *, void *);

/* ---- Bolts ---- */

extern int current_moby_mission_complete MACRO_ADDR; /* the last moby that dropped bolts belongs to one that is done */
extern unsigned char mission_state[] MACRO_ADDR;
extern int challenge_mode MACRO_ADDR;
extern int challenge_mode_count MACRO_ADDR;
extern int active_play_frame_count MACRO_ADDR;
/* KEPT: three globals in a row: the clock, active_play_frame_count and counted_bolts_total. */
extern int game_clock_ticks[] MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern char bolt_drop_scale_five_message[];
extern char bolt_drop_integer_scale_format[];
extern char bolt_drop_float_scale_format[];


/* `flags` of spawn_randomized_bolt_drop. The bolts get them too (BOLT_SPAWN_* in bolts_and_wrench.c). */
#define DROP_ALWAYS 1 /* so that `flags` is not 0: then nothing is dropped */
#define DROP_FLIES_TO_HERO 2
#define DROP_KEEPS_SPEED 4 /* the bolts also get the velocity of the moby */
#define DROP_THREE 8 /* three bolts, together worth 150 at most; for when there are few free mobys */
#define DROP_CURVES 16
#define DROP_NOT_COUNTED 32 /* it says nothing about how many bolts the player gets */

#define CRATE_CLASS_FIRST MOBY_CLASS_BOLT_CRATE /* the crates are the classes up to 540 */
#define CRATE_CLASSES 41

#define BOLT_FALL_FRAMES 120.0f /* when it takes longer or is not known */

/* A moby drops bolts worth from `least` to `most`, twice as many in challenge mode. They jump up and to all sides. With
   a path (`wall`, -1 none) they stay on this side of it.

   What comes from a moby whose mission is done is counted (a crate, or a moby without a mission, goes by the moby
   before it), and so the game knows how many bolts a player gets in a minute of play. With less than 150 the moby drops
   up to five times as many, with more than 300 it drops fewer.
   BUG: with 301 to 351 a minute the factor is a whole number below 1, so 0, and it drops a single bolt; the message
   shows another factor, 0.45 to 2.95. */
void spawn_randomized_bolt_drop(Moby *moby, int least, int most, int flags, int wall) {
    float moby_vel[4], pos[4], vel[4], step[4], way[4], wall_pos[4], margin[4];
    float land_time, other_time;
    int counted;
    int worth, left, count, per_minute, found, ones;
    int up_worth, up_5, down_worth, up_20, down_20, down_5, up_1, down_50, down_1, up_50;
    int twenties, fives, fifties;
    MobyTargetInfo *info;
    float frames;
    float half_gravity, rise, height, yaw;

    fives = 0;
    twenties = 0;
    fifties = 0;
    clear_vector(moby_vel);
    if (!(flags & DROP_NOT_COUNTED)) {
        if (moby->mission != MISSION_NONE &&
            (unsigned)(*(unsigned short *)&moby->oclass - CRATE_CLASS_FIRST) >= CRATE_CLASSES) {
            current_moby_mission_complete = mission_state[moby->mission] == MISSION_DONE;
        }
    }
    counted = 0;
    if (current_moby_mission_complete) {
        if (!(flags & DROP_NOT_COUNTED)) {
            counted = 1;
        }
    }
    if (flags == 0) {
        return;
    }
    if (least == 0 && most == 0) {
        return;
    }
    if (flags & DROP_KEEPS_SPEED) {
        info = get_moby_target_info_lvl(moby);
        if (info) {
            qcopy(moby_vel, &info->velocity);
        }
    }
    if (least <= 0) {
        least = 1;
    }
    worth = random_integer_below(most - least + 1) + least;
    if (challenge_mode || challenge_mode_count) {
        worth <<= 1;
    }
    if (worth < 500) {
        if (counted && active_play_frame_count) {
            per_minute = (int)((float)scale_ticks(60) * 60.0f) * game_clock_ticks[2] / game_clock_ticks[1];
            if (challenge_mode || challenge_mode_count) {
                per_minute /= 2;
            }
            if (per_minute < 150) {
                if (per_minute < 91) {
                    STUB_printf(bolt_drop_scale_five_message);
                    worth *= 5;
                } else {
                    STUB_printf(bolt_drop_integer_scale_format, (190 - per_minute) / 20);
                    worth *= (190 - per_minute) / 20;
                }
                if (challenge_mode) {
                    if (worth > 1000)
                        worth = 1000;
                } else {
                    if (worth > 500)
                        worth = 500;
                }
            } else if (per_minute >= 301) {
                if (per_minute >= 352) {
                    STUB_printf(bolt_drop_float_scale_format, 0x3FB99999A0000000L);
                    worth /= 10;
                } else {
                    STUB_printf(bolt_drop_float_scale_format, IntToFloat(360 - per_minute) / 20.0f);
                    worth *= (360 - per_minute) / 80;
                }
                if (worth <= 0) {
                    worth = 1;
                }
            }
        }
    }
    /* Which bolts: worth 50, 20 (or 25, as 20 and 5), 5 and 1. Always some of the small ones. */
    left = worth;
    if (worth >= 300) {
        do {
            left -= 50;
            fifties++;
        } while (left >= 300);
    }
    while (left >= 200) {
        left -= 20;
        twenties++;
    }
    if (left >= 30) {
        do {
            left -= 25;
            twenties++;
            fives++;
        } while (left >= 30);
    }
    if (left >= 7) {
        do {
            left -= 5;
            fives++;
        } while (left >= 7);
    }
    ones = left;
    count = fifties + twenties + fives + ones;
    if (count >= 4 && (flags & DROP_THREE)) {
        /* Two ways to make it three bolts: three of 50 that become smaller until they are not worth too much, and
           three of 1 that become larger until they are worth enough.
           BUG: it should take the nearer one of the two. But both differences are 0 or less, so the smaller one is of
           the one that is further away. */
        down_1 = 0;
        down_5 = 0;
        down_20 = 0;
        down_50 = 3;
        up_1 = 3;
        up_5 = 0;
        up_20 = 0;
        up_50 = 0;
        down_worth = 150;
        up_worth = 3;
        if (ones + fives + twenties + fifties >= 4) {
            if (worth < down_worth) {
                do {
                    if (down_50) {
                        down_50--;
                        down_20++;
                    } else if (down_20) {
                        down_20--;
                        down_5++;
                    } else if (down_5) {
                        down_5--;
                        down_1++;
                    }
                    down_worth = down_50 * 50 + down_20 * 20 + down_5 * 5 + down_1;
                } while (worth < down_worth && down_worth >= 4);
            }
            up_worth = 3;
            if (up_worth < worth) {
                do {
                    if (up_1) {
                        up_1--;
                        up_5++;
                    } else if (up_5) {
                        up_5--;
                        up_20++;
                    } else if (up_20) {
                        up_20--;
                        up_50++;
                    }
                    up_worth = up_50 * 50 + up_20 * 20 + up_5 * 5 + up_1;
                } while (up_worth < worth && up_worth < 150);
            }
        }
        if ((down_worth - worth) < (worth - up_worth)) {
            ones = down_1;
            fives = down_5;
            twenties = down_20;
            fifties = down_50;
        } else {
            ones = up_1;
            fives = up_5;
            twenties = up_20;
            fifties = up_50;
        }
    }
    while (ones || fives || twenties || fifties) {
        qcopy(pos, &moby->pos);
        pos[2] = pos[2] + 0.5f;
        yaw = random_angle_radians();
        vel[0] = FastCos(yaw) * (random_float_between(0.0f, 3.0f) * g_frame_time);
        vel[1] = FastSin(yaw) * (random_float_between(0.0f, 3.0f) * g_frame_time);
        vel[2] = 0.0f;
        vel[2] = random_float_between(3.7f, 6.0f) * g_frame_time;
        step[0] = vel[0];
        step[1] = vel[1];
        step[2] = 0.0f;
        vec_scale_to_length(step, step, 0.5f);
        FastVecAdd(pos, pos, step);
        if (wall >= 0) {
            /* The bolt must not land behind the wall: its speed is what brings it to the wall, less 0.25, in the time
               that it falls. */
            half_gravity = g_frame_time_sq * 10.8f * -0.5f;
            rise = vel[2] - half_gravity;
            height = pos[2] - level_paths[wall]->points[0].z;
            frames = BOLT_FALL_FRAMES;
            found = solve_quadratic_equation(&land_time, &other_time, half_gravity, rise, height);
            if (1.0f <= (float)found) {
                if (0.0f < land_time) {
                    if (land_time < frames) {
                        frames = land_time;
                    }
                }
            }
            FastVecScale(way, vel, frames);
            FastVecAdd(way, way, &moby->pos);
            found = find_path_crossing(wall, &moby->pos, way, wall_pos);
            FastVecSub(way, wall_pos, pos);
            way[2] = 0.0f;
            vec_scale_to_length(margin, way, 0.25f);
            FastVecSub(way, way, margin);
            FastVecScale(way, way, 1.0f / frames);
            vel[0] = way[0];
            vel[1] = way[1];
        }
        FastVecAdd(vel, vel, moby_vel);
        if (fifties) {
            spawn_bolt_by_value(moby, pos, vel, flags, 50, counted);
            fifties--;
        } else if (twenties) {
            spawn_bolt_by_value(moby, pos, vel, flags, 20, counted);
            twenties--;
        } else if (fives) {
            spawn_bolt_by_value(moby, pos, vel, flags, 5, counted);
            fives--;
        } else {
            spawn_bolt_by_value(moby, pos, vel, flags, 1, counted);
            ones--;
        }
    }
}
/* ---- Time ---- */

extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float inv_frame_scale MACRO_ADDR;
extern float g_frame_time_cube MACRO_ADDR;
extern int frame_scale_fifths MACRO_ADDR;
extern float frame_delta_time MACRO_ADDR;
extern int pal_mode MACRO_ADDR;

/* Sets what the code multiplies with so that all goes as fast at 60 Hz (`pal` 0) as at 50 Hz: the time of a frame in
   seconds and in ticks of 1/60 of a second, with their squares. docs/game/gameplay.md. */
void SetUpdateModeTiming(int pal) {
    if (!pal) {
        pal_mode = 0;
        frame_scale = 1.0f;
        g_frame_scale_sq = 1.0f;
        inv_frame_scale = 1.0f;
        g_frame_time_sq = 0.00027777778450399637f;
        g_frame_time_cube = 0.0000046296295295178425f;
        frame_scale_fifths = 5;
        g_frame_time = 0.01666666753590107f;
        frame_delta_time = 0.01666666753590107f;
    } else {
        pal_mode = 1;
        frame_scale = 1.2f;
        g_frame_scale_sq = 1.44f;
        inv_frame_scale = 0.8333333134651184f;
        g_frame_time = 0.020000001415610313f;
        g_frame_time_sq = 0.0004000000189989805f;
        g_frame_time_cube = 0.000007999999979801942f;
        frame_scale_fifths = 6;
        frame_delta_time = 0.019999999552965164f;
    }
}
/* Not a function: it is the second half of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_00262450);

/* ---- Walking about ---- */

/* One frame of walking about: straight on for a random time, then 45 to 150 degrees to one side. It turns home when it
   is too far away or something is in its way, and away from a hero who is near.
   `probe_height` is how far above the ground it looks for walls, and max_step the highest step it takes.
   BUG: it turns less the nearer the hero is. */
void update_object_wander_movement(Moby *moby, struct WanderState *wander, float probe_height, float max_step) {
    char *pos;
    float next[4];
    int is_free;
    int shortest;
    float dist;
    if (wander->wandering == 0) {
        pos = (char *)&moby->pos;
        wander->heading = wander->heading + randf_sym(DEG(45), DEG(150));
        wander->timer = random_int_between(wander->timer_min, wander->timer_max);
        wander->wandering = 1;
    } else {
        step_angle_toward_target(&moby->rot.z, 0, wander->heading, wander->turn_rate);
        if (FastDecTimer(&wander->timer) != 0)
            wander->wandering = 0;
        pos = (char *)&moby->pos;
    }
    qcopy(next, pos);
    next[0] = next[0] + FastCos(moby->rot.z) * wander->speed;
    next[1] = next[1] + FastSin(moby->rot.z) * wander->speed;
    is_free =
        move_moby_xy_with_collision_constraints(moby, pos, next, 0, probe_height, wander->radius, max_step, DEG(30));
    moby->pos.z = probe_ground_height(pos, 0, 0.5f);
    dist = vec_distance_xy(pos, &wander->home_x);
    if (is_free == 0 || wander->max_dist < dist) {
        wander->heading = fast_atan2(wander->home_x - moby->pos.x, wander->home_y - moby->pos.y);
        shortest = scale_ticks(30);
        wander->timer = random_int_between(shortest, scale_ticks(90));
        wander->wandering = 1;
    } else {
        Vec4 *hero_pos = &g_hero.motion.pos;
        dist = vec_distance_xy(pos, hero_pos);
        if (dist < wander->hero_avoid_dist) {
            dist = dist / wander->hero_avoid_dist;
            wander->heading = interpolate_angle(
                wander->heading, fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]),
                dist);
        }
    }
}

/* ---- Paths as walls ---- */

/* A path can be a wall, seen from above: it stands between two of its points unless w of both is 0. Mobys and bolts
   stay on their side of it. */

/* If the line from start to end crosses a wall. Works with x along the line, from 0 to 1, and y across it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/state/00261968.c, FUN_L00_00261968. */
s32 line_crosses_path(s32 path_index, Vec4 *start, Vec4 *end) {
    Vec4 direction;
    Vec4 across;
    Vec4 up;
    Vec4 first;
    Vec4 next;
    Vec4 *previous;
    Vec4 *current;
    LevelPath **path;
    s32 i;
    s32 offset;
    f32 crossing;
    f32 zero;

    /* KEPT: direction, across, up and first are read as one matrix. */
    i = 1;
    FastVecSub(&direction, end, start);
    direction.i[2] = 0;
    vec_scale_to_length(&direction, &direction, 1.0f / FastVecLength(&direction));
    clear_vector(&across);
    across.f[0] = direction.f[1];
    across.f[1] = -direction.f[0];
    clear_vector(&up);
    path = &level_paths[path_index];
    up.f[2] = 1.0f;
    FastVecSub(&first, &(*path)->points[0], start);
    transform_vector_by_basis(&first, &first, &direction);
    previous = &first;
    current = &next;
    if (i < (*path)->count) {
        offset = 32;
        zero = 0.0f;
        do {
            FastVecSub(current, (Vec4 *)((u8 *)*path + offset), start);
            transform_vector_by_basis(current, current, &direction);
            if (first.f[3] != zero || next.f[3] != zero) {
                if (next.f[1] * first.f[1] < 0.0f) {
                    crossing = (first.f[0] - next.f[0]) / (first.f[1] - next.f[1]) * -next.f[1] + next.f[0];
                    if (crossing > 0.0f && crossing < 1.0f)
                        return 1;
                }
            }
            qcopy(previous, current);
            i++;
            offset += 16;
        } while (i < (*path)->count);
    }
    return 0;
}

/* As line_crosses_path, and writes to `crossing` where the line from start to end crosses the wall first, or `end` when
   it does not. Returns whether it does. */
int find_path_crossing(int path_index, void *start, void *end, void *crossing) {
    float direction[4], across[4], up[4], first[4], after[4];
    float best;
    float zero;
    int found = 0;
    int i = 1;
    int offset;
    float *previous;
    float *current;
    FastVecSub(direction, end, start);
    direction[2] = 0;
    vec_scale_to_length(direction, direction, 1.0f / FastVecLength(direction));
    clear_vector(across);
    across[0] = direction[1];
    across[1] = -direction[0];
    clear_vector(up);
    up[2] = 1.0f;
    best = 1.0f;
    FastVecSub(first, (char *)level_paths[path_index] + 16, start);
    transform_vector_by_basis(first, first, direction);
    previous = first;
    current = after;
    if (i < level_paths[path_index]->count) {
        offset = 32;
        zero = 0.0f;
        do {
            FastVecSub(current, (char *)level_paths[path_index] + offset, start);
            transform_vector_by_basis(current, current, direction);
            if (first[3] != zero || after[3] != zero) {
                if (after[1] * first[1] < 0.0f) {
                    float along = (first[0] - after[0]) / (first[1] - after[1]) * -after[1] + after[0];
                    if (along > 0.0f && along < best) {
                        best = along;
                        found = 1;
                        qcopy(previous, current);
                        goto next;
                    }
                }
            }
            qcopy(previous, current);
        next:
            i++;
            offset += 16;
        } while (i < level_paths[path_index]->count);
    }
    lerp_vector(crossing, start, end, best);
    return found;
}
LINKER_REMNANT("asm/overlays", func_L00_00262DE8);


/* Pushes a point out of a wall until it is `distance` away from it, on the side where it is. Writes the new place to
   `out` and returns 1, or 0 when it was far enough away.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/state/00261968.c, FUN_L00_00261d78. */
s32 push_point_out_of_path(f32 distance, s32 path_index, Vec4 *point, Vec4 *out) {
    Vec4 from_point;
    Vec4 push;
    Vec4 place;
    Vec4 segment;
    Vec4 along;
    Vec4 cross;
    Vec4 beside;
    LevelPath **path;
    s32 i;
    s32 found;

    found = 0;
    qcopy_nc(&place, point);
    for (i = 0; i < level_paths[path_index]->count - 1; i++) {
        path = &level_paths[path_index];
        if ((*path)->points[i].w == 0.0f && (*path)->points[i + 1].w == 0.0f)
            continue;
        FastVecSub(&from_point, &place, &(*path)->points[i]);
        from_point.i[2] = 0;
        FastVecSub(&segment, &(*path)->points[i + 1], &(*path)->points[i]);
        segment.i[2] = 0;
        vec_scale_to_length(&along, &segment, 1.0f);
        FastVecCross(&cross, &from_point, &along);
        if (distance < absolute_float(cross.f[2]))
            continue;
        {
            f32 length = FastVecLength(&segment);
            f32 projection = FastVecDot(&from_point, &along);
            if (length < projection || projection < 0.0f) {
                /* Past an end of this piece: away from its first point. The next piece does the same for the other end.
                   */
                if (!(FastVecLength(&from_point) < distance))
                    continue;
                found = 1;
                vec_scale_to_length(&push, &from_point, distance);
                FastVecAdd(&place, &push, &(*path)->points[i]);
                place.f[2] = point->f[2];
            } else {
                found = 1;
                vec_scale_to_length(&beside, &along, projection);
                FastVecSub(&push, &from_point, &beside);
                vec_scale_to_length(&push, &push, distance);
                FastVecAdd(&push, &push, &beside);
                FastVecAdd(&place, &push, &(*path)->points[i]);
                place.f[2] = point->f[2];
            }
        }
    }
    if (found)
        qcopy(out, &place);
    return found;
}
extern Vec4 hero_gravity_dir;
extern void vec_scale_to_length_r3(f32, Vec4 *, Vec4 *) __asm__("func_L00_001FF4B0");

/* As push_point_out_of_path, for the hero, who can also walk on walls and ceilings: not seen from above, but along
   their gravity.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/state/00261968.c, FUN_L00_00262030. */
s32 push_point_out_of_path_by_gravity(f32 distance, s32 path_index, Vec4 *point, Vec4 *out) {
    Vec4 from_point;
    Vec4 push;
    Vec4 place;
    Vec4 segment;
    Vec4 along;
    Vec4 cross;
    Vec4 part;
    LevelPath *path;
    Vec4 *gravity;
    Vec4 *current;
    s32 next;
    s32 i;
    s32 offset;
    Vec4 *saved_out;
    s32 found;
    f32 original_height;
    f32 length;
    f32 projection;

    found = 0;
    saved_out = out;
    qcopy(&place, point);
    path = level_paths[path_index];
    offset = (s32)&hero_gravity_dir;
    original_height = FastVecDot(&place, (Vec4 *)offset);
    i = 0;
    if (path->count - 1 > found) {
        gravity = (Vec4 *)offset;
        do {
            offset = i << 4;
            next = i + 1;
            if (((Vec4 *)((u8 *)path + offset + 16))->f[3] != 0.0f || path->points[next].w != 0.0f) {
                current = (Vec4 *)((u8 *)path + (offset + 16));
                FastVecSub(&from_point, &place, current);
                FastVecSub(&segment, (Vec4 *)((u8 *)path + (offset + 32)), current);
                projection = FastVecDot(&from_point, gravity);
                vec_scale_to_length_r3(projection, &part, gravity);
                FastVecSub(&from_point, &from_point, &part);
                projection = FastVecDot(&segment, gravity);
                vec_scale_to_length_r3(projection, &part, gravity);
                FastVecSub(&segment, &segment, &part);
                vec_scale_to_length_r3(1.0f, &along, &segment);
                FastVecCross(&cross, &from_point, &along);
                length = absolute_float(FastVecDot(&cross, gravity));
                if (distance < length)
                    goto next_piece;
                length = FastVecLength(&segment);
                projection = FastVecDot(&from_point, &along);
                if (length < projection || projection < 0.0f) {
                    length = FastVecLength(&from_point);
                    if (!(length < distance))
                        goto next_piece;
                    vec_scale_to_length_r3(distance, &push, &from_point);
                    FastVecAdd(&place, &push, current);
                    found = 1;
                } else {
                    found = 1;
                    vec_scale_to_length_r3(projection, &part, &along);
                    FastVecSub(&push, &from_point, &part);
                    vec_scale_to_length_r3(distance, &push, &push);
                    FastVecAdd(&push, &push, &part);
                    FastVecAdd(&place, &push, current);
                }
            }
        next_piece:
            i = next;
        } while (i < path->count - 1);
    }
    if ((i = found)) {
        projection = FastVecDot(&place, &hero_gravity_dir);
        vec_scale_to_length_r3(original_height - projection, &segment, &hero_gravity_dir);
        FastVecAdd(saved_out, &place, &segment);
    }
    return found;
}

/* ---- Going along a path ---- */

extern s32 truncate_float_to_s32(f32);

/* The place that is `dist` along a path whose points are all `spacing` apart. Also gives the number of the point before
   it, and how far it is past that. Past the end it is the last point, and from one `spacing` before the
   start the first one.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/state/00261968.c, FUN_L00_00262360. */
void path_sample_at_distance(LevelPath *path, s32 *point_out, f32 *along, Vec4 *out, f32 dist, f32 spacing) {
    Vec4 way;
    s32 point;

    point = truncate_float_to_s32(dist / spacing);
    *point_out = point;
    if (point >= path->count - 1) {
        *point_out = path->count - 1;
        *along = 0.0f;
        out->q = ((Vec4 *)path->points + *point_out)->q;
        return;
    }
    if (point < 0) {
        *point_out = 0;
        *along = 0.0f;
        out->q = ((Vec4 *)path->points + *point_out)->q;
        return;
    }
    *along = dist - IntToFloat(point) * spacing;
    FastVecSub(&way, &path->points[*point_out + 1], &path->points[*point_out]);
    out->q = way.q;
    vec_scale_to_length(out, out, *along);
    FastVecAdd(&way, out, &path->points[*point_out]);
    out->q = way.q;
}

/* Turns a moby by three angles, around its own axes, on top of the way it stands: the axes of `turn` are
   taken as places in the moby (multiply_matrix sends each row of its last matrix through the one before). */
void turn_moby_by_angles(char *moby, float x, float y, float z) {
    float angles[3];
    float turn[16], matrix[16];
    angles[0] = x;
    angles[1] = y;
    angles[2] = z;
    euler_to_matrix(turn, angles);
    euler_to_matrix(matrix, &((Moby *)moby)->rot);
    multiply_matrix(matrix, matrix, turn);
    matrix_to_euler(matrix, &((Moby *)moby)->rot);
}

/* ---- Trails of copies ---- */

/* Starts a trail behind a moby (structs/hero.h, MobyTrail), if it is not on yet. It has no copies then. */
void start_moby_trail(int moby, struct MobyTrail *trail) {
    if (trail->active == 0) {
        trail->source = (struct Moby *)moby;
        trail->active = 1;
        trail->count = 0;
        trail->copy_count = 0;
        trail->head = 0;
    }
}

#define TRAIL_FRAMES 8
#define TRAIL_COPIES 4

/* Adds a copy to a trail: a moby of the same class with this alpha that is where the source was `delay` - 1 frames
   ago. `delay` is 1 to 8. */
void add_moby_trail_copy(struct MobyTrail *trail, int alpha, int delay) {
    if (trail->copy_count != TRAIL_COPIES) {
        if (delay < TRAIL_FRAMES + 1) {
            Moby *copy = CreateMoby(trail->source->oclass);
            if (copy != 0) {
                copy->draw_dist = trail->source->draw_dist;
                copy->light = trail->source->light;
                copy->visible = 1;
                copy->flags = MOBY_NO_UPDATE | 0x808;
                copy->update_dist = 0;
                copy->collision = 0;
                if (copy->oclass == MOBY_CLASS_RATCHET)
                    copy->lod_dist = 0;
                copy->alpha = alpha;
                trail->delay[trail->copy_count] = delay;
                trail->copy_fade[trail->copy_count] = alpha;
                trail->copies[trail->copy_count] = copy;
                trail->copy_count = trail->copy_count + 1;
            }
        }
    }
}
extern void end_moby_trail(struct MobyTrail *trail);

/* One frame of a trail: keeps where the source is, and puts each copy where the source was, with the pose that it has
   now. With `fade` all copies lose that much alpha, and the trail ends when none is left. It ends too when the source
   is gone.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay_state_00261968.c, FUN_L00_00262608. */
void update_moby_trail(struct MobyTrail *trail, int fade) {
    Moby *source;
    Moby *copy;
    int head, i, then, done;
    if (!trail->active)
        return;
    source = trail->source;
    if (!source || source->state == MOBY_FREE || source->state == MOBY_DELETED) {
        end_moby_trail(trail);
        return;
    }
    head = trail->head;
    qcopy(&trail->pos[head], &source->pos);
    qcopy(&trail->rot[head], &source->rot);
    trail->head = (head + 1) % TRAIL_FRAMES;
    if (++trail->count > TRAIL_FRAMES)
        trail->count = TRAIL_FRAMES;
    for (i = 0; i < trail->copy_count; i++) {
        int delay;
        if (trail->count >= (delay = trail->delay[i])) {
            copy = trail->copies[i];
            then = (trail->head - delay + TRAIL_FRAMES) % TRAIL_FRAMES;
            copy->seq = trail->source->seq;
            copy->next_seq = trail->source->next_seq;
            copy->frame = trail->source->frame;
            copy->next_frame = trail->source->next_frame;
            copy->anim_time = trail->source->anim_time;
            update_moby_animation_state(copy);
            qcopy(&copy->pos, &trail->pos[then]);
            qcopy(&copy->rot, &trail->rot[then]);
            moby_build_matrix(copy);
        }
    }
    if (fade) {
        done = 1;
        for (i = 0; i < trail->copy_count; i++) {
            Moby *fading = trail->copies[i];
            if (fading) {
                int alpha = fading->alpha;
                int left = alpha;
                if (fade < alpha)
                    alpha = fade;
                left -= alpha;
                fading->alpha = left;
                if ((unsigned char)left)
                    done = 0;
            }
        }
        if (done)
            end_moby_trail(trail);
    }
}

/* Ends a trail: takes its copies away. */
void end_moby_trail(struct MobyTrail *trail) {
    int i;
    if (trail->active != 0) {
        for (i = 0; i < trail->copy_count; i++) {
            int *copy = (int *)trail->copies + i;
            if (*copy != 0) {
                DeleteMoby(*copy);
                *copy = 0;
            }
        }
        trail->active = 0;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_00263938);

/* ---- Turning a joint, bobbing ---- */

extern float spring_angle_v(char *, char *, float, float, float, float, int) __asm__("func_L00_0025CCF0");

/* One frame of a JointTurn (structs/joint_turn.h): turns `joint` of a moby towards the goal with a spring, and scales
   it. The goal and the scale are for this frame only; without a new goal the joint goes back, and the manipulator comes
   off when it is there. The manipulator moves over when it was on another moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay_state_00261968.c, FUN_L00_002628d8. */
void update_joint_turn(int moby, JointTurn *turn, int joint, float stiffness, float damping) {
    unsigned char *old = *(unsigned char **)&turn->moby;
    float scale;
    if (!old) {
        *(int *)&turn->moby = moby;
    } else if ((int)old != moby) {
        if (turn->manipulator.attached && ((Moby *)old)->state < 127)
            DetachManipulator((int)old, turn);
        turn->manipulator.attached = 0;
        *(int *)&turn->moby = moby;
    }
    if (turn->roll == 0.0f && turn->pitch == 0.0f && turn->yaw == 0.0f && turn->scale == 1.0f &&
        absolute_float(turn->rot[0]) < 0.005f && absolute_float(turn->rot[1]) < 0.005f &&
        absolute_float(turn->rot[2]) < 0.005f) {
        if (turn->manipulator.attached)
            DetachManipulator(moby, turn);
        return;
    }
    spring_angle_v((char *)turn->rot, (char *)turn->velocity, turn->roll, stiffness, damping, 0.0f, 0);
    spring_angle_v((char *)&turn->rot[1], (char *)&turn->velocity[1], turn->pitch, stiffness, damping, 0.0f, 0);
    spring_angle_v((char *)&turn->rot[2], (char *)&turn->velocity[2], turn->yaw, stiffness, damping, 0.0f, 0);
    if (!turn->manipulator.attached)
        AttachManipulator(moby, joint, turn);
    build_quaternion_from_axis_rotations(&turn->manipulator.quat, &turn->rot[0]);
    scale = turn->scale;
    turn->manipulator.scale.f[0] = scale;
    turn->manipulator.scale.f[1] = scale;
    turn->manipulator.scale.f[2] = scale;
    clear_vector(&turn->roll);
    turn->scale = 1.0f;
}

/* Lets a moby bob up and down: moves it to a sine of `phase` times `size`, which `offset` keeps, and the phase on by
   `step`. Its height may change in other ways too. */
void bob_moby(float size, float step, Moby *moby, float *phase, float *offset) {
    float height;
    *phase = FastAddRots(*phase, step);
    moby->pos.z -= *offset;
    height = FastSin(*phase) * size;
    *offset = height;
    moby->pos.z += height;
}

/* Lets a moby (its record as floats) wobble: leans it by up to `size`, as a sine of `phase`, to a side that goes round
   with `direction`. */
void wobble_moby(float *moby, float *phase, float *direction, float size, float phase_step, float direction_step) {
    moby[16] = size * FastSin(*phase) * FastSin(*direction); /* Moby.rot.x */
    moby[17] = size * FastSin(*phase) * FastCos(*direction); /* Moby.rot.y */
    *phase = FastAddRots(*phase, phase_step);
    *direction = FastAddRots(*direction, direction_step);
}

/* Writes to `out` the place that is `length` away from `from` in a direction. */
void AddSphericalOffset(void *out, void *from, float length, float yaw, float pitch) {
    typedef float W[4] __attribute__((aligned(16)));
    W offset;
    BuildSphericalOffset(offset, length, yaw, pitch);
    FastVecAdd(out, offset, from);
}

extern void queue_dialogue_message(int, int);
extern char l00_planet_unlock_dialogue_message_ids[];
#define PLANETS 19

typedef struct {
    int text[PLANETS];
} PlanetTexts;

/* Shows the message that the hero has the coordinates of a planet. */
void queue_planet_unlock_message(int level) {
    PlanetTexts texts = *(PlanetTexts *)l00_planet_unlock_dialogue_message_ids;
    if (level < 0)
        level = 0;
    if (level > PLANETS - 1)
        level = PLANETS - 1;
    queue_dialogue_message(texts.text[level], scale_ticks(1180));
}
LINKER_REMNANT("asm/overlays", func_L00_00264130);

/* ---- Auto-aim and the height map ---- */

extern struct Moby *updated_mobys MACRO_ADDR;
extern u8 level_camera_pos_r[] __asm__("D_L00_00166EC0"); /* where the camera is */

void BuildSphericalOffset_v(Vec4 *, float, float, float) __asm__("func_00215C00");

int coll_line_v(void *, Vec4 *, int, void *, int) __asm__("func_L00_001EFFF0");

#define AIM_NEAR 7.5f

/* Finds what a shot from `pos_in` along `dir_in` should go for. Writes the yaw and the pitch to it, or those of the
   direction itself when there is nothing.

   The first enemy in the list that is nearer than 7.5 and less than 60 degrees off to the side of the hero, up or down
   is taken at once. Of the others it is the nearest that the camera can see and that is less than max_angle away from
   the direction; the angle is less for a large one, and half of the slope that the hero stands on counts too.
   BUG: aim_height is not written for the near one, and not when there is nothing.
   BUG: after the first find, the angle is measured from the way to that one, as `yaw` and `pitch` hold it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002630b8.c, FUN_L00_002630c8. */
struct Moby *select_auto_aim_target_moby(void *shooter, Vec4 *pos_in, Vec4 *dir_in, f32 *yaw, f32 *pitch,
                                         f32 *aim_height, f32 max_angle) {
    Vec4 pos, dir, target, ahead;
    Vec4 *pos_ptr = &pos, *dir_ptr = &dir;
    struct Moby *best = 0;
    f32 best_dist = 10000.0f;
    struct Moby *m;

    pos.q = pos_in->q;
    dir.q = dir_in->q;
    *yaw = fast_atan2(dir_ptr->f[0], dir_ptr->f[1]);
    *pitch = -fast_atan2(vector_length_xy(dir_ptr), dir_ptr->f[2]);

    for (m = updated_mobys; m != 0; m = m->next) {
        MobyTargetInfo *info;
        f32 to_yaw, to_pitch, dist, angle;
        if ((s8)m->state < 0) /* MOBY_GONE */
            continue;
        qcopy(&target, &m->pos);
        info = get_moby_target_info_lvl(m);
        if (info)
            target.f[2] += info->aim_height;
        else
            target.f[2] += 0.5f;
        if (!(m->flags & MOBY_IS_TARGET) || !m || !m->pclass || m->pclass->type != MOBY_TYPE_CREATURE)
            continue;
        to_yaw = fast_atan2(target.f[0] - pos_ptr->f[0], target.f[1] - pos_ptr->f[1]);
        to_pitch = fast_atan2(vec_distance_xy(pos_ptr, &target), target.f[2] - pos_ptr->f[2]);
        dist = fast_vec_dist(pos_ptr, &target);
        if (dist < AIM_NEAR &&
            FastDiffRots(g_hero.moby->rot.z,
                         fast_atan2(m->pos.x - g_hero.motion.pos.f[0], m->pos.y - g_hero.motion.pos.f[1])) < DEG(60) &&
            absolute_float(to_pitch) < DEG(60)) {
            *pitch = -to_pitch;
            *yaw = to_yaw;
            return m;
        }
        if (best_dist < dist)
            continue;
        /* The angle between the direction and the way to the target: from the distance between their ends, which are
           both `dist` away. */
        BuildSphericalOffset_v(&ahead, dist, *yaw, *pitch + g_hero.ground_pitch.f * 0.5f);
        FastVecAdd(&ahead, &ahead, pos_ptr);
        angle = FastArcSin(fast_vec_dist(&ahead, &target) / (dist + dist));
        angle = angle + angle;
        if (max_angle < angle && info) {
            f32 radius = IntToFloat(info->radius << 3) * 0.125f;
            f32 half_width = FastArcSin(radius / dist);
            if (radius < dist)
                angle -= half_width;
        }
        if (angle < max_angle && !coll_line_v(level_camera_pos_r, &target, COLL_NO_SHAPES | COLL_MOVES, shooter, 0)) {
            best = m;
            best_dist = dist;
            *pitch = -to_pitch;
            *yaw = to_yaw;
            if (info)
                *aim_height = info->aim_height;
            else
                *aim_height = 0.5f;
        }
    }
    return best;
}
typedef struct {
    float f[4];
} V __attribute__((aligned(16)));
extern int height_map_width MACRO_ADDR;
extern unsigned char *height_map_data MACRO_ADDR; /* a byte for each square of 1 by 1, 0 is the highest */
extern float height_map_min_height MACRO_ADDR, height_map_max_height MACRO_ADDR;

/* The height of the ground at a place, from the height map of the level: quick, but only in steps. The place must be
   inside the map. */
float ground_height_at(V *place_in) {
    V place = *place_in;
    int y = (int)place.f[1];
    int x = (int)place.f[0];
    float depth = (float)(height_map_data + height_map_width * y)[x] / 255.0f;
    return (height_map_max_height - height_map_min_height) * (1.0f - depth) + height_map_min_height;
}

/* ---- Particles ---- */

extern CameraSystem gCameraLvl;
extern V level_coll_hit_point;

/* A drop of rain splashes on the ground at a place: the height map says about where that is, and a line down finds it.
   Not when it is more than 5 above the camera. The splash is clearer the further away it is. BUG: from 60 units on its
   alpha starts again from 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_entities_002630b8.c, FUN_L00_002634f8. */
void spawn_rain_splash(V *place) {
    V from, to, from_camera;
    float map_step, height;
    CameraSystem *camera;
    map_step = (height_map_max_height - height_map_min_height) * (1.0f / 256.0f);
    from = *place;
    height = ground_height_at(&from) + map_step;
    camera = &gCameraLvl;
    from.f[2] = height;
    if (height < camera->pos.f[2] + 5.0f) {
        to = from;
        to.f[2] = to.f[2] - (map_step + map_step);
        if (coll_line(&from, &to, COLL_NO_SHAPES | COLL_BOTH_SIDES, 0, 0)) {
            FastVecSub(&from_camera, &level_coll_hit_point, &camera->pos);
            spawn_ground_splash_particle((char *)&level_coll_hit_point,
                                         (unsigned char)(int)(vector_length_xy(&from_camera) / 60.0f * 191.0f + 64.0f));
        }
    }
}
typedef int u128 __attribute__((mode(TI)));

extern float level_camera_pos[]; /* where the camera is */
extern float camera_glow_corners[]; /* four, with x 0, and y and z 1 or -1 */

/* Draws a round glow that faces the camera, `nearer` in front of a place so that what is there does not hide it. */
void draw_glow_facing_camera(float *place_in, int color, float size, float nearer) {
    WorldQuad quad;
    u128 zero = 0;
    float up[4];
    float to_camera[4], side[4], glow_up[4], place[4], offset[4]; /* KEPT: the first four are read as one matrix. */
    float one = 1.0f;
    int i;
    float *corner;
    float *from;
    *(u128 *)up = zero;
    up[2] = one;
    up[3] = one;
    quad.tex0 = GetEffectTex(11);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.uv[0][0] = 0;
    quad.uv[0][1] = 0;
    quad.uv[1][0] = 0;
    quad.uv[1][1] = one;
    quad.uv[2][0] = one;
    quad.uv[2][1] = 0;
    quad.uv[3][0] = one;
    quad.uv[3][1] = one;
    qcopy(place, place_in);
    FastVecSub(to_camera, level_camera_pos, place);
    vec_scale_to_length(to_camera, to_camera, one);
    FastVecCross(side, to_camera, up);
    vec_scale_to_length(side, side, one);
    FastVecCross(glow_up, side, to_camera);
    FastVecScale(offset, to_camera, nearer);
    FastVecAdd(place, place, offset);
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    from = camera_glow_corners;
    corner = quad.corner[0];
    for (i = 3; i >= 0; i--) {
        FastVecScale(corner, from, size);
        from += 4;
        transform_vector(corner, corner, to_camera);
        corner += 4;
    }
    draw_world_quad(&quad, 0, 0);
}
LINKER_REMNANT("asm/overlays", func_L00_00264860);
extern u8 veldin1_zero_vec_r[] __asm__("D_L00_0015F660") MACRO_ADDR;

/* The glow of an infobot for a frame, a bit behind its joint 0: two red lights that stay a tenth of a second, and five
   small white ones that turn. `open` (the length of an axis of that joint) makes them larger, from 0 to 1.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002630b8.c, FUN_L00_002637f8. */
void spawn_infobot_glow(struct Moby *m) {
    Vec4 matrix[4];
    Vec4 pos;
    Vec4 behind;
    f32 open, range, size, offset;
    s32 count;
    s32 state;
    Particle *part;
    if (m->oclass == MOBY_CLASS_INFOBOT && m != 0) {
        get_moby_joint_matrix_in_level(m, 0, matrix);
        open = FastVecLength(matrix) / 1.026f;
        if (1.0f < open)
            open = 1.0f;
        {
            s32 max_alpha;
            offset = open * -0.025f + -0.025f;
            size = open * 44000.0f + 6000.0f;
            range = open * 0.02f + 0.01f;
            state = GLOW_FADES_OUT_FROM_MAX;
            vec_scale_to_length(&behind, &matrix[2], offset);
            FastVecAdd(&pos, &matrix[3], &behind);
            max_alpha = 80;
            count = 1;
            do {
                s32 spin;
                spin = random_integer_below(16);
                if (random_integer_below(2) != 0)
                    spin = -spin;
                part =
                    spawn_drifting_glow_particle(&pos, range, 1.0f, 0.75f, spin, veldin1_zero_vec_r, size, 0x503030ff);
                if (part) {
                    DriftingGlowData *data = (DriftingGlowData *)part->data;
                    part->timer = scale_ticks(6);
                    data->state = state;
                    data->max_alpha = max_alpha;
                    data->max_timer = part->timer;
                }
                count--;
            } while (count >= 0);
        }
        {
            s32 max_alpha;
            offset = open * -0.015000001f + -0.01f;
            size = open * 25000.0f + 5000.0f;
            range = open * 0.015000001f + 0.01f;
            state = GLOW_FADES_OUT_FROM_MAX;
            max_alpha = 127;
            vec_scale_to_length(&behind, &matrix[2], offset);
            FastVecAdd(&pos, &matrix[3], &behind);
            count = 4;
            do {
                part = spawn_drifting_glow_particle(&pos, range, 1.0f, 1.0f, 16, veldin1_zero_vec_r, size, 0x7fffffff);
                if (part) {
                    DriftingGlowData *data = (DriftingGlowData *)part->data;
                    part->timer = scale_ticks(2);
                    part->spin = random_integer_below(255);
                    data->state = state;
                    data->max_alpha = max_alpha;
                    data->max_timer = part->timer;
                }
                count--;
            } while (count >= 0);
        }
    }
}
/* ---- Big heads ---- */

extern unsigned char gCheats[] MACRO_ADDR;

/* The cheat for enemies with big heads, for a moby whose head nothing else turns: scales a joint while the cheat is on,
   and takes the manipulator off when it is not. */
void apply_big_head_cheat(float scale, int moby, int joint, Manip *manip) {
    if (gCheats[CHEAT_BIG_HEAD_ENEMIES] != 0) {
        if (manip->attached == 0) {
            AttachManipulator(moby, joint, manip);
        }
        manip->scale.f[0] = scale;
        manip->scale.f[1] = scale;
        manip->scale.f[2] = scale;
    } else if (manip->attached != 0) {
        DetachManipulator(moby, manip);
    }
}

/* The same cheat for a head that update_joint_turn turns: this sets the scale for the next frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/002630b8.c, FUN_L00_00263b38.
   */
void set_joint_turn_cheat_scale(JointTurn *turn, float scale) {
    if (gCheats[CHEAT_BIG_HEAD_ENEMIES]) {
        turn->scale = scale;
        return;
    }
    turn->scale = 1.0f;
}

/* Gives a head that update_joint_turn turns its normal size. */
void reset_joint_turn_scale(JointTurn *turn) {
    turn->scale = 1.0f;
}
LINKER_REMNANT("asm/overlays", func_L00_00264BD8);

extern void *spawn_drifting_glow_particle_c(void *, int, void *, float, float, float, float,
                                            int) __asm__("func_L00_0026DEA0");

/* The flame of an engine for a frame: two orange lights at one place that stay half a second, and three white ones at
   another that stay a tenth. Both fly with `vel`.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_entities_002630b8.c, FUN_L00_00263b70. */
void spawn_engine_flame(void *orange_pos, void *white_pos, void *vel, float orange_size, float white_size) {
    Particle *part;
    DriftingGlowData *data;
    int i, j, spin;
    for (i = 0; i < 2; i++) {
        int random = random_integer_below(16);
        part = spawn_drifting_glow_particle_c(orange_pos, random_integer_below(2) == 0 ? random : -random, vel, 0.1f,
                                              1.0f, 0.9f, orange_size, 0x7F204080);
        if (part) {
            data = (DriftingGlowData *)part->data;
            part->timer = scale_ticks(30);
            part->draw_range = truncate_float_to_s32(4.0f) + 64;
            data->state = GLOW_FADES_OUT_FROM_MAX;
            data->max_alpha = 127;
            data->max_timer = part->timer;
        }
    }
    spin = 16;
    for (j = 0; j < 3; j++) {
        part = spawn_drifting_glow_particle_c(white_pos, spin, vel, 0.05f, 1.0f, 0.97f, white_size, 0x7FFFFFFF);
        spin = -spin;
        if (part) {
            data = (DriftingGlowData *)part->data;
            part->draw_range = truncate_float_to_s32(4.0f) + 64;
            part->timer = scale_ticks(6);
            part->spin = random_integer_below(255);
            data->state = GLOW_FADES_OUT_FROM_MAX;
            data->max_alpha = 127;
            data->max_timer = part->timer;
        }
    }
}

/* ---- Messages ---- */

extern int banner_frames_left MACRO_ADDR; /* frames that the message still shows */
extern char level_banner_text[];

/* Shows a text of the game (enums/text_id.h) as a message on the screen, for so many frames; -1 is three seconds. */
void queue_dialogue_message(int text, int frames) {
    if (frames == -1) {
        frames = scale_ticks(180);
    }
    libc_strcpy(level_banner_text, msg_string(text));
    banner_frames_left = frames;
}
extern char level_banner_text[] NOT_SDA;

/* As queue_dialogue_message, with a text that has a place for a number or another text in it. */
void queue_formatted_dialogue_message(int text, int value, int frames) {
    if (frames == -1)
        frames = scale_ticks(180);
    sprintf(level_banner_text, msg_string(text), value);
    banner_frames_left = frames;
}

/* ---- Pieces of what breaks ---- */

/* A piece on its way (tumbling_part_update in follow_camera.c moves it). */
typedef struct BreakPieceVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 spin; /* 0x10 per frame, around x, y and z */
    Vec4 middle; /* 0x20 in the space of the piece: it turns around this. w: its radius, for the collision */
    s32 life; /* 0x30 frames until it explodes, or fades out */
    s32 flags; /* 0x34 PIECE_... */
    f32 gravity; /* 0x38 per frame */
} BreakPieceVars;

#define PIECE_FADES 1 /* it does not explode */
#define PIECE_GOLD 2 /* a small explosion of gold (spawn_small_gold_explosion) */

extern float veldin1_zero_vec[] MACRO_ADDR;
extern void *SpawnBreakFragment(char *source, int class, float *pos, void *rot, int life, int flags, float *velocity,
                                float *spin, float gravity, float *middle);

#define BREAK_POINTS 16

/* A moby breaks: makes `count` pieces at its place, of the classes from `first_class` on, and then up to small_count
   small ones at random points of it, each of one of the small_classes
   classes from first_small on. With `gold` they end in a small gold explosion.
   small_count must not be over BREAK_POINTS: nothing looks at that.
   BUG: with a first_class of 0 there are no small pieces either.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_entities_002630b8.c, FUN_L00_00263e30. */
void spawn_moby_break_fragments(char *moby, int first_class, int count, int first_small, int small_classes,
                                int small_count, int gold) {
    char points[BREAK_POINTS * 16] __attribute__((aligned(16)));
    float rot[4] __attribute__((aligned(16)));
    int flags = 0;
    int i, found;
    if (gold) {
        flags = PIECE_GOLD;
    }
    if (first_class > 0) {
        if (count > 0)
            for (i = 0; i < count; i++) {
                SpawnBreakFragment(moby, first_class + i, (float *)&((Moby *)moby)->pos, &((Moby *)moby)->rot, 0, flags,
                                   veldin1_zero_vec, veldin1_zero_vec, 0.0f, veldin1_zero_vec);
            }
    }
    if (first_class > 0 && small_classes > 0) {
        found = get_random_points_in_moby(moby, small_count, points, (void *)65535, 1000.0f);
        if (found) {
            for (i = 0; i < small_count && i < found; i++) {
                clear_vector(rot);
                rot[0] = random_angle_radians();
                rot[1] = random_angle_radians();
                rot[2] = random_angle_radians();
                SpawnBreakFragment(moby, first_small + random_integer_below(small_classes), (float *)(points + i * 16),
                                   rot, 0, flags, veldin1_zero_vec, veldin1_zero_vec, 0.0f, veldin1_zero_vec);
            }
        }
    }
}

#define CLASS_SCALE(moby) (*(float *)(*(char **)&(moby)->pclass + 36)) /* KEPT: MobyClass.scale */

/* Makes a piece of a moby, as large as this is, and in its light. What is 0 gets a random value: a life of 1 to 2
   seconds, a velocity of 2 to 4 units a second to a side and 5 to 8 up, a spin of half a turn to a turn a second, and
   the middle from the bounds of the class.
   BUG: `gravity` is not used: the variables of a new moby are 0, so the piece always gets a random one, 10 to 15. */
void *SpawnBreakFragment(char *source, int class, float *pos, void *rot, int life, int flags, float *velocity,
                         float *spin, float gravity, float *middle) {
    Moby *m = (Moby *)((char *)CreateMoby(class));
    BreakPieceVars *vars;
    float random[4];
    float size, yaw, speed, units;

    if (m != 0) {
        size = ((Moby *)source)->scale / CLASS_SCALE((Moby *)source);
        m->scale = CLASS_SCALE(m) * size;
        m->visible = 1;
        m->flags |= MOBY_OWN_MATRIX;
        vars = (BreakPieceVars *)m->pvars;
        *(long *)&m->light = *(long *)&((Moby *)source)->light;
        m->state = MOBY_RUNS;
        qcopy(&m->pos, pos);
        euler_rotation_basis(&m->rot_row0, rot);
        m->update_dist = 255;
        m->draw_dist = 128;
        m->collision = 0;
        if (life == 0)
            vars->life = truncate_float_to_s32(scale_frames(random_float_between(60.0f, 120.0f)));
        else
            vars->life = life;
        vars->flags = flags;
        if (vars->gravity == 0.0f)
            vars->gravity = random_float_between(10.0f, 15.0f) * g_frame_time_sq;
        else
            vars->gravity = gravity;
        if (FastVecLength(velocity) == 0.0f) {
            yaw = random_angle_radians();
            speed = random_float_between(2.0f, 4.0f) * g_frame_time;
            random[0] = FastCos(yaw) * speed;
            random[1] = FastSin(yaw) * speed;
            random[2] = 0.0f;
            random[2] = random_float_between(5.0f, 8.0f) * g_frame_time;
            qcopy(&vars->velocity, random);
        } else {
            qcopy(&vars->velocity, velocity);
        }
        if (FastVecLength(spin) == 0.0f) {
            float frame_time = g_frame_time;
            random_vector(random, frame_time * DEG(180), frame_time * DEG(360));
            qcopy(&vars->spin, random);
        } else {
            qcopy(&vars->spin, spin);
        }
        if (FastVecLength(middle) == 0.0f && middle[3] == 0.0f) {
            qcopy(random, *(char **)&m->pclass + 48); /* the bounds of the class, in its units */
            units = m->scale;
            units = units * (1.0f / 1024.0f);
            FastVecScale(random, random, units);
            random[3] = random[3] * units;
            qcopy(&vars->middle, random);
        } else {
            qcopy(&vars->middle, middle);
        }
        moby_build_matrix(m);
    }
    return (char *)m;
}

/* ---- Timed help messages ---- */

extern int help_message_frames_left MACRO_ADDR; /* 0: it stays until something takes it away */
extern int level_help_message_owner MACRO_ADDR; /* the number of the one that asked for it, 0 none */
/* KEPT: ints, read through `short` so that they come from $gp. */
extern short timed_hud_handle; /* the id of its HUD element, -1 none */
extern short level_help_message_id; /* the number of its text, 0 none; its setters give it to the text code too */
#define TIMED_HUD_HANDLE (*(int *)&timed_hud_handle)
#define HELP_TEXT_NUMBER (*(int *)&level_help_message_id)

/* One frame of the help message at the edge of the screen, as "press triangle to talk": counts its time down, and shows
   it as long as there is one. help_message_removal.c takes it away. */
void update_timed_help_message(void) {
    if (help_message_frames_left != 0) {
        help_message_frames_left = help_message_frames_left - 1;
        if (help_message_frames_left == 0) {
            level_help_message_owner = 0;
        }
    }
    if (level_help_message_owner == 0 || HELP_TEXT_NUMBER == 0) {
        TIMED_HUD_HANDLE = -1;
    } else if (TIMED_HUD_HANDLE == -1) {
        /* KEPT: init_hud_counter_short, as a place after another function. */
        TIMED_HUD_HANDLE = show_hud_element(HUD_SLOT_TEXT, 0, (void *)((char *)draw_morphoray_hud_meter + 832),
                                            update_text_hud, draw_text_hud, 0, 0);
    } else {
        hud_keep_visible(TIMED_HUD_HANDLE, 10);
    }
}
