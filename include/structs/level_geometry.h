#ifndef STRUCTS_LEVEL_GEOMETRY_H
#define STRUCTS_LEVEL_GEOMETRY_H

#include "common.h"
#include "structs/records.h"

/*
 * The parts of a level that do not move. "Tfrags" are the ground and the walls, cut in pieces. "Ties" are objects that
 * stand in many places, with light worked out beforehand for each. "Shrubs" are small ones with one colour each, that
 * turn into a flat picture far away.
 *
 * point_lights holds up to four numbers of point lights, 4 bits each; 0xF is an empty place.
 */
#define NO_POINT_LIGHTS 0xFFFF

/* An occlusion number that is seen from everywhere. */
#define OCCLUSION_ALWAYS_VISIBLE 0x7F80

/* A place where a tie stands. */
typedef struct TieInstance {
    f32 center[3]; /* 0x00 sphere around it */
    f32 radius;
    struct TieMatrix *matrix; /* 0x10 */
    f32 draw_distance; /* 0x14 */
    u16 occlusion; /* 0x18 */
    u8 class_slot; /* 0x1A index in object_render_classes */
    u8 light_changed; /* 0x1B its last point light went out: work out the light again */
    u16 dir_lights; /* 0x1C */
    u16 point_lights; /* 0x1E */
} TieInstance;

/* A row of a matrix, with a number of its own in the fourth place. */
typedef struct MatrixRow {
    f32 v[3];
    f32 w;
} __attribute__((aligned(16))) MatrixRow;

typedef struct MatrixRowInt {
    f32 v[3];
    s32 w;
} __attribute__((aligned(16))) MatrixRowInt;

typedef struct TieMatrix {
    MatrixRow axes[3]; /* w: 1 / the length of the axis */
    MatrixRow pos; /* w: the size of one unit of its corners */
    u8 pad40[256];
    u8 colors[128]; /* 0x140 */
} TieMatrix;

/* A place where a shrub stands. */
typedef struct ShrubInstance {
    f32 center[3]; /* 0x00 sphere around it */
    f32 radius;
    f32 draw_distance; /* 0x10 */
    u8 pad14[3];
    u8 flat_distance; /* 0x17 from here on it is a flat picture */
    s16 index; /* 0x18 */
    u8 class_slot; /* 0x1A index in shrub_render_classes */
    u8 light_changed; /* 0x1B */
    u16 dir_lights; /* 0x1C */
    u16 point_lights; /* 0x1E */
} ShrubInstance;

typedef struct ShrubMatrix {
    MatrixRowInt x_axis; /* w: its colour, 0x80BBGGRR */
    MatrixRowInt y_axis; /* 0x10 w: the mean colour of the light on it */
    MatrixRowInt z_axis; /* 0x20 w: its width and height, 1.0 is 0x1000 */
    MatrixRow pos; /* 0x30 w: the size of one unit of its corners */
} ShrubMatrix;

/* A part of the model of a shrub. The registers of its textures (ShrubTextureRegisters) come after `size` rows. */
typedef struct ShrubPartHeader {
    s32 texture_count;
    s32 size;
} ShrubPartHeader;

typedef struct ShrubPart {
    u8 pad00[16];
    ShrubPartHeader header; /* 0x10 */
} ShrubPart;

typedef struct ShrubPartReference {
    ShrubPart *part;
    s32 size; /* 0x04 in bytes; not read */
} ShrubPartReference;

typedef struct ShrubClass {
    f32 center[3]; /* 0x00 sphere around it */
    f32 radius;
    f32 scale; /* 0x10 */
    u8 pad14[2];
    u16 instance_count; /* 0x16 */
    ShrubInstance *first_instance; /* 0x18 */
    f32 *flat_picture; /* 0x1C starts with its distance; 0 none */
    f32 unit; /* 0x20 the size of one unit of its corners */
    u8 pad24[2];
    u16 class_slot; /* 0x26 */
    s16 part_count; /* 0x28 */
    u8 pad2A[2];
    s32 normals; /* 0x2C 24 directions of 4 s16, 0x7FFF is 1; an offset until the class is registered */
    u8 pad30[16];
    ShrubPartReference parts[1]; /* 0x40 */
} ShrubClass;

/* A piece of the ground. */
typedef struct TfragRecord {
    u8 pad00[53];
    u8 light_changed; /* 0x35 */
    u16 point_lights; /* 0x36 */
    u8 pad38[2];
    s16 occlusion; /* 0x3A */
    u8 pad3C;
    u8 occlusion_id; /* 0x3D its row in the occlusion part of the level must have the same number */
    u8 pad3E[2];
} TfragRecord;

/* How the ties and the shrubs are in the file of a level. After the matrix of a tie come its colours and its
   directional lights; after that of a shrub its colour and the same. */
typedef struct LevelTieRecord {
    s32 class_id;
    s32 draw_distance;
    s32 pad_08; /* 0x08: 0 in the files */
    s32 occlusion;
    f32 matrix[4][4]; /* 0x10 */
} LevelTieRecord;

typedef struct LevelShrubRecord {
    s32 class_id;
    f32 draw_distance;
    s32 pad_08[2]; /* 0x08: 0 in the files */
    f32 matrix[4][4]; /* 0x10 */
} LevelShrubRecord;

#endif /* STRUCTS_LEVEL_GEOMETRY_H */
