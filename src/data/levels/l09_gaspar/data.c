/* Level 09 (Gaspar), its data records
   data: 0x00166200 to 0x00209600
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L09_00166200[] DATA_SECTION(D_L09_00166200) = {
#include "data_inc/l09/D_L09_00166200.inc"
};

u32 gaspar_camera[80] DATA_SECTION(D_L09_00166E80) = {0};

u32 gaspar_camera_pos[] DATA_SECTION(D_L09_00166FC0) = {
#include "data_inc/l09/D_L09_00166FC0.inc"
};

u32 D_L09_0016A240[] DATA_SECTION(D_L09_0016A240) = {
#include "data_inc/l09/D_L09_0016A240.inc"
};

u32 D_L09_0016C980[] DATA_SECTION(D_L09_0016C980) = {
#include "data_inc/l09/D_L09_0016C980.inc"
};

u32 gaspar_view_params[464] DATA_SECTION(D_L09_0016CC40) = {0};

u32 gaspar_effect_textures[] DATA_SECTION(D_L09_0016D380) = {
#include "data_inc/l09/D_L09_0016D380.inc"
};

u32 level09_scrolling_strip_gs_setup_packet[] DATA_SECTION(D_L09_0016EB20) = {
#include "data_inc/l09/D_L09_0016EB20.inc"
};

u8 D_L09_00170000 DATA_SECTION(D_L09_00170000) = 0;

u8 D_L09_00170001[2] DATA_SECTION(D_L09_00170001) = {0};

u8 D_L09_00170003[4] DATA_SECTION(D_L09_00170003) = {0};

u8 D_L09_00170007[8] DATA_SECTION(D_L09_00170007) = {0};

u8 D_L09_0017000F[3] DATA_SECTION(D_L09_0017000F) = {0};

u8 D_L09_00170012[3] DATA_SECTION(D_L09_00170012) = {0};

u8 D_L09_00170015[2] DATA_SECTION(D_L09_00170015) = {0};

u8 D_L09_00170017[2] DATA_SECTION(D_L09_00170017) = {0};

u8 D_L09_00170019[9] DATA_SECTION(D_L09_00170019) = {0};

u8 D_L09_00170022[31] DATA_SECTION(D_L09_00170022) = {0};

u8 D_L09_00170041[] DATA_SECTION(D_L09_00170041) = {
#include "data_inc/l09/D_L09_00170041.inc"
};

u32 gaspar_coll_hit[8] DATA_SECTION(D_L09_00174040) = {0};

u32 gaspar_coll_hit_point[2] DATA_SECTION(D_L09_00174060) = {0};

float gaspar_coll_hit_point_z[6] DATA_SECTION(D_L09_00174068) = {0};

u32 gaspar_coll_hit_normal[] DATA_SECTION(D_L09_00174080) = {
#include "data_inc/l09/D_L09_00174080.inc"
};

u32 D_L09_00179CC0[] DATA_SECTION(D_L09_00179CC0) = {
#include "data_inc/l09/D_L09_00179CC0.inc"
};

HudRingSlot D_L09_0017DCC0[] DATA_SECTION(D_L09_0017DCC0) = {
#include "data_inc/l09/D_L09_0017DCC0.inc"
};

u32 D_L09_0017DDA0[] DATA_SECTION(D_L09_0017DDA0) = {
#include "data_inc/l09/D_L09_0017DDA0.inc"
};

u8 D_L09_00180000[5] DATA_SECTION(D_L09_00180000) = {0};

u8 D_L09_00180005[3] DATA_SECTION(D_L09_00180005) = {0};

u16 D_L09_00180008[3] DATA_SECTION(D_L09_00180008) = {0};

u8 D_L09_0018000E[5] DATA_SECTION(D_L09_0018000E) = {0};

u8 D_L09_00180013[5] DATA_SECTION(D_L09_00180013) = {0};

u16 D_L09_00180018 DATA_SECTION(D_L09_00180018) = 0;

u16 D_L09_0018001A[4] DATA_SECTION(D_L09_0018001A) = {0};

u16 D_L09_00180022[11] DATA_SECTION(D_L09_00180022) = {0};

u32 D_L09_00180038[258] DATA_SECTION(D_L09_00180038) = {0};

u32 D_L09_00180440[32] DATA_SECTION(D_L09_00180440) = {0};

u32 gaspar_point_lights[] DATA_SECTION(D_L09_001804C0) = {
#include "data_inc/l09/D_L09_001804C0.inc"
};

Mission D_L09_00184E40[] DATA_SECTION(D_L09_00184E40) = {
#include "data_inc/l09/D_L09_00184E40.inc"
};

MapIcon D_L09_00184E90[] DATA_SECTION(D_L09_00184E90) = {
#include "data_inc/l09/D_L09_00184E90.inc"
};

Mission D_L09_00184EE0[] DATA_SECTION(D_L09_00184EE0) = {
#include "data_inc/l09/D_L09_00184EE0.inc"
};

MapIcon D_L09_00184FA8[] DATA_SECTION(D_L09_00184FA8) = {
#include "data_inc/l09/D_L09_00184FA8.inc"
};

Mission D_L09_00185070[] DATA_SECTION(D_L09_00185070) = {
#include "data_inc/l09/D_L09_00185070.inc"
};

MapIcon D_L09_00185160[] DATA_SECTION(D_L09_00185160) = {
#include "data_inc/l09/D_L09_00185160.inc"
};

Mission D_L09_00185278[] DATA_SECTION(D_L09_00185278) = {
#include "data_inc/l09/D_L09_00185278.inc"
};

MapIcon D_L09_001853E0[] DATA_SECTION(D_L09_001853E0) = {
#include "data_inc/l09/D_L09_001853E0.inc"
};

Mission D_L09_001855E8[] DATA_SECTION(D_L09_001855E8) = {
#include "data_inc/l09/D_L09_001855E8.inc"
};

MapIcon D_L09_00185660[] DATA_SECTION(D_L09_00185660) = {
#include "data_inc/l09/D_L09_00185660.inc"
};

Mission D_L09_00185700[] DATA_SECTION(D_L09_00185700) = {
#include "data_inc/l09/D_L09_00185700.inc"
};

MapIcon D_L09_001857F0[] DATA_SECTION(D_L09_001857F0) = {
#include "data_inc/l09/D_L09_001857F0.inc"
};

Mission D_L09_00185908[] DATA_SECTION(D_L09_00185908) = {
#include "data_inc/l09/D_L09_00185908.inc"
};

MapIcon D_L09_00185A48[] DATA_SECTION(D_L09_00185A48) = {
#include "data_inc/l09/D_L09_00185A48.inc"
};

Mission D_L09_00185B60[] DATA_SECTION(D_L09_00185B60) = {
#include "data_inc/l09/D_L09_00185B60.inc"
};

MapIcon D_L09_00185C00[] DATA_SECTION(D_L09_00185C00) = {
#include "data_inc/l09/D_L09_00185C00.inc"
};

Mission D_L09_00185CA0[] DATA_SECTION(D_L09_00185CA0) = {
#include "data_inc/l09/D_L09_00185CA0.inc"
};

MapIcon D_L09_00185DE0[] DATA_SECTION(D_L09_00185DE0) = {
#include "data_inc/l09/D_L09_00185DE0.inc"
};

Mission D_L09_00185F48[] DATA_SECTION(D_L09_00185F48) = {
#include "data_inc/l09/D_L09_00185F48.inc"
};

MapIcon D_L09_00185F98[] DATA_SECTION(D_L09_00185F98) = {
#include "data_inc/l09/D_L09_00185F98.inc"
};

Mission D_L09_00186010[] DATA_SECTION(D_L09_00186010) = {
#include "data_inc/l09/D_L09_00186010.inc"
};

MapIcon D_L09_001861A0[] DATA_SECTION(D_L09_001861A0) = {
#include "data_inc/l09/D_L09_001861A0.inc"
};

Mission D_L09_001862E0[] DATA_SECTION(D_L09_001862E0) = {
#include "data_inc/l09/D_L09_001862E0.inc"
};

MapIcon D_L09_00186448[] DATA_SECTION(D_L09_00186448) = {
#include "data_inc/l09/D_L09_00186448.inc"
};

Mission D_L09_001865D8[] DATA_SECTION(D_L09_001865D8) = {
#include "data_inc/l09/D_L09_001865D8.inc"
};

MapIcon D_L09_001866C8[] DATA_SECTION(D_L09_001866C8) = {
#include "data_inc/l09/D_L09_001866C8.inc"
};

Mission D_L09_001867B8[] DATA_SECTION(D_L09_001867B8) = {
#include "data_inc/l09/D_L09_001867B8.inc"
};

MapIcon D_L09_00186830[] DATA_SECTION(D_L09_00186830) = {
#include "data_inc/l09/D_L09_00186830.inc"
};

Mission D_L09_001868D0[] DATA_SECTION(D_L09_001868D0) = {
#include "data_inc/l09/D_L09_001868D0.inc"
};

MapIcon D_L09_00186A10[] DATA_SECTION(D_L09_00186A10) = {
#include "data_inc/l09/D_L09_00186A10.inc"
};

Mission D_L09_00186B28[] DATA_SECTION(D_L09_00186B28) = {
#include "data_inc/l09/D_L09_00186B28.inc"
};

MapIcon D_L09_00186C40[] DATA_SECTION(D_L09_00186C40) = {
#include "data_inc/l09/D_L09_00186C40.inc"
};

Mission D_L09_00186D30[] DATA_SECTION(D_L09_00186D30) = {
#include "data_inc/l09/D_L09_00186D30.inc"
};

MapIcon D_L09_00186E48[] DATA_SECTION(D_L09_00186E48) = {
#include "data_inc/l09/D_L09_00186E48.inc"
};

Mission D_L09_00186F10[] DATA_SECTION(D_L09_00186F10) = {
#include "data_inc/l09/D_L09_00186F10.inc"
};

MapIcon D_L09_00186F88[] DATA_SECTION(D_L09_00186F88) = {
#include "data_inc/l09/D_L09_00186F88.inc"
};

Mission D_L09_00187028[] DATA_SECTION(D_L09_00187028) = {
#include "data_inc/l09/D_L09_00187028.inc"
};

u32 D_L09_00187078[] DATA_SECTION(D_L09_00187078) = {
#include "data_inc/l09/D_L09_00187078.inc"
};

u16 D_L09_00190000 DATA_SECTION(D_L09_00190000) = 0;

u8 D_L09_00190002[3] DATA_SECTION(D_L09_00190002) = {0};

u8 D_L09_00190005 DATA_SECTION(D_L09_00190005) = 0;

u8 D_L09_00190006[7] DATA_SECTION(D_L09_00190006) = {0};

u8 D_L09_0019000D[7] DATA_SECTION(D_L09_0019000D) = {0};

u8 D_L09_00190014[3] DATA_SECTION(D_L09_00190014) = {0};

u8 D_L09_00190017[2] DATA_SECTION(D_L09_00190017) = {0};

u8 D_L09_00190019[8] DATA_SECTION(D_L09_00190019) = {0};

u8 D_L09_00190021[15] DATA_SECTION(D_L09_00190021) = {0};

u8 D_L09_00190030[9] DATA_SECTION(D_L09_00190030) = {0};

u8 D_L09_00190039[65479] DATA_SECTION(D_L09_00190039) = {0};

u16 D_L09_001A0000[3] DATA_SECTION(D_L09_001A0000) = {0};

u8 D_L09_001A0006[3] DATA_SECTION(D_L09_001A0006) = {0};

u8 D_L09_001A0009[8] DATA_SECTION(D_L09_001A0009) = {0};

u8 D_L09_001A0011[9] DATA_SECTION(D_L09_001A0011) = {0};

u16 D_L09_001A001A DATA_SECTION(D_L09_001A001A) = 0;

u32 D_L09_001A001C[2] DATA_SECTION(D_L09_001A001C) = {0};

u8 D_L09_001A0024 DATA_SECTION(D_L09_001A0024) = 0;

u8 D_L09_001A0025[10] DATA_SECTION(D_L09_001A0025) = {0};

u8 D_L09_001A002F[65489] DATA_SECTION(D_L09_001A002F) = {0};

u16 D_L09_001B0000 DATA_SECTION(D_L09_001B0000) = 0;

u8 D_L09_001B0002[5] DATA_SECTION(D_L09_001B0002) = {0};

u8 D_L09_001B0007[4] DATA_SECTION(D_L09_001B0007) = {0};

u8 D_L09_001B000B[14] DATA_SECTION(D_L09_001B000B) = {0};

u8 D_L09_001B0019[2] DATA_SECTION(D_L09_001B0019) = {0};

u8 D_L09_001B001B[5] DATA_SECTION(D_L09_001B001B) = {0};

u16 D_L09_001B0020[3] DATA_SECTION(D_L09_001B0020) = {0};

u16 D_L09_001B0026[] DATA_SECTION(D_L09_001B0026) = {
#include "data_inc/l09/D_L09_001B0026.inc"
};

u32 D_L09_001B0630[] DATA_SECTION(D_L09_001B0630) = {
#include "data_inc/l09/D_L09_001B0630.inc"
};

u32 gaspar_paths[240] DATA_SECTION(D_L09_001B0930) = {0};

u32 D_L09_001B0CF0[] DATA_SECTION(D_L09_001B0CF0) = {
#include "data_inc/l09/D_L09_001B0CF0.inc"
};

u32 D_L09_001B0D80[] DATA_SECTION(D_L09_001B0D80) = {
#include "data_inc/l09/D_L09_001B0D80.inc"
};

u32 D_L09_001B0E10[] DATA_SECTION(D_L09_001B0E10) = {
#include "data_inc/l09/D_L09_001B0E10.inc"
};

u32 D_L09_001B0E68[] DATA_SECTION(D_L09_001B0E68) = {
#include "data_inc/l09/D_L09_001B0E68.inc"
};

u32 D_L09_001B0EC0[] DATA_SECTION(D_L09_001B0EC0) = {
#include "data_inc/l09/D_L09_001B0EC0.inc"
};

u32 D_L09_001B0F18[] DATA_SECTION(D_L09_001B0F18) = {
#include "data_inc/l09/D_L09_001B0F18.inc"
};

u32 D_L09_001B0F70[] DATA_SECTION(D_L09_001B0F70) = {
#include "data_inc/l09/D_L09_001B0F70.inc"
};

u32 D_L09_001B0FE0[] DATA_SECTION(D_L09_001B0FE0) = {
#include "data_inc/l09/D_L09_001B0FE0.inc"
};

u32 D_L09_001B1050[] DATA_SECTION(D_L09_001B1050) = {
#include "data_inc/l09/D_L09_001B1050.inc"
};

u32 D_L09_001B10E0[] DATA_SECTION(D_L09_001B10E0) = {
#include "data_inc/l09/D_L09_001B10E0.inc"
};

u32 D_L09_001B1188[] DATA_SECTION(D_L09_001B1188) = {
#include "data_inc/l09/D_L09_001B1188.inc"
};

u32 D_L09_001B1218[] DATA_SECTION(D_L09_001B1218) = {
#include "data_inc/l09/D_L09_001B1218.inc"
};

u32 D_L09_001B1270[] DATA_SECTION(D_L09_001B1270) = {
#include "data_inc/l09/D_L09_001B1270.inc"
};

u32 D_L09_001B12E0[] DATA_SECTION(D_L09_001B12E0) = {
#include "data_inc/l09/D_L09_001B12E0.inc"
};

u32 D_L09_001B1370[] DATA_SECTION(D_L09_001B1370) = {
#include "data_inc/l09/D_L09_001B1370.inc"
};

u32 D_L09_001B1400[] DATA_SECTION(D_L09_001B1400) = {
#include "data_inc/l09/D_L09_001B1400.inc"
};

u32 D_L09_001B1458[] DATA_SECTION(D_L09_001B1458) = {
#include "data_inc/l09/D_L09_001B1458.inc"
};

u32 D_L09_001B14B0[] DATA_SECTION(D_L09_001B14B0) = {
#include "data_inc/l09/D_L09_001B14B0.inc"
};

u32 D_L09_001B1508[] DATA_SECTION(D_L09_001B1508) = {
#include "data_inc/l09/D_L09_001B1508.inc"
};

u32 D_L09_001B1560[] DATA_SECTION(D_L09_001B1560) = {
#include "data_inc/l09/D_L09_001B1560.inc"
};

u32 D_L09_001B1580[] DATA_SECTION(D_L09_001B1580) = {
#include "data_inc/l09/D_L09_001B1580.inc"
};

u32 D_L09_001B1610[] DATA_SECTION(D_L09_001B1610) = {
#include "data_inc/l09/D_L09_001B1610.inc"
};

u32 D_L09_001B16A0[] DATA_SECTION(D_L09_001B16A0) = {
#include "data_inc/l09/D_L09_001B16A0.inc"
};

u32 D_L09_001B16D8[] DATA_SECTION(D_L09_001B16D8) = {
#include "data_inc/l09/D_L09_001B16D8.inc"
};

u32 D_L09_001B16F8[] DATA_SECTION(D_L09_001B16F8) = {
#include "data_inc/l09/D_L09_001B16F8.inc"
};

u32 D_L09_001B1788[] DATA_SECTION(D_L09_001B1788) = {
#include "data_inc/l09/D_L09_001B1788.inc"
};

u32 D_L09_001B17E0[] DATA_SECTION(D_L09_001B17E0) = {
#include "data_inc/l09/D_L09_001B17E0.inc"
};

u32 D_L09_001B1838[] DATA_SECTION(D_L09_001B1838) = {
#include "data_inc/l09/D_L09_001B1838.inc"
};

u32 D_L09_001B1890[] DATA_SECTION(D_L09_001B1890) = {
#include "data_inc/l09/D_L09_001B1890.inc"
};

u32 D_L09_001B18E8[] DATA_SECTION(D_L09_001B18E8) = {
#include "data_inc/l09/D_L09_001B18E8.inc"
};

u32 D_L09_001B1940[] DATA_SECTION(D_L09_001B1940) = {
#include "data_inc/l09/D_L09_001B1940.inc"
};

u32 D_L09_001B1998[] DATA_SECTION(D_L09_001B1998) = {
#include "data_inc/l09/D_L09_001B1998.inc"
};

u32 D_L09_001B19F0[] DATA_SECTION(D_L09_001B19F0) = {
#include "data_inc/l09/D_L09_001B19F0.inc"
};

u32 D_L09_001B1A48[] DATA_SECTION(D_L09_001B1A48) = {
#include "data_inc/l09/D_L09_001B1A48.inc"
};

u32 D_L09_001B1AA0[] DATA_SECTION(D_L09_001B1AA0) = {
#include "data_inc/l09/D_L09_001B1AA0.inc"
};

u32 D_L09_001B2878[] DATA_SECTION(D_L09_001B2878) = {
#include "data_inc/l09/D_L09_001B2878.inc"
};

MenuTextItem D_L09_001B28F8[] DATA_SECTION(D_L09_001B28F8) = {
#include "data_inc/l09/D_L09_001B28F8.inc"
};
DATA_ALIGNMENT(D_L09_001B28F8, u32);

MenuListScreen D_L09_001B2920 DATA_SECTION(D_L09_001B2920) = {
#include "data_inc/l09/D_L09_001B2920.inc"
};

char D_L09_001B2970[24] DATA_SECTION(D_L09_001B2970) =
#include "data_inc/l09/D_L09_001B2970.inc"
    ;

MenuTextItem D_L09_001B2988[] DATA_SECTION(D_L09_001B2988) = {
#include "data_inc/l09/D_L09_001B2988.inc"
};

MenuListScreen D_L09_001B29B8 DATA_SECTION(D_L09_001B29B8) = {
#include "data_inc/l09/D_L09_001B29B8.inc"
};

MenuPage D_L09_001B2A08 DATA_SECTION(D_L09_001B2A08) = {
#include "data_inc/l09/D_L09_001B2A08.inc"
};

MenuTextItem D_L09_001B2A90[] DATA_SECTION(D_L09_001B2A90) = {
#include "data_inc/l09/D_L09_001B2A90.inc"
};

MenuTextItem D_L09_001B2AA8[] DATA_SECTION(D_L09_001B2AA8) = {
#include "data_inc/l09/D_L09_001B2AA8.inc"
};

MenuTextItem D_L09_001B2AC0[] DATA_SECTION(D_L09_001B2AC0) = {
#include "data_inc/l09/D_L09_001B2AC0.inc"
};

MenuTextItem D_L09_001B2AD8[] DATA_SECTION(D_L09_001B2AD8) = {
#include "data_inc/l09/D_L09_001B2AD8.inc"
};

MenuTextItem D_L09_001B2AF0[] DATA_SECTION(D_L09_001B2AF0) = {
#include "data_inc/l09/D_L09_001B2AF0.inc"
};

MenuTextItem D_L09_001B2B08[] DATA_SECTION(D_L09_001B2B08) = {
#include "data_inc/l09/D_L09_001B2B08.inc"
};

MenuTextItem D_L09_001B2B20[] DATA_SECTION(D_L09_001B2B20) = {
#include "data_inc/l09/D_L09_001B2B20.inc"
};

MenuListScreen D_L09_001B2B38 DATA_SECTION(D_L09_001B2B38) = {
#include "data_inc/l09/D_L09_001B2B38.inc"
};

MenuListScreen D_L09_001B2B88 DATA_SECTION(D_L09_001B2B88) = {
#include "data_inc/l09/D_L09_001B2B88.inc"
};

MenuListScreen D_L09_001B2BD8 DATA_SECTION(D_L09_001B2BD8) = {
#include "data_inc/l09/D_L09_001B2BD8.inc"
};

MenuListScreen D_L09_001B2C28 DATA_SECTION(D_L09_001B2C28) = {
#include "data_inc/l09/D_L09_001B2C28.inc"
};

MenuListScreen D_L09_001B2C78 DATA_SECTION(D_L09_001B2C78) = {
#include "data_inc/l09/D_L09_001B2C78.inc"
};

MenuListScreen D_L09_001B2CC8 DATA_SECTION(D_L09_001B2CC8) = {
#include "data_inc/l09/D_L09_001B2CC8.inc"
};

MenuListScreen D_L09_001B2D18 DATA_SECTION(D_L09_001B2D18) = {
#include "data_inc/l09/D_L09_001B2D18.inc"
};

MenuPage D_L09_001B2D68 DATA_SECTION(D_L09_001B2D68) = {
#include "data_inc/l09/D_L09_001B2D68.inc"
};

MenuLabelScreen D_L09_001B2DF0 DATA_SECTION(D_L09_001B2DF0) = {
#include "data_inc/l09/D_L09_001B2DF0.inc"
};

MenuLabelScreen D_L09_001B2E48 DATA_SECTION(D_L09_001B2E48) = {
#include "data_inc/l09/D_L09_001B2E48.inc"
};

MenuLabelScreen D_L09_001B2EA0 DATA_SECTION(D_L09_001B2EA0) = {
#include "data_inc/l09/D_L09_001B2EA0.inc"
};

MenuLabelScreen D_L09_001B2EF8 DATA_SECTION(D_L09_001B2EF8) = {
#include "data_inc/l09/D_L09_001B2EF8.inc"
};

MenuLabelScreen D_L09_001B2F50 DATA_SECTION(D_L09_001B2F50) = {
#include "data_inc/l09/D_L09_001B2F50.inc"
};

MenuLabelScreen D_L09_001B2FA8 DATA_SECTION(D_L09_001B2FA8) = {
#include "data_inc/l09/D_L09_001B2FA8.inc"
};

u32 D_L09_001B3000[] DATA_SECTION(D_L09_001B3000) = {
#include "data_inc/l09/D_L09_001B3000.inc"
};

u32 D_L09_001B3068[] DATA_SECTION(D_L09_001B3068) = {
#include "data_inc/l09/D_L09_001B3068.inc"
};

u32 D_L09_001B30D0[] DATA_SECTION(D_L09_001B30D0) = {
#include "data_inc/l09/D_L09_001B30D0.inc"
};

u32 D_L09_001B3138[] DATA_SECTION(D_L09_001B3138) = {
#include "data_inc/l09/D_L09_001B3138.inc"
};

MenuGridCell D_L09_001B31A0[] DATA_SECTION(D_L09_001B31A0) = {
#include "data_inc/l09/D_L09_001B31A0.inc"
};
DATA_ALIGNMENT(D_L09_001B31A0, u32);

MenuGridCell D_L09_001B31E0[] DATA_SECTION(D_L09_001B31E0) = {
#include "data_inc/l09/D_L09_001B31E0.inc"
};
DATA_ALIGNMENT(D_L09_001B31E0, u16);

MenuGridCell D_L09_001B3200[] DATA_SECTION(D_L09_001B3200) = {
#include "data_inc/l09/D_L09_001B3200.inc"
};
DATA_ALIGNMENT(D_L09_001B3200, u16);

MenuGridCell D_L09_001B3220[] DATA_SECTION(D_L09_001B3220) = {
#include "data_inc/l09/D_L09_001B3220.inc"
};
DATA_ALIGNMENT(D_L09_001B3220, u32);

MenuPage D_L09_001B3238 DATA_SECTION(D_L09_001B3238) = {
#include "data_inc/l09/D_L09_001B3238.inc"
};

MenuLabelScreen D_L09_001B32C0 DATA_SECTION(D_L09_001B32C0) = {
#include "data_inc/l09/D_L09_001B32C0.inc"
};

u32 D_L09_001B3318[] DATA_SECTION(D_L09_001B3318) = {
#include "data_inc/l09/D_L09_001B3318.inc"
};

u32 D_L09_001B33D8[] DATA_SECTION(D_L09_001B33D8) = {
#include "data_inc/l09/D_L09_001B33D8.inc"
};

u32 D_L09_001B3500[] DATA_SECTION(D_L09_001B3500) = {
#include "data_inc/l09/D_L09_001B3500.inc"
};

u32 D_L09_001B35C0[] DATA_SECTION(D_L09_001B35C0) = {
#include "data_inc/l09/D_L09_001B35C0.inc"
};

MenuTextItem D_L09_001B3628[] DATA_SECTION(D_L09_001B3628) = {
#include "data_inc/l09/D_L09_001B3628.inc"
};
DATA_ALIGNMENT(D_L09_001B3628, u32);

MenuListScreen D_L09_001B3650 DATA_SECTION(D_L09_001B3650) = {
#include "data_inc/l09/D_L09_001B3650.inc"
};

MenuGridCell D_L09_001B36A0[] DATA_SECTION(D_L09_001B36A0) = {
#include "data_inc/l09/D_L09_001B36A0.inc"
};
DATA_ALIGNMENT(D_L09_001B36A0, u16);

MenuPage D_L09_001B3738 DATA_SECTION(D_L09_001B3738) = {
#include "data_inc/l09/D_L09_001B3738.inc"
};

MenuLabelScreen D_L09_001B37C0 DATA_SECTION(D_L09_001B37C0) = {
#include "data_inc/l09/D_L09_001B37C0.inc"
};

u32 D_L09_001B3818[] DATA_SECTION(D_L09_001B3818) = {
#include "data_inc/l09/D_L09_001B3818.inc"
};

u32 D_L09_001B3880[] DATA_SECTION(D_L09_001B3880) = {
#include "data_inc/l09/D_L09_001B3880.inc"
};

u32 D_L09_001B38E8[] DATA_SECTION(D_L09_001B38E8) = {
#include "data_inc/l09/D_L09_001B38E8.inc"
};

MenuPage D_L09_001B3998 DATA_SECTION(D_L09_001B3998) = {
#include "data_inc/l09/D_L09_001B3998.inc"
};

MenuLabelScreen D_L09_001B3A20 DATA_SECTION(D_L09_001B3A20) = {
#include "data_inc/l09/D_L09_001B3A20.inc"
};

MenuLabelScreen D_L09_001B3A78 DATA_SECTION(D_L09_001B3A78) = {
#include "data_inc/l09/D_L09_001B3A78.inc"
};

u32 D_L09_001B3AD0[] DATA_SECTION(D_L09_001B3AD0) = {
#include "data_inc/l09/D_L09_001B3AD0.inc"
};

u32 D_L09_001B3B38[] DATA_SECTION(D_L09_001B3B38) = {
#include "data_inc/l09/D_L09_001B3B38.inc"
};

u32 D_L09_001B3BA0[] DATA_SECTION(D_L09_001B3BA0) = {
#include "data_inc/l09/D_L09_001B3BA0.inc"
};

MenuStreamScreen D_L09_001B3C80 DATA_SECTION(D_L09_001B3C80) = {
#include "data_inc/l09/D_L09_001B3C80.inc"
};

MenuLabelScreen D_L09_001B3CE8 DATA_SECTION(D_L09_001B3CE8) = {
#include "data_inc/l09/D_L09_001B3CE8.inc"
};

u32 D_L09_001B3D40[] DATA_SECTION(D_L09_001B3D40) = {
#include "data_inc/l09/D_L09_001B3D40.inc"
};

MenuLabelScreen D_L09_001B3DC0 DATA_SECTION(D_L09_001B3DC0) = {
#include "data_inc/l09/D_L09_001B3DC0.inc"
};

MenuPage D_L09_001B3E18 DATA_SECTION(D_L09_001B3E18) = {
#include "data_inc/l09/D_L09_001B3E18.inc"
};

MenuStreamScreen D_L09_001B3EA0 DATA_SECTION(D_L09_001B3EA0) = {
#include "data_inc/l09/D_L09_001B3EA0.inc"
};

MenuLabelScreen D_L09_001B3F08 DATA_SECTION(D_L09_001B3F08) = {
#include "data_inc/l09/D_L09_001B3F08.inc"
};

MenuTextItem D_L09_001B3F60[] DATA_SECTION(D_L09_001B3F60) = {
#include "data_inc/l09/D_L09_001B3F60.inc"
};

u32 D_L09_001B3FA8[] DATA_SECTION(D_L09_001B3FA8) = {
#include "data_inc/l09/D_L09_001B3FA8.inc"
};

MenuLabelScreen D_L09_001B3FC0 DATA_SECTION(D_L09_001B3FC0) = {
#include "data_inc/l09/D_L09_001B3FC0.inc"
};

MenuListScreen D_L09_001B4018 DATA_SECTION(D_L09_001B4018) = {
#include "data_inc/l09/D_L09_001B4018.inc"
};

MenuTextItem D_L09_001B4068[] DATA_SECTION(D_L09_001B4068) = {
#include "data_inc/l09/D_L09_001B4068.inc"
};
DATA_ALIGNMENT(D_L09_001B4068, u32);

MenuListScreen D_L09_001B4090 DATA_SECTION(D_L09_001B4090) = {
#include "data_inc/l09/D_L09_001B4090.inc"
};

MenuPage D_L09_001B40E0 DATA_SECTION(D_L09_001B40E0) = {
#include "data_inc/l09/D_L09_001B40E0.inc"
};

MenuLabelScreen D_L09_001B4168 DATA_SECTION(D_L09_001B4168) = {
#include "data_inc/l09/D_L09_001B4168.inc"
};

MenuTextItem D_L09_001B41C0[] DATA_SECTION(D_L09_001B41C0) = {
#include "data_inc/l09/D_L09_001B41C0.inc"
};
DATA_ALIGNMENT(D_L09_001B41C0, u32);

MenuListScreen D_L09_001B48D8 DATA_SECTION(D_L09_001B48D8) = {
#include "data_inc/l09/D_L09_001B48D8.inc"
};

MenuLabelScreen D_L09_001B4928 DATA_SECTION(D_L09_001B4928) = {
#include "data_inc/l09/D_L09_001B4928.inc"
};

MenuPage D_L09_001B4980 DATA_SECTION(D_L09_001B4980) = {
#include "data_inc/l09/D_L09_001B4980.inc"
};

MenuLabelScreen D_L09_001B4A08 DATA_SECTION(D_L09_001B4A08) = {
#include "data_inc/l09/D_L09_001B4A08.inc"
};

u32 D_L09_001B4A60[] DATA_SECTION(D_L09_001B4A60) = {
#include "data_inc/l09/D_L09_001B4A60.inc"
};

MenuPage D_L09_001B4AC8 DATA_SECTION(D_L09_001B4AC8) = {
#include "data_inc/l09/D_L09_001B4AC8.inc"
};

MenuLabelScreen D_L09_001B4B50 DATA_SECTION(D_L09_001B4B50) = {
#include "data_inc/l09/D_L09_001B4B50.inc"
};

u32 D_L09_001B4BA8[] DATA_SECTION(D_L09_001B4BA8) = {
#include "data_inc/l09/D_L09_001B4BA8.inc"
};

MenuListScreen D_L09_001B4CC0 DATA_SECTION(D_L09_001B4CC0) = {
#include "data_inc/l09/D_L09_001B4CC0.inc"
};

MenuStreamScreen D_L09_001B4D10 DATA_SECTION(D_L09_001B4D10) = {
#include "data_inc/l09/D_L09_001B4D10.inc"
};

MenuLabelScreen D_L09_001B4D78 DATA_SECTION(D_L09_001B4D78) = {
#include "data_inc/l09/D_L09_001B4D78.inc"
};

MenuPage D_L09_001B4DD0 DATA_SECTION(D_L09_001B4DD0) = {
#include "data_inc/l09/D_L09_001B4DD0.inc"
};

MenuLabelScreen D_L09_001B4E58 DATA_SECTION(D_L09_001B4E58) = {
#include "data_inc/l09/D_L09_001B4E58.inc"
};

MenuStreamScreen D_L09_001B4EB0 DATA_SECTION(D_L09_001B4EB0) = {
#include "data_inc/l09/D_L09_001B4EB0.inc"
};

MenuTextItem D_L09_001B4F18[] DATA_SECTION(D_L09_001B4F18) = {
#include "data_inc/l09/D_L09_001B4F18.inc"
};

MenuListScreen D_L09_001B4F78 DATA_SECTION(D_L09_001B4F78) = {
#include "data_inc/l09/D_L09_001B4F78.inc"
};

u32 D_L09_001B4FC8[] DATA_SECTION(D_L09_001B4FC8) = {
#include "data_inc/l09/D_L09_001B4FC8.inc"
};

MenuLabelScreen D_L09_001B4FE8 DATA_SECTION(D_L09_001B4FE8) = {
#include "data_inc/l09/D_L09_001B4FE8.inc"
};

MenuPage D_L09_001B5040 DATA_SECTION(D_L09_001B5040) = {
#include "data_inc/l09/D_L09_001B5040.inc"
};

MenuLabelScreen D_L09_001B50C8 DATA_SECTION(D_L09_001B50C8) = {
#include "data_inc/l09/D_L09_001B50C8.inc"
};

u32 D_L09_001B5120[] DATA_SECTION(D_L09_001B5120) = {
#include "data_inc/l09/D_L09_001B5120.inc"
};

u32 D_L09_001B5160[] DATA_SECTION(D_L09_001B5160) = {
#include "data_inc/l09/D_L09_001B5160.inc"
};

MenuPage D_L09_001B51A0 DATA_SECTION(D_L09_001B51A0) = {
#include "data_inc/l09/D_L09_001B51A0.inc"
};

MenuLabelScreen D_L09_001B5228 DATA_SECTION(D_L09_001B5228) = {
#include "data_inc/l09/D_L09_001B5228.inc"
};

u32 D_L09_001B5280[] DATA_SECTION(D_L09_001B5280) = {
#include "data_inc/l09/D_L09_001B5280.inc"
};

MenuStreamScreen D_L09_001B52E8 DATA_SECTION(D_L09_001B52E8) = {
#include "data_inc/l09/D_L09_001B52E8.inc"
};

MenuLabelScreen D_L09_001B5350 DATA_SECTION(D_L09_001B5350) = {
#include "data_inc/l09/D_L09_001B5350.inc"
};

u32 D_L09_001B53A8[] DATA_SECTION(D_L09_001B53A8) = {
#include "data_inc/l09/D_L09_001B53A8.inc"
};

u32 D_L09_001B5468[] DATA_SECTION(D_L09_001B5468) = {
#include "data_inc/l09/D_L09_001B5468.inc"
};

MenuPage D_L09_001B5528 DATA_SECTION(D_L09_001B5528) = {
#include "data_inc/l09/D_L09_001B5528.inc"
};

MenuLabelScreen D_L09_001B55B0 DATA_SECTION(D_L09_001B55B0) = {
#include "data_inc/l09/D_L09_001B55B0.inc"
};

u32 D_L09_001B5608[] DATA_SECTION(D_L09_001B5608) = {
#include "data_inc/l09/D_L09_001B5608.inc"
};

MenuStreamScreen D_L09_001B5670 DATA_SECTION(D_L09_001B5670) = {
#include "data_inc/l09/D_L09_001B5670.inc"
};

MenuLabelScreen D_L09_001B56D8 DATA_SECTION(D_L09_001B56D8) = {
#include "data_inc/l09/D_L09_001B56D8.inc"
};

MenuLabelScreen D_L09_001B5730 DATA_SECTION(D_L09_001B5730) = {
#include "data_inc/l09/D_L09_001B5730.inc"
};

MenuPage D_L09_001B5788 DATA_SECTION(D_L09_001B5788) = {
#include "data_inc/l09/D_L09_001B5788.inc"
};

MenuLabelScreen D_L09_001B5810 DATA_SECTION(D_L09_001B5810) = {
#include "data_inc/l09/D_L09_001B5810.inc"
};

MenuTextItem D_L09_001B5868[] DATA_SECTION(D_L09_001B5868) = {
#include "data_inc/l09/D_L09_001B5868.inc"
};
DATA_ALIGNMENT(D_L09_001B5868, u32);

u32 D_L09_001B5890[] DATA_SECTION(D_L09_001B5890) = {
#include "data_inc/l09/D_L09_001B5890.inc"
};

MenuLabelScreen D_L09_001B5958 DATA_SECTION(D_L09_001B5958) = {
#include "data_inc/l09/D_L09_001B5958.inc"
};

u32 D_L09_001B59B0[] DATA_SECTION(D_L09_001B59B0) = {
#include "data_inc/l09/D_L09_001B59B0.inc"
};

u32 D_L09_001B59D8[] DATA_SECTION(D_L09_001B59D8) = {
#include "data_inc/l09/D_L09_001B59D8.inc"
};

MenuPage D_L09_001B5A18 DATA_SECTION(D_L09_001B5A18) = {
#include "data_inc/l09/D_L09_001B5A18.inc"
};

MenuLabelScreen D_L09_001B5AA0 DATA_SECTION(D_L09_001B5AA0) = {
#include "data_inc/l09/D_L09_001B5AA0.inc"
};

u32 D_L09_001B5AF8[] DATA_SECTION(D_L09_001B5AF8) = {
#include "data_inc/l09/D_L09_001B5AF8.inc"
};

MenuPage D_L09_001B5B48 DATA_SECTION(D_L09_001B5B48) = {
#include "data_inc/l09/D_L09_001B5B48.inc"
};

u32 D_L09_001B5BD0[] DATA_SECTION(D_L09_001B5BD0) = {
#include "data_inc/l09/D_L09_001B5BD0.inc"
};

MenuLabelScreen D_L09_001B5C58 DATA_SECTION(D_L09_001B5C58) = {
#include "data_inc/l09/D_L09_001B5C58.inc"
};

MenuLabelScreen D_L09_001B5CB0 DATA_SECTION(D_L09_001B5CB0) = {
#include "data_inc/l09/D_L09_001B5CB0.inc"
};

u32 D_L09_001B5D08[] DATA_SECTION(D_L09_001B5D08) = {
#include "data_inc/l09/D_L09_001B5D08.inc"
};

u32 D_L09_001B5D60[] DATA_SECTION(D_L09_001B5D60) = {
#include "data_inc/l09/D_L09_001B5D60.inc"
};

u32 D_L09_001B5DB0[] DATA_SECTION(D_L09_001B5DB0) = {
#include "data_inc/l09/D_L09_001B5DB0.inc"
};

MenuTextItem D_L09_001B5E00[] DATA_SECTION(D_L09_001B5E00) = {
#include "data_inc/l09/D_L09_001B5E00.inc"
};
DATA_ALIGNMENT(D_L09_001B5E00, u32);

MenuListScreen D_L09_001B5E28 DATA_SECTION(D_L09_001B5E28) = {
#include "data_inc/l09/D_L09_001B5E28.inc"
};

MenuStreamScreen D_L09_001B5E78 DATA_SECTION(D_L09_001B5E78) = {
#include "data_inc/l09/D_L09_001B5E78.inc"
};

MenuPage D_L09_001B5EE0 DATA_SECTION(D_L09_001B5EE0) = {
#include "data_inc/l09/D_L09_001B5EE0.inc"
};

MenuLabelScreen D_L09_001B5F68 DATA_SECTION(D_L09_001B5F68) = {
#include "data_inc/l09/D_L09_001B5F68.inc"
};

u32 D_L09_001B5FC0[] DATA_SECTION(D_L09_001B5FC0) = {
#include "data_inc/l09/D_L09_001B5FC0.inc"
};

u32 D_L09_001B6020[] DATA_SECTION(D_L09_001B6020) = {
#include "data_inc/l09/D_L09_001B6020.inc"
};

MenuPage D_L09_001B6060 DATA_SECTION(D_L09_001B6060) = {
#include "data_inc/l09/D_L09_001B6060.inc"
};

u32 D_L09_001B60E8[] DATA_SECTION(D_L09_001B60E8) = {
#include "data_inc/l09/D_L09_001B60E8.inc"
};

MenuPage D_L09_001B6138 DATA_SECTION(D_L09_001B6138) = {
#include "data_inc/l09/D_L09_001B6138.inc"
};

MenuLabelScreen D_L09_001B61C0 DATA_SECTION(D_L09_001B61C0) = {
#include "data_inc/l09/D_L09_001B61C0.inc"
};

MenuStreamScreen D_L09_001B6218 DATA_SECTION(D_L09_001B6218) = {
#include "data_inc/l09/D_L09_001B6218.inc"
};

u32 D_L09_001B6280[] DATA_SECTION(D_L09_001B6280) = {
#include "data_inc/l09/D_L09_001B6280.inc"
};

u32 D_L09_001B62E0[] DATA_SECTION(D_L09_001B62E0) = {
#include "data_inc/l09/D_L09_001B62E0.inc"
};

u32 D_L09_001B6348[] DATA_SECTION(D_L09_001B6348) = {
#include "data_inc/l09/D_L09_001B6348.inc"
};

u32 D_L09_001B6408[] DATA_SECTION(D_L09_001B6408) = {
#include "data_inc/l09/D_L09_001B6408.inc"
};

MenuLabelScreen D_L09_001B6430 DATA_SECTION(D_L09_001B6430) = {
#include "data_inc/l09/D_L09_001B6430.inc"
};

u32 D_L09_001B6488[] DATA_SECTION(D_L09_001B6488) = {
#include "data_inc/l09/D_L09_001B6488.inc"
};

MenuLabelScreen D_L09_001B64B0 DATA_SECTION(D_L09_001B64B0) = {
#include "data_inc/l09/D_L09_001B64B0.inc"
};

MenuPage D_L09_001B6508 DATA_SECTION(D_L09_001B6508) = {
#include "data_inc/l09/D_L09_001B6508.inc"
};

MenuStreamScreen D_L09_001B6590 DATA_SECTION(D_L09_001B6590) = {
#include "data_inc/l09/D_L09_001B6590.inc"
};

u32 D_L09_001B65F8[] DATA_SECTION(D_L09_001B65F8) = {
#include "data_inc/l09/D_L09_001B65F8.inc"
};

u32 D_L09_001B6738[] DATA_SECTION(D_L09_001B6738) = {
#include "data_inc/l09/D_L09_001B6738.inc"
};

u32 D_L09_001B67E0[] DATA_SECTION(D_L09_001B67E0) = {
#include "data_inc/l09/D_L09_001B67E0.inc"
};

u32 D_L09_001B6810[] DATA_SECTION(D_L09_001B6810) = {
#include "data_inc/l09/D_L09_001B6810.inc"
};

MenuListScreen D_L09_001B6900 DATA_SECTION(D_L09_001B6900) = {
#include "data_inc/l09/D_L09_001B6900.inc"
};

u32 D_L09_001B6950[] DATA_SECTION(D_L09_001B6950) = {
#include "data_inc/l09/D_L09_001B6950.inc"
};

u32 D_L09_001B69D0[] DATA_SECTION(D_L09_001B69D0) = {
#include "data_inc/l09/D_L09_001B69D0.inc"
};

u32 D_L09_001B6A38[] DATA_SECTION(D_L09_001B6A38) = {
#include "data_inc/l09/D_L09_001B6A38.inc"
};

u32 D_L09_001B6B80[] DATA_SECTION(D_L09_001B6B80) = {
#include "data_inc/l09/D_L09_001B6B80.inc"
};

u32 D_L09_001B6BD0[] DATA_SECTION(D_L09_001B6BD0) = {
#include "data_inc/l09/D_L09_001B6BD0.inc"
};

MenuTextItem D_L09_001B6C28[] DATA_SECTION(D_L09_001B6C28) = {
#include "data_inc/l09/D_L09_001B6C28.inc"
};
DATA_ALIGNMENT(D_L09_001B6C28, u32);

MenuListScreen D_L09_001B6C50 DATA_SECTION(D_L09_001B6C50) = {
#include "data_inc/l09/D_L09_001B6C50.inc"
};

MenuPage D_L09_001B6CA0 DATA_SECTION(D_L09_001B6CA0) = {
#include "data_inc/l09/D_L09_001B6CA0.inc"
};

MenuLabelScreen D_L09_001B6D28 DATA_SECTION(D_L09_001B6D28) = {
#include "data_inc/l09/D_L09_001B6D28.inc"
};

MenuTextItem D_L09_001B6D80[] DATA_SECTION(D_L09_001B6D80) = {
#include "data_inc/l09/D_L09_001B6D80.inc"
};

int D_L09_001B6DF8[] DATA_SECTION(D_L09_001B6DF8) = {
#include "data_inc/l09/D_L09_001B6DF8.inc"
};

MenuLabelScreen D_L09_001B6E20 DATA_SECTION(D_L09_001B6E20) = {
#include "data_inc/l09/D_L09_001B6E20.inc"
};

MenuListScreen D_L09_001B6E78 DATA_SECTION(D_L09_001B6E78) = {
#include "data_inc/l09/D_L09_001B6E78.inc"
};

u32 D_L09_001B6EC8[] DATA_SECTION(D_L09_001B6EC8) = {
#include "data_inc/l09/D_L09_001B6EC8.inc"
};

MenuLabelScreen D_L09_001B7040 DATA_SECTION(D_L09_001B7040) = {
#include "data_inc/l09/D_L09_001B7040.inc"
};

u32 D_L09_001B7098[] DATA_SECTION(D_L09_001B7098) = {
#include "data_inc/l09/D_L09_001B7098.inc"
};

MenuStreamScreen D_L09_001B70F0 DATA_SECTION(D_L09_001B70F0) = {
#include "data_inc/l09/D_L09_001B70F0.inc"
};

MenuStreamScreen D_L09_001B7158 DATA_SECTION(D_L09_001B7158) = {
#include "data_inc/l09/D_L09_001B7158.inc"
};

MenuPage D_L09_001B71C0 DATA_SECTION(D_L09_001B71C0) = {
#include "data_inc/l09/D_L09_001B71C0.inc"
};

MenuLabelScreen D_L09_001B7248 DATA_SECTION(D_L09_001B7248) = {
#include "data_inc/l09/D_L09_001B7248.inc"
};

u32 D_L09_001B72A0[] DATA_SECTION(D_L09_001B72A0) = {
#include "data_inc/l09/D_L09_001B72A0.inc"
};

MenuStreamScreen D_L09_001B72F8 DATA_SECTION(D_L09_001B72F8) = {
#include "data_inc/l09/D_L09_001B72F8.inc"
};

MenuTextItem D_L09_001B7360[] DATA_SECTION(D_L09_001B7360) = {
#include "data_inc/l09/D_L09_001B7360.inc"
};
DATA_ALIGNMENT(D_L09_001B7360, u32);

u32 D_L09_001B74D8[] DATA_SECTION(D_L09_001B74D8) = {
#include "data_inc/l09/D_L09_001B74D8.inc"
};

MenuLabelScreen D_L09_001B75C8 DATA_SECTION(D_L09_001B75C8) = {
#include "data_inc/l09/D_L09_001B75C8.inc"
};

MenuListScreen D_L09_001B7620 DATA_SECTION(D_L09_001B7620) = {
#include "data_inc/l09/D_L09_001B7620.inc"
};

MenuPage D_L09_001B7670 DATA_SECTION(D_L09_001B7670) = {
#include "data_inc/l09/D_L09_001B7670.inc"
};

u32 D_L09_001B76F8[] DATA_SECTION(D_L09_001B76F8) = {
#include "data_inc/l09/D_L09_001B76F8.inc"
};

MenuTextItem D_L09_001B77B8[] DATA_SECTION(D_L09_001B77B8) = {
#include "data_inc/l09/D_L09_001B77B8.inc"
};
DATA_ALIGNMENT(D_L09_001B77B8, u32);

u32 D_L09_001B77E0[] DATA_SECTION(D_L09_001B77E0) = {
#include "data_inc/l09/D_L09_001B77E0.inc"
};

u32 D_L09_001B78E0[] DATA_SECTION(D_L09_001B78E0) = {
#include "data_inc/l09/D_L09_001B78E0.inc"
};

u32 D_L09_001B7938[] DATA_SECTION(D_L09_001B7938) = {
#include "data_inc/l09/D_L09_001B7938.inc"
};

u32 D_L09_001B79C0[] DATA_SECTION(D_L09_001B79C0) = {
#include "data_inc/l09/D_L09_001B79C0.inc"
};

u32 D_L09_001B7A18[] DATA_SECTION(D_L09_001B7A18) = {
#include "data_inc/l09/D_L09_001B7A18.inc"
};

int D_L09_001B7A6C DATA_SECTION(D_L09_001B7A6C) = {0};

MenuStreamScreen D_L09_001B7A70 DATA_SECTION(D_L09_001B7A70) = {
#include "data_inc/l09/D_L09_001B7A70.inc"
};

u32 D_L09_001B7AD8[] DATA_SECTION(D_L09_001B7AD8) = {
#include "data_inc/l09/D_L09_001B7AD8.inc"
};

MenuStreamScreen D_L09_001B7B60 DATA_SECTION(D_L09_001B7B60) = {
#include "data_inc/l09/D_L09_001B7B60.inc"
};

MenuLabelScreen D_L09_001B7BC8 DATA_SECTION(D_L09_001B7BC8) = {
#include "data_inc/l09/D_L09_001B7BC8.inc"
};

MenuTextItem D_L09_001B7C20[] DATA_SECTION(D_L09_001B7C20) = {
#include "data_inc/l09/D_L09_001B7C20.inc"
};

MenuListScreen D_L09_001B7C50 DATA_SECTION(D_L09_001B7C50) = {
#include "data_inc/l09/D_L09_001B7C50.inc"
};

u32 D_L09_001B7CA0[] DATA_SECTION(D_L09_001B7CA0) = {
#include "data_inc/l09/D_L09_001B7CA0.inc"
};

MenuLabelScreen D_L09_001B7D18 DATA_SECTION(D_L09_001B7D18) = {
#include "data_inc/l09/D_L09_001B7D18.inc"
};

MenuPage D_L09_001B7D70 DATA_SECTION(D_L09_001B7D70) = {
#include "data_inc/l09/D_L09_001B7D70.inc"
};

MenuLabelScreen D_L09_001B7DF8 DATA_SECTION(D_L09_001B7DF8) = {
#include "data_inc/l09/D_L09_001B7DF8.inc"
};

MenuTextItem D_L09_001B7E50[] DATA_SECTION(D_L09_001B7E50) = {
#include "data_inc/l09/D_L09_001B7E50.inc"
};

MenuListScreen D_L09_001B7E80 DATA_SECTION(D_L09_001B7E80) = {
#include "data_inc/l09/D_L09_001B7E80.inc"
};

MenuStreamScreen D_L09_001B7ED0 DATA_SECTION(D_L09_001B7ED0) = {
#include "data_inc/l09/D_L09_001B7ED0.inc"
};

MenuTextItem D_L09_001B7F38[] DATA_SECTION(D_L09_001B7F38) = {
#include "data_inc/l09/D_L09_001B7F38.inc"
};
DATA_ALIGNMENT(D_L09_001B7F38, u32);

MenuListScreen D_L09_001B7F60 DATA_SECTION(D_L09_001B7F60) = {
#include "data_inc/l09/D_L09_001B7F60.inc"
};

MenuPage D_L09_001B7FB0 DATA_SECTION(D_L09_001B7FB0) = {
#include "data_inc/l09/D_L09_001B7FB0.inc"
};

MenuLabelScreen D_L09_001B8038 DATA_SECTION(D_L09_001B8038) = {
#include "data_inc/l09/D_L09_001B8038.inc"
};

MenuOption D_L09_001B8090[13] DATA_SECTION(D_L09_001B8090) = {0};
DATA_ALIGNMENT(D_L09_001B8090, u32);

u32 D_L09_001B8198[] DATA_SECTION(D_L09_001B8198) = {
#include "data_inc/l09/D_L09_001B8198.inc"
};

MenuTextItem D_L09_001B81D8[] DATA_SECTION(D_L09_001B81D8) = {
#include "data_inc/l09/D_L09_001B81D8.inc"
};
DATA_ALIGNMENT(D_L09_001B81D8, u32);

MenuListScreen D_L09_001B8200 DATA_SECTION(D_L09_001B8200) = {
#include "data_inc/l09/D_L09_001B8200.inc"
};

MenuPage D_L09_001B8250 DATA_SECTION(D_L09_001B8250) = {
#include "data_inc/l09/D_L09_001B8250.inc"
};

MenuLabelScreen D_L09_001B82D8 DATA_SECTION(D_L09_001B82D8) = {
#include "data_inc/l09/D_L09_001B82D8.inc"
};

MenuTextItem D_L09_001B8330[] DATA_SECTION(D_L09_001B8330) = {
#include "data_inc/l09/D_L09_001B8330.inc"
};
DATA_ALIGNMENT(D_L09_001B8330, u32);

MenuListScreen D_L09_001B8358 DATA_SECTION(D_L09_001B8358) = {
#include "data_inc/l09/D_L09_001B8358.inc"
};

MenuTextItem D_L09_001B83A8[] DATA_SECTION(D_L09_001B83A8) = {
#include "data_inc/l09/D_L09_001B83A8.inc"
};

MenuListScreen D_L09_001B8510 DATA_SECTION(D_L09_001B8510) = {
#include "data_inc/l09/D_L09_001B8510.inc"
};

MenuPage D_L09_001B8560 DATA_SECTION(D_L09_001B8560) = {
#include "data_inc/l09/D_L09_001B8560.inc"
};

MenuLabelScreen D_L09_001B85E8 DATA_SECTION(D_L09_001B85E8) = {
#include "data_inc/l09/D_L09_001B85E8.inc"
};

MenuTextItem D_L09_001B8640[] DATA_SECTION(D_L09_001B8640) = {
#include "data_inc/l09/D_L09_001B8640.inc"
};

MenuTextItem D_L09_001B8670[] DATA_SECTION(D_L09_001B8670) = {
#include "data_inc/l09/D_L09_001B8670.inc"
};
DATA_ALIGNMENT(D_L09_001B8670, u32);

MenuTextItem D_L09_001B86C8[] DATA_SECTION(D_L09_001B86C8) = {
#include "data_inc/l09/D_L09_001B86C8.inc"
};
DATA_ALIGNMENT(D_L09_001B86C8, u32);

MenuTextItem D_L09_001B8708[] DATA_SECTION(D_L09_001B8708) = {
#include "data_inc/l09/D_L09_001B8708.inc"
};

MenuTextItem D_L09_001B8768[] DATA_SECTION(D_L09_001B8768) = {
#include "data_inc/l09/D_L09_001B8768.inc"
};
DATA_ALIGNMENT(D_L09_001B8768, u32);

MenuTextItem D_L09_001B8790[] DATA_SECTION(D_L09_001B8790) = {
#include "data_inc/l09/D_L09_001B8790.inc"
};

MenuTextItem D_L09_001B87D8[] DATA_SECTION(D_L09_001B87D8) = {
#include "data_inc/l09/D_L09_001B87D8.inc"
};
DATA_ALIGNMENT(D_L09_001B87D8, u32);

MenuTextItem D_L09_001B8800[] DATA_SECTION(D_L09_001B8800) = {
#include "data_inc/l09/D_L09_001B8800.inc"
};
DATA_ALIGNMENT(D_L09_001B8800, u32);

MenuTextItem D_L09_001B8840[] DATA_SECTION(D_L09_001B8840) = {
#include "data_inc/l09/D_L09_001B8840.inc"
};

MenuTextItem D_L09_001B88A0[] DATA_SECTION(D_L09_001B88A0) = {
#include "data_inc/l09/D_L09_001B88A0.inc"
};
DATA_ALIGNMENT(D_L09_001B88A0, u32);

MenuTextItem D_L09_001B88C8[] DATA_SECTION(D_L09_001B88C8) = {
#include "data_inc/l09/D_L09_001B88C8.inc"
};
DATA_ALIGNMENT(D_L09_001B88C8, u32);

MenuTextItem D_L09_001B8920[] DATA_SECTION(D_L09_001B8920) = {
#include "data_inc/l09/D_L09_001B8920.inc"
};
DATA_ALIGNMENT(D_L09_001B8920, u32);

MenuTextItem D_L09_001B8960[] DATA_SECTION(D_L09_001B8960) = {
#include "data_inc/l09/D_L09_001B8960.inc"
};
DATA_ALIGNMENT(D_L09_001B8960, u32);

MenuTextItem D_L09_001B89A0[] DATA_SECTION(D_L09_001B89A0) = {
#include "data_inc/l09/D_L09_001B89A0.inc"
};

MenuTextItem D_L09_001B89E8[] DATA_SECTION(D_L09_001B89E8) = {
#include "data_inc/l09/D_L09_001B89E8.inc"
};

MenuTextItem D_L09_001B8A30[] DATA_SECTION(D_L09_001B8A30) = {
#include "data_inc/l09/D_L09_001B8A30.inc"
};

u32 D_L09_001B8A60[] DATA_SECTION(D_L09_001B8A60) = {
#include "data_inc/l09/D_L09_001B8A60.inc"
};

MenuListScreen D_L09_001B8AF8 DATA_SECTION(D_L09_001B8AF8) = {
#include "data_inc/l09/D_L09_001B8AF8.inc"
};

MenuPage D_L09_001B8B48 DATA_SECTION(D_L09_001B8B48) = {
#include "data_inc/l09/D_L09_001B8B48.inc"
};

MenuTextItem D_L09_001B8BD0[] DATA_SECTION(D_L09_001B8BD0) = {
#include "data_inc/l09/D_L09_001B8BD0.inc"
};

MenuTextItem D_L09_001B8BE8[] DATA_SECTION(D_L09_001B8BE8) = {
#include "data_inc/l09/D_L09_001B8BE8.inc"
};

MenuTextItem D_L09_001B8C00[] DATA_SECTION(D_L09_001B8C00) = {
#include "data_inc/l09/D_L09_001B8C00.inc"
};

MenuListScreen D_L09_001B8C18 DATA_SECTION(D_L09_001B8C18) = {
#include "data_inc/l09/D_L09_001B8C18.inc"
};

MenuListScreen D_L09_001B8C68 DATA_SECTION(D_L09_001B8C68) = {
#include "data_inc/l09/D_L09_001B8C68.inc"
};

MenuListScreen D_L09_001B8CB8 DATA_SECTION(D_L09_001B8CB8) = {
#include "data_inc/l09/D_L09_001B8CB8.inc"
};

u32 D_L09_001B8D08[] DATA_SECTION(D_L09_001B8D08) = {
#include "data_inc/l09/D_L09_001B8D08.inc"
};

MenuListScreen D_L09_001B8DE8 DATA_SECTION(D_L09_001B8DE8) = {
#include "data_inc/l09/D_L09_001B8DE8.inc"
};

MenuPage D_L09_001B8E38 DATA_SECTION(D_L09_001B8E38) = {
#include "data_inc/l09/D_L09_001B8E38.inc"
};

MenuPage D_L09_001B8EC0 DATA_SECTION(D_L09_001B8EC0) = {
#include "data_inc/l09/D_L09_001B8EC0.inc"
};

MenuLabelScreen D_L09_001B8F48 DATA_SECTION(D_L09_001B8F48) = {
#include "data_inc/l09/D_L09_001B8F48.inc"
};

MenuTextItem D_L09_001B8FA0[] DATA_SECTION(D_L09_001B8FA0) = {
#include "data_inc/l09/D_L09_001B8FA0.inc"
};

MenuListScreen D_L09_001B8FE8 DATA_SECTION(D_L09_001B8FE8) = {
#include "data_inc/l09/D_L09_001B8FE8.inc"
};

MenuPage D_L09_001B9038 DATA_SECTION(D_L09_001B9038) = {
#include "data_inc/l09/D_L09_001B9038.inc"
};

MenuLabelScreen D_L09_001B90C0 DATA_SECTION(D_L09_001B90C0) = {
#include "data_inc/l09/D_L09_001B90C0.inc"
};

u32 D_L09_001B9118[] DATA_SECTION(D_L09_001B9118) = {
#include "data_inc/l09/D_L09_001B9118.inc"
};

u32 D_L09_001B9140[] DATA_SECTION(D_L09_001B9140) = {
#include "data_inc/l09/D_L09_001B9140.inc"
};

u32 D_L09_001B9180[] DATA_SECTION(D_L09_001B9180) = {
#include "data_inc/l09/D_L09_001B9180.inc"
};

MenuPage D_L09_001B9208 DATA_SECTION(D_L09_001B9208) = {
#include "data_inc/l09/D_L09_001B9208.inc"
};

MenuLabelScreen D_L09_001B9290 DATA_SECTION(D_L09_001B9290) = {
#include "data_inc/l09/D_L09_001B9290.inc"
};

u32 D_L09_001B92E8[] DATA_SECTION(D_L09_001B92E8) = {
#include "data_inc/l09/D_L09_001B92E8.inc"
};

u32 D_L09_001B9338[] DATA_SECTION(D_L09_001B9338) = {
#include "data_inc/l09/D_L09_001B9338.inc"
};

u32 D_L09_001B9368[] DATA_SECTION(D_L09_001B9368) = {
#include "data_inc/l09/D_L09_001B9368.inc"
};

MenuPage D_L09_001B9440 DATA_SECTION(D_L09_001B9440) = {
#include "data_inc/l09/D_L09_001B9440.inc"
};

u32 D_L09_001B94C8[] DATA_SECTION(D_L09_001B94C8) = {
#include "data_inc/l09/D_L09_001B94C8.inc"
};

MenuGridCell D_L09_001BA670[15] DATA_SECTION(D_L09_001BA670) = {0};
DATA_ALIGNMENT(D_L09_001BA670, u16);

int D_L09_001BA708[16] DATA_SECTION(D_L09_001BA708) = {0};

MenuGridCell D_L09_001BA748[14] DATA_SECTION(D_L09_001BA748) = {0};
DATA_ALIGNMENT(D_L09_001BA748, u32);

int D_L09_001BA7D8[14] DATA_SECTION(D_L09_001BA7D8) = {0};

int D_L09_001BA810[14] DATA_SECTION(D_L09_001BA810) = {0};

u32 D_L09_001BA848[70] DATA_SECTION(D_L09_001BA848) = {0};

int gaspar_moby_killed[856] DATA_SECTION(D_L09_001BA960) = {0};

u32 gaspar_checkpoint_level_state[] DATA_SECTION(D_L09_001BB6C0) = {
#include "data_inc/l09/D_L09_001BB6C0.inc"
};

float D_L09_001BE270[] DATA_SECTION(D_L09_001BE270) = {
#include "data_inc/l09/D_L09_001BE270.inc"
};

u32 D_L09_001BE8D0[] DATA_SECTION(D_L09_001BE8D0) = {
#include "data_inc/l09/D_L09_001BE8D0.inc"
};

float D_L09_001BED70[] DATA_SECTION(D_L09_001BED70) = {
#include "data_inc/l09/D_L09_001BED70.inc"
};

float D_L09_001BF3D0[] DATA_SECTION(D_L09_001BF3D0) = {
#include "data_inc/l09/D_L09_001BF3D0.inc"
};

u32 D_L09_001BF640[] DATA_SECTION(D_L09_001BF640) = {
#include "data_inc/l09/D_L09_001BF640.inc"
};

float D_L09_001BF7C0[] DATA_SECTION(D_L09_001BF7C0) = {
#include "data_inc/l09/D_L09_001BF7C0.inc"
};

float D_L09_001BFA30[] DATA_SECTION(D_L09_001BFA30) = {
#include "data_inc/l09/D_L09_001BFA30.inc"
};

u32 D_L09_001BFD40[] DATA_SECTION(D_L09_001BFD40) = {
#include "data_inc/l09/D_L09_001BFD40.inc"
};

u8 D_L09_001C0000[] DATA_SECTION(D_L09_001C0000) = {
#include "data_inc/l09/D_L09_001C0000.inc"
};

u8 D_L09_001C0003[] DATA_SECTION(D_L09_001C0003) = {
#include "data_inc/l09/D_L09_001C0003.inc"
};

u8 D_L09_001C0005[] DATA_SECTION(D_L09_001C0005) = {
#include "data_inc/l09/D_L09_001C0005.inc"
};

u8 D_L09_001C0017[] DATA_SECTION(D_L09_001C0017) = {
#include "data_inc/l09/D_L09_001C0017.inc"
};

u8 D_L09_001C001C[] DATA_SECTION(D_L09_001C001C) = {
#include "data_inc/l09/D_L09_001C001C.inc"
};

u8 D_L09_001C001F[] DATA_SECTION(D_L09_001C001F) = {
#include "data_inc/l09/D_L09_001C001F.inc"
};

u8 D_L09_001C0025[] DATA_SECTION(D_L09_001C0025) = {
#include "data_inc/l09/D_L09_001C0025.inc"
};

u32 D_L09_001C0040[] DATA_SECTION(D_L09_001C0040) = {
#include "data_inc/l09/D_L09_001C0040.inc"
};

float D_L09_001C0350[] DATA_SECTION(D_L09_001C0350) = {
#include "data_inc/l09/D_L09_001C0350.inc"
};

u32 D_L09_001C05F0[] DATA_SECTION(D_L09_001C05F0) = {
#include "data_inc/l09/D_L09_001C05F0.inc"
};

u32 D_L09_001C07D0[] DATA_SECTION(D_L09_001C07D0) = {
#include "data_inc/l09/D_L09_001C07D0.inc"
};

char D_L09_001C22CC[4] DATA_SECTION(D_L09_001C22CC) =
#include "data_inc/l09/D_L09_001C22CC.inc"
    ;

u32 D_L09_001C22D0[] DATA_SECTION(D_L09_001C22D0) = {
#include "data_inc/l09/D_L09_001C22D0.inc"
};

u32 D_L09_001C2B90[] DATA_SECTION(D_L09_001C2B90) = {
#include "data_inc/l09/D_L09_001C2B90.inc"
};

u32 D_L09_001C2C20[] DATA_SECTION(D_L09_001C2C20) = {
#include "data_inc/l09/D_L09_001C2C20.inc"
};

u32 D_L09_001C31B0[] DATA_SECTION(D_L09_001C31B0) = {
#include "data_inc/l09/D_L09_001C31B0.inc"
};

u32 D_L09_001C33B0[] DATA_SECTION(D_L09_001C33B0) = {
#include "data_inc/l09/D_L09_001C33B0.inc"
};

int scaled_entries_gs_setup_packet[] DATA_SECTION(D_L09_001CB6F0) = {
#include "data_inc/l09/D_L09_001CB6F0.inc"
};

float D_L09_001CBD60[] DATA_SECTION(D_L09_001CBD60) = {
#include "data_inc/l09/D_L09_001CBD60.inc"
};

u32 D_L09_001CC140[] DATA_SECTION(D_L09_001CC140) = {
#include "data_inc/l09/D_L09_001CC140.inc"
};

float D_L09_001CC320[] DATA_SECTION(D_L09_001CC320) = {
#include "data_inc/l09/D_L09_001CC320.inc"
};

float D_L09_001CC510[] DATA_SECTION(D_L09_001CC510) = {
#include "data_inc/l09/D_L09_001CC510.inc"
};

u32 D_L09_001CC930[] DATA_SECTION(D_L09_001CC930) = {
#include "data_inc/l09/D_L09_001CC930.inc"
};

float D_L09_001CCB30[] DATA_SECTION(D_L09_001CCB30) = {
#include "data_inc/l09/D_L09_001CCB30.inc"
};

float D_L09_001CCD40[] DATA_SECTION(D_L09_001CCD40) = {
#include "data_inc/l09/D_L09_001CCD40.inc"
};

u32 D_L09_001CD160[] DATA_SECTION(D_L09_001CD160) = {
#include "data_inc/l09/D_L09_001CD160.inc"
};

float D_L09_001CD360[] DATA_SECTION(D_L09_001CD360) = {
#include "data_inc/l09/D_L09_001CD360.inc"
};

float D_L09_001CD570[] DATA_SECTION(D_L09_001CD570) = {
#include "data_inc/l09/D_L09_001CD570.inc"
};

u32 D_L09_001CD840[] DATA_SECTION(D_L09_001CD840) = {
#include "data_inc/l09/D_L09_001CD840.inc"
};

u32 D_L09_001CDA00[] DATA_SECTION(D_L09_001CDA00) = {
#include "data_inc/l09/D_L09_001CDA00.inc"
};

u8 D_L09_001D0000 DATA_SECTION(D_L09_001D0000) = 0;

u8 D_L09_001D0001[20] DATA_SECTION(D_L09_001D0001) = {0};

u8 D_L09_001D0015[6] DATA_SECTION(D_L09_001D0015) = {0};

u8 D_L09_001D001B[2] DATA_SECTION(D_L09_001D001B) = {0};

u8 D_L09_001D001D[6] DATA_SECTION(D_L09_001D001D) = {0};

u8 D_L09_001D0023 DATA_SECTION(D_L09_001D0023) = 0;

u16 D_L09_001D0024[5] DATA_SECTION(D_L09_001D0024) = {0};

u16 D_L09_001D002E[] DATA_SECTION(D_L09_001D002E) = {
#include "data_inc/l09/D_L09_001D002E.inc"
};

float D_L09_001D2F80[] DATA_SECTION(D_L09_001D2F80) = {
#include "data_inc/l09/D_L09_001D2F80.inc"
};

float D_L09_001D3190[] DATA_SECTION(D_L09_001D3190) = {
#include "data_inc/l09/D_L09_001D3190.inc"
};

float D_L09_001D32F0[] DATA_SECTION(D_L09_001D32F0) = {
#include "data_inc/l09/D_L09_001D32F0.inc"
};

float D_L09_001D3710[] DATA_SECTION(D_L09_001D3710) = {
#include "data_inc/l09/D_L09_001D3710.inc"
};

float D_L09_001D39D0[] DATA_SECTION(D_L09_001D39D0) = {
#include "data_inc/l09/D_L09_001D39D0.inc"
};

float D_L09_001D3DF0[] DATA_SECTION(D_L09_001D3DF0) = {
#include "data_inc/l09/D_L09_001D3DF0.inc"
};

float D_L09_001D40B0[] DATA_SECTION(D_L09_001D40B0) = {
#include "data_inc/l09/D_L09_001D40B0.inc"
};

float D_L09_001D42C0[] DATA_SECTION(D_L09_001D42C0) = {
#include "data_inc/l09/D_L09_001D42C0.inc"
};

float D_L09_001D4420[] DATA_SECTION(D_L09_001D4420) = {
#include "data_inc/l09/D_L09_001D4420.inc"
};

float D_L09_001D4630[] DATA_SECTION(D_L09_001D4630) = {
#include "data_inc/l09/D_L09_001D4630.inc"
};

float D_L09_001D4790[] DATA_SECTION(D_L09_001D4790) = {
#include "data_inc/l09/D_L09_001D4790.inc"
};

float D_L09_001D4BB0[] DATA_SECTION(D_L09_001D4BB0) = {
#include "data_inc/l09/D_L09_001D4BB0.inc"
};

float D_L09_001D4E70[] DATA_SECTION(D_L09_001D4E70) = {
#include "data_inc/l09/D_L09_001D4E70.inc"
};

float D_L09_001D5290[] DATA_SECTION(D_L09_001D5290) = {
#include "data_inc/l09/D_L09_001D5290.inc"
};

float D_L09_001D5550[] DATA_SECTION(D_L09_001D5550) = {
#include "data_inc/l09/D_L09_001D5550.inc"
};

float D_L09_001D5760[] DATA_SECTION(D_L09_001D5760) = {
#include "data_inc/l09/D_L09_001D5760.inc"
};

float D_L09_001D58C0[] DATA_SECTION(D_L09_001D58C0) = {
#include "data_inc/l09/D_L09_001D58C0.inc"
};

float D_L09_001D5AD0[] DATA_SECTION(D_L09_001D5AD0) = {
#include "data_inc/l09/D_L09_001D5AD0.inc"
};

float D_L09_001D5C30[] DATA_SECTION(D_L09_001D5C30) = {
#include "data_inc/l09/D_L09_001D5C30.inc"
};

float D_L09_001D6050[] DATA_SECTION(D_L09_001D6050) = {
#include "data_inc/l09/D_L09_001D6050.inc"
};

float D_L09_001D6310[] DATA_SECTION(D_L09_001D6310) = {
#include "data_inc/l09/D_L09_001D6310.inc"
};

float D_L09_001D6730[] DATA_SECTION(D_L09_001D6730) = {
#include "data_inc/l09/D_L09_001D6730.inc"
};

float D_L09_001D69F0[] DATA_SECTION(D_L09_001D69F0) = {
#include "data_inc/l09/D_L09_001D69F0.inc"
};

float D_L09_001D6C00[] DATA_SECTION(D_L09_001D6C00) = {
#include "data_inc/l09/D_L09_001D6C00.inc"
};

float D_L09_001D6D60[] DATA_SECTION(D_L09_001D6D60) = {
#include "data_inc/l09/D_L09_001D6D60.inc"
};

float D_L09_001D6F70[] DATA_SECTION(D_L09_001D6F70) = {
#include "data_inc/l09/D_L09_001D6F70.inc"
};

float D_L09_001D70D0[] DATA_SECTION(D_L09_001D70D0) = {
#include "data_inc/l09/D_L09_001D70D0.inc"
};

float D_L09_001D74F0[] DATA_SECTION(D_L09_001D74F0) = {
#include "data_inc/l09/D_L09_001D74F0.inc"
};

float D_L09_001D77B0[] DATA_SECTION(D_L09_001D77B0) = {
#include "data_inc/l09/D_L09_001D77B0.inc"
};

float D_L09_001D7BD0[] DATA_SECTION(D_L09_001D7BD0) = {
#include "data_inc/l09/D_L09_001D7BD0.inc"
};

float D_L09_001D7E90[] DATA_SECTION(D_L09_001D7E90) = {
#include "data_inc/l09/D_L09_001D7E90.inc"
};

float D_L09_001D80A0[] DATA_SECTION(D_L09_001D80A0) = {
#include "data_inc/l09/D_L09_001D80A0.inc"
};

float D_L09_001D8200[] DATA_SECTION(D_L09_001D8200) = {
#include "data_inc/l09/D_L09_001D8200.inc"
};

float D_L09_001D8410[] DATA_SECTION(D_L09_001D8410) = {
#include "data_inc/l09/D_L09_001D8410.inc"
};

float D_L09_001D8570[] DATA_SECTION(D_L09_001D8570) = {
#include "data_inc/l09/D_L09_001D8570.inc"
};

float D_L09_001D8990[] DATA_SECTION(D_L09_001D8990) = {
#include "data_inc/l09/D_L09_001D8990.inc"
};

float D_L09_001D8C50[] DATA_SECTION(D_L09_001D8C50) = {
#include "data_inc/l09/D_L09_001D8C50.inc"
};

float D_L09_001D9070[] DATA_SECTION(D_L09_001D9070) = {
#include "data_inc/l09/D_L09_001D9070.inc"
};

float D_L09_001D9330[] DATA_SECTION(D_L09_001D9330) = {
#include "data_inc/l09/D_L09_001D9330.inc"
};

float D_L09_001D9540[] DATA_SECTION(D_L09_001D9540) = {
#include "data_inc/l09/D_L09_001D9540.inc"
};

float D_L09_001D96A0[] DATA_SECTION(D_L09_001D96A0) = {
#include "data_inc/l09/D_L09_001D96A0.inc"
};

float D_L09_001D98B0[] DATA_SECTION(D_L09_001D98B0) = {
#include "data_inc/l09/D_L09_001D98B0.inc"
};

float D_L09_001D9A10[] DATA_SECTION(D_L09_001D9A10) = {
#include "data_inc/l09/D_L09_001D9A10.inc"
};

float D_L09_001D9E30[] DATA_SECTION(D_L09_001D9E30) = {
#include "data_inc/l09/D_L09_001D9E30.inc"
};

float D_L09_001DA0F0[] DATA_SECTION(D_L09_001DA0F0) = {
#include "data_inc/l09/D_L09_001DA0F0.inc"
};

float D_L09_001DA510[] DATA_SECTION(D_L09_001DA510) = {
#include "data_inc/l09/D_L09_001DA510.inc"
};

float D_L09_001DA7D0[] DATA_SECTION(D_L09_001DA7D0) = {
#include "data_inc/l09/D_L09_001DA7D0.inc"
};

float D_L09_001DA9E0[] DATA_SECTION(D_L09_001DA9E0) = {
#include "data_inc/l09/D_L09_001DA9E0.inc"
};

float D_L09_001DAB40[] DATA_SECTION(D_L09_001DAB40) = {
#include "data_inc/l09/D_L09_001DAB40.inc"
};

float D_L09_001DAD50[] DATA_SECTION(D_L09_001DAD50) = {
#include "data_inc/l09/D_L09_001DAD50.inc"
};

float D_L09_001DAEB0[] DATA_SECTION(D_L09_001DAEB0) = {
#include "data_inc/l09/D_L09_001DAEB0.inc"
};

float D_L09_001DB2D0[] DATA_SECTION(D_L09_001DB2D0) = {
#include "data_inc/l09/D_L09_001DB2D0.inc"
};

float D_L09_001DB590[] DATA_SECTION(D_L09_001DB590) = {
#include "data_inc/l09/D_L09_001DB590.inc"
};

float D_L09_001DB9B0[] DATA_SECTION(D_L09_001DB9B0) = {
#include "data_inc/l09/D_L09_001DB9B0.inc"
};

float D_L09_001DBC70[] DATA_SECTION(D_L09_001DBC70) = {
#include "data_inc/l09/D_L09_001DBC70.inc"
};

float D_L09_001DBE80[] DATA_SECTION(D_L09_001DBE80) = {
#include "data_inc/l09/D_L09_001DBE80.inc"
};

float D_L09_001DBFE0[] DATA_SECTION(D_L09_001DBFE0) = {
#include "data_inc/l09/D_L09_001DBFE0.inc"
};

float D_L09_001DC1F0[] DATA_SECTION(D_L09_001DC1F0) = {
#include "data_inc/l09/D_L09_001DC1F0.inc"
};

float D_L09_001DC350[] DATA_SECTION(D_L09_001DC350) = {
#include "data_inc/l09/D_L09_001DC350.inc"
};

float D_L09_001DC770[] DATA_SECTION(D_L09_001DC770) = {
#include "data_inc/l09/D_L09_001DC770.inc"
};

float D_L09_001DCA30[] DATA_SECTION(D_L09_001DCA30) = {
#include "data_inc/l09/D_L09_001DCA30.inc"
};

float D_L09_001DCE50[] DATA_SECTION(D_L09_001DCE50) = {
#include "data_inc/l09/D_L09_001DCE50.inc"
};

float D_L09_001DD110[] DATA_SECTION(D_L09_001DD110) = {
#include "data_inc/l09/D_L09_001DD110.inc"
};

float D_L09_001DD320[] DATA_SECTION(D_L09_001DD320) = {
#include "data_inc/l09/D_L09_001DD320.inc"
};

float D_L09_001DD480[] DATA_SECTION(D_L09_001DD480) = {
#include "data_inc/l09/D_L09_001DD480.inc"
};

float D_L09_001DD690[] DATA_SECTION(D_L09_001DD690) = {
#include "data_inc/l09/D_L09_001DD690.inc"
};

float D_L09_001DD7F0[] DATA_SECTION(D_L09_001DD7F0) = {
#include "data_inc/l09/D_L09_001DD7F0.inc"
};

float D_L09_001DDC10[] DATA_SECTION(D_L09_001DDC10) = {
#include "data_inc/l09/D_L09_001DDC10.inc"
};

float D_L09_001DDED0[] DATA_SECTION(D_L09_001DDED0) = {
#include "data_inc/l09/D_L09_001DDED0.inc"
};

float D_L09_001DE2F0[] DATA_SECTION(D_L09_001DE2F0) = {
#include "data_inc/l09/D_L09_001DE2F0.inc"
};

float D_L09_001DE5B0[] DATA_SECTION(D_L09_001DE5B0) = {
#include "data_inc/l09/D_L09_001DE5B0.inc"
};

float D_L09_001DE7C0[] DATA_SECTION(D_L09_001DE7C0) = {
#include "data_inc/l09/D_L09_001DE7C0.inc"
};

float D_L09_001DE920[] DATA_SECTION(D_L09_001DE920) = {
#include "data_inc/l09/D_L09_001DE920.inc"
};

float D_L09_001DEB30[] DATA_SECTION(D_L09_001DEB30) = {
#include "data_inc/l09/D_L09_001DEB30.inc"
};

float D_L09_001DEC90[] DATA_SECTION(D_L09_001DEC90) = {
#include "data_inc/l09/D_L09_001DEC90.inc"
};

float D_L09_001DF0B0[] DATA_SECTION(D_L09_001DF0B0) = {
#include "data_inc/l09/D_L09_001DF0B0.inc"
};

float D_L09_001DF370[] DATA_SECTION(D_L09_001DF370) = {
#include "data_inc/l09/D_L09_001DF370.inc"
};

float D_L09_001DF790[] DATA_SECTION(D_L09_001DF790) = {
#include "data_inc/l09/D_L09_001DF790.inc"
};

float D_L09_001DFA50[] DATA_SECTION(D_L09_001DFA50) = {
#include "data_inc/l09/D_L09_001DFA50.inc"
};

float D_L09_001DFC60[] DATA_SECTION(D_L09_001DFC60) = {
#include "data_inc/l09/D_L09_001DFC60.inc"
};

float D_L09_001DFDC0[] DATA_SECTION(D_L09_001DFDC0) = {
#include "data_inc/l09/D_L09_001DFDC0.inc"
};

float D_L09_001DFFD0[] DATA_SECTION(D_L09_001DFFD0) = {
#include "data_inc/l09/D_L09_001DFFD0.inc"
};

u16 D_L09_001E0000 DATA_SECTION(D_L09_001E0000) = 0;

u8 D_L09_001E0002[] DATA_SECTION(D_L09_001E0002) = {
#include "data_inc/l09/D_L09_001E0002.inc"
};

u8 D_L09_001E001D DATA_SECTION(D_L09_001E001D) = 0;

u8 D_L09_001E001E[] DATA_SECTION(D_L09_001E001E) = {
#include "data_inc/l09/D_L09_001E001E.inc"
};

u8 D_L09_001E0021[3] DATA_SECTION(D_L09_001E0021) = {0};

u8 D_L09_001E0024[] DATA_SECTION(D_L09_001E0024) = {
#include "data_inc/l09/D_L09_001E0024.inc"
};

u8 D_L09_001E0027[] DATA_SECTION(D_L09_001E0027) = {
#include "data_inc/l09/D_L09_001E0027.inc"
};

float D_L09_001E002C DATA_SECTION(D_L09_001E002C) =
#include "data_inc/l09/D_L09_001E002C.inc"
    ;

float D_L09_001E0030[] DATA_SECTION(D_L09_001E0030) = {
#include "data_inc/l09/D_L09_001E0030.inc"
};

float D_L09_001E0130[] DATA_SECTION(D_L09_001E0130) = {
#include "data_inc/l09/D_L09_001E0130.inc"
};

float D_L09_001E0550[] DATA_SECTION(D_L09_001E0550) = {
#include "data_inc/l09/D_L09_001E0550.inc"
};

float D_L09_001E0810[] DATA_SECTION(D_L09_001E0810) = {
#include "data_inc/l09/D_L09_001E0810.inc"
};

float D_L09_001E0C30[] DATA_SECTION(D_L09_001E0C30) = {
#include "data_inc/l09/D_L09_001E0C30.inc"
};

float D_L09_001E0EF0[] DATA_SECTION(D_L09_001E0EF0) = {
#include "data_inc/l09/D_L09_001E0EF0.inc"
};

float D_L09_001E1100[] DATA_SECTION(D_L09_001E1100) = {
#include "data_inc/l09/D_L09_001E1100.inc"
};

float D_L09_001E1260[] DATA_SECTION(D_L09_001E1260) = {
#include "data_inc/l09/D_L09_001E1260.inc"
};

float D_L09_001E1470[] DATA_SECTION(D_L09_001E1470) = {
#include "data_inc/l09/D_L09_001E1470.inc"
};

float D_L09_001E15D0[] DATA_SECTION(D_L09_001E15D0) = {
#include "data_inc/l09/D_L09_001E15D0.inc"
};

float D_L09_001E19F0[] DATA_SECTION(D_L09_001E19F0) = {
#include "data_inc/l09/D_L09_001E19F0.inc"
};

float D_L09_001E1CB0[] DATA_SECTION(D_L09_001E1CB0) = {
#include "data_inc/l09/D_L09_001E1CB0.inc"
};

float D_L09_001E20D0[] DATA_SECTION(D_L09_001E20D0) = {
#include "data_inc/l09/D_L09_001E20D0.inc"
};

float D_L09_001E2390[] DATA_SECTION(D_L09_001E2390) = {
#include "data_inc/l09/D_L09_001E2390.inc"
};

float D_L09_001E25A0[] DATA_SECTION(D_L09_001E25A0) = {
#include "data_inc/l09/D_L09_001E25A0.inc"
};

float D_L09_001E2700[] DATA_SECTION(D_L09_001E2700) = {
#include "data_inc/l09/D_L09_001E2700.inc"
};

float D_L09_001E2910[] DATA_SECTION(D_L09_001E2910) = {
#include "data_inc/l09/D_L09_001E2910.inc"
};

float D_L09_001E2A70[] DATA_SECTION(D_L09_001E2A70) = {
#include "data_inc/l09/D_L09_001E2A70.inc"
};

float D_L09_001E2E90[] DATA_SECTION(D_L09_001E2E90) = {
#include "data_inc/l09/D_L09_001E2E90.inc"
};

float D_L09_001E3150[] DATA_SECTION(D_L09_001E3150) = {
#include "data_inc/l09/D_L09_001E3150.inc"
};

float D_L09_001E3570[] DATA_SECTION(D_L09_001E3570) = {
#include "data_inc/l09/D_L09_001E3570.inc"
};

float D_L09_001E3830[] DATA_SECTION(D_L09_001E3830) = {
#include "data_inc/l09/D_L09_001E3830.inc"
};

float D_L09_001E3A40[] DATA_SECTION(D_L09_001E3A40) = {
#include "data_inc/l09/D_L09_001E3A40.inc"
};

float D_L09_001E3BA0[] DATA_SECTION(D_L09_001E3BA0) = {
#include "data_inc/l09/D_L09_001E3BA0.inc"
};

float D_L09_001E3DB0[] DATA_SECTION(D_L09_001E3DB0) = {
#include "data_inc/l09/D_L09_001E3DB0.inc"
};

float D_L09_001E3F10[] DATA_SECTION(D_L09_001E3F10) = {
#include "data_inc/l09/D_L09_001E3F10.inc"
};

float D_L09_001E4330[] DATA_SECTION(D_L09_001E4330) = {
#include "data_inc/l09/D_L09_001E4330.inc"
};

float D_L09_001E45F0[] DATA_SECTION(D_L09_001E45F0) = {
#include "data_inc/l09/D_L09_001E45F0.inc"
};

float D_L09_001E4A10[] DATA_SECTION(D_L09_001E4A10) = {
#include "data_inc/l09/D_L09_001E4A10.inc"
};

float D_L09_001E4CD0[] DATA_SECTION(D_L09_001E4CD0) = {
#include "data_inc/l09/D_L09_001E4CD0.inc"
};

float D_L09_001E4EE0[] DATA_SECTION(D_L09_001E4EE0) = {
#include "data_inc/l09/D_L09_001E4EE0.inc"
};

float D_L09_001E5040[] DATA_SECTION(D_L09_001E5040) = {
#include "data_inc/l09/D_L09_001E5040.inc"
};

float D_L09_001E5250[] DATA_SECTION(D_L09_001E5250) = {
#include "data_inc/l09/D_L09_001E5250.inc"
};

float D_L09_001E53B0[] DATA_SECTION(D_L09_001E53B0) = {
#include "data_inc/l09/D_L09_001E53B0.inc"
};

float D_L09_001E57D0[] DATA_SECTION(D_L09_001E57D0) = {
#include "data_inc/l09/D_L09_001E57D0.inc"
};

float D_L09_001E5A90[] DATA_SECTION(D_L09_001E5A90) = {
#include "data_inc/l09/D_L09_001E5A90.inc"
};

float D_L09_001E5EB0[] DATA_SECTION(D_L09_001E5EB0) = {
#include "data_inc/l09/D_L09_001E5EB0.inc"
};

float D_L09_001E6170[] DATA_SECTION(D_L09_001E6170) = {
#include "data_inc/l09/D_L09_001E6170.inc"
};

float D_L09_001E6380[] DATA_SECTION(D_L09_001E6380) = {
#include "data_inc/l09/D_L09_001E6380.inc"
};

float D_L09_001E64E0[] DATA_SECTION(D_L09_001E64E0) = {
#include "data_inc/l09/D_L09_001E64E0.inc"
};

float D_L09_001E66F0[] DATA_SECTION(D_L09_001E66F0) = {
#include "data_inc/l09/D_L09_001E66F0.inc"
};

float D_L09_001E6850[] DATA_SECTION(D_L09_001E6850) = {
#include "data_inc/l09/D_L09_001E6850.inc"
};

float D_L09_001E6C70[] DATA_SECTION(D_L09_001E6C70) = {
#include "data_inc/l09/D_L09_001E6C70.inc"
};

float D_L09_001E6F30[] DATA_SECTION(D_L09_001E6F30) = {
#include "data_inc/l09/D_L09_001E6F30.inc"
};

float D_L09_001E7350[] DATA_SECTION(D_L09_001E7350) = {
#include "data_inc/l09/D_L09_001E7350.inc"
};

float D_L09_001E7610[] DATA_SECTION(D_L09_001E7610) = {
#include "data_inc/l09/D_L09_001E7610.inc"
};

float D_L09_001E7820[] DATA_SECTION(D_L09_001E7820) = {
#include "data_inc/l09/D_L09_001E7820.inc"
};

float D_L09_001E7980[] DATA_SECTION(D_L09_001E7980) = {
#include "data_inc/l09/D_L09_001E7980.inc"
};

float D_L09_001E7CE0[] DATA_SECTION(D_L09_001E7CE0) = {
#include "data_inc/l09/D_L09_001E7CE0.inc"
};

float D_L09_001E7F20[] DATA_SECTION(D_L09_001E7F20) = {
#include "data_inc/l09/D_L09_001E7F20.inc"
};

float D_L09_001E8280[] DATA_SECTION(D_L09_001E8280) = {
#include "data_inc/l09/D_L09_001E8280.inc"
};

float D_L09_001E84C0[] DATA_SECTION(D_L09_001E84C0) = {
#include "data_inc/l09/D_L09_001E84C0.inc"
};

float D_L09_001E8670[] DATA_SECTION(D_L09_001E8670) = {
#include "data_inc/l09/D_L09_001E8670.inc"
};

float D_L09_001E8790[] DATA_SECTION(D_L09_001E8790) = {
#include "data_inc/l09/D_L09_001E8790.inc"
};

float D_L09_001E8940[] DATA_SECTION(D_L09_001E8940) = {
#include "data_inc/l09/D_L09_001E8940.inc"
};

float D_L09_001E8A60[] DATA_SECTION(D_L09_001E8A60) = {
#include "data_inc/l09/D_L09_001E8A60.inc"
};

float D_L09_001E8DC0[] DATA_SECTION(D_L09_001E8DC0) = {
#include "data_inc/l09/D_L09_001E8DC0.inc"
};

float D_L09_001E9000[] DATA_SECTION(D_L09_001E9000) = {
#include "data_inc/l09/D_L09_001E9000.inc"
};

float D_L09_001E9360[] DATA_SECTION(D_L09_001E9360) = {
#include "data_inc/l09/D_L09_001E9360.inc"
};

float D_L09_001E95A0[] DATA_SECTION(D_L09_001E95A0) = {
#include "data_inc/l09/D_L09_001E95A0.inc"
};

float D_L09_001E9750[] DATA_SECTION(D_L09_001E9750) = {
#include "data_inc/l09/D_L09_001E9750.inc"
};

float D_L09_001E9870[] DATA_SECTION(D_L09_001E9870) = {
#include "data_inc/l09/D_L09_001E9870.inc"
};

float D_L09_001E9A20[] DATA_SECTION(D_L09_001E9A20) = {
#include "data_inc/l09/D_L09_001E9A20.inc"
};

float D_L09_001E9B40[] DATA_SECTION(D_L09_001E9B40) = {
#include "data_inc/l09/D_L09_001E9B40.inc"
};

float D_L09_001E9EA0[] DATA_SECTION(D_L09_001E9EA0) = {
#include "data_inc/l09/D_L09_001E9EA0.inc"
};

float D_L09_001EA0E0[] DATA_SECTION(D_L09_001EA0E0) = {
#include "data_inc/l09/D_L09_001EA0E0.inc"
};

float D_L09_001EA440[] DATA_SECTION(D_L09_001EA440) = {
#include "data_inc/l09/D_L09_001EA440.inc"
};

float D_L09_001EA680[] DATA_SECTION(D_L09_001EA680) = {
#include "data_inc/l09/D_L09_001EA680.inc"
};

float D_L09_001EA830[] DATA_SECTION(D_L09_001EA830) = {
#include "data_inc/l09/D_L09_001EA830.inc"
};

float D_L09_001EA950[] DATA_SECTION(D_L09_001EA950) = {
#include "data_inc/l09/D_L09_001EA950.inc"
};

float D_L09_001EAB00[] DATA_SECTION(D_L09_001EAB00) = {
#include "data_inc/l09/D_L09_001EAB00.inc"
};

float D_L09_001EAC20[] DATA_SECTION(D_L09_001EAC20) = {
#include "data_inc/l09/D_L09_001EAC20.inc"
};

float D_L09_001EAF80[] DATA_SECTION(D_L09_001EAF80) = {
#include "data_inc/l09/D_L09_001EAF80.inc"
};

float D_L09_001EB1C0[] DATA_SECTION(D_L09_001EB1C0) = {
#include "data_inc/l09/D_L09_001EB1C0.inc"
};

float D_L09_001EB520[] DATA_SECTION(D_L09_001EB520) = {
#include "data_inc/l09/D_L09_001EB520.inc"
};

float D_L09_001EB760[] DATA_SECTION(D_L09_001EB760) = {
#include "data_inc/l09/D_L09_001EB760.inc"
};

float D_L09_001EB910[] DATA_SECTION(D_L09_001EB910) = {
#include "data_inc/l09/D_L09_001EB910.inc"
};

float D_L09_001EBA30[] DATA_SECTION(D_L09_001EBA30) = {
#include "data_inc/l09/D_L09_001EBA30.inc"
};

float D_L09_001EBBE0[] DATA_SECTION(D_L09_001EBBE0) = {
#include "data_inc/l09/D_L09_001EBBE0.inc"
};

float D_L09_001EBD00[] DATA_SECTION(D_L09_001EBD00) = {
#include "data_inc/l09/D_L09_001EBD00.inc"
};

float D_L09_001EC060[] DATA_SECTION(D_L09_001EC060) = {
#include "data_inc/l09/D_L09_001EC060.inc"
};

float D_L09_001EC2A0[] DATA_SECTION(D_L09_001EC2A0) = {
#include "data_inc/l09/D_L09_001EC2A0.inc"
};

float D_L09_001EC600[] DATA_SECTION(D_L09_001EC600) = {
#include "data_inc/l09/D_L09_001EC600.inc"
};

float D_L09_001EC840[] DATA_SECTION(D_L09_001EC840) = {
#include "data_inc/l09/D_L09_001EC840.inc"
};

float D_L09_001EC9F0[] DATA_SECTION(D_L09_001EC9F0) = {
#include "data_inc/l09/D_L09_001EC9F0.inc"
};

float D_L09_001ECB10[] DATA_SECTION(D_L09_001ECB10) = {
#include "data_inc/l09/D_L09_001ECB10.inc"
};

float D_L09_001ECCC0[] DATA_SECTION(D_L09_001ECCC0) = {
#include "data_inc/l09/D_L09_001ECCC0.inc"
};

float D_L09_001ECDE0[] DATA_SECTION(D_L09_001ECDE0) = {
#include "data_inc/l09/D_L09_001ECDE0.inc"
};

float D_L09_001ED140[] DATA_SECTION(D_L09_001ED140) = {
#include "data_inc/l09/D_L09_001ED140.inc"
};

float D_L09_001ED380[] DATA_SECTION(D_L09_001ED380) = {
#include "data_inc/l09/D_L09_001ED380.inc"
};

float D_L09_001ED6E0[] DATA_SECTION(D_L09_001ED6E0) = {
#include "data_inc/l09/D_L09_001ED6E0.inc"
};

float D_L09_001ED920[] DATA_SECTION(D_L09_001ED920) = {
#include "data_inc/l09/D_L09_001ED920.inc"
};

float D_L09_001EDAD0[] DATA_SECTION(D_L09_001EDAD0) = {
#include "data_inc/l09/D_L09_001EDAD0.inc"
};

float D_L09_001EDBF0[] DATA_SECTION(D_L09_001EDBF0) = {
#include "data_inc/l09/D_L09_001EDBF0.inc"
};

float D_L09_001EDDA0[] DATA_SECTION(D_L09_001EDDA0) = {
#include "data_inc/l09/D_L09_001EDDA0.inc"
};

float D_L09_001EDEC0[] DATA_SECTION(D_L09_001EDEC0) = {
#include "data_inc/l09/D_L09_001EDEC0.inc"
};

float D_L09_001EE220[] DATA_SECTION(D_L09_001EE220) = {
#include "data_inc/l09/D_L09_001EE220.inc"
};

float D_L09_001EE460[] DATA_SECTION(D_L09_001EE460) = {
#include "data_inc/l09/D_L09_001EE460.inc"
};

float D_L09_001EE7C0[] DATA_SECTION(D_L09_001EE7C0) = {
#include "data_inc/l09/D_L09_001EE7C0.inc"
};

float D_L09_001EEA00[] DATA_SECTION(D_L09_001EEA00) = {
#include "data_inc/l09/D_L09_001EEA00.inc"
};

float D_L09_001EEBB0[] DATA_SECTION(D_L09_001EEBB0) = {
#include "data_inc/l09/D_L09_001EEBB0.inc"
};

float D_L09_001EECD0[] DATA_SECTION(D_L09_001EECD0) = {
#include "data_inc/l09/D_L09_001EECD0.inc"
};

float D_L09_001EEE80[] DATA_SECTION(D_L09_001EEE80) = {
#include "data_inc/l09/D_L09_001EEE80.inc"
};

float D_L09_001EEFA0[] DATA_SECTION(D_L09_001EEFA0) = {
#include "data_inc/l09/D_L09_001EEFA0.inc"
};

float D_L09_001EF300[] DATA_SECTION(D_L09_001EF300) = {
#include "data_inc/l09/D_L09_001EF300.inc"
};

float D_L09_001EF540[] DATA_SECTION(D_L09_001EF540) = {
#include "data_inc/l09/D_L09_001EF540.inc"
};

float D_L09_001EF8A0[] DATA_SECTION(D_L09_001EF8A0) = {
#include "data_inc/l09/D_L09_001EF8A0.inc"
};

float D_L09_001EFAE0[] DATA_SECTION(D_L09_001EFAE0) = {
#include "data_inc/l09/D_L09_001EFAE0.inc"
};

float D_L09_001EFC90[] DATA_SECTION(D_L09_001EFC90) = {
#include "data_inc/l09/D_L09_001EFC90.inc"
};

float D_L09_001EFDB0[] DATA_SECTION(D_L09_001EFDB0) = {
#include "data_inc/l09/D_L09_001EFDB0.inc"
};

float D_L09_001EFF60[] DATA_SECTION(D_L09_001EFF60) = {
#include "data_inc/l09/D_L09_001EFF60.inc"
};

float D_L09_001F0000[] DATA_SECTION(D_L09_001F0000) = {
#include "data_inc/l09/D_L09_001F0000.inc"
};

u8 D_L09_001F0018[] DATA_SECTION(D_L09_001F0018) = {
#include "data_inc/l09/D_L09_001F0018.inc"
};

u8 D_L09_001F001D[2] DATA_SECTION(D_L09_001F001D) = {0};

char D_L09_001F001F[3] DATA_SECTION(D_L09_001F001F) =
#include "data_inc/l09/D_L09_001F001F.inc"
    ;

u16 D_L09_001F0022[] DATA_SECTION(D_L09_001F0022) = {
#include "data_inc/l09/D_L09_001F0022.inc"
};

u8 D_L09_001F0028[] DATA_SECTION(D_L09_001F0028) = {
#include "data_inc/l09/D_L09_001F0028.inc"
};

u8 D_L09_001F002D[] DATA_SECTION(D_L09_001F002D) = {
#include "data_inc/l09/D_L09_001F002D.inc"
};

u8 D_L09_001F0031[] DATA_SECTION(D_L09_001F0031) = {
#include "data_inc/l09/D_L09_001F0031.inc"
};

float D_L09_001F0080[] DATA_SECTION(D_L09_001F0080) = {
#include "data_inc/l09/D_L09_001F0080.inc"
};

float D_L09_001F03E0[] DATA_SECTION(D_L09_001F03E0) = {
#include "data_inc/l09/D_L09_001F03E0.inc"
};

float D_L09_001F0620[] DATA_SECTION(D_L09_001F0620) = {
#include "data_inc/l09/D_L09_001F0620.inc"
};

float D_L09_001F0980[] DATA_SECTION(D_L09_001F0980) = {
#include "data_inc/l09/D_L09_001F0980.inc"
};

float D_L09_001F0BC0[] DATA_SECTION(D_L09_001F0BC0) = {
#include "data_inc/l09/D_L09_001F0BC0.inc"
};

float D_L09_001F0D70[] DATA_SECTION(D_L09_001F0D70) = {
#include "data_inc/l09/D_L09_001F0D70.inc"
};

float D_L09_001F0E90[] DATA_SECTION(D_L09_001F0E90) = {
#include "data_inc/l09/D_L09_001F0E90.inc"
};

float D_L09_001F1040[] DATA_SECTION(D_L09_001F1040) = {
#include "data_inc/l09/D_L09_001F1040.inc"
};

float D_L09_001F1160[] DATA_SECTION(D_L09_001F1160) = {
#include "data_inc/l09/D_L09_001F1160.inc"
};

float D_L09_001F14C0[] DATA_SECTION(D_L09_001F14C0) = {
#include "data_inc/l09/D_L09_001F14C0.inc"
};

float D_L09_001F1700[] DATA_SECTION(D_L09_001F1700) = {
#include "data_inc/l09/D_L09_001F1700.inc"
};

float D_L09_001F1A60[] DATA_SECTION(D_L09_001F1A60) = {
#include "data_inc/l09/D_L09_001F1A60.inc"
};

float D_L09_001F1CA0[] DATA_SECTION(D_L09_001F1CA0) = {
#include "data_inc/l09/D_L09_001F1CA0.inc"
};

float D_L09_001F1E50[] DATA_SECTION(D_L09_001F1E50) = {
#include "data_inc/l09/D_L09_001F1E50.inc"
};

float D_L09_001F1F70[] DATA_SECTION(D_L09_001F1F70) = {
#include "data_inc/l09/D_L09_001F1F70.inc"
};

float D_L09_001F2120[] DATA_SECTION(D_L09_001F2120) = {
#include "data_inc/l09/D_L09_001F2120.inc"
};

float D_L09_001F2240[] DATA_SECTION(D_L09_001F2240) = {
#include "data_inc/l09/D_L09_001F2240.inc"
};

float D_L09_001F25A0[] DATA_SECTION(D_L09_001F25A0) = {
#include "data_inc/l09/D_L09_001F25A0.inc"
};

float D_L09_001F27E0[] DATA_SECTION(D_L09_001F27E0) = {
#include "data_inc/l09/D_L09_001F27E0.inc"
};

float D_L09_001F2B40[] DATA_SECTION(D_L09_001F2B40) = {
#include "data_inc/l09/D_L09_001F2B40.inc"
};

float D_L09_001F2D80[] DATA_SECTION(D_L09_001F2D80) = {
#include "data_inc/l09/D_L09_001F2D80.inc"
};

float D_L09_001F2F30[] DATA_SECTION(D_L09_001F2F30) = {
#include "data_inc/l09/D_L09_001F2F30.inc"
};

float D_L09_001F3050[] DATA_SECTION(D_L09_001F3050) = {
#include "data_inc/l09/D_L09_001F3050.inc"
};

float D_L09_001F3200[] DATA_SECTION(D_L09_001F3200) = {
#include "data_inc/l09/D_L09_001F3200.inc"
};

u32 level09_scrolling_strip_entries[] DATA_SECTION(D_L09_001F3340) = {
#include "data_inc/l09/D_L09_001F3340.inc"
};

float D_L09_001F4E40[] DATA_SECTION(D_L09_001F4E40) = {
#include "data_inc/l09/D_L09_001F4E40.inc"
};

float D_L09_001F50C0[] DATA_SECTION(D_L09_001F50C0) = {
#include "data_inc/l09/D_L09_001F50C0.inc"
};

float D_L09_001F5270[] DATA_SECTION(D_L09_001F5270) = {
#include "data_inc/l09/D_L09_001F5270.inc"
};

float D_L09_001F5310[] DATA_SECTION(D_L09_001F5310) = {
#include "data_inc/l09/D_L09_001F5310.inc"
};

float D_L09_001F5380[] DATA_SECTION(D_L09_001F5380) = {
#include "data_inc/l09/D_L09_001F5380.inc"
};

float D_L09_001F5450[] DATA_SECTION(D_L09_001F5450) = {
#include "data_inc/l09/D_L09_001F5450.inc"
};

float D_L09_001F54E0[] DATA_SECTION(D_L09_001F54E0) = {
#include "data_inc/l09/D_L09_001F54E0.inc"
};

float D_L09_001F55C0[] DATA_SECTION(D_L09_001F55C0) = {
#include "data_inc/l09/D_L09_001F55C0.inc"
};

float D_L09_001F5650[] DATA_SECTION(D_L09_001F5650) = {
#include "data_inc/l09/D_L09_001F5650.inc"
};

float D_L09_001F5710[] DATA_SECTION(D_L09_001F5710) = {
#include "data_inc/l09/D_L09_001F5710.inc"
};

float D_L09_001F5790[] DATA_SECTION(D_L09_001F5790) = {
#include "data_inc/l09/D_L09_001F5790.inc"
};

float D_L09_001F5820[] DATA_SECTION(D_L09_001F5820) = {
#include "data_inc/l09/D_L09_001F5820.inc"
};

float D_L09_001F5880[] DATA_SECTION(D_L09_001F5880) = {
#include "data_inc/l09/D_L09_001F5880.inc"
};

float D_L09_001F58D0[] DATA_SECTION(D_L09_001F58D0) = {
#include "data_inc/l09/D_L09_001F58D0.inc"
};

float D_L09_001F5900[] DATA_SECTION(D_L09_001F5900) = {
#include "data_inc/l09/D_L09_001F5900.inc"
};

float D_L09_001F5C30[] DATA_SECTION(D_L09_001F5C30) = {
#include "data_inc/l09/D_L09_001F5C30.inc"
};

float D_L09_001F5E50[] DATA_SECTION(D_L09_001F5E50) = {
#include "data_inc/l09/D_L09_001F5E50.inc"
};

float D_L09_001F5FE0[] DATA_SECTION(D_L09_001F5FE0) = {
#include "data_inc/l09/D_L09_001F5FE0.inc"
};

float D_L09_001F60F0[] DATA_SECTION(D_L09_001F60F0) = {
#include "data_inc/l09/D_L09_001F60F0.inc"
};

float D_L09_001F6430[] DATA_SECTION(D_L09_001F6430) = {
#include "data_inc/l09/D_L09_001F6430.inc"
};

u32 level09_scaled_surface_entries[] DATA_SECTION(D_L09_001F6680) = {
#include "data_inc/l09/D_L09_001F6680.inc"
};

u32 D_L09_001F67C0[] DATA_SECTION(D_L09_001F67C0) = {
#include "data_inc/l09/D_L09_001F67C0.inc"
};

u32 D_L09_001FC9C0[] DATA_SECTION(D_L09_001FC9C0) = {
#include "data_inc/l09/D_L09_001FC9C0.inc"
};

u32 level09_textured_surface_draw_settings[] DATA_SECTION(D_L09_001FCA00) = {
#include "data_inc/l09/D_L09_001FCA00.inc"
};

u32 D_L09_001FCA40[3440] DATA_SECTION(D_L09_001FCA40) = {0};

u8 D_L09_00200000 DATA_SECTION(D_L09_00200000) = 0;

u8 D_L09_00200001[2] DATA_SECTION(D_L09_00200001) = {0};

u8 D_L09_00200003[13] DATA_SECTION(D_L09_00200003) = {0};

u8 D_L09_00200010[3] DATA_SECTION(D_L09_00200010) = {0};

u8 D_L09_00200013[3] DATA_SECTION(D_L09_00200013) = {0};

u8 D_L09_00200016[5] DATA_SECTION(D_L09_00200016) = {0};

u8 D_L09_0020001B[2] DATA_SECTION(D_L09_0020001B) = {0};

u8 D_L09_0020001D DATA_SECTION(D_L09_0020001D) = 0;

u16 D_L09_0020001E DATA_SECTION(D_L09_0020001E) = 0;

u8 D_L09_00200020 DATA_SECTION(D_L09_00200020) = 0;

u8 D_L09_00200021[8] DATA_SECTION(D_L09_00200021) = {0};

u8 D_L09_00200029[215] DATA_SECTION(D_L09_00200029) = {0};

u8 D_L09_00200100[] DATA_SECTION(D_L09_00200100) = {
#include "data_inc/l09/D_L09_00200100.inc"
};

u8 D_L09_0020207F DATA_SECTION(D_L09_0020207F) =
#include "data_inc/l09/D_L09_0020207F.inc"
    ;

u32 D_L09_00202080[] DATA_SECTION(D_L09_00202080) = {
#include "data_inc/l09/D_L09_00202080.inc"
};

u32 D_L09_002058B0[] DATA_SECTION(D_L09_002058B0) = {
#include "data_inc/l09/D_L09_002058B0.inc"
};

char D_L09_00207970[24] DATA_SECTION(D_L09_00207970) =
#include "data_inc/l09/D_L09_00207970.inc"
    ;

char D_L09_00207988[24] DATA_SECTION(D_L09_00207988) =
#include "data_inc/l09/D_L09_00207988.inc"
    ;

char D_L09_002079A0[24] DATA_SECTION(D_L09_002079A0) =
#include "data_inc/l09/D_L09_002079A0.inc"
    ;

char D_L09_002079B8[24] DATA_SECTION(D_L09_002079B8) =
#include "data_inc/l09/D_L09_002079B8.inc"
    ;

char D_L09_002079D0[24] DATA_SECTION(D_L09_002079D0) =
#include "data_inc/l09/D_L09_002079D0.inc"
    ;

char D_L09_002079E8[24] DATA_SECTION(D_L09_002079E8) =
#include "data_inc/l09/D_L09_002079E8.inc"
    ;

char D_L09_00207A00[24] DATA_SECTION(D_L09_00207A00) =
#include "data_inc/l09/D_L09_00207A00.inc"
    ;

char D_L09_00207A18[24] DATA_SECTION(D_L09_00207A18) =
#include "data_inc/l09/D_L09_00207A18.inc"
    ;

char D_L09_00207A30[24] DATA_SECTION(D_L09_00207A30) =
#include "data_inc/l09/D_L09_00207A30.inc"
    ;

char D_L09_00207A48[32] DATA_SECTION(D_L09_00207A48) =
#include "data_inc/l09/D_L09_00207A48.inc"
    ;

u32 D_L09_00207A68[] DATA_SECTION(D_L09_00207A68) = {
#include "data_inc/l09/D_L09_00207A68.inc"
};

u32 D_L09_00208080[] DATA_SECTION(D_L09_00208080) = {
#include "data_inc/l09/D_L09_00208080.inc"
};

char airship_part_missing_parent_format[64] DATA_SECTION(D_L09_00208590) =
#include "data_inc/l09/D_L09_00208590.inc"
    ;

u32 D_L09_002085E8[] DATA_SECTION(D_L09_002085E8) = {
#include "data_inc/l09/D_L09_002085E8.inc"
};

char seeker_invalid_bound_path_format[48] DATA_SECTION(D_L09_00208610) =
#include "data_inc/l09/D_L09_00208610.inc"
    ;

u32 D_L09_00208690[] DATA_SECTION(D_L09_00208690) = {
#include "data_inc/l09/D_L09_00208690.inc"
};

u32 D_L09_00208CC8[] DATA_SECTION(D_L09_00208CC8) = {
#include "data_inc/l09/D_L09_00208CC8.inc"
};

u32 asteroid_impact_start_colors[] DATA_SECTION(D_L09_00208DF0) = {
#include "data_inc/l09/D_L09_00208DF0.inc"
};

u32 asteroid_impact_end_colors[] DATA_SECTION(D_L09_00208E08) = {
#include "data_inc/l09/D_L09_00208E08.inc"
};

char refueling_station_hit_fmt[48] DATA_SECTION(D_L09_00209280) =
#include "data_inc/l09/D_L09_00209280.inc"
    ;

char chain_link_hit_fmt[48] DATA_SECTION(D_L09_002092E0) =
#include "data_inc/l09/D_L09_002092E0.inc"
    ;

char chain_link_no_hull_msg[48] DATA_SECTION(D_L09_00209340) =
#include "data_inc/l09/D_L09_00209340.inc"
    ;

char chain_link_no_next_msg[48] DATA_SECTION(D_L09_00209370) =
#include "data_inc/l09/D_L09_00209370.inc"
    ;

u32 damage_causer_contact_log_format[] DATA_SECTION(D_L09_002093A0) = {
#include "data_inc/l09/D_L09_002093A0.inc"
};

char floating_ship_piece_no_link_fmt[88] DATA_SECTION(D_L09_00209518) =
#include "data_inc/l09/D_L09_00209518.inc"
    ;

u32 gaspar_spawner_no_respawn_moby_fmt[] DATA_SECTION(D_L09_00209570) = {
#include "data_inc/l09/D_L09_00209570.inc"
};
