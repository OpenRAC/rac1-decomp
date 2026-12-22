/* Carries a place along when something turns. Starts at 0x00289960 (was mobyutil_00289960.c). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/executable.h"

/* Where POS goes when the thing at PIVOT turns from the angles OLD_ROT to NEW_ROT: OUT. So the hero stays at the same
   spot of a platform that tilts. */
void reorient_position_about_pivot(void *pos, void *out, void *pivot, void *old_rot, void *new_rot) {
    float back[16];
    float turn[16];
    float offset[4];
    euler_to_matrix(back, old_rot);
    matrix_from_basis_rows(back, back); /* the transpose: takes the old turn off */
    euler_to_matrix(turn, new_rot);
    FastVecSub(offset, pos, pivot);
    transform_vector(offset, offset, back);
    transform_vector(offset, offset, turn);
    FastVecAdd(out, offset, pivot);
}
