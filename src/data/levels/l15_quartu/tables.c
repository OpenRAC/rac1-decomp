/* Level 15 (Quartu), its data records
   vtbl: 0x001E3980 to 0x001E41CC
   camvtbl: 0x001E4200 to 0x001E42C8
   sndvtbl: 0x001E4300 to 0x001E4318
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults quartu_moby_update_table[] DATA_SECTION(D_L15_001E3980) = {
#include "data_inc/l15/D_L15_001E3980.inc"
};

u32 D_L15_001E4184[] DATA_SECTION(D_L15_001E4184) = {
#include "data_inc/l15/D_L15_001E4184.inc"
};

u32 D_L15_001E419C[] DATA_SECTION(D_L15_001E419C) = {
#include "data_inc/l15/D_L15_001E419C.inc"
};

u32 D_L15_001E41B4[] DATA_SECTION(D_L15_001E41B4) = {
#include "data_inc/l15/D_L15_001E41B4.inc"
};

CameraType quartu_camera_types[] DATA_SECTION(D_L15_001E4200) = {
#include "data_inc/l15/D_L15_001E4200.inc"
};

SoundUpdaterType quartu_sound_box_updates[] DATA_SECTION(D_L15_001E4300) = {
#include "data_inc/l15/D_L15_001E4300.inc"
};
