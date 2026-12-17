#ifndef STRUCTS_HERO_SPEED_STEP_H
#define STRUCTS_HERO_SPEED_STEP_H

#include "common.h"

/* One of the two ways the hero moves on foot, walk and run (hero_speed_steps; HeroState.step is the index). Speeds are
   per second. Our names. */
typedef struct {
    f32 min_speed;    /* 0x00: below it the hero goes to the step before */
    f32 max_speed;    /* 0x04: above it to the step after */
    f32 speed;        /* 0x08: the speed the stick asks for in this step */
    f32 next_speed;   /* 0x0C: a higher target speed takes the speed of the next step */
} HeroSpeedStep;

#endif /* STRUCTS_HERO_SPEED_STEP_H */
