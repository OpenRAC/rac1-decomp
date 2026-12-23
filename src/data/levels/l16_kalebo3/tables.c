/* Level 16 (Kalebo III), its data records
   vtbl: 0x001E8C00 to 0x001E9368
   camvtbl: 0x001E9380 to 0x001E9434
   sndvtbl: 0x001E9480 to 0x001E94A0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults kalebo3_moby_update_table[] DATA_SECTION(D_L16_001E8C00) = {
#include "data_inc/l16/D_L16_001E8C00.inc"
};

void *D_L16_001E9320[] DATA_SECTION(D_L16_001E9320) = {
#include "data_inc/l16/D_L16_001E9320.inc"
};

void *D_L16_001E9338[] DATA_SECTION(D_L16_001E9338) = {
#include "data_inc/l16/D_L16_001E9338.inc"
};

void *D_L16_001E9350[] DATA_SECTION(D_L16_001E9350) = {
#include "data_inc/l16/D_L16_001E9350.inc"
};

CameraType kalebo3_camera_types[] DATA_SECTION(D_L16_001E9380) = {
#include "data_inc/l16/D_L16_001E9380.inc"
};

SoundUpdaterType kalebo3_sound_box_updates[] DATA_SECTION(D_L16_001E9480) = {
#include "data_inc/l16/D_L16_001E9480.inc"
};
