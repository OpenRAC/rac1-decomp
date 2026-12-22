#ifndef STRUCTS_COLLISION_H
#define STRUCTS_COLLISION_H

#include "common.h"
#include "structs/vector.h"
#include "structs/moby.h"

/* coll_hit_result: what the last collision test hit. */
struct CollisionHit {
    s32 mesh; /* 0x00: the triangles of the level */
    u8 *memory; /* 0x04: the joint places of up to 8 mobys, 0x800 bytes for each */
    u8 *mobys; /* 0x08: which mobys those are: 8 times Moby.pose_key and the number of the test */
    s32 next_moby; /* 0x0C: 0 to 7: the place in memory and mobys for the next moby whose joints get worked out */
    u32 flags; /* 0x10: goes up by one with each test (Moby.collision_test); with bit 31 set nothing is ever hit */
    s32 next_message; /* 0x14: moby_hits is a ring, this one is used next */
    s32 moby;     /* 0x18: the moby hit, or 0; for coll_sphere_mobys the first of those it found */
    /* 0x1C: above 0 a triangle was hit, of the level or of a moby: 0x1000 + its byte, which is its CollType, its
       sound class << 5 and the 0x80 of COLL_SKIPS_OPEN. Below 0 a shape of a moby was hit: minus the address of its
       CollisionShape. 0 nothing. coll_sphere_mobys always writes 0x3F, no ground type */
    s32 surface;
    Vec4 point;   /* 0x20: collision_hit_point */
    Vec4 pushed;  /* 0x30: coll_hit_position, the position after push-out */
    Vec4 normal;  /* 0x40: the surface normal */
    Vec4 corner_0; /* 0x50: of a triangle that was hit; the third corner is at 0x70 */
    Vec4 corner_1; /* 0x60 */
};

typedef struct CollisionHit CollisionHit;

#endif /* STRUCTS_COLLISION_H */
