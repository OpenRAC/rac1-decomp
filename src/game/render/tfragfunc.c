/*
 * Draws the ground of a level, with the assembly of tfragproc.c. See docs/game/render.md.
 *
 * tfragfunc.cpp in the original source; text 0x234380-0x2347F0. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/data/game_render_tfragfunc.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "data/executable.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"
#include "structs/draw.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"

extern char camera_position[];

/* The file starts at a multiple of 16; this keeps it there. */
__asm__(".align 4");

extern int tfrag_lod_dists_raw[3];
extern float fog_params;
extern float tfrag_range_coefficients[4][4];
extern int truncate_float_to_s32(float);

/* Where the ground changes between its levels of detail: the three distances in 1/1024 units, and a matrix that gives
   from the distance how much of the two levels is mixed. For the match, the last two stores have to stay last. */
void SetTfragDists(void) {
    float a, b, c, ab, bc;

    tfrag_lod_dists_raw[0] = truncate_float_to_s32(tfrag_render_ranges[0] * 1024.0f);
    tfrag_lod_dists_raw[1] = truncate_float_to_s32(tfrag_render_ranges[1] * 1024.0f);
    tfrag_lod_dists_raw[2] = truncate_float_to_s32(tfrag_render_ranges[2] * 1024.0f);
    a = tfrag_render_ranges[0] * fog_params;
    b = tfrag_render_ranges[1] * fog_params;
    c = tfrag_render_ranges[2] * fog_params;
    ab = 1.0f / (a - b);
    bc = 1.0f / (b - c);
    FastMemZero16(tfrag_range_coefficients, 64);
    tfrag_range_coefficients[0][0] = ab * 0.5f;
    tfrag_range_coefficients[0][1] = -ab;
    tfrag_range_coefficients[1][0] = bc * 0.5f;
    tfrag_range_coefficients[1][1] = -bc;
    tfrag_range_coefficients[2][0] = b * ab * -0.5f;
    tfrag_range_coefficients[2][1] = a * ab;
    tfrag_range_coefficients[3][0] = c * bc * -0.5f;
    tfrag_range_coefficients[3][1] = b * bc;
    tfrag_range_coefficients[1][3] = b;
    tfrag_range_coefficients[0][3] = a;
}

extern int g_render_packet_cursor MACRO_ADDR;
extern int tfrag_tex_dma_tag_slot MACRO_ADDR;
extern int max_tfrag_texture_dma_size MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern char tfrag_texture_overflow_message[];

/* Ends the packet of the ground, as DmaTieTextures does for the ties: the upload of the textures comes here, and the
   tag that DrawTfrag kept free at the start jumps to it and back. Warns above 4 MB of textures. */
void DmaTfragTextures(void) {
    int *tag = (int *)g_render_packet_cursor;
    int end; /* of the textures in the memory of the GS */

    g_render_packet_cursor += 16;
    ((int *)tfrag_tex_dma_tag_slot)[0] = DMA_NEXT;
    ((int *)tfrag_tex_dma_tag_slot)[1] = g_render_packet_cursor;
    ((int *)tfrag_tex_dma_tag_slot)[2] = 0;
    ((int *)tfrag_tex_dma_tag_slot)[3] = 0;
    if (draw_config[DRAW_CONFIG_TFRAG_LIGHT] != 0 && draw_config[DRAW_CONFIG_TFRAG_TEXTURES] != 0) {
        ComputeTfragTextureUsage();
        end = build_tfrag_texture_dma(g_gs_texture_allocation_cursor);
        VU1_texFlush();
        if (end > TEXTURE_MEMORY) {
            STUB_printf(tfrag_texture_overflow_message);
        }
        if (max_tfrag_texture_dma_size < end) {
            max_tfrag_texture_dma_size = end;
        }
    }
    ((int *)g_render_packet_cursor)[0] = DMA_NEXT;
    ((int *)g_render_packet_cursor)[1] = tfrag_tex_dma_tag_slot + 16;
    ((int *)g_render_packet_cursor)[2] = 0;
    ((int *)g_render_packet_cursor)[3] = 0;
    g_render_packet_cursor += 16;
    tag[0] = DMA_NEXT;
    tag[1] = g_render_packet_cursor;
    tag[2] = 0;
    tag[3] = 0;
}

/* The GS registers of a texture of the ground: five pairs of a value and the number of the register. */
typedef struct TfragTextureRegisters {
    int tex0; /* 0x00 the low half */
    char pad04[31];
    unsigned char texture; /* 0x23 its number, in CLAMP: the GS does not use these bits here */
    char pad24[12];
    int miptbp1; /* 0x30 the low half */
    char pad34[28];
} TfragTextureRegisters;

extern TexChunk tfrag_gif_patch_groups[];
extern TexturePlace tfrag_gif_texture_remaps[];

/* Puts the places of the textures in the registers of each piece of the ground. */
void PatchTfragGifs(void) {
    TexChunk *piece;
    TfragTextureRegisters *registers;
    TexturePlace *place;
    int i;
    int count;

    piece = tfrag_gif_patch_groups;
    while (piece->items != 0) {
        count = piece->count;
        registers = (TfragTextureRegisters *)piece->items;
        for (i = 0; i < count; i++) {
            place = &tfrag_gif_texture_remaps[registers->texture];
            if (place->image != 0) {
                registers->tex0 = (registers->tex0 & ~GS_TEX0_BLOCK_BITS) | place->image;
            }
            if (place->mipmap != 0) {
                registers->miptbp1 = (registers->miptbp1 & ~GS_TEX0_BLOCK_BITS) | place->mipmap;
            }
            registers++;
        }
        piece++;
    }
}

extern int g_gs_texture_allocation_start MACRO_ADDR;
extern char tfrag_textures_callback_label[];
extern char tfrag_draw_callback_label[];
extern char tfrag_dma_block[];

extern void DmaTfragTextures(void);

/* What TfragProc leaves in the scratchpad for LightTfrags. */
#define TFRAG_PROC_RESULT 0x3000
#define TFRAG_PROC_RESULT_ROWS 64

/* Draws the ground. The camera is the middle of the level for it, in units of 1/1024. */
void DrawTfrag(void) {
    float m[4][4];
    int packet = g_render_packet_cursor;

    tfrag_tex_dma_tag_slot = packet;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
    packet += 16;
    g_render_packet_cursor = packet;
    profile_draw_begin(tfrag_textures_callback_label, 1);
    set_identity_matrix(m);
    FastVecScale(m[3], camera_position, -1024.0f);
    m[3][3] = 1.0f;
    multiply_matrix(m, camera_position - 0x100, m);
    write_vif_unpack_packet(5, m, 4);
    write_vif_unpack_packet(333, m, 4);
    if (draw_config[DRAW_CONFIG_TFRAG_LIGHT] != 0) {
        flush_cache(0);
        TfragProc();
    }
    profile_draw_begin(tfrag_draw_callback_label, 2);
    DmaTfragTextures();
    if (draw_config[DRAW_CONFIG_TFRAG_LIGHT] != 0) {
        write_dma_channel(tfrag_dma_block, TFRAG_PROC_RESULT, TFRAG_PROC_RESULT_ROWS);
    }
    profile_draw_end(tfrag_draw_callback_label, 2);
}

/* The next file starts at a multiple of 16. */
__asm__(".align 4");
