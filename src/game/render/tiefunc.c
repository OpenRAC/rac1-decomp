#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/system/stub.h"
#include "structs/draw.h"
#include "structs/gs_packet.h"

/*
 * tiefunc.cpp in the original source; text 0x236958-0x236F00.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern int g_render_packet_cursor MACRO_ADDR;
extern int tie_tex_dma_tag_slot MACRO_ADDR;
extern int max_tie_texture_dma_size MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern char tie_texture_overflow_message[];

#define TEXTURE_MEMORY 0x400000 /* what the GS has for all textures */

/* Ends the packet of the ties. Their textures are known only now, but the GS needs them first: the upload comes here,
   and the tag that DrawTies kept free at the start jumps to it and back. */
void DmaTieTextures(void) {
    int *tag = (int *)g_render_packet_cursor;
    int size;

    g_render_packet_cursor += 16;
    ((int *)tie_tex_dma_tag_slot)[0] = DMA_NEXT;
    ((int *)tie_tex_dma_tag_slot)[1] = g_render_packet_cursor;
    ((int *)tie_tex_dma_tag_slot)[2] = 0;
    ((int *)tie_tex_dma_tag_slot)[3] = 0;
    if (draw_config[DRAW_CONFIG_TIE_LIGHT] != 0 && draw_config[DRAW_CONFIG_TIES] != 0) {
        size = BuildTieTextureDma(g_gs_texture_allocation_cursor);
        VU1_texFlush();
        if (size > TEXTURE_MEMORY) {
            STUB_printf(tie_texture_overflow_message);
        }
        if (max_tie_texture_dma_size < size) {
            max_tie_texture_dma_size = size;
        }
    }
    ((int *)g_render_packet_cursor)[0] = DMA_NEXT;
    ((int *)g_render_packet_cursor)[1] = tie_tex_dma_tag_slot + 16;
    ((int *)g_render_packet_cursor)[2] = 0;
    ((int *)g_render_packet_cursor)[3] = 0;
    g_render_packet_cursor += 16;
    tag[0] = DMA_NEXT;
    tag[1] = g_render_packet_cursor;
    tag[2] = 0;
    tag[3] = 0;
}

extern ObjectRenderClass *object_render_classes[];
extern char tie_gif_patch_list[];
extern char tie_tex_remap_table[];

/* Where a texture of the level is now. */
typedef struct TexturePlace {
    short block; /* 0 not there */
    short palette_block;
} TexturePlace;

#define GS_TEX0_BLOCK_BITS 0x3FFFU
#define TIE_CLASSES_LIST 512 /* bytes of tie_gif_patch_list */
#define TEXTURE_PLACES 1024 /* bytes of tie_tex_remap_table */

/* Puts the places of the textures in the registers of each class of ties that is drawn. */
void PatchTieGifs(void) {
    int *slot;
    for (slot = (int *)tie_gif_patch_list; *slot >= 0; slot++) {
        ObjectRenderClass *pclass = object_render_classes[*slot];
        char *packet = (char *)pclass->packets_offset;
        int i;
        for (i = 0; i < pclass->packet_count; i++) {
            short *place = (short *)(tie_tex_remap_table + *(unsigned char *)(packet + 51 /* its number */) * 4);
            if (place[0] != 0)
                *(int *)packet = (*(int *)packet & ~GS_TEX0_BLOCK_BITS) | place[0];
            if (place[1] != 0)
                *(int *)(packet + 32) = (*(int *)(packet + 32) & ~GS_TEX0_BLOCK_BITS) | place[1];
            packet += 80;
        }
    }
}

extern void PatchTieGifs(void);
extern char tie_gif_patch_list_saved[];
extern char tie_tex_remap_table_saved[];

/* Puts the places of the textures in the registers of the first half of the ties, keeps the lists of it for
   DrawTies_2, and puts them in again for the second half. */
void copy_render_buffer_pair(void) {
    PatchTieGifs();
    FastMemCopy(tie_gif_patch_list, tie_gif_patch_list_saved, TIE_CLASSES_LIST);
    FastMemCopy(tie_tex_remap_table, tie_tex_remap_table_saved, TEXTURE_PLACES);
    PatchTieGifs();
}

extern char tie_light_data[];
extern char tie_light_data2[];

/* Works out the light on the ties of both halves. */
void register_entity_render_resources(void) {
    LightTies(tie_light_data);
    LightTies(tie_light_data2);
}

/* What TieProc leaves in the scratchpad for LightTies. */
#define TIE_PROC_RESULT 0x3600
#define TIE_PROC_RESULT_ROWS 64

extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int tie_proc_enabled;
extern char str_tie_texs[];
extern char str_tie_draw[];
extern char tie_packet_tail_tags[];

/* Draws all ties. KEPT: the packet goes through a variable. */
void DrawTies_1(void) {
    int packet = g_render_packet_cursor;

    tie_tex_dma_tag_slot = packet;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
    packet += 16;
    g_render_packet_cursor = packet;
    noop_core_callback_secondary(str_tie_texs, 1);
    if (tie_proc_enabled != 0) {
        flush_cache(0);
        TieProc();
        write_dma_channel(tie_light_data, TIE_PROC_RESULT, TIE_PROC_RESULT_ROWS);
    }
    noop_core_callback_secondary(str_tie_draw, 5);
    DmaTieTextures();
    FastMemCopy((void *)g_render_packet_cursor, tie_packet_tail_tags, 32);
    noop_core_callback(str_tie_draw, 5);
}

extern int registered_object_render_class_count MACRO_ADDR;

/* draw_config. KEPT: a struct, as the compiler then knows that the stores before do not change it. */
typedef struct DrawConfigTable {
    int unk00[6];
    int tie_light; /* 0x18 DRAW_CONFIG_TIE_LIGHT */
} DrawConfigTable;

#define TIE_CLASS_HIDDEN 8 /* ObjectRenderClass.flags */

/* Draws all ties in two halves, first the classes with an even number and then the others, so that the textures of
   one half have the whole memory for textures. The flag hides the other half. KEPT: the blocks with variables of
   their own. */
void DrawTies_2(void) {
    {
        int i;
        int count = registered_object_render_class_count;
        for (i = 1; i < count; i += 2) {
            object_render_classes[i]->flags |= TIE_CLASS_HIDDEN;
        }
    }
    {
        int packet = g_render_packet_cursor;
        tie_tex_dma_tag_slot = packet;
        g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
        packet += 16;
        g_render_packet_cursor = packet;
    }
    noop_core_callback_secondary(str_tie_texs, 1);
    {
        DrawConfigTable *config = (DrawConfigTable *)draw_config;
        if (config->tie_light != 0) {
            flush_cache(0);
            TieProc();
            write_dma_channel(tie_light_data2, TIE_PROC_RESULT, TIE_PROC_RESULT_ROWS);
        }
    }
    DmaTieTextures();
    FastMemCopy(tie_gif_patch_list_saved, tie_gif_patch_list, TIE_CLASSES_LIST);
    FastMemCopy(tie_tex_remap_table_saved, tie_tex_remap_table, TEXTURE_PLACES);
    {
        int i;
        int count = registered_object_render_class_count;
        for (i = 1; i < count; i += 2) {
            object_render_classes[i]->flags &= ~TIE_CLASS_HIDDEN;
        }
    }
    {
        int i;
        int count = registered_object_render_class_count;
        for (i = 0; i < count; i += 2) {
            object_render_classes[i]->flags |= TIE_CLASS_HIDDEN;
        }
    }
    {
        DrawConfigTable *config = (DrawConfigTable *)draw_config;
        int packet = g_render_packet_cursor;
        tie_tex_dma_tag_slot = packet;
        g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
        packet += 16;
        g_render_packet_cursor = packet;
        if (config->tie_light != 0) {
            flush_cache(0);
            TieProc();
            write_dma_channel(tie_light_data, TIE_PROC_RESULT, TIE_PROC_RESULT_ROWS);
        }
    }
    noop_core_callback_secondary(str_tie_draw, 5);
    DmaTieTextures();
    {
        int i;
        int count = registered_object_render_class_count;
        for (i = 0; i < count; i += 2) {
            object_render_classes[i]->flags &= ~TIE_CLASS_HIDDEN;
        }
    }
    FastMemCopy((void *)g_render_packet_cursor, tie_packet_tail_tags, 32);
    noop_core_callback(str_tie_draw, 5);
}
