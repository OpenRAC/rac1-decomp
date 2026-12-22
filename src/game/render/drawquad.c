/*
 * Quads that stand in the level, pieces of the level that fade out far away, and glowing pictures that face the camera.
 * Most of it is assembly, as it cuts the quads at the edges of the picture.
 *
 * drawquad.cpp in the original source; text 0x1F7C60-0x1F9810. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/vector.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "game/render/vuchain.h"
#include "structs/gs_packet.h"
#include "structs/camera.h"
#include "structs/view.h"

/* FastIntersectVert(dst, a, b, edge): the corner where the line from a to b crosses an edge of the picture: position,
   texture place and colour. edge / 2 is the axis (x, y, z), and an odd number is the negative side. */
ASM_FUNC("asm/handwritten/text", func_001F7C60);

/* lerp_clip_vertex(dst, a, b, part): a corner between a (part 0) and b (part 1): position, texture place and colour. */
ASM_FUNC("asm/handwritten/text", func_001F7DD8);

/* Stores in dst the point on the segment a-b that is closest to c. Returns where c is along the line: 0 at a, 1 at b,
   below 0 or above 1 when c is past an end. */
float closest_point_on_segment(float *dst, float *a, float *b, float *c) {
    float t;
    __asm__ __volatile__("vaddw.xyz $vf24,$vf0,$vf0w\n\t"
                         "lqc2 $vf1,0(%2)\n\t"
                         "lqc2 $vf2,0(%3)\n\t"
                         "lqc2 $vf3,0(%4)\n\t"
                         "vsub.xyz $vf4,$vf2,$vf1\n\t"
                         "vsub.xyz $vf5,$vf3,$vf1\n\t"
                         "vmul.xyz $vf6,$vf4,$vf4\n\t"
                         "vmul.xyz $vf7,$vf4,$vf5\n\t"
                         "vadday.x ACC,$vf6,$vf6y\n\t"
                         "vmaddz.x $vf6,$vf24,$vf6z\n\t"
                         "vadday.x ACC,$vf7,$vf7y\n\t"
                         "vmaddz.x $vf7,$vf24,$vf7z\n\t"
                         "vdiv Q,$vf7x,$vf6x\n\t"
                         "vwaitq\n\t"
                         "vaddq.x $vf8,$vf0,Q\n\t"
                         "vminiw.x $vf7,$vf8,$vf0w\n\t"
                         "qmfc2.ni $8,$vf8\n\t"
                         "nop\n\t"
                         "vmaxx.x $vf7,$vf7,$vf0x\n\t"
                         "mtc1 $8,%0\n\t"
                         "vmulax.xyz ACC,$vf4,$vf7x\n\t"
                         "vmaddw.xyz $vf1,$vf1,$vf0w\n\t"
                         "sqc2 $vf1,0(%1)"
                         : "=f"(t)
                         : "r"(dst), "r"(a), "r"(b), "r"(c)
                         : "$8", "memory");
    return t;
}

/* draw_world_quad_packet(quad, matrix): draws a WorldQuad. Its corners are places in the level, or, with a matrix,
   places in that. When a corner is outside the picture, it draws it as two triangles with ScisAndRender. */
ASM_FUNC("asm/handwritten/text", func_001F7EF8);

/* writeSetupBlock: writes the four registers of the GS for a quad: clamp, tex0, tex1 and alpha. */
ASM_FUNC("asm/handwritten/text", func_001F84AC);

/* writeGSHeader($4 quadwords): writes the DMA tag before them and moves the end of the packet. $1 is then the place for
   the data. */
ASM_FUNC("asm/handwritten/text", func_001F852C);

/* ScisAndRender: cuts a triangle (three corners in the scratchpad, $24) at the six edges of the picture and draws what
   is left as a fan. When more than three corners are left, the fan starts near the point of the outline that is closest
   to the first corner of the triangle (vf23). */
ASM_FUNC("asm/handwritten/text", func_001F856C);

/* draw_fading_piece_packets: draws the fading_piece_count pieces of prepare_fading_pieces that are not at 0: strips of
   points with places on a texture, around the centre of the sphere. All points have the same alpha, less near a point
   light. The name is wrong: they are no texts (TexturedSphere in src/overlays/shared/light_header_loading.c). */
ASM_FUNC("asm/handwritten/text", func_001F8B6C);

/* prepare_fading_pieces: for each piece how strong it is, by its distance, and the upload of its texture: the same code
   as prepare_textured_sphere_draws (src/overlays/shared/glint_effects.c). */
ASM_FUNC("asm/handwritten/text", func_001F91B8);

/* A glowing picture that faces the camera. */
typedef struct {
    Vec4f position;
    s16 active_count; /* 0x10 not drawn when it is 0 or less */
    s16 alpha;
    u8 pad14[4];
    f32 angle; /* 0x18 */
    f32 radius_scale;
} BillboardRecord;
#define BILLBOARDS 16
#define EFFECT_TEXTURE_GLOW 19
#define GLOW_SIZE (32 * 16) /* 32 pixels */

extern union PacketCursor g_render_packet_cursor MACRO_ADDR;
extern char billboard_quad_header[];
extern u8 camera_position[]; /* CameraSystem.pos */
extern ViewParams view_context;
extern BillboardRecord billboard_records[];

/* The matrix from the level to the screen, found from the place of the camera. */
#define CAMERA_VIEW_MATRIX CAMERA_FROM(camera_position, pos, view_matrix)

extern s32 truncate_float_to_s32(f32);

/* Draws the glowing pictures (billboard_records) that always face the camera. They get smaller with the
   distance, from 2 units to 18, where they have 6/22 of the size. One that leaves the picture is forgotten.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/append_billboard_batch.c, append_billboard_batch. */
void draw_glow_billboards(void) {
    Vec4f projected_position;
    Vec4f clip_position;
    f32 distance;
    f32 radius;
    s32 record_idx;
    BillboardRecord *record;
    s64 color;
    s64 x;
    s32 y;
    s64 packed_position;
    s32 sine_offset;
    s32 cosine_offset;
    struct DmaTag *tag;
    s64 *packet_words;
    BillboardRecord *records;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
    for (record_idx = 0; record_idx < BILLBOARDS; record_idx++) {
        records = billboard_records;
        record = records + record_idx;
        if (record->active_count <= 0) {
            continue;
        }
        FastVecSub(&projected_position, record, camera_position);
        projected_position.w = 1.0f;
        distance = FastVecLength(&projected_position);
        FastVecScale(&projected_position, &projected_position, 1024.0f);
        transform_vector(&projected_position, &projected_position, CAMERA_VIEW_MATRIX);
        multiply_vector_components(&clip_position, &projected_position, view_context.inverse_scale);
        if (is_vector_outside_clip(&clip_position) != 0) {
            FastMemSet(record, 0, sizeof(BillboardRecord));
            continue;
        }
        FastVecScale(&projected_position, &projected_position, view_context.fog_scale / projected_position.w);
        color = (record->alpha << 24) | 0x808080;
        x = truncate_float_to_s32(projected_position.x * 16.0f) + GS_CENTRE;
        y = truncate_float_to_s32(projected_position.y * 16.0f) + GS_CENTRE;
        packed_position = ((s64)truncate_float_to_s32(projected_position.z * 0.9997f + view_context.offset[2]) << 32) |
                          ((s64)y << 16) | x;
        if (distance > 18.0f) {
            distance = 18.0f;
        } else if (distance < 2.0f) {
            distance = 2.0f;
        }
        radius =
            record->radius_scale * (IntToFloat(record->alpha + 16) * (1.0f / 64.0f)) * ((24.0f - distance) * 16.0f);
        sine_offset = truncate_float_to_s32(radius * FastSin(record->angle));
        cosine_offset = truncate_float_to_s32(radius * FastCos(record->angle));
        g_render_packet_cursor.tag->tag = DMA_CNT(9);
        g_render_packet_cursor.tag->addr = 0;
        g_render_packet_cursor.tag->vif0 = 0;
        g_render_packet_cursor.tag->vif1 = VIF_DIRECT(9);
        tag = g_render_packet_cursor.tag;
        g_render_packet_cursor.tag = tag + 1;
        qcopy(tag + 1, billboard_quad_header);
        packet_words = (s64 *)(tag + 2);
        g_render_packet_cursor.tag = tag + 2;
        packet_words[0] = GS_CLAMP_EDGE;
        packet_words[1] = GetEffectTex(EFFECT_TEXTURE_GLOW);
        packet_words[2] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
        packet_words[3] = color;
        packet_words[4] = GS_UV(0, 0);
        packet_words[5] = packed_position + (cosine_offset << 16) + sine_offset;
        packet_words[6] = color;
        packet_words[7] = GS_UV(GLOW_SIZE, 0);
        packet_words[8] = packed_position + (-sine_offset << 16) + cosine_offset;
        packet_words[9] = color;
        packet_words[10] = GS_UV(0, GLOW_SIZE);
        packet_words[11] = packed_position + (sine_offset << 16) - cosine_offset;
        packet_words[12] = color;
        packet_words[13] = GS_UV(GLOW_SIZE, GLOW_SIZE);
        packet_words[14] = packed_position + (-cosine_offset << 16) - sine_offset;
        packet_words[15] = 0;
        g_render_packet_cursor.tag = (struct DmaTag *)(g_render_packet_cursor.bytes + 128);
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
}
