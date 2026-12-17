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
#include "structs/gs_packet.h"
#include "structs/level_geometry.h"

/*
 * shrubfunc.cpp in the original source; text 0x229C08-0x229F00.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern int g_render_packet_cursor MACRO_ADDR;
extern int shrub_tex_dma_tag MACRO_ADDR;
extern int max_shrub_texture_dma_size MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern char shrub_texture_overflow_message[];

#define TEXTURE_MEMORY 0x400000 /* what the GS has for all textures */

/* Ends the packet of the shrubs: DmaTieTextures does the same for the ties. */
void DmaShrubTextures(void) {
    int *tag = (int *)g_render_packet_cursor;
    int size;

    g_render_packet_cursor += 16;
    ((int *)shrub_tex_dma_tag)[0] = DMA_NEXT;
    ((int *)shrub_tex_dma_tag)[1] = g_render_packet_cursor;
    ((int *)shrub_tex_dma_tag)[2] = 0;
    ((int *)shrub_tex_dma_tag)[3] = 0;
    if (draw_config[DRAW_CONFIG_SHRUB_LIGHT] != 0 && draw_config[DRAW_CONFIG_SHRUBS] != 0) {
        size = BuildShrubTextureDma(g_gs_texture_allocation_cursor);
        VU1_texFlush();
        if (size > TEXTURE_MEMORY) {
            STUB_printf(shrub_texture_overflow_message);
        }
        if (max_shrub_texture_dma_size < size) {
            max_shrub_texture_dma_size = size;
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
extern char *shrub_render_classes[];
extern short shrub_paging_table[];
/* A part of the model of a shrub. */
typedef struct ShrubPartRef {
    char *part;
    int unk4;
} ShrubPartRef;

/* Behind 16 bytes of a part. The registers of its textures, 64 bytes for each, come after `size` rows. */
typedef struct ShrubPartHeader {
    int texture_count;
    int size;
} ShrubPartHeader;

#define GS_TEX0_BLOCK_BITS 0x3FFFU

/* Puts the places of the textures in the registers of each class of shrubs that is drawn. KEPT: `parts` is a variable
   of the second loop. */
void patch_shrub_gifs(void) {
    int *slot;
    for (slot = shrub_gif_patch_class_ids; *slot >= 0; slot++) {
        char *pclass = shrub_render_classes[*slot];
        int i;
        for (i = 0; i < *(short *)(pclass + 40 /* part_count */); i++) {
            ShrubPartRef *parts = (ShrubPartRef *)(pclass + 64);
            ShrubPartRef *part = &parts[i];
            ShrubPartHeader *header = (ShrubPartHeader *)(part->part + 16);
            char *packet = (char *)header + header->size * 16 + 16;
            int j;
            for (j = 0; j < header->texture_count; j++) {
                short *place = &shrub_paging_table[*(unsigned char *)(packet + 19 /* its number */) * 2];
                if (place[0] != 0)
                    *(int *)(packet + 48) = (*(int *)(packet + 48) & ~GS_TEX0_BLOCK_BITS) | place[0];
                if (place[1] != 0)
                    *(int *)(packet + 32) = (*(int *)(packet + 32) & ~GS_TEX0_BLOCK_BITS) | place[1];
                packet += 64;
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
    noop_core_callback_secondary(shrub_textures_label, 1);
    if (shrub_draw_submission_state != 0) {
        flush_cache(0);
        ShrubProc();
        write_dma_channel(shrub_scratchpad_copy, SHRUB_PROC_RESULT, SHRUB_PROC_RESULT_ROWS);
    }
    noop_core_callback_secondary(shrub_draw_label, 7);
    DmaShrubTextures();
    noop_core_callback(shrub_draw_label, 7);
}
