#ifndef STRUCTS_DISPLAY_H
#define STRUCTS_DISPLAY_H

#include "common.h"
#include "structs/gs.h"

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

#endif /* STRUCTS_DISPLAY_H */
