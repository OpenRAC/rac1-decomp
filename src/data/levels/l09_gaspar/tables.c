/* Level 09 (Gaspar), its data records
   vtbl: 0x00209600 to 0x00209DB0
   camvtbl: 0x00209E00 to 0x00209EA0
   sndvtbl: 0x00209F00 to 0x00209F20
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults gaspar_moby_update_table[] DATA_SECTION(D_L09_00209600) = {
#include "data_inc/l09/D_L09_00209600.inc"
};

void *D_L09_00209D68[] DATA_SECTION(D_L09_00209D68) = {
#include "data_inc/l09/D_L09_00209D68.inc"
};

void *D_L09_00209D80[] DATA_SECTION(D_L09_00209D80) = {
#include "data_inc/l09/D_L09_00209D80.inc"
};

void *D_L09_00209D98[] DATA_SECTION(D_L09_00209D98) = {
#include "data_inc/l09/D_L09_00209D98.inc"
};

CameraType gaspar_camera_types[] DATA_SECTION(D_L09_00209E00) = {
#include "data_inc/l09/D_L09_00209E00.inc"
};

SoundUpdaterType gaspar_sound_box_updates[] DATA_SECTION(D_L09_00209F00) = {
#include "data_inc/l09/D_L09_00209F00.inc"
};
