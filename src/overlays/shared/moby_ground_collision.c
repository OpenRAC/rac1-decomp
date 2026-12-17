/* What many mobys of the levels use: softly turning and moving to a goal, walking on the ground and into walls, groups
   of mobys, sending hits and what they do, being thrown away by one, paths, colours, explosions, what an enemy aims at,
   and standing on something that moves. Starts at 0x00258BC8. */
#include "common.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/flash_light.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/item_def.h"
#include "structs/knockback.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "enums/item_id.h"
#include "structs/records.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/collision.h"
#include "structs/camera.h"
#include "structs/vector.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/effect_particle_updates.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "core/vu0/vector.h"
#include "asm_functions/shared_levels.h"
#include "core/libc/printf_rand.h"
#include "enums/hero_state.h"
#include "enums/ground_type.h"
#include "structs/spline.h"
extern char gold_weapon_purchased[];

/* A random number from lo to hi, both included. */
int random_int_between(int lo, int hi) {
    return ((func_001160D8() >> 16) & 0x7FFF) % (hi - lo + 1) + lo;
}

/* A random number from lo to hi, or from -hi to -lo. */
float randf_sym(float lo, float hi) {
    int v = func_001160D8() >> 16;
    float range = hi - lo;
    float value = lo + (float)(v & 4095) * range * (1.0f / 4096.0f);

    if (v & 1) {
        value = -value;
    }
    return value;
}

/* Writes a vector of random length between lo and hi, in a random direction. */
void random_vector(float *out, float lo, float hi) {
    float length = random_float_between(lo, hi);
    float yaw = random_angle_radians();
    float pitch = random_angle_radians();
    out[0] = FastCos(yaw) * FastSin(pitch) * length;
    out[1] = FastSin(yaw) * FastSin(pitch) * length;
    out[2] = FastCos(pitch) * length;
}

/* A soft curve through b (t = 0) and c (t = 1); a and d are the values before and after them. */
float cubic_hermite_scalar(float a, float b, float c, float d, float t) {
    float p = (d - c) - (a - b);
    float q = (a - b) - p;
    float t2 = t * t;
    float t3 = t2 * t;
    return p * t3 + q * t2 + (c - a) * t + b;
}

/* From angle x (t = 0) to angle y (t = 1) the short way round, slow at both ends. */
float interpolate_wrapped_angle_cosine_eased(float x, float y, float t) {
    float way = FastSubRots(y, x);
    float cosine = FastCos(t * DEG(180));
    return FastAddRots(x, way * ((1.0f - cosine) * 0.5f));
}

/* From vector a (t = 0) to vector b (t = 1), slow at both ends. */
void interpolate_vector_xyz_cosine_eased(void *out, void *a, void *b, float t) {
    float way[4];
    float ease;

    if (t == 0.0f) {
        qcopy(out, a);
        return;
    }
    if (t == 1.0f) {
        qcopy(out, b);
        return;
    }
    ease = (1.0f - FastCos(t * DEG(180))) * 0.5f;
    FastVecSub(way, b, a);
    FastVecScale(way, way, ease);
    FastVecAdd(out, a, way);
}

/* As interpolate_wrapped_angle_cosine_eased, for the three angles of a rotation. */
void interpolate_wrapped_rotations_cosine_eased(float *out, float *a, float *b, float t) {
    float ease = (1.0f - FastCos(t * DEG(180))) * 0.5f;
    out[0] = FastAddRots(a[0], FastSubRots(b[0], a[0]) * ease);
    out[1] = FastAddRots(a[1], FastSubRots(b[1], a[1]) * ease);
    out[2] = FastAddRots(a[2], FastSubRots(b[2], a[2]) * ease);
}

/* Turns an angle to a goal as a spring does: `accel` pulls it (all of it from 9 degrees away on), `damping` takes a
   part of the velocity away each frame, and max limits it (0: no limit). Returns the new angle. */
float SpringTurn(float *velocity, float angle, float goal, float accel, float damping, float max) {
    float way = FastSubRots(goal, angle);
    float pull = way / DEG(9);

    if (pull > 1.0f) {
        pull = 1.0f;
    } else if (pull < -1.0f) {
        pull = -1.0f;
    }
    *velocity = *velocity + (accel * pull - damping * *velocity);
    if (max != 0.0f) {
        if (*velocity > max) {
            *velocity = max;
        } else if (*velocity < -max) {
            *velocity = -max;
        }
    }
    if (absolute_float(way) < *velocity) {
        *velocity = absolute_float(way);
    } else if (*velocity < -absolute_float(way)) {
        *velocity = -absolute_float(way);
    }
    return FastAddRots(angle, *velocity);
}

/* SpringTurn for the yaw of a moby. */
void MobySpringTurn(Moby *m, float *velocity, float goal, float accel, float damping, float max) {
    float way = FastSubRots(goal, m->rot.z);
    float pull = way / DEG(9);

    if (pull > 1.0f) {
        pull = 1.0f;
    } else if (pull < -1.0f) {
        pull = -1.0f;
    }
    *velocity = *velocity + (accel * pull - damping * *velocity);
    if (max != 0.0f) {
        if (*velocity > max) {
            *velocity = max;
        } else if (*velocity < -max) {
            *velocity = -max;
        }
    }
    if (absolute_float(way) < *velocity) {
        *velocity = absolute_float(way);
    } else if (*velocity < -absolute_float(way)) {
        *velocity = -absolute_float(way);
    }
    m->rot.z = FastAddRots(m->rot.z, *velocity);
}

LINKER_REMNANT("asm/overlays", func_L00_00259418);
/* KEPT: the users of this one do arithmetic with `a`, in places that no other code can have an alias to. */
typedef struct {
    float a[4];
} AlignedVec __attribute__((aligned(16)));
extern CollisionHit coll_hit_result;

/* Is there ground between `above` over a place and `below` under it? Hits of mobys do not count when no_mobys is set. */
int probe_vertical_ground_collision(AlignedVec *pos, int ignored, int no_mobys, float above, float below) {
    AlignedVec top;
    AlignedVec bottom;
    int found;
    qcopy(&top, pos);
    top.a[2] += above;
    qcopy(&bottom, pos);
    bottom.a[2] -= below;
    if (bottom.a[2] < 0.0f) {
        bottom.a[2] = 0.0f;
    }
    found = coll_line(&top, &bottom, 0x22, ignored, 0);
    if (coll_hit_result.unk1C < 0) {
        found = 0;
    }
    if (no_mobys) {
        if (coll_hit_result.moby) {
            found = 0;
        }
    }
    return found;
}

extern Vec4 collision_hit_point;
extern Vec4 coll_hit_position;
extern float probe_ground_height_flag20_f(void *) __asm__("func_L00_0025A748");

extern int coll_line_p(void *, void *, int, void *, int) __asm__("func_L00_001EFFF0");

extern int coll_sphere_v(void *, float, int, void *) __asm__("func_L00_001F10E0");

/* Moves something from `old` to `pos` over the ground: along walls that are steeper than `slope` (the angle of the
   normal with the ground) and out of them, and back to `old` where the ground is more than max_step higher or lower
   (flag 1: only higher). Returns 1 when nothing was in the way. `old` gets the x and y of the new place. Flag 2 goes
   to the test of the way, and leaves out the pushing out of walls.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/math_interpolation_00257ef0.c, FUN_L00_00258490. */
int move_moby_xy_with_collision_constraints(void *ignored, Vec4 *old, Vec4 *pos, int flags, float height, float radius,
                                            float max_step, float slope) {
    Vec4 way;
    Vec4 ahead;
    Vec4 from;
    Vec4 end;
    Vec4 up;
    Vec4 middle;
    int free;
    int tries;
    int line_flag;
    float ground;
    float middle_height;
    float angle;
    CollisionHit *hit;
    float *normal;
    unsigned char *point;
    CollisionHit *result;

    free = 1;
    line_flag = flags & 2;
    pos->f[2] += height;
    ground = probe_ground_height_flag20_f(pos);
    pos->f[2] -= height;
    if (max_step < absolute_float(ground - old->f[2])) {
        if ((((flags ^ 1) & 1) && ground < old->f[2]) || old->f[2] < ground) {
            qcopy(pos, old);
            free = 0;
        }
    }
    FastVecSub(&way, pos, old);
    vec_scale_to_length(&ahead, &way, radius * 1.2f);
    up.q = 0;
    up.f[2] = height;
    FastVecAdd(&from, old, &up);
    FastVecAdd(&end, &from, &ahead);
    if (free && coll_line_p(&from, &end, line_flag | 0x24, ignored, 0)) {
        hit = &coll_hit_result;
        if (hit->unk1C > 0) {
            normal = hit->normal.f;
            if (slope <= fast_atan2(hit->normal.f[2], vector_length_xy(normal))) {
                hit->normal.i[2] = 0;
                sceVu0Normalize(normal, normal);
                {
                    float k = -way.f[0] * hit->normal.f[0] - way.f[1] * hit->normal.f[1];
                    if (0.0f < k) {
                        FastVecScale(normal, normal, k);
                        free = 0;
                        FastVecAdd(&way, &way, normal);
                    }
                }
            }
            FastVecAdd(pos, old, &way);
        }
    }
    if (!(flags & 2)) {
        middle_height = height + radius;
        point = (unsigned char *)&collision_hit_point;
        result = (CollisionHit *)(point - 32);
        tries = 0;
        do {
            qcopy(&middle, pos);
            middle.f[2] += middle_height;
            if (!coll_sphere_v(&middle, radius, COLL_SOLID, ignored)) {
                break;
            }
            angle = fast_atan2(vec_distance_xy(pos, point), result->point.f[2] - pos->f[2]);
            if (result->moby != 0 || slope < angle) {
                qcopy(pos, &coll_hit_position);
                free = 0;
                pos->f[2] -= middle_height;
            }
            tries++;
        } while (tries < 6);
    }
    pos->f[2] += height;
    ground = probe_ground_height_flag20_f(pos);
    pos->f[2] -= height;
    if (max_step < absolute_float(ground - old->f[2])) {
        if ((((flags ^ 1) & 1) && ground < old->f[2]) || old->f[2] < ground) {
            qcopy(pos, old);
            free = 0;
        }
    }
    old->f[0] = pos->f[0];
    old->f[1] = pos->f[1];
    return free;
}

/* Moves a moby by a step, as a ball of a radius whose middle is `height` over Moby.pos: out of what it hits, up to 6
   times, and up onto the ground. Returns 1 it touched something, 2 it stands on ground, 4 that ground is not steep,
   added together. `step` becomes what it moved by. */
int MoveMobyWithCollision(Moby *m, char *step, int flags, float height, float radius, float foot_height) {
    AlignedVec old;
    AlignedVec from;
    AlignedVec end;
    AlignedVec reach;
    int result = 0;
    int line_flag = (flags * 2) & 0x20;
    char *pos = (char *)&m->pos;
    int tries;
    char *place;

    qcopy(&old, pos);
    FastVecAdd(pos, pos, step);
    if (radius < FastVecLength(step)) {
        qcopy(&from, &old);
        from.a[2] += height;
        vec_scale_to_length(&reach, step, radius);
        FastVecAdd(&end, &reach, pos);
        end.a[2] += height;
        if (coll_line(&from, &end, line_flag, (int)m, 0)) {
            FastVecSub(pos, (char *)&collision_hit_point, &reach);
            result = 1;
            m->pos.z -= height;
        }
    }
    for (tries = 0, place = (char *)&m->pos; tries < 6; tries++) {
        qcopy(&from, place);
        from.a[2] += height;
        if (coll_sphere_v(&from, radius, line_flag | 4, m)) {
            qcopy(place, &coll_hit_position);
            result |= 1;
            m->pos.z -= height;
        } else {
            break;
        }
    }
    radius = m->pos.z - foot_height;
    qcopy(&from, place);
    qcopy(&end, place);
    from.a[2] += height;
    end.a[2] = radius - 0.05f;
    if (coll_line(&from, &end, line_flag | 2, (int)m, 0)) {
        if (coll_hit_result.unk1C > 0) {
            float height_now;
            result |= 2;
            height_now = fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal));
            if (height_now > 0.5f) {
                result |= 4;
            }
            height_now = coll_hit_result.point.f[2];
            if (radius < height_now) {
                m->pos.z += (height_now - radius) * 0.3f;
            }
        }
    }
    FastVecSub(step, place, &old);
    return result;
}

extern void move_4318_c(int, int, float, float, float, int) __asm__("func_L00_00259868");

/* MoveMobyWithCollision with the radius in 1024ths. */
void move_moby_with_collision_integer_radius(int m, int step, int radius, int flags, float height, float foot_height) {
    move_4318_c(m, step, height, IntToFloat(radius) * (1.0f / 1024.0f), foot_height, flags);
}

extern f32 g_frame_time_sq SDATA(g_frame_time_sq);
extern int frame_scale MACRO_ADDR;

extern s32 probe_vertical_ground_collision_r(void *, void *, s32, f32, f32) __asm__("func_L00_00259428");

extern s32 move_moby_with_collision_integer_radius_r(void *, void *, f32, s32, f32, s32) __asm__("func_L00_00259B08");

/* Moves a moby one frame on its walk to a place; `pace` (0 to 1) is how much of its speed it may use. It brakes when
   it is near, falls where it is not on the ground, and does not walk off an edge or up a steep slope. Returns, added
   together: 1 it touched something, 2 it cannot go on there, 4 it is at the place, 8 an edge (walk flag 8: it may go
   down there), 32 as 2, at an edge or a slope. `step` gets what it moved by.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/math_interpolation_00257ef0.c, FUN_L00_00258b50. */
s32 MobySteerToward(Moby *m, MobyWalk *walk, void *goal, Vec4 *step, f32 pace) {
    Vec4 old;
    Vec4 way;
    Vec4 ahead;
    Vec4 further;
    CollisionHit *hit;
    s32 result = 0;
    s32 touched;
    f32 distance;
    f32 acceleration;
    f32 max_speed;
    f32 gain;
    f32 ground;
    f32 further_ground;
    f32 height;
    f32 angle;
    f32 step_length;

    acceleration = walk->acceleration * pace;
    max_speed = walk->max_speed * pace;
    FastVecSub(&way, goal, &m->pos);
    distance = vector_length_xy(&way);
    old.q = *(VecQuad *)&m->pos;
    gain = acceleration * distance;
    if (acceleration < gain)
        gain = acceleration;
    walk->speed = walk->speed + gain;
    if (distance < walk->speed * 10.0f)
        walk->speed = walk->speed - walk->braking * walk->speed;
    if (max_speed < walk->speed)
        walk->speed = max_speed;
    else if (walk->speed < -max_speed)
        walk->speed = -max_speed;
    if (walk->flags & 4) {
        way.f[0] = FastCos(walk->walk_yaw) * walk->speed;
        way.f[1] = FastSin(walk->walk_yaw) * walk->speed;
    } else {
        way.f[0] = FastCos(m->rot.z) * walk->speed;
        way.f[1] = FastSin(m->rot.z) * walk->speed;
    }
    if (walk->flags & 1) {
        way.f[2] = 0.0f;
    } else {
        way.f[2] = walk->fall_speed;
        walk->fall_speed = walk->fall_speed - (g_frame_time_sq) * 9.0f;
    }
    max_speed = m->pos.z + 0.04f;
    FastVecAdd(&ahead, &m->pos, &way);
    ahead.f[2] = m->pos.z - walk->pos_height;
    if (probe_vertical_ground_collision_r(&ahead, m, walk->flags & 0x20, walk->max_step_down, walk->max_step_up)) {
        hit = &coll_hit_result;
        angle = fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal));
        ground = hit->point.f[2];
        if (0.5f < angle && 0.1f < vector_length_xy(&way)) {
            {
                vec_scale_to_length(&further, &way, 0.57f);
                FastVecAdd(&further, &further, &m->pos);
                further.f[2] = m->pos.z - walk->pos_height;
                if (probe_vertical_ground_collision_r(&further, m, walk->flags & 0x20, walk->max_step_down,
                                                      walk->max_step_up)) {
                    further_ground = hit->point.f[2];
                    if (!(0.5f <= fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal))))
                        goto done;
                    result = 0x22;
                    if (!(walk->flags & 8))
                        goto done;
                    if (!(further_ground < max_speed))
                        goto done;
                } else {
                    result = 0x22;
                    if (!(walk->flags & 8))
                        goto done;
                }
                if (ground < max_speed)
                    result = 8;
            }
        }
    } else {
        result = (walk->flags & 8) ? 8 : 34;
    }
done:
    if (!(result & 2)) {
        step_length = vector_length_xy(&way);
        FastVecScale(&ahead, &way, 1.0f / step_length);
        touched = move_moby_with_collision_integer_radius_r(m, &way, walk->height, walk->radius, walk->pos_height,
                                                            walk->flags);
        if (touched & 2)
            walk->fall_speed = (*(f32 *)&frame_scale) * -0.01f;
        if (touched & 1) {
            result |= 1;
            if (way.f[0] * ahead.f[0] + way.f[1] * ahead.f[1] < step_length * 0.2f)
                result |= 2;
            height = probe_ground_height(&m->pos, 0, 0.5f);
            if (walk->max_step_down < old.f[2] - height || walk->max_step_up < height - old.f[2]) {
                result |= 0x22;
                *(VecQuad *)&m->pos = old.q;
            }
        }
        qcopy(step, &way);
    } else {
        if ((walk->flags ^ 1) & 1)
            walk->fall_speed = (*(f32 *)&frame_scale) * -0.01f;
    }
    if (distance < walk->arrive_distance)
        result |= 4;
    return result;
}

/* What the two below return besides the results of MobySteerToward. */
#define WALK_FACES_AWAY 16

/* Turns a moby to a place and walks it there (MobySteerToward) while it faces the place well enough, or for a few
   frames more. Returns the results of MobySteerToward, and WALK_FACES_AWAY. */
int ClassifyTargetInCone(Moby *m, MobyWalk *walk, float *goal, char *step) {
    int result = 0;
    float yaw, way_off;
    clear_u64_value(step);
    if (fast_vec_dist(&m->pos, goal) < walk->arrive_distance) {
        result = 4;
    }
    yaw = fast_atan2(goal[0] - m->pos.x, goal[1] - m->pos.y);
    MobySpringTurn(m, &walk->turn_velocity, yaw, walk->turn_accel, walk->turn_damping, walk->turn_max);
    way_off = FastDiffRots(yaw, m->rot.z);
    if (walk->walk_angle <= way_off) {
        result |= WALK_FACES_AWAY;
    }
    fast_dec_timer(&walk->walk_timer);
    if (way_off < walk->walk_angle) {
        if (walk->walk_timer < scale_ticks(4)) {
            walk->walk_timer = scale_ticks(4);
        }
    }
    if (walk->walk_timer != 0) {
        result |= MobySteerToward(m, (char *)walk, goal, step, (walk->walk_angle - way_off) / walk->walk_angle);
        if (0.1f < way_off) {
            result &= ~2;
        }
    }
    return result;
}

LINKER_REMNANT("asm/overlays", func_L00_0025A1D8);
/* The groups of mobys of a level: each is a list of the numbers of its mobys, the last with the top bit set. The walk
   through one is in these three. KEPT: names for the same thing with other types, where the code needs them. */
#define GROUP_MOBY_INDEX 0x7FFF
extern int moby_group_count MACRO_ADDR;
extern unsigned short *level_moby_groups[];
extern char *moby_group_iter_moby MACRO_ADDR;
extern char *moby_group_iter_moby_r __asm__("D_L00_001601D4") MACRO_ADDR;
extern unsigned short *moby_group_iter_entry_r __asm__("D_L00_001601CC") MACRO_ADDR;
extern short moby_group_iter_index[] MACRO_ADDR;
extern char *moby_array_start_r __asm__("D_L00_00160098") MACRO_ADDR;
int get_next_moby_in_group_v(char **, char *) __asm__("func_L00_0025A2F0");

/* Starts to walk through a group: writes its first moby to `out` and returns 0, or -1 when there is none. With `all`
   also mobys that are gone (Moby.state from 128 on); with only_gone just those. KEPT: reads the moby it stored back
   for its state.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/math/interpolation/00257ef0.c, FUN_L00_002591d0. */
int get_first_moby_in_group(char **out, int group, int all, int only_gone) {
    unsigned short *entry;
    char *m;
    int gone;
    int index;
    if (group < 0 || moby_group_count < group) {
        *out = 0;
        return -1;
    }
    *out = 0;
    moby_group_iter_moby = 0;
    entry = level_moby_groups[group];
    moby_group_iter_entry_r = entry;
    if (entry == 0)
        return -1;
    index = *entry & GROUP_MOBY_INDEX;
    moby_group_iter_index[0] = index;
    m = moby_array_start_r + (index << 8);
    moby_group_iter_moby = m;
    *out = m;
    gone = (unsigned)moby_group_iter_moby[0x20] >> 31;
    if (!all) {
        if (only_gone || gone)
            return get_next_moby_in_group_v(out, moby_group_iter_moby_r);
    } else if (only_gone && !gone)
        return get_next_moby_in_group_v(out, moby_group_iter_moby_r);
    return 0;
}

extern unsigned char *moby_group_iter_moby_r2 __asm__("D_L00_001601D4") MACRO_ADDR;
extern short *moby_group_iter_entry_r2 __asm__("D_L00_001601CC") MACRO_ADDR;
extern int moby_group_count_r __asm__("D_L00_001600B4") MACRO_ADDR;
extern int level_moby_groups_r[] __asm__("D_L00_001ABBC0");
extern int moby_array_start_r2 __asm__("D_L00_00160098") MACRO_ADDR;

/* Steps the per-class moby iterator past m: finds m in its class list unless it is the current entry, then advances to
   the next entry the state filter accepts. Returns 0 with *out set, or -1 at the end of the list. */
int func_L00_0025A2F0_r(int *out, unsigned char *m, int a2, int a3) __asm__("func_L00_0025A2F0");
/* get_next_moby_in_group: writes the moby after `m` in its group to `out` and returns 0, or -1 at the end. `all` and
   only_gone are as for get_first_moby_in_group. When m is not the one the walk is at, it first looks it up. */
int func_L00_0025A2F0_r(int *out, unsigned char *m, int all, int only_gone) {
    short *entry;
    int gone;

    *out = 0;
    if (m != moby_group_iter_moby_r2) {
        if (moby_group_count_r < ((Moby *)m)->group) {
            return -1;
        }
        moby_group_iter_moby_r2 = 0;
        moby_group_iter_entry_r2 = (short *)level_moby_groups_r[((Moby *)m)->group];
        if (moby_group_iter_entry_r2 == 0) {
            return -1;
        }
        moby_group_iter_entry_r2--;
        {
            short value;

            do {
                moby_group_iter_entry_r2++;
                entry = moby_group_iter_entry_r2;
                moby_group_iter_index[0] = *(unsigned short *)entry & GROUP_MOBY_INDEX;
                moby_group_iter_moby_r2 = (unsigned char *)(moby_array_start_r2 + (moby_group_iter_index[0] << 8));
                value = *entry;
            } while (value >= 0 && m != moby_group_iter_moby_r2);
            if (value < 0) {
                return -1;
            }
        }
    } else {
        short value = *moby_group_iter_entry_r2;

        entry = moby_group_iter_entry_r2;
        if (value < 0) {
            return -1;
        }
    }
    for (;;) {
        short value;

        moby_group_iter_entry_r2 = entry + 1;
        moby_group_iter_index[0] = *(unsigned short *)moby_group_iter_entry_r2 & GROUP_MOBY_INDEX;
        moby_group_iter_moby_r2 = (unsigned char *)(moby_array_start_r2 + (moby_group_iter_index[0] << 8));
        *out = (int)moby_group_iter_moby_r2;
        gone = (signed char)((Moby *)moby_group_iter_moby_r2)->state < 0;
        if ((all == 0 && only_gone == 0 && !gone) || (all != 0 && (only_gone == 0 || gone))) {
            return 0;
        }
        value = *moby_group_iter_entry_r2;
        entry = moby_group_iter_entry_r2;
        if (value < 0) {
            break;
        }
    }
    *out = 0;
    return -1;
}

INCLUDE_ASM("asm/overlays", func_L00_0025A344);
INCLUDE_ASM("asm/overlays", func_L00_0025A43C);
LINKER_REMNANT("asm/overlays", func_L00_0025A458);
/* Takes `step` from the count in the top byte of a word; returns 1 when it is 0. */
int count_down_top_byte(int *word, int step) {
    int old = *word;
    int count = (old >> 24) - step;
    if (count < 0)
        count = 0;
    *word = (old & 0xFFFFFF) | (count << 24);
    return count == 0;
}

extern int truncate_float_to_s32(float);

/* The height of something at the top of its way: it starts at `pos` with a velocity, and gravity takes from that each
   frame. Writes the number of frames to `frames` when that is not 0. */
float predict_fall_height(float *pos, float *velocity, int *frames, float gravity) {
    int count = truncate_float_to_s32(velocity[2] / gravity);
    float count_f = IntToFloat(count);
    float height = pos[2] + velocity[2] * count_f - IntToFloat((count * count + count) >> 1) * gravity;
    if (frames) {
        *frames = count;
    }
    return height;
}

/* Where something is after some frames, when gravity takes from its velocity each frame. */
void predict_position_with_vertical_drop(void *out, void *pos, void *velocity, int frames, float gravity) {
    float way[4];
    FastVecScale(way, velocity, IntToFloat(frames));
    way[2] -= IntToFloat((frames * frames + frames) >> 1) * gravity;
    FastVecAdd(out, pos, way);
}

/* Solves a * x * x + b * x + c = 0: writes the larger solution to x0 and the other to x1. Returns how many there are.
   BUG: without one it still writes both, from the absolute value under the root. */
int solve_quadratic_equation(float *x0, float *x1, float a, float b, float c) {
    float under_root = b * b - a * 4.0f * c;
    float root;
    float first;
    float second;
    if (under_root == 0.0f) {
        *x0 = -b / (a + a);
        return 1;
    }
    root = square_root(absolute_float(under_root));
    first = (-b + root) / (a + a);
    second = (-b - root) / (a + a);
    *x0 = first;
    *x1 = second;
    if (*x0 < second) {
        *x1 = *x0;
        *x0 = second;
    }
    return 0.0f < under_root ? 2 : 0;
}

/* The height of the ground under a place, 0 when there is none; only of the level itself (assumed). KEPT: `void`,
   though callers use the height. */
void probe_ground_height_flag20(void *pos) {
    probe_ground_height(pos, 32, 0.5f);
}

/* Is a place inside a shape of n points, seen from above? Counts the sides to the left of it. */
int point_in_path_xy(float *pos, float *points, int n) {
    int inside = 0;
    int next = 0;
    int here;
    for (here = 0; here < n; here++) {
        float y = points[here * 4 + 1];
        next++;
        if (next == n)
            next = 0;
        if ((y < pos[1] && pos[1] <= points[next * 4 + 1]) || (points[next * 4 + 1] < pos[1] && pos[1] <= y)) {
            if (points[here * 4] + (pos[1] - points[here * 4 + 1]) / (points[next * 4 + 1] - points[here * 4 + 1]) *
                                       (points[next * 4] - points[here * 4]) <
                pos[0]) {
                inside = !inside;
            }
        }
    }
    return inside;
}

LINKER_REMNANT("asm/overlays", func_L00_0025A848);
/* Is the third word of the collision data of a moby set? (What that is, is not known.)
   From Lombyte's project (GPL-3.0), FUN_L00_00259830 (PR #66), adapted to PAL. */
int test_moby_linked_record_word8(Moby *m) {
    char *collision = (char *)m->collision;
    if (collision && *(int *)(collision + 8))
        return 1;
    return 0;
}

/* Describes a hit that does not push. */
void initialize_hit_descriptor(HitInfo *hit, Moby *source, int flags, float damage) {
    hit->source = source;
    hit->flags = flags;
    hit->damage = damage;
    hit->has_push = 0;
    clear_u64_value(&hit->push);
}

/* Describes a hit that pushes. */
void make_hit_descriptor(HitInfo *hit, Moby *source, int flags, void *push, float damage) {
    hit->source = source;
    hit->flags = flags;
    hit->damage = damage;
    hit->has_push = 1;
    qcopy(&hit->push, push);
}

void func_L00_0025A8C0_5A8E8(char *a, int b, int c, float d, void *q) __asm__("func_L00_0025A8C0");

extern int coll_sphere_mobys_v(void *, float, int, void *, void *) __asm__("func_L00_001F2BE8");

/* Hits all mobys in a ball; returns how many. The push is of length push_speed the way the moby faces, and 1 up.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00259710.c, FUN_L00_002598b0. */
int MobySphereHitDirectional(Moby *m, void *pos, int flags, float radius, float damage, float push_speed, int kind,
                             int strength, int sphere_flags) {
    float push[4] __attribute__((aligned(16)));
    HitInfo hit __attribute__((aligned(16)));
    if (m->flags & MOBY_OWN_MATRIX) {
        qcopy(push, &m->rot_row0);
    } else {
        push[0] = FastCos(m->rot.z);
        push[1] = FastSin(m->rot.z);
        push[2] = 0.0f;
    }
    FastVecScale(push, push, push_speed);
    push[2] = 1.0f;
    push[3] = HIT_PUSH_MARK;
    func_L00_0025A8C0_5A8E8((char *)&hit, (int)m, flags, damage, push);
    hit.kind = kind;
    hit.strength = strength;
    hit.source_class = *(unsigned short *)&m->oclass;
    return coll_sphere_mobys_v(pos, radius, sphere_flags, m, &hit);
}

/* MobySphereHitDirectional around a point of a moby. BUG: `damage` is not used, the flags are given as the damage.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00259710.c, FUN_L00_002599e8. */
int hit_mobys_around_moby_point(void *m, int point, int flags, float radius, float damage, float push_speed, int kind,
                                int strength, int sphere_flags) {
    float pos[4] __attribute__((aligned(16)));
    moby_point_position(m, point, pos);
    return MobySphereHitDirectional(m, pos, flags, radius, (float)flags, push_speed, kind, strength, sphere_flags);
}

/* The hits of the last frames: a ring of 64. A moby has the number of the last one it got in Moby.hit_slot. */
extern HitMessage moby_hits[];
#define MOBY_HITS 64
#define MOBY_NO_HIT 255

/* Gives a moby a hit, as HitInfo describes it, unless it has one that does more damage.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_entities_00259710.c, FUN_L00_00259a88. */
void record_moby_hit(unsigned char *m, HitInfo *info) {
    HitInfo copy;
    int slot = coll_hit_result.next_message;
    HitMessage *message;
    ((VecQuad *)&copy)[0] = ((VecQuad *)info)[0];
    ((VecQuad *)&copy)[1] = ((VecQuad *)info)[1];
    ((VecQuad *)&copy)[2] = ((VecQuad *)info)[2];
    info = &copy;
    if (((Moby *)m)->hit_slot != MOBY_NO_HIT) {
        HitMessage *old = &moby_hits[((Moby *)m)->hit_slot];
        if (old->target == m && copy.damage < old->damage)
            return;
    }
    message = &moby_hits[slot];
    clear_u64_value(message);
    qcopy(&moby_hits[slot].push, &info->push);
    message->source = info->source;
    message->flags = info->flags;
    message->kind = info->kind;
    message->strength = info->strength;
    message->source_class = info->source_class;
    message->damage = info->damage;
    message->has_push = info->has_push;
    message->target = m;
    message->unk38 = 0;
    ((Moby *)m)->hit_slot = slot;
    coll_hit_result.next_message = (slot + 1) & (MOBY_HITS - 1);
}

/* Gives a moby a hit at a place, unless it has one that does more damage. A push of no length does not push. */
void PostHitMessage(char *m, float damage, char *source, int flags, void *place, void *push) {
    int slot = coll_hit_result.next_message;
    HitMessage *message;
    if (((Moby *)m)->hit_slot != MOBY_NO_HIT) {
        HitMessage *old = moby_hits + ((Moby *)m)->hit_slot;
        if (old->target == m && damage < old->damage) {
            return;
        }
    }
    message = &moby_hits[slot];
    message->source = source;
    message->flags = flags;
    message->damage = damage;
    message->target = m;
    message->unk38 = 0;
    if (FastVecLength(push) > 0.0001f) {
        message->has_push = 1;
    } else {
        message->has_push = 0;
    }
    qcopy(&moby_hits[slot], place);
    qcopy(&moby_hits[slot].push, push);
    ((Moby *)m)->hit_slot = slot;
    coll_hit_result.next_message = (slot + 1) & (MOBY_HITS - 1);
}

extern char veldin1_zero_vec[] MACRO_ADDR;
extern void PostHitMessage_r(unsigned char *, int, int, void *, void *, float) __asm__("func_L00_0025AC00");

/* PostHitMessage without a push.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_entities_0024c7f0.c, FUN_L10_0024c7f0. */
void post_hit_message_without_push(unsigned char *m, int source, int flags, void *place, float damage) {
    PostHitMessage_r(m, source, flags, place, veldin1_zero_vec, damage);
}

/* Does a line that moves hit anything? It goes from c-d to a-b in n steps. */
int sweep_line_hits(void *new_from, void *new_to, void *old_from, void *old_to, int ignored, int hit, int steps) {
    float from_way[4];
    float to_way[4];
    float from[4];
    float end[4];
    float t, step;
    int i;

    i = 0;
    step = 1.0f / IntToFloat(steps);
    FastVecSub(from_way, new_from, old_from);
    FastVecSub(to_way, new_to, old_to);
    t = step;
    for (; i < steps; i++) {
        FastVecScale(from, from_way, t);
        FastVecScale(end, to_way, t);
        FastVecAdd(from, from, old_from);
        FastVecAdd(end, end, old_to);
        if (coll_line(from, end, 0, ignored, hit)) {
            return 1;
        }
        t += step;
    }
    return 0;
}

/* Makes the quaternion of a rotation given as three angles. */
void build_quaternion_from_axis_rotations(void *out, float *rot) {
    Vec4A turn_z, turn_y, turn_x;
    build_axis_rotation_quaternion(&turn_x, 0, rot[0]);
    build_axis_rotation_quaternion(&turn_y, 1, rot[1]);
    build_axis_rotation_quaternion(&turn_z, 2, rot[2]);
    multiply_quaternions(out, &turn_x, &turn_y);
    multiply_quaternions(out, out, &turn_z);
}

extern int ground_shadow_count MACRO_ADDR;
/* A round shadow on the ground. */
typedef struct GroundShadow {
    float pos[4]; /* w: its size */
    float normal[4]; /* of the ground */
} GroundShadow;
extern GroundShadow ground_shadow_entries[];
#define GROUND_SHADOWS 32
extern float coll_hit_normal[];

/* Draws a round shadow of a size under a moby that is in view: the higher it is, the smaller, down to a quarter.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_entities_00259710.c, FUN_L00_00259fe8. */
void add_ground_shadow(Moby *m, float size) {
    float ground;
    float part;
    int n;
    GroundShadow *shadow;
    if (m->visible && ground_shadow_count < GROUND_SHADOWS) {
        n = ground_shadow_count;
        qcopy(&ground_shadow_entries[n], &m->pos);
        ground = probe_ground_height(&m->pos, 0, 0.5f);
        if (CollType()) {
            n = ground_shadow_count;
            shadow = &ground_shadow_entries[n];
            shadow->pos[2] = ground + 0.025f;
            qcopy(ground_shadow_entries[n].normal, coll_hit_normal);
            part = (8.0f - absolute_float(m->pos.z - ground)) * 0.125f;
            if (part < 0.25f) {
                part = 0.25f;
            }
            {
                int off = ground_shadow_count * sizeof(GroundShadow);
                float *pos = (float *)((char *)ground_shadow_entries + off);
                pos[3] = size * part;
            }
            ground_shadow_count++;
        }
    }
}

LINKER_REMNANT("asm/overlays", func_L00_0025B168);
/* Lets the shadow of a moby fall only on the ground right under it (Moby.height_min and height_max), or nowhere when
   there is none within 16. */
void set_ground_height_band(Moby *m) {
    float bottom[4];
    float top[4];
    void *pos = &m->pos;
    qcopy(bottom, pos);
    bottom[2] = bottom[2] - 16.0f;
    if (bottom[2] < 0.5f) {
        bottom[2] = 0.5f;
    }
    qcopy(top, pos);
    top[2] = top[2] + 0.5f;
    if (coll_line(top, bottom, 0x22, 0, 0) != 0) {
        CollisionHit *hit = &coll_hit_result;
        m->height_min = hit->point.f[2] - 0.2f;
        m->height_max = hit->point.f[2] + 0.2f;
    } else {
        *(int *)&m->height_min = 0;
        *(int *)&m->height_max = 0;
    }
}

/* KEPT: the number is read through this, so it is read two times. */
static inline unsigned char read_hit_slot(unsigned char *p) {
    return *p;
}

/* The hit a moby got, when it is of a kind in `mask` (HitMessage.flags), else 0. Another hit is taken off the moby
   then, unless `keep` is set.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/00259710.c, FUN_L00_0025a420. */
HitMessage *MobyGetHitMessage(unsigned char *m, int mask, int keep) {
    HitMessage *message;
    unsigned char *slot = &((Moby *)m)->hit_slot;
    unsigned char number = read_hit_slot(slot);
    if (read_hit_slot(slot) == MOBY_NO_HIT)
        return 0;
    message = &moby_hits[number];
    if (message->target != m)
        return 0;
    if (message->flags & mask)
        return message;
    if (!keep)
        ((Moby *)message->target)->hit_slot = MOBY_NO_HIT;
    return 0;
}

INCLUDE_ASM("asm/overlays", func_L00_0025B4AC);
extern Hero g_hero_v __asm__("D_0013F450");
extern unsigned char hero_globals_base[];
extern short blaster_damage_by_weight_lvl; /* KEPT: float[HIT_WEIGHTS]; `short` reads it from $gp */
extern float hit_push_scales_lvl[][8]; /* for each weight, by HitMessage.kind */
extern unsigned char hit_response_table_lvl[][HIT_WEIGHTS]; /* HitResponse for each HitRow */
extern MobyTargetInfo *get_moby_target_info_q(void *) __asm__("func_L00_0025D390");
extern Knockback *get_moby_knockback_r(Moby *) __asm__("func_00215078");

/* What a hit does to a moby: returns a HitResponse, and writes a HitResult, the damage and the class of the weapon
   through the last pointers (damage and weapon may be 0). As compute_hit_response in src/game/moby/mobyutil.c, which
   explains it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay_entities_00259710.c,
   FUN_L00_0025a478. */
int ComputeHitResponse(Moby *m, HitMessage *hit, MobyTargetInfo *info, unsigned int flags, int *result, float *damage,
                       int *weapon, int weight) {
    Vec4 away;
    Vec4 push;
    int row;
    int source_class;
    int response;
    Knockback *knockback;

    *result = HIT_RESULT_NO_MOBY;
    if (weapon)
        *weapon = -1;
    if (hit && hit->source &&
        (((Moby *)hit->source)->oclass == MOBY_CLASS_BLASTER_SHOT ||
         ((Moby *)hit->source)->oclass == MOBY_CLASS_BLASTER) &&
        info) {
        hit->damage = ((float *)&blaster_damage_by_weight_lvl)[info->weight];
    }
    if (!m) {
        if (info) {
            info->hit_timer = 0;
            info->last_hit = -1;
        }
        info->hit_now = -1;
        *result = HIT_RESULT_NO_MOBY;
        return HIT_NOTHING;
    }
    if (!info) {
        info = get_moby_target_info_q(m);
        if (!info) {
            *result = HIT_RESULT_NO_MOBY;
            return HIT_NOTHING;
        }
    }
    if (weight == HIT_WEIGHT_OF_TARGET)
        weight = info->weight;
    if (!hit) {
        if (info) {
            FastDecTimer(&info->hit_timer);
            info->hit_now = -1;
        }
        *result = HIT_RESULT_NONE;
        if (damage)
            *damage = 0;
        return HIT_IGNORED;
    }
    if (hit->push.f[3] == HIT_PUSH_MARK) {
        Vec4 *hit_push = &hit->push;
        FastVecScale(hit_push, hit_push, hit_push_scales_lvl[weight][hit->kind]);
        source_class = (unsigned short)hit->source_class;
        hit->push.f[3] = HIT_PUSH_MARK;
        if (source_class == MOBY_CLASS_WRENCH) {
            away.f[0] = FastCos(fast_atan2(m->pos.x - g_hero_v.motion.pos.f[0], m->pos.y - g_hero_v.motion.pos.f[1]));
            away.f[1] = FastSin(fast_atan2(m->pos.x - g_hero_v.motion.pos.f[0], m->pos.y - g_hero_v.motion.pos.f[1]));
            away.f[2] = 1.0f;
            vec_scale_to_length(&away, &away, FastVecLength(hit_push) * 0.7f);
            FastVecScale(hit_push, hit_push, 0.3f);
            FastVecAdd(&push, hit_push, &away);
            hit_push->q = push.q;
            vec_set_length_xy((float *)hit_push, (float *)hit_push, 1.0f);
        }
    } else {
        if (!hit->source) {
            hit->kind = HIT_KIND_TOUCH;
            source_class = MOBY_CLASS_WRENCH;
        } else {
            source_class = ((Moby *)hit->source)->oclass;
            hit->kind = HIT_KIND_TOUCH;
        }
    }
    switch (hit->kind) {
        case HIT_KIND_WRENCH:
            if ((unsigned short)hit->source_class == 1 || (unsigned short)hit->source_class == 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_HERO;
                break;
            }
            goto other;
        case HIT_KIND_SHOT:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_WEAK_SHOT;
                break;
            }
            if (hit->strength == 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_MEDIUM_SHOT;
                break;
            }
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_STRONG_SHOT;
            break;
        case HIT_KIND_BOMB:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_BOMB;
                break;
            }
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_STRONG_BOMB;
            break;
        case HIT_KIND_BLAST:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_BLAST;
                break;
            }
            if (hit->strength < 3) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_MEDIUM_BLAST;
                break;
            }
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_STRONG_BLAST;
            info->last_hit = -1;
            info->hit_timer = 0;
            break;
        case HIT_KIND_4:
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_KIND_4;
            break;
        case HIT_KIND_FIRE:
            if (hit->strength < 2) {
                *result = HIT_RESULT_FIRE;
                row = HIT_ROW_FIRE;
                break;
            }
            *result = HIT_RESULT_STRONG_FIRE;
            row = HIT_ROW_STRONG_FIRE;
            break;
        case HIT_KIND_7:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_KIND_7;
                break;
            }
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_STRONG_KIND_7;
            break;
        default:
        other:
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_WRENCH;
            break;
    }
    if (weapon)
        *weapon = source_class;
    response = hit_response_table_lvl[row][info->weight];
    if (info->last_hit != source_class)
        info->hit_timer = 0;
    /* The timer has ended: the hit counts, and this is how long the same weapon does nothing now. */
    if (FastDecTimer(&info->hit_timer)) {
        switch (row) {
            case HIT_ROW_HERO:
                info->hit_timer = scale_ticks(37);
                break;
            case HIT_ROW_WRENCH:
                info->hit_timer = scale_ticks(15);
                break;
            case HIT_ROW_FIRE:
                info->hit_timer = scale_ticks(60);
                break;
            case HIT_ROW_STRONG_FIRE:
                if (hero_globals_base[0])
                    info->hit_timer = scale_ticks(45);
                else
                    info->hit_timer = scale_ticks(60);
                break;
            case HIT_ROW_WEAK_SHOT:
                info->hit_timer = scale_ticks(60);
                break;
            default:
                info->hit_timer = scale_ticks(30);
                break;
        }
    } else {
        switch (row) {
            case HIT_ROW_HERO:
            case HIT_ROW_WRENCH:
                if (!(flags & HIT_AGAIN_WRENCH_MOVES))
                    response = HIT_IGNORED;
                if (!(flags & HIT_AGAIN_WRENCH_COUNTS))
                    *result = HIT_RESULT_NONE;
                goto no_damage;
            case HIT_ROW_FIRE:
                if (!(flags & HIT_AGAIN_FIRE_MOVES))
                    response = HIT_IGNORED;
                if (!(flags & HIT_AGAIN_FIRE_COUNTS))
                    *result = HIT_RESULT_NONE;
                goto no_damage;
            case HIT_ROW_STRONG_FIRE:
                if (!(flags & HIT_AGAIN_STRONG_FIRE_MOVES))
                    response = HIT_IGNORED;
                if (!(flags & HIT_AGAIN_STRONG_FIRE_COUNTS))
                    *result = HIT_RESULT_NONE;
            no_damage:
                hit->damage = 0;
                break;
            case HIT_ROW_WEAK_SHOT:
                response = HIT_AGAIN_WEAK_SHOT;
                break;
            default:
                hit->damage = 0;
                response = HIT_AGAIN;
                break;
        }
    }
    info->last_hit = source_class;
    info->hit_now = source_class;
    if (damage)
        *damage = hit->damage;
    if (row == HIT_ROW_FIRE) {
        knockback = get_moby_knockback_r(m);
        if (knockback)
            knockback->burns = 1;
    } else {
        Knockback *knockback = get_moby_knockback_r(m);
        if (knockback)
            knockback->burns = 0;
    }
    return response;
}

/* Hits all mobys of a list but one, each pushed away from a place. BUG: the flags are also written to has_push, so
   `flags` must not be 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_entities_00259710.c, FUN_L00_0025a9f8. */
void SendRadialMessageToMobys(char *source, Vec4A *pos, char **mobys, int count, char *but_not, int flags, int kind,
                              int strength, float damage, float push_speed, float push_up) {
    struct {
        Vec4A pos;
        HitInfo hit;
    } l;
    float *from = (float *)&l.pos;
    int i;
    l.pos = *pos;
    for (i = 0; i < count; i++) {
        char *m = mobys[i];
        float yaw;
        if (m == but_not)
            continue;
        l.hit.source = source;
        l.hit.source_class = *(unsigned short *)&((struct Moby *)source)->oclass;
        l.hit.flags = flags;
        l.hit.damage = damage;
        l.hit.has_push = flags;
        l.hit.kind = kind;
        l.hit.strength = strength;
        yaw = fast_atan2(((Moby *)m)->pos.x - from[0], ((Moby *)m)->pos.y - from[1]);
        l.hit.push.f[0] = FastCos(yaw) * push_speed;
        l.hit.push.f[1] = FastSin(yaw) * push_speed;
        l.hit.push.f[2] = push_up;
        l.hit.push.f[3] = HIT_PUSH_MARK;
        record_moby_hit(mobys[i], &l.hit);
    }
}

typedef struct {
    float f[4];
} __attribute__((aligned(16))) HitPush;

/* Gives the direction of a push, and multiplies a speed over the ground and one up by its size, when it is not a
   plain one (HIT_PUSH_MARK).
   From Lombyte's project (GPL-3.0), FUN_L00_0025ab48 (PR #66), adapted to PAL. */
void split_hit_push(HitPush *push, float *yaw, float *speed, float *rise_speed) {
    HitPush copy;
    copy = *push;
    if (copy.f[3] != HIT_PUSH_MARK) {
        *yaw = fast_atan2(copy.f[0], copy.f[1]);
        return;
    }
    *yaw = fast_atan2(copy.f[0], copy.f[1]);
    *speed *= vector_length_xy(&copy);
    copy.f[3] = 0;
    *rise_speed *= copy.f[2];
}

/* The speed up that a jump from a to b needs, with a speed over the ground and a gravity (negative). Writes how long
   it takes to `time` when that is not 0. */
float get_jump_rise_speed(float *from, float *to, float *time, float speed, float gravity) {
    Vec4A way;
    float t;
    FastVecSub(&way, to, from);
    t = vector_length_xy(&way) / speed;
    if (time) {
        *time = t;
    }
    if (t == 0.0f) {
        return 0.0f;
    }
    return -((from[2] - to[2]) + gravity * (t * t) * 0.5f) / t;
}

/* KEPT: the float first, and two names for nearly the same function. */
extern void f_vscale_BCF8(float, void *, void *) __asm__("func_001F9C30");
extern void scale_vector_v(float, void *, void *) __asm__("func_001F9C48");
extern void divide_vector_xyz_v(float, void *, void *) __asm__("func_L00_001FF328");

/* The collision shapes of a moby class: a head of 16 bytes, then these. The sizes are in 1024ths, before Moby.scale. */
typedef struct CollisionShape {
    u32 flags; /* 0x00 the type is in the low byte */
    union {
        s32 joint; /* 0x04 */
        s16 ends[2]; /* the joints at both ends of a capsule */
        f32 height;
    } at;
    s32 unk08;
    f32 radius; /* 0x0C */
    Vec4 middle; /* 0x10, w is the radius of a shape without a joint */
} CollisionShape;

typedef struct CollisionShapes {
    s16 unk00;
    s16 joints; /* 0x02 how many of them the shapes need */
    s32 size; /* 0x04 0: it has no shapes */
    s32 pad08[2];
    CollisionShape shapes[1]; /* 0x10 */
} CollisionShapes;

/* Types: 0 and 1 are a ball at a fixed place. */
#define SHAPE_JOINT_BALL 2
#define SHAPE_CYLINDER 3 /* it stands */
#define SHAPE_CAPSULE 4 /* between two joints */
#define SHAPE_HAS_VOLUME 0x20000 /* points can be in it (assumed) */
#define JOINT_PLACE(joint) ((void *)(SCRATCHPAD + ((joint) << 4)))
#define TO_METRES (1.0f / 1024.0f)

extern int func_L00_0025BCF8_r(float density, Moby *m, int maximum, Vec4 *out, int mask) __asm__("func_L00_0025BCF8");
/* get_random_points_in_moby: writes random points inside the collision shapes of a moby to `out`, `density` for each
   cubic metre but at most `maximum`, and returns how many. Shapes whose bit in `mask` is 0 are left out. Larger
   shapes get more points. KEPT: variables with the same name in inner blocks.
   Adapted from Lombyte's project (GPL-3.0), FUN_L00_0025aca0; the sphere case transforms its point inside the retry
   loop, where Lombyte's project has a do-while (0). */
int func_L00_0025BCF8_r(float density, Moby *m, int maximum, Vec4 *out, int mask) {
    float weights[20];
    unsigned char *shapes[20];
    Vec4 middle, point, way, on_axis, ball_point;
    unsigned char *list;
    unsigned char *entry;
    int count, index, chosen, done, limit;
    unsigned int flags;
    unsigned int last;
    float total, weight, radius, size, random;
    int type;

    {
        unsigned char *entry;
        entry = (unsigned char *)m->pclass->collision;
        if (!entry)
            return 0;
        if (((CollisionShapes *)entry)->joints)
            moby_joints_to_scratchpad(m, ((CollisionShapes *)entry)->joints, 0);
        if (((CollisionShapes *)entry)->size <= 0)
            return 0;
        count = 0;
        index = 0;
        total = 0.0f;
        entry += 16;
        {
            unsigned char *list;
            list = entry + 4;
            do {
                float radius, size;
                int type;
                unsigned int has_volume;
                flags = *(unsigned int *)(list - 4);
                last = flags >> 31;
                type = flags & 255;
                has_volume = flags & SHAPE_HAS_VOLUME;
                if (!(((mask >> index) ^ 1) & 1) && has_volume) {
                    shapes[count] = entry;
                    switch (type) {
                        case 0:
                        case 1:
                        case SHAPE_JOINT_BALL: {
                            if (type < 2) {
                                qcopy(&middle, &((CollisionShape *)entry)->middle);
                                scale_vector_v(m->scale * TO_METRES, &middle, &middle);
                                radius = middle.f[3];
                            } else {
                                qcopy(&middle, JOINT_PLACE(*(int *)list));
                                qcopy(&point, &((CollisionShape *)entry)->middle);
                                FastVecAdd(&middle, &middle, &point);
                                f_vscale_BCF8(m->scale * TO_METRES, &middle, &middle);
                                radius = m->scale;
                                radius = *(float *)(list + 8) * radius * TO_METRES;
                            }
                            weights[count] = radius * DEG(240) * radius * radius;
                            break;
                        }
                        case SHAPE_CYLINDER: {
                            float radius, size;
                            qcopy(&middle, &((CollisionShape *)entry)->middle);
                            f_vscale_BCF8(m->scale, &middle, &middle);
                            radius = middle.f[3] * m->scale;
                            radius *= TO_METRES;
                            size = *(float *)list * (m->scale * TO_METRES);
                            weights[count] = radius * 4.187743f * radius * radius + radius * DEG(90) * radius * size;
                            break;
                        }
                        case SHAPE_CAPSULE: {
                            sceVu0ScaleVector(m->scale * TO_METRES, &middle, JOINT_PLACE(*(short *)list));
                            sceVu0ScaleVector(m->scale * TO_METRES, &point, JOINT_PLACE(*(short *)(list + 2)));
                            FastVecSub(&way, &middle, &point);
                            radius = FastVecLength(&way);
                            size = *(float *)(list + 8) * m->scale * TO_METRES;
                            weights[count] = size * DEG(90) * size * radius;
                            break;
                        }
                    }
                    total += weights[count];
                    count++;
                }
                index++;
                list += sizeof(CollisionShape);
                entry += sizeof(CollisionShape);
            } while (!last);
        }
    }
    limit = (int)(density * total + 0.5f);
    if (maximum < limit)
        limit = maximum;
    for (done = 0; done < limit; done++) {
        random = random_float_between(0.0f, total);
        for (chosen = 0; chosen < count; chosen++) {
            if (random < weights[chosen])
                break;
            random -= weights[chosen];
        }
        entry = shapes[chosen];
        switch (type = *entry) {
            case 0:
            case 1:
            case SHAPE_JOINT_BALL: {
                float radius, size;
                if (type < 2) {
                    qcopy(&middle, &((CollisionShape *)entry)->middle);
                    f_vscale_BCF8(m->scale, &middle, &middle);
                    size = middle.f[3] * m->scale;
                } else {
                    qcopy(&middle, JOINT_PLACE(((CollisionShape *)entry)->at.joint));
                    qcopy(&point, &((CollisionShape *)entry)->middle);
                    FastVecAdd(&middle, &middle, &point);
                    f_vscale_BCF8(m->scale, &middle, &middle);
                    size = ((CollisionShape *)entry)->radius * m->scale;
                }
                size *= TO_METRES;
                divide_vector_xyz_v(1024.0f, &middle, &middle);
                for (;;) {
                    point.f[0] = random_float_between(-size, size);
                    point.f[1] = random_float_between(-size, size);
                    point.f[2] = random_float_between(-size, size);
                    if (FastVecLength(&point) <= size) {
                        FastVecAdd(&point, &point, &middle);
                        transform_vector_by_basis(&point, &point, &m->rot_row0);
                        FastVecAdd(&out[done], &point, &m->pos);
                        break;
                    }
                }
                break;
            }
            case SHAPE_CYLINDER: {
                float radius, size, weight, random, angle;
                qcopy(&middle, &((CollisionShape *)entry)->middle);
                f_vscale_BCF8(m->scale, &middle, &middle);
                radius = middle.f[3] * m->scale;
                size = ((CollisionShape *)entry)->at.height * m->scale;
                divide_vector_xyz_v(1024.0f, &middle, &middle);
                radius *= TO_METRES;
                size *= TO_METRES;
                weight = random_float_between(0.0f, radius * radius);
                weight = square_root(weight);
                random = random_float_between(0.0f, size);
                angle = random_angle_radians();
                point.f[0] = FastCos(angle) * weight;
                point.f[1] = FastSin(angle) * weight;
                point.f[2] = random;
                FastVecAdd(&point, &point, &m->pos);
                FastVecAdd(&out[done], &middle, &point);
                break;
            }
            case SHAPE_CAPSULE: {
                float size, weight;
                list = entry + 4;
                sceVu0ScaleVector(m->scale, &middle, JOINT_PLACE(*(short *)list));
                sceVu0ScaleVector(m->scale, &point, JOINT_PLACE(*(short *)(list + 2)));
                FastVecSub(&way, &point, &middle);
                weight = random_float_between(0.0f, 1.0f);
                f_vscale_BCF8(weight, &way, &way);
                FastVecAdd(&on_axis, &way, &middle);
                divide_vector_xyz_v(1024.0f, &on_axis, &on_axis);
                size = ((CollisionShape *)entry)->radius * m->scale;
                size = size * TO_METRES;
                do {
                    ball_point.f[0] = random_float_between(-size, size);
                    ball_point.f[1] = random_float_between(-size, size);
                    ball_point.f[2] = random_float_between(-size, size);
                } while (!(FastVecLength(&ball_point) <= size));
                FastVecAdd(&ball_point, &ball_point, &on_axis);
                transform_vector_by_basis(&ball_point, &ball_point, &m->rot_row0);
                FastVecAdd(&out[done], &ball_point, &m->pos);
                break;
            }
        }
    }
    return limit;
}

LINKER_REMNANT("asm/overlays", func_L00_0025C488);

/* One frame of a hop (MobyHop): waits for the place in the first animation where it leaves the ground, rises, plays
   the landing animation in time, and lands. Returns the state, HOP_*. */
int update_arc_motion(char *m, char *state) {
    Moby *moby = (Moby *)m;
    MobyHop *hop = (MobyHop *)state;
    float step[4];
    float frames;
    float ground_height;
    float rise_speed;
    float *pos;

    switch (hop->state) {
        case HOP_CROUCHES:
            if (moby->seq != hop->start_anim) {
                break;
            }
            if (get_moby_anim_frame(moby) <= hop->start_anim_time) {
                break;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, hop->air_anim, 0, 10);
                hop->state = HOP_RISES;
            }
            /* fall through */
        case HOP_RISES:
            MobySpringTurn(moby, &hop->turn_velocity, hop->yaw, hop->turn_accel, hop->turn_damping, hop->turn_max);
            step[0] = FastCos(hop->yaw) * hop->speed;
            step[1] = FastSin(hop->yaw) * hop->speed;
            step[2] = hop->rise_speed;
            FastVecAdd((float *)&moby->pos, (float *)&moby->pos, step);
            rise_speed = hop->rise_speed - hop->gravity;
            hop->rise_speed = rise_speed;
            if (rise_speed < 0.0f) {
                frames = multiply_global_factor(hop->land_frames + hop->land_frames + 10.0f);
                if (moby->pos.z <=
                    hop->target.f[2] - (hop->rise_speed * frames - hop->gravity * 0.5f * frames * frames)) {
                    MobyBlendAnimation(moby, hop->land_anim, 0, 10);
                    hop->state = HOP_LANDS;
                }
            }
            break;
        case HOP_LANDS:
            pos = (float *)&moby->pos;
            moby->pos.z += hop->rise_speed;
            hop->rise_speed = hop->rise_speed - hop->gravity;
            ground_height = probe_ground_height(pos, 0, 0.5f);
            if (moby->pos.z <= ground_height) {
                moby->pos.z = ground_height;
                hop->state = HOP_ON_GROUND;
            } else {
                step[0] = FastCos(hop->yaw) * hop->speed;
                step[1] = FastSin(hop->yaw) * hop->speed;
                step[2] = 0.0f;
                FastVecAdd(pos, pos, step);
            }
            /* fall through */
        case HOP_ON_GROUND:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                hop->state = HOP_DONE;
            }
            break;
    }
    return hop->state;
}

/* From a (t = 0) to b (t = 1). */
float interpolate_scalar_linear(float a, float b, float t) {
    return a + (b - a) * t;
}

extern void func_L00_0025C710_r(Vec4A *, Vec4A, Vec4A, float) __asm__("func_L00_0025C710");
/* interpolate_vector: from a (t = 0) to b (t = 1), all four parts. */
void func_L00_0025C710_r(Vec4A *out, Vec4A a, Vec4A b, float t) {
    out->x = interpolate_scalar_linear(a.x, b.x, t);
    out->y = interpolate_scalar_linear(a.y, b.y, t);
    out->z = interpolate_scalar_linear(a.z, b.z, t);
    out->w = interpolate_scalar_linear(a.w, b.w, t);
}

/* From angle a (t = 0) to angle b (t = 1) the short way round. */
float interpolate_angle(float a, float b, float t) {
    float way = FastSubRots(b, a);
    return FastAddRots(a, way * t);
}

/* Changes the velocity of a spring: `accel` is the part of the way it gains, `damping` the part of itself it loses.
   It is limited by max (0: no limit) and by the way that is left. */
void advance_damped_scalar_velocity(float *velocity, float way, float accel, float damping, float max) {
    float value = *velocity + (accel * way - damping * (*velocity));

    *velocity = value;
    if (0.0f < max) {
        if (max < value) {
            *velocity = max;
        } else if (value < -max) {
            *velocity = -max;
        }
    }
    if (absolute_float(way) < *velocity) {
        *velocity = absolute_float(way);
    } else if (*velocity < -absolute_float(way)) {
        *velocity = -absolute_float(way);
    }
}

/* Moves a value to a goal as a spring does; returns how far it is from it. It stops at the goal when it is near
   enough for its speed. */
float Spring(float *value, float *velocity, float goal, float accel, float damping, float max) {
    float next, left;
    advance_damped_scalar_velocity(velocity, goal - *value, accel, damping, max);
    next = *value + *velocity;
    left = goal - next;
    *value = next;
    if (absolute_float(left) < max * 0.01f) {
        *value = goal;
        *(int *)velocity = 0;
        return *velocity;
    }
    return left;
}

/* The way from an angle to another one in the direction of the sign of `direction`, or the short way when that is 0. */
float compute_directed_angle_delta(int direction, float goal, float angle) {
    float way = FastSubRots(goal, angle);
    if (direction == 0 || way * (float)direction > 0.0f)
        return way;
    if (absolute_float(way) <= 0.0017453292f)
        return 0.0f;
    if (way > 0.0f)
        return way - DEG(360);
    return way + DEG(360);
}

/* KEPT: compute_directed_angle_delta with its arguments in this order. */
extern float directed_angle_delta(float goal, int direction, float angle) __asm__("func_L00_0025CB90");

/* Turns an angle to a goal by at most `step`, in a direction as compute_directed_angle_delta has it; returns the way
   that is left. */
float step_angle_toward_target(float *angle, int direction, float goal, float step) {
    float way = directed_angle_delta(goal, direction, *angle);
    if (step < way) {
        way = step;
    } else if (way < -step) {
        way = -step;
    }
    *angle = FastAddRots(*angle, way);
    return directed_angle_delta(goal, direction, *angle);
}

/* Spring for an angle, in a direction as compute_directed_angle_delta has it. Direction 2: the short way, but not
   past 180 degrees (it goes through 0).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_0025bb38.c, FUN_L00_0025bc98. */
float spring_angle(float *angle, float *velocity, int direction, float goal, float accel, float damping, float max) {
    float way;
    if (direction == 2) {
        if ((0.0f < goal && *angle < 0.0f) || (goal < 0.0f && 0.0f < *angle)) {
            if (goal < 0.0f) {
                direction = -1;
            } else {
                direction = 1;
            }
        } else {
            direction = 0;
        }
    }
    advance_damped_scalar_velocity(velocity, directed_angle_delta(goal, direction, *angle), accel, damping, max);
    *angle = FastAddRots(*angle, *velocity);
    way = directed_angle_delta(goal, direction, *angle);
    if (absolute_float(way) < max * 0.01f) {
        *angle = goal;
        *(int *)velocity = 0;
        return *velocity;
    }
    return way;
}

/* ApproachWithVelocity (src/game/moby/mobyutil.c) for an angle: it gains `accel` a frame up to max_speed, and brakes
   by `braking` in time to stop at the goal. Returns what it turned by. */
float SteerAngleWithVelocity(float *angle, float *velocity, float goal, float accel, float braking, float max_speed) {
    float way = FastSubRots(goal, *angle);
    float stop_way;
    if (*velocity * way >= 0.0f && way != 0.0f) {
        stop_way = *velocity * *velocity / braking * 0.5f;
        if (absolute_float(way) < stop_way) {
            float next_way = absolute_float(way);
            next_way = next_way + absolute_float(*velocity);
            if (stop_way < next_way) {
                ApproachValue(velocity, 0.0f, braking);
            } else {
                ApproachValue(velocity, 0.0f, braking * 1.1f);
            }
        } else {
            float speed = square_root((braking + braking) * way);
            if (max_speed < speed)
                speed = max_speed;
            if (way < 0.0f) {
                step_angle_toward_target(velocity, 0, -speed, accel);
            } else {
                step_angle_toward_target(velocity, 0, speed, accel);
            }
        }
        if (!(absolute_float(way) > absolute_float(*velocity))) {
            *angle = goal;
            return way;
        }
    } else {
        step_angle_toward_target(velocity, 0, 0.0f, braking);
    }
    *angle = FastAddRots(*velocity, *angle);
    return *velocity;
}

/* A colour word from its parts, 0 to 1 each. */
unsigned int PackColorRGBA(float r, float g, float b, float a) {
    unsigned int red = truncate_float_to_s32(r * 255.0f) & 255;
    unsigned int green = truncate_float_to_s32(g * 255.0f) & 255;
    unsigned int blue = truncate_float_to_s32(b * 255.0f) & 255;
    unsigned int alpha = truncate_float_to_s32(a * 255.0f);
    return red | (green << 8) | (blue << 16) | (alpha << 24);
}

/* Swaps the parts of a colour: mask 1 red and green, 2 green and blue, 4 blue and red. */
void swap_color_channel_words(int *red, int *green, int *blue, int mask) {
    int first, second;
    if (mask & 1) {
        first = *green;
        second = *red;
        *red = first;
        *green = second;
    }
    if (mask & 2) {
        first = *blue;
        second = *green;
        *green = first;
        *blue = second;
    }
    if (mask & 4) {
        first = *red;
        second = *blue;
        *blue = first;
        *red = second;
    }
}

/* swap_color_channel_words for a colour word. */
unsigned swap_packed_color_channels(unsigned color, int mask) {
    int parts[3];
    unsigned alpha;
    if (mask == 0)
        return color;
    parts[0] = color & 255;
    parts[1] = ((int)(color & 0xFF00)) >> 8;
    parts[2] = (color >> 16) & 255;
    alpha = color >> 24;
    swap_color_channel_words(&parts[0], &parts[1], &parts[2], mask);
    return (alpha << 24) | (parts[2] << 16) | (parts[1] << 8) | parts[0];
}

/* One part (0 to 2) of the way from a place to another, in the space of a matrix. */
float compute_transformed_delta_component(void *from, void *matrix, void *to, int part) {
    float way[4], turned[4], inverse[16];
    float *result = turned;
    FastVecSub(way, to, from);
    matrix_from_basis_rows(inverse, matrix);
    transform_vector(result, way, inverse);
    return result[part];
}

/* Takes the part of a vector along an axis away, times `part`: 1 lays it flat on a plane, 2 mirrors it. */
void subtract_homogeneous_scaled_vector_xyz(void *out, void *vector, void *axis, float part) {
    Vec4A along, unit;
    vec_scale_to_length(&unit, axis, 1.0f);
    FastVecScale(&along, &unit, FastVecDot(&unit, vector) * part);
    FastVecSub(out, vector, &along);
}

/* The block of a moby about hits and aiming (MobyTargetInfo), 0 when it has none. KEPT: an int, and the goto into the
   first return. */
int get_moby_target_info_lvl(char *m) {
    if (m == 0) {
    none:
        return 0;
    }
    if ((((Moby *)m)->flags & MOBY_HAS_BLOCKS) == 0)
        goto none;
    return (int)((MobyBlocks *)((Moby *)m)->pvars)->info;
}

INCLUDE_ASM("asm/overlays", func_L00_0025D3A0);

extern float g_frame_time MACRO_ADDR;

/* Flames at random places all over a moby that burns: orange, or green with the gold Pyrocitor. */
void spawn_particles_at_shape_points(void *m, void *velocity, void *shapes) {
    Vec4A places[20];
    float way[4];
    int count, i;

    count = get_random_points_in_moby(m, 20, places, shapes, 14.0f);
    if (count == 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        float yaw = random_angle_radians();
        float pitch = random_angle_radians();
        unsigned char *gold = gold_weapon_purchased;
        int life, size;

        BuildSphericalOffset(way, g_frame_time * 1.8f, yaw, pitch);
        FastVecAdd(way, way, velocity);
        way[2] += g_frame_time * 0.9f;
        if (gold[ITEM_PYROCITOR]) {
            life = scale_ticks(random_int_between(20, 35));
            size = random_int_between(40, 60);
            spawn_growing_spark_particle(&places[i], way, 0x7000FFA0, 0x0000FF00, life, 30, size, 1);
        } else {
            life = scale_ticks(random_int_between(20, 35));
            size = random_int_between(40, 60);
            spawn_growing_spark_particle(&places[i], way, 0x7000A0FF, 255, life, 30, size, 1);
        }
    }
}

/* Starts to throw a moby away in a direction, with its speed, rise_speed and flags set before, and blends to an
   animation in some frames. A dead one goes through others, and has no collision. */
void InitKnockback(float yaw, Moby *m, Knockback *knock, int seq, int frames, int frame) {
    MobyTargetInfo *info;

    knock->velocity.f[0] = FastCos(yaw) * knock->speed;
    knock->velocity.f[1] = FastSin(yaw) * knock->speed;
    knock->velocity.f[2] = knock->rise_speed;
    knock->velocity.f[3] = 1.0f;
    knock->yaw = FastAddRots(yaw, DEG(180));
    *(int *)&knock->turn_velocity = 0;
    knock->timer = scale_ticks(300);
    knock->phase = KNOCK_RISES;
    knock->unk_3C = 1;
    info = (MobyTargetInfo *)get_moby_target_info_lvl(m);
    if (info != 0 && info->health == 0.0f) {
        knock->flags |= KNOCK_DEAD;
        m->collision = 0;
    }
    if (knock->flags & KNOCK_BLEND_SLOTS) {
        blend_moby_animation_ex(m, seq, frame, frames, 1);
    } else {
        MobyBlendAnimation(m, seq, frame, frames);
    }
}

extern float frame_scale_m __asm__("D_0015EE60") MACRO_ADDR;
extern int *coll_sphere_moby_hits[];

/* One frame of a moby that a hit threw away: it falls, turns its back to where it goes, splashes into water, bounces
   off walls, hits crates it touches, and slides on the ground until it stands. The speed of its animation is set so
   that top_anim_time is reached at the top and land_anim_time on the ground. Returns KNOCK_*, added together. */
int step_moby_motion(Moby *m, Knockback *knock) {
    float from[4];
    float place[4];
    float middle[4];
    float next[4];
    float normal[4];
    float change[4];
    float speed, root1, root2, slide;

    Vec4 *pushed;
    CollisionHit *hit;
    int result = 0;

    float to_metres, ground, frames, value, rate, one;
    int n, i;

    knock->velocity.f[2] = knock->velocity.f[2] - knock->gravity;
    if (knock->burns == 1) {
        if (knock->burn_particles != 0) {
            spawn_particles_at_shape_points(m, (char *)knock, (void *)(int)knock->burn_particles);
        }
    }

    speed = vector_length_xy(&knock->velocity);
    value = (knock->phase == KNOCK_ON_GROUND) ? 0.0f : knock->end_speed;
    ApproachValue(&speed, value, knock->drag);
    vec_set_length_xy(&knock->velocity, &knock->velocity, speed);
    if (knock->rise_speed < knock->velocity.f[2]) {
        knock->velocity.f[2] = knock->rise_speed;
    }

    qcopy(place, &m->pos);
    place[2] = place[2] + knock->height;
    ground = probe_ground_height(place, 0, 0.5f);
    if (CollType() == GROUND_WATER) {
        if (knock->splash == 0.0f && ground <= place[2] && place[2] + knock->velocity.f[2] < ground) {
            knock->splash = 1.0f;
            place[2] = ground;
            spawn_burst_moby(place, 3.0f);
        }
        ground = probe_ground_height_flag20_f(&m->pos);
    } else {
        if ((knock->flags & KNOCK_STAYS_ON_LEDGE) || knock->phase == KNOCK_ON_GROUND) {
            FastVecAdd(middle, &m->pos, knock);
            if (probe_ground_height_flag20_f(middle) < ground - 0.25f) {
                vec_set_length_xy(&knock->velocity, &knock->velocity, 0.0f);
            }
        }
    }

    if (knock->splash != 0.0f) {
        if (knock->splash < 4.0f) {
            FastVecScale(&knock->velocity, &knock->velocity, 0.7f);
        }
        if (knock->splash < 7.0f) {
            knock->splash = knock->splash + 1.0f;
            knock->gravity = knock->gravity * 0.75f;
        }
    }
    if (m->pos.x < 2.0f || 1021.0f < m->pos.x || m->pos.y < 2.0f || 1021.0f < m->pos.y || m->pos.z < 2.0f ||
        1021.0f < m->pos.z) {
        result = KNOCK_LOST;
    }

    if (knock->land_anim_time != -1.0f && knock->top_anim_time != -1.0f) {
        switch (knock->phase) {
            case KNOCK_RISES: {
                float frames_to_top;
                frames_to_top = absolute_float(knock->velocity.f[2] / knock->gravity);
                if (2.0f < frames_to_top) {
                    value = get_moby_anim_frame(m);
                    rate = (knock->top_anim_time - value) / frames_to_top;
                    if (0.0f < rate) {
                        ApproachValue(&m->anim_speed, rate, frame_scale_m * 0.1f);
                    }
                }
                break;
            }
            case KNOCK_FALLS:
                value = get_moby_anim_frame(m);
                if (knock->land_anim_time <= value) {
                    *(int *)&m->anim_speed = 0;
                } else {
                    float half_gravity = knock->gravity * -0.5f;
                    frames = 60.0f;
                    n = solve_quadratic_equation(&root1, &root2, half_gravity, knock->velocity.f[2] - half_gravity,
                                                 m->pos.z - ground);
                    if (n > 0 && 0.0f < root1 && root1 < frames) {
                        frames = root1;
                    }
                    if (frames < 0.0001f) {
                        frames = 0.0001f;
                    }
                    value = get_moby_anim_frame(m);
                    rate = (knock->land_anim_time - value) / frames;
                    if (2.0f < rate) {
                        rate = 2.0f;
                    } else if (rate < 0.0f) {
                        rate = 0.0f;
                    }
                    ApproachValue(&m->anim_speed, rate, frame_scale_m * 0.1f);
                }
                break;
            case KNOCK_ON_GROUND:
                m->anim_speed = 1.0f;
                break;
        }
    }

    if (m->anim_flags & MOBY_ANIM_LOOPED) {
        result |= KNOCK_ANIM_ENDED;
    }
    if (!(knock->flags & KNOCK_NO_TURN)) {
        MobySpringTurn(m, &knock->turn_velocity, knock->yaw, 0.02f, 0.3f, knock->turn_max);
    }

    i = 0;
    qcopy(from, &m->pos);
    from[2] = from[2] + knock->height;
    FastVecAdd(&m->pos, &m->pos, knock);
    qcopy(middle, &m->pos);
    middle[2] = middle[2] + knock->height;
    FastVecAdd(next, middle, &knock->velocity);
    n = coll_sphere_mobys(IntToFloat(knock->radius) * (1.1f / 1024.0f), next, 16, m, 0);
    if (i < n) {
        int **other = coll_sphere_moby_hits;
        int left = n;
        do {
            if (is_crate_moby(*other) == 0) {
                if (knock->flags & KNOCK_DEAD) {
                    if (knock->phase == KNOCK_ON_GROUND) {
                        result |= KNOCK_LOST;
                    }
                }
            } else {
                PostHitMessage((char *)*other, 1.0f, (int)m, HIT_FROM_MOBY, &m->pos, (char *)knock);
            }
            other++;
        } while (--left != 0);
    }

    to_metres = (1.0f / 1024.0f);
    value = FastVecLength(&knock->velocity);
    if ((float)knock->radius * to_metres < value) {
        coll_line_p(from, middle, COLL_SOLID, m, 0);
        qcopy(middle, &collision_hit_point);
    }
    if (coll_sphere_v(middle, IntToFloat(knock->radius) * to_metres, COLL_SOLID, m) != 0) {
        result |= KNOCK_TOUCHES;
        pushed = &coll_hit_position;
        qcopy(&m->pos, pushed);
        one = 1.0f;
        m->pos.z = m->pos.z - knock->height;
        vec_scale_to_length(normal, pushed + 1, one);
        if (0.707f <= normal[2]) {
            float e = FastVecDot(&knock->velocity, normal);
            if (e < 0.0f) {
                hit = (CollisionHit *)((char *)pushed - 48);
                if (hit->moby == 0 || hit->unk1C > 0) {
                    result |= KNOCK_HIT_GROUND;
                    knock->phase = KNOCK_ON_GROUND;
                }
                vec_scale_to_length(change, normal, e);
                FastVecSub(&knock->velocity, &knock->velocity, change);
                if (knock->phase == KNOCK_ON_GROUND) {
                    slide = FastVecLength(&knock->velocity);
                    ApproachValue(&slide, 0.0f, knock->gravity);
                    vec_scale_to_length(&knock->velocity, &knock->velocity, slide);
                }
            }
        } else {
            float d = FastVecDot(&knock->velocity, normal);
            if (d < 0.0f) {
                d = d * -(knock->bounce + one);
                vec_scale_to_length(change, normal, d);
                FastVecAdd(&knock->velocity, &knock->velocity, change);
            }
        }
    }
    if (knock->phase == KNOCK_RISES) {
        if (knock->velocity.f[2] < 0.0f) {
            knock->phase = KNOCK_FALLS;
        }
    }
    return result;
}

extern u8 g_hero_moby[];

/* Gives a moby the light that falls on the hero (Moby.spawn_frame holds it while the moby lives, assumed). KEPT: the
   value goes through the second argument.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/0025d1b8.c, FUN_L00_0025d1b8. */
void copy_hero_light(Moby *m, s64 light) {
    light = (*(Moby **)&g_hero_moby[0])->spawn_frame;
    m->spawn_frame = light;
}

/* Cuts the line from `from` to `end` off where it leaves the level at 0 (x, y or z): moves its end there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/math_rotations_0025d238.c, FUN_L00_0025d238. */
void clip_negative_segment_endpoint_xyz(Vec4 *from, Vec4 *end) {
    Vec4 start, way;
    f32 *end_part, *start_part, *way_part;
    Vec4 *start_p = &start, *way_p = &way;
    s32 left;
    start.q = from->q;
    start_part = start.f;
    end_part = end->f;
    way_part = way.f;
    for (left = 2; left >= 0; left--) {
        if (*end_part < 0.0f) {
            FastVecSub(way_p, end, start_p);
            FastVecScale(way_p, way_p, absolute_float((*start_part - 0.1f) / *way_part));
            FastVecAdd(end, start_p, way_p);
        }
        end_part++;
        way_part++;
        start_part++;
    }
}

/* Starts a ColorFade: to the colour of a hit and back to the one the moby has now. When one runs, it goes on from
   where it is, on its way back (assumed). */
void StartColorFade(void *m, short *words) {
    int timer = words[0];
    if (timer != 0 && words[1] == 0)
        return;
    words[0] = scale_ticks(words[6]);
    words[1] = 0;
    if (timer != 0) {
        int ticks = scale_ticks(words[6]);
        float out_ticks = IntToFloat(scale_ticks(words[7]));
        int left = truncate_float_to_s32((float)ticks * ((float)timer / out_ticks));
        words[0] = left;
        if (words[0] <= 0)
            words[0] = 1;
    } else {
        int red, green, blue;
        get_moby_color(m, &red, &green, &blue);
        *((unsigned char *)words + 4) = (unsigned char)red;
        *((unsigned char *)words + 5) = (unsigned char)green;
        *((unsigned char *)words + 6) = (unsigned char)blue;
    }
}

/* One frame of a ColorFade: in_ticks to the colour, then out_ticks back. */
void StepColorFade(void *m, ColorFade *fade) {
    int red, green, blue;
    if (fade->timer == 0)
        return;
    if (FastDecTimer(&fade->timer)) {
        if (fade->goes_back != 0) {
            set_moby_color(m, fade->normal[0], fade->normal[1], fade->normal[2]);
            return;
        }
        fade->goes_back = 1;
        fade->timer = scale_ticks(fade->out_ticks);
    }
    if (fade->goes_back == 0) {
        float ticks = IntToFloat(scale_ticks(fade->in_ticks));
        float part = (ticks - (float)fade->timer) / ticks;
        if (fade->color[0] != 0) {
            red = truncate_float_to_s32((float)fade->normal[0] + (float)(fade->color[0] - fade->normal[0]) * part);
        } else {
            red = fade->normal[0];
        }
        if (fade->color[1] != 0) {
            green = truncate_float_to_s32((float)fade->normal[1] + (float)(fade->color[1] - fade->normal[1]) * part);
        } else {
            green = fade->normal[1];
        }
        if (fade->color[2] != 0) {
            blue = truncate_float_to_s32((float)fade->normal[2] + (float)(fade->color[2] - fade->normal[2]) * part);
        } else {
            blue = fade->normal[2];
        }
    } else {
        float ticks = IntToFloat(scale_ticks(fade->out_ticks));
        float part = (ticks - (float)fade->timer) / ticks;
        if (fade->color[0] != 0) {
            red = truncate_float_to_s32((float)fade->color[0] + (float)(fade->normal[0] - fade->color[0]) * part);
        } else {
            red = fade->normal[0];
        }
        if (fade->color[1] != 0) {
            green = truncate_float_to_s32((float)fade->color[1] + (float)(fade->normal[1] - fade->color[1]) * part);
        } else {
            green = fade->normal[1];
        }
        if (fade->color[2] != 0) {
            blue = truncate_float_to_s32((float)fade->color[2] + (float)(fade->normal[2] - fade->color[2]) * part);
        } else {
            blue = fade->normal[2];
        }
    }
    set_moby_color(m, red, green, blue);
}

/* Steps through the points of a path: goes round when `loops` is set, or stops at its ends. */
int offset_path_index(int *count, int index, int step, int loops) {
    if (loops)
        index = (index + step + *count) % *count;
    else {
        index += step;
        if (step < 0) {
            if (index < 0)
                index = 0;
        } else {
            if (index > *count - 1)
                index = *count - 1;
        }
    }
    return index;
}

INCLUDE_ASM("asm/overlays", func_L00_0025E828);
/* Moves a distance along a path from segment *idx at offset *t, changes both, and writes the place to out. Returns 1
   when it passed an end; `loop` goes on from the other end. */
int sample_path(Spline *path, float *out, int *idx, float *t, int loop, float dist) {
    float way[4];
    int passed_end = 0;
    int direction = 1;
    int i;
    int next;

    if (dist < 0.0f) {
        dist = -dist;
        direction = -1;
    }
    while (dist != 0.0f && (*idx != path->count - 1 || loop)) {
        int passes_point;

        i = *idx;
        if (direction == 1) {
            passes_point = path->points[i].f[3] < *t + dist;
        } else {
            passes_point = *t < dist;
        }
        if (passes_point) {
            i += direction;
            if (i >= path->count || i < 0) {
                i = (i + path->count) % path->count;
            }
            if (direction == 1) {
                dist -= path->points[*idx].f[3] - *t;
                *t = 0.0f;
                if (dist < 0.0f) {
                    dist = 0.0f;
                }
            } else {
                dist -= *t;
                *t = path->points[i].f[3];
            }
            if ((direction == 1 && *idx == path->count - 1) || (direction == -1 && *idx == 0)) {
                passed_end = 1;
            }
            *idx = i;
        } else {
            if (direction == 1) {
                *t = *t + dist;
            } else {
                *t = *t - dist;
            }
            dist = 0.0f;
        }
    }
    i = *idx;
    qcopy_nc(out, &path->points[i]);
    if (i == path->count - 1 && !loop) {
        if (direction == -1) {
            *idx = 0;
            qcopy_nc(out, &path->points[0]);
            *t = 0.0f;
        }
        return 1;
    }
    next = i + 1;
    if (next >= path->count) {
        next %= path->count;
    }
    FastVecSub(way, &path->points[next], &path->points[i]);
    vec_scale_to_length(way, way, *t);
    FastVecAdd(out, out, way);
    return passed_end;
}

typedef int Quad __attribute__((mode(TI)));
extern float vec_distance_xy_r(Vec4A *, Vec4A *) __asm__("func_001F9D48");
extern float FastVecDist_r(Vec4A *, Vec4A *) __asm__("func_001F9D10");
/* The distance between two places, only over the ground when their heights are less than `height` apart. */
float DistanceWithHeightTolerance(Vec4A *a, Vec4A *b, float height) {
    Vec4A from, to;
    Vec4A *from_p = &from, *to_p = &to;
    from = *a;
    to = *b;
    if (0.0f < height && absolute_float(((float *)from_p)[2] - ((float *)to_p)[2]) < height) {
        return vec_distance_xy_r(from_p, to_p);
    } else {
        return FastVecDist_r(from_p, to_p);
    }
}

/* The place nearest to `pos` on the line from a to b, seen from above (z is 0). KEPT: no return, though callers use
   the last distance. */
void project_onto_path_piece_xy(float *out, float *pos, float *a, float *b) {
    float way[4];
    float side[4];
    float start[4];
    float off;
    int part;

    FastVecSub(way, a, b);
    side[0] = -way[1];
    side[1] = way[0];
    side[2] = 0.0f;
    qcopy(start, a);
    start[2] = 0.0f;
    vec_set_length_xy(side, side, 1.0f);
    off = -FastVecDot(side, start) + (side[0] * pos[0] + side[1] * pos[1]);
    out[0] = pos[0] - off * side[0];
    out[1] = pos[1] - off * side[1];
    out[2] = 0.0f;
    for (part = 0; part < 2; part++) {
        if ((out[part] > a[part] && out[part] > b[part]) || (out[part] < a[part] && out[part] < b[part])) {
            break;
        }
    }
    if (part < 2) {
        float to_a = ((float (*)(void *, void *))vec_distance_xy)(out, a);
        float to_b = ((float (*)(void *, void *))vec_distance_xy)(out, b);
        if (to_a < to_b) {
            qcopy(out, a);
            out[2] = 0.0f;
        } else {
            qcopy(out, b);
            out[2] = 0.0f;
        }
    }
    vec_distance_xy(pos, out);
}

extern float project_level_path_point_onto_segment_f(void *, void *, void *, void *) __asm__("func_L00_0025EB58");

extern float DistanceWithHeightTolerance_f(void *, void *, float) __asm__("func_L00_0025EAC8");

/* The place nearest to `pos` on the line from a to b; returns how far it is. When both are less than `height` higher
   or lower than `pos`, only the distance over the ground counts.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/math_rotations_0025d238.c, FUN_L00_0025dcd8. */
float get_nearest_point_on_path_piece(Quad *out, Quad *pos, Quad *a, Quad *b, float height) {
    Quad work[2];
    Quad way[1];
    Quad pos_copy[1];
    Quad out_copy[1];
    float *out_part, *a_part, *b_part;
    float distance, value, length;
    int part;
    if (height > 0.0f && absolute_float(((float *)pos)[2] - ((float *)a)[2]) < height &&
        absolute_float(((float *)pos)[2] - ((float *)b)[2]) < height) {
        distance = project_level_path_point_onto_segment_f(out, pos, a, b);
        height = vec_distance_xy(a, out);
        length = vec_distance_xy(a, b);
        work[0] = *a;
        work[1] = *b;
        interpolate_vector(out, &work[0], &work[1], height / length);
        return distance;
    }
    FastVecSub(work, b, a);
    work[1] = *a;
    vec_scale_to_length(work, work, 1.0f);
    qcopy(way, work);
    value = -FastVecDot(pos, work);
    length = FastVecDot(&work[1], way);
    FastVecScale(out, work, -(value + length) / FastVecDot(work, way));
    FastVecAdd(out, out, &work[1]);
    part = 0;
    b_part = (float *)b;
    a_part = (float *)a;
    out_part = (float *)out;
    do {
        if (*out_part > *a_part && *b_part < *out_part)
            break;
        if (*out_part < *a_part && *out_part < *b_part)
            break;
        part++;
        b_part++;
        a_part++;
        out_part++;
    } while (part < 3);
    if (part < 3) {
        if (fast_vec_dist(out, a) < fast_vec_dist(out, b)) {
            qcopy(out, a);
        } else {
            qcopy(out, b);
        }
    }
    pos_copy[0] = *pos;
    out_copy[0] = *out;
    return DistanceWithHeightTolerance_f(pos_copy, out_copy, 0.0f);
}

extern f32 DistanceWithHeightTolerance_r(void *, void *, f32) __asm__("func_L00_0025EAC8");
extern s32 Spline_AdvanceByDistance_r(s32 *, Quad *, s32 *, f32 *, f32, s32) __asm__("func_L00_0025E860");

/* The place on a path that is nearest to `point`, with the number of its piece and how far along that it is. Returns
   0 when the path is further than `limit`. It first walks the path in steps of `step`, then looks at the pieces
   around the best place.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/math/rotations/0025d238.c, FUN_L00_0025df68. */
s32 find_nearest_path_point(s32 *path, Quad *point, Quad *nearest, s32 *segment, f32 *fraction, s32 loops, f32 limit,
                            f32 step, f32 height_tolerance) {
    Quad work[4];
    s32 current = 0;
    s32 best_segment;
    s32 start, end, previous, count;
    s32 passed_end;
    f32 current_fraction = 0.0f;
    f32 best_fraction;
    f32 distance, previous_distance, next_distance;
    f32 expanded_limit;

    qcopy(&work[0], path + 4);
    work[1] = *point;
    best_fraction = 0.0f;
    distance = DistanceWithHeightTolerance_r(&work[0], &work[1], height_tolerance);
    best_segment = 0;
    if (*path == 0) {
        clear_u64_value(nearest);
        return 0;
    }

    expanded_limit = step + limit;
    do {
        passed_end = Spline_AdvanceByDistance_r(path, &work[0], &current, &current_fraction, step, loops);
        work[1] = *point;
        next_distance = DistanceWithHeightTolerance_r(&work[0], &work[1], height_tolerance);
        if (next_distance < distance) {
            distance = next_distance;
            best_segment = current;
            best_fraction = current_fraction;
        }
    } while (!passed_end);
    if (expanded_limit < distance)
        return 0;

    start = best_segment;
    current_fraction = best_fraction;
    Spline_AdvanceByDistance_r(path, &work[0], &start, &current_fraction, -step, loops);
    current_fraction = best_fraction;
    end = best_segment;
    Spline_AdvanceByDistance_r(path, &work[0], &end, &current_fraction, step, loops);
    end = offset_path_index(path, end, 1, loops);
    current = start;
    distance = 1000000000.0f;
    do {
        work[1] = *(Quad *)(path + 4 + current * 4);
        work[2] = *point;
        next_distance = DistanceWithHeightTolerance_r(&work[1], &work[2], height_tolerance);
        if (next_distance < distance) {
            distance = next_distance;
            best_segment = current;
        }
        if (current == end)
            break;
        current = (current + 1) % *path;
    } while (1);

    previous_distance = 1000000000.0f;
    if (best_segment > 0 || loops) {
        f32 distance;
        count = *path;
        previous = count - 1;
        previous = (best_segment + previous) % count;
        distance = get_nearest_point_on_path_piece(nearest, point, (Quad *)(path + 4 + previous * 4),
                                                   (Quad *)(path + 4 + best_segment * 4), height_tolerance);
        *segment = previous;
        /* Retail reads the segment vertex before the projected point. */
        work[1] = *(Quad *)(path + 4 + previous * 4);
        work[2] = *(Quad *)nearest;
        *fraction = DistanceWithHeightTolerance_r(&work[1], &work[2], 0.0f);
        previous_distance = distance;
    }
    count = *path;
    if (best_segment < count - 1 || loops) {
        next_distance =
            get_nearest_point_on_path_piece(&work[1], point, (Quad *)(path + 4 + best_segment * 4),
                                            (Quad *)(path + 4 + ((best_segment + 1) % count) * 4), height_tolerance);
        if (next_distance < previous_distance) {
            qcopy_nc(nearest, &work[1]);
            *segment = best_segment;
            work[2] = *(Quad *)(path + 4 + best_segment * 4);
            work[3] = *nearest;
            *fraction = DistanceWithHeightTolerance_r(&work[2], &work[3], 0.0f);
        }
    }
    return 1;
}

LINKER_REMNANT("asm/overlays", func_L00_0025F360);

/* An angle between -180 and 180 degrees.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/math_rotations_0025d238.c, FUN_L00_0025e310. */
f32 normalize_angle(f32 angle) {
    f32 whole;
    f32 turns;
    f32 pi = DEG(180);
    f32 full_turn = DEG(360);

    turns = angle + pi;
    turns /= full_turn;
    turns = split_float_fraction(&whole, turns);
    turns *= full_turn;
    return turns - pi;
}

extern int is_crate_moby(void *);
/* Is it a moby that is no crate, or a Metal Crate? */
int is_not_breakable_crate(char *m) {
    int result;
    if (m == 0) {
        result = 0;
    } else if (is_crate_moby(m) == 0) {
        result = 1;
    } else {
        result = ((Moby *)m)->oclass == MOBY_CLASS_METAL_CRATE;
    }
    return result;
}

extern int moby_array_start MACRO_ADDR;
extern int moby_array_last MACRO_ADDR;

/* Is it one of the mobys of this level, with a class from 500 to 540 (crates)? */
int is_crate_moby(void *m) {
    if (m == 0) {
        return 0;
    }
    if ((unsigned int)m < (unsigned int)moby_array_start || (unsigned int)moby_array_last < (unsigned int)m) {
        return 0;
    }
    return (unsigned int)*(unsigned short *)&((struct Moby *)m)->oclass - 500 < 41;
}

INCLUDE_ASM("asm/overlays", func_L00_0025F420);
/* Is it ammo that lies around? */
int is_ammo_moby(void *m) {
    short oclass = ((Moby *)m)->oclass;
    if (oclass == MOBY_CLASS_BOMB_GLOVE_AMMO || oclass == MOBY_CLASS_DEVESTATOR_AMMO ||
        oclass == MOBY_CLASS_VISIBOMB_AMMO || oclass == MOBY_CLASS_BLASTER_AMMO ||
        oclass == MOBY_CLASS_PYROCITOR_AMMO || oclass == MOBY_CLASS_MINE_GLOVE_AMMO ||
        oclass == MOBY_CLASS_TESLA_CLAW_AMMO || oclass == MOBY_CLASS_GLOVE_OF_DOOM_AMMO) {
        return 1;
    }
    return 0;
}

typedef struct {
    float f[4];
} PlainVec; /* KEPT: not aligned, though it is copied as 16 bytes */
typedef struct {
    int v[6];
} BurstColors;
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern float level_draw_frame_load MACRO_ADDR;
extern float cpu_frame_load MACRO_ADDR;
extern char g_debug_camera[];
extern CameraSystem player_camera_r __asm__("D_L00_00166D80");
extern FlashLight beam_explosion_blast_params;
extern FlashLight beam_explosion_alt_color_blast_params;
extern BurstColors color_swapped_burst_colors_r __asm__("D_L00_001E93B0");
extern BurstColors color_swapped_burst_fade_colors_r __asm__("D_L00_001E93C8");
extern int free_moby_slot_count MACRO_ADDR;

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern unsigned swap_packed_color_channels_r(unsigned, int) __asm__("func_L00_0025D140");
extern int rand_range_r(int, int) __asm__("func_L00_00258BC8");
extern void initialize_hit_descriptor_r(void *, void *, int, float) __asm__("func_L00_0025A890");

extern void *spawn_shrinking_effect_particle_with_gravity_and_secondary_spawns_v(void *, void *, int, int, int, int,
                                                                                 int, int,
                                                                                 float) __asm__("func_L00_0026CA10");

extern void *SpawnFallingSpark_r(void *, void *, int, int, int) __asm__("func_L00_002B0738");

extern int spawn_glow_particle_r(void *, void *, void *, float, int, int, int, int, int) __asm__("func_L00_002ADBB0");

extern int Moby_PlaySound_r(int, int, void *) __asm__("func_0022ED80");

/* A big explosion at a place (`pos`, or the moby when that is 0): it hits what is within `radius` (0: nothing) with
   `damage`, and makes sparks, pieces that fall and may smoke, fire and smoke, glows, a shake of the camera when it is
   in view, a sound (-1: none) and a light (0: none, below 0: of normal size). Less of it when it is far away, or when
   the frames take too long (`simpler`: -1 finds that out, else 1). `gold` swaps its colours. */
void spawn_explosion(Moby *m, void *unused, char *pos, float radius, float damage, int sparks, int fires, int smokes,
                     float glow_size, float white_glow_size, float glow_distance, float size, int sound,
                     float light_size, int shakes, int pieces, int simpler, unsigned char gold) {
    PlainVec up;
    PlainVec way;
    float distance;
    float load;
    float near;
    int near_fires;
    int i;

    *(VecQuad *)&way = 0;
    way.f[2] = g_frame_time_r * 8.0f * size;
    load = level_draw_frame_load + cpu_frame_load;
    *(VecQuad *)&up = *(VecQuad *)&way;
    if (simpler == -1) {
        simpler = 0;
        if (1.7f < load)
            simpler = 1;
    }
    if (pos == 0) {
        if (m == 0)
            return;
        pos = (char *)&m->pos;
    }
    {
        if (radius > 0.0f) {
            HitInfo hit;
            initialize_hit_descriptor_r(&hit, m, HIT_FROM_BLAST | 1, damage);
            hit.kind = HIT_KIND_BOMB;
            hit.strength = 1;
            hit.source_class = *(unsigned short *)&m->oclass;
            coll_sphere_mobys(radius, pos, 16, m, &hit);
        }
    }
    for (i = 0; i < sparks; i++) {
        {
            PlainVec way2;
            float a;
            float b;
            a = random_float_between(DEG(15), DEG(80));
            b = random_angle_radians();
            BuildSphericalOffset(&way2, size * (random_float_between(7.0f, 10.5f) * g_frame_time_r), b, a);
            way2.f[2] += g_frame_time_r * 3.0f;
            distance = size * 40000.0f;
            spawn_shrinking_effect_particle_with_gravity_and_secondary_spawns_v(
                pos, &way2, swap_packed_color_channels_r(0x4F007FFF, gold),
                swap_packed_color_channels_r(0x1F00007F, gold),
                rand_range_r(scale_ticks(60), scale_ticks(120)) - simpler * 10, 1, -1, -1, distance);
        }
    }
    FastVecSub(&way, g_debug_camera, pos);
    distance = FastVecLength(&way);
    {
        if (pieces != 0) {
            PlainVec push;
            PlainVec random;
            int i;
            *(VecQuad *)&random = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            *(VecQuad *)&push = *(VecQuad *)&random;
            if (distance < 14.0f) {
                way.f[2] += distance * 0.5f;
                vec_scale_to_length(&push, &push, distance / 5.0f * g_frame_time_r);
                vec_scale_to_length(&way, &way, (distance + distance) * g_frame_time_r);
                FastVecAdd(&push, &push, &way);
                clamp_vec_length(&push, &push, g_frame_time_r * 10.0f);
                SpawnFallingSpark_r(pos, &push, rand_range_r(scale_ticks(60), scale_ticks(90)), 0, 0);
            }
            pieces = pieces - 1;
            if (free_moby_slot_count < 11) {
                pieces = 0;
            } else {
                if (free_moby_slot_count - 10 < pieces)
                    pieces = free_moby_slot_count - 10;
            }
            for (i = 0; i < pieces; i++) {
                float a;
                float b;
                int smokes2;
                a = random_float_between(DEG(15), DEG(75));
                b = random_angle_radians();
                BuildSphericalOffset(&random, size * (random_float_between(7.0f, 10.5f) * g_frame_time_r), b, a);
                random.f[2] += g_frame_time_r + g_frame_time_r;
                smokes2 = 0;
                if (i % 3 == 0)
                    smokes2 = 1;
                SpawnFallingSpark_r(pos, &random, rand_range_r(scale_ticks(60), scale_ticks(90)), smokes2, 0);
            }
        }
    }
    if (distance < IntToFloat(fires) * 2.0f) {
        near_fires = truncate_float_to_s32_r(distance) / 2;
    } else {
        near_fires = fires;
    }
    near = 0.0f;
    if (distance < 7.0f)
        near = 7.0f - distance;
    {
        int i;
        for (i = 0; i < near_fires; i++) {
            BurstColors colors;
            BurstColors fade_colors;
            float fire_size;
            fire_size = random_float_between(8.0f, 10.0f) * g_frame_time_r;
            colors = color_swapped_burst_colors_r;
            fade_colors = color_swapped_burst_fade_colors_r;
            fire_size = fire_size - near * g_frame_time_r;
            fire_size = fire_size * size;
            spawn_fire_particle(pos, &up, swap_packed_color_channels_r(colors.v[random_integer_below(6)], gold),
                                swap_packed_color_channels_r(fade_colors.v[random_integer_below(6)], gold),
                                size * 400000.0f, rand_range_r(scale_ticks(15), scale_ticks(20)) - simpler * 3,
                                rand_range_r(scale_ticks(30), scale_ticks(45)) - simpler * 5, 0, 0, fire_size);
            spawn_fire_particle(pos, &up, 0x7FFFFFFF, 0xFFFFFF, size * 400000.0f,
                                rand_range_r(scale_ticks(5), scale_ticks(10)) - simpler * 2,
                                rand_range_r(scale_ticks(15), scale_ticks(20)) - simpler * 3, 0, 0, fire_size * 0.5f);
        }
    }
    {
        int i;
        for (i = 0; i < smokes; i++) {
            BurstColors colors = color_swapped_burst_colors_r;
            BurstColors fade_colors = color_swapped_burst_fade_colors_r;
            PlainVec velocity;
            PlainVec random;
            int color;
            int fade_color;
            *(VecQuad *)&random = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            *(VecQuad *)&velocity = *(VecQuad *)&random;
            vec_scale_to_length(&velocity, &velocity, size * (random_float_between(0.0f, 3.0f) * g_frame_time_r));
            color = swap_packed_color_channels_r(colors.v[random_integer_below(6)], gold);
            fade_color = swap_packed_color_channels_r(fade_colors.v[random_integer_below(6)], gold);
            spawn_smoke_particle(pos, &velocity, color, fade_color,
                                 rand_range_r(scale_ticks(30), scale_ticks(45)) - simpler * 5, 200000.0f);
        }
    }
    if (m != 0 && glow_size > 0.0f) {
        int first_red = 150;
        int first_blue = 150;
        int red = 127;
        int red_part;
        if (gold) {
            first_red = 70;
            first_blue = 70;
            red = 60;
        }
        red_part = red & 255;
        if (cpu_frame_load < 0.95f && glow_distance < distance) {
            spawn_glow_particle_r(m, pos, &up, glow_size, scale_ticks(16), first_red, 150, first_blue, 32);
            spawn_glow_particle_r(m, pos, &up, glow_size, scale_ticks(22), red_part, 127, 80, 32);
        }
        spawn_glow_particle_r(m, pos, &up, glow_size, scale_ticks(30), red_part, 127, 0, 48);
    }
    if (m != 0 && white_glow_size > 0.0f) {
        spawn_glow_particle_r(m, pos, &up, white_glow_size, scale_ticks(27), 255, 255, 255, 32);
    }
    {
        if (shakes) {
            PlainVec ball;
            *(VecQuad *)&ball = *(VecQuad *)pos;
            ball.f[3] = 2.0f;
            if (FastBSphereCheck(&ball, 10.0f) != -1) {
                player_camera_r.shake[0].amplitude = (distance < 20.0f) ? 0.4f - distance * 0.0175f : 0.050000012f;
                player_camera_r.shake[0].frames = scale_ticks(25);
            }
        }
    }
    if (m != 0 && sound != -1) {
        Moby_PlaySound_r(sound, 0, m);
    }
    if (light_size != 0.0f) {
        if (simpler == 0) {
            PlainVec ball;
            qcopy(&ball, pos);
            ball.f[3] = light_size;
            if (FastBSphereCheck(&ball, 100.0f) != -1) {
                if (0.0f < light_size) {
                    beam_explosion_blast_params.radius_max = light_size;
                    beam_explosion_blast_params.radius_min = light_size;
                    beam_explosion_blast_params.radius_start = light_size;
                } else {
                    beam_explosion_blast_params.radius_max = 15.0f;
                    beam_explosion_blast_params.radius_min = 15.0f;
                    beam_explosion_blast_params.radius_start = 15.0f;
                }
                if (gold) {
                    mine_camera_blast(&beam_explosion_alt_color_blast_params, pos, 0, 0);
                } else {
                    mine_camera_blast(&beam_explosion_blast_params, pos, 0, 0);
                }
            }
        }
    }
}

extern BurstColors color_swapped_burst_colors_r2 __asm__("D_L00_001E93B0");
extern BurstColors color_swapped_burst_fade_colors_r2 __asm__("D_L00_001E93C8");
extern CameraSystem player_camera_r2 __asm__("D_L00_00166D80");
extern FlashLight explosion_flash_descriptor NOT_SDA;

extern int Moby_PlaySound_r2(int, int, void *) __asm__("func_0022ED80");

/* A small explosion at a place: three clouds of fire, two glows, a shake of the camera when it is in view, a sound
   (-1: none) and a light (0: none, below 0: of normal size). Glows and sound need the moby. */
void spawn_small_explosion(char *m, char *pos, int sound, float size, float light_size) {
    Vec4A still;
    int left;
    float fire_size, cloud_size, glow_size, glow_size2;
    clear_u64_value(&still);
    for (left = 2; left >= 0; left--) {
        BurstColors colors;
        BurstColors fade_colors;
        fire_size = random_float_between(8.0f, 10.0f) * g_frame_time;
        cloud_size = size * 400000.0f;
        colors = color_swapped_burst_colors_r2;
        fade_colors = color_swapped_burst_fade_colors_r2;
        spawn_fire_particle(pos, &still, colors.v[random_integer_below(6)], fade_colors.v[random_integer_below(6)],
                            cloud_size, random_int_between(scale_ticks(15), scale_ticks(20)),
                            random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, fire_size * size);
    }
    if (m != 0) {
        glow_size = size * 4.0f;
        spawn_glow_particle(m, pos, &still, glow_size, scale_ticks(20), 127, 64, 0, 48);
        glow_size2 = size * 3.0f;
        spawn_glow_particle(m, pos, &still, glow_size2, scale_ticks(29), 96, 32, 0, 32);
    }
    {
        Vec4A ball;
        *(VecQuad *)&ball = *(VecQuad *)pos;
        ball.w = 2.0f;
        if (FastBSphereCheck(&ball, 10.0f) != -1) {
            CameraSystem *camera = &player_camera_r2;
            camera->shake[0].amplitude = size * 0.1f;
            camera->shake[0].frames = scale_ticks(20);
        }
    }
    if (m != 0 && ((Moby *)m)->state != MOBY_FREE && ((Moby *)m)->state != MOBY_DELETED && sound != -1) {
        Moby_PlaySound_r2(sound, 0, m);
    }
    if (light_size != 0.0f) {
        if (light_size > 0.0f) {
            explosion_flash_descriptor.radius_max = light_size;
            explosion_flash_descriptor.radius_min = light_size;
            explosion_flash_descriptor.radius_start = light_size;
        } else {
            explosion_flash_descriptor.radius_max = 13.0f;
            explosion_flash_descriptor.radius_min = 13.0f;
            explosion_flash_descriptor.radius_start = 13.0f;
        }
        mine_camera_blast(&explosion_flash_descriptor, pos, 0, 0);
    }
}

extern BurstColors burst_first_color_palette;
extern BurstColors burst_second_color_palette;

/* spawn_small_explosion in the colours of a gold weapon, without shake and sound. */
void spawn_small_gold_explosion(char *m, char *pos, float size, float light_size) {
    Vec4A still;
    BurstColors colors;
    BurstColors fade_colors;
    int glow[3];
    int left;
    float fire_size, cloud_size, glow_size, glow_size2;
    clear_u64_value(&still);
    for (left = 2; left >= 0; left--) {
        fire_size = random_float_between(8.0f, 10.0f) * g_frame_time;
        cloud_size = size * 500000.0f;
        colors = burst_first_color_palette;
        fade_colors = burst_second_color_palette;
        spawn_fire_particle(pos, &still, swap_packed_color_channels(colors.v[random_integer_below(6)], 1),
                            swap_packed_color_channels(fade_colors.v[random_integer_below(6)], 1), cloud_size,
                            random_int_between(scale_ticks(15), scale_ticks(20)),
                            random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, fire_size * size);
    }
    if (m != 0) {
        glow[0] = 127;
        glow[1] = 64;
        glow[2] = 0;
        swap_color_channel_words(&glow[0], &glow[1], &glow[2], 1);
        glow_size = size * 4.0f;
        spawn_glow_particle(m, pos, &still, glow_size, scale_ticks(20), *(unsigned char *)&glow[0],
                            *(unsigned char *)&glow[1], *(unsigned char *)&glow[2], 48);
        glow[0] = 96;
        glow[1] = 32;
        glow[2] = 0;
        swap_color_channel_words(&glow[0], &glow[1], &glow[2], 1);
        glow_size2 = size * 3.0f;
        spawn_glow_particle(m, pos, &still, glow_size2, scale_ticks(29), *(unsigned char *)&glow[0],
                            *(unsigned char *)&glow[1], *(unsigned char *)&glow[2], 32);
    }
    if (light_size != 0.0f) {
        if (light_size > 0.0f) {
            explosion_flash_descriptor.radius_max = light_size;
            explosion_flash_descriptor.radius_min = light_size;
            explosion_flash_descriptor.radius_start = light_size;
        } else {
            explosion_flash_descriptor.radius_max = 13.0f;
            explosion_flash_descriptor.radius_min = 13.0f;
            explosion_flash_descriptor.radius_start = 13.0f;
        }
        mine_camera_blast(&explosion_flash_descriptor, pos, 0, 0);
    }
}

/* Makes a vector that is longer than `max` that long. */
void ClampVectorLength(void *v, float max) {
    if (max < FastVecLength(v)) {
        vec_scale_to_length(v, v, max);
    }
}

extern int moby_array_start MACRO_ADDR;

/* Adds a moby to a list of numbers of mobys (the first number is how many there are), unless it is in it or there are
   `max`. */
void moby_index_list_add(int m, short *list, short max) {
    int index = ((m - moby_array_start) << 8) >> 16;
    int i;
    for (i = 1; i <= list[0]; i++) {
        if (list[i] == index)
            return;
    }
    if (list[0] < max) {
        list[0]++;
        list[list[0]] = index;
    }
}

extern s32 moby_array_start MACRO_ADDR;

/* Takes a moby out of a list of moby_index_list_add: the last one gets its place.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/math/rotations/0025d238.c, FUN_L00_0025f800. */
void moby_index_list_remove(s32 m, s16 *list) {
    s32 i;
    for (i = 1; i <= list[0]; i++) {
        if (moby_array_start + (list[i] << 8) == m) {
            list[i] = list[list[0]];
            list[0]--;
            return;
        }
    }
}

INCLUDE_ASM("asm/overlays", func_L00_002608D0);
/* The start of HomingMissileVars, as far as it is needed here. */
typedef struct MissileTarget {
    u8 pad[24];
    s32 target; /* 0x18 */
} MissileTarget;

extern u8 *moby_array_start_r3 __asm__("D_L00_00160098") MACRO_ADDR;

/* The homing missile that flies to a target, 0 when there is none.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/math/rotations/0025d238.c, FUN_L00_0025f878. */
Moby *find_homing_missile_by_target(s32 target) {
    s32 i;
    for (i = 1; i <= active_homing_missiles[0]; i++) {
        Moby *missile = (Moby *)(active_homing_missiles[i] * sizeof(Moby) + (s32)moby_array_start_r3);
        if (((MissileTarget *)missile->pvars)->target == target)
            return missile;
    }
    return 0;
}

INCLUDE_ASM("asm/overlays", func_L00_0026093C);

/* Adds a random number from -max to max to x, y and z. */
void add_random_offset_to_vector_xyz(float *v, float max) {
    v[0] += random_float_between(-max, max);
    v[1] += random_float_between(-max, max);
    v[2] += random_float_between(-max, max);
}

extern char *level_cylinders MACRO_ADDR;

/* Is a place in a cylinder of the level? Not when the number is below 0. */
int is_point_in_cylinder(void *pos, int number) {
    Vec4A offset;
    Vec4A in_shape;
    char *shape;
    if (number < 0) {
        return 0;
    }
    shape = level_cylinders + number * sizeof(LevelCuboid);
    FastVecSub(&offset, pos, &((LevelCuboid *)shape)->pos);
    offset.w = 0;
    transform_vector_by_basis(&in_shape, &offset, ((LevelCuboid *)shape)->inverse);
    if (vector_length_xy(&in_shape) < 1.0f) {
        if (-1.0f <= in_shape.z && in_shape.z <= 1.0f) {
            return 1;
        }
    }
    return 0;
}

extern int level_spheres MACRO_ADDR;
/* Is a place in a sphere of the level? Not when the number is below 0. */
int is_point_in_sphere(float *pos, int number) {
    float offset[4] __attribute__((aligned(16)));
    float in_shape[4] __attribute__((aligned(16)));
    char *shape;
    if (number >= 0) {
        shape = (char *)level_spheres + number * sizeof(LevelCuboid);
        FastVecSub(offset, pos, &((LevelCuboid *)shape)->pos);
        offset[3] = 0;
        transform_vector_by_basis(in_shape, offset, ((LevelCuboid *)shape)->inverse);
        if (FastVecLength(in_shape) < 1.0f)
            return 1;
    }
    return 0;
}

extern char g_hero[];
extern short decoy_list[]; /* how many there are, then the numbers of their mobys */
extern char *morphoray_chicken_slots[];
#define MORPHORAY_CHICKENS 20
#define DECOY_STANDS 3 /* Moby.state */

/* What an enemy goes for: the hero, or a Decoy or a chicken of the Morph-o-Ray that is nearer than `nearest` (and the
   nearest of those). Writes where it is to `lock` and returns LOCK_*. The hero does not count in a scene.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_view_0025fcb8.c, FUN_L00_0025fcb8. */
int FindNearestTargetMoby(Moby *m, TargetLock *lock, float nearest) {
    Hero *hero = (Hero *)g_hero;
    char *target;
    Moby *other;
    int result;
    int i;
    int j;
    float distance;

    target = *(char **)&hero->moby;
    result = LOCK_HERO;
    if (hero->state.control_mode == HERO_MODE_CUTSCENE || hero->state.current == HERO_STATE_STAND_STILL) {
        target = 0;
        result = LOCK_NONE;
    }
    for (i = 1; i <= decoy_list[0]; i++) {
        other = (Moby *)(moby_array_start_r + (decoy_list[i] << 8));
        if (other == 0)
            continue;
        if (other->oclass != MOBY_CLASS_DECOY && other->oclass != MOBY_CLASS_GOLD_DECOY)
            continue;
        if (other->state == MOBY_FREE)
            continue;
        if (other->state == MOBY_DELETED)
            continue;
        if (other->state != DECOY_STANDS)
            continue;
        distance = vec_distance_xy(&m->pos, &other->pos);
        if (distance < nearest) {
            target = (char *)other;
            nearest = distance;
            result = LOCK_DECOY;
        }
    }
    for (j = 0; j < MORPHORAY_CHICKENS; j++) {
        other = (Moby *)morphoray_chicken_slots[j];
        if (other == 0)
            continue;
        if (other->oclass != MOBY_CLASS_MORPHORAY_CHICKEN)
            continue;
        if (other->state == MOBY_FREE)
            continue;
        if (other->state == MOBY_DELETED)
            continue;
        if (other->command == 0)
            continue;
        distance = vec_distance_xy(&m->pos, &other->pos);
        if (distance < nearest) {
            target = (char *)other;
            nearest = distance;
            result = LOCK_DECOY;
        }
    }
    if (target != 0) {
        *(char **)&lock->moby = target;
        qcopy(&lock->pos, &((Moby *)target)->pos);
        qcopy(&lock->rot, &((Moby *)target)->rot);
        hero = (Hero *)g_hero;
        if (target == *(char **)&hero->moby) {
            qcopy(&lock->ground_point, &hero->motion.near_ground_point);
            qcopy(&lock->body_point, &hero->motion.body_center);
        } else {
            qcopy(&lock->body_point, (char *)lock);
            lock->body_point.f[2] += 0.6f;
            qcopy(&lock->ground_point, &lock->body_point);
        }
    } else {
        *(char **)&lock->moby = 0;
        qzero(&lock->pos);
        qzero(&lock->rot);
        qzero(&lock->body_point);
        qzero(&lock->ground_point);
    }
    lock->result = result;
    return result;
}

extern int IsPointInPolygon_r(void *, void *, int) __asm__("func_L00_0025A778");

/* FindNearestTargetMoby for an enemy that stays in a part of the level: nothing in the cuboids of a list of numbers
   (n - 1 of them) counts, or, without those, nothing outside a shape of points seen from above. */
int FindNearestEligibleMoby(Moby *m, TargetLock *lock, float nearest, int *cuboids, int cuboids_end, float *points,
                            int point_count) {
    Hero *hero = (Hero *)g_hero;
    char *target;
    Moby *decoy;
    Moby *chicken;
    int result;
    int i;
    int j;
    int k;
    int counts;
    float distance;

    target = *(char **)&hero->moby;
    result = LOCK_HERO;
    if (hero->state.control_mode == HERO_MODE_CUTSCENE || hero->state.current == HERO_STATE_STAND_STILL) {
        target = 0;
        result = LOCK_NONE;
    } else if (cuboids_end > 0) {
        for (k = 0; k < cuboids_end - 1; k++) {
            if (is_point_in_cuboid(&((Hero *)g_hero)->motion.pos, cuboids[k]) != 0) {
                target = 0;
                result = LOCK_NONE;
                break;
            }
        }
    } else if (points != 0 && point_count > 0) {
        if (IsPointInPolygon_r(&((Hero *)g_hero)->motion.pos, points, point_count) == 0) {
            target = 0;
            result = LOCK_NONE;
        }
    }
    for (i = 1; i <= decoy_list[0]; i++) {
        decoy = (Moby *)(moby_array_start_r + (decoy_list[i] << 8));
        if (decoy == 0)
            continue;
        if (decoy->oclass != MOBY_CLASS_DECOY && decoy->oclass != MOBY_CLASS_GOLD_DECOY)
            continue;
        if (decoy->state == MOBY_FREE)
            continue;
        if (decoy->state == MOBY_DELETED)
            continue;
        if (decoy->state != DECOY_STANDS)
            continue;
        counts = 1;
        distance = vec_distance_xy(&m->pos, &decoy->pos);
        if (nearest <= distance) {
            counts = 0;
        } else if (cuboids_end > 0) {
            for (k = 0; k < cuboids_end - 1; k++) {
                if (is_point_in_cuboid(&decoy->pos, cuboids[k]) != 0) {
                    counts = 0;
                    break;
                }
            }
        } else if (points != 0 && point_count > 0) {
            if (IsPointInPolygon_r(&decoy->pos, points, point_count) == 0)
                counts = 0;
        }
        if (counts) {
            target = (char *)decoy;
            result = LOCK_DECOY;
            nearest = distance;
        }
    }
    for (j = 0; j < MORPHORAY_CHICKENS; j++) {
        chicken = (Moby *)morphoray_chicken_slots[j];
        if (chicken == 0)
            continue;
        if (chicken->oclass != MOBY_CLASS_MORPHORAY_CHICKEN)
            continue;
        if (chicken->state == MOBY_FREE)
            continue;
        if (chicken->state == MOBY_DELETED)
            continue;
        if (chicken->command == 0)
            continue;
        counts = 1;
        distance = vec_distance_xy(&m->pos, &chicken->pos);
        if (nearest <= distance) {
            counts = 0;
        } else if (cuboids_end > 0) {
            for (k = 0; k < cuboids_end - 1; k++) {
                if (is_point_in_cuboid(&chicken->pos, cuboids[k]) != 0) {
                    counts = 0;
                    break;
                }
            }
        } else if (points != 0 && point_count > 0) {
            if (IsPointInPolygon_r(&chicken->pos, points, point_count) == 0)
                counts = 0;
        }
        if (counts) {
            target = (char *)chicken;
            result = LOCK_DECOY;
            nearest = distance;
        }
    }
    if (target != 0) {
        *(char **)&lock->moby = target;
        qcopy(&lock->pos, &((Moby *)target)->pos);
        qcopy(&lock->rot, &((Moby *)target)->rot);
        hero = (Hero *)g_hero;
        if (target == *(char **)&hero->moby) {
            qcopy(&lock->ground_point, &hero->motion.near_ground_point);
            qcopy(&lock->body_point, &hero->motion.body_center);
        } else {
            qcopy(&lock->body_point, (char *)lock);
            lock->body_point.f[2] += 0.6f;
            qcopy(&lock->ground_point, &lock->body_point);
        }
    } else {
        *(char **)&lock->moby = 0;
        qzero(&lock->pos);
        qzero(&lock->rot);
        qzero(&lock->body_point);
        qzero(&lock->ground_point);
    }
    lock->result = result;
    return result;
}

/* How a moby moved in this frame, for what stands on it (MobyRide), 0 when it has no such block. KEPT: an int. */
int get_moby_ride(char *m) {
    if (m == 0)
        return 0;
    if (!(((Moby *)m)->flags & MOBY_HAS_BLOCKS))
        return 0;
    return (int)((MobyBlocks *)((Moby *)m)->pvars)->ride;
}

/* Moves what stands on a moby with it: turns its place around the moby and its rotation, and adds the step. Returns 0
   when the moby has no MobyRide. */
int RotateWithMoby(int ignored, char *m, char *pos, void *rot, char *new_pos, void *new_rot) {
    MobyRide *ride = (MobyRide *)get_moby_ride(m);
    float turn[16];
    float matrix[16];
    char *middle;
    if (ride == 0) {
        return 0;
    }
    middle = &((Moby *)m)->pos;
    euler_to_matrix(turn, &ride->turn);
    FastVecAdd(new_pos, pos, &ride->step);
    FastVecSub(new_pos, new_pos, middle);
    transform_vector_by_basis(new_pos, new_pos, turn);
    FastVecAdd(new_pos, new_pos, middle);
    euler_to_matrix(matrix, rot);
    multiply_matrix(matrix, turn, matrix);
    matrix_to_euler(matrix, new_rot);
    return 1;
}

extern int pose_to_moby_space(int, char *, float *, float *, float *, float *);

/* Where something is that hangs on moby `o`: turns its place and rotation in the space of that moby into ones in the
   level, and adds the step of the moby when that is updated after `m`. Returns 0 when the moby has no MobyRide. */
int pose_from_moby_space(int m, char *carrier, float *pos, float *rot, float *level_pos, float *level_rot) {
    float carrier_turn[16] __attribute__((aligned(16)));
    float turn[16] __attribute__((aligned(16)));
    float step[4] __attribute__((aligned(16)));
    MobyRide *ride = (MobyRide *)get_moby_ride(carrier);
    if (ride == 0)
        return 0;
    transform_vector_by_basis(level_pos, pos, &((Moby *)carrier)->rot_row0);
    FastVecAdd(level_pos, level_pos, &((Moby *)carrier)->pos);
    euler_to_matrix(turn, rot);
    copy_matrix_rotation(carrier_turn, &((Moby *)carrier)->rot_row0);
    multiply_matrix(turn, carrier_turn, turn);
    matrix_to_euler(turn, level_rot);
    if (ride->flags & MOBY_RIDE_FULL_STEP) {
        FastVecAdd(level_pos, level_pos, &ride->step);
        pose_to_moby_space(m, carrier, level_pos, level_rot, pos, rot);
        return 1;
    }
    if (((Moby *)m)->class_slot != 0) {
        if (((Moby *)m)->class_slot < ((Moby *)carrier)->class_slot) {
            qcopy(step, &ride->step);
            ClampVectorLength(step, 1.0f);
            FastVecAdd(level_pos, level_pos, step);
        }
    }
    return 1;
}

/* The opposite of pose_from_moby_space: a place and a rotation in the level become ones in the space of a moby. KEPT:
   the matrix of the rotation goes into `local_rot` and on into the stack place after it. */
int pose_to_moby_space(int m, char *carrier, float *pos, float *rot, float *local_pos, float *local_rot) {
    float inverse[16];
    float way[4];
    float turn[4];
    float rest_of_turn[12];
    if (get_moby_ride(carrier) == 0)
        return 0;
    FastVecSub(way, pos, &((Moby *)carrier)->pos);
    matrix_from_basis_rows(inverse, &((Moby *)carrier)->rot_row0);
    transform_vector(local_pos, way, inverse);
    euler_to_matrix(turn, rot);
    multiply_matrix(turn, inverse, turn);
    matrix_to_euler(turn, local_rot);
    return 1;
}

typedef struct {
    int a[16];
} Matrix __attribute__((aligned(16)));
/* Fills a MobyRide: the step, and the turn from the old rotation to the new one. */
void get_moby_ride_from_poses(char *ride, Vec4A *step, void *old_rot, void *new_rot) {
    Matrix old_inverse, new_matrix, turn;
    euler_to_matrix(&old_inverse, old_rot);
    matrix_from_basis_rows(&old_inverse, &old_inverse);
    euler_to_matrix(&new_matrix, new_rot);
    multiply_matrix(&turn, &old_inverse, &new_matrix);
    matrix_to_euler(&turn, ride);
    qcopy(&((MobyRide *)ride)->step, step);
}
#define LEVELS 20
extern unsigned char level_available[];

extern int g_current_level_index MACRO_ADDR;

/* Makes a planet reachable: the next one on the map of the ship, with a message when it is not the one the hero is
   on.
   From Lombyte's project (GPL-3.0), FUN_L00_002607d0 (PR #66), adapted to PAL. */
void unlock_planet(int level) {
    int planets = 0;
    int i;
    if (level_available[level] == 0) {
        for (i = 0; i < LEVELS; i++) {
            if (level_available[i])
                planets++;
        }
        level_available[level] = 1;
        gGalaxyList[planets] = level;
        if (level != g_current_level_index)
            queue_planet_unlock_message(level);
    }
}

extern unsigned char item_available[] NOT_SDA;
extern unsigned char items_acquired[] NOT_SDA;
extern int weapon_ammo_counts[] NOT_SDA;

extern int item_pickup_banner_ids[] NOT_SDA; /* the text for each item, then for one the player has; -1 none */
#define ITEM_BANNERS 37
extern VendorItemPrice item_price_table[] NOT_SDA;
extern ItemDef item_defs[] NOT_SDA;

extern unsigned char vendor_stock[] MACRO_ADDR;

/* Gives the player an item: shows its message, lets the vendor sell its ammo instead of it, gives some ammo, and puts
   a thing for the hand into the quick select. With `equip` the hero takes it too. One they have already only shows
   the other message. */
void grant_inventory_item(int item, int equip) {
    unsigned char *available = &item_available[item];
    unsigned char *acquired = &items_acquired[item];
    int banner = item + ITEM_BANNERS;
    int *text;
    int i;

    if (*available == 0) {
        banner = item;
    }
    text = &item_pickup_banner_ids[banner];
    *acquired = 1;
    if (*text != -1) {
        queue_dialogue_message(*text, scale_ticks(300));
    }
    if (*available == 0) {
        VendorItemPrice *price;
        *available = 1;
        price = &item_price_table[item];
        *acquired = 1;
        if (price->ammo_price != 0) {
            int *ammo = &weapon_ammo_counts[item];
            int count = price->initial_ammo;
            if (count < *ammo) {
                count = *ammo;
            }
            *ammo = count;
        }
        for (i = 0; i < 20; i++) {
            if (item != 0 && level_item_ids[i] == item) {
                int j;
                for (j = 0;; j++) {
                    unsigned char stocked = vendor_stock[j];
                    if ((stocked & VENDOR_STOCK_ITEM) == item || stocked == 255) {
                        vendor_stock[j] = item | VENDOR_STOCK_AMMO;
                        break;
                    }
                }
                break;
            }
        }
        if (equip != 0) {
            int slot = item_defs[item].slot;
            if (slot == 0) {
                g_hero_v.pending_item[0] = item;
            } else if (slot == 3) {
                g_hero_v.pending_item[3] = item;
            } else if (slot == 2) {
                g_hero_v.pending_item[2] = item;
            }
        }
        if (item_defs[item].slot == 0) {
            for (i = 0; i < 8 && quick_select_items[i] != 0; i++) {
            }
            if (i < 8) {
                quick_select_items[i] = item;
            }
        }
    }
}
