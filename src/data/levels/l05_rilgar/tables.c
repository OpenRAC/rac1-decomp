/* Level 05 (Rilgar), its data records
   vtbl: 0x00219000 to 0x00219798
   camvtbl: 0x00219800 to 0x002198B4
   sndvtbl: 0x00219900 to 0x00219938
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults rilgar_moby_update_table[] DATA_SECTION(D_L05_00219000) = {
#include "data_inc/l05/D_L05_00219000.inc"
};

void *D_L05_00219738[] DATA_SECTION(D_L05_00219738) = {
#include "data_inc/l05/D_L05_00219738.inc"
};

void *D_L05_00219750[] DATA_SECTION(D_L05_00219750) = {
#include "data_inc/l05/D_L05_00219750.inc"
};

void *D_L05_00219768[] DATA_SECTION(D_L05_00219768) = {
#include "data_inc/l05/D_L05_00219768.inc"
};

void *D_L05_00219780[] DATA_SECTION(D_L05_00219780) = {
#include "data_inc/l05/D_L05_00219780.inc"
};

CameraType rilgar_camera_types[] DATA_SECTION(D_L05_00219800) = {
#include "data_inc/l05/D_L05_00219800.inc"
};

SoundUpdaterType rilgar_sound_box_updates[] DATA_SECTION(D_L05_00219900) = {
#include "data_inc/l05/D_L05_00219900.inc"
};
