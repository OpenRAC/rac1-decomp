/* One function: where a collision shape of a moby is in the world, with its pose. The walkers of Eudora
   (walker_rig_gait.c) use it to keep their body out of walls, the sand mouse to find out how thick it is. Starts at
   0x002649C8. */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "structs/collision_shape.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"

LINKER_REMNANT("asm/overlays", func_L01_002649C8);
typedef u32 u128 __attribute__((mode(TI), aligned(16)));
typedef f32 sceVu0FVECTOR[4] __attribute__((aligned(16)));

extern void scale_vector_v(float scale, void *out, void *joint) __asm__("func_001F9C48");

#define SHAPE_UNIT 0.0009765625f /* 1 / 1024 */

/* The place of a joint of the moby, 16 bytes each, after moby_joints_to_scratchpad. */
#define JOINT_PLACE(joint) ((void *)(SCRATCHPAD + (joint) * 16))

/* Gives a collision shape of a moby: its type, its place in the world, its radius and its length. Between two joints
   the place is the lower one. Returns 0 when the moby has no collision or the type is not known.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/state/00263a28.c, FUN_L01_00263a28. */
int get_collision_shape_in_world(Moby *moby, int index, unsigned int *type, float *place, float *radius,
                                 float *length) {
    CollisionShape *shape;
    float scale;
    u128 matrix[4];
    sceVu0FVECTOR first;
    sceVu0FVECTOR second;
    short *joints;

    shape = (CollisionShape *)moby->collision;
    if (shape == 0) {
        return 0;
    }
    shape = (CollisionShape *)((char *)shape + (index * sizeof(CollisionShape) + 16)); /* MobyCollision.shapes */
    *type = shape->is.type;
    scale = moby->scale * SHAPE_UNIT;
    euler_to_matrix(matrix, &moby->rot);

    if (*type < SHAPE_BALL_AT_JOINT || *type == SHAPE_COLUMN) {
        qcopy(place, &shape->place);
        FastVecScale(place, place, scale);
        transform_vector(place, place, matrix);
        FastVecAdd(place, place, &moby->pos);
        *radius = place[3] * scale;
        if (*type < SHAPE_BALL_AT_JOINT) {
            *length = 0.0f;
        } else {
            *length = shape->at.length * scale;
        }
        return 1;
    } else if (*type == SHAPE_BALL_AT_JOINT) {
        short joint_count = ((MobyCollision *)moby->collision)->joint_count;
        if (joint_count != 0) {
            moby_joints_to_scratchpad(moby, joint_count, 0);
        }
        qcopy(place, JOINT_PLACE(shape->at.joint));
        FastVecScale(place, place, scale);
        transform_vector(place, place, matrix);
        FastVecAdd(place, place, &moby->pos);
        *radius = shape->radius * scale;
        *length = 0.0f;
        return 1;
    } else if (*type == SHAPE_BETWEEN_JOINTS) {
        short joint_count = ((MobyCollision *)moby->collision)->joint_count;
        if (joint_count != 0) {
            moby_joints_to_scratchpad(moby, joint_count, 0);
        }
        joints = shape->at.joints;
        scale_vector_v(scale, first, JOINT_PLACE(joints[0]));
        scale_vector_v(scale, second, JOINT_PLACE(joints[1]));
        if (first[2] < second[2]) {
            qcopy(place, first);
        } else {
            qcopy(place, second);
        }
        transform_vector(place, place, matrix);
        FastVecAdd(place, place, &moby->pos);
        *radius = shape->radius * scale;
        FastVecSub(second, second, first);
        *length = FastVecLength(second);
        return 1;
    } else {
        return 0;
    }
}
