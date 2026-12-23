/* Level 01 (Novalis), its data records
   vtbl: 0x0020BE00 to 0x0020C724
   camvtbl: 0x0020C780 to 0x0020C820
   sndvtbl: 0x0020C880 to 0x0020C8B8
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults novalis_moby_update_table[] DATA_SECTION(D_L01_0020BE00) = {
#include "data_inc/l01/D_L01_0020BE00.inc"
};

u32 D_L01_0020C6AC[] DATA_SECTION(D_L01_0020C6AC) = {
#include "data_inc/l01/D_L01_0020C6AC.inc"
};

u32 D_L01_0020C6C4[] DATA_SECTION(D_L01_0020C6C4) = {
#include "data_inc/l01/D_L01_0020C6C4.inc"
};

u32 D_L01_0020C6DC[] DATA_SECTION(D_L01_0020C6DC) = {
#include "data_inc/l01/D_L01_0020C6DC.inc"
};

u32 D_L01_0020C6F4[] DATA_SECTION(D_L01_0020C6F4) = {
#include "data_inc/l01/D_L01_0020C6F4.inc"
};

u32 D_L01_0020C70C[] DATA_SECTION(D_L01_0020C70C) = {
#include "data_inc/l01/D_L01_0020C70C.inc"
};

CameraType novalis_camera_types[] DATA_SECTION(D_L01_0020C780) = {
#include "data_inc/l01/D_L01_0020C780.inc"
};

SoundUpdaterType novalis_sound_box_updates[] DATA_SECTION(D_L01_0020C880) = {
#include "data_inc/l01/D_L01_0020C880.inc"
};
