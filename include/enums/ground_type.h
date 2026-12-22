#ifndef ENUMS_GROUND_TYPE_H
#define ENUMS_GROUND_TYPE_H

/* The kind of surface a collision hit (CollType), which is also what Hero.ground_type holds. The names say what it does
   to the hero; the level designers' own names are not known. */
enum GroundType {
    GROUND_NONE = -1,
    GROUND_WATER = 0,
    GROUND_BURNING = 1, /* the hero jumps off it, hurt; Clank dies in it */
    GROUND_MAGNET = 2, /* Magneboots hold on to it */
    GROUND_QUICKSAND = 3, /* sinks slowly, and can jump out a few times */
    GROUND_SLIDE = 4, /* carries the hero along */
    GROUND_JUMP_BOOST = 5, /* on the hoverboard levels: jumps from it go higher */
    GROUND_ICE = 7,
    GROUND_SLIPPERY = 8,
    GROUND_NO_LEDGE = 9, /* its edge cannot be grabbed */
    GROUND_DEADLY = 11, /* the hero goes under in it and starts again */
    GROUND_SLIPPERY_NO_LEDGE = 12,
    GROUND_ICE_WATER = 13, /* starts HERO_STATE_FREEZE_IN_WATER */
    GROUND_SHALLOW_WATER = 14 /* always 0.2 deep */
};

/* The flags of coll_line, coll_sphere, rig_probe and coll_sphere_mobys: what does not count. 0 is the level and the
   mobys, as a shot meets them. Read from the assembly in collision_queries.c. */
#define COLL_NO_LEVEL 0x1 /* only mobys; for coll_line only those with MOBY_TAKES_HITS */
#define COLL_NO_SHAPES 0x2 /* of mobys only triangles, not the balls and other shapes that some have instead */
#define COLL_MOVES 0x4 /* of mobys what stops something that moves, instead of what stops a shot */
#define COLL_ONLY_HIT_TAKERS 0x8 /* coll_line: of mobys only those with MOBY_TAKES_HITS */
#define COLL_BOTH_SIDES 0x10 /* triangles count from behind too */
#define COLL_SKIPS_GROUND 0x20 /* not the ground type of COLL_GROUND; without one that is water, type 0 */
#define COLL_SKIPS_OPEN 0x80 /* not the triangles marked with 0x80, which let the camera and sounds through */

/* The ground type that COLL_SKIPS_GROUND leaves out. */
#define COLL_GROUND(type) ((type) << 8)

/* What things that move cannot go through: all but water, or the ground type that is added. */
#define COLL_SOLID (COLL_MOVES | COLL_SKIPS_GROUND)

#endif /* ENUMS_GROUND_TYPE_H */
