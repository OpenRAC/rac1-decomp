/* Level 07 (Umbris), its data records
   vtbl: 0x00212000 to 0x002128F4
   camvtbl: 0x00212900 to 0x002129A0
   sndvtbl: 0x00212A00 to 0x00212A18
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults umbris_moby_update_table[] DATA_SECTION(D_L07_00212000) = {
#include "data_inc/l07/D_L07_00212000.inc"
};

u32 D_L07_002128C4[] DATA_SECTION(D_L07_002128C4) = {
#include "data_inc/l07/D_L07_002128C4.inc"
};

u32 D_L07_002128DC[] DATA_SECTION(D_L07_002128DC) = {
#include "data_inc/l07/D_L07_002128DC.inc"
};

CameraType umbris_camera_types[] DATA_SECTION(D_L07_00212900) = {
#include "data_inc/l07/D_L07_00212900.inc"
};

SoundUpdaterType umbris_sound_box_updates[] DATA_SECTION(D_L07_00212A00) = {
#include "data_inc/l07/D_L07_00212A00.inc"
};
