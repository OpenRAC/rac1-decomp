#ifndef STRUCTS_FS_AA_H
#define STRUCTS_FS_AA_H

#include "structs/gs.h"
#include "structs/gs_packet.h"

/* The picture is drawn large and then made smaller, which makes its edges smooth ("full screen anti-aliasing"). The
   packets for that are made once. All of them draw in 16 strips from left to right. */
#define GIF_REGS_AD3 0xEEE
#define GIF_REGS_AD4 0xEEEE
#define GS_PIXELS_Z24 49
#define STRIPS 16
#define STRIP_WIDTH (32 * 16)
#define STRIPS_LEFT (GS_CENTRE - STRIPS * STRIP_WIDTH / 2)

/* For GS_REG_XYZ: a place, with the lower edge behind it. */
#define GS_XY(x, y) ((x) | ((long)(y) << 16))

#define GS_TEX1_SMOOTH_ONE_LEVEL 0x100000261UL

/* The large picture as a texture. */
#define DRAWN_PICTURE_TEX0                                                                                     \
    ((long)FA->draw_page << 5) | ((unsigned long)((FA->display_width >> 6) & 63) << 14) |                      \
        ((long)FA->draw_pixels << 20) | GS_TEX0_WIDTH_LOG2(10) | GS_TEX0_HEIGHT_LOG2(10) | GS_TEX0_HAS_ALPHA | \
        GS_TEX0_NO_SHADE

#define FA ((DisplayBuffers *)active_fs_aa_buffer)

#endif /* STRUCTS_FS_AA_H */
