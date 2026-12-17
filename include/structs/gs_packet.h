#ifndef STRUCTS_GS_PACKET_H
#define STRUCTS_GS_PACKET_H

/*
 * Draw packets for the GS, built by hand: a DMA tag with a VIF code in it (four words), a GIF tag with the list of
 * registers, and then one 64-bit value for each register. Our names; the numbers are the hardware's.
 */

#define DMA_CNT(quadwords) (0x10000000 | (quadwords)) /* DMA tag: send the quadwords that follow */
#define DMA_REF(quadwords) (0x30000000 | (quadwords)) /* DMA tag: send the quadwords at the address in the next word */
#define VIF_DIRECT(quadwords) (0x50000000 | (quadwords)) /* VIF code: give them to the GS */

/* GIF tag in REGLIST mode: count registers, once. END is for the last tag of a packet. */
#define GIF_REGLIST(count) ((long)(((unsigned long)(count) << 60) | (1UL << 58) | 1))
#define GIF_REGLIST_END(count) (GIF_REGLIST(count) | 0x8000)

/* Register lists, first register in the lowest four bits. */
#define GS_REGS_SPRITE 0x5353106L /* TEX0_1, PRIM, RGBAQ, then UV and XYZ2 for two corners */
#define GS_REGS_QUAD 0x53535353106L /* TEX0_1, PRIM, RGBAQ, then UV and XYZ2 for four corners */
#define GS_REGS_FLAT 0x4410 /* PRIM, RGBAQ, then XYZF2 for two corners */

/* PRIM register. */
#define GS_PRIM_LINE 1
#define GS_PRIM_TRIANGLE_STRIP 4
#define GS_PRIM_SPRITE 6
#define GS_PRIM_TEXTURE 0x10
#define GS_PRIM_BLEND 0x40
#define GS_PRIM_UV 0x100 /* texture places in UV, not in STQ */

/* Values of the RGBAQ, UV and XYZ registers. Places are in 16ths of a pixel. */
#define GS_GREY_WITH_ALPHA(alpha) (((long)(alpha) << 24) | 0x7F7F7F)
#define GS_UV(u, v) ((u) | ((long)(v) << 16))
#define GS_XYZ(x, y, z) ((x) | ((long)(y) << 16) | ((long)(z) << 32))

/* A place on the screen as the GS wants it, from one in 16ths of a pixel. The file that uses them declares
   int g_screen_extent[]. */
#define SCREEN_X(x) ((x) + g_screen_extent[4] - 8)
#define SCREEN_Y(y) ((y) + g_screen_extent[5] - 8)

#endif /* STRUCTS_GS_PACKET_H */
