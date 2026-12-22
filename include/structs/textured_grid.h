#ifndef STRUCTS_TEXTURED_GRID_H
#define STRUCTS_TEXTURED_GRID_H

#include "common.h"

/* A grid with an animated texture, such as a force field. */
typedef struct TexturedGrid {
    u8 pad00[28];
    u8 *packet; /* 0x1C gets the texture for this frame */
    f32 fog_near; /* 0x20 its own fog, unless GRID_FOG_OF_LEVEL is set */
    f32 fog_far; /* 0x24 */
    f32 fog_near_intensity; /* 0x28 */
    f32 fog_far_intensity; /* 0x2C */
    u8 fog_color[3]; /* 0x30 red, green, blue */
    u8 frame_ticks; /* 0x33 how long each picture stays */
    u8 pad34[8];
    u16 first_frame; /* 0x3C row of l02_interpolated_frame_source_index_table */
    u8 frame_count; /* 0x3E */
    u8 alpha; /* 0x3F */
} TexturedGrid;

/* textured_grid_fog_source_mode, and textured_grid_view_settings_mode of Gaspar */
#define GRID_FOG_OF_LEVEL 1 /* else the grid has its own */

#endif /* STRUCTS_TEXTURED_GRID_H */
