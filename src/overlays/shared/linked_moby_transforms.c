/*
 * Mobys that go along with another one as if they were fixed to it. Starts at 0x0027C260. The Planet Buster of Hoven
 * and the last fight on Veldin (level 18) use it. First the one call notes how each part stands to the main moby, then
 * the other puts the parts back in the same way after each move.
 */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/moby_link.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"

extern Moby *hoven_mobys MACRO_ADDR;

/* Notes place and turn of `count` parts, as seen from the moby. */
void capture_linked_moby_relative_transforms(Moby *moby, MobyLink *links, int count) {
    float basis[12];
    float to_moby[16];
    float matrix[16];
    int i;
    euler_rotation_basis(basis, &moby->rot);
    matrix_from_basis_rows(to_moby, basis);
    for (i = 0; i < count; i++) {
        MobyLink *link = &links[i];
        int number = link->moby;
        if (number != -1) {
            Moby *part = &hoven_mobys[number];
            FastVecSub(&link->offset, &part->pos, &moby->pos);
            transform_vector(&link->offset, &link->offset, to_moby);
            euler_to_matrix(matrix, &part->rot);
            multiply_matrix(matrix, to_moby, matrix);
            matrix_to_euler(matrix, &link->turn);
        }
    }
}

/* Puts the parts where they belong, now that the moby has moved or turned. */
void apply_linked_moby_relative_transforms(Moby *moby, MobyLink *links, int count) {
    float from_moby[16];
    float matrix[16];
    float offset[4];
    Moby *part;
    int i;
    euler_to_matrix(from_moby, &moby->rot);
    for (i = 0; i < count; i++) {
        int number = links[i].moby;
        if (number != -1) {
            part = &hoven_mobys[number];
            euler_to_matrix(matrix, &links[i].turn);
            multiply_matrix(matrix, from_moby, matrix);
            matrix_to_euler(matrix, &part->rot);
            transform_vector(offset, &links[i].offset, from_moby);
            FastVecAdd(&part->pos, &moby->pos, offset);
            moby_build_matrix(part);
        }
    }
}
