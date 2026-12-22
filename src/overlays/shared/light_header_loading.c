/* Takes two parts of a level's data into use: the height map and the textured spheres. Starts at 0x0023FA70 (was
   lights_0023FA70.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"

extern int height_map_width MACRO_ADDR;
extern int height_map_rows MACRO_ADDR;
extern float height_map_min_height MACRO_ADDR;
extern float height_map_max_height MACRO_ADDR;
extern char *height_map_data MACRO_ADDR;

/* Reads the head of the height map: width, rows, and the heights that 255 and 0 stand for. The map itself follows, one
   byte for each unit of ground; ground_height_at reads it. */
void use_height_map(char *data) {
    height_map_width = *(int *)data;
    data += 4;
    height_map_rows = *(int *)data;
    data += 4;
    height_map_min_height = *(float *)data;
    data += 4;
    height_map_max_height = *(float *)data;
    data += 4;
    height_map_data = data;
}

/* A piece of the level with a texture that fades out far away. It has a sphere around it, and its points are in the
   file behind its texture. draw_fading_piece_packets (src/game/render/drawquad.c) draws the same kind. */
typedef struct TexturedSphere {
    Vec4f sphere; /* 0x00 centre and radius */
    f32 range; /* 0x10 from this distance on it fades out, over 16 units */
    s32 alpha; /* 0x14 0 to 255, 0: not seen; bit 31: may need to be cut (prepare_textured_sphere_draws) */
    s64 tex0; /* 0x18 */
} TexturedSphere;

/* KEPT: addresses as numbers: as pointers, and with a struct for a texture, the code changes. */
extern u32 level_textured_spheres MACRO_ADDR; /* TexturedSphere * */
extern s32 level_textured_sphere_count MACRO_ADDR;
extern u32 level_textured_sphere_textures MACRO_ADDR; /* a list of addresses of textures */

/* The place of texture N in the list, and in a texture the place of its pixels. */
#define TEXTURE_ENTRY(n) (*(u32 *)(level_textured_sphere_textures + (n) * 4))
#define TEXTURE_PIXELS(texture) (*(u32 *)((texture) + 4))

/* Reads the textured spheres: their number, 16 bytes further the spheres, and then a list with one texture for
   each. The file has offsets from the start of that list, which become addresses.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_0023f0d8.c, FUN_L00_0023f120. */
void use_textured_spheres(s32 *data) {
    s32 i, j;
    s32 count;
    count = *data;
    data += 4;
    level_textured_spheres = (u32)data;
    data = (s32 *)((u8 *)data + count * sizeof(TexturedSphere));
    level_textured_sphere_count = count;
    level_textured_sphere_textures = (u32)data;
    for (i = 0; i < level_textured_sphere_count; i++) {
        TEXTURE_ENTRY(i) += level_textured_sphere_textures;
    }
    for (j = 0; j < level_textured_sphere_count; j++) {
        TEXTURE_PIXELS(TEXTURE_ENTRY(j)) += level_textured_sphere_textures;
    }
}
