#ifndef PVARS_RAIL_ELECTRICITY_H
#define PVARS_RAIL_ELECTRICITY_H

#include "common.h"
#include "structs/vector.h"

#define RAIL_ELECTRICITY_ARC_POINTS 10
#define RAIL_ELECTRICITY_COIL_POINTS 20

/* Electricity across the grind rails of Oltanis (moby 386), which kills the hero who grinds through it.
   ribbon_effects.c moves it, draw_rail_electricity draws it, rail_electricity_update runs it. */
typedef struct RailElectricityVars {
    Vec4f arc[RAIL_ELECTRICITY_ARC_POINTS]; /* 0x000 the brighter band, in the space of the moby */
    Vec4f coil[RAIL_ELECTRICITY_COIL_POINTS]; /* 0x0A0 the fainter one that winds around it */
    f32 arc_phase; /* 0x1E0 angles that make the points swing */
    f32 coil_phase; /* 0x1E4 */
    f32 coil_width_phase; /* 0x1E8 */
    f32 scroll; /* 0x1EC of the texture along the band, 0 to -8 */
    f32 arc_spacing; /* 0x1F0 between two points of the arc */
    s32 rail[3]; /* 0x1F4 rows of oltanis_rails */
    s32 kill_cuboid; /* 0x200 */
    s32 voice; /* 0x204 its sound, -1 none */
    u8 pad_208[8];
} RailElectricityVars;
typedef char rail_electricity_vars_size[(0x210 == sizeof(RailElectricityVars)) ? 1 : -1];

#endif /* PVARS_RAIL_ELECTRICITY_H */
