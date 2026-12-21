#ifndef PVARS_HYDRO_FAUCET_H
#define PVARS_HYDRO_FAUCET_H

#include "common.h"

/* Variables of an Insta-Faucet (class HYDRODISPLACER_FAUCET), the pad on which the Hydrodisplacer works. */
typedef struct HydroFaucetVars {
    s32 water; /* 0x00 number of the moby of its pool, below 0 none */
    s32 cuboid_full; /* 0x04 two places for the camera, for the Hydrodisplacer; -1 none */
    s32 cuboid_empty; /* 0x08 */
    u8 pad_0C[12];
    f32 pulse_phase; /* 0x18 an angle */
    f32 pulse_level; /* 0x1C 0 to 1: how much of the pulse shows */
    u8 pad_20[16];
} HydroFaucetVars;
typedef char hydro_faucet_vars_size[(sizeof(HydroFaucetVars) == 0x30) ? 1 : -1];

/* Moby.command of the pool, as the pool sets it. The Hydrodisplacer sets 4 (rise) and 8 (sink) in the same byte. */
#define POOL_IS_LOW 1
#define POOL_IS_HIGH 2

#endif /* PVARS_HYDRO_FAUCET_H */
