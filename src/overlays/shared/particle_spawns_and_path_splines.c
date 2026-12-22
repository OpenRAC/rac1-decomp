/* Some particles, and the paths of things that walk along smooth curves: each point of a path has a tangent, and
   between two points it is a Hermite curve. */
#include "common.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "enums/part_type.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "overlays/shared/moby_ground_collision.h"
#include "data/level_01.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "core/libc/printf_rand.h"
#include "structs/moby.h"

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern unsigned char *novalis_part_type10_textures[];

/* Type 10: a yellow light that grows and fades out (update_blue_shift_particle). */
void spawn_blue_shift_particle(char *pos, char *vel) {
    Particle *part = (Particle *)create_part(PART_TYPE_BLUE_SHIFT);
    if (part != 0) {
        BlueShiftData *data = (BlueShiftData *)part->data;
        qcopy(&part->pos, pos);
        part->color = PackColorRGBA(0.425f, 0.425f, 0.225f, 1.0f);
        part->draw_range = truncate_float_to_s32_r(8.0f) - 96;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->size = random_float_between(60900.0f, 90300.0f);
        part->spin = 0;
        part->texture = *novalis_part_type10_textures[0];
        data->red = 0.425f;
        data->green = 0.425f;
        data->blue = 0.225f;
        data->alpha = 1.0f;
        part->timer = scale_ticks(87);
        qcopy(data, vel);
    }
}

extern unsigned char *novalis_part_type14_textures;

/* Type 14: a light at the place of a moby that turns by spin_speed, one way or the other. It stays there and fades out
   in 6 ticks, as its state is 1. */
char *spawn_attached_particle(int spin_speed, Moby *moby) {
    Particle *part = (Particle *)create_part(PART_TYPE_ATTACHED);
    int value;
    AttachedData *data;
    if (part) {
        qcopy(&part->pos, &moby->pos);
        part->pos.f[0] += randf_sym(0.0f, 0.03f);
        part->pos.f[1] += randf_sym(0.0f, 0.03f);
        part->pos.f[2] += randf_sym(0.0f, 0.03f);
        part->color = -1;
        value = truncate_float_to_s32_r(4.0f);
        part->draw_range = value - 96;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->size = 29400.0f;
        part->spin = random_integer_below(255);
        part->texture = *novalis_part_type14_textures;
        part->timer = scale_ticks(6);
        data = (AttachedData *)part->data;
        data->target = moby;
        data->state = 1;
        if (spin_speed == 0) {
            *(int *)&data->spin_speed = 0;
        } else if (random_integer_below(2)) {
            *(int *)&data->spin_speed = spin_speed;
        } else {
            *(int *)&data->spin_speed = -spin_speed;
        }
    }
    return (char *)part;
}

extern char *novalis_part_type41_textures[];
extern int truncate_float_to_s32(float);

/* Type 41: one of the pictures of digits, to show something while debugging. `timer` -1 stays. With a `blend`
   of 255 the lowest bit of `layer` says how it is drawn: 1 adds, 0 blends.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/0027f660.c, FUN_L01_00285768. */
char *spawn_number_particle(float size, void *pos, int moby, int digit, int color, unsigned char layer, short timer,
                            unsigned char blend) {
    Particle *part = (Particle *)create_part(PART_TYPE_NUMBER);
    if (part != 0) {
        int *data = (int *)part->data;
        qcopy(&part->pos, pos);
        part->color = color;
        if (blend == 255) {
            part->draw_range = (layer >> 5) * 16 + truncate_float_to_s32(4.0f);
            if (layer & 1) {
                part->blend = PART_ADDS;
            } else {
                part->blend = PART_BLENDS;
            }
        } else {
            part->draw_range = layer;
            part->blend = blend;
        }
        part->shape = 0;
        part->texture = novalis_part_type41_textures[0][digit];
        part->size = size * PART_SIZE_ONE;
        part->timer = timer;
        part->spin = 160;
        *data = *&moby; /* KEPT: the address changes the registers */
    }
    return (char *)part;
}

extern int truncate_float_to_s32(float);

extern unsigned char *novalis_part_type52_textures;

/* Type 52: lies on the ground and goes from a colour and size to another. */
unsigned char *spawn_tween_particle(void *pos, int color_start, int color_end, int life, float size_start,
                                    float size_end) {
    Particle *part = (Particle *)create_part(PART_TYPE_TWEEN);
    if (part != 0) {
        TweenData *data = (TweenData *)part->data;
        qcopy(&part->pos, pos);
        part->pos.f[2] += 0.05f;
        part->color = color_start;
        part->blend = PART_BLENDS;
        part->draw_range = truncate_float_to_s32(4.0f) + 32;
        part->shape = 1;
        part->texture = *novalis_part_type52_textures;
        part->timer = life;
        part->size = size_start * PART_SIZE_ONE;
        part->spin = random_integer_below(255);
        data->color_start = color_start;
        data->color_end = color_end;
        data->size_start = size_start;
        data->size_end = size_end;
        data->inv_life = 1.0f / IntToFloat(life);
    }
    return (unsigned char *)part;
}

extern unsigned char novalis_part_type74_textures[];
/* Type 74: a spark that flies with a moby, as `def` says. */
unsigned char *spawn_spark_on_moby_particle(Moby *moby, char *pos, float *vel, MobySparkDef *def, int adds) {
    float offset[4];
    float matrix[16];
    Particle *part = (Particle *)create_part(PART_TYPE_SPARK_ON_MOBY);
    if (part) {
        MobySparkData *data;
        part->draw_range = truncate_float_to_s32_r(4.0f) - 96;
        if (adds)
            part->blend = PART_ADDS;
        else
            part->blend = PART_BLENDS;
        part->shape = 0;
        data = (MobySparkData *)part->data;
        part->texture = **(unsigned char **)novalis_part_type74_textures;
        part->spin = rand();
        *(int *)&part->size = 0;
        qcopy(&part->pos, pos);
        data->vel[0] = vel[0];
        data->vel[1] = vel[1];
        data->vel[2] = vel[2];
        FastVecSub(offset, pos, &moby->pos);
        qzero(matrix);
        qzero(matrix + 4);
        qzero(matrix + 8);
        qzero(matrix + 12);
        matrix_from_basis_rows(matrix, &moby->rot_row0);
        transform_vector(offset, offset, matrix);
        data->offset[0] = offset[0];
        data->offset[1] = offset[1];
        data->offset[2] = offset[2];
        data->moby = moby;
        data->def = def;
        part->timer = *(unsigned short *)&def->life;
        part->color = def->color_start;
    }
    return (unsigned char *)part;
}

LINKER_REMNANT("asm/overlays", func_L01_0028C1D0);

/* Starts on the path of path_number, and works out the length of each piece of it (from the last point to the first
   too). KEPT: adds 0.5 to the z of each point and takes it away again. */
void initialize_path_descriptor(PathWalk *walk) {
    int i;
    LevelPath *path;
    walk->started = 0;
    walk->unk_08 = 0;
    walk->path = (LevelPath *)novalis_paths[walk->path_number];
    for (i = 0; i < walk->path->count; i++) {
        path = walk->path;
        walk->path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
        walk->path->points[i].z += 0.5f;
        walk->path->points[i].z -= 0.5f;
    }
}

/* The number of the point of a path whose distance from `pos` is nearest to `target`. BUG: it keeps the distance of
   the best one, not how far that is from the target. */
int select_point_index_by_distance(void *pos, LevelPath *path, float target) {
    int best = 0;
    int i;
    float best_difference = 1e11f;
    for (i = 0; i < path->count; i++) {
        float distance = fast_vec_dist(&path->points[i], pos);
        if (absolute_float(distance - target) < best_difference) {
            best_difference = distance;
            best = i;
        }
    }
    return best;
}

/* Puts in `out` the point of a path that a moby goes to next, on its way to the point nearest to a target, and
   returns its number; or the target itself and -1 when no point is nearer to it than the moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_0027f660.c, FUN_L01_0028b5e0. */
int select_list_point_toward_target(Moby *moby, LevelPath *path, char *target, char *out) {
    int from = -1;
    int to = -1;
    float from_distance = 10000.0f;
    float to_distance = 10000.0f;
    float moby_to_target = fast_vec_dist(&moby->pos, target);
    int i;

    for (i = 0; i < path->count; i++) {
        float to_target = fast_vec_dist(&path->points[i], target);
        float to_moby = fast_vec_dist(&path->points[i], &moby->pos);
        if (to_moby < from_distance) {
            from_distance = to_moby;
            from = i;
        }
        if (to_target < moby_to_target) {
            if (to_target < to_distance) {
                to_distance = to_target;
                to = i;
            }
        }
    }
    if (to != -1) {
        if (from == to) {
            qcopy(out, &path->points[from]);
            return from;
        }
        if (from < to) {
            qcopy(out, &path->points[from + 1]);
            return from + 1;
        }
        qcopy(out, &path->points[from - 1]);
        return from - 1;
    }
    qcopy(out, target);
    return -1;
}

/* The point of a path with a number: it starts again after the last one, and a number below 0 counts back from it. */
void *get_path_node(void *walk_of, int number) {
    int last = ((PathWalk *)walk_of)->state < 0 ? 0 : ((PathWalk *)walk_of)->path->count - 1;
    LevelPath *path = ((PathWalk *)walk_of)->path;
    if (number < 0) {
        return &path->points[last + number + 1];
    }
    if (last < number) {
        last++;
        return &path->points[number % last];
    }
    return &path->points[number];
}

INCLUDE_ASM("asm/overlays", func_L01_0028C5B8);
INCLUDE_ASM("asm/overlays", func_L01_0028C5D0);
/* As get_path_node, for the number only. BUG: below 0 it counts back from one before the last. */
int resolve_path_node_index(PathWalk *walk, int number) {
    int last = walk->state < 0 ? 0 : walk->path->count - 1;
    if (number < 0) {
        return last + number;
    }
    if (last < number) {
        last++;
        return number % last;
    }
    return number;
}

INCLUDE_ASM("asm/overlays", func_L01_0028C618);
INCLUDE_ASM("asm/overlays", func_L01_0028C628);
/* Goes to the next point of the path, or from the last one to the first, and returns its number. */
int advance_path_node_index(PathWalk *walk) {
    int last = 0;
    int next;
    if (walk->state >= 0) {
        last = walk->path->count - 1;
    }
    next = walk->point + 1;
    if (last < next) {
        next %= last + 1;
    }
    walk->point = next;
    return next;
}

extern void *libc_memset(void *, int, unsigned int);
extern void *get_path_node(void *, int);

/* The tangent at a point, `offset` points from the one a walk is at: a mix of the ways to the one before and the one
   after. `tension` 1 makes it 0, `bias` gives more to the one or the other. It is not longer than 1.1 times the
   shorter way. */
void compute_path_node_tangent(void *out, PathWalk *walk, int offset, float tension, float bias) {
    void *points[3];
    float from_before[4];
    float to_after[4];
    float tangent[4];
    float length1, length2, max_length, length;
    float after_weight, before_weight;
    libc_memset(points, 0, 12);
    points[0] = get_path_node(walk, walk->point + offset - 1);
    points[1] = get_path_node(walk, walk->point + offset);
    points[2] = get_path_node(walk, walk->point + offset + 1);
    {
        before_weight = (1.0f - tension) * (bias + 1.0f) * 0.5f;
        after_weight = (1.0f - tension) * (1.0f - bias) * 0.5f;
    }
    length1 = fast_vec_dist(points[0], points[1]);
    length2 = fast_vec_dist(points[1], points[2]);
    if (length1 < length2)
        max_length = length1;
    else
        max_length = length2;
    FastVecSub(from_before, points[1], points[0]);
    FastVecScale(from_before, from_before, before_weight);
    FastVecSub(to_after, points[2], points[1]);
    FastVecScale(to_after, to_after, after_weight);
    FastVecAdd(tangent, from_before, to_after);
    max_length = max_length * 1.1f;
    length = FastVecLength(tangent);
    if (max_length < length) {
        vec_scale_to_length(out, tangent, max_length);
    } else {
        *(VecQuad *)out = *(VecQuad *)tangent;
    }
}

/* The point at t (0 to 1) of the curve from `start` to `end` with a tangent at each. */
void evaluate_cubic_hermite_segment(float t, void *out, void *start, void *end, void *start_tangent,
                                    void *end_tangent) {
    char part[16];
    float t2 = t * t;
    float t3 = t2 * t;
    float squared3 = t2 * 3.0f;
    float cubed2 = t3 + t3;
    float squared2 = t2 + t2;
    FastVecScale(out, start, cubed2 - squared3 + 1.0f);
    FastVecScale(part, start_tangent, t3 - squared2 + t);
    FastVecAdd(out, out, part);
    FastVecScale(part, end_tangent, t3 - t2);
    FastVecAdd(out, out, part);
    FastVecScale(part, end, squared3 - cubed2);
    FastVecAdd(out, out, part);
}
#define CURVE_STEP 0.05f /* of t, to measure a piece */

int resolve_path_node_index_v(PathWalk *walk, int number) __asm__("func_L01_0028C5F0");

/* Measures the curve of every piece of a path into the w of its point, and returns the whole length. `show` draws the
   points and the curve with numbers.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/0027f660.c, FUN_L01_0028bb90. */
float compute_sampled_spline_path_lengths(float tension, float bias, PathWalk *walk, int show, void *moby) {
    Vec4 tangent;
    Vec4 next_tangent;
    Vec4 point;
    Vec4 next_point;
    Vec4 place;
    Vec4 last_place;
    int count = walk->path->count;
    int saved_point = walk->point;
    int i;
    float total = 0.0f;

    walk->point = 0;
    next_point.q = *(VecQuad *)&walk->path->points[0];
    if (show) {
        spawn_number_particle(0.666f, &next_point, (int)moby, 0, 0x80101080, 127, -1, 255);
    }
    /* KEPT: the float arguments before the int one: the calling convention puts both in the same registers, but this
       way they are set in the right order. */
    ((void (*)(void *, PathWalk *, float, float, int))compute_path_node_tangent)(&next_tangent, walk, tension, bias, 0);

    i = 0;
    while (i < count) {
        float t;
        float step;
        float length;
        int next;
        point.q = next_point.q;
        tangent.q = next_tangent.q;
        if (show) {
            spawn_number_particle(1.0f, &point, (int)moby, i % 15 + 2, 0x80108010, 127, -1, 255);
        }
        t = CURVE_STEP;
        next = resolve_path_node_index_v(walk, i + 1);
        length = 0.0f;
        next_point.q = *(VecQuad *)&walk->path->points[next];
        walk->point = i;
        ((void (*)(void *, PathWalk *, float, float, int))compute_path_node_tangent)(&next_tangent, walk, tension, bias,
                                                                                     1);
        last_place.q = point.q;
        step = t;
        do {
            if (show) {
                spawn_number_particle(0.2f, &last_place, (int)moby, 0, 0x80404080, 127, -1, 255);
            }
            evaluate_cubic_hermite_segment(t, &place, &point, &next_point, &tangent, &next_tangent);
            t += step;
            length += fast_vec_dist(&last_place, &place);
            last_place.q = place.q;
        } while (t <= 1.0f);
        total += length;
        walk->path->points[i].w = length;
        i++;
    }
    walk->point = saved_point;
    return total;
}
