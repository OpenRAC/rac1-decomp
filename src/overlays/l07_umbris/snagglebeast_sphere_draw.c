/* Level 07 (Umbris): the shield of the Snagglebeast. draw_snagglebeast_sphere_effect in snagglebeast.c calls it.
   See docs/game/umbris_snagglebeast.md.
   A file of its own, built with -mno-split-addresses (config/file_cflags.txt). The functions of snagglebeast.c do not
   build with that, so it was another object in the game (docs/build/build-fidelity.md, rule 2).
   Starts at 0x00313D28 (was effect_00313D28.c). */
#include "common.h"
#include "callees.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/world_quad.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "structs/gs_packet.h"
#include "pvars/snagglebeast.h"

extern int truncate_float_to_s32(float);

extern s32 depth_buffer_address;
extern s32 umbris_frame_count;

#define SHIELD_TEXTURE 60
#define SHIELD_JOINT 9 /* its middle */
#define SHIELD_SIDES 16 /* strips from the bottom up; each has as many pieces */
#define SHIELD_SIDE_ANGLE DEG(22.5)
/* What is behind it 1.25 times as bright, and the shield added to that: colour 1 x (160 / 128) + colour 0 */
#define BLEND_BRIGHTEN 0xA000000029L

/* Returns the colour with at least 64 in blue, green and red. */
static inline int at_least_dim(int color) {
    int bright = color | 0x404040;
    return bright;
}

/* Draws the shield of the Snagglebeast: a sphere of `radius` round its joint 9, from its lowest point up to `opening`
   (an angle; 180 degrees is all of it), a little taller than wide. Its texture runs over it, and it turns. After a hit
   the vars make it brighter. frame_offset and `spin_speed` change when and how fast it turns.
   KEPT: start_alpha and end_alpha do nothing: an alpha between them is worked out from the bottom to the top, but 0 is
   multiplied by it. The blending does not use the alpha of the picture anyway. */
void draw_snagglebeast_shield(Moby *moby, int frame_offset, float spin_speed, float radius, float opening,
                              float start_alpha, float end_alpha) {
    SnagglebeastVars *vars = (SnagglebeastVars *)moby->pvars;
    int brightness = vars->shield_brightness;
    int grey = (brightness << 24) | (brightness << 16) | (brightness << 8) | brightness;
    u64 tex1 = GS_TEX1_SMOOTH;
    u64 blend = BLEND_BRIGHTEN;
    WorldQuad quad __attribute__((aligned(16)));
    float center[4] __attribute__((aligned(16)));
    float bottom[4] __attribute__((aligned(16)));
    float whole;
    u64 texture;
    int color;
    float side_angle, alpha, spin, alpha_step, ring_step, side, next_side, turned, ring, alpha_part;

    VU1_addGSregister(GS_REG_ZBUF, (u64)(depth_buffer_address >> 13) | GS_DEPTH_24_BITS | GS_DEPTH_NOT_WRITTEN);
    texture = GetEffectTex(SHIELD_TEXTURE);
    alpha_part = start_alpha;
    color = truncate_float_to_s32(IntToFloat(0) * alpha_part) << 24;
    color |= at_least_dim(grey);
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    quad.tex0 = texture;
    quad.tex1 = tex1;
    quad.alpha = blend;
    quad.clamp = GS_CLAMP_REPEAT;
    spin = IntToFloat(umbris_frame_count + frame_offset) * spin_speed;
    moby_point_position(moby, SHIELD_JOINT, center);
    qcopy(bottom, center);
    /* KEPT: 0.8 above the lowest point of the sphere, though the rings start from 0.375 below theirs */
    bottom[2] = bottom[2] - (radius - 0.8f);
    quad.uv[0][0] = split_float_fraction(&whole, spin * -0.01f);
    quad.uv[2][0] = quad.uv[0][0];
    quad.uv[1][0] = quad.uv[0][0] + 1.0f;
    quad.uv[3][0] = quad.uv[1][0];
    quad.uv[0][1] = split_float_fraction(&whole, spin * -0.02f);
    quad.uv[1][1] = quad.uv[0][1];
    quad.uv[2][1] = quad.uv[0][1] + 1.0f;
    quad.uv[3][1] = quad.uv[2][1];
    alpha_step = (end_alpha - alpha_part) * (1.0f / SHIELD_SIDES);
    ring_step = opening * (1.0f / SHIELD_SIDES);
    side_angle = SHIELD_SIDE_ANGLE;
    /* From -157.5 degrees that would be 15 strips; the sum of the steps stays just below 180, so there is a 16th. */
    for (side = -2.7488937f /* -157.5 degrees */; side < DEG(180); side = next_side) {
        /* corners 2 and 3 are the upper ones; they are the lower ones of the next piece */
        qcopy(&quad.corner[2], bottom);
        qcopy(&quad.corner[3], bottom);
        next_side = side + side_angle;
        alpha = IntToFloat(0);
        alpha_part = start_alpha;
        color = truncate_float_to_s32(alpha * alpha_part) << 24;
        color |= at_least_dim(grey);
        quad.color[3] = color;
        quad.color[2] = color;
        for (ring = ring_step + -DEG(90); ring <= opening - DEG(90); ring += ring_step) {
            qcopy(&quad.corner[0], &quad.corner[2]);
            qcopy(&quad.corner[1], &quad.corner[3]);
            alpha_part += alpha_step;
            quad.color[0] = quad.color[2];
            quad.color[1] = quad.color[3];
            color = truncate_float_to_s32(IntToFloat(0) * alpha_part) << 24;
            color |= at_least_dim(grey);
            quad.color[3] = color;
            quad.color[2] = color;
            turned = normalize_angle(side + spin * 0.02f);
            BuildSphericalOffset(&quad.corner[2], radius, turned, ring);
            BuildSphericalOffset(&quad.corner[3], radius, FastAddRots(turned, side_angle), ring);
            /* the upper half 0.6 higher, the lower half 0.375 lower: that makes it taller */
            if (0.0f < ring) {
                quad.corner[2][2] = quad.corner[2][2] + 0.6f;
                quad.corner[3][2] = quad.corner[3][2] + 0.6f;
            } else {
                quad.corner[2][2] = quad.corner[2][2] - 0.375f;
                quad.corner[3][2] = quad.corner[3][2] - 0.375f;
            }
            FastVecAdd(&quad.corner[2], &quad.corner[2], center);
            FastVecAdd(&quad.corner[3], &quad.corner[3], center);
            draw_world_quad(&quad, 0, 1);
        }
    }
    VU1_addGSregister(GS_REG_ZBUF, (u64)(depth_buffer_address >> 13) | GS_DEPTH_24_BITS);
}
