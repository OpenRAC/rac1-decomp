#ifndef STRUCTS_WANDER_H
#define STRUCTS_WANDER_H

#include "common.h"

/* A moby that walks about its home (update_object_wander_movement). */
struct WanderState {
    f32 home_x; /* 0x00 */
    f32 home_y; /* 0x04 */
    u8 pad_08[8];
    f32 radius; /* 0x10 how far it stays from walls */
    f32 speed; /* 0x14 in a frame */
    f32 turn_rate; /* 0x18 in a frame */
    f32 max_dist; /* 0x1C from home; further away it turns back */
    f32 hero_avoid_dist; /* 0x20 it steers away from the hero when they are this near */
    f32 heading; /* 0x24 the yaw it turns to */
    s16 wandering; /* 0x28: 1 while a heading is picked */
    s16 timer; /* 0x2A frames until the next heading */
    s16 timer_min; /* 0x2C */
    s16 timer_max; /* 0x2E */
};
typedef char wander_state_size[(sizeof(struct WanderState) == 48) ? 1 : -1];

#endif /* STRUCTS_WANDER_H */
