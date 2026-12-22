/* Points and polygons seen from above, for the areas that paths go around: whether a point is outside, and the closest
   place on the edge. Only the butterflies use them (polygon_edge_collision.c). Starts at 0x0024D4A8 (was
   mobyutil_0024D4A8.c). */
#include "common.h"
#include "include_asm.h"
#include "game/math/fastfunc.h"
#include "asm_functions/executable.h"
#include "structs/vector.h"

/* 1 + the number of the first edge that has the point on its left, 0 when no edge does. When the corners go around
   clockwise, 0 means that the point is inside; it is exact only for an area without inward corners. */
int find_edge_left_of_point(Vec4 *point, Vec4 *corners, int count) {
    int i;

    for (i = 0; i < count; i++) {
        if ((corners[(i + 1) % count].f[0] - corners[i].f[0]) * (point->f[1] - corners[i].f[1]) -
                (corners[(i + 1) % count].f[1] - corners[i].f[1]) * (point->f[0] - corners[i].f[0]) >
            0.0f) {
            return i + 1;
        }
    }
    return 0;
}

/* The last five instructions of the function above: in the game the two are one function
   (config/overlays/joined.tsv). */
INCLUDE_ASM("asm/overlays", func_L04_0024D534);

/* Writes the place on the edge from `from` to `to` that is closest to `point` into `out`. It crosses the line of the
   edge with a line through the point that stands square on it. Returns where on the edge that is: 0 at `from`, 1 at
   `to`; below 0 or above 1 it is not on the edge, and `out` is the closer end. */
float find_closest_point_on_segment_xy(Vec4 *out, Vec4 *from, Vec4 *to, Vec4 *point) {
    float edge[4];
    float square[4]; /* the way back from a second point of the square line to `point` */
    float to_from[4];
    float second[4];
    float det, part, on_edge;

    FastVecSub(edge, to, from);
    FastVecSub(to_from, from, point);
    second[0] = edge[1];
    second[1] = -edge[0];
    FastVecAdd(second, point, second);
    FastVecSub(square, point, second);
    det = edge[1] * square[0] - edge[0] * square[1];
    if (absolute_float(det) < 0.0001f) {
        qcopy(out, from); /* the edge has no length */
        return 0.0f;
    }
    det = 1.0f / det;
    part = square[1] * to_from[0] - square[0] * to_from[1];
    part = part * det;
    on_edge = part;
    if (on_edge < 0.0f) {
        on_edge = 0.0f;
    }
    if (1.0f < on_edge) {
        on_edge = 1.0f;
    }
    FastVecScale(out, edge, on_edge);
    FastVecAdd(out, out, from);
    return part;
}

/* Writes the place on the edge of the area that is closest to `point` into `out`. Returns 1 when the point is outside
   of the area. */
int find_closest_polygon_edge_point(Vec4 *out, Vec4 *point, Vec4 *corners, int count) {
    Vec4 place;
    float way[4];
    float closest;
    int i;
    int is_outside = find_edge_left_of_point(point, corners, count) != 0;
    closest = 0;
    for (i = 0; i < count; i++) {
        float dist;
        find_closest_point_on_segment_xy(&place, &corners[i], &corners[(i + 1) % count], point);
        FastVecSub(way, point, &place);
        dist = FastVecLength(way);
        if (i == 0 || dist < closest) {
            closest = dist;
            qcopy(out, &place);
        }
    }
    return is_outside;
}
