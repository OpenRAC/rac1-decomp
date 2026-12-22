/* Two helpers of the Snagglebeast fight (snagglebeast.c): the sparks that its stomp throws up, and how near a line
   comes to a sphere, for its suction beam and the hero. See docs/game/umbris_snagglebeast.md. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "callees.h"
#include "include_asm.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"

extern int truncate_float_to_s32(float);

extern unsigned char *umbris_part_type65_textures[]; /* the pictures for PART_TYPE_WHITE_SPARK */

/* Type 65: a white spark that gets red (update_white_spark_particle). */
void spawn_white_spark_particle(void *pos, void *vel) {
    Particle *part = (Particle *)create_part(PART_TYPE_WHITE_SPARK);
    if (part) {
        WhiteSparkData *data = (WhiteSparkData *)part->data;
        qcopy(&part->pos, pos);
        part->color = PackColorRGBA(1.0f, 1.0f, 1.0f, 0.6f);
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->size = random_float_between(20000.0f, 120000.0f);
        part->spin = 0;
        part->texture = *umbris_part_type65_textures[0];
        data->r = 1.0f;
        data->g = 1.0f;
        data->b = 1.0f;
        data->a = 0.6f;
        part->timer = scale_ticks(80);
        qcopy(data, vel);
    }
}

/* Puts in `out` the point of the line from `start` to `end` that is nearest to the surface of a sphere (`center`,
   `radius`), and returns how far it is from that surface; below 1% of the radius counts as 0. When the line goes
   through the sphere there are two such points: the better one, or of two equal ones that nearer to `near`. */
float select_segment_point_near_sphere_surface(char *out, char *near, char *center, char *start, char *end,
                                               float radius) {
    VecQuad work[5]; /* start from the centre, the line, the point nearest to the centre, where it comes in, goes out */
    VecQuad *exit_point;
    float distance, to_entry, to_exit, half, entry, exit, length_sq, dot, middle, entry_off, limit, half_sq;
    FastVecSub(work + 0, start, center);
    FastVecSub(work + 1, end, start);
    length_sq = FastVecDot(work + 1, work + 1);
    dot = FastVecDot(work + 0, work + 1);
    middle = -dot / length_sq;
    FastVecScale(work + 2, work + 1, middle);
    FastVecAdd(work + 2, work + 2, start);
    distance = fast_vec_dist(work + 2, center);
    if (distance < radius) {
        half_sq = radius * radius - distance * distance;
        half = square_root(half_sq);
        half = half / FastVecLength(work + 1);
        entry = middle - half;
        if (entry < 0)
            entry = 0;
        else if (entry > 1)
            entry = 1;
        exit = middle + half;
        if (exit < 0)
            exit = 0;
        else if (exit > 1)
            exit = 1;
        FastVecScale(work + 3, work + 1, entry);
        FastVecAdd(work + 3, work + 3, start);
        to_entry = fast_vec_dist(work + 3, center);
        entry_off = absolute_float(to_entry - radius);
        limit = radius * 0.01f;
        if (entry_off < limit)
            entry_off = 0;
        exit_point = work + 4;
        FastVecScale(exit_point, work + 1, exit);
        FastVecAdd(exit_point, exit_point, start);
        to_exit = fast_vec_dist(exit_point, center);
        middle = absolute_float(to_exit - radius); /* from here on: how far the exit is from the surface */
        if (middle < limit)
            middle = 0;
        if (entry_off < middle ||
            (entry_off == middle && fast_vec_dist(work + 3, near) < fast_vec_dist(exit_point, near))) {
            qcopy(out, work + 3);
            distance = entry_off;
        } else {
            qcopy(out, exit_point);
            distance = middle;
        }
    } else {
        if (middle < 0) {
            qcopy(out, start);
            distance = absolute_float(fast_vec_dist(out, center) - radius);
        } else if (1.0f < middle) {
            qcopy(out, end);
            distance = absolute_float(fast_vec_dist(out, center) - radius);
        } else {
            /* BUG: this gives the distance to the centre, not to the surface. */
            qcopy(out, work + 2);
        }
        if (distance < radius * 0.01f)
            distance = 0;
    }
    return distance;
}
