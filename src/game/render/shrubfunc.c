/*
 * Draws the shrubs, with the assembly of shrubproc.c. tiefunc.c and tfragfunc.c have the same three steps: draw,
 * send the textures, put the places of the textures in. See docs/game/render.md.
 *
 * shrubfunc.cpp in the original source; text 0x229C08-0x229F00. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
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
#include "structs/level_geometry.h"

extern int g_render_packet_cursor MACRO_ADDR;
extern int shrub_tex_dma_tag MACRO_ADDR;
extern int max_shrub_texture_dma_size MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern char shrub_texture_overflow_message[];


/* Ends the packet of the shrubs: DmaTieTextures does the same for the ties. */
void DmaShrubTextures(void) {
    int *tag = (int *)g_render_packet_cursor;
    int end; /* of the textures in the memory of the GS */

    g_render_packet_cursor += 16;
    ((int *)shrub_tex_dma_tag)[0] = DMA_NEXT;
    ((int *)shrub_tex_dma_tag)[1] = g_render_packet_cursor;
    ((int *)shrub_tex_dma_tag)[2] = 0;
    ((int *)shrub_tex_dma_tag)[3] = 0;
    if (draw_config[DRAW_CONFIG_SHRUB_LIGHT] != 0 && draw_config[DRAW_CONFIG_SHRUBS] != 0) {
        end = BuildShrubTextureDma(g_gs_texture_allocation_cursor);
        VU1_texFlush();
        if (end > TEXTURE_MEMORY) {
            STUB_printf(shrub_texture_overflow_message);
        }
        if (max_shrub_texture_dma_size < end) {
            max_shrub_texture_dma_size = end;
        }
    }
    ((int *)g_render_packet_cursor)[0] = DMA_NEXT;
    ((int *)g_render_packet_cursor)[1] = shrub_tex_dma_tag + 16;
    ((int *)g_render_packet_cursor)[2] = 0;
    ((int *)g_render_packet_cursor)[3] = 0;
    g_render_packet_cursor += 16;
    tag[0] = DMA_NEXT;
    tag[1] = g_render_packet_cursor;
    tag[2] = 0;
    tag[3] = 0;
}

extern int shrub_gif_patch_class_ids[];
extern TexturePlace shrub_paging_table[];

/* The GS registers of a texture of a shrub: four pairs of a value and the number of the register. */
typedef struct ShrubTextureRegisters {
    char pad00[19];
    unsigned char texture; /* 0x13 its number, in CLAMP: the GS does not use these bits here */
    char pad14[12];
    int miptbp1; /* 0x20 the low half */
    char pad24[12];
    int tex0; /* 0x30 the low half */
    char pad34[12];
} ShrubTextureRegisters;

extern ShrubClass *shrub_render_classes[];

/* Puts the places of the textures in the registers of each class of shrubs that is drawn. KEPT: `parts` is a variable
   of the second loop. */
void patch_shrub_gifs(void) {
    int *slot;
    for (slot = shrub_gif_patch_class_ids; *slot >= 0; slot++) {
        ShrubClass *pclass = shrub_render_classes[*slot];
        int i;
        for (i = 0; i < pclass->part_count; i++) {
            ShrubPartReference *parts = pclass->parts;
            ShrubPartReference *part = &parts[i];
            ShrubPartHeader *header = &part->part->header;
            ShrubTextureRegisters *registers = (ShrubTextureRegisters *)((char *)header + header->size * 16 + 16);
            int j;
            for (j = 0; j < header->texture_count; j++) {
                TexturePlace *place = &shrub_paging_table[registers->texture];
                if (place->image != 0)
                    registers->tex0 = (registers->tex0 & ~GS_TEX0_BLOCK_BITS) | place->image;
                if (place->mipmap != 0)
                    registers->miptbp1 = (registers->miptbp1 & ~GS_TEX0_BLOCK_BITS) | place->mipmap;
                registers++;
            }
        }
    }
}

extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int shrub_draw_submission_state;
extern char shrub_textures_label[];
extern char shrub_draw_label[];
extern char shrub_scratchpad_copy[];

/* What ShrubProc leaves in the scratchpad. */
#define SHRUB_PROC_RESULT 0x3200
#define SHRUB_PROC_RESULT_ROWS 64

/* Draws all shrubs. KEPT: the packet goes through a variable. */
void DrawShrubs(void) {
    int packet = g_render_packet_cursor;

    shrub_tex_dma_tag = packet;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
    packet += 16;
    g_render_packet_cursor = packet;
    profile_draw_begin(shrub_textures_label, 1);
    if (shrub_draw_submission_state != 0) {
        flush_cache(0);
        ShrubProc();
        write_dma_channel(shrub_scratchpad_copy, SHRUB_PROC_RESULT, SHRUB_PROC_RESULT_ROWS);
    }
    profile_draw_begin(shrub_draw_label, 7);
    DmaShrubTextures();
    profile_draw_end(shrub_draw_label, 7);
}
