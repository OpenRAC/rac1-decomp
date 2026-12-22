#ifndef PVARS_TAXI_H
#define PVARS_TAXI_H

#include "common.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/vector.h"

/* The stops of the taxis of Rilgar */
enum TaxiStop {
    TAXI_STOP_DOCKS = 0,
    TAXI_STOP_DOWNTOWN = 1,
    TAXI_STOP_SHIP = 2,
    TAXI_STOP_QWARK = 3,
    TAXI_STOP_RACEWAY = 4
};

/* Vars of the taxi. The level gives stop, route, the missions and barrier_path. */
typedef struct TaxiVars {
    u8 pad_00[32];
    MobyRide ride; /* 0x20 */
    Vec4A base_pos; /* 0x60: where it is, without the wobble */
    Vec4A base_rot; /* 0x70 */
    s32 stop[5]; /* 0x80: cuboid index of each stop */
    s32 route[6]; /* 0x94: path index per route */
    LevelPath *path; /* 0xAC: current route */
    s16 unk_B0; /* 0xB0: only set to -1 */
    s16 voice; /* 0xB2: engine sound slot, -1 when none */
    s16 start_stop; /* 0xB4: stop it sits at, -1 when none */
    s16 end_stop; /* 0xB6: stop the chosen route ends at */
    s32 mission_a; /* 0xB8: number of a mission: a taxi is at stop 2 when this one or mission_b is done; when
                      this one is, that taxi goes to the raceway, else to Qwark */
    s32 mission_b; /* 0xBC */
    f32 blend; /* 0xC0: 0 to 1: how far it is between stop and path, or along the path */
    f32 blend_vel; /* 0xC4 */
    f32 bob_phase; /* 0xC8: angles of its three wobbles */
    f32 pitch_phase; /* 0xCC */
    f32 roll_phase; /* 0xD0 */
    f32 path_speed; /* 0xD4: at most, in blend per frame */
    f32 path_accel; /* 0xD8: also how it brakes */
    s32 barrier_path; /* 0xDC: round the hero in flight, -1 none (lay_taxi_barrier_path) */
} TaxiVars;
typedef char taxi_vars_size[(sizeof(TaxiVars) == 0xE0) ? 1 : -1];

#endif /* PVARS_TAXI_H */
