/* Batalia (level 8): one function for a matrix, which the old bolts use (cannon_gunship_bolt_thief.c). */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "asm_functions/shared_levels.h"
#include "asm_functions/executable.h"

/* Makes the matrix that turns something by `roll` (radians) round the direction `dir`: it turns `dir` onto the z axis,
   rolls round that, and turns back. */
void build_axis_roll_matrix(void *out, void *dir, float roll) {
    float result[4][4];
    float turn_z[4][4];
    float turn_y[4][4];
    float turn_roll[4][4];
    float rot[4];
    float axis[4];
    float angle;
    qcopy(axis, dir);
    set_identity_matrix(result);
    angle = -fast_atan2(axis[0], axis[1]);
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = angle;
    euler_to_matrix(turn_z, rot);
    transform_vector(axis, axis, turn_z);
    angle = -fast_atan2(axis[2], axis[0]);
    rot[0] = 0.0f;
    rot[2] = 0.0f;
    rot[1] = angle;
    fast_euler_to_matrix(turn_y, rot);
    transform_vector(axis, axis, turn_y);
    rot[2] = roll;
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    fast_euler_to_matrix(turn_roll, rot);
    multiply_matrix(result, turn_z, result);
    multiply_matrix(result, turn_y, result);
    multiply_matrix(result, turn_roll, result);
    /* The other way round of a turn is its matrix with rows and columns swapped. */
    matrix_from_basis_rows(turn_y, turn_y);
    multiply_matrix(result, turn_y, result);
    matrix_from_basis_rows(turn_z, turn_z);
    multiply_matrix(result, turn_z, result);
    /* KEPT: a turn of the direction that is not used. */
    qcopy(axis, dir);
    transform_vector(axis, axis, result);
    copy_matrix3x4(out, result);
}
