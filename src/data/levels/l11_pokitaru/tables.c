/* Level 11 (Pokitaru), its data records
   vtbl: 0x0021BC00 to 0x0021C350
   camvtbl: 0x0021C380 to 0x0021C40C
   sndvtbl: 0x0021C480 to 0x0021C4A0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/level_records.h"

ResidentClassDefaults pokitaru_moby_update_table[] DATA_SECTION(D_L11_0021BC00) = {
#include "data_inc/l11/D_L11_0021BC00.inc"
};

void *D_L11_0021C2D8[] DATA_SECTION(D_L11_0021C2D8) = {
#include "data_inc/l11/D_L11_0021C2D8.inc"
};

void *D_L11_0021C2F0[] DATA_SECTION(D_L11_0021C2F0) = {
#include "data_inc/l11/D_L11_0021C2F0.inc"
};

void *D_L11_0021C308[] DATA_SECTION(D_L11_0021C308) = {
#include "data_inc/l11/D_L11_0021C308.inc"
};

void *D_L11_0021C320[] DATA_SECTION(D_L11_0021C320) = {
#include "data_inc/l11/D_L11_0021C320.inc"
};

void *D_L11_0021C338[] DATA_SECTION(D_L11_0021C338) = {
#include "data_inc/l11/D_L11_0021C338.inc"
};

CameraType pokitaru_camera_types[] DATA_SECTION(D_L11_0021C380) = {
#include "data_inc/l11/D_L11_0021C380.inc"
};

SoundUpdaterType pokitaru_sound_box_updates[] DATA_SECTION(D_L11_0021C480) = {
#include "data_inc/l11/D_L11_0021C480.inc"
};
