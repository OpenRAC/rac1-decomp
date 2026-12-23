/* Level 06 (Blarg Station (Nebula G34)), its data records
   vtbl: 0x00201F00 to 0x0020274C
   camvtbl: 0x00202780 to 0x00202834
   sndvtbl: 0x00202880 to 0x00202888
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"

u8 blarg_moby_update_table[] DATA_SECTION(D_L06_00201F00) = {
#include "data_inc/l06/D_L06_00201F00.inc"
};

u8 D_L06_0020207F DATA_SECTION(D_L06_0020207F) = 0;

u32 D_L06_00202080[] DATA_SECTION(D_L06_00202080) = {
#include "data_inc/l06/D_L06_00202080.inc"
};

u32 D_L06_00202704[] DATA_SECTION(D_L06_00202704) = {
#include "data_inc/l06/D_L06_00202704.inc"
};

u32 D_L06_0020271C[] DATA_SECTION(D_L06_0020271C) = {
#include "data_inc/l06/D_L06_0020271C.inc"
};

u32 D_L06_00202734[] DATA_SECTION(D_L06_00202734) = {
#include "data_inc/l06/D_L06_00202734.inc"
};

CameraType blarg_camera_types[] DATA_SECTION(D_L06_00202780) = {
#include "data_inc/l06/D_L06_00202780.inc"
};

char blarg_sound_box_updates[8] DATA_SECTION(D_L06_00202880) =
#include "data_inc/l06/D_L06_00202880.inc"
    ;
