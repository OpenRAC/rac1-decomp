/* The sky of Gaspar (level 9) and the moving surface of the liquid that lies over the level at height 25.
   Starts at 0x0021E3E8 (was drawquad_0021E3E8.c). */
#include "common.h"
#include "include_asm.h"
#include "game/render/draw.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "asm_functions/level_01.h"
#include "enums/level.h"
#include "game/render/vuchain.h"
#include "asm_functions/level_02.h"
#include "asm_functions/level_09.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "structs/gs_packet.h"
#include "structs/vector.h"

LINKER_REMNANT("asm/overlays", func_L09_0021E3E8);
/* A row of the table of the level's effect textures: which colours to send for it */
typedef struct EffectTextureRow {
    u8 pad_00[8];
    u16 pixels; /* 0x8 place in gaspar_effect_texture_data_base, in quadwords */
    u16 palette; /* 0xA */
    u8 pad_0C[4];
} EffectTextureRow;

extern int *l09_packet MACRO_ADDR;
extern char gaspar_effect_textures[];
/* KEPT: a cast on bytes; an array of rows gives other code. */
#define EFFECT_TEXTURE_ROWS ((EffectTextureRow *)gaspar_effect_textures)
extern long level09_strip_texture_transfer_packet[];
extern char *gaspar_effect_texture_data_base MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;

#define LIQUID_TEXTURE_SIZE 64
#define LIQUID_TEXTURE_BYTES (LIQUID_TEXTURE_SIZE * LIQUID_TEXTURE_SIZE * 4)
/* TEX0 for the mixed texture at an address: 64 by 64, 24 bits */
#define LIQUID_TEX0(address) ((long)((address) >> 8) | 0x18100000 | (0xB000L << 19))

/* Selects the texture of the liquid. Between frame `now` and frame `next` of its animation it mixes the two, `part` of
   the way, into a 64x64 texture and sends that to the GS; when both are the same it uses the texture as it is. */
void queue_level09_strip_texture_packets(int now, int next, float part) {
    if (now == next) {
        int *packet;
        long *regs;

        l09_packet[0] = DMA_CNT(2);
        l09_packet[1] = 0;
        l09_packet[2] = 0;
        l09_packet[3] = VIF_DIRECT(2);
        packet = l09_packet;
        l09_packet = packet + 4;
        regs = (long *)(packet + 4);
        regs[0] = 0x1000000000008001L; /* GIF tag: one register, with its number */
        regs[1] = 0xEEEEEEE;
        regs[2] = GetEffectTex(next);
        regs[3] = GS_REG_TEX0;
        l09_packet = packet + 12;
    } else {
        int *packet;
        long *regs;
        int now_palette = EFFECT_TEXTURE_ROWS[now].palette;
        int now_pixels = EFFECT_TEXTURE_ROWS[now].pixels;
        int next_palette = EFFECT_TEXTURE_ROWS[next].palette;
        int next_pixels = EFFECT_TEXTURE_ROWS[next].pixels;

        level09_strip_texture_transfer_packet[0] = 0x0800000000000400L; /* GIF tag: 1024 quadwords of a picture */
        level09_strip_texture_transfer_packet[1] = 0;
        vu0_lerp_vertex_table_pairs(
            &level09_strip_texture_transfer_packet[2], gaspar_effect_texture_data_base + (now_pixels << 4),
            gaspar_effect_texture_data_base + (now_palette << 4), gaspar_effect_texture_data_base + (next_pixels << 4),
            gaspar_effect_texture_data_base + (next_palette << 4), LIQUID_TEXTURE_SIZE * LIQUID_TEXTURE_SIZE, part);
        l09_packet[0] = DMA_CNT(6);
        l09_packet[1] = 0;
        l09_packet[2] = 0;
        l09_packet[3] = VIF_DIRECT(6);
        packet = l09_packet;
        l09_packet = packet + 4;
        regs = (long *)(packet + 4);
        regs[0] = 0x5000000000008001L; /* GIF tag: five registers, each with its number */
        regs[1] = 0xEEEEEEE;
        regs[2] = LIQUID_TEX0(g_gs_texture_allocation_cursor);
        regs[3] = GS_REG_TEX0;
        regs[4] = (long)(g_gs_texture_allocation_cursor >> 8) << 32 | 0x1000000000000L;
        regs[5] = GS_REG_BITBLTBUF;
        regs[6] = 0;
        regs[7] = GS_REG_TRXPOS;
        regs[8] = LIQUID_TEXTURE_SIZE | (long)LIQUID_TEXTURE_SIZE << 32;
        regs[9] = GS_REG_TRXREG;
        regs[10] = 0;
        regs[11] = GS_REG_TRXDIR;
        l09_packet = packet + 28;
        l09_packet[0] = DMA_REF(1025);
        l09_packet[1] = (int)level09_strip_texture_transfer_packet;
        l09_packet[2] = 0;
        l09_packet[3] = VIF_DIRECT(1025);
        l09_packet += 4;
        l09_packet[0] = DMA_CNT(2);
        l09_packet[1] = 0;
        l09_packet[2] = 0;
        l09_packet[3] = VIF_DIRECT(2);
        l09_packet += 4;
        packet = l09_packet;
        regs = (long *)packet;
        regs[0] = 0x1000000000008001L;
        regs[1] = 14;
        regs[2] = 0;
        regs[3] = GS_REG_TEXFLUSH;
        l09_packet = packet + 8;
        VU1_addGSregister(GS_REG_TEX0_2, LIQUID_TEX0(g_gs_texture_allocation_cursor));
        g_gs_texture_allocation_cursor += LIQUID_TEXTURE_BYTES;
    }
}

extern char level09_scrolling_strip_gs_setup_packet[];
extern int gaspar_frame_count MACRO_ADDR;

/* A piece of the surface of the liquid: up to 15 strips of triangles */
typedef struct LiquidPiece {
    Vec4f bounds; /* 0x00 a sphere about it */
    s32 vertices; /* 0x10 address, 12 bytes for each */
    s32 texture_places; /* 0x14 address, 8 bytes for each */
    s32 pad_18;
    s32 strip_count; /* 0x1C */
    s16 first[16]; /* 0x20 the first vertex of each strip, and of the one that would come after the last */
} LiquidPiece;

/* Draws the liquid: `count` pieces, those outside the view left out. Two layers of the texture move over each other,
   the second at twice the speed. The vertex colours are a fixed pattern of 16 shades. */
void draw_level09_scrolling_textured_strips(void *pieces, float part, int count, long now, long next) {
    int i;
    int j;
    int k;
    int *colors;
    int visible;
    float scroll_1;
    float scroll_2;
    queue_level09_strip_texture_packets(now, next, part);
    l09_packet[0] = DMA_REF(9);
    l09_packet[1] = (int)level09_scrolling_strip_gs_setup_packet;
    l09_packet[2] = 0;
    l09_packet[3] = VIF_DIRECT(9);
    l09_packet += 4;
    queue_strip_vu_state();
    scroll_1 = 1.0f - (float)(gaspar_frame_count & 0x7FF) * (1.0f / 2048.0f);
    scroll_2 = scroll_1 + scroll_1 + 0.5f;
    /* In the scratchpad: the colours, and at 4096 and 8192 the places on the texture for the two layers */
    colors = (int *)SCRATCHPAD;
    for (i = 0; i < 256; i++) {
        colors[i] = ((i * 137) & 0xF) * 0x20200 + 0x80787070;
    }
    for (i = 0; i < count; i++) {
        LiquidPiece *piece = (LiquidPiece *)pieces + i;
        visible = FastBSphereCheck(piece, 256.0f);
        if (visible == -1) {
            continue;
        }
        for (j = 0; j < piece->strip_count; j++) {
            int vertex_count;
            float *source;
            float *places_1 = (float *)(SCRATCHPAD + 4096);
            float *places_2 = (float *)(SCRATCHPAD + 8192);
            vertex_count = piece->first[j + 1] - piece->first[j];
            source = (float *)(piece->texture_places + piece->first[j] * 8);
            for (k = 0; k < vertex_count; k++) {
                float u = *source++;
                *places_2++ = u;
                *places_1++ = u;
                *places_1++ = *source + scroll_1;
                *places_2++ = *source++ + scroll_2;
            }
            emit_textured_strip_packet(vertex_count, piece->vertices + piece->first[j] * 12, SCRATCHPAD,
                                       SCRATCHPAD + 4096, SCRATCHPAD + 8192, visible == 0);
        }
    }
}

extern int g_current_level_index MACRO_ADDR;

extern int depth_buffer_address MACRO_ADDR;
/* Draws the sky of Gaspar: its shells, one of which turns. For another level number it draws a sky that stands still,
   which cannot happen here. Then it sets the depth and alpha tests for what comes after the sky. */
void l09_draw_level_sky(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_GASPAR) {
        draw_sky_shells_with_modulo_25000_rotation();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
