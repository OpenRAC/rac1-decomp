/* Level 14 (Oltanis), its data records
   vtbl: 0x001FD600 to 0x001FDD80
   camvtbl: 0x001FDD80 to 0x001FDE48
   sndvtbl: 0x001FDE80 to 0x001FDEB0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults oltanis_moby_update_table[] DATA_SECTION(D_L14_001FD600) = {
#include "data_inc/l14/D_L14_001FD600.inc"
};

void *D_L14_001FDD38[] DATA_SECTION(D_L14_001FDD38) = {
#include "data_inc/l14/D_L14_001FDD38.inc"
};

void *D_L14_001FDD50[] DATA_SECTION(D_L14_001FDD50) = {
#include "data_inc/l14/D_L14_001FDD50.inc"
};

void *D_L14_001FDD68[] DATA_SECTION(D_L14_001FDD68) = {
#include "data_inc/l14/D_L14_001FDD68.inc"
};

CameraType oltanis_camera_types[] DATA_SECTION(D_L14_001FDD80) = {
#include "data_inc/l14/D_L14_001FDD80.inc"
};

SoundUpdaterType oltanis_sound_box_updates[] DATA_SECTION(D_L14_001FDE80) = {
#include "data_inc/l14/D_L14_001FDE80.inc"
};
