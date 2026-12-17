#ifndef STRUCTS_GS_PACKET_H
#define STRUCTS_GS_PACKET_H

/*
 * Draw packets for the GS, built by hand: a DMA tag with a VIF code in it (four words), a GIF tag with the list of
 * registers, and then one 64-bit value for each register. Our names; the numbers are the hardware's.
 */

#define DMA_CNT(quadwords) (0x10000000 | (quadwords)) /* DMA tag: send the quadwords that follow */
#define DMA_REF(quadwords) (0x30000000 | (quadwords)) /* DMA tag: send the quadwords at the address in the next word */
#define DMA_NEXT 0x20000000 /* DMA tag: go on at the address in the next word */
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

/* The registers that VU1_addGSregister sets. */
#define GS_REG_RGBAQ 0x01 /* colour and alpha */
#define GS_REG_TEX0 0x06
#define GS_REG_TEX0_2 0x07
#define GS_REG_CLAMP 0x08
#define GS_REG_TEX1 0x14
#define GS_REG_FOGCOL 0x3D
#define GS_REG_ALPHA 0x42
#define GS_REG_TEST 0x47
#define GS_REG_FBA 0x4A
#define GS_REG_FRAME 0x4C
#define GS_REG_ZBUF 0x4E

/* GS_REG_CLAMP: what a texture does past its edges. */
#define GS_CLAMP_REPEAT 0
#define GS_CLAMP_EDGE 5
/* GS_REG_TEX1: linear filter, with smaller copies of the texture from far away. */
#define GS_TEX1_SMOOTH 0xFF9000000260L

/* GS_REG_ALPHA: how a pixel mixes with the one behind it. GS_BLEND_FIXED gives the amount for the *_FIXED
   ones; 128 is all of it. */
#define GS_BLEND_MIX 0x44L
#define GS_BLEND_ADD 0x48L
#define GS_BLEND_SUBTRACT 0x42L
#define GS_BLEND_MIX_FIXED 0x64L
#define GS_BLEND_ADD_FIXED 0x68L
#define GS_BLEND_SUBTRACT_FIXED 0x62L
#define GS_BLEND_FIXED(n) ((long)(n) << 32)

/* GS_REG_TEST: which pixels are drawn. GS_TEST_ALPHA takes those with an alpha of at least n, GS_TEST_NO_ALPHA none;
   the GS_FAIL_* say what the others still change. */
#define GS_TEST_ALPHA(n) (0xB | (n) << 4)
#define GS_TEST_NO_ALPHA(n) (0x1 | (n) << 4)
#define GS_FAIL_COLOUR_AND_ALPHA 0x1000
#define GS_FAIL_COLOUR 0x3000
#define GS_DEPTH_OFF 0x20000
#define GS_DEPTH_ALWAYS 0x30000
#define GS_DEPTH_CLOSER 0x50000

/* GS_REG_ZBUF: the depth buffer at an address, with 24 bits for each point. */
#define GS_ZBUF_24(address) (GS_DEPTH_24_BITS | ((address) >> 13))
#define GS_DEPTH_24_BITS 0x1000000
#define GS_DEPTH_NOT_WRITTEN 0x100000000L

/* A place on the screen as the GS wants it, from one in 16ths of a pixel. The file that uses them declares
   int g_screen_extent[]. */
#define SCREEN_X(x) ((x) + g_screen_extent[4] - 8)
#define SCREEN_Y(y) ((y) + g_screen_extent[5] - 8)

#endif /* STRUCTS_GS_PACKET_H */
