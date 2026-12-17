#ifndef STRUCTS_DISPLAY_H
#define STRUCTS_DISPLAY_H

#include "common.h"

/* The size of the picture (g_screen_extent). The GS draws round the point (2048, 2048), in 1/16 of a pixel. */
typedef struct ScreenExtent {
    s32 width; /* 0x00: in pixels */
    s32 height;
    s32 half_width; /* 0x08 */
    s32 half_height;
    s32 left; /* 0x10: (2048 - half_width) * 16 */
    s32 top;
    s32 right; /* 0x18: (2048 + half_width) * 16 */
    s32 bottom;
} ScreenExtent;

/* The packets that set up the frame buffers (fs_aa_buffer), and their sizes. */
typedef struct DisplayBuffers {
    u8 pad_0[336];
    s16 display_width; /* 0x150 */
    s16 display_height; /* 0x152 */
    u8 pad_154[12];
    s16 target_width; /* 0x160: of the picture in memory */
    s16 target_height; /* 0x162 */
} DisplayBuffers;

#endif /* STRUCTS_DISPLAY_H */
