/* Data owned by src/game/render/lights.c. Its values come from your own baserom (tools/data_in_c.py). */
#include "common.h"

float camera_lighting_reference_angle[2] DATA_SECTION(D_00187198) = {0};

char tie_point_light_missing_message[] DATA_SECTION(D_001E7E80) =
#include "data_inc/D_001E7E80.inc"
    ;

u32 tfrag_point_light_missing_message[] DATA_SECTION(D_001E7EA0) = {
#include "data_inc/D_001E7EA0.inc"
};

u32 shrub_point_light_missing_message[] DATA_SECTION(D_001E7EC8) = {
#include "data_inc/D_001E7EC8.inc"
};
