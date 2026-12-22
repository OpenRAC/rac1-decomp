/* A step along a path, for mobys that go round on one. Starts at 0x00295880 (was partupd_00295880.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/path.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"

/* The point after `point` in the direction dir (1 or -1). The path is a ring: after the last point comes the first. */
static inline s32 path_next(LevelPath *path, s32 point, s32 dir) {
    if (point == path->count - 1) {
        return dir > 0 ? 0 : path->count - 2;
    }
    if (point == 0) {
        return dir > 0 ? point + 1 : path->count - 1;
    }
    return point + dir;
}

/* Writes to `out` the place that is `dist` further along a path than the moby, which comes from `point` in the
   direction dir. Returns the point that it comes from then. It goes past one point at most.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/00294ae0.c, FUN_L09_00294ae0. */
s32 compute_advanced_moby_path_position(Moby *moby, LevelPath *path, Vec4 *out, s32 point, s32 dir, f32 dist) {
    Vec4 way;
    Vec4 from_point;
    s32 next;
    f32 length;
    f32 along;

    next = path_next(path, point, dir);
    FastVecSub(&way, &path->points[next], &path->points[point]);
    length = FastVecLength(&way);
    vec_scale_to_length(&way, &way, 1.0f);
    FastVecSub(&from_point, &moby->pos, &path->points[point]);
    along = FastVecDot(&from_point, &way) + dist;
    if (length < along) {
        point = next;
        next = path_next(path, point, dir);
        FastVecSub(&way, &path->points[next], &path->points[point]);
        along = along - length;
        vec_scale_to_length(&way, &way, 1.0f);
    }
    vec_scale_to_length(&way, &way, along);
    FastVecAdd(out, &way, &path->points[point]);
    return point;
}

LINKER_REMNANT("asm/overlays", func_L09_00295BF0);
