#ifndef PVARS_NANOTECH_BALL_H
#define PVARS_NANOTECH_BALL_H

#include "structs/moby.h"
#include "structs/particle.h"
#include "structs/vector.h"

/* Moby.state of a nanotech ball */
enum NanotechBallState {
    NANOTECH_STARTS = 0,
    NANOTECH_IN_CRATE = 1,
    NANOTECH_WAITS = 2, /* for a hero who needs it */
    NANOTECH_COLLECTED = 3, /* its dots fly to the hero, then rings go up around them */
    NANOTECH_USED = 4 /* only the main ball: it stays, because it turns the orbits of all of them */
};

#define NANOTECH_DOTS 8
#define NANOTECH_RINGS 4

/* Nanotech ball: gives the hero one health. Eight dots of light fly around it. */
typedef struct NanotechVars {
    f32 bob; /* 0x00 how far it is up or down now */
    f32 bob_phase; /* 0x04 */
    u8 pad_08[2];
    s16 on_moby; /* 0x0A 1: stands on a moby, at stand_offset */
    Moby *crate; /* 0x0C it waits in this one */
    Vec4A center; /* 0x10 half a metre above Moby.pos */
    Vec4A orbit_turn; /* 0x20 how the orbits of this ball are turned: an axis and the angle */
    struct PartBase *dots[NANOTECH_DOTS]; /* 0x30 */
    f32 fall_speed; /* 0x50 */
    s16 collect_timer; /* 0x54 */
    s16 healed; /* 0x56 1: the first dot got to the hero */
    s16 ring_timers[NANOTECH_RINGS]; /* 0x58 */
    f32 ring_angles[NANOTECH_RINGS]; /* 0x60 0 to 255 */
    f32 stand_offset[3]; /* 0x70 */
    s32 coming; /* 0x7C of the main ball: how many balls fly to the hero now */
} NanotechVars;

/* PartBase.data of a dot */
typedef struct NanotechDot {
    s32 pad_00; /* 0x00 */
    union {
        struct {
            Moby *ball; /* 0x04 written to the dots of the trail: the ball, or in a crate the crate */
            f32 distance; /* 0x08 from the middle of the ball */
            f32 phase; /* 0x0C of that distance */
        } orbit;
        Vec3f curve; /* 0x04 its way to the hero bends to this point */
    } u;
    Vec3f start; /* 0x10 of that way */
    s16 time; /* 0x1C it takes */
    s16 time_left; /* 0x1E */
} NanotechDot;

#endif /* PVARS_NANOTECH_BALL_H */
