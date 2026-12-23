/* Level 13 (Gemlik Base), its data records
   vtbl: 0x001F5B80 to 0x001F64A4
   camvtbl: 0x001F6500 to 0x001F65A0
   sndvtbl: 0x001F6600 to 0x001F6618
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults gemlik_moby_update_table[] DATA_SECTION(D_L13_001F5B80) = {
#include "data_inc/l13/D_L13_001F5B80.inc"
};

u32 D_L13_001F645C[] DATA_SECTION(D_L13_001F645C) = {
#include "data_inc/l13/D_L13_001F645C.inc"
};

u32 D_L13_001F6474[] DATA_SECTION(D_L13_001F6474) = {
#include "data_inc/l13/D_L13_001F6474.inc"
};

u32 D_L13_001F648C[] DATA_SECTION(D_L13_001F648C) = {
#include "data_inc/l13/D_L13_001F648C.inc"
};

CameraType gemlik_camera_types[] DATA_SECTION(D_L13_001F6500) = {
#include "data_inc/l13/D_L13_001F6500.inc"
};

SoundUpdaterType gemlik_sound_box_updates[] DATA_SECTION(D_L13_001F6600) = {
#include "data_inc/l13/D_L13_001F6600.inc"
};
