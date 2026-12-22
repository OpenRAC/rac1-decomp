/* The queue of the pictures that go in front of everything, like the sights of weapons; the volumes that the camera
   treats in another way; and the collision itself, in assembly: what a line, a ball or an upright capsule hits first
   (docs/game/mobys.md). The queue is as in src/game/render/effects.c, the assembly as in cmecpu.c and collproc.c
   there.
   Starts at 0x001EE2E0 (was effects_001EE2E0.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/cuboid.h"
#include "structs/queued_sprite.h"
#include "structs/camera.h"
#include "enums/game_mode.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"

extern int level_game_mode MACRO_ADDR;
#define SPRITES_A_FRAME 3 /* the queue has room for four */

extern int l00_reticle_submission_queue[]; /* four QueuedSprites, and then their count */
#define SPRITE_WORDS 12 /* size of a QueuedSprite */
#define SPRITE_COUNT l00_reticle_submission_queue[4 * SPRITE_WORDS]

/* Queues a picture for this frame, such as the sight of a weapon on its target: at `pos`, or in the middle of the
   screen when that is 0. Not while a scene plays. With shape -1 the shape goes with the texture, and angle_step is not
   used; all callers do that. */
void queue_sprite(int moby, int color, float size, float angle, int *pos, int texture, int shape, float angle_step) {
    QueuedSprite *sprite;
    int n;
    if (level_game_mode == GAME_MODE_CUTSCENE)
        return;
    n = SPRITE_COUNT;
    if (n >= SPRITES_A_FRAME)
        return;
    sprite = (QueuedSprite *)(l00_reticle_submission_queue + n * SPRITE_WORDS);
    sprite->moby = (struct Moby *)moby;
    sprite->color = color;
    sprite->size = size;
    sprite->angle = angle;
    sprite->texture = texture;
    if (pos) {
        qcopy(sprite, pos);
        sprite->is_at_pos = 1;
    } else {
        sprite->is_at_pos = 0;
    }
    if (shape == -1) {
        switch (texture) {
            case 13:
            case 31 ... 39: /* the sights */
                sprite->shape = SPRITE_ONE;
                sprite->angle_step = DEG(90);
                sprite->count = 0;
                break;
        }
    } else {
        sprite->count = 4;
        sprite->angle_step = angle_step;
        sprite->shape = shape;
    }
    SPRITE_COUNT++;
}
typedef int q128 __attribute__((mode(TI)));

extern s32 truncate_float_to_s32(f32);
extern s32 *camera_collision_grid MACRO_ADDR; /* for each cell where its list starts, in bytes from here; 0: none */

extern char camera_collision_grid_out_of_bounds_warning[];
extern s32 test_point_in_camera_collision_volume_r(Vec4 *, struct CameraVolume *, f32) __asm__("func_L00_001EE698");

#define GRID_CELLS 64 /* in x and in y; a cell is 16 units wide */

/* The first volume in the grid that a point is in, or 0. `margin` makes spheres larger; for the others it
   only counts in the first rough test. The volumes come with the
   level; what they do depends on the caller.
   BUG: a place at 1024 units passes the test for the edge of the grid.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_001ee1b0.c, FUN_L00_001ee1b0. */
s32 *find_camera_collision_volume_for_point(q128 *point, f32 margin) {
    Vec4 place;
    Vec4 way;
    Vec4 *place_ptr;
    s32 x, y, k;
    char *list;
    CameraVolume *volume;
    f32 radius;

    place_ptr = &place;
    place.q = *point;
    x = truncate_float_to_s32(place.f[0] * (1.0f / 16.0f));
    y = truncate_float_to_s32(place.f[1] * (1.0f / 16.0f));
    if (x < 0 || y < 0 || x > GRID_CELLS || y > GRID_CELLS) {
        STUB_printf(camera_collision_grid_out_of_bounds_warning);
        return 0;
    }
    list = (char *)camera_collision_grid[y * GRID_CELLS + x];
    if (list == 0) {
        return 0;
    }
    list += (s32)camera_collision_grid;
    for (k = 0; k < *(s32 *)list; k++) {
        volume = (CameraVolume *)(list + 16) + k;
        FastVecSub(&way, volume, place_ptr);
        radius = volume->radius;
        way.f[3] = 1.0f;
        if (vector_length_xy(&way) < radius + margin) {
            if (test_point_in_camera_collision_volume_r(place_ptr, volume, margin) != 0) {
                return (s32 *)volume;
            }
        }
    }
    return 0;
}

/* The shapes of the level. All are a LevelCuboid: a unit cube, ball or cylinder, stretched and turned. */
extern LevelCuboid *level_cuboids MACRO_ADDR;
extern LevelCuboid *level_cylinders MACRO_ADDR;
extern LevelCuboid *level_spheres MACRO_ADDR;
extern struct CapsuleShape *level_clip_volumes MACRO_ADDR;

/* A cylinder with a ball at each end. */
typedef struct CapsuleShape {
    LevelCuboid cylinder; /* 0x00 */
    f32 radius; /* 0x80 of the balls */
    s32 pad84[3];
} CapsuleShape;

/* If a point is in a volume. Only for a sphere does `margin` count.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_001ee1b0.c, FUN_L00_001ee318. */
int test_point_in_camera_collision_volume(Vec4 *point, CameraVolume *volume, float margin) {
    Vec4 place;
    Vec4 end;
    Vec4 way;
    Vec4 local;
    int inside;

    place.q = point->q;
    point = &place;
    switch (volume->shape) {
        case CAMERA_VOLUME_CUBOID: {
            LevelCuboid *shape;
            shape = level_cuboids;
            shape += volume->number;
            FastVecSub(&way, point, &shape->pos);
            way.i[3] = 0;
            transform_vector_by_basis(&local, &way, shape->inverse);
            return -1.0f <= local.f[0] && local.f[0] <= 1.0f && -1.0f <= local.f[1] && local.f[1] <= 1.0f &&
                   -1.0f <= local.f[2] && local.f[2] <= 1.0f;
        }
        case CAMERA_VOLUME_CYLINDER: {
            LevelCuboid *shape;
            shape = level_cylinders;
            shape += volume->number;
            inside = 0;
            FastVecSub(&way, point, &shape->pos);
            way.i[3] = 0;
            transform_vector_by_basis(&local, &way, shape->inverse);
            if (vector_length_xy(&local) < 1.0f && -1.0f <= local.f[2] && local.f[2] <= 1.0f) {
                inside = 1;
            }
            return inside;
        }
        case CAMERA_VOLUME_SPHERE: {
            LevelCuboid *shape;
            shape = level_spheres;
            shape += volume->number;
            {
                float radius = FastVecLength(shape) + margin;
                return fast_vec_dist(point, &shape->pos) < radius;
            }
        }
        case CAMERA_VOLUME_CLIP: {
            CapsuleShape *shape;
            shape = level_clip_volumes + volume->number;
            FastVecSub(&way, point, &shape->cylinder.pos);
            way.i[3] = 0;
            transform_vector_by_basis(&local, &way, shape->cylinder.inverse);
            if (vector_length_xy(&local) < 1.0f && -1.0f <= local.f[2] && local.f[2] <= 1.0f) {
                return 1;
            }
            /* The ball at the top, then the one at the bottom. */
            end.i[0] = 0;
            end.i[1] = 0;
            end.f[2] = 1.0f;
            end.f[3] = 1.0f;
            transform_vector_by_basis(&local, &end, shape);
            FastVecAdd(&local, &local, &shape->cylinder.pos);
            FastVecSub(&end, point, &local);
            if (FastVecLength(&end) < shape->radius) {
                return 1;
            }
            end.f[3] = 1.0f;
            end.f[2] = -1.0f;
            end.i[0] = 0;
            end.i[1] = 0;
            transform_vector_by_basis(&local, &end, shape);
            FastVecAdd(&local, &local, &shape->cylinder.pos);
            FastVecSub(&end, point, &local);
            if (FastVecLength(&end) < shape->radius) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

/* The level's own copy of cmecpu_process (src/game/render/cmecpu.c), which turns the points of a moby's model with its
   skeleton and works out the light on them. The level's copy of MobyAnimProc calls it. */
ASM_FUNC("asm/overlays", func_L00_001EEBD8);
/* The code above goes on here where it has to wait. */
ASM_FUNC("asm/overlays", func_L00_001EF944);

/* CollCellLookup: the list of what is in a cell of the collision of the level. Only for the functions below, as it
   takes and gives registers of its own: x, y and z of the cell in $1 to $3 (a cell is 4 units wide), the mesh in $24.
   $1 is then where the list starts in the mesh << 8, and its size in 16 bytes; 0 when the cell is empty. */
ASM_FUNC("asm/overlays", func_L00_001EFF50);
/* Where it goes for 0. */
INCLUDE_ASM("asm/overlays", func_L00_001EFFE8);

/* The five functions that ask the collision. Each but coll_sphere_mobys returns 1 for a hit and 0 for none, and writes
   the nearest one to coll_hit_result (structs/collision.h). Without a hit the one from before stays there. `flags` says
   what does not count (COLL_*, enums/ground_type.h); `except` is a moby that does not count, mostly the one that asks.
   What is asked must be inside of the level, 0 to 1024 on each axis, all of it; if not, there is no hit.

   coll_line(from, to, flags, except, hit): a line; the nearest hit is the one nearest to `from`. It does not write
   `pushed`. With `hit` (a HitInfo) the moby that is hit gets it, when it takes hits: a HitMessage goes into moby_hits,
   but not when a hit with more damage already waits there for it. */
ASM_FUNC("asm/overlays", func_L00_001EFFF0);
/* These three are parts of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_001F07A8);
INCLUDE_ASM("asm/overlays", func_L00_001F07AC);
ASM_FUNC("asm/overlays", func_L00_001F080C);
INCLUDE_ASM("asm/overlays", func_L00_001F10B0);

/* coll_sphere(radius, place, flags, except): a ball. The nearest hit is the one nearest to its middle, and `pushed` is
   where the middle must go so that the ball only just touches it. A triangle counts only from its front, unless
   COLL_BOTH_SIDES. COLL_ONLY_HIT_TAKERS does nothing here. */
ASM_FUNC("asm/overlays", func_L00_001F10E0);
/* rig_probe(radius, height, place, flags, except): an upright capsule, as the one around the hero. `place` is the
   middle of its lower ball, and `height` is from there up to the middle of the upper one; both numbers must be above 0.
   `pushed` is the new `place`. */
ASM_FUNC("asm/overlays", func_L00_001F1D20);
/* coll_sphere_mobys(radius, place, flags, except, hit): a ball, against mobys only. Returns how many it touches, and
   lists them in coll_sphere_moby_hits, 0 after the last. The result has the first of them as its moby, or 0, and no
   place. Each that takes hits gets `hit`, as in coll_line. COLL_NO_SHAPES, COLL_NO_LEVEL and COLL_ONLY_HIT_TAKERS do
   nothing here. With a radius of 0 or a ball that is not all inside of the level, the list stays as it was. */
ASM_FUNC("asm/overlays", func_L00_001F2BE8);
/* The end of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_001F34B0);
/* coll_sphere_hero_groups(radius, place): a ball, against the walls that only stop the hero, from their front. The
   level has them apart from its collision, in groups with a sphere around each. Writes the same as coll_sphere. */
ASM_FUNC("asm/overlays", func_L00_001F34F0);

/* CollType: what sort of ground the last hit was on (GROUND_*, enums/ground_type.h), or -1. */
ASM_FUNC("asm/overlays", func_L00_001F3958);
/* coll_return_minus_one: where CollType goes for -1. */
ASM_FUNC("asm/overlays", func_L00_001F3980);
/* coll_sound_class: which of three sorts of sound a step on it makes, 0 to 2. */
ASM_FUNC("asm/overlays", func_L00_001F3988);
/* Where that one, create_part2 and clamp_vec_length_xy go for 0. */
INCLUDE_ASM("asm/overlays", func_L00_001F39B0);
