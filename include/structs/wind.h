#ifndef STRUCTS_WIND_H
#define STRUCTS_WIND_H

#include "common.h"

/* LevelWind.mode */
enum WindMode {
    WIND_STEADY = 1,
    WIND_CHANGES = 2, /* another direction and speed from time to time */
    WIND_GUSTS = 3 /* a gust, then a calmer time */
};

/* LevelWind.step with WIND_CHANGES */
enum WindChangeStep { WIND_KEEPS = 0, WIND_TURNS = 1 /* to its new direction and speed */ };

/* LevelWind.step with WIND_GUSTS */
enum WindGustStep {
    WIND_CALM = 0,
    WIND_GUST_RISES = 1,
    WIND_GUST_BLOWS = 2,
    WIND_GUST_FALLS = 3 /* to about the normal speed */
};

/* The wind of the level (level_wind_state). Our names. */
typedef struct LevelWind {
    f32 base_yaw; /* 0x00 the direction it keeps coming back to */
    f32 yaw; /* 0x04 the direction now */
    f32 yaw_step; /* 0x08 per frame, while it changes */
    s16 mode; /* 0x0C enum WindMode */
    s16 step; /* 0x0E enum WindChangeStep or WindGustStep */
    f32 base_speed; /* 0x10 */
    f32 speed; /* 0x14 the speed now, per frame */
    f32 speed_step; /* 0x18 */
    s16 hold_frames; /* 0x1C how long a wind lasts, about */
    s16 timer; /* 0x1E */
} LevelWind;

#endif /* STRUCTS_WIND_H */
