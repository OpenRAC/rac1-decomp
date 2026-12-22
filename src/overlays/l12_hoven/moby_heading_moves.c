/* Helpers of the mobys of Hoven: walk on, the sight of an enemy, what a moby holds in its hand, and the lengths of the
   pieces of a path. Starts at 0x00272D90 (was mobyutil_00272D90.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/shared_levels.h"
#include "data/level_12.h"
#include "game/math/fastfunc.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/path.h"

/* Lets a moby walk on in the direction it looks in: to a point 100 metres ahead, with the speed of `walk` (a
   MobyWalk). Returns WALK_*.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/math/interpolation/00271dd8.c, FUN_L12_00271dd8. */
s32 move_moby_along_heading(struct Moby *moby, void *walk) {
    Vec4 ahead;
    Vec4 step;

    qcopy(&ahead, &moby->pos);
    ahead.f[0] += FastCos(moby->rot.z) * 100.0f;
    ahead.f[1] += FastSin(moby->rot.z) * 100.0f;
    return MobySteerToward(moby, walk, &ahead, &step, 1.0f);
}

/* 1 when `pos` is near enough to a moby: at most `max_height` above or below it, `range` away, and `max_yaw` to the
   side of where it looks (0: in all directions). */
int test_point_within_moby_limits(char *m, float *pos, float range, float max_height, float max_yaw) {
    Moby *moby = (Moby *)m;
    float height = absolute_float(pos[2] - moby->pos.z);
    if (height > max_height)
        return 0;
    if (fast_vec_dist(pos, &moby->pos) > range)
        return 0;
    if (!(0.0f < max_yaw))
        return 1;
    {
        float yaw = fast_atan2(pos[0] - moby->pos.x, pos[1] - moby->pos.y);
        yaw = FastDiffRots(moby->rot.z, yaw);
        if (yaw > max_yaw)
            return 0;
    }
    return 1;
}

/* Puts `held` on a joint of `holder`, turned like the joint, and hides it when the holder is hidden. Used for the gun
   of a Blarg trooper and the drill of the miner. */
void update_moby_bone_attachment(unsigned char *holder, unsigned char *held, int joint) {
    Moby *holder_moby = (Moby *)holder;
    Moby *held_moby = (Moby *)held;
    float matrix[4][4];
    get_moby_joint_matrix_in_level(holder, joint, matrix);
    qcopy(&held_moby->pos, matrix[3]);
    MobyAnimAdvance(held);
    moby_build_matrix(held);
    copy_matrix3x4(&held_moby->rot_row0, matrix);
    normalize_vector_triplet(&held_moby->rot_row0);
    refresh_moby_spatial_bounds_from_basis(held);
    if (holder_moby->flags & MOBY_HIDDEN)
        held_moby->flags |= (MOBY_HIDDEN | MOBY_NO_ANIM);
    else
        held_moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    held_moby->flags |= (MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
}

/* Writes into each point of a path how long the piece is that starts there. number: of hoven_paths, -1 none. */
void cache_consecutive_point_distances(int number) {
    LevelPath *path;
    int i;
    if (number == -1)
        return;
    path = hoven_paths[number];
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
    }
}
