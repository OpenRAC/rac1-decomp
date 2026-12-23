/* Level 03 (Kerwan), its data records
   vtbl: 0x001E3B80 to 0x001E442C
   camvtbl: 0x001E4480 to 0x001E4548
   sndvtbl: 0x001E4580 to 0x001E45A0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults kerwan_moby_update_table[] DATA_SECTION(D_L03_001E3B80) = {
#include "data_inc/l03/D_L03_001E3B80.inc"
};

u32 D_L03_001E43FC[] DATA_SECTION(D_L03_001E43FC) = {
#include "data_inc/l03/D_L03_001E43FC.inc"
};

u32 D_L03_001E4414[] DATA_SECTION(D_L03_001E4414) = {
#include "data_inc/l03/D_L03_001E4414.inc"
};

CameraType kerwan_camera_types[] DATA_SECTION(D_L03_001E4480) = {
#include "data_inc/l03/D_L03_001E4480.inc"
};

SoundUpdaterType kerwan_sound_box_updates[] DATA_SECTION(D_L03_001E4580) = {
#include "data_inc/l03/D_L03_001E4580.inc"
};
