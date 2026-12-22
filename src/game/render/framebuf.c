/*
 * The pictures in the memory of the GS: the large one that is drawn, the small one that the TV shows, and pictures
 * that become textures. The first function is for the map of the save.
 *
 * framebuf.cpp in the original source; text 0x1FAA28-0x1FBC80. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "core/gs/def_disp_env.h"
#include "core/gs/def_draw_env.h"
#include "data/executable.h"
#include "structs/gs.h"
#include "game/render/vuchain.h"
#include "core/gs/put_draw_env.h"
#include "core/gs/put_disp_env.h"
#include "structs/gs_packet.h"
#include "structs/dma_regs.h"
#include "structs/fs_aa.h"

extern void clear_large_picture(void);

extern void PutDrawBufferLarge(void);

/* compress_map_coverage: packs the bits of the map that the player has seen, for the save. -1 when it does not fit. */
ASM_FUNC("asm/handwritten/text", func_001FAA28);

LINKER_REMNANT("asm/remnants/text", func_001FAB20);

typedef unsigned int Quad128 __attribute__((mode(TI)));

extern DisplayBuffers fs_aa_buffer;
extern void *active_fs_aa_buffer MACRO_ADDR;
extern int display_buffer_address MACRO_ADDR;
extern int draw_buffer_address MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;

extern char second_clear_packet[];

/* Sets the sizes of the pictures in the memory of the GS, and makes the packets that the frames send: to draw in the
   large picture or in the small one, to make the one into the other, and to clear them. */
void SetupFS_AA_buffer(int display_width, int display_height, int storage_width, int storage_height,
                       int display_offset_x, int display_offset_y) {
    unsigned long *q;

    active_fs_aa_buffer = &fs_aa_buffer;
    fs_aa_buffer.display_width = display_width;
    fs_aa_buffer.display_height = display_height;
    fs_aa_buffer.storage_width = storage_width;
    fs_aa_buffer.storage_height = storage_height;
    fs_aa_buffer.display_offset_x = display_offset_x;
    fs_aa_buffer.display_offset_y = display_offset_y;
    fs_aa_buffer.unk_170 = 0;
    fs_aa_buffer.storage_pixels = 0;
    fs_aa_buffer.draw_pixels = 0;
    fs_aa_buffer.target_pixels = 0;
    fs_aa_buffer.depth_pixels = GS_PIXELS_Z24;
    fs_aa_buffer.storage_page = display_buffer_address >> 13;
    fs_aa_buffer.draw_page = draw_buffer_address >> 13;
    fs_aa_buffer.depth_page = depth_buffer_address >> 13;
    sceGsDefDispEnv(&fs_aa_buffer, 0, storage_width, storage_height, display_offset_x, display_offset_y);
    FA->dispfb.FBP = fs_aa_buffer.storage_page;
    sce_gs_set_def_draw_env(&FA->draw_frame, fs_aa_buffer.draw_pixels, fs_aa_buffer.display_width,
                            fs_aa_buffer.display_height, 3, fs_aa_buffer.depth_pixels);
    FA->draw_frame.FBP = fs_aa_buffer.draw_page;
    *(unsigned long *)&FA->draw_registers[1] =
        (long)fs_aa_buffer.depth_page | ((unsigned long)(fs_aa_buffer.depth_pixels & 0xF) << 24);
    *(Quad128 *)&FA->draw_tag = 0;
    FA->draw_tag.NLOOP = 8;
    FA->draw_tag.EOP = 1;
    FA->draw_tag.NREG = 1;
    FA->draw_tag.REGS0 = GIF_REGS_AD;
    sce_gs_set_def_draw_env(&FA->storage_frame, fs_aa_buffer.storage_pixels, fs_aa_buffer.storage_width,
                            fs_aa_buffer.storage_height, 0, 0);
    FA->storage_frame.FBP = fs_aa_buffer.storage_page;
    *(unsigned long *)&FA->storage_registers[1] = GS_DEPTH_NOT_WRITTEN;
    *(Quad128 *)&FA->storage_tag = 0;
    FA->storage_tag.NLOOP = 8;
    FA->storage_tag.EOP = 1;
    FA->storage_tag.NREG = 1;
    FA->storage_tag.REGS0 = GIF_REGS_AD;

    q = (unsigned long *)fs_aa_transfer_packet;
    q[0] = GIF_AD_PRIM(4, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_UV);
    q[1] = GIF_REGS_AD4;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GS_CLAMP_EDGE;
    q[5] = GS_REG_CLAMP;
    q[6] = GS_TEX1_SMOOTH_ONE_LEVEL;
    q[7] = GS_REG_TEX1;
    q[8] = DRAWN_PICTURE_TEX0;
    q[9] = GS_REG_TEX0;
    q[10] = GIF_REGLIST_END_TIMES(4, STRIPS);
    q[11] = GS_REGS_TEXTURED_CORNERS;
    {
        unsigned long *p;
        int i;
        for (i = 0, p = q + 12; i < STRIPS; i++) {
            *p++ = i * FA->display_width;
            *p++ = (i * FA->storage_width + (GS_CENTRE - FA->storage_width * 8)) |
                   ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
            *p++ = (i + 1) * FA->display_width | ((long)FA->display_height << 20);
            *p++ = ((i + 1) * FA->storage_width + (GS_CENTRE - FA->storage_width * 8)) |
                   ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);
        }
    }
    q[76] = GIF_REGLIST_END(4);
    q[77] = GS_REGS_FLAT;
    q[78] = GS_PRIM_LINE | GS_PRIM_ANTIALIAS | GS_PRIM_UV;
    q[79] = 0x80000000UL;
    q[80] = (STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
    q[81] = (STRIPS_LEFT - 8) | ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);

    q = (unsigned long *)fs_aa_resample_packet;
    q[0] = GIF_AD_PRIM(3, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_UV);
    q[1] = GIF_REGS_AD3;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GS_TEX1_SMOOTH_ONE_LEVEL;
    q[5] = GS_REG_TEX1;
    q[6] = DRAWN_PICTURE_TEX0;
    q[7] = GS_REG_TEX0;
    q[8] = GIF_REGLIST_END_TIMES(4, STRIPS);
    q[9] = GS_REGS_TEXTURED_CORNERS;
    {
        unsigned long *p = q + 10;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = i * FA->display_width;
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
            *p++ = (i + 1) * FA->display_width | (416 << 20);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);
        }
    }

    q = (unsigned long *)fs_aa_draw_packet;
    q[0] = GIF_AD_PRIM(4, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_UV);
    q[1] = GIF_REGS_AD4;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GS_CLAMP_EDGE;
    q[5] = GS_REG_CLAMP;
    q[6] = GS_TEX1_SMOOTH_ONE_LEVEL;
    q[7] = GS_REG_TEX1;
    q[8] = DRAWN_PICTURE_TEX0;
    q[9] = GS_REG_TEX0;
    q[10] = GIF_REGLIST_END_TIMES(4, STRIPS);
    q[11] = GS_REGS_TEXTURED_CORNERS;
    {
        unsigned long *p = q + 12;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = i * STRIP_WIDTH;
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT) | ((long)(GS_CENTRE - FA->display_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIP_WIDTH) | ((long)FA->display_height << 20);
            *p++ =
                (i * STRIP_WIDTH + STRIPS_LEFT + STRIP_WIDTH) | ((long)(FA->display_height * 8 + GS_CENTRE - 16) << 16);
        }
    }

    q = (unsigned long *)fs_aa_clear_packet;
    q[0] = GIF_AD(1);
    q[1] = GIF_REGS_AD;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GIF_REGLIST_END(2);
    q[5] = GS_REGS_COLOUR;
    q[6] = GS_PRIM_SPRITE | GS_PRIM_UV;
    q[7] = 0x80008000UL;
    q[8] = GIF_REGLIST_END_TIMES(2, STRIPS);
    q[9] = GS_REGS_CORNERS;
    {
        unsigned long *p = q + 10;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->display_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->display_height * 8 + GS_CENTRE - 8) << 16);
        }
    }

    q = (unsigned long *)first_clear_packet;
    {
        unsigned long *p = q + 8;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->display_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->display_height * 8 + GS_CENTRE - 8) << 16);
        }
    }

    q = (unsigned long *)second_clear_packet;
    {
        unsigned long *p = q + 8;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);
        }
    }
}

extern long background_rgbaq NOT_SDA;

/* Sets the colour behind everything, each part up to 255. */
void SetBackgroundColor(int red, int green, int blue) {
    background_rgbaq = (long)red | ((long)green << 8) | ((long)blue << 16) | (128L << 24);
}

/* Tells the GS which picture the TV shows. */
void PutDispBuffer(void) {
    sce_gs_put_disp_env(active_fs_aa_buffer);
}

extern int *g_render_packet_cursor MACRO_ADDR;

/* Draws in the large picture from here on: through the packet, or at once when there is no packet. */
void PutDrawBufferLarge(void) {
    if (g_render_packet_cursor != 0) {
        g_render_packet_cursor[0] = DMA_REF(9);
        g_render_packet_cursor[1] = (int)&((DisplayBuffers *)active_fs_aa_buffer)->draw_tag & PHYSICAL_ADDRESS;
        g_render_packet_cursor[2] = 0;
        g_render_packet_cursor[3] = VIF_DIRECT(9);
        g_render_packet_cursor += 4;
    } else {
        sceGsPutDrawEnv(&((DisplayBuffers *)active_fs_aa_buffer)->draw_tag);
    }
}

/* Clears the large picture. */
void clear_large_picture(void) {
    if (g_render_packet_cursor != 0) {
        g_render_packet_cursor[0] = DMA_REF(21);
        g_render_packet_cursor[1] = (int)fs_aa_clear_packet;
        g_render_packet_cursor[2] = 0;
        g_render_packet_cursor[3] = VIF_DIRECT(21);
        g_render_packet_cursor += 4;
    }
}

/* Draws in the small picture from here on. */
void PutDrawBufferSmall(void) {
    g_render_packet_cursor[0] = DMA_REF(9);
    g_render_packet_cursor[1] = (int)&((DisplayBuffers *)active_fs_aa_buffer)->storage_tag & PHYSICAL_ADDRESS;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(9);
    g_render_packet_cursor += 4;
}

extern long capture_texture_tex0 MACRO_ADDR;

/* From here on everything is drawn in a picture of its own, which can be a texture after that (capture_texture_tex0).
   It is black at first, and (1 << width_log2) by (1 << height_log2) pixels large. PutDrawBufferLarge goes back. */
void setup_render_target(int width_log2, int height_log2, int address) {
    int width_units;
    long *tag;
    unsigned long *registers;
    long *clear;

    width_units = width_log2 - 6;
    if (width_units <= 0) {
        width_units = 1;
    }
    fs_aa_buffer.target_page = address >> 13;
    fs_aa_buffer.target_width = 1 << width_log2;
    fs_aa_buffer.target_height = 1 << height_log2;
    capture_texture_tex0 = (unsigned long)(address >> 8) | ((unsigned long)(1 << width_units) << 14) |
                           GS_TEX0_PIXELS(GS_PIXELS_32) | ((unsigned long)width_log2 << 26) |
                           ((unsigned long)height_log2 << 30) | GS_TEX0_HAS_ALPHA;
    FastMemZero16(g_render_packet_cursor, 240);
    g_render_packet_cursor[0] = DMA_CNT(14);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(14);
    g_render_packet_cursor += 4;
    tag = (long *)g_render_packet_cursor;
    tag[0] = GIF_AD(8);
    tag[1] = GIF_REGS_AD;
    g_render_packet_cursor += 4;
    registers = (unsigned long *)g_render_packet_cursor;
    sce_gs_set_def_draw_env(registers, fs_aa_buffer.target_pixels, fs_aa_buffer.target_width,
                            fs_aa_buffer.target_height, 3, 0);
    ((GsFrame *)registers)->FBP = fs_aa_buffer.target_page;
    registers[2] = fs_aa_buffer.depth_page | ((unsigned long)(fs_aa_buffer.depth_pixels & 0xF) << 24);
    g_render_packet_cursor += 32;
    clear = (long *)g_render_packet_cursor;
    clear[0] = GIF_AD(1);
    clear[1] = GIF_REGS_AD;
    clear[2] = GS_TEST_ALPHA_ALWAYS | GS_DEPTH_ALWAYS;
    clear[3] = GS_REG_TEST;
    clear[4] = GIF_REGLIST_END(4);
    clear[5] = GS_REGS_FLAT;
    clear[6] = GS_PRIM_SPRITE | GS_PRIM_UV;
    clear[7] = 0;
    clear[8] =
        (long)(GS_CENTRE - fs_aa_buffer.target_width * 8) | ((long)(GS_CENTRE - fs_aa_buffer.target_height * 8) << 16);
    clear[9] = (long)(fs_aa_buffer.target_width * 8 + GS_CENTRE) |
               ((long)(fs_aa_buffer.target_height * 8 + GS_CENTRE - 16) << 16);
    g_render_packet_cursor += 20;
}

/* the next function starts at a multiple of 8 */
__asm__(".section .text\n\tnop\n");

/* Draws the small picture back into the large one, which makes it less sharp. */
void AA_BlurPass(void) {
    g_render_packet_cursor[0] = DMA_REF(38);
    g_render_packet_cursor[1] = (int)fs_aa_draw_packet;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(38);
    g_render_packet_cursor += 4;
}

/* Makes the small picture from the large one. */
void make_small_picture(void) {
    g_render_packet_cursor[0] = DMA_REF(41);
    g_render_packet_cursor[1] = (int)fs_aa_transfer_packet;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(41);
    g_render_packet_cursor += 4;
}

/* Sets the alpha of an area in the middle of the picture to 128; its colours stay (GS_BLEND_KEEP). It is drawn in
   strips of 32 pixels. KEPT: zero and step are variables.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/fun_001fb740.c, FUN_001fb740.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/fun_001fb740.c, FUN_001fb740. */
void draw_centered_capture_background(int width, int height) {
    int *tag;
    long *q;
    long *corner;
    int strips;
    int i;
    int zero;
    int step;
    int left;
    int right;
    long top;
    long bottom;

    strips = width / 32;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_KEEP | GS_BLEND_FIXED(128));
    g_render_packet_cursor[0] = DMA_CNT(strips + 5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(strips + 5);
    tag = g_render_packet_cursor;
    q = (long *)(tag + 4);
    g_render_packet_cursor = tag + 4;
    zero = 0;
    q[zero] = GIF_AD(1);
    q[1] = GIF_REGS_AD;
    q[2] = GS_TEST_ALPHA_ALWAYS | GS_FAIL_DEPTH | GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GIF_REGLIST(2);
    q[5] = GS_REGS_COLOUR;
    q[6] = GS_PRIM_SPRITE | GS_PRIM_BLEND | GS_PRIM_UV;
    q[7] = 0x80008080L;
    q[8] = (long)(strips | 0x8000) | (2L << 60) | (1L << 58);
    q[9] = GS_REGS_CORNERS;
    i = zero;
    if (strips > zero) {
        top = (long)(GS_CENTRE - height * 8) << 16;
        left = GS_CENTRE + -(width * 8);
        corner = (long *)((char *)tag + 96);
        right = GS_CENTRE + STRIP_WIDTH + -(width * 8);
        bottom = (long)(height * 8 + GS_CENTRE - 16) << 16;
        do {
            step = STRIP_WIDTH;
            *corner++ = left | top;
            *corner++ = right | bottom;
            right += step;
            left += step;
            i++;
        } while (i < strips);
    }
    g_render_packet_cursor = g_render_packet_cursor + (strips * 4 + 20);
}

/* Draws a rectangle of one colour in a picture of width by height pixels, with the alpha of the pixels that are
   there. KEPT: the sums are variables. */
void draw_framebuffer_rect(int x0, int y0, int x1, int y1, int width, int height, unsigned int rgba) {
    long *q;
    int left, top, right, bottom;
    int half_width, half_height;

    vu1_add_vif_code(VIF_FLUSHA);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED);
    left = (x0 << 4) + GS_CENTRE;
    top = (y0 << 4) + GS_CENTRE;
    right = (x1 << 4) + GS_CENTRE;
    bottom = (y1 << 4) + GS_CENTRE;
    half_width = width << 3;
    half_height = height << 3;
    g_render_packet_cursor[0] = DMA_CNT(6);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(6);
    g_render_packet_cursor += 4;
    q = (long *)g_render_packet_cursor;
    q[0] = GIF_AD(1);
    q[1] = GIF_REGS_AD;
    q[2] = GS_TEST_ALPHA_ALWAYS | GS_FAIL_COLOUR | GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GIF_REGLIST(2);
    q[5] = GS_REGS_COLOUR;
    q[6] = GS_PRIM_SPRITE | GS_PRIM_UV;
    q[7] = rgba;
    q[8] = GIF_REGLIST_END(2);
    q[9] = GS_REGS_CORNERS;
    {
        long right_at = right - half_width;
        long left_at = left - half_width;
        long top_at = top - half_height;
        long bottom_at = bottom - half_height;

        q[10] = left_at | (top_at << 16);
        q[11] = right_at | (bottom_at << 16);
    }
    g_render_packet_cursor += 24;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    vu1_add_vif_code(VIF_FLUSHA);
}

LINKER_REMNANT("asm/remnants/text", func_001FBC78);
