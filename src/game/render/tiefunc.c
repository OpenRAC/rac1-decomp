/*
 * Draws the ties, with the assembly of tieproc.c. At 50 Hz they are drawn in two halves. See docs/game/render.md.
 *
 * tiefunc.cpp in the original source; text 0x236958-0x236F00. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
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
#include "structs/gs.h"
#include "structs/gs_packet.h"

extern int g_render_packet_cursor MACRO_ADDR;
extern int tie_tex_dma_tag_slot MACRO_ADDR;
extern int max_tie_texture_dma_size MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern char tie_texture_overflow_message[];


/* Ends the packet of the ties. Their textures are known only now, but the GS needs them first: the upload comes here,
   and the tag that DrawTies kept free at the start jumps to it and back. */
void DmaTieTextures(void) {
    int *tag = (int *)g_render_packet_cursor;
    int end; /* of the textures in the memory of the GS */

    g_render_packet_cursor += 16;
    ((int *)tie_tex_dma_tag_slot)[0] = DMA_NEXT;
    ((int *)tie_tex_dma_tag_slot)[1] = g_render_packet_cursor;
    ((int *)tie_tex_dma_tag_slot)[2] = 0;
    ((int *)tie_tex_dma_tag_slot)[3] = 0;
    if (draw_config[DRAW_CONFIG_TIE_LIGHT] != 0 && draw_config[DRAW_CONFIG_TIES] != 0) {
        end = BuildTieTextureDma(g_gs_texture_allocation_cursor);
        VU1_texFlush();
        if (end > TEXTURE_MEMORY) {
            STUB_printf(tie_texture_overflow_message);
        }
        if (max_tie_texture_dma_size < end) {
            max_tie_texture_dma_size = end;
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

/* The GS registers of a texture of a tie: five pairs of a value and the number of the register. */
typedef struct TieTextureRegisters {
    int tex0; /* 0x00 the low half */
    char pad04[28];
    int miptbp1; /* 0x20 the low half */
    char pad24[15];
    unsigned char texture; /* 0x33 its number, in CLAMP: the GS does not use these bits here */
    char pad34[28];
} TieTextureRegisters;

#define TIE_CLASSES_LIST 512 /* bytes of tie_gif_patch_list */
#define TEXTURE_PLACES 1024 /* bytes of tie_tex_remap_table */

/* Puts the places of the textures in the registers of each class of ties that is drawn. */
void PatchTieGifs(void) {
    int *slot;
    for (slot = (int *)tie_gif_patch_list; *slot >= 0; slot++) {
        ObjectRenderClass *pclass = object_render_classes[*slot];
        TieTextureRegisters *registers = (TieTextureRegisters *)pclass->packets_offset;
        int i;
        for (i = 0; i < pclass->packet_count; i++) {
            TexturePlace *place = &((TexturePlace *)tie_tex_remap_table)[registers->texture];
            if (place->image != 0)
                registers->tex0 = (registers->tex0 & ~GS_TEX0_BLOCK_BITS) | place->image;
            if (place->mipmap != 0)
                registers->miptbp1 = (registers->miptbp1 & ~GS_TEX0_BLOCK_BITS) | place->mipmap;
            registers++;
        }
    }
}

extern void PatchTieGifs(void);
extern char tie_gif_patch_list_saved[];
extern char tie_tex_remap_table_saved[];

/* Puts the places of the textures in the registers of both halves of the ties: first of the second half, whose lists
   are still there, then of the first half, with the lists that DrawTies_2 kept. */
void patch_tie_gifs_both_halves(void) {
    PatchTieGifs();
    FastMemCopy(tie_gif_patch_list, tie_gif_patch_list_saved, TIE_CLASSES_LIST);
    FastMemCopy(tie_tex_remap_table, tie_tex_remap_table_saved, TEXTURE_PLACES);
    PatchTieGifs();
}

extern char tie_light_data[];
extern char tie_light_data2[];

/* Works out the light on the ties of both halves. */
void light_ties_both_halves(void) {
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
    profile_draw_begin(str_tie_texs, 1);
    if (tie_proc_enabled != 0) {
        flush_cache(0);
        TieProc();
        write_dma_channel(tie_light_data, TIE_PROC_RESULT, TIE_PROC_RESULT_ROWS);
    }
    profile_draw_begin(str_tie_draw, 5);
    DmaTieTextures();
    FastMemCopy((void *)g_render_packet_cursor, tie_packet_tail_tags, 32);
    profile_draw_end(str_tie_draw, 5);
}

extern int registered_object_render_class_count MACRO_ADDR;

/* draw_config. KEPT: a struct, as the compiler then knows that the stores before do not change it. */
typedef struct DrawConfigTable {
    int others[6]; /* 0x00 enum DrawConfig */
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
    profile_draw_begin(str_tie_texs, 1);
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
    profile_draw_begin(str_tie_draw, 5);
    DmaTieTextures();
    {
        int i;
        int count = registered_object_render_class_count;
        for (i = 0; i < count; i += 2) {
            object_render_classes[i]->flags &= ~TIE_CLASS_HIDDEN;
        }
    }
    FastMemCopy((void *)g_render_packet_cursor, tie_packet_tail_tags, 32);
    profile_draw_end(str_tie_draw, 5);
}
