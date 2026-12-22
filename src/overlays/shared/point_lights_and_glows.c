/* Lights at places in the level: the level can have eight at once (src/game/render/lights.c). And the flame and the
   sparks of the scene on Oltanis. Starts at 0x0023E4C8 (was initonce_0023E4C8.c). */
#include "common.h"
#include "structs/vector.h"
#include "structs/gs_packet.h"
#include "structs/moby.h"
#include "structs/point_light.h"
#include "structs/world_quad.h"
#include "callees.h"
#include "include_asm.h"
#include "game/render/lights.h"
#include "data/shared_levels.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"

extern float glow_quad_z_offset; /* -0 */
/* Draws a blue flame 3 units long and half a unit wide that comes out of a moby, 20 degrees off the x axis of its
   joint 0: a part that gets wider, one that stays as wide, and one that ends in a point. Each part is two quads that
   cross.
   BUG: the corners are places in the axes of the joint, but those in the middle start with y and z of matrix[0], a
   direction in the level. So the flame bends, each time in another way. */
void glow_quads_draw(char *moby) {
    WorldQuad quad __attribute__((aligned(16)));
    float matrix[4][4] __attribute__((aligned(16)));
    float unused_way[4] __attribute__((aligned(16)));
    float unused_place[4] __attribute__((aligned(16)));
    float near_end[4] __attribute__((aligned(16)));
    float far_end[4] __attribute__((aligned(16)));
    int i;
    float *corner;
    float near_x, far_x;
    float length;
    long tex;

    tex = GetEffectTex(14);
    quad.color[0] = 0x3FF08080;
    quad.color[1] = 0x3FF08080;
    quad.color[2] = 0x3FF08030;
    quad.color[3] = 0x3FF08030;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 1.0f;
    quad.uv[1][1] = 0.0f;
    quad.uv[2][0] = 0.0f;
    quad.uv[2][1] = 1.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    quad.tex0 = tex;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    get_moby_joint_matrix_in_level(moby, 0, (char *)matrix);
    length = 4.0f;
    rotate_vector_around_axis(matrix[0], matrix[0], matrix[1], -DEG(20));
    FastVecCross(matrix[1], matrix[0], matrix[2]);
    vec_scale_to_length(matrix[1], matrix[1], 1.0f);
    FastVecCross(matrix[2], matrix[1], matrix[0]);
    matrix[3][3] = 1.0f;
    FastVecScale(unused_way, matrix[0], length);
    unused_way[3] = 1.0f;
    FastVecAdd(unused_place, unused_way, matrix[3]);
    qcopy(near_end, matrix[0]);
    FastVecAdd(far_end, near_end, matrix[0]);
    near_end[3] = 0.25f; /* w: how far along `length` */
    far_end[3] = 0.5f;

    /* The part that gets wider. */
    clear_u64_value(quad.corner[0]);
    quad.corner[0][2] = 0.0f;
    quad.corner[0][3] = 1.0f;
    qcopy(quad.corner[1], near_end);
    quad.corner[1][2] = quad.corner[1][2] + -0.25f;
    quad.corner[1][3] = 1.0f;
    quad.corner[1][0] = near_end[3] * length;
    clear_u64_value(quad.corner[2]);
    quad.corner[2][2] = 0.0f;
    quad.corner[2][3] = 1.0f;
    qcopy(quad.corner[3], near_end);
    quad.corner[3][2] = quad.corner[3][2] + 0.25f;
    quad.corner[3][3] = 1.0f;
    quad.corner[3][0] = near_end[3] * length;
    draw_world_quad(&quad, matrix, 1);
    for (i = 1; i < 4; i += 2) {
        corner = quad.corner[i];
        if (i < 2) {
            corner[1] = corner[1] + -0.25f;
            corner[2] = corner[2] + 0.25f;
        } else {
            corner[1] = corner[1] + 0.25f;
            corner[2] = corner[2] + -0.25f;
        }
    }
    draw_world_quad(&quad, matrix, 1);

    /* The middle. */
    qcopy(quad.corner[0], near_end);
    near_x = length * near_end[3];
    quad.corner[0][2] = quad.corner[0][2] + -0.25f;
    quad.corner[0][3] = 1.0f;
    quad.corner[0][0] = near_x;
    qcopy(quad.corner[1], far_end);
    far_x = length * far_end[3];
    quad.corner[1][2] = quad.corner[1][2] + -0.25f;
    quad.corner[1][3] = 1.0f;
    quad.corner[1][0] = far_x;
    qcopy(quad.corner[2], near_end);
    quad.corner[2][0] = near_x;
    quad.corner[2][2] = quad.corner[2][2] + 0.25f;
    quad.corner[2][3] = 1.0f;
    qcopy(quad.corner[3], far_end);
    quad.corner[3][0] = far_x;
    quad.corner[3][2] = quad.corner[3][2] + 0.25f;
    quad.corner[3][3] = 1.0f;
    draw_world_quad(&quad, matrix, 1);
    for (i = 0; i < 4; i++) {
        corner = quad.corner[i];
        if (i < 2) {
            corner[1] = corner[1] + -0.25f;
            corner[2] = corner[2] + 0.25f;
        } else {
            corner[1] = corner[1] + 0.25f;
            corner[2] = corner[2] + -0.25f;
        }
    }
    draw_world_quad(&quad, matrix, 1);

    /* The point. */
    qcopy(quad.corner[0], far_end);
    quad.corner[0][2] = quad.corner[0][2] + -0.25f;
    quad.corner[0][3] = 1.0f;
    quad.corner[0][0] = length * far_end[3];
    clear_u64_value(quad.corner[1]);
    quad.corner[1][3] = 1.0f;
    quad.corner[1][2] = quad.corner[1][2] + glow_quad_z_offset;
    quad.corner[1][0] = length * near_end[3] * 3.0f;
    qcopy(quad.corner[2], far_end);
    quad.corner[2][2] = quad.corner[2][2] + 0.25f;
    quad.corner[2][3] = 1.0f;
    quad.corner[2][0] = length * far_end[3];
    clear_u64_value(quad.corner[3]);
    quad.corner[3][3] = 1.0f;
    quad.corner[3][2] = 0.0f;
    quad.corner[3][0] = length * near_end[3] * 3.0f;
    draw_world_quad(&quad, matrix, 1);
    for (i = 0; i < 4; i += 2) {
        corner = quad.corner[i];
        if (i < 2) {
            corner[1] = corner[1] + -0.25f;
            corner[2] = corner[2] + 0.25f;
        } else {
            corner[1] = corner[1] + 0.25f;
            corner[2] = corner[2] + -0.25f;
        }
    }
    draw_world_quad(&quad, matrix, 1);
}

extern float frame_scale MACRO_ADDR;

extern unsigned char *spawn_flare_particle(float *, int, float, float, float, int, int, int, void *);
extern int truncate_float_to_s32(float);

typedef int VecInt __attribute__((mode(TI)));

/* Four pairs of sparks from joint 0 of a moby, for one frame: a blue one and a smaller white one. They fly up to
   some side.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_0023db30.c, FUN_L00_0023e008. */
void emit_moby_particle_pairs(void *moby) {
    VecInt vel[1];
    VecInt unused[1];
    float pos[4] __attribute__((aligned(16)));
    int i;
    unsigned char *part;
    moby_point_position(moby, 0, pos);
    for (i = 3; i >= 0; i--) {
        float size = random_float_between(0.15f, 0.5f);
        int spin = random_integer_below(2);
        float yaw, pitch;
        if (spin == 0)
            spin--;
        yaw = random_angle_radians();
        pitch = random_float_between(DEG(20), DEG(88));
        BuildSphericalOffset(vel, random_float_between(0.05f, 0.2f) * frame_scale, yaw, pitch);
        qcopy(unused, pos);
        pos[0] += randf_sym(0.0f, 0.15f);
        pos[1] += randf_sym(0.0f, 0.15f);
        pos[2] += randf_sym(0.0f, 0.15f);
        part = spawn_flare_particle(pos, scale_ticks(60), size * 0.1f, size, 0.009f, 0x7F7F2020, 0, spin, vel);
        if (part)
            part[9] = truncate_float_to_s32(4.0f) + 112;
        spin = -spin;
        part = spawn_flare_particle(pos, scale_ticks(60), size * 0.07f, size * 0.7f, 0.009f, 0x7F7F7F7F, 1, spin, vel);
        if (part)
            part[9] = truncate_float_to_s32(4.0f) + 112;
    }
}

#define POINT_LIGHTS 8
#define LIGHT_MAX_LOAD 0.8f /* no new light when drawing a frame takes more of its time than this */
#define LIGHT_TARGET_BYTES 1024 /* for the 512 numbers of what a light shines on */

extern unsigned char level_point_lights[]; /* PointLight */
extern float level_draw_frame_load MACRO_ADDR; /* the part of a frame that drawing took, 1 is all of it */
extern char l00_point_light_slot_buffers[];

/* Turns on a light at a place that shines `range` far, with a colour (blue, green, red from the top byte but one;
   128 is full). Returns its number, or -1 when eight are on or the game has too much to draw. The caller moves it and
   turns it off (release_point_light_slot). All callers give 0 for `unused_0c`. */
int allocate_packed_color_point_light_slot(float *pos, float range, float unused_0c, int color) {
    int i;
    PointLight *light;
    PointLightTargets *targets;
    PointLightTargets *slot;
    if (level_draw_frame_load > LIGHT_MAX_LOAD) {
        return -1;
    }
    for (i = 0; i < POINT_LIGHTS; i++) {
        slot = (PointLightTargets *)(level_point_light_data + i * sizeof(PointLightTargets));
        if (slot->state == POINT_LIGHT_OFF) {
            break;
        }
    }
    if (i == POINT_LIGHTS) {
        return -1;
    }
    light = (PointLight *)(level_point_lights + i * sizeof(PointLight));
    targets = (PointLightTargets *)(level_point_light_data + i * sizeof(PointLightTargets));
    qcopy(&light->pos, pos);
    light->pos.w = range;
    light->red = IntToFloat(color & 0xFF) * (1.0f / 128.0f);
    light->green = IntToFloat((color >> 8) & 0xFF) * (1.0f / 128.0f);
    light->blue = IntToFloat((color >> 16) & 0xFF) * (1.0f / 128.0f);
    light->pad0C = unused_0c;
    FastMemZero16(targets, sizeof(PointLightTargets));
    targets->state = POINT_LIGHT_NEW;
    targets->targets = (s16 *)(int)(l00_point_light_slot_buffers + i * LIGHT_TARGET_BYTES);
    return i;
}

typedef unsigned int u128_pt __attribute__((mode(TI)));
/* KEPT: second names for the same data, as the function below reads them in another way. */
extern float level_draw_frame_load_r __asm__("D_L00_0015F6B8") MACRO_ADDR;
extern PointLightTargets level_point_light_data_r[] __asm__("D_L00_001805C0");
extern PointLight level_point_lights_r[] __asm__("D_L00_001803C0");

/* As allocate_packed_color_point_light_slot, with the colour as three floats, where 1 is full and more is possible.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_0023db30.c, FUN_L00_0023e738. */
int allocate_float_color_point_light_slot(u128_pt *pos, float range, float unused_0c, float red, float green,
                                          float blue) {
    int i;
    PointLightTargets *targets;
    PointLight *light;
    if (LIGHT_MAX_LOAD < level_draw_frame_load_r)
        return -1;
    for (i = 0; i < POINT_LIGHTS; i++)
        if (level_point_light_data_r[i].state == POINT_LIGHT_OFF)
            break;
    if (i == POINT_LIGHTS)
        return -1;
    targets = &level_point_light_data_r[i];
    light = &level_point_lights_r[i];
    qcopy(&light->pos, pos);
    light->pos.w = range;
    light->red = red;
    light->green = green;
    light->blue = blue;
    light->pad0C = unused_0c;
    FastMemZero16(targets, sizeof(PointLightTargets));
    targets->state = POINT_LIGHT_NEW;
    targets->targets = (s16 *)(l00_point_light_slot_buffers + i * LIGHT_TARGET_BYTES);
    return i;
}

/* Turns a light off. */
void release_point_light_slot(int light) {
    DetachPointLight(light);
    FastMemZero16(level_point_lights + light * sizeof(PointLight), sizeof(PointLight));
    FastMemZero16(level_point_light_data + light * sizeof(PointLightTargets), sizeof(PointLightTargets));
}
