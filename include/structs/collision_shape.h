#ifndef STRUCTS_COLLISION_SHAPE_H
#define STRUCTS_COLLISION_SHAPE_H

#include "common.h"
#include "structs/vector.h"

/* CollisionShape.is.type */
enum CollisionShapeType {
    /* C code takes 0 for a ball too, but the collision queries take it for SHAPE_BETWEEN_JOINTS */
    SHAPE_BALL_0 = 0,
    SHAPE_BALL_1 = 1, /* a ball at a fixed place */
    SHAPE_BALL_AT_JOINT = 2,
    SHAPE_COLUMN = 3, /* it stands: a ball at a fixed place, and how far it reaches from there */
    SHAPE_BETWEEN_JOINTS = 4 /* a capsule */
};

/* CollisionShape.is.flags, above the type. 0x10000 is the same for queries with COLL_MOVES. */
#define SHAPE_STOPS_SHOTS 0x20000 /* collision queries without COLL_MOVES meet it */

/* A piece of the collision of a moby. Lengths and places are in 1024ths, before Moby.scale. */
typedef struct CollisionShape {
    union {
        u32 flags; /* the highest bit: it is the last one */
        u8 type;
    } is; /* 0x00 */
    union {
        s32 joint; /* SHAPE_BALL_AT_JOINT */
        s16 joints[2]; /* SHAPE_BETWEEN_JOINTS */
        f32 length; /* SHAPE_COLUMN */
    } at; /* 0x04 */
    u8 pad_08[4];
    f32 radius; /* 0x0C of the shapes at joints */
    Vec4 place; /* 0x10 of the shapes at a fixed place: from the moby, w is the radius. For
                   SHAPE_BALL_AT_JOINT from the joint */
} CollisionShape;

/* What Moby.collision points to. */
typedef struct MobyCollision {
    u8 pad_00[2]; /* 0x00 as joint_count, for the shapes that queries with COLL_MOVES meet */
    s16 joint_count; /* 0x02 how many joints to work out for the shapes, 0 for none */
    s32 size; /* 0x04 of the shapes in bytes, 0: it has none; the triangles come after them */
    u8 pad_08[8]; /* 0x08 the size of its triangles; 0x0C that of their corners, 0: it has no triangles */
    CollisionShape shapes[1]; /* 0x10 */
} MobyCollision;

#endif /* STRUCTS_COLLISION_SHAPE_H */
