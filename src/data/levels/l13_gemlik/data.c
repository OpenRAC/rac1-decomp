/* Level 13 (Gemlik Base), its data records
   data: 0x00166380 to 0x001F5B10
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/hud.h"
#include "structs/level_file.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/moby.h"
#include "structs/radar.h"

float D_L13_00166380[] DATA_SECTION(D_L13_00166380) = {
#include "data_inc/l13/D_L13_00166380.inc"
};

u32 gemlik_camera[80] DATA_SECTION(D_L13_00167000) = {0};

u32 gemlik_camera_pos[4] DATA_SECTION(D_L13_00167140) = {0};

float gemlik_camera_rot[12] DATA_SECTION(D_L13_00167150) = {0};

u32 gemlik_current_camera[116] DATA_SECTION(D_L13_00167180) = {0};

u32 gemlik_camera_matrix[4] DATA_SECTION(D_L13_00167350) = {0};

u32 gemlik_camera_lateral_axis[] DATA_SECTION(D_L13_00167360) = {
#include "data_inc/l13/D_L13_00167360.inc"
};

u32 D_L13_0016A3C0[] DATA_SECTION(D_L13_0016A3C0) = {
#include "data_inc/l13/D_L13_0016A3C0.inc"
};

u32 D_L13_0016CB00[] DATA_SECTION(D_L13_0016CB00) = {
#include "data_inc/l13/D_L13_0016CB00.inc"
};

u32 gemlik_cutscene_state[164] DATA_SECTION(D_L13_0016CBE0) = {0};

float gemlik_view_tan_half_fov[420] DATA_SECTION(D_L13_0016CE70) = {0};

LevelTextureRow gemlik_effect_textures[] DATA_SECTION(D_L13_0016D500) = {
#include "data_inc/l13/D_L13_0016D500.inc"
};

u8 D_L13_00170000 DATA_SECTION(D_L13_00170000) = 0;

u8 D_L13_00170001[2] DATA_SECTION(D_L13_00170001) = {0};

u8 D_L13_00170003[4] DATA_SECTION(D_L13_00170003) = {0};

u8 D_L13_00170007[8] DATA_SECTION(D_L13_00170007) = {0};

u8 D_L13_0017000F[3] DATA_SECTION(D_L13_0017000F) = {0};

u8 D_L13_00170012[3] DATA_SECTION(D_L13_00170012) = {0};

u8 D_L13_00170015[2] DATA_SECTION(D_L13_00170015) = {0};

u8 D_L13_00170017[2] DATA_SECTION(D_L13_00170017) = {0};

u8 D_L13_00170019[9] DATA_SECTION(D_L13_00170019) = {0};

u8 D_L13_00170022[31] DATA_SECTION(D_L13_00170022) = {0};

u8 D_L13_00170041[] DATA_SECTION(D_L13_00170041) = {
#include "data_inc/l13/D_L13_00170041.inc"
};

u32 gemlik_coll_hit[6] DATA_SECTION(D_L13_001741C0) = {0};

u32 gemlik_coll_hit_moby[2] DATA_SECTION(D_L13_001741D8) = {0};

u32 gemlik_coll_hit_point[8] DATA_SECTION(D_L13_001741E0) = {0};

u32 gemlik_coll_hit_normal[4128] DATA_SECTION(D_L13_00174200) = {0};

Moby *gemlik_coll_sphere_moby_hits[128] DATA_SECTION(D_L13_00178280) = {0};

u32 gemlik_moby_hits[] DATA_SECTION(D_L13_00178480) = {
#include "data_inc/l13/D_L13_00178480.inc"
};

int gemlik_help_popup_state[] DATA_SECTION(D_L13_00179790) = {
#include "data_inc/l13/D_L13_00179790.inc"
};

u32 D_L13_00179E40[] DATA_SECTION(D_L13_00179E40) = {
#include "data_inc/l13/D_L13_00179E40.inc"
};

HudRingSlot D_L13_0017DE40[] DATA_SECTION(D_L13_0017DE40) = {
#include "data_inc/l13/D_L13_0017DE40.inc"
};

u32 D_L13_0017DF20[] DATA_SECTION(D_L13_0017DF20) = {
#include "data_inc/l13/D_L13_0017DF20.inc"
};

u32 D_L13_00180000 DATA_SECTION(D_L13_00180000) = 0;

u8 D_L13_00180004 DATA_SECTION(D_L13_00180004) = 0;

u8 D_L13_00180005[3] DATA_SECTION(D_L13_00180005) = {0};

u16 D_L13_00180008[3] DATA_SECTION(D_L13_00180008) = {0};

u8 D_L13_0018000E[5] DATA_SECTION(D_L13_0018000E) = {0};

u8 D_L13_00180013[5] DATA_SECTION(D_L13_00180013) = {0};

u16 D_L13_00180018 DATA_SECTION(D_L13_00180018) = 0;

u16 D_L13_0018001A[4] DATA_SECTION(D_L13_0018001A) = {0};

u16 D_L13_00180022[11] DATA_SECTION(D_L13_00180022) = {0};

u32 D_L13_00180038[130] DATA_SECTION(D_L13_00180038) = {0};

float gemlik_directional_lights[256] DATA_SECTION(D_L13_00180240) = {0};

u32 gemlik_point_lights[] DATA_SECTION(D_L13_00180640) = {
#include "data_inc/l13/D_L13_00180640.inc"
};

int gemlik_map_filter_unlocked_flags[] DATA_SECTION(D_L13_00184828) = {
#include "data_inc/l13/D_L13_00184828.inc"
};

Mission D_L13_00184FC0[] DATA_SECTION(D_L13_00184FC0) = {
#include "data_inc/l13/D_L13_00184FC0.inc"
};

MapIcon D_L13_00185010[] DATA_SECTION(D_L13_00185010) = {
#include "data_inc/l13/D_L13_00185010.inc"
};

Mission D_L13_00185060[] DATA_SECTION(D_L13_00185060) = {
#include "data_inc/l13/D_L13_00185060.inc"
};

MapIcon D_L13_00185128[] DATA_SECTION(D_L13_00185128) = {
#include "data_inc/l13/D_L13_00185128.inc"
};

Mission D_L13_001851F0[] DATA_SECTION(D_L13_001851F0) = {
#include "data_inc/l13/D_L13_001851F0.inc"
};

MapIcon D_L13_001852E0[] DATA_SECTION(D_L13_001852E0) = {
#include "data_inc/l13/D_L13_001852E0.inc"
};

Mission D_L13_001853F8[] DATA_SECTION(D_L13_001853F8) = {
#include "data_inc/l13/D_L13_001853F8.inc"
};

MapIcon D_L13_00185560[] DATA_SECTION(D_L13_00185560) = {
#include "data_inc/l13/D_L13_00185560.inc"
};

Mission D_L13_00185768[] DATA_SECTION(D_L13_00185768) = {
#include "data_inc/l13/D_L13_00185768.inc"
};

MapIcon D_L13_001857E0[] DATA_SECTION(D_L13_001857E0) = {
#include "data_inc/l13/D_L13_001857E0.inc"
};

Mission D_L13_00185880[] DATA_SECTION(D_L13_00185880) = {
#include "data_inc/l13/D_L13_00185880.inc"
};

MapIcon D_L13_00185970[] DATA_SECTION(D_L13_00185970) = {
#include "data_inc/l13/D_L13_00185970.inc"
};

Mission D_L13_00185A88[] DATA_SECTION(D_L13_00185A88) = {
#include "data_inc/l13/D_L13_00185A88.inc"
};

MapIcon D_L13_00185BC8[] DATA_SECTION(D_L13_00185BC8) = {
#include "data_inc/l13/D_L13_00185BC8.inc"
};

Mission D_L13_00185CE0[] DATA_SECTION(D_L13_00185CE0) = {
#include "data_inc/l13/D_L13_00185CE0.inc"
};

MapIcon D_L13_00185D80[] DATA_SECTION(D_L13_00185D80) = {
#include "data_inc/l13/D_L13_00185D80.inc"
};

Mission D_L13_00185E20[] DATA_SECTION(D_L13_00185E20) = {
#include "data_inc/l13/D_L13_00185E20.inc"
};

MapIcon D_L13_00185F60[] DATA_SECTION(D_L13_00185F60) = {
#include "data_inc/l13/D_L13_00185F60.inc"
};

Mission D_L13_001860C8[] DATA_SECTION(D_L13_001860C8) = {
#include "data_inc/l13/D_L13_001860C8.inc"
};

MapIcon D_L13_00186118[] DATA_SECTION(D_L13_00186118) = {
#include "data_inc/l13/D_L13_00186118.inc"
};

Mission D_L13_00186190[] DATA_SECTION(D_L13_00186190) = {
#include "data_inc/l13/D_L13_00186190.inc"
};

MapIcon D_L13_00186320[] DATA_SECTION(D_L13_00186320) = {
#include "data_inc/l13/D_L13_00186320.inc"
};

Mission D_L13_00186460[] DATA_SECTION(D_L13_00186460) = {
#include "data_inc/l13/D_L13_00186460.inc"
};

MapIcon D_L13_001865C8[] DATA_SECTION(D_L13_001865C8) = {
#include "data_inc/l13/D_L13_001865C8.inc"
};

Mission D_L13_00186758[] DATA_SECTION(D_L13_00186758) = {
#include "data_inc/l13/D_L13_00186758.inc"
};

MapIcon D_L13_00186848[] DATA_SECTION(D_L13_00186848) = {
#include "data_inc/l13/D_L13_00186848.inc"
};

Mission D_L13_00186938[] DATA_SECTION(D_L13_00186938) = {
#include "data_inc/l13/D_L13_00186938.inc"
};

MapIcon D_L13_001869B0[] DATA_SECTION(D_L13_001869B0) = {
#include "data_inc/l13/D_L13_001869B0.inc"
};

Mission D_L13_00186A50[] DATA_SECTION(D_L13_00186A50) = {
#include "data_inc/l13/D_L13_00186A50.inc"
};

MapIcon D_L13_00186B90[] DATA_SECTION(D_L13_00186B90) = {
#include "data_inc/l13/D_L13_00186B90.inc"
};

Mission D_L13_00186CA8[] DATA_SECTION(D_L13_00186CA8) = {
#include "data_inc/l13/D_L13_00186CA8.inc"
};

MapIcon D_L13_00186DC0[] DATA_SECTION(D_L13_00186DC0) = {
#include "data_inc/l13/D_L13_00186DC0.inc"
};

Mission D_L13_00186EB0[] DATA_SECTION(D_L13_00186EB0) = {
#include "data_inc/l13/D_L13_00186EB0.inc"
};

MapIcon D_L13_00186FC8[] DATA_SECTION(D_L13_00186FC8) = {
#include "data_inc/l13/D_L13_00186FC8.inc"
};

Mission D_L13_00187090[] DATA_SECTION(D_L13_00187090) = {
#include "data_inc/l13/D_L13_00187090.inc"
};

MapIcon D_L13_00187108[] DATA_SECTION(D_L13_00187108) = {
#include "data_inc/l13/D_L13_00187108.inc"
};

Mission D_L13_001871A8[] DATA_SECTION(D_L13_001871A8) = {
#include "data_inc/l13/D_L13_001871A8.inc"
};

u32 D_L13_001871F8[] DATA_SECTION(D_L13_001871F8) = {
#include "data_inc/l13/D_L13_001871F8.inc"
};

u32 D_L13_0018FFE8[5] DATA_SECTION(D_L13_0018FFE8) = {0};

u32 D_L13_0018FFFC DATA_SECTION(D_L13_0018FFFC) = 0;

u16 D_L13_00190000 DATA_SECTION(D_L13_00190000) = 0;

u8 D_L13_00190002[3] DATA_SECTION(D_L13_00190002) = {0};

u8 D_L13_00190005 DATA_SECTION(D_L13_00190005) = 0;

u8 D_L13_00190006[7] DATA_SECTION(D_L13_00190006) = {0};

u8 D_L13_0019000D[7] DATA_SECTION(D_L13_0019000D) = {0};

u8 D_L13_00190014[3] DATA_SECTION(D_L13_00190014) = {0};

u8 D_L13_00190017[2] DATA_SECTION(D_L13_00190017) = {0};

u8 D_L13_00190019[8] DATA_SECTION(D_L13_00190019) = {0};

u8 D_L13_00190021[15] DATA_SECTION(D_L13_00190021) = {0};

u8 D_L13_00190030[9] DATA_SECTION(D_L13_00190030) = {0};

u8 D_L13_00190039[65479] DATA_SECTION(D_L13_00190039) = {0};

u16 D_L13_001A0000[3] DATA_SECTION(D_L13_001A0000) = {0};

u8 D_L13_001A0006[3] DATA_SECTION(D_L13_001A0006) = {0};

u8 D_L13_001A0009[8] DATA_SECTION(D_L13_001A0009) = {0};

u8 D_L13_001A0011[9] DATA_SECTION(D_L13_001A0011) = {0};

u16 D_L13_001A001A DATA_SECTION(D_L13_001A001A) = 0;

u32 D_L13_001A001C[2] DATA_SECTION(D_L13_001A001C) = {0};

u8 D_L13_001A0024 DATA_SECTION(D_L13_001A0024) = 0;

u8 D_L13_001A0025[10] DATA_SECTION(D_L13_001A0025) = {0};

u8 D_L13_001A002F[48657] DATA_SECTION(D_L13_001A002F) = {0};

u32 gemlik_moby_groups[4208] DATA_SECTION(D_L13_001ABE40) = {0};

u16 D_L13_001B0000 DATA_SECTION(D_L13_001B0000) = 0;

u8 D_L13_001B0002[5] DATA_SECTION(D_L13_001B0002) = {0};

u8 D_L13_001B0007[4] DATA_SECTION(D_L13_001B0007) = {0};

u8 D_L13_001B000B[14] DATA_SECTION(D_L13_001B000B) = {0};

u8 D_L13_001B0019[2] DATA_SECTION(D_L13_001B0019) = {0};

u8 D_L13_001B001B[5] DATA_SECTION(D_L13_001B001B) = {0};

u16 D_L13_001B0020[3] DATA_SECTION(D_L13_001B0020) = {0};

u16 D_L13_001B0026[] DATA_SECTION(D_L13_001B0026) = {
#include "data_inc/l13/D_L13_001B0026.inc"
};

u32 gemlik_paths[240] DATA_SECTION(D_L13_001B0AB0) = {0};

DialogStep D_L13_001B0E70[] DATA_SECTION(D_L13_001B0E70) = {
#include "data_inc/l13/D_L13_001B0E70.inc"
};
DATA_ALIGNMENT(D_L13_001B0E70, u32);

DialogStep D_L13_001B0F00[] DATA_SECTION(D_L13_001B0F00) = {
#include "data_inc/l13/D_L13_001B0F00.inc"
};
DATA_ALIGNMENT(D_L13_001B0F00, u32);

DialogStep D_L13_001B0F90[] DATA_SECTION(D_L13_001B0F90) = {
#include "data_inc/l13/D_L13_001B0F90.inc"
};
DATA_ALIGNMENT(D_L13_001B0F90, u32);

DialogStep D_L13_001B0FE8[] DATA_SECTION(D_L13_001B0FE8) = {
#include "data_inc/l13/D_L13_001B0FE8.inc"
};
DATA_ALIGNMENT(D_L13_001B0FE8, u32);

DialogStep D_L13_001B1040[] DATA_SECTION(D_L13_001B1040) = {
#include "data_inc/l13/D_L13_001B1040.inc"
};
DATA_ALIGNMENT(D_L13_001B1040, u32);

DialogStep D_L13_001B1098[] DATA_SECTION(D_L13_001B1098) = {
#include "data_inc/l13/D_L13_001B1098.inc"
};
DATA_ALIGNMENT(D_L13_001B1098, u32);

DialogStep D_L13_001B10F0[] DATA_SECTION(D_L13_001B10F0) = {
#include "data_inc/l13/D_L13_001B10F0.inc"
};

DialogStep D_L13_001B1160[] DATA_SECTION(D_L13_001B1160) = {
#include "data_inc/l13/D_L13_001B1160.inc"
};

DialogStep D_L13_001B11D0[] DATA_SECTION(D_L13_001B11D0) = {
#include "data_inc/l13/D_L13_001B11D0.inc"
};
DATA_ALIGNMENT(D_L13_001B11D0, u32);

DialogStep D_L13_001B1260[] DATA_SECTION(D_L13_001B1260) = {
#include "data_inc/l13/D_L13_001B1260.inc"
};

DialogStep D_L13_001B1308[] DATA_SECTION(D_L13_001B1308) = {
#include "data_inc/l13/D_L13_001B1308.inc"
};
DATA_ALIGNMENT(D_L13_001B1308, u32);

DialogStep D_L13_001B1398[] DATA_SECTION(D_L13_001B1398) = {
#include "data_inc/l13/D_L13_001B1398.inc"
};
DATA_ALIGNMENT(D_L13_001B1398, u32);

DialogStep D_L13_001B13F0[] DATA_SECTION(D_L13_001B13F0) = {
#include "data_inc/l13/D_L13_001B13F0.inc"
};

DialogStep D_L13_001B1460[] DATA_SECTION(D_L13_001B1460) = {
#include "data_inc/l13/D_L13_001B1460.inc"
};
DATA_ALIGNMENT(D_L13_001B1460, u32);

DialogStep D_L13_001B14F0[] DATA_SECTION(D_L13_001B14F0) = {
#include "data_inc/l13/D_L13_001B14F0.inc"
};
DATA_ALIGNMENT(D_L13_001B14F0, u32);

DialogStep D_L13_001B1580[] DATA_SECTION(D_L13_001B1580) = {
#include "data_inc/l13/D_L13_001B1580.inc"
};
DATA_ALIGNMENT(D_L13_001B1580, u32);

DialogStep D_L13_001B15D8[] DATA_SECTION(D_L13_001B15D8) = {
#include "data_inc/l13/D_L13_001B15D8.inc"
};
DATA_ALIGNMENT(D_L13_001B15D8, u32);

DialogStep D_L13_001B1630[] DATA_SECTION(D_L13_001B1630) = {
#include "data_inc/l13/D_L13_001B1630.inc"
};
DATA_ALIGNMENT(D_L13_001B1630, u32);

DialogStep D_L13_001B1688[] DATA_SECTION(D_L13_001B1688) = {
#include "data_inc/l13/D_L13_001B1688.inc"
};
DATA_ALIGNMENT(D_L13_001B1688, u32);

DialogStep D_L13_001B16E0 DATA_SECTION(D_L13_001B16E0) = {
#include "data_inc/l13/D_L13_001B16E0.inc"
};
DATA_ALIGNMENT(D_L13_001B16E0, u32);

DialogStep D_L13_001B1700[] DATA_SECTION(D_L13_001B1700) = {
#include "data_inc/l13/D_L13_001B1700.inc"
};
DATA_ALIGNMENT(D_L13_001B1700, u32);

DialogStep D_L13_001B1790[] DATA_SECTION(D_L13_001B1790) = {
#include "data_inc/l13/D_L13_001B1790.inc"
};
DATA_ALIGNMENT(D_L13_001B1790, u32);

DialogStep D_L13_001B1820[] DATA_SECTION(D_L13_001B1820) = {
#include "data_inc/l13/D_L13_001B1820.inc"
};

DialogStep D_L13_001B1858 DATA_SECTION(D_L13_001B1858) = {
#include "data_inc/l13/D_L13_001B1858.inc"
};
DATA_ALIGNMENT(D_L13_001B1858, u32);

DialogStep D_L13_001B1878[] DATA_SECTION(D_L13_001B1878) = {
#include "data_inc/l13/D_L13_001B1878.inc"
};
DATA_ALIGNMENT(D_L13_001B1878, u32);

DialogStep D_L13_001B1908[] DATA_SECTION(D_L13_001B1908) = {
#include "data_inc/l13/D_L13_001B1908.inc"
};
DATA_ALIGNMENT(D_L13_001B1908, u32);

DialogStep D_L13_001B1960[] DATA_SECTION(D_L13_001B1960) = {
#include "data_inc/l13/D_L13_001B1960.inc"
};
DATA_ALIGNMENT(D_L13_001B1960, u32);

DialogStep D_L13_001B19B8[] DATA_SECTION(D_L13_001B19B8) = {
#include "data_inc/l13/D_L13_001B19B8.inc"
};
DATA_ALIGNMENT(D_L13_001B19B8, u32);

DialogStep D_L13_001B1A10[] DATA_SECTION(D_L13_001B1A10) = {
#include "data_inc/l13/D_L13_001B1A10.inc"
};
DATA_ALIGNMENT(D_L13_001B1A10, u32);

DialogStep D_L13_001B1A68[] DATA_SECTION(D_L13_001B1A68) = {
#include "data_inc/l13/D_L13_001B1A68.inc"
};
DATA_ALIGNMENT(D_L13_001B1A68, u32);

DialogStep D_L13_001B1AC0[] DATA_SECTION(D_L13_001B1AC0) = {
#include "data_inc/l13/D_L13_001B1AC0.inc"
};
DATA_ALIGNMENT(D_L13_001B1AC0, u32);

DialogStep D_L13_001B1B18[] DATA_SECTION(D_L13_001B1B18) = {
#include "data_inc/l13/D_L13_001B1B18.inc"
};
DATA_ALIGNMENT(D_L13_001B1B18, u32);

DialogStep D_L13_001B1B70[] DATA_SECTION(D_L13_001B1B70) = {
#include "data_inc/l13/D_L13_001B1B70.inc"
};
DATA_ALIGNMENT(D_L13_001B1B70, u32);

DialogStep D_L13_001B1BC8[] DATA_SECTION(D_L13_001B1BC8) = {
#include "data_inc/l13/D_L13_001B1BC8.inc"
};
DATA_ALIGNMENT(D_L13_001B1BC8, u32);

u32 D_L13_001B1C20[] DATA_SECTION(D_L13_001B1C20) = {
#include "data_inc/l13/D_L13_001B1C20.inc"
};

u32 gemlik_part_type_textures[68] DATA_SECTION(D_L13_001B2680) = {0};

u32 gemlik_part_type68_textures[] DATA_SECTION(D_L13_001B2790) = {
#include "data_inc/l13/D_L13_001B2790.inc"
};

u32 D_L13_001B29F8[] DATA_SECTION(D_L13_001B29F8) = {
#include "data_inc/l13/D_L13_001B29F8.inc"
};

MenuTextItem D_L13_001B2A78[] DATA_SECTION(D_L13_001B2A78) = {
#include "data_inc/l13/D_L13_001B2A78.inc"
};
DATA_ALIGNMENT(D_L13_001B2A78, u32);

MenuListScreen D_L13_001B2AA0 DATA_SECTION(D_L13_001B2AA0) = {
#include "data_inc/l13/D_L13_001B2AA0.inc"
};

char D_L13_001B2AF0[24] DATA_SECTION(D_L13_001B2AF0) =
#include "data_inc/l13/D_L13_001B2AF0.inc"
    ;

MenuTextItem D_L13_001B2B08[] DATA_SECTION(D_L13_001B2B08) = {
#include "data_inc/l13/D_L13_001B2B08.inc"
};

MenuListScreen D_L13_001B2B38 DATA_SECTION(D_L13_001B2B38) = {
#include "data_inc/l13/D_L13_001B2B38.inc"
};

MenuPage D_L13_001B2B88 DATA_SECTION(D_L13_001B2B88) = {
#include "data_inc/l13/D_L13_001B2B88.inc"
};

MenuTextItem D_L13_001B2C10[] DATA_SECTION(D_L13_001B2C10) = {
#include "data_inc/l13/D_L13_001B2C10.inc"
};

MenuTextItem D_L13_001B2C28[] DATA_SECTION(D_L13_001B2C28) = {
#include "data_inc/l13/D_L13_001B2C28.inc"
};

MenuTextItem D_L13_001B2C40[] DATA_SECTION(D_L13_001B2C40) = {
#include "data_inc/l13/D_L13_001B2C40.inc"
};

MenuTextItem D_L13_001B2C58[] DATA_SECTION(D_L13_001B2C58) = {
#include "data_inc/l13/D_L13_001B2C58.inc"
};

MenuTextItem D_L13_001B2C70[] DATA_SECTION(D_L13_001B2C70) = {
#include "data_inc/l13/D_L13_001B2C70.inc"
};

MenuTextItem D_L13_001B2C88[] DATA_SECTION(D_L13_001B2C88) = {
#include "data_inc/l13/D_L13_001B2C88.inc"
};

MenuTextItem D_L13_001B2CA0[] DATA_SECTION(D_L13_001B2CA0) = {
#include "data_inc/l13/D_L13_001B2CA0.inc"
};

MenuListScreen D_L13_001B2CB8 DATA_SECTION(D_L13_001B2CB8) = {
#include "data_inc/l13/D_L13_001B2CB8.inc"
};

MenuListScreen D_L13_001B2D08 DATA_SECTION(D_L13_001B2D08) = {
#include "data_inc/l13/D_L13_001B2D08.inc"
};

MenuListScreen D_L13_001B2D58 DATA_SECTION(D_L13_001B2D58) = {
#include "data_inc/l13/D_L13_001B2D58.inc"
};

MenuListScreen D_L13_001B2DA8 DATA_SECTION(D_L13_001B2DA8) = {
#include "data_inc/l13/D_L13_001B2DA8.inc"
};

MenuListScreen D_L13_001B2DF8 DATA_SECTION(D_L13_001B2DF8) = {
#include "data_inc/l13/D_L13_001B2DF8.inc"
};

MenuListScreen D_L13_001B2E48 DATA_SECTION(D_L13_001B2E48) = {
#include "data_inc/l13/D_L13_001B2E48.inc"
};

MenuListScreen D_L13_001B2E98 DATA_SECTION(D_L13_001B2E98) = {
#include "data_inc/l13/D_L13_001B2E98.inc"
};

MenuPage D_L13_001B2EE8 DATA_SECTION(D_L13_001B2EE8) = {
#include "data_inc/l13/D_L13_001B2EE8.inc"
};

MenuLabelScreen D_L13_001B2F70 DATA_SECTION(D_L13_001B2F70) = {
#include "data_inc/l13/D_L13_001B2F70.inc"
};

MenuLabelScreen D_L13_001B2FC8 DATA_SECTION(D_L13_001B2FC8) = {
#include "data_inc/l13/D_L13_001B2FC8.inc"
};

MenuLabelScreen D_L13_001B3020 DATA_SECTION(D_L13_001B3020) = {
#include "data_inc/l13/D_L13_001B3020.inc"
};

MenuLabelScreen D_L13_001B3078 DATA_SECTION(D_L13_001B3078) = {
#include "data_inc/l13/D_L13_001B3078.inc"
};

MenuLabelScreen D_L13_001B30D0 DATA_SECTION(D_L13_001B30D0) = {
#include "data_inc/l13/D_L13_001B30D0.inc"
};

MenuLabelScreen D_L13_001B3128 DATA_SECTION(D_L13_001B3128) = {
#include "data_inc/l13/D_L13_001B3128.inc"
};

u32 D_L13_001B3180[] DATA_SECTION(D_L13_001B3180) = {
#include "data_inc/l13/D_L13_001B3180.inc"
};

u32 D_L13_001B31E8[] DATA_SECTION(D_L13_001B31E8) = {
#include "data_inc/l13/D_L13_001B31E8.inc"
};

u32 D_L13_001B3250[] DATA_SECTION(D_L13_001B3250) = {
#include "data_inc/l13/D_L13_001B3250.inc"
};

u32 D_L13_001B32B8[] DATA_SECTION(D_L13_001B32B8) = {
#include "data_inc/l13/D_L13_001B32B8.inc"
};

MenuGridCell D_L13_001B3320[] DATA_SECTION(D_L13_001B3320) = {
#include "data_inc/l13/D_L13_001B3320.inc"
};
DATA_ALIGNMENT(D_L13_001B3320, u32);

MenuGridCell D_L13_001B3360[] DATA_SECTION(D_L13_001B3360) = {
#include "data_inc/l13/D_L13_001B3360.inc"
};
DATA_ALIGNMENT(D_L13_001B3360, u16);

MenuGridCell D_L13_001B3380[] DATA_SECTION(D_L13_001B3380) = {
#include "data_inc/l13/D_L13_001B3380.inc"
};
DATA_ALIGNMENT(D_L13_001B3380, u16);

MenuGridCell D_L13_001B33A0[] DATA_SECTION(D_L13_001B33A0) = {
#include "data_inc/l13/D_L13_001B33A0.inc"
};
DATA_ALIGNMENT(D_L13_001B33A0, u32);

MenuPage D_L13_001B33B8 DATA_SECTION(D_L13_001B33B8) = {
#include "data_inc/l13/D_L13_001B33B8.inc"
};

MenuLabelScreen D_L13_001B3440 DATA_SECTION(D_L13_001B3440) = {
#include "data_inc/l13/D_L13_001B3440.inc"
};

u32 D_L13_001B3498[] DATA_SECTION(D_L13_001B3498) = {
#include "data_inc/l13/D_L13_001B3498.inc"
};

u32 D_L13_001B3558[] DATA_SECTION(D_L13_001B3558) = {
#include "data_inc/l13/D_L13_001B3558.inc"
};

u32 D_L13_001B3680[] DATA_SECTION(D_L13_001B3680) = {
#include "data_inc/l13/D_L13_001B3680.inc"
};

u32 D_L13_001B3740[] DATA_SECTION(D_L13_001B3740) = {
#include "data_inc/l13/D_L13_001B3740.inc"
};

MenuTextItem D_L13_001B37A8[] DATA_SECTION(D_L13_001B37A8) = {
#include "data_inc/l13/D_L13_001B37A8.inc"
};
DATA_ALIGNMENT(D_L13_001B37A8, u32);

MenuListScreen D_L13_001B37D0 DATA_SECTION(D_L13_001B37D0) = {
#include "data_inc/l13/D_L13_001B37D0.inc"
};

MenuGridCell D_L13_001B3820[] DATA_SECTION(D_L13_001B3820) = {
#include "data_inc/l13/D_L13_001B3820.inc"
};
DATA_ALIGNMENT(D_L13_001B3820, u16);

MenuPage D_L13_001B38B8 DATA_SECTION(D_L13_001B38B8) = {
#include "data_inc/l13/D_L13_001B38B8.inc"
};

MenuLabelScreen D_L13_001B3940 DATA_SECTION(D_L13_001B3940) = {
#include "data_inc/l13/D_L13_001B3940.inc"
};

u32 D_L13_001B3998[] DATA_SECTION(D_L13_001B3998) = {
#include "data_inc/l13/D_L13_001B3998.inc"
};

u32 D_L13_001B3A00[] DATA_SECTION(D_L13_001B3A00) = {
#include "data_inc/l13/D_L13_001B3A00.inc"
};

u32 D_L13_001B3A68[] DATA_SECTION(D_L13_001B3A68) = {
#include "data_inc/l13/D_L13_001B3A68.inc"
};

MenuPage D_L13_001B3B18 DATA_SECTION(D_L13_001B3B18) = {
#include "data_inc/l13/D_L13_001B3B18.inc"
};

MenuLabelScreen D_L13_001B3BA0 DATA_SECTION(D_L13_001B3BA0) = {
#include "data_inc/l13/D_L13_001B3BA0.inc"
};

MenuLabelScreen D_L13_001B3BF8 DATA_SECTION(D_L13_001B3BF8) = {
#include "data_inc/l13/D_L13_001B3BF8.inc"
};

u32 D_L13_001B3C50[] DATA_SECTION(D_L13_001B3C50) = {
#include "data_inc/l13/D_L13_001B3C50.inc"
};

u32 D_L13_001B3CB8[] DATA_SECTION(D_L13_001B3CB8) = {
#include "data_inc/l13/D_L13_001B3CB8.inc"
};

u32 D_L13_001B3D20[] DATA_SECTION(D_L13_001B3D20) = {
#include "data_inc/l13/D_L13_001B3D20.inc"
};

MenuStreamScreen D_L13_001B3E00 DATA_SECTION(D_L13_001B3E00) = {
#include "data_inc/l13/D_L13_001B3E00.inc"
};

MenuLabelScreen D_L13_001B3E68 DATA_SECTION(D_L13_001B3E68) = {
#include "data_inc/l13/D_L13_001B3E68.inc"
};

u32 D_L13_001B3EC0[] DATA_SECTION(D_L13_001B3EC0) = {
#include "data_inc/l13/D_L13_001B3EC0.inc"
};

MenuLabelScreen D_L13_001B3F40 DATA_SECTION(D_L13_001B3F40) = {
#include "data_inc/l13/D_L13_001B3F40.inc"
};

MenuPage D_L13_001B3F98 DATA_SECTION(D_L13_001B3F98) = {
#include "data_inc/l13/D_L13_001B3F98.inc"
};

MenuStreamScreen D_L13_001B4020 DATA_SECTION(D_L13_001B4020) = {
#include "data_inc/l13/D_L13_001B4020.inc"
};

MenuLabelScreen D_L13_001B4088 DATA_SECTION(D_L13_001B4088) = {
#include "data_inc/l13/D_L13_001B4088.inc"
};

MenuTextItem D_L13_001B40E0[] DATA_SECTION(D_L13_001B40E0) = {
#include "data_inc/l13/D_L13_001B40E0.inc"
};

u32 D_L13_001B4128[] DATA_SECTION(D_L13_001B4128) = {
#include "data_inc/l13/D_L13_001B4128.inc"
};

MenuLabelScreen D_L13_001B4140 DATA_SECTION(D_L13_001B4140) = {
#include "data_inc/l13/D_L13_001B4140.inc"
};

MenuListScreen D_L13_001B4198 DATA_SECTION(D_L13_001B4198) = {
#include "data_inc/l13/D_L13_001B4198.inc"
};

MenuTextItem D_L13_001B41E8[] DATA_SECTION(D_L13_001B41E8) = {
#include "data_inc/l13/D_L13_001B41E8.inc"
};
DATA_ALIGNMENT(D_L13_001B41E8, u32);

MenuListScreen D_L13_001B4210 DATA_SECTION(D_L13_001B4210) = {
#include "data_inc/l13/D_L13_001B4210.inc"
};

MenuPage D_L13_001B4260 DATA_SECTION(D_L13_001B4260) = {
#include "data_inc/l13/D_L13_001B4260.inc"
};

MenuLabelScreen D_L13_001B42E8 DATA_SECTION(D_L13_001B42E8) = {
#include "data_inc/l13/D_L13_001B42E8.inc"
};

MenuTextItem D_L13_001B4340[] DATA_SECTION(D_L13_001B4340) = {
#include "data_inc/l13/D_L13_001B4340.inc"
};
DATA_ALIGNMENT(D_L13_001B4340, u32);

MenuListScreen D_L13_001B4A58 DATA_SECTION(D_L13_001B4A58) = {
#include "data_inc/l13/D_L13_001B4A58.inc"
};

MenuLabelScreen D_L13_001B4AA8 DATA_SECTION(D_L13_001B4AA8) = {
#include "data_inc/l13/D_L13_001B4AA8.inc"
};

MenuPage D_L13_001B4B00 DATA_SECTION(D_L13_001B4B00) = {
#include "data_inc/l13/D_L13_001B4B00.inc"
};

MenuLabelScreen D_L13_001B4B88 DATA_SECTION(D_L13_001B4B88) = {
#include "data_inc/l13/D_L13_001B4B88.inc"
};

u32 D_L13_001B4BE0[] DATA_SECTION(D_L13_001B4BE0) = {
#include "data_inc/l13/D_L13_001B4BE0.inc"
};

MenuPage D_L13_001B4C48 DATA_SECTION(D_L13_001B4C48) = {
#include "data_inc/l13/D_L13_001B4C48.inc"
};

MenuLabelScreen D_L13_001B4CD0 DATA_SECTION(D_L13_001B4CD0) = {
#include "data_inc/l13/D_L13_001B4CD0.inc"
};

u32 D_L13_001B4D28[] DATA_SECTION(D_L13_001B4D28) = {
#include "data_inc/l13/D_L13_001B4D28.inc"
};

MenuListScreen D_L13_001B4E40 DATA_SECTION(D_L13_001B4E40) = {
#include "data_inc/l13/D_L13_001B4E40.inc"
};

MenuStreamScreen D_L13_001B4E90 DATA_SECTION(D_L13_001B4E90) = {
#include "data_inc/l13/D_L13_001B4E90.inc"
};

MenuLabelScreen D_L13_001B4EF8 DATA_SECTION(D_L13_001B4EF8) = {
#include "data_inc/l13/D_L13_001B4EF8.inc"
};

MenuPage D_L13_001B4F50 DATA_SECTION(D_L13_001B4F50) = {
#include "data_inc/l13/D_L13_001B4F50.inc"
};

MenuLabelScreen D_L13_001B4FD8 DATA_SECTION(D_L13_001B4FD8) = {
#include "data_inc/l13/D_L13_001B4FD8.inc"
};

MenuStreamScreen D_L13_001B5030 DATA_SECTION(D_L13_001B5030) = {
#include "data_inc/l13/D_L13_001B5030.inc"
};

MenuTextItem D_L13_001B5098[] DATA_SECTION(D_L13_001B5098) = {
#include "data_inc/l13/D_L13_001B5098.inc"
};

MenuListScreen D_L13_001B50F8 DATA_SECTION(D_L13_001B50F8) = {
#include "data_inc/l13/D_L13_001B50F8.inc"
};

u32 D_L13_001B5148[] DATA_SECTION(D_L13_001B5148) = {
#include "data_inc/l13/D_L13_001B5148.inc"
};

MenuLabelScreen D_L13_001B5168 DATA_SECTION(D_L13_001B5168) = {
#include "data_inc/l13/D_L13_001B5168.inc"
};

MenuPage D_L13_001B51C0 DATA_SECTION(D_L13_001B51C0) = {
#include "data_inc/l13/D_L13_001B51C0.inc"
};

MenuLabelScreen D_L13_001B5248 DATA_SECTION(D_L13_001B5248) = {
#include "data_inc/l13/D_L13_001B5248.inc"
};

u32 D_L13_001B52A0[] DATA_SECTION(D_L13_001B52A0) = {
#include "data_inc/l13/D_L13_001B52A0.inc"
};

u32 D_L13_001B52E0[] DATA_SECTION(D_L13_001B52E0) = {
#include "data_inc/l13/D_L13_001B52E0.inc"
};

MenuPage D_L13_001B5320 DATA_SECTION(D_L13_001B5320) = {
#include "data_inc/l13/D_L13_001B5320.inc"
};

MenuLabelScreen D_L13_001B53A8 DATA_SECTION(D_L13_001B53A8) = {
#include "data_inc/l13/D_L13_001B53A8.inc"
};

u32 D_L13_001B5400[] DATA_SECTION(D_L13_001B5400) = {
#include "data_inc/l13/D_L13_001B5400.inc"
};

MenuStreamScreen D_L13_001B5468 DATA_SECTION(D_L13_001B5468) = {
#include "data_inc/l13/D_L13_001B5468.inc"
};

MenuLabelScreen D_L13_001B54D0 DATA_SECTION(D_L13_001B54D0) = {
#include "data_inc/l13/D_L13_001B54D0.inc"
};

u32 D_L13_001B5528[] DATA_SECTION(D_L13_001B5528) = {
#include "data_inc/l13/D_L13_001B5528.inc"
};

u32 D_L13_001B55E8[] DATA_SECTION(D_L13_001B55E8) = {
#include "data_inc/l13/D_L13_001B55E8.inc"
};

MenuPage D_L13_001B56A8 DATA_SECTION(D_L13_001B56A8) = {
#include "data_inc/l13/D_L13_001B56A8.inc"
};

MenuLabelScreen D_L13_001B5730 DATA_SECTION(D_L13_001B5730) = {
#include "data_inc/l13/D_L13_001B5730.inc"
};

u32 D_L13_001B5788[] DATA_SECTION(D_L13_001B5788) = {
#include "data_inc/l13/D_L13_001B5788.inc"
};

MenuStreamScreen D_L13_001B57F0 DATA_SECTION(D_L13_001B57F0) = {
#include "data_inc/l13/D_L13_001B57F0.inc"
};

MenuLabelScreen D_L13_001B5858 DATA_SECTION(D_L13_001B5858) = {
#include "data_inc/l13/D_L13_001B5858.inc"
};

MenuLabelScreen D_L13_001B58B0 DATA_SECTION(D_L13_001B58B0) = {
#include "data_inc/l13/D_L13_001B58B0.inc"
};

MenuPage D_L13_001B5908 DATA_SECTION(D_L13_001B5908) = {
#include "data_inc/l13/D_L13_001B5908.inc"
};

MenuLabelScreen D_L13_001B5990 DATA_SECTION(D_L13_001B5990) = {
#include "data_inc/l13/D_L13_001B5990.inc"
};

MenuTextItem D_L13_001B59E8[] DATA_SECTION(D_L13_001B59E8) = {
#include "data_inc/l13/D_L13_001B59E8.inc"
};
DATA_ALIGNMENT(D_L13_001B59E8, u32);

u32 D_L13_001B5A10[] DATA_SECTION(D_L13_001B5A10) = {
#include "data_inc/l13/D_L13_001B5A10.inc"
};

MenuLabelScreen D_L13_001B5AD8 DATA_SECTION(D_L13_001B5AD8) = {
#include "data_inc/l13/D_L13_001B5AD8.inc"
};

u32 D_L13_001B5B30[] DATA_SECTION(D_L13_001B5B30) = {
#include "data_inc/l13/D_L13_001B5B30.inc"
};

u32 D_L13_001B5B58[] DATA_SECTION(D_L13_001B5B58) = {
#include "data_inc/l13/D_L13_001B5B58.inc"
};

MenuPage D_L13_001B5B98 DATA_SECTION(D_L13_001B5B98) = {
#include "data_inc/l13/D_L13_001B5B98.inc"
};

MenuLabelScreen D_L13_001B5C20 DATA_SECTION(D_L13_001B5C20) = {
#include "data_inc/l13/D_L13_001B5C20.inc"
};

u32 D_L13_001B5C78[] DATA_SECTION(D_L13_001B5C78) = {
#include "data_inc/l13/D_L13_001B5C78.inc"
};

MenuPage D_L13_001B5CC8 DATA_SECTION(D_L13_001B5CC8) = {
#include "data_inc/l13/D_L13_001B5CC8.inc"
};

u32 D_L13_001B5D50[] DATA_SECTION(D_L13_001B5D50) = {
#include "data_inc/l13/D_L13_001B5D50.inc"
};

MenuLabelScreen D_L13_001B5DD8 DATA_SECTION(D_L13_001B5DD8) = {
#include "data_inc/l13/D_L13_001B5DD8.inc"
};

MenuLabelScreen D_L13_001B5E30 DATA_SECTION(D_L13_001B5E30) = {
#include "data_inc/l13/D_L13_001B5E30.inc"
};

u32 D_L13_001B5E88[] DATA_SECTION(D_L13_001B5E88) = {
#include "data_inc/l13/D_L13_001B5E88.inc"
};

u32 D_L13_001B5EE0[] DATA_SECTION(D_L13_001B5EE0) = {
#include "data_inc/l13/D_L13_001B5EE0.inc"
};

u32 D_L13_001B5F30[] DATA_SECTION(D_L13_001B5F30) = {
#include "data_inc/l13/D_L13_001B5F30.inc"
};

MenuTextItem D_L13_001B5F80[] DATA_SECTION(D_L13_001B5F80) = {
#include "data_inc/l13/D_L13_001B5F80.inc"
};
DATA_ALIGNMENT(D_L13_001B5F80, u32);

MenuListScreen D_L13_001B5FA8 DATA_SECTION(D_L13_001B5FA8) = {
#include "data_inc/l13/D_L13_001B5FA8.inc"
};

MenuStreamScreen D_L13_001B5FF8 DATA_SECTION(D_L13_001B5FF8) = {
#include "data_inc/l13/D_L13_001B5FF8.inc"
};

MenuPage D_L13_001B6060 DATA_SECTION(D_L13_001B6060) = {
#include "data_inc/l13/D_L13_001B6060.inc"
};

MenuLabelScreen D_L13_001B60E8 DATA_SECTION(D_L13_001B60E8) = {
#include "data_inc/l13/D_L13_001B60E8.inc"
};

u32 D_L13_001B6140[] DATA_SECTION(D_L13_001B6140) = {
#include "data_inc/l13/D_L13_001B6140.inc"
};

u32 D_L13_001B61A0[] DATA_SECTION(D_L13_001B61A0) = {
#include "data_inc/l13/D_L13_001B61A0.inc"
};

MenuPage D_L13_001B61E0 DATA_SECTION(D_L13_001B61E0) = {
#include "data_inc/l13/D_L13_001B61E0.inc"
};

u32 D_L13_001B6268[] DATA_SECTION(D_L13_001B6268) = {
#include "data_inc/l13/D_L13_001B6268.inc"
};

MenuPage D_L13_001B62B8 DATA_SECTION(D_L13_001B62B8) = {
#include "data_inc/l13/D_L13_001B62B8.inc"
};

MenuLabelScreen D_L13_001B6340 DATA_SECTION(D_L13_001B6340) = {
#include "data_inc/l13/D_L13_001B6340.inc"
};

MenuStreamScreen D_L13_001B6398 DATA_SECTION(D_L13_001B6398) = {
#include "data_inc/l13/D_L13_001B6398.inc"
};

u32 D_L13_001B6400[] DATA_SECTION(D_L13_001B6400) = {
#include "data_inc/l13/D_L13_001B6400.inc"
};

u32 D_L13_001B6460[] DATA_SECTION(D_L13_001B6460) = {
#include "data_inc/l13/D_L13_001B6460.inc"
};

u32 D_L13_001B64C8[] DATA_SECTION(D_L13_001B64C8) = {
#include "data_inc/l13/D_L13_001B64C8.inc"
};

u32 D_L13_001B6588[] DATA_SECTION(D_L13_001B6588) = {
#include "data_inc/l13/D_L13_001B6588.inc"
};

MenuLabelScreen D_L13_001B65B0 DATA_SECTION(D_L13_001B65B0) = {
#include "data_inc/l13/D_L13_001B65B0.inc"
};

u32 D_L13_001B6608[] DATA_SECTION(D_L13_001B6608) = {
#include "data_inc/l13/D_L13_001B6608.inc"
};

MenuLabelScreen D_L13_001B6630 DATA_SECTION(D_L13_001B6630) = {
#include "data_inc/l13/D_L13_001B6630.inc"
};

MenuPage D_L13_001B6688 DATA_SECTION(D_L13_001B6688) = {
#include "data_inc/l13/D_L13_001B6688.inc"
};

MenuStreamScreen D_L13_001B6710 DATA_SECTION(D_L13_001B6710) = {
#include "data_inc/l13/D_L13_001B6710.inc"
};

u32 D_L13_001B6778[] DATA_SECTION(D_L13_001B6778) = {
#include "data_inc/l13/D_L13_001B6778.inc"
};

u32 D_L13_001B68B8[] DATA_SECTION(D_L13_001B68B8) = {
#include "data_inc/l13/D_L13_001B68B8.inc"
};

u32 D_L13_001B6960[] DATA_SECTION(D_L13_001B6960) = {
#include "data_inc/l13/D_L13_001B6960.inc"
};

u32 D_L13_001B6990[] DATA_SECTION(D_L13_001B6990) = {
#include "data_inc/l13/D_L13_001B6990.inc"
};

MenuListScreen D_L13_001B6A80 DATA_SECTION(D_L13_001B6A80) = {
#include "data_inc/l13/D_L13_001B6A80.inc"
};

u32 D_L13_001B6AD0[] DATA_SECTION(D_L13_001B6AD0) = {
#include "data_inc/l13/D_L13_001B6AD0.inc"
};

u32 D_L13_001B6B50[] DATA_SECTION(D_L13_001B6B50) = {
#include "data_inc/l13/D_L13_001B6B50.inc"
};

u32 D_L13_001B6BB8[] DATA_SECTION(D_L13_001B6BB8) = {
#include "data_inc/l13/D_L13_001B6BB8.inc"
};

u32 D_L13_001B6D00[] DATA_SECTION(D_L13_001B6D00) = {
#include "data_inc/l13/D_L13_001B6D00.inc"
};

u32 D_L13_001B6D50[] DATA_SECTION(D_L13_001B6D50) = {
#include "data_inc/l13/D_L13_001B6D50.inc"
};

MenuTextItem D_L13_001B6DA8[] DATA_SECTION(D_L13_001B6DA8) = {
#include "data_inc/l13/D_L13_001B6DA8.inc"
};
DATA_ALIGNMENT(D_L13_001B6DA8, u32);

MenuListScreen D_L13_001B6DD0 DATA_SECTION(D_L13_001B6DD0) = {
#include "data_inc/l13/D_L13_001B6DD0.inc"
};

MenuPage D_L13_001B6E20 DATA_SECTION(D_L13_001B6E20) = {
#include "data_inc/l13/D_L13_001B6E20.inc"
};

MenuLabelScreen D_L13_001B6EA8 DATA_SECTION(D_L13_001B6EA8) = {
#include "data_inc/l13/D_L13_001B6EA8.inc"
};

MenuTextItem D_L13_001B6F00[] DATA_SECTION(D_L13_001B6F00) = {
#include "data_inc/l13/D_L13_001B6F00.inc"
};

int D_L13_001B6F78[] DATA_SECTION(D_L13_001B6F78) = {
#include "data_inc/l13/D_L13_001B6F78.inc"
};

MenuLabelScreen D_L13_001B6FA0 DATA_SECTION(D_L13_001B6FA0) = {
#include "data_inc/l13/D_L13_001B6FA0.inc"
};

MenuListScreen D_L13_001B6FF8 DATA_SECTION(D_L13_001B6FF8) = {
#include "data_inc/l13/D_L13_001B6FF8.inc"
};

u32 D_L13_001B7048[] DATA_SECTION(D_L13_001B7048) = {
#include "data_inc/l13/D_L13_001B7048.inc"
};

MenuLabelScreen D_L13_001B71C0 DATA_SECTION(D_L13_001B71C0) = {
#include "data_inc/l13/D_L13_001B71C0.inc"
};

u32 D_L13_001B7218[] DATA_SECTION(D_L13_001B7218) = {
#include "data_inc/l13/D_L13_001B7218.inc"
};

MenuStreamScreen D_L13_001B7270 DATA_SECTION(D_L13_001B7270) = {
#include "data_inc/l13/D_L13_001B7270.inc"
};

MenuStreamScreen D_L13_001B72D8 DATA_SECTION(D_L13_001B72D8) = {
#include "data_inc/l13/D_L13_001B72D8.inc"
};

MenuPage D_L13_001B7340 DATA_SECTION(D_L13_001B7340) = {
#include "data_inc/l13/D_L13_001B7340.inc"
};

MenuLabelScreen D_L13_001B73C8 DATA_SECTION(D_L13_001B73C8) = {
#include "data_inc/l13/D_L13_001B73C8.inc"
};

u32 D_L13_001B7420[] DATA_SECTION(D_L13_001B7420) = {
#include "data_inc/l13/D_L13_001B7420.inc"
};

MenuStreamScreen D_L13_001B7478 DATA_SECTION(D_L13_001B7478) = {
#include "data_inc/l13/D_L13_001B7478.inc"
};

MenuTextItem D_L13_001B74E0[] DATA_SECTION(D_L13_001B74E0) = {
#include "data_inc/l13/D_L13_001B74E0.inc"
};
DATA_ALIGNMENT(D_L13_001B74E0, u32);

u32 D_L13_001B7658[] DATA_SECTION(D_L13_001B7658) = {
#include "data_inc/l13/D_L13_001B7658.inc"
};

MenuLabelScreen D_L13_001B7748 DATA_SECTION(D_L13_001B7748) = {
#include "data_inc/l13/D_L13_001B7748.inc"
};

MenuListScreen D_L13_001B77A0 DATA_SECTION(D_L13_001B77A0) = {
#include "data_inc/l13/D_L13_001B77A0.inc"
};

MenuPage D_L13_001B77F0 DATA_SECTION(D_L13_001B77F0) = {
#include "data_inc/l13/D_L13_001B77F0.inc"
};

u32 D_L13_001B7878[] DATA_SECTION(D_L13_001B7878) = {
#include "data_inc/l13/D_L13_001B7878.inc"
};

MenuTextItem D_L13_001B7938[] DATA_SECTION(D_L13_001B7938) = {
#include "data_inc/l13/D_L13_001B7938.inc"
};
DATA_ALIGNMENT(D_L13_001B7938, u32);

u32 D_L13_001B7960[] DATA_SECTION(D_L13_001B7960) = {
#include "data_inc/l13/D_L13_001B7960.inc"
};

u32 D_L13_001B7A60[] DATA_SECTION(D_L13_001B7A60) = {
#include "data_inc/l13/D_L13_001B7A60.inc"
};

u32 D_L13_001B7AB8[] DATA_SECTION(D_L13_001B7AB8) = {
#include "data_inc/l13/D_L13_001B7AB8.inc"
};

u32 D_L13_001B7B40[] DATA_SECTION(D_L13_001B7B40) = {
#include "data_inc/l13/D_L13_001B7B40.inc"
};

u32 D_L13_001B7B98[] DATA_SECTION(D_L13_001B7B98) = {
#include "data_inc/l13/D_L13_001B7B98.inc"
};

int D_L13_001B7BEC DATA_SECTION(D_L13_001B7BEC) = {0};

MenuStreamScreen D_L13_001B7BF0 DATA_SECTION(D_L13_001B7BF0) = {
#include "data_inc/l13/D_L13_001B7BF0.inc"
};

u32 D_L13_001B7C58[] DATA_SECTION(D_L13_001B7C58) = {
#include "data_inc/l13/D_L13_001B7C58.inc"
};

MenuStreamScreen D_L13_001B7CE0 DATA_SECTION(D_L13_001B7CE0) = {
#include "data_inc/l13/D_L13_001B7CE0.inc"
};

MenuLabelScreen D_L13_001B7D48 DATA_SECTION(D_L13_001B7D48) = {
#include "data_inc/l13/D_L13_001B7D48.inc"
};

MenuTextItem D_L13_001B7DA0[] DATA_SECTION(D_L13_001B7DA0) = {
#include "data_inc/l13/D_L13_001B7DA0.inc"
};

MenuListScreen D_L13_001B7DD0 DATA_SECTION(D_L13_001B7DD0) = {
#include "data_inc/l13/D_L13_001B7DD0.inc"
};

u32 D_L13_001B7E20[] DATA_SECTION(D_L13_001B7E20) = {
#include "data_inc/l13/D_L13_001B7E20.inc"
};

MenuLabelScreen D_L13_001B7E98 DATA_SECTION(D_L13_001B7E98) = {
#include "data_inc/l13/D_L13_001B7E98.inc"
};

MenuPage D_L13_001B7EF0 DATA_SECTION(D_L13_001B7EF0) = {
#include "data_inc/l13/D_L13_001B7EF0.inc"
};

MenuLabelScreen D_L13_001B7F78 DATA_SECTION(D_L13_001B7F78) = {
#include "data_inc/l13/D_L13_001B7F78.inc"
};

MenuTextItem D_L13_001B7FD0[] DATA_SECTION(D_L13_001B7FD0) = {
#include "data_inc/l13/D_L13_001B7FD0.inc"
};

MenuListScreen D_L13_001B8000 DATA_SECTION(D_L13_001B8000) = {
#include "data_inc/l13/D_L13_001B8000.inc"
};

MenuStreamScreen D_L13_001B8050 DATA_SECTION(D_L13_001B8050) = {
#include "data_inc/l13/D_L13_001B8050.inc"
};

MenuTextItem D_L13_001B80B8[] DATA_SECTION(D_L13_001B80B8) = {
#include "data_inc/l13/D_L13_001B80B8.inc"
};
DATA_ALIGNMENT(D_L13_001B80B8, u32);

MenuListScreen D_L13_001B80E0 DATA_SECTION(D_L13_001B80E0) = {
#include "data_inc/l13/D_L13_001B80E0.inc"
};

MenuPage D_L13_001B8130 DATA_SECTION(D_L13_001B8130) = {
#include "data_inc/l13/D_L13_001B8130.inc"
};

MenuLabelScreen D_L13_001B81B8 DATA_SECTION(D_L13_001B81B8) = {
#include "data_inc/l13/D_L13_001B81B8.inc"
};

MenuOption D_L13_001B8210[13] DATA_SECTION(D_L13_001B8210) = {0};
DATA_ALIGNMENT(D_L13_001B8210, u32);

u32 D_L13_001B8318[] DATA_SECTION(D_L13_001B8318) = {
#include "data_inc/l13/D_L13_001B8318.inc"
};

MenuTextItem D_L13_001B8358[] DATA_SECTION(D_L13_001B8358) = {
#include "data_inc/l13/D_L13_001B8358.inc"
};
DATA_ALIGNMENT(D_L13_001B8358, u32);

MenuListScreen D_L13_001B8380 DATA_SECTION(D_L13_001B8380) = {
#include "data_inc/l13/D_L13_001B8380.inc"
};

MenuPage D_L13_001B83D0 DATA_SECTION(D_L13_001B83D0) = {
#include "data_inc/l13/D_L13_001B83D0.inc"
};

MenuLabelScreen D_L13_001B8458 DATA_SECTION(D_L13_001B8458) = {
#include "data_inc/l13/D_L13_001B8458.inc"
};

MenuTextItem D_L13_001B84B0[] DATA_SECTION(D_L13_001B84B0) = {
#include "data_inc/l13/D_L13_001B84B0.inc"
};
DATA_ALIGNMENT(D_L13_001B84B0, u32);

MenuListScreen D_L13_001B84D8 DATA_SECTION(D_L13_001B84D8) = {
#include "data_inc/l13/D_L13_001B84D8.inc"
};

MenuTextItem D_L13_001B8528[] DATA_SECTION(D_L13_001B8528) = {
#include "data_inc/l13/D_L13_001B8528.inc"
};

MenuListScreen D_L13_001B8690 DATA_SECTION(D_L13_001B8690) = {
#include "data_inc/l13/D_L13_001B8690.inc"
};

MenuPage D_L13_001B86E0 DATA_SECTION(D_L13_001B86E0) = {
#include "data_inc/l13/D_L13_001B86E0.inc"
};

MenuLabelScreen D_L13_001B8768 DATA_SECTION(D_L13_001B8768) = {
#include "data_inc/l13/D_L13_001B8768.inc"
};

MenuTextItem D_L13_001B87C0[] DATA_SECTION(D_L13_001B87C0) = {
#include "data_inc/l13/D_L13_001B87C0.inc"
};

MenuTextItem D_L13_001B87F0[] DATA_SECTION(D_L13_001B87F0) = {
#include "data_inc/l13/D_L13_001B87F0.inc"
};
DATA_ALIGNMENT(D_L13_001B87F0, u32);

MenuTextItem D_L13_001B8848[] DATA_SECTION(D_L13_001B8848) = {
#include "data_inc/l13/D_L13_001B8848.inc"
};
DATA_ALIGNMENT(D_L13_001B8848, u32);

MenuTextItem D_L13_001B8888[] DATA_SECTION(D_L13_001B8888) = {
#include "data_inc/l13/D_L13_001B8888.inc"
};

MenuTextItem D_L13_001B88E8[] DATA_SECTION(D_L13_001B88E8) = {
#include "data_inc/l13/D_L13_001B88E8.inc"
};
DATA_ALIGNMENT(D_L13_001B88E8, u32);

MenuTextItem D_L13_001B8910[] DATA_SECTION(D_L13_001B8910) = {
#include "data_inc/l13/D_L13_001B8910.inc"
};

MenuTextItem D_L13_001B8958[] DATA_SECTION(D_L13_001B8958) = {
#include "data_inc/l13/D_L13_001B8958.inc"
};
DATA_ALIGNMENT(D_L13_001B8958, u32);

MenuTextItem D_L13_001B8980[] DATA_SECTION(D_L13_001B8980) = {
#include "data_inc/l13/D_L13_001B8980.inc"
};
DATA_ALIGNMENT(D_L13_001B8980, u32);

MenuTextItem D_L13_001B89C0[] DATA_SECTION(D_L13_001B89C0) = {
#include "data_inc/l13/D_L13_001B89C0.inc"
};

MenuTextItem D_L13_001B8A20[] DATA_SECTION(D_L13_001B8A20) = {
#include "data_inc/l13/D_L13_001B8A20.inc"
};
DATA_ALIGNMENT(D_L13_001B8A20, u32);

MenuTextItem D_L13_001B8A48[] DATA_SECTION(D_L13_001B8A48) = {
#include "data_inc/l13/D_L13_001B8A48.inc"
};
DATA_ALIGNMENT(D_L13_001B8A48, u32);

MenuTextItem D_L13_001B8AA0[] DATA_SECTION(D_L13_001B8AA0) = {
#include "data_inc/l13/D_L13_001B8AA0.inc"
};
DATA_ALIGNMENT(D_L13_001B8AA0, u32);

MenuTextItem D_L13_001B8AE0[] DATA_SECTION(D_L13_001B8AE0) = {
#include "data_inc/l13/D_L13_001B8AE0.inc"
};
DATA_ALIGNMENT(D_L13_001B8AE0, u32);

MenuTextItem D_L13_001B8B20[] DATA_SECTION(D_L13_001B8B20) = {
#include "data_inc/l13/D_L13_001B8B20.inc"
};

MenuTextItem D_L13_001B8B68[] DATA_SECTION(D_L13_001B8B68) = {
#include "data_inc/l13/D_L13_001B8B68.inc"
};

MenuTextItem D_L13_001B8BB0[] DATA_SECTION(D_L13_001B8BB0) = {
#include "data_inc/l13/D_L13_001B8BB0.inc"
};

u32 D_L13_001B8BE0[] DATA_SECTION(D_L13_001B8BE0) = {
#include "data_inc/l13/D_L13_001B8BE0.inc"
};

MenuListScreen D_L13_001B8C78 DATA_SECTION(D_L13_001B8C78) = {
#include "data_inc/l13/D_L13_001B8C78.inc"
};

MenuPage D_L13_001B8CC8 DATA_SECTION(D_L13_001B8CC8) = {
#include "data_inc/l13/D_L13_001B8CC8.inc"
};

MenuTextItem D_L13_001B8D50[] DATA_SECTION(D_L13_001B8D50) = {
#include "data_inc/l13/D_L13_001B8D50.inc"
};

MenuTextItem D_L13_001B8D68[] DATA_SECTION(D_L13_001B8D68) = {
#include "data_inc/l13/D_L13_001B8D68.inc"
};

MenuTextItem D_L13_001B8D80[] DATA_SECTION(D_L13_001B8D80) = {
#include "data_inc/l13/D_L13_001B8D80.inc"
};

MenuListScreen D_L13_001B8D98 DATA_SECTION(D_L13_001B8D98) = {
#include "data_inc/l13/D_L13_001B8D98.inc"
};

MenuListScreen D_L13_001B8DE8 DATA_SECTION(D_L13_001B8DE8) = {
#include "data_inc/l13/D_L13_001B8DE8.inc"
};

MenuListScreen D_L13_001B8E38 DATA_SECTION(D_L13_001B8E38) = {
#include "data_inc/l13/D_L13_001B8E38.inc"
};

u32 D_L13_001B8E88[] DATA_SECTION(D_L13_001B8E88) = {
#include "data_inc/l13/D_L13_001B8E88.inc"
};

MenuListScreen D_L13_001B8F68 DATA_SECTION(D_L13_001B8F68) = {
#include "data_inc/l13/D_L13_001B8F68.inc"
};

MenuPage D_L13_001B8FB8 DATA_SECTION(D_L13_001B8FB8) = {
#include "data_inc/l13/D_L13_001B8FB8.inc"
};

MenuPage D_L13_001B9040 DATA_SECTION(D_L13_001B9040) = {
#include "data_inc/l13/D_L13_001B9040.inc"
};

MenuLabelScreen D_L13_001B90C8 DATA_SECTION(D_L13_001B90C8) = {
#include "data_inc/l13/D_L13_001B90C8.inc"
};

MenuTextItem D_L13_001B9120[] DATA_SECTION(D_L13_001B9120) = {
#include "data_inc/l13/D_L13_001B9120.inc"
};

MenuListScreen D_L13_001B9168 DATA_SECTION(D_L13_001B9168) = {
#include "data_inc/l13/D_L13_001B9168.inc"
};

MenuPage D_L13_001B91B8 DATA_SECTION(D_L13_001B91B8) = {
#include "data_inc/l13/D_L13_001B91B8.inc"
};

MenuLabelScreen D_L13_001B9240 DATA_SECTION(D_L13_001B9240) = {
#include "data_inc/l13/D_L13_001B9240.inc"
};

u32 D_L13_001B9298[] DATA_SECTION(D_L13_001B9298) = {
#include "data_inc/l13/D_L13_001B9298.inc"
};

u32 D_L13_001B92C0[] DATA_SECTION(D_L13_001B92C0) = {
#include "data_inc/l13/D_L13_001B92C0.inc"
};

u32 D_L13_001B9300[] DATA_SECTION(D_L13_001B9300) = {
#include "data_inc/l13/D_L13_001B9300.inc"
};

MenuPage D_L13_001B9388 DATA_SECTION(D_L13_001B9388) = {
#include "data_inc/l13/D_L13_001B9388.inc"
};

MenuLabelScreen D_L13_001B9410 DATA_SECTION(D_L13_001B9410) = {
#include "data_inc/l13/D_L13_001B9410.inc"
};

u32 D_L13_001B9468[] DATA_SECTION(D_L13_001B9468) = {
#include "data_inc/l13/D_L13_001B9468.inc"
};

u32 D_L13_001B94B8[] DATA_SECTION(D_L13_001B94B8) = {
#include "data_inc/l13/D_L13_001B94B8.inc"
};

u32 D_L13_001B94E8[] DATA_SECTION(D_L13_001B94E8) = {
#include "data_inc/l13/D_L13_001B94E8.inc"
};

MenuPage D_L13_001B95C0 DATA_SECTION(D_L13_001B95C0) = {
#include "data_inc/l13/D_L13_001B95C0.inc"
};

u32 D_L13_001B9648[] DATA_SECTION(D_L13_001B9648) = {
#include "data_inc/l13/D_L13_001B9648.inc"
};

MenuGridCell D_L13_001BA7F0[15] DATA_SECTION(D_L13_001BA7F0) = {0};
DATA_ALIGNMENT(D_L13_001BA7F0, u16);

int D_L13_001BA888[16] DATA_SECTION(D_L13_001BA888) = {0};

MenuGridCell D_L13_001BA8C8[14] DATA_SECTION(D_L13_001BA8C8) = {0};
DATA_ALIGNMENT(D_L13_001BA8C8, u32);

int D_L13_001BA958[14] DATA_SECTION(D_L13_001BA958) = {0};

int D_L13_001BA990[14] DATA_SECTION(D_L13_001BA990) = {0};

u32 D_L13_001BA9C8[70] DATA_SECTION(D_L13_001BA9C8) = {0};

int gemlik_moby_killed[] DATA_SECTION(D_L13_001BAAE0) = {
#include "data_inc/l13/D_L13_001BAAE0.inc"
};

float D_L13_001BE3F0[] DATA_SECTION(D_L13_001BE3F0) = {
#include "data_inc/l13/D_L13_001BE3F0.inc"
};

u32 D_L13_001BEA50[] DATA_SECTION(D_L13_001BEA50) = {
#include "data_inc/l13/D_L13_001BEA50.inc"
};

float D_L13_001BEEF0[] DATA_SECTION(D_L13_001BEEF0) = {
#include "data_inc/l13/D_L13_001BEEF0.inc"
};

float D_L13_001BF550[] DATA_SECTION(D_L13_001BF550) = {
#include "data_inc/l13/D_L13_001BF550.inc"
};

u32 D_L13_001BF7C0[] DATA_SECTION(D_L13_001BF7C0) = {
#include "data_inc/l13/D_L13_001BF7C0.inc"
};

float D_L13_001BF940[] DATA_SECTION(D_L13_001BF940) = {
#include "data_inc/l13/D_L13_001BF940.inc"
};

float D_L13_001BFBB0[] DATA_SECTION(D_L13_001BFBB0) = {
#include "data_inc/l13/D_L13_001BFBB0.inc"
};

u32 D_L13_001BFEC0[] DATA_SECTION(D_L13_001BFEC0) = {
#include "data_inc/l13/D_L13_001BFEC0.inc"
};

u8 D_L13_001C0000[] DATA_SECTION(D_L13_001C0000) = {
#include "data_inc/l13/D_L13_001C0000.inc"
};

u8 D_L13_001C0003[] DATA_SECTION(D_L13_001C0003) = {
#include "data_inc/l13/D_L13_001C0003.inc"
};

u8 D_L13_001C0005[] DATA_SECTION(D_L13_001C0005) = {
#include "data_inc/l13/D_L13_001C0005.inc"
};

u8 D_L13_001C0017[] DATA_SECTION(D_L13_001C0017) = {
#include "data_inc/l13/D_L13_001C0017.inc"
};

u8 D_L13_001C001C[] DATA_SECTION(D_L13_001C001C) = {
#include "data_inc/l13/D_L13_001C001C.inc"
};

u8 D_L13_001C001F[] DATA_SECTION(D_L13_001C001F) = {
#include "data_inc/l13/D_L13_001C001F.inc"
};

u8 D_L13_001C0025[] DATA_SECTION(D_L13_001C0025) = {
#include "data_inc/l13/D_L13_001C0025.inc"
};

u32 D_L13_001C01C0[] DATA_SECTION(D_L13_001C01C0) = {
#include "data_inc/l13/D_L13_001C01C0.inc"
};

float D_L13_001C04D0[] DATA_SECTION(D_L13_001C04D0) = {
#include "data_inc/l13/D_L13_001C04D0.inc"
};

u32 D_L13_001C0770[] DATA_SECTION(D_L13_001C0770) = {
#include "data_inc/l13/D_L13_001C0770.inc"
};

u32 D_L13_001C0950[] DATA_SECTION(D_L13_001C0950) = {
#include "data_inc/l13/D_L13_001C0950.inc"
};

char D_L13_001C244C[4] DATA_SECTION(D_L13_001C244C) =
#include "data_inc/l13/D_L13_001C244C.inc"
    ;

u32 D_L13_001C2450[] DATA_SECTION(D_L13_001C2450) = {
#include "data_inc/l13/D_L13_001C2450.inc"
};

u32 D_L13_001C2D10[] DATA_SECTION(D_L13_001C2D10) = {
#include "data_inc/l13/D_L13_001C2D10.inc"
};

u32 D_L13_001C2DA0[] DATA_SECTION(D_L13_001C2DA0) = {
#include "data_inc/l13/D_L13_001C2DA0.inc"
};

u32 D_L13_001C3330[] DATA_SECTION(D_L13_001C3330) = {
#include "data_inc/l13/D_L13_001C3330.inc"
};

u32 D_L13_001C3530[] DATA_SECTION(D_L13_001C3530) = {
#include "data_inc/l13/D_L13_001C3530.inc"
};

u32 l13_gemlik_pool_tile_settings[] DATA_SECTION(D_L13_001CAE00) = {
#include "data_inc/l13/D_L13_001CAE00.inc"
};

u32 jet_hud_rocket_shape[] DATA_SECTION(D_L13_001CBEE0) = {
#include "data_inc/l13/D_L13_001CBEE0.inc"
};

u32 fighter_jet_target_marker_vertices[] DATA_SECTION(D_L13_001CBFC0) = {
#include "data_inc/l13/D_L13_001CBFC0.inc"
};

RadarIconPicture l13_fighter_jet_radar_icon_definitions[] DATA_SECTION(D_L13_001CC038) = {
#include "data_inc/l13/D_L13_001CC038.inc"
};

short classes_off_in_flight[] DATA_SECTION(D_L13_001CC068) = {
#include "data_inc/l13/D_L13_001CC068.inc"
};

int jet_hud_palette_backup[256] DATA_SECTION(D_L13_001CC0F0) = {0};

float D_L13_001CC4F0[] DATA_SECTION(D_L13_001CC4F0) = {
#include "data_inc/l13/D_L13_001CC4F0.inc"
};

u32 D_L13_001CC8D0[] DATA_SECTION(D_L13_001CC8D0) = {
#include "data_inc/l13/D_L13_001CC8D0.inc"
};

float D_L13_001CCAB0[] DATA_SECTION(D_L13_001CCAB0) = {
#include "data_inc/l13/D_L13_001CCAB0.inc"
};

float D_L13_001CCCA0[] DATA_SECTION(D_L13_001CCCA0) = {
#include "data_inc/l13/D_L13_001CCCA0.inc"
};

u32 D_L13_001CD0C0[] DATA_SECTION(D_L13_001CD0C0) = {
#include "data_inc/l13/D_L13_001CD0C0.inc"
};

float D_L13_001CD2C0[] DATA_SECTION(D_L13_001CD2C0) = {
#include "data_inc/l13/D_L13_001CD2C0.inc"
};

float D_L13_001CD4D0[] DATA_SECTION(D_L13_001CD4D0) = {
#include "data_inc/l13/D_L13_001CD4D0.inc"
};

u32 D_L13_001CD8F0[] DATA_SECTION(D_L13_001CD8F0) = {
#include "data_inc/l13/D_L13_001CD8F0.inc"
};

float D_L13_001CDAF0[] DATA_SECTION(D_L13_001CDAF0) = {
#include "data_inc/l13/D_L13_001CDAF0.inc"
};

float D_L13_001CDD00[] DATA_SECTION(D_L13_001CDD00) = {
#include "data_inc/l13/D_L13_001CDD00.inc"
};

u32 D_L13_001CDFD0[] DATA_SECTION(D_L13_001CDFD0) = {
#include "data_inc/l13/D_L13_001CDFD0.inc"
};

u32 D_L13_001CE190[] DATA_SECTION(D_L13_001CE190) = {
#include "data_inc/l13/D_L13_001CE190.inc"
};

u8 D_L13_001D0000 DATA_SECTION(D_L13_001D0000) = 0;

u8 D_L13_001D0001[20] DATA_SECTION(D_L13_001D0001) = {0};

u8 D_L13_001D0015[6] DATA_SECTION(D_L13_001D0015) = {0};

u8 D_L13_001D001B[2] DATA_SECTION(D_L13_001D001B) = {0};

u8 D_L13_001D001D[6] DATA_SECTION(D_L13_001D001D) = {0};

u8 D_L13_001D0023 DATA_SECTION(D_L13_001D0023) = 0;

u16 D_L13_001D0024[5] DATA_SECTION(D_L13_001D0024) = {0};

u16 D_L13_001D002E[] DATA_SECTION(D_L13_001D002E) = {
#include "data_inc/l13/D_L13_001D002E.inc"
};

int qwarks_starfighter_command_path_slots[] DATA_SECTION(D_L13_001D3718) = {
#include "data_inc/l13/D_L13_001D3718.inc"
};

int l13_starfighter_attachment_slot_indices_by_command[] DATA_SECTION(D_L13_001D3748) = {
#include "data_inc/l13/D_L13_001D3748.inc"
};

int starfighter_weak_spot_joints_by_command[] DATA_SECTION(D_L13_001D3778) = {
#include "data_inc/l13/D_L13_001D3778.inc"
};

int qwarks_starfighter_attachment_class_ids[] DATA_SECTION(D_L13_001D37A8) = {
#include "data_inc/l13/D_L13_001D37A8.inc"
};

int starfighter_engine_part_slots[] DATA_SECTION(D_L13_001D37D8) = {
#include "data_inc/l13/D_L13_001D37D8.inc"
};

int starfighter_engine_joints[] DATA_SECTION(D_L13_001D37F0) = {
#include "data_inc/l13/D_L13_001D37F0.inc"
};

int starfighter_other_jet_joints[] DATA_SECTION(D_L13_001D3808) = {
#include "data_inc/l13/D_L13_001D3808.inc"
};

u32 l13_starfighter_voice_line_ids[] DATA_SECTION(D_L13_001D3828) = {
#include "data_inc/l13/D_L13_001D3828.inc"
};

u32 l13_water_grids[] DATA_SECTION(D_L13_001D9E80) = {
#include "data_inc/l13/D_L13_001D9E80.inc"
};

u16 D_L13_001E0000 DATA_SECTION(D_L13_001E0000) = 0;

u8 D_L13_001E0002[27] DATA_SECTION(D_L13_001E0002) = {0};

u8 D_L13_001E001D DATA_SECTION(D_L13_001E001D) = 0;

u8 D_L13_001E001E[3] DATA_SECTION(D_L13_001E001E) = {0};

u8 D_L13_001E0021[3] DATA_SECTION(D_L13_001E0021) = {0};

u8 D_L13_001E0024[3] DATA_SECTION(D_L13_001E0024) = {0};

u8 D_L13_001E0027[5] DATA_SECTION(D_L13_001E0027) = {0};

u32 D_L13_001E002C DATA_SECTION(D_L13_001E002C) = 0;

u32 D_L13_001E0030[] DATA_SECTION(D_L13_001E0030) = {
#include "data_inc/l13/D_L13_001E0030.inc"
};

u16 D_L13_001EFFEC[5] DATA_SECTION(D_L13_001EFFEC) = {0};

u16 D_L13_001EFFF6[5] DATA_SECTION(D_L13_001EFFF6) = {0};

u32 D_L13_001F0000[6] DATA_SECTION(D_L13_001F0000) = {0};

u8 D_L13_001F0018[5] DATA_SECTION(D_L13_001F0018) = {0};

u8 D_L13_001F001D[2] DATA_SECTION(D_L13_001F001D) = {0};

u8 D_L13_001F001F[3] DATA_SECTION(D_L13_001F001F) = {0};

u16 D_L13_001F0022[3] DATA_SECTION(D_L13_001F0022) = {0};

u8 D_L13_001F0028[5] DATA_SECTION(D_L13_001F0028) = {0};

u8 D_L13_001F002D[4] DATA_SECTION(D_L13_001F002D) = {0};

u8 D_L13_001F0031[] DATA_SECTION(D_L13_001F0031) = {
#include "data_inc/l13/D_L13_001F0031.inc"
};

unsigned short gemlik_pool_tile_visible_subtiles[] DATA_SECTION(D_L13_001F20E0) = {
#include "data_inc/l13/D_L13_001F20E0.inc"
};

int gemlik_pool_tile_places[] DATA_SECTION(D_L13_001F2140) = {
#include "data_inc/l13/D_L13_001F2140.inc"
};

char D_L13_001F38D0[24] DATA_SECTION(D_L13_001F38D0) =
#include "data_inc/l13/D_L13_001F38D0.inc"
    ;

char D_L13_001F38E8[24] DATA_SECTION(D_L13_001F38E8) =
#include "data_inc/l13/D_L13_001F38E8.inc"
    ;

char D_L13_001F3900[24] DATA_SECTION(D_L13_001F3900) =
#include "data_inc/l13/D_L13_001F3900.inc"
    ;

char D_L13_001F3918[24] DATA_SECTION(D_L13_001F3918) =
#include "data_inc/l13/D_L13_001F3918.inc"
    ;

char D_L13_001F3930[24] DATA_SECTION(D_L13_001F3930) =
#include "data_inc/l13/D_L13_001F3930.inc"
    ;

char D_L13_001F3948[24] DATA_SECTION(D_L13_001F3948) =
#include "data_inc/l13/D_L13_001F3948.inc"
    ;

char D_L13_001F3960[24] DATA_SECTION(D_L13_001F3960) =
#include "data_inc/l13/D_L13_001F3960.inc"
    ;

char D_L13_001F3978[24] DATA_SECTION(D_L13_001F3978) =
#include "data_inc/l13/D_L13_001F3978.inc"
    ;

char D_L13_001F3990[24] DATA_SECTION(D_L13_001F3990) =
#include "data_inc/l13/D_L13_001F3990.inc"
    ;

char D_L13_001F39A8[32] DATA_SECTION(D_L13_001F39A8) =
#include "data_inc/l13/D_L13_001F39A8.inc"
    ;

u32 D_L13_001F39C8[] DATA_SECTION(D_L13_001F39C8) = {
#include "data_inc/l13/D_L13_001F39C8.inc"
};

u32 moby_volume_trigger_missing_volume_format[] DATA_SECTION(D_L13_001F44E8) = {
#include "data_inc/l13/D_L13_001F44E8.inc"
};

u32 D_L13_001F4578[2] DATA_SECTION(D_L13_001F4578) = {0};

char fighter_jet_camera_mode_correction_message[32] DATA_SECTION(D_L13_001F4740) =
#include "data_inc/l13/D_L13_001F4740.inc"
    ;

char jet_no_escape_path_msg[] DATA_SECTION(D_L13_001F4760) =
#include "data_inc/l13/D_L13_001F4760.inc"
    ;

char jet_no_destination_path_msg[56] DATA_SECTION(D_L13_001F4798) =
#include "data_inc/l13/D_L13_001F4798.inc"
    ;

u32 D_L13_001F47FC[] DATA_SECTION(D_L13_001F47FC) = {
#include "data_inc/l13/D_L13_001F47FC.inc"
};

u32 D_L13_001F4944[3] DATA_SECTION(D_L13_001F4944) = {0};

u32 D_L13_001F496C DATA_SECTION(D_L13_001F496C) = 0;

u32 D_L13_001F49B8[2] DATA_SECTION(D_L13_001F49B8) = {0};

char blarg_space_fighter_missing_path_debug_format[48] DATA_SECTION(D_L13_001F49F0) =
#include "data_inc/l13/D_L13_001F49F0.inc"
    ;

u32 D_L13_001F4A34[3] DATA_SECTION(D_L13_001F4A34) = {0};

u32 D_L13_001F4A68[] DATA_SECTION(D_L13_001F4A68) = {
#include "data_inc/l13/D_L13_001F4A68.inc"
};

u32 D_L13_001F4B08[] DATA_SECTION(D_L13_001F4B08) = {
#include "data_inc/l13/D_L13_001F4B08.inc"
};

u32 forcefield_tower_debris_start_colors[] DATA_SECTION(D_L13_001F4C40) = {
#include "data_inc/l13/D_L13_001F4C40.inc"
};

u32 forcefield_tower_debris_end_colors[] DATA_SECTION(D_L13_001F4C58) = {
#include "data_inc/l13/D_L13_001F4C58.inc"
};

char forcefield_tower_damage_debug_format[40] DATA_SECTION(D_L13_001F4C70) =
#include "data_inc/l13/D_L13_001F4C70.inc"
    ;

char forcefield_tower_hit_debug_format[] DATA_SECTION(D_L13_001F4C98) =
#include "data_inc/l13/D_L13_001F4C98.inc"
    ;

u32 D_L13_001F4CF0[] DATA_SECTION(D_L13_001F4CF0) = {
#include "data_inc/l13/D_L13_001F4CF0.inc"
};

u32 D_L13_001F4FA4[3] DATA_SECTION(D_L13_001F4FA4) = {0};

u32 D_L13_001F4FCC[] DATA_SECTION(D_L13_001F4FCC) = {
#include "data_inc/l13/D_L13_001F4FCC.inc"
};

char linked_switch_group_opened_debug_format[32] DATA_SECTION(D_L13_001F5080) =
#include "data_inc/l13/D_L13_001F5080.inc"
    ;

char linked_switch_group_hit_timeout_debug_format[32] DATA_SECTION(D_L13_001F50A0) =
#include "data_inc/l13/D_L13_001F50A0.inc"
    ;

char linked_switch_closed_debug_format[32] DATA_SECTION(D_L13_001F50C0) =
#include "data_inc/l13/D_L13_001F50C0.inc"
    ;

u32 D_L13_001F50F4[] DATA_SECTION(D_L13_001F50F4) = {
#include "data_inc/l13/D_L13_001F50F4.inc"
};

u32 D_L13_001F5194[3] DATA_SECTION(D_L13_001F5194) = {0};

u32 D_L13_001F51DC DATA_SECTION(D_L13_001F51DC) = 0;

char qwarks_starfighter_boss_start_time_format[40] DATA_SECTION(D_L13_001F51E0) =
#include "data_inc/l13/D_L13_001F51E0.inc"
    ;

char qwarks_starfighter_tractor_offscreen_abort_message[32] DATA_SECTION(D_L13_001F5208) =
#include "data_inc/l13/D_L13_001F5208.inc"
    ;

char starfighter_target_too_far_msg[40] DATA_SECTION(D_L13_001F5228) =
#include "data_inc/l13/D_L13_001F5228.inc"
    ;

u32 D_L13_001F5278[2] DATA_SECTION(D_L13_001F5278) = {0};

u32 D_L13_001F5294[3] DATA_SECTION(D_L13_001F5294) = {0};

u32 forcefield_missing_trigger_format[] DATA_SECTION(D_L13_001F52A0) = {
#include "data_inc/l13/D_L13_001F52A0.inc"
};

char state_relay_missing_link_fmt[48] DATA_SECTION(D_L13_001F54A0) =
#include "data_inc/l13/D_L13_001F54A0.inc"
    ;

char gate_missing_controller_format[48] DATA_SECTION(D_L13_001F54D0) =
#include "data_inc/l13/D_L13_001F54D0.inc"
    ;

u32 D_L13_001F5514[] DATA_SECTION(D_L13_001F5514) = {
#include "data_inc/l13/D_L13_001F5514.inc"
};

u32 l13_poison_vessel_particle_start_color_palette[] DATA_SECTION(D_L13_001F5850) = {
#include "data_inc/l13/D_L13_001F5850.inc"
};

u32 l13_poison_vessel_particle_end_color_palette[] DATA_SECTION(D_L13_001F5868) = {
#include "data_inc/l13/D_L13_001F5868.inc"
};

char poison_vessel_hit_fmt[48] DATA_SECTION(D_L13_001F5880) =
#include "data_inc/l13/D_L13_001F5880.inc"
    ;

u32 D_L13_001F5924[3] DATA_SECTION(D_L13_001F5924) = {0};

u32 D_L13_001F5998[2] DATA_SECTION(D_L13_001F5998) = {0};

u32 D_L13_001F59C0[] DATA_SECTION(D_L13_001F59C0) = {
#include "data_inc/l13/D_L13_001F59C0.inc"
};

u32 D_L13_001F5A7C[] DATA_SECTION(D_L13_001F5A7C) = {
#include "data_inc/l13/D_L13_001F5A7C.inc"
};
