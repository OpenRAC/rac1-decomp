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
    GROUND_ICE = 7,
    GROUND_SLIPPERY = 8,
    GROUND_NO_LEDGE = 9, /* its edge cannot be grabbed */
    GROUND_DEADLY = 11, /* the hero goes under in it and starts again */
    GROUND_SLIPPERY_NO_LEDGE = 12,
    GROUND_SINK = 13, /* starts HERO_STATE_SINK */
    GROUND_SHALLOW_WATER = 14 /* always 0.2 deep */
};

/* Bits 8 and up of a collision mask: hit this ground type too. */
#define COLL_GROUND(type) ((type) << 8)

/* The usual collision mask of things that move: what they cannot go through. The single bits are not known. */
#define COLL_SOLID 0x24

#endif /* ENUMS_GROUND_TYPE_H */
