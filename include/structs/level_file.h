#ifndef STRUCTS_LEVEL_FILE_H
#define STRUCTS_LEVEL_FILE_H

#include "common.h"

/*
 * The two large files of a level (docs/game/system.md, "Loading a level"). src/overlays/shared/level_gameplay_loading.c
 * reads both.
 *
 * The core file has what the level is made of: textures, models, collision and the sky. LevelIndex says where all of it
 * is. The gameplay file has what stands in the level: the mobys, the places of ties and shrubs, paths, boxes, lights
 * and texts. It starts with a GameplayFile.
 */

/* The index of the core file. An offset is from the start of the index when it goes to one of its lists, and from the
   start of the unpacked core data (LevelMemory.assets) when the comment says "data". */
typedef struct LevelIndex {
    s32 image_count; /* 0x00 pictures that stay in the memory of the GS */
    s32 images;
    s32 tfrags; /* 0x08 data */
    s32 occlusion; /* 0x0C data; 0: none */
    s32 sky; /* 0x10 data; 0: none */
    s32 collision; /* 0x14 data */
    s32 moby_class_count; /* 0x18 */
    s32 moby_classes; /* LevelClassRow */
    s32 tie_class_count; /* 0x20 */
    s32 tie_classes; /* LevelClassRow */
    s32 shrub_class_count; /* 0x28 */
    s32 shrub_classes; /* LevelShrubClassRow */
    s32 tfrag_texture_count; /* 0x30 */
    s32 tfrag_textures; /* LevelTextureRow, as the next three */
    s32 moby_texture_count; /* 0x38 */
    s32 moby_textures;
    s32 tie_texture_count; /* 0x40 */
    s32 tie_textures;
    s32 shrub_texture_count; /* 0x48 */
    s32 shrub_textures;
    s32 particle_texture_count; /* 0x50 */
    s32 particle_textures;
    s32 effect_texture_count; /* 0x58 */
    s32 effect_textures;
    s32 texture_data; /* 0x60 data: the pixels of the LevelTextureRows */
    s32 particle_texture_data; /* 0x64 data */
    s32 effect_texture_data; /* 0x68 data */
    s32 particle_definitions; /* 0x6C */
    s32 sounds; /* 0x70 SoundListRow */
    s32 unk_74; /* 0x74 data, between the textures; nothing reads it */
    s32 hero_sequences; /* 0x78 an offset in the data for each animation of the hero */
    s32 hero_sequence_data; /* 0x7C data: the first animation of the hero; nothing reads it */
    s32 swap_class_count; /* 0x80 classes that are kept packed and swapped in */
    s32 swap_classes; /* SwapClassRow */
    s32 packed_size; /* 0x88 of the core data; nothing reads it */
    s32 unpacked_size; /* 0x8C */
    s32 mirror_image; /* 0x90 places in the memory of the GS from the start of the textures on, as those below */
    s32 mirror_palette;
    s32 mirror_2_image; /* 0x98 */
    s32 mirror_2_palette;
    s32 textured_spheres; /* 0xA0 data; 0: none */
    s32 height_map; /* 0xA4 data; 0: none */
    s32 unk_A8; /* 0xA8 data; 0: none. Only Pokitaru, Gemlik and Fleet have it, and nothing reads it */
    s32 ship_image_64; /* 0xAC the ship of the hero: its texture at 64x64 */
    s32 ship_image_32; /* 0xB0 and at 32x32 */
    s32 ship_palette; /* 0xB4 */
    s32 ship_part_palette; /* 0xB8 */
    s32 pad_BC; /* 0xBC: 0 in all levels */
    s32 mirror_3_image; /* 0xC0 */
    s32 mirror_3_palette;
    s32 pad_C8[6]; /* 0xC8: 0 in all levels; the rows of the moby classes come next */
} LevelIndex;
typedef char level_index_size[(sizeof(LevelIndex) == 0xE0) ? 1 : -1];

/* Where a class of mobys or ties is. */
typedef struct LevelClassRow {
    s32 data; /* 0x00; 0: in this file there is only its number */
    s32 class_id;
    s32 pad_08[2]; /* 0x08: 0 in the files */
    u8 textures[16]; /* 0x10 which texture of the level each of its textures is */
} LevelClassRow;

typedef struct LevelShrubClassRow {
    s32 data;
    s32 class_id;
    s32 pad_08[2]; /* 0x08: 0 in the files */
    u8 textures[16]; /* 0x10 */
    u8 flat_picture[16]; /* 0x20 for register_shrub_render_class */
} LevelShrubClassRow;

/* A class that is not there from the start: the menu and the weapons swap it in. */
typedef struct SwapClassRow {
    s32 data;
    s32 class_id;
    s32 params; /* 0x08 the size of its packed data in bytes (swap_class_packed_sizes) */
    s32 pad_0C; /* 0x0C: 0 in the files */
} SwapClassRow;

/* A texture of a class. The blocks are places in the memory of the GS, from the start of the textures on. (loaders.c
   has the same as LevelTexture.) */
typedef struct LevelTextureRow {
    s32 pixels; /* 0x00 from LevelIndex.texture_data on */
    u16 width; /* 0x04 */
    u16 height;
    s16 level_count; /* 0x08 itself and its smaller copies */
    s16 palette_block;
    s16 level_blocks[2]; /* 0x0C of the second and third copy; the first is only in the main memory */
} LevelTextureRow;

/* The list at LevelIndex.sounds: one row for the sounds of the level itself, one for the numbers that its sounds
   have in the bank, then one for each moby class. */
typedef struct SoundListRow {
    s16 offset; /* from the start of the list */
    s16 count;
} SoundListRow;

/* The start of the gameplay file: the offset of each part, most of them 0 for none. A part mostly starts with a count
   and 12 bytes more (PART_HEAD_SIZE). */
typedef struct GameplayFile {
    s32 settings; /* 0x00: background and fog (3 ints each), 4 floats for the fog, death height, place and
                     turn of the ship, its path and two camera boxes (3 ints) */
    s32 directional_lights;
    s32 cameras; /* 0x08 */
    s32 sound_boxes; /* 0x0C SoundUpdater */
    s32 help_texts[8]; /* 0x10 by language */
    s32 tie_classes; /* 0x30 a count and the numbers of the classes of the ties; not read */
    s32 ties; /* 0x34 */
    s32 shrub_classes; /* 0x38 the same of the shrubs */
    s32 shrubs; /* 0x3C */
    s32 moby_classes; /* 0x40 and of the mobys */
    s32 mobys; /* 0x44 */
    s32 moby_groups; /* 0x48 lists of mobys */
    s32 shared_vars; /* 0x4C data that the variables of several mobys point to */
    s32 moby_links; /* 0x50 VarFixup: variables that hold the number of a moby */
    s32 var_table; /* 0x54 FilePart: the variables of each moby, camera and sound box, in var_data */
    s32 var_data; /* 0x58 */
    s32 var_pointers; /* 0x5C VarFixup: variables that hold an offset from the first of them */
    s32 cuboids; /* 0x60 */
    s32 spheres;
    s32 cylinders; /* 0x68 */
    s32 clip_volumes;
    s32 paths; /* 0x70 */
    s32 rails; /* 0x74 LevelRail */
    s32 circle_zone_grid; /* 0x78 */
    s32 circle_zones; /* 0x7C */
    s32 environment_zones; /* 0x80 */
    s32 camera_collision_grid; /* 0x84 */
    s32 environment_samples; /* 0x88 */
    s32 occlusion; /* 0x8C */
} GameplayFile;
typedef char gameplay_file_size[(sizeof(GameplayFile) == 0x90) ? 1 : -1];

#define PART_HEAD_SIZE 16

/* An entry of a fixup list. The list ends with one whose row is below 0. */
typedef struct VarFixup {
    s32 row; /* in the var_table */
    s32 offset; /* of the variable */
} VarFixup;

/* When a moby of the gameplay file is there, and what it drops then. 0: always. */
enum MobySpawnFlags {
    MOBY_SPAWN_UNTIL_MISSION = 0x1, /* until its mission is done; one that was killed before has half its bolts */
    /* Once its mission is done, with other bolts; half of them after it was killed in this visit. */
    MOBY_SPAWN_AFTER_MISSION = 0x2,
    MOBY_SPAWN_UNTIL_KILLED = 0x4, /* gone for good once it is killed */
    MOBY_SPAWN_ONCE_A_VISIT = 0x8, /* not again until the hero comes back to the level */
    MOBY_SPAWN_BOLT_SOURCE = 0x10 /* has a number under which its bolts are counted */
};

/* How far the 64 x 64 cells of the circle zones and of the collision for the camera reach: a list of 4096 offsets, and
   then what they point to. */
#define CELL_LIST_SIZE 0x4000

#endif /* STRUCTS_LEVEL_FILE_H */
