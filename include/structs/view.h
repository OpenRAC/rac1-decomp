#ifndef STRUCTS_VIEW_H
#define STRUCTS_VIEW_H

#include "common.h"

/* How the 3D view is drawn (view_context, and render_view_params in the levels). UpdateViewContext works out all that
   does not depend on the camera. */
typedef struct ViewParams {
    s32 packet[4]; /* 0x000 */
    s32 packets[9][4]; /* 0x010 */
    f32 near_clip; /* 0x0A0 in 1/1024, as all distances here */
    f32 far_clip;
    f32 guard_x; /* 0x0A8 how much wider the picture may get before a triangle is cut */
    f32 guard_y;
    f32 tan_half_fov; /* 0x0B0 */
    f32 tan_half_fov_y;
    f32 edge_length_x; /* 0x0B8 1 / cosine of half the angle */
    f32 edge_length_y;
    f32 projection[4][4]; /* 0x0C0 to the screen, w has the fog */
    f32 projection_no_fog[4][4]; /* 0x100 */
    f32 clip_projection[4][4]; /* 0x140 the area that may be drawn, guard_x times the picture, goes from -1 to 1 */
    f32 inverse_scale[4]; /* 0x180 1 / scale */
    f32 scale[4]; /* 0x190 from what clip_projection gives to pixels */
    f32 offset[4]; /* 0x1A0 */
    f32 inverse_projection[4]; /* 0x1B0 */
    f32 viewport_guard[4]; /* 0x1C0 guard_x and guard_y, then 1 */
    f32 guard[4]; /* 0x1D0 guard_x, guard_y, then 1 divided by them */
    f32 sphere_scale[4]; /* 0x1E0 for the test if a sphere can be seen */
    f32 clip_distances[4]; /* 0x1F0 far, near */
    f32 half_width; /* 0x200 of the picture, in pixels */
    f32 half_height;
    f32 half_width_4; /* 0x208 4 times that: half the area that may be drawn */
    f32 half_height_4;
    f32 fog_scale; /* 0x210 the fog at a distance is distance / near_clip * fog_scale + fog_offset */
    f32 fog_offset;
    f32 fog_near; /* 0x218 */
    f32 fog_far;
    f32 fog_slope; /* 0x220 the fog at a distance in units is distance * fog_slope + fog_base */
    f32 fog_base;
    f32 fog_near_intensity; /* 0x228 255 is no fog */
    f32 fog_far_intensity;
    s32 fog_color[3]; /* 0x230 red, green, blue */
    s32 background[3]; /* 0x23C red, green, blue */
} ViewParams;

#endif /* STRUCTS_VIEW_H */
