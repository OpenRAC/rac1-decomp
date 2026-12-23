/* Level 17 (Drek's Fleet), its data records
   vtbl: 0x001E7400 to 0x001E7C04
   camvtbl: 0x001E7C80 to 0x001E7D20
   sndvtbl: 0x001E7D80 to 0x001E7D90
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults fleet_moby_update_table[] DATA_SECTION(D_L17_001E7400) = {
#include "data_inc/l17/D_L17_001E7400.inc"
};

u32 D_L17_001E7BBC[] DATA_SECTION(D_L17_001E7BBC) = {
#include "data_inc/l17/D_L17_001E7BBC.inc"
};

u32 D_L17_001E7BD4[] DATA_SECTION(D_L17_001E7BD4) = {
#include "data_inc/l17/D_L17_001E7BD4.inc"
};

u32 D_L17_001E7BEC[] DATA_SECTION(D_L17_001E7BEC) = {
#include "data_inc/l17/D_L17_001E7BEC.inc"
};

CameraType fleet_camera_types[] DATA_SECTION(D_L17_001E7C80) = {
#include "data_inc/l17/D_L17_001E7C80.inc"
};

SoundUpdaterType fleet_sound_box_updates[] DATA_SECTION(D_L17_001E7D80) = {
#include "data_inc/l17/D_L17_001E7D80.inc"
};
