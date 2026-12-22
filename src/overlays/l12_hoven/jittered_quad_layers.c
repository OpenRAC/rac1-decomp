/* How an electric barrier of Hoven (level 12) is drawn: the callback of electric_barrier_update, which is in
   reservoir_turret_planetbuster.c. It has a file of its own because of a compiler flag: that file needs
   -fno-sched-interblock (config/file_cflags.txt), and this function only matches without it
   (docs/build/build-fidelity.md, rule 2).
   Starts at 0x00309730 (was vendor_00309730.c). */
#include "common.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "structs/gs_packet.h"
#include "structs/moby.h"
#include "structs/world_quad.h"

#define ARC_TEXTURE 14
#define BARRIER_LAYERS 5

extern long GetEffectTex_v(int) __asm__("func_001F4868");

extern float electric_barrier_base_uvs[][2];
extern QuadCorner electric_barrier_back_corners[];
extern QuadCorner electric_barrier_front_corners[];
extern int electric_barrier_color SDATA(electric_barrier_color);
extern int electric_barrier_back_color SDATA(electric_barrier_back_color);
/* The four numbers of GS_REG_ALPHA, for the front and the back */
extern int electric_barrier_blend_a SDATA(electric_barrier_blend_a);
extern int electric_barrier_blend_b SDATA(electric_barrier_blend_b);
extern int electric_barrier_blend_c SDATA(electric_barrier_blend_c);
extern int electric_barrier_blend_d SDATA(electric_barrier_blend_d);
extern int electric_barrier_back_blend_a SDATA(electric_barrier_back_blend_a);
extern int electric_barrier_back_blend_b SDATA(electric_barrier_back_blend_b);
extern int electric_barrier_back_blend_c SDATA(electric_barrier_back_blend_c);
extern int electric_barrier_back_blend_d SDATA(electric_barrier_back_blend_d);

#define ALPHA_SELECTORS(a, b, c, d) \
    ((long)(a) | ((long)(b) << 2) | ((long)(c) << 4) | ((long)(d) << 6) | (0x8000L << 24))

/* Draws a barrier: five layers, one metre above the other, each a zigzag of 6 pieces from side to side. The bends, up
   to
   0.2 metres, and the place in the texture are random in every frame, so it flickers.
   quad[1] is a second quad for the same pieces: it is prepared, but never drawn. */
void draw_electric_barrier(Moby *moby) {
    WorldQuad quad[2] __attribute__((aligned(16))); /* the front, the back */
    float matrix[16] __attribute__((aligned(16)));
    long texture;
    int front_color, back_color;
    int layer, piece, j, k;
    float bend;

    copy_matrix_rotation(matrix, &moby->rot_row0);
    qcopy(&matrix[12], &moby->pos);
    matrix[15] = 1.0f;
    texture = GetEffectTex_v(ARC_TEXTURE);
    quad[0].tex0 = quad[1].tex0 = texture;
    front_color = electric_barrier_color;
    back_color = electric_barrier_back_color;
    quad[0].tex1 = quad[1].tex1 = GS_TEX1_SMOOTH;
    quad[0].alpha = ALPHA_SELECTORS(electric_barrier_blend_a, electric_barrier_blend_b, electric_barrier_blend_c,
                                    electric_barrier_blend_d);
    quad[1].alpha = ALPHA_SELECTORS(electric_barrier_back_blend_a, electric_barrier_back_blend_b,
                                    electric_barrier_back_blend_c, electric_barrier_back_blend_d);
    quad[0].color[0] = quad[0].color[1] = quad[0].color[2] = quad[0].color[3] = front_color;
    quad[0].clamp = quad[1].clamp = GS_CLAMP_REPEAT;
    quad[1].color[0] = quad[1].color[1] = quad[1].color[2] = quad[1].color[3] = back_color;
    for (j = 0; j < 4; j++) {
        float u, v;
        qcopy(quad[1].corner[j], &electric_barrier_back_corners[j]);
        qcopy(quad[0].corner[j], &electric_barrier_front_corners[j]);
        u = electric_barrier_base_uvs[j][0];
        v = electric_barrier_base_uvs[j][1];
        quad[0].uv[j][0] = u;
        quad[0].uv[j][1] = v;
        quad[1].uv[j][0] = u;
        quad[1].uv[j][1] = v;
    }
    for (layer = 0; layer < BARRIER_LAYERS; layer++) {
        float shift = random_float_between(-0.5f, 0.5f);
        for (k = 0; k < 4; k++) {
            float (*front)[4] = quad[0].corner;
            float (*back)[4] = quad[1].corner;
            front[k][2] = front[k][2] + 1.0f;
            back[k][2] = back[k][2] + 1.0f;
            quad[0].uv[k][0] = electric_barrier_base_uvs[k][0] + shift;
            quad[0].uv[k][1] = electric_barrier_base_uvs[k][1];
        }
        bend = 0.0f;
        piece = -3;
        do {
            int next = piece + 1;
            int bends = piece < 4; /* always */
            float side = (float)piece + bend;
            bend = 0.0f;
            quad[0].corner[0][1] = side;
            quad[0].corner[1][1] = side;
            if (bends)
                bend = random_float_between(-0.2f, 0.2f);
            side = (float)next + bend;
            quad[0].corner[2][1] = side;
            quad[0].corner[3][1] = side;
            piece = next;
            draw_world_quad(&quad[0], matrix, 0);
        } while (piece < 3);
    }
}
