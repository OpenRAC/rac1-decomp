#ifndef STRUCTS_MOBY_MOTION_H
#define STRUCTS_MOBY_MOTION_H

#include "structs/vector.h"

/* Bits that MobySteerToward and ClassifyTargetInCone return */
#define WALK_TOUCHES 1
#define WALK_BLOCKED 2 /* a wall, a steep place or an edge stops it */
#define WALK_ARRIVED 4
#define WALK_OFF_EDGE 8 /* it goes over an edge, as WALK_OVER_EDGES lets it */
#define WALK_FACES_AWAY 0x10 /* ClassifyTargetInCone only */
#define WALK_AT_EDGE 0x20 /* no ground, or too steep, or too far up or down: it stays or is put back */

/* MobyWalk.flags */
#define WALK_NO_FALL 1
#define WALK_BY_YAW 4 /* it walks to walk_yaw; else where it faces */
#define WALK_OVER_EDGES 8
#define WALK_INTO_WATER 0x10 /* water does not stop it */
#define WALK_NOT_ON_MOBYS 0x20 /* other mobys are no ground to walk on */

/* How a moby walks to a place (MobySteerToward, ClassifyTargetInCone). All speeds are per frame. */
typedef struct MobyWalk {
    s32 radius; /* 0x00 of the ball it is for collisions, in 1024ths */
    f32 height; /* 0x04 of the middle of that ball */
    f32 max_step_down; /* 0x08 */
    f32 max_step_up; /* 0x0C */
    f32 speed; /* 0x10 */
    f32 turn_velocity; /* 0x14 */
    f32 fall_speed; /* 0x18 below 0 is down */
    f32 acceleration; /* 0x1C */
    f32 braking; /* 0x20 this part of the speed goes each frame when it is near */
    f32 max_speed; /* 0x24 */
    f32 walk_angle; /* 0x28 it walks when it faces the place within this, the straighter the faster */
    f32 arrive_distance; /* 0x2C nearer than this: WALK_ARRIVED */
    f32 pos_height; /* 0x30 of Moby.pos above the ground */
    f32 pad_34; /* 0x34 */
    s32 flags; /* 0x38 */
    f32 turn_accel; /* 0x3C as the arguments of MobySpringTurn */
    f32 turn_damping; /* 0x40 */
    f32 turn_max; /* 0x44 */
    s32 walk_timer; /* 0x48 it walks on for so many frames when it faces away */
    f32 walk_yaw; /* 0x4C the way it walks with WALK_BY_YAW */
} MobyWalk;

/* MobyHop.state */
enum MobyHopState {
    HOP_CROUCHES = 0,
    HOP_RISES = 1, /* until its landing animation has to start */
    HOP_LANDS = 2,
    HOP_ON_GROUND = 3, /* until that animation is over */
    HOP_DONE = 4
};

/* A hop to a place (initialize_moby_hop_trajectory, update_arc_motion). */
typedef struct MobyHop {
    Vec4 target; /* 0x00 */
    f32 rise_speed; /* 0x10 per frame */
    f32 speed; /* 0x14 over the ground */
    f32 yaw; /* 0x18 */
    f32 gravity; /* 0x1C per frame per frame */
    f32 max_speed; /* 0x20 for `speed`; a hop that would have to rise too fast goes over it */
    f32 start_anim_time; /* 0x24 the frame of the first animation after which it leaves the ground */
    f32 land_frames; /* 0x28 the last animation starts twice this and 10 more before it touches the ground */
    u8 start_anim; /* 0x2C */
    u8 air_anim; /* 0x2D */
    u8 land_anim; /* 0x2E */
    u8 state; /* 0x2F HOP_* */
    f32 turn_velocity; /* 0x30 */
    f32 turn_accel; /* 0x34 */
    f32 turn_damping; /* 0x38 */
    f32 turn_max; /* 0x3C */
} MobyHop;

#endif /* STRUCTS_MOBY_MOTION_H */
