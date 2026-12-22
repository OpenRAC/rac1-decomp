/*
 * The drawing of the electric beam of Oltanis; the rest of it is in plasmabot.c. It has nothing to do with the vendor.
 *
 * It is a file of its own, built with -fno-sched-spec (config/file_cflags.txt): the functions before it do not build
 * with that (spawn_minebot_jet changes), so it was another object in retail (docs/build/build-fidelity.md,
 * rule 2).
 */
#include "common.h"
#include "structs/moby.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/world_quad.h"
#include "pvars/electric_beam.h"
#include "data/level_14.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/vendor_beam.h"

/* GetEffectTex. KEPT: by a second name, as its result has 64 bits here. */
u64 GetEffectTex_v(s32) __asm__("func_001F4868");

extern LevelCuboid *l14_cuboids MACRO_ADDR;
extern float electric_beam_base_uv[][2];
extern int electric_beam_effect_texture_index_gp SDATA(electric_beam_effect_texture_index_gp);
/* How it mixes with what is behind it: GS_REG_ALPHA is (A - B) * C + D. */
extern int electric_beam_blend_minuend_selector_gp SDATA(electric_beam_blend_minuend_selector_gp);
extern int electric_beam_blend_subtrahend_selector_gp SDATA(electric_beam_blend_subtrahend_selector_gp);
extern int electric_beam_blend_alpha_factor_selector_gp SDATA(electric_beam_blend_alpha_factor_selector_gp);
extern int electric_beam_blend_addend_selector_gp SDATA(electric_beam_blend_addend_selector_gp);

#define BEAM_HALF_WIDTH 0.1f
#define PIECES_PER_PICTURE 4 /* the picture goes over so many pieces of the beam, then it starts again */

/* Puts corner `corner` of the quad beside a point: the first two at one end of the piece, the others at the other
   end. */
#define SET_CORNER(place, side)                                                 \
    {                                                                           \
        qcopy(quads[0].corner[corner], place);                                  \
        if (corner & 1)                                                         \
            FastVecAdd(quads[0].corner[corner], quads[0].corner[corner], side); \
        else                                                                    \
            FastVecSub(quads[0].corner[corner], quads[0].corner[corner], side); \
    }

/* Draws the beam and its branches as flat pieces that are turned to the camera.
   KEPT: it fills in three quads but draws only the first. */
void draw_electric_beam(void *moby) {
    ElectricBeamVars *vars = (ElectricBeamVars *)((Moby *)moby)->pvars;
    WorldQuad quads[3];
    float matrix[4][4] __attribute__((aligned(16)));
    float to_beam[4][4] __attribute__((aligned(16)));
    float camera[4] __attribute__((aligned(16))); /* as the beam sees it */
    float start_side[4] __attribute__((aligned(16)));
    float end_side[4] __attribute__((aligned(16)));
    float to_point[4] __attribute__((aligned(16)));
    float along[4] __attribute__((aligned(16)));
    long tex0;
    long alpha;
    int branch, piece, corner;
    int branch_at;
    int i;

    /* The points of the beam are in the axes of its cuboid, so the camera has to be too. */
    euler_to_matrix(matrix, &l14_cuboids[vars->cuboid].rot);
    matrix_from_basis_rows(to_beam, matrix);
    qcopy_nc(matrix[3], &l14_cuboids[vars->cuboid].pos);
    FastVecSub(camera, oltanis_camera_pos, &l14_cuboids[vars->cuboid].pos);
    transform_vector_by_basis(camera, camera, to_beam);
    tex0 = GetEffectTex_v(electric_beam_effect_texture_index_gp);
    alpha = (long)electric_beam_blend_minuend_selector_gp | ((long)electric_beam_blend_subtrahend_selector_gp << 2) |
            ((long)electric_beam_blend_alpha_factor_selector_gp << 4) |
            ((long)electric_beam_blend_addend_selector_gp << 6) | GS_BLEND_FIXED(128);
    quads[2].tex1 = GS_TEX1_SMOOTH;
    quads[1].tex1 = GS_TEX1_SMOOTH;
    quads[0].tex1 = GS_TEX1_SMOOTH;
    quads[2].tex0 = tex0;
    quads[1].tex0 = tex0;
    quads[0].tex0 = tex0;
    quads[2].clamp = GS_CLAMP_REPEAT;
    quads[1].clamp = GS_CLAMP_REPEAT;
    quads[0].clamp = GS_CLAMP_REPEAT;
    quads[2].alpha = alpha;
    quads[1].alpha = alpha;
    quads[0].alpha = alpha;
    for (i = 0; i < 4; i++) {
        float v = electric_beam_base_uv[i][1];
        int color;
        quads[2].uv[i][1] = v;
        quads[1].uv[i][1] = v;
        quads[0].uv[i][1] = v;
        color = vars->color;
        quads[2].color[i] = color;
        quads[1].color[i] = color;
        quads[0].color[i] = color;
    }
    /* The beam. Each piece is a flat picture between two points; its sides are at right angles to the beam and to the
       way to the camera. Both ends of the beam come to a point. */
    clear_u64_value(end_side);
    {
        int piece;
        for (piece = 0; piece < BEAM_POINTS - 1; piece++) {
            qcopy(start_side, end_side);
            if (piece < BEAM_POINTS - 2) {
                FastVecSub(along, &vars->point[piece], &vars->point[piece + 2]);
                FastVecSub(to_point, &vars->point[piece + 1], camera);
                FastVecCross(end_side, to_point, along);
                vec_scale_to_length(end_side, end_side, BEAM_HALF_WIDTH);
            } else {
                clear_u64_value(end_side);
            }
            for (corner = 0; corner < 4; corner++) {
                if (corner < 2)
                    SET_CORNER(&vars->point[piece], start_side)
                else
                    SET_CORNER(&vars->point[piece + 1], end_side)
                quads[0].uv[corner][0] = electric_beam_base_uv[corner][0] +
                                         IntToFloat(piece - piece / PIECES_PER_PICTURE * PIECES_PER_PICTURE) * 0.25f;
            }
            draw_world_quad(&quads[0], matrix, 0);
        }
    }
    /* The branches, in the same way; but they start at their full width. */
    for (branch = 0; branch < BEAM_BRANCHES; branch++) {
        clear_u64_value(end_side);
        branch_at = vars->branch_at[branch];
        if (branch_at >= BEAM_POINTS - 1)
            continue;
        if (branch_at <= -1)
            continue;
        for (piece = 0; piece < BEAM_BRANCH_POINTS - 1; piece++) {
            qcopy(start_side, end_side);
            if (piece < BEAM_BRANCH_POINTS - 2) {
                FastVecSub(along, &vars->branch[piece][branch], &vars->branch[piece + 2][branch]);
                FastVecSub(to_point, &vars->branch[piece + 1][branch], camera);
                FastVecCross(end_side, to_point, along);
                vec_scale_to_length(end_side, end_side, BEAM_HALF_WIDTH);
            } else {
                clear_u64_value(end_side);
            }
            if (piece == 0)
                qcopy(start_side, end_side);
            for (corner = 0; corner < 4; corner++) {
                if (corner < 2)
                    SET_CORNER(&vars->branch[piece][branch], start_side)
                else
                    SET_CORNER(&vars->branch[piece + 1][branch], end_side)
                quads[0].uv[corner][0] = electric_beam_base_uv[corner][0] +
                                         IntToFloat(piece - piece / PIECES_PER_PICTURE * PIECES_PER_PICTURE) * 0.25f;
            }
            draw_world_quad(&quads[0], matrix, 0);
        }
    }
}
