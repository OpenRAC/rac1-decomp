/* Level 00 (Veldin), its data records
   vtbl: 0x001EA680 to 0x001EAB84
   camvtbl: 0x001EAC00 to 0x001EACA0
   sndvtbl: 0x001EAD00 to 0x001EAD18
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults veldin1_moby_update_table[] DATA_SECTION(D_L00_001EA680) = {
#include "data_inc/l00/D_L00_001EA680.inc"
};

u32 D_L00_001EAB3C[] DATA_SECTION(D_L00_001EAB3C) = {
#include "data_inc/l00/D_L00_001EAB3C.inc"
};

u32 D_L00_001EAB54[] DATA_SECTION(D_L00_001EAB54) = {
#include "data_inc/l00/D_L00_001EAB54.inc"
};

u32 D_L00_001EAB6C[] DATA_SECTION(D_L00_001EAB6C) = {
#include "data_inc/l00/D_L00_001EAB6C.inc"
};

CameraType gCameraTypesLvl[] DATA_SECTION(D_L00_001EAC00) = {
#include "data_inc/l00/D_L00_001EAC00.inc"
};

SoundUpdaterType sound_box_updates[] DATA_SECTION(D_L00_001EAD00) = {
#include "data_inc/l00/D_L00_001EAD00.inc"
};
