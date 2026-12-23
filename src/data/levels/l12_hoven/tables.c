/* Level 12 (Hoven), its data records
   vtbl: 0x0020CE80 to 0x0020D558
   camvtbl: 0x0020D580 to 0x0020D620
   sndvtbl: 0x0020D680 to 0x0020D6B0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults hoven_moby_update_table[] DATA_SECTION(D_L12_0020CE80) = {
#include "data_inc/l12/D_L12_0020CE80.inc"
};

void *D_L12_0020D510[] DATA_SECTION(D_L12_0020D510) = {
#include "data_inc/l12/D_L12_0020D510.inc"
};

void *D_L12_0020D528[] DATA_SECTION(D_L12_0020D528) = {
#include "data_inc/l12/D_L12_0020D528.inc"
};

void *D_L12_0020D540[] DATA_SECTION(D_L12_0020D540) = {
#include "data_inc/l12/D_L12_0020D540.inc"
};

CameraType hoven_camera_types[] DATA_SECTION(D_L12_0020D580) = {
#include "data_inc/l12/D_L12_0020D580.inc"
};

SoundUpdaterType hoven_sound_box_updates[] DATA_SECTION(D_L12_0020D680) = {
#include "data_inc/l12/D_L12_0020D680.inc"
};
