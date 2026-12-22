/* Pictures on the screen, for the puzzle of the Trespasser and other drawings that are not in the world.
   Starts at 0x0020BF88 (was draw_0020BF88.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/gs_packet.h"

extern int *l02_packet MACRO_ADDR; /* where the next packet goes */
extern char textured_quad_packet_header_template[]; /* a GIF tag: CLAMP, TEX0, PRIM, then the four corners */

/* Draws a textured quad with four corners: `xyz` values for the GS (GS_XYZ), `uv` places on the texture (GS_UV) and a
   colour for each. With `clamp` the texture stops at its edges, else it repeats. */
void draw_screen_quad(long *xyz, int *uv, int *colors, long tex0, int clamp) {
    int *tag;
    long *regs;
    long last_xyz;
    l02_packet[0] = DMA_CNT(9);
    l02_packet[1] = 0;
    l02_packet[2] = 0;
    l02_packet[3] = VIF_DIRECT(9);
    tag = l02_packet;
    l02_packet = tag + 4;
    qcopy(tag + 4, textured_quad_packet_header_template);
    regs = (long *)(tag + 8);
    l02_packet = (int *)regs;
    if (clamp != 0) {
        regs[0] = GS_CLAMP_EDGE;
    } else {
        regs[0] = GS_CLAMP_REPEAT;
    }
    regs[1] = tex0;
    regs[2] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    regs[3] = colors[0];
    regs[4] = uv[0];
    regs[5] = xyz[0];
    regs[6] = colors[1];
    regs[7] = uv[1];
    regs[8] = xyz[1];
    regs[9] = colors[2];
    regs[10] = uv[2];
    regs[11] = xyz[2];
    regs[12] = colors[3];
    regs[13] = uv[3];
    last_xyz = xyz[3];
    regs[15] = 0;
    regs[14] = last_xyz;
    l02_packet = l02_packet + 32;
}

/* write_spr_dma_channel(from, to, quadwords): starts a copy into the scratchpad with the DMA channel for that, and does
   not wait for the end of it. */
ASM_FUNC("asm/overlays", func_L02_002100E8);
