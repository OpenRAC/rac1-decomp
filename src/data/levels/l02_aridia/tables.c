/* Level 02 (Aridia), its data records
   vtbl: 0x001FB280 to 0x001FB9F4
   camvtbl: 0x001FBA00 to 0x001FBAA0
   sndvtbl: 0x001FBB00 to 0x001FBB28
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults aridia_moby_update_table[] DATA_SECTION(D_L02_001FB280) = {
#include "data_inc/l02/D_L02_001FB280.inc"
};

u32 D_L02_001FB9AC[] DATA_SECTION(D_L02_001FB9AC) = {
#include "data_inc/l02/D_L02_001FB9AC.inc"
};

u32 D_L02_001FB9C4[] DATA_SECTION(D_L02_001FB9C4) = {
#include "data_inc/l02/D_L02_001FB9C4.inc"
};

u32 D_L02_001FB9DC[] DATA_SECTION(D_L02_001FB9DC) = {
#include "data_inc/l02/D_L02_001FB9DC.inc"
};

CameraType aridia_camera_types[] DATA_SECTION(D_L02_001FBA00) = {
#include "data_inc/l02/D_L02_001FBA00.inc"
};

SoundUpdaterType aridia_sound_box_updates[] DATA_SECTION(D_L02_001FBB00) = {
#include "data_inc/l02/D_L02_001FBB00.inc"
};
