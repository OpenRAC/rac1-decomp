/* Level 14 (Oltanis): how the electricity across the grind rails moves (moby 386, docs/game/oltanis.md).
   rail_electricity_update (heavy_interceptor_and_turrets.c) calls it in each frame; draw_rail_electricity
   (wind_lightning_and_taxi.c) draws the two bands.  Starts at 0x002E0538 (was ribbons_002E0538.c). It is in a file of
   its own because it is built with -fno-gcse (config/file_cflags.txt). The functions of vendor_002E0538.c do not build
   with it (18 of 36 change), so it was another object in retail (docs/build/build-fidelity.md, rule 2). */
#include "common.h"
#include "structs/records.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "overlays/l14_oltanis/wind_lightning_and_taxi.h"
#include "pvars/rail_electricity.h"
#include "overlays/shared/draw_lists.h"

#define ARC_POINTS RAIL_ELECTRICITY_ARC_POINTS
#define COIL_MOVING_POINTS (RAIL_ELECTRICITY_COIL_POINTS - 1) /* KEPT: the last of the 20 stays where it is */

/* Puts the points of the two bands where they are in this frame, with some chance in it, and lets them be drawn. The
   brighter band (arc) swings up and down by 0.1 m; the points of its second half mirror the first, but its two ends
   stay at 0. The fainter one (coil) winds around it: 57 degrees further at each point, and 12 degrees further in how
   far from it it is there. */
void move_rail_electricity(Moby *moby) {
    RailElectricityVars *vars = (RailElectricityVars *)moby->pvars;
    Vec4f *point;
    RailElectricityVars *at; /* moved on by one point each time, so that at->coil[0] is point i */
    int i;
    int k;
    int mirrored;
    int half;
    float arc_height;
    float arc_start;
    float one;
    float arc_angle;
    float along;
    float height;
    float arc_start_2;
    float one_2;
    float coil_angle;
    float width_angle;
    float coil_height;
    float coil_depth;
    float coil_spacing;
    float one_3;

    arc_height = 0.1f;
    arc_start = 1.6f;
    one = 1.0f;
    vars->arc_phase = FastAddRots(vars->arc_phase, DEG(10));
    vars->coil_phase = FastSubRots(vars->coil_phase, DEG(46));
    vars->coil_width_phase = FastAddRots(vars->coil_width_phase, 0.05236f); /* 3 degrees */
    arc_angle = 360.0f / (IntToFloat(ARC_POINTS) * 0.5f) * DEG_TO_RAD;

    half = ARC_POINTS / 2;
    point = vars->arc;
    for (i = 0; i < ARC_POINTS / 2; i++) {
        IntToFloat(i);
        IntToFloat(ARC_POINTS);
        if (i == 0) {
            along = 0.0f;
            height = along;
        } else {
            float number = (float)i;
            height = FastSin(normalize_angle(vars->arc_phase + number * arc_angle)) * arc_height;
            height = height + randf_sym(0.0f, 0.2f);
            along = number;
        }
        point->z = height;
        point->y = 0.0f;
        point->x = vars->arc_spacing * along + arc_start;
        point->w = one;
        point++;
    }

    arc_start_2 = 1.6f;
    one_2 = 1.0f;
    k = ARC_POINTS / 2;
    mirrored = half - 1;
    for (; k < ARC_POINTS; k++) {
        vars->arc[k].z = vars->arc[mirrored].z;
        vars->arc[k].y = 0.0f;
        vars->arc[k].x = vars->arc_spacing * (float)k + arc_start_2;
        vars->arc[k].w = one_2;
        mirrored--;
    }

    coil_angle = 0.99483764f; /* 57 degrees */
    width_angle = 0.20944f; /* 12 degrees */
    coil_height = 0.75f;
    coil_depth = 0.5f;
    coil_spacing = 0.39f;
    one_3 = 1.0f;
    i = 0;
    at = vars;
    for (; i < COIL_MOVING_POINTS; i++) {
        float number = (float)i;
        float angle, width, up;
        at->coil[0].z = 0.0f;
        angle = normalize_angle(vars->coil_phase + number * coil_angle);
        width = normalize_angle(vars->coil_width_phase + number * width_angle);
        width = FastSin(width) * coil_height;
        up = FastSin(angle);
        at->coil[0].z = at->coil[0].z + (width * up + randf_sym(0.0f, 0.2f));
        at->coil[0].y = FastCos(angle) * coil_depth;
        at->coil[0].w = one_3;
        at->coil[0].x = number * coil_spacing;
        at = (RailElectricityVars *)&at->arc[1];
    }

    add_late_draw_callback((void (*)(struct Moby *))draw_rail_electricity, moby);
}
