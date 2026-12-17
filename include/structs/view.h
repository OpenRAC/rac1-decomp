#ifndef STRUCTS_VIEW_H
#define STRUCTS_VIEW_H

#include "common.h"

/* How the 3D view is drawn (view_context, and render_view_params in the levels). */
typedef struct ViewParams {
    u8 pad000[176];
    f32 tan_half_fov; /* 0x0B0 */
    u8 pad0B4[220];
    f32 scale[2]; /* 0x190 from the view to a quarter of a pixel */
    u8 pad198[104];
    f32 half_width; /* 0x200 of the picture, in pixels */
    f32 half_height;
    f32 half_width_4; /* 0x208 the same in quarters of a pixel */
    f32 half_height_4;
    u8 pad210[8];
    f32 fog_near; /* 0x218 */
    f32 fog_far;
    u8 pad220[8];
    f32 fog_near_intensity; /* 0x228 255 is no fog */
    f32 fog_far_intensity;
    u8 pad230[12];
    s32 background[3]; /* 0x23C red, green, blue */
} ViewParams;

#endif /* STRUCTS_VIEW_H */
