/* Level 18 (Veldin (return)), its data records
   vtbl: 0x001F3000 to 0x001F37E0
   camvtbl: 0x001F3800 to 0x001F38A0
   sndvtbl: 0x001F3900 to 0x001F3930
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults veldin2_moby_update_table[] DATA_SECTION(D_L18_001F3000) = {
#include "data_inc/l18/D_L18_001F3000.inc"
};

void *D_L18_001F3768[] DATA_SECTION(D_L18_001F3768) = {
#include "data_inc/l18/D_L18_001F3768.inc"
};

void *D_L18_001F3780[] DATA_SECTION(D_L18_001F3780) = {
#include "data_inc/l18/D_L18_001F3780.inc"
};

void *D_L18_001F3798[] DATA_SECTION(D_L18_001F3798) = {
#include "data_inc/l18/D_L18_001F3798.inc"
};

void *D_L18_001F37B0[] DATA_SECTION(D_L18_001F37B0) = {
#include "data_inc/l18/D_L18_001F37B0.inc"
};

void *D_L18_001F37C8[] DATA_SECTION(D_L18_001F37C8) = {
#include "data_inc/l18/D_L18_001F37C8.inc"
};

CameraType veldin2_camera_types[] DATA_SECTION(D_L18_001F3800) = {
#include "data_inc/l18/D_L18_001F3800.inc"
};

SoundUpdaterType veldin2_sound_box_updates[] DATA_SECTION(D_L18_001F3900) = {
#include "data_inc/l18/D_L18_001F3900.inc"
};
