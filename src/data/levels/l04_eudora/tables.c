/* Level 04 (Eudora), its data records
   vtbl: 0x001DCC00 to 0x001DD434
   camvtbl: 0x001DD480 to 0x001DD534
   sndvtbl: 0x001DD580 to 0x001DD590
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults eudora_moby_update_table[] DATA_SECTION(D_L04_001DCC00) = {
#include "data_inc/l04/D_L04_001DCC00.inc"
};

u32 D_L04_001DD3EC[] DATA_SECTION(D_L04_001DD3EC) = {
#include "data_inc/l04/D_L04_001DD3EC.inc"
};

u32 D_L04_001DD404[] DATA_SECTION(D_L04_001DD404) = {
#include "data_inc/l04/D_L04_001DD404.inc"
};

u32 D_L04_001DD41C[] DATA_SECTION(D_L04_001DD41C) = {
#include "data_inc/l04/D_L04_001DD41C.inc"
};

CameraType eudora_camera_types[] DATA_SECTION(D_L04_001DD480) = {
#include "data_inc/l04/D_L04_001DD480.inc"
};

SoundUpdaterType eudora_sound_box_updates[] DATA_SECTION(D_L04_001DD580) = {
#include "data_inc/l04/D_L04_001DD580.inc"
};
