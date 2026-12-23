/* Level 04 (Eudora), its data records
   data: 0x00166200 to 0x001DCBF0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L04_00166200[] DATA_SECTION(D_L04_00166200) = {
#include "data_inc/l04/D_L04_00166200.inc"
};

u32 eudora_camera[80] DATA_SECTION(D_L04_00166E80) = {0};

u32 eudora_camera_pos[] DATA_SECTION(D_L04_00166FC0) = {
#include "data_inc/l04/D_L04_00166FC0.inc"
};

u32 D_L04_0016A240[] DATA_SECTION(D_L04_0016A240) = {
#include "data_inc/l04/D_L04_0016A240.inc"
};

u32 D_L04_0016C980[] DATA_SECTION(D_L04_0016C980) = {
#include "data_inc/l04/D_L04_0016C980.inc"
};

u32 eudora_cutscene_state[4] DATA_SECTION(D_L04_0016CA60) = {0};

u32 eudora_cutscene_hero_pos[] DATA_SECTION(D_L04_0016CA70) = {
#include "data_inc/l04/D_L04_0016CA70.inc"
};

u8 D_L04_00170000 DATA_SECTION(D_L04_00170000) = 0;

u8 D_L04_00170001[2] DATA_SECTION(D_L04_00170001) = {0};

u8 D_L04_00170003[4] DATA_SECTION(D_L04_00170003) = {0};

u8 D_L04_00170007[8] DATA_SECTION(D_L04_00170007) = {0};

u8 D_L04_0017000F[3] DATA_SECTION(D_L04_0017000F) = {0};

u8 D_L04_00170012[3] DATA_SECTION(D_L04_00170012) = {0};

u8 D_L04_00170015[2] DATA_SECTION(D_L04_00170015) = {0};

u8 D_L04_00170017[2] DATA_SECTION(D_L04_00170017) = {0};

u8 D_L04_00170019[9] DATA_SECTION(D_L04_00170019) = {0};

u8 D_L04_00170022[31] DATA_SECTION(D_L04_00170022) = {0};

u8 D_L04_00170041[] DATA_SECTION(D_L04_00170041) = {
#include "data_inc/l04/D_L04_00170041.inc"
};

u32 eudora_coll_hit[6] DATA_SECTION(D_L04_00174040) = {0};

u32 eudora_coll_hit_moby[2] DATA_SECTION(D_L04_00174058) = {0};

u32 eudora_coll_hit_point[2] DATA_SECTION(D_L04_00174060) = {0};

float eudora_coll_hit_point_z[2] DATA_SECTION(D_L04_00174068) = {0};

u32 eudora_coll_resolved_pos[4] DATA_SECTION(D_L04_00174070) = {0};

u32 eudora_coll_hit_normal[] DATA_SECTION(D_L04_00174080) = {
#include "data_inc/l04/D_L04_00174080.inc"
};

u32 eudora_help_popup_state[] DATA_SECTION(D_L04_00179610) = {
#include "data_inc/l04/D_L04_00179610.inc"
};

u32 D_L04_00179CC0[] DATA_SECTION(D_L04_00179CC0) = {
#include "data_inc/l04/D_L04_00179CC0.inc"
};

HudRingSlot D_L04_0017DCC0[] DATA_SECTION(D_L04_0017DCC0) = {
#include "data_inc/l04/D_L04_0017DCC0.inc"
};

u32 D_L04_0017DDA0[] DATA_SECTION(D_L04_0017DDA0) = {
#include "data_inc/l04/D_L04_0017DDA0.inc"
};

u8 D_L04_00180000[5] DATA_SECTION(D_L04_00180000) = {0};

u8 D_L04_00180005[3] DATA_SECTION(D_L04_00180005) = {0};

u16 D_L04_00180008[3] DATA_SECTION(D_L04_00180008) = {0};

u8 D_L04_0018000E[5] DATA_SECTION(D_L04_0018000E) = {0};

u8 D_L04_00180013[5] DATA_SECTION(D_L04_00180013) = {0};

u16 D_L04_00180018 DATA_SECTION(D_L04_00180018) = 0;

u16 D_L04_0018001A[4] DATA_SECTION(D_L04_0018001A) = {0};

u16 D_L04_00180022[11] DATA_SECTION(D_L04_00180022) = {0};

u32 D_L04_00180038[] DATA_SECTION(D_L04_00180038) = {
#include "data_inc/l04/D_L04_00180038.inc"
};

Mission D_L04_00184E40[] DATA_SECTION(D_L04_00184E40) = {
#include "data_inc/l04/D_L04_00184E40.inc"
};

MapIcon D_L04_00184E90[] DATA_SECTION(D_L04_00184E90) = {
#include "data_inc/l04/D_L04_00184E90.inc"
};

Mission D_L04_00184EE0[] DATA_SECTION(D_L04_00184EE0) = {
#include "data_inc/l04/D_L04_00184EE0.inc"
};

MapIcon D_L04_00184FA8[] DATA_SECTION(D_L04_00184FA8) = {
#include "data_inc/l04/D_L04_00184FA8.inc"
};

Mission D_L04_00185070[] DATA_SECTION(D_L04_00185070) = {
#include "data_inc/l04/D_L04_00185070.inc"
};

MapIcon D_L04_00185160[] DATA_SECTION(D_L04_00185160) = {
#include "data_inc/l04/D_L04_00185160.inc"
};

Mission D_L04_00185278[] DATA_SECTION(D_L04_00185278) = {
#include "data_inc/l04/D_L04_00185278.inc"
};

MapIcon D_L04_001853E0[] DATA_SECTION(D_L04_001853E0) = {
#include "data_inc/l04/D_L04_001853E0.inc"
};

Mission D_L04_001855E8[] DATA_SECTION(D_L04_001855E8) = {
#include "data_inc/l04/D_L04_001855E8.inc"
};

MapIcon D_L04_00185660[] DATA_SECTION(D_L04_00185660) = {
#include "data_inc/l04/D_L04_00185660.inc"
};

Mission D_L04_00185700[] DATA_SECTION(D_L04_00185700) = {
#include "data_inc/l04/D_L04_00185700.inc"
};

MapIcon D_L04_001857F0[] DATA_SECTION(D_L04_001857F0) = {
#include "data_inc/l04/D_L04_001857F0.inc"
};

Mission D_L04_00185908[] DATA_SECTION(D_L04_00185908) = {
#include "data_inc/l04/D_L04_00185908.inc"
};

MapIcon D_L04_00185A48[] DATA_SECTION(D_L04_00185A48) = {
#include "data_inc/l04/D_L04_00185A48.inc"
};

Mission D_L04_00185B60[] DATA_SECTION(D_L04_00185B60) = {
#include "data_inc/l04/D_L04_00185B60.inc"
};

MapIcon D_L04_00185C00[] DATA_SECTION(D_L04_00185C00) = {
#include "data_inc/l04/D_L04_00185C00.inc"
};

Mission D_L04_00185CA0[] DATA_SECTION(D_L04_00185CA0) = {
#include "data_inc/l04/D_L04_00185CA0.inc"
};

MapIcon D_L04_00185DE0[] DATA_SECTION(D_L04_00185DE0) = {
#include "data_inc/l04/D_L04_00185DE0.inc"
};

Mission D_L04_00185F48[] DATA_SECTION(D_L04_00185F48) = {
#include "data_inc/l04/D_L04_00185F48.inc"
};

MapIcon D_L04_00185F98[] DATA_SECTION(D_L04_00185F98) = {
#include "data_inc/l04/D_L04_00185F98.inc"
};

Mission D_L04_00186010[] DATA_SECTION(D_L04_00186010) = {
#include "data_inc/l04/D_L04_00186010.inc"
};

MapIcon D_L04_001861A0[] DATA_SECTION(D_L04_001861A0) = {
#include "data_inc/l04/D_L04_001861A0.inc"
};

Mission D_L04_001862E0[] DATA_SECTION(D_L04_001862E0) = {
#include "data_inc/l04/D_L04_001862E0.inc"
};

MapIcon D_L04_00186448[] DATA_SECTION(D_L04_00186448) = {
#include "data_inc/l04/D_L04_00186448.inc"
};

Mission D_L04_001865D8[] DATA_SECTION(D_L04_001865D8) = {
#include "data_inc/l04/D_L04_001865D8.inc"
};

MapIcon D_L04_001866C8[] DATA_SECTION(D_L04_001866C8) = {
#include "data_inc/l04/D_L04_001866C8.inc"
};

Mission D_L04_001867B8[] DATA_SECTION(D_L04_001867B8) = {
#include "data_inc/l04/D_L04_001867B8.inc"
};

MapIcon D_L04_00186830[] DATA_SECTION(D_L04_00186830) = {
#include "data_inc/l04/D_L04_00186830.inc"
};

Mission D_L04_001868D0[] DATA_SECTION(D_L04_001868D0) = {
#include "data_inc/l04/D_L04_001868D0.inc"
};

MapIcon D_L04_00186A10[] DATA_SECTION(D_L04_00186A10) = {
#include "data_inc/l04/D_L04_00186A10.inc"
};

Mission D_L04_00186B28[] DATA_SECTION(D_L04_00186B28) = {
#include "data_inc/l04/D_L04_00186B28.inc"
};

MapIcon D_L04_00186C40[] DATA_SECTION(D_L04_00186C40) = {
#include "data_inc/l04/D_L04_00186C40.inc"
};

Mission D_L04_00186D30[] DATA_SECTION(D_L04_00186D30) = {
#include "data_inc/l04/D_L04_00186D30.inc"
};

MapIcon D_L04_00186E48[] DATA_SECTION(D_L04_00186E48) = {
#include "data_inc/l04/D_L04_00186E48.inc"
};

Mission D_L04_00186F10[] DATA_SECTION(D_L04_00186F10) = {
#include "data_inc/l04/D_L04_00186F10.inc"
};

MapIcon D_L04_00186F88[] DATA_SECTION(D_L04_00186F88) = {
#include "data_inc/l04/D_L04_00186F88.inc"
};

Mission D_L04_00187028[] DATA_SECTION(D_L04_00187028) = {
#include "data_inc/l04/D_L04_00187028.inc"
};

u32 D_L04_00187078[] DATA_SECTION(D_L04_00187078) = {
#include "data_inc/l04/D_L04_00187078.inc"
};

u16 D_L04_00190000 DATA_SECTION(D_L04_00190000) = 0;

u8 D_L04_00190002[3] DATA_SECTION(D_L04_00190002) = {0};

u8 D_L04_00190005 DATA_SECTION(D_L04_00190005) = 0;

u8 D_L04_00190006[7] DATA_SECTION(D_L04_00190006) = {0};

u8 D_L04_0019000D[7] DATA_SECTION(D_L04_0019000D) = {0};

u8 D_L04_00190014[3] DATA_SECTION(D_L04_00190014) = {0};

u8 D_L04_00190017[2] DATA_SECTION(D_L04_00190017) = {0};

u8 D_L04_00190019[8] DATA_SECTION(D_L04_00190019) = {0};

u8 D_L04_00190021[15] DATA_SECTION(D_L04_00190021) = {0};

u8 D_L04_00190030[9] DATA_SECTION(D_L04_00190030) = {0};

u8 D_L04_00190039[30535] DATA_SECTION(D_L04_00190039) = {0};

u32 eudora_moby_class_headers[560] DATA_SECTION(D_L04_00197780) = {0};

u32 eudora_class_slot[8176] DATA_SECTION(D_L04_00198040) = {0};

u16 D_L04_001A0000[3] DATA_SECTION(D_L04_001A0000) = {0};

u8 D_L04_001A0006[3] DATA_SECTION(D_L04_001A0006) = {0};

u8 D_L04_001A0009[8] DATA_SECTION(D_L04_001A0009) = {0};

u8 D_L04_001A0011[9] DATA_SECTION(D_L04_001A0011) = {0};

u16 D_L04_001A001A DATA_SECTION(D_L04_001A001A) = 0;

u32 D_L04_001A001C[2] DATA_SECTION(D_L04_001A001C) = {0};

u8 D_L04_001A0024 DATA_SECTION(D_L04_001A0024) = 0;

u8 D_L04_001A0025[10] DATA_SECTION(D_L04_001A0025) = {0};

u8 D_L04_001A002F[65489] DATA_SECTION(D_L04_001A002F) = {0};

u16 D_L04_001B0000 DATA_SECTION(D_L04_001B0000) = 0;

u8 D_L04_001B0002[5] DATA_SECTION(D_L04_001B0002) = {0};

u8 D_L04_001B0007[4] DATA_SECTION(D_L04_001B0007) = {0};

u8 D_L04_001B000B[14] DATA_SECTION(D_L04_001B000B) = {0};

u8 D_L04_001B0019[2] DATA_SECTION(D_L04_001B0019) = {0};

u8 D_L04_001B001B[5] DATA_SECTION(D_L04_001B001B) = {0};

u16 D_L04_001B0020[3] DATA_SECTION(D_L04_001B0020) = {0};

u16 D_L04_001B0026[] DATA_SECTION(D_L04_001B0026) = {
#include "data_inc/l04/D_L04_001B0026.inc"
};

u32 eudora_paths[240] DATA_SECTION(D_L04_001B0930) = {0};

DialogStep D_L04_001B0CF0[] DATA_SECTION(D_L04_001B0CF0) = {
#include "data_inc/l04/D_L04_001B0CF0.inc"
};
DATA_ALIGNMENT(D_L04_001B0CF0, u32);

DialogStep D_L04_001B0D80[] DATA_SECTION(D_L04_001B0D80) = {
#include "data_inc/l04/D_L04_001B0D80.inc"
};
DATA_ALIGNMENT(D_L04_001B0D80, u32);

DialogStep D_L04_001B0E10[] DATA_SECTION(D_L04_001B0E10) = {
#include "data_inc/l04/D_L04_001B0E10.inc"
};
DATA_ALIGNMENT(D_L04_001B0E10, u32);

DialogStep D_L04_001B0E68[] DATA_SECTION(D_L04_001B0E68) = {
#include "data_inc/l04/D_L04_001B0E68.inc"
};
DATA_ALIGNMENT(D_L04_001B0E68, u32);

DialogStep D_L04_001B0EC0[] DATA_SECTION(D_L04_001B0EC0) = {
#include "data_inc/l04/D_L04_001B0EC0.inc"
};
DATA_ALIGNMENT(D_L04_001B0EC0, u32);

DialogStep D_L04_001B0F18[] DATA_SECTION(D_L04_001B0F18) = {
#include "data_inc/l04/D_L04_001B0F18.inc"
};
DATA_ALIGNMENT(D_L04_001B0F18, u32);

DialogStep D_L04_001B0F70[] DATA_SECTION(D_L04_001B0F70) = {
#include "data_inc/l04/D_L04_001B0F70.inc"
};

DialogStep D_L04_001B0FE0[] DATA_SECTION(D_L04_001B0FE0) = {
#include "data_inc/l04/D_L04_001B0FE0.inc"
};

DialogStep D_L04_001B1050[] DATA_SECTION(D_L04_001B1050) = {
#include "data_inc/l04/D_L04_001B1050.inc"
};
DATA_ALIGNMENT(D_L04_001B1050, u32);

DialogStep D_L04_001B10E0[] DATA_SECTION(D_L04_001B10E0) = {
#include "data_inc/l04/D_L04_001B10E0.inc"
};

DialogStep D_L04_001B1188[] DATA_SECTION(D_L04_001B1188) = {
#include "data_inc/l04/D_L04_001B1188.inc"
};
DATA_ALIGNMENT(D_L04_001B1188, u32);

DialogStep D_L04_001B1218[] DATA_SECTION(D_L04_001B1218) = {
#include "data_inc/l04/D_L04_001B1218.inc"
};
DATA_ALIGNMENT(D_L04_001B1218, u32);

DialogStep D_L04_001B1270[] DATA_SECTION(D_L04_001B1270) = {
#include "data_inc/l04/D_L04_001B1270.inc"
};

DialogStep D_L04_001B12E0[] DATA_SECTION(D_L04_001B12E0) = {
#include "data_inc/l04/D_L04_001B12E0.inc"
};
DATA_ALIGNMENT(D_L04_001B12E0, u32);

DialogStep D_L04_001B1370[] DATA_SECTION(D_L04_001B1370) = {
#include "data_inc/l04/D_L04_001B1370.inc"
};
DATA_ALIGNMENT(D_L04_001B1370, u32);

DialogStep D_L04_001B1400[] DATA_SECTION(D_L04_001B1400) = {
#include "data_inc/l04/D_L04_001B1400.inc"
};
DATA_ALIGNMENT(D_L04_001B1400, u32);

DialogStep D_L04_001B1458[] DATA_SECTION(D_L04_001B1458) = {
#include "data_inc/l04/D_L04_001B1458.inc"
};
DATA_ALIGNMENT(D_L04_001B1458, u32);

DialogStep D_L04_001B14B0[] DATA_SECTION(D_L04_001B14B0) = {
#include "data_inc/l04/D_L04_001B14B0.inc"
};
DATA_ALIGNMENT(D_L04_001B14B0, u32);

DialogStep D_L04_001B1508[] DATA_SECTION(D_L04_001B1508) = {
#include "data_inc/l04/D_L04_001B1508.inc"
};
DATA_ALIGNMENT(D_L04_001B1508, u32);

DialogStep D_L04_001B1560 DATA_SECTION(D_L04_001B1560) = {
#include "data_inc/l04/D_L04_001B1560.inc"
};
DATA_ALIGNMENT(D_L04_001B1560, u32);

DialogStep D_L04_001B1580[] DATA_SECTION(D_L04_001B1580) = {
#include "data_inc/l04/D_L04_001B1580.inc"
};
DATA_ALIGNMENT(D_L04_001B1580, u32);

DialogStep D_L04_001B1610[] DATA_SECTION(D_L04_001B1610) = {
#include "data_inc/l04/D_L04_001B1610.inc"
};
DATA_ALIGNMENT(D_L04_001B1610, u32);

DialogStep D_L04_001B16A0[] DATA_SECTION(D_L04_001B16A0) = {
#include "data_inc/l04/D_L04_001B16A0.inc"
};

DialogStep D_L04_001B16D8 DATA_SECTION(D_L04_001B16D8) = {
#include "data_inc/l04/D_L04_001B16D8.inc"
};
DATA_ALIGNMENT(D_L04_001B16D8, u32);

DialogStep D_L04_001B16F8[] DATA_SECTION(D_L04_001B16F8) = {
#include "data_inc/l04/D_L04_001B16F8.inc"
};
DATA_ALIGNMENT(D_L04_001B16F8, u32);

DialogStep D_L04_001B1788[] DATA_SECTION(D_L04_001B1788) = {
#include "data_inc/l04/D_L04_001B1788.inc"
};
DATA_ALIGNMENT(D_L04_001B1788, u32);

DialogStep D_L04_001B17E0[] DATA_SECTION(D_L04_001B17E0) = {
#include "data_inc/l04/D_L04_001B17E0.inc"
};
DATA_ALIGNMENT(D_L04_001B17E0, u32);

DialogStep D_L04_001B1838[] DATA_SECTION(D_L04_001B1838) = {
#include "data_inc/l04/D_L04_001B1838.inc"
};
DATA_ALIGNMENT(D_L04_001B1838, u32);

DialogStep D_L04_001B1890[] DATA_SECTION(D_L04_001B1890) = {
#include "data_inc/l04/D_L04_001B1890.inc"
};
DATA_ALIGNMENT(D_L04_001B1890, u32);

DialogStep D_L04_001B18E8[] DATA_SECTION(D_L04_001B18E8) = {
#include "data_inc/l04/D_L04_001B18E8.inc"
};
DATA_ALIGNMENT(D_L04_001B18E8, u32);

DialogStep D_L04_001B1940[] DATA_SECTION(D_L04_001B1940) = {
#include "data_inc/l04/D_L04_001B1940.inc"
};
DATA_ALIGNMENT(D_L04_001B1940, u32);

DialogStep D_L04_001B1998[] DATA_SECTION(D_L04_001B1998) = {
#include "data_inc/l04/D_L04_001B1998.inc"
};
DATA_ALIGNMENT(D_L04_001B1998, u32);

DialogStep D_L04_001B19F0[] DATA_SECTION(D_L04_001B19F0) = {
#include "data_inc/l04/D_L04_001B19F0.inc"
};
DATA_ALIGNMENT(D_L04_001B19F0, u32);

DialogStep D_L04_001B1A48[] DATA_SECTION(D_L04_001B1A48) = {
#include "data_inc/l04/D_L04_001B1A48.inc"
};
DATA_ALIGNMENT(D_L04_001B1A48, u32);

u32 D_L04_001B1AA0[] DATA_SECTION(D_L04_001B1AA0) = {
#include "data_inc/l04/D_L04_001B1AA0.inc"
};

u32 D_L04_001B2878[] DATA_SECTION(D_L04_001B2878) = {
#include "data_inc/l04/D_L04_001B2878.inc"
};

MenuTextItem D_L04_001B28F8[] DATA_SECTION(D_L04_001B28F8) = {
#include "data_inc/l04/D_L04_001B28F8.inc"
};
DATA_ALIGNMENT(D_L04_001B28F8, u32);

MenuListScreen D_L04_001B2920 DATA_SECTION(D_L04_001B2920) = {
#include "data_inc/l04/D_L04_001B2920.inc"
};

char D_L04_001B2970[24] DATA_SECTION(D_L04_001B2970) =
#include "data_inc/l04/D_L04_001B2970.inc"
    ;

MenuTextItem D_L04_001B2988[] DATA_SECTION(D_L04_001B2988) = {
#include "data_inc/l04/D_L04_001B2988.inc"
};

MenuListScreen D_L04_001B29B8 DATA_SECTION(D_L04_001B29B8) = {
#include "data_inc/l04/D_L04_001B29B8.inc"
};

MenuPage D_L04_001B2A08 DATA_SECTION(D_L04_001B2A08) = {
#include "data_inc/l04/D_L04_001B2A08.inc"
};

MenuTextItem D_L04_001B2A90[] DATA_SECTION(D_L04_001B2A90) = {
#include "data_inc/l04/D_L04_001B2A90.inc"
};

MenuTextItem D_L04_001B2AA8[] DATA_SECTION(D_L04_001B2AA8) = {
#include "data_inc/l04/D_L04_001B2AA8.inc"
};

MenuTextItem D_L04_001B2AC0[] DATA_SECTION(D_L04_001B2AC0) = {
#include "data_inc/l04/D_L04_001B2AC0.inc"
};

MenuTextItem D_L04_001B2AD8[] DATA_SECTION(D_L04_001B2AD8) = {
#include "data_inc/l04/D_L04_001B2AD8.inc"
};

MenuTextItem D_L04_001B2AF0[] DATA_SECTION(D_L04_001B2AF0) = {
#include "data_inc/l04/D_L04_001B2AF0.inc"
};

MenuTextItem D_L04_001B2B08[] DATA_SECTION(D_L04_001B2B08) = {
#include "data_inc/l04/D_L04_001B2B08.inc"
};

MenuTextItem D_L04_001B2B20[] DATA_SECTION(D_L04_001B2B20) = {
#include "data_inc/l04/D_L04_001B2B20.inc"
};

MenuListScreen D_L04_001B2B38 DATA_SECTION(D_L04_001B2B38) = {
#include "data_inc/l04/D_L04_001B2B38.inc"
};

MenuListScreen D_L04_001B2B88 DATA_SECTION(D_L04_001B2B88) = {
#include "data_inc/l04/D_L04_001B2B88.inc"
};

MenuListScreen D_L04_001B2BD8 DATA_SECTION(D_L04_001B2BD8) = {
#include "data_inc/l04/D_L04_001B2BD8.inc"
};

MenuListScreen D_L04_001B2C28 DATA_SECTION(D_L04_001B2C28) = {
#include "data_inc/l04/D_L04_001B2C28.inc"
};

MenuListScreen D_L04_001B2C78 DATA_SECTION(D_L04_001B2C78) = {
#include "data_inc/l04/D_L04_001B2C78.inc"
};

MenuListScreen D_L04_001B2CC8 DATA_SECTION(D_L04_001B2CC8) = {
#include "data_inc/l04/D_L04_001B2CC8.inc"
};

MenuListScreen D_L04_001B2D18 DATA_SECTION(D_L04_001B2D18) = {
#include "data_inc/l04/D_L04_001B2D18.inc"
};

MenuPage D_L04_001B2D68 DATA_SECTION(D_L04_001B2D68) = {
#include "data_inc/l04/D_L04_001B2D68.inc"
};

MenuLabelScreen D_L04_001B2DF0 DATA_SECTION(D_L04_001B2DF0) = {
#include "data_inc/l04/D_L04_001B2DF0.inc"
};

MenuLabelScreen D_L04_001B2E48 DATA_SECTION(D_L04_001B2E48) = {
#include "data_inc/l04/D_L04_001B2E48.inc"
};

MenuLabelScreen D_L04_001B2EA0 DATA_SECTION(D_L04_001B2EA0) = {
#include "data_inc/l04/D_L04_001B2EA0.inc"
};

MenuLabelScreen D_L04_001B2EF8 DATA_SECTION(D_L04_001B2EF8) = {
#include "data_inc/l04/D_L04_001B2EF8.inc"
};

MenuLabelScreen D_L04_001B2F50 DATA_SECTION(D_L04_001B2F50) = {
#include "data_inc/l04/D_L04_001B2F50.inc"
};

MenuLabelScreen D_L04_001B2FA8 DATA_SECTION(D_L04_001B2FA8) = {
#include "data_inc/l04/D_L04_001B2FA8.inc"
};

u32 D_L04_001B3000[] DATA_SECTION(D_L04_001B3000) = {
#include "data_inc/l04/D_L04_001B3000.inc"
};

u32 D_L04_001B3068[] DATA_SECTION(D_L04_001B3068) = {
#include "data_inc/l04/D_L04_001B3068.inc"
};

u32 D_L04_001B30D0[] DATA_SECTION(D_L04_001B30D0) = {
#include "data_inc/l04/D_L04_001B30D0.inc"
};

u32 D_L04_001B3138[] DATA_SECTION(D_L04_001B3138) = {
#include "data_inc/l04/D_L04_001B3138.inc"
};

MenuGridCell D_L04_001B31A0[] DATA_SECTION(D_L04_001B31A0) = {
#include "data_inc/l04/D_L04_001B31A0.inc"
};
DATA_ALIGNMENT(D_L04_001B31A0, u32);

MenuGridCell D_L04_001B31E0[] DATA_SECTION(D_L04_001B31E0) = {
#include "data_inc/l04/D_L04_001B31E0.inc"
};
DATA_ALIGNMENT(D_L04_001B31E0, u16);

MenuGridCell D_L04_001B3200[] DATA_SECTION(D_L04_001B3200) = {
#include "data_inc/l04/D_L04_001B3200.inc"
};
DATA_ALIGNMENT(D_L04_001B3200, u16);

MenuGridCell D_L04_001B3220[] DATA_SECTION(D_L04_001B3220) = {
#include "data_inc/l04/D_L04_001B3220.inc"
};
DATA_ALIGNMENT(D_L04_001B3220, u32);

MenuPage D_L04_001B3238 DATA_SECTION(D_L04_001B3238) = {
#include "data_inc/l04/D_L04_001B3238.inc"
};

MenuLabelScreen D_L04_001B32C0 DATA_SECTION(D_L04_001B32C0) = {
#include "data_inc/l04/D_L04_001B32C0.inc"
};

u32 D_L04_001B3318[] DATA_SECTION(D_L04_001B3318) = {
#include "data_inc/l04/D_L04_001B3318.inc"
};

u32 D_L04_001B33D8[] DATA_SECTION(D_L04_001B33D8) = {
#include "data_inc/l04/D_L04_001B33D8.inc"
};

u32 D_L04_001B3500[] DATA_SECTION(D_L04_001B3500) = {
#include "data_inc/l04/D_L04_001B3500.inc"
};

u32 D_L04_001B35C0[] DATA_SECTION(D_L04_001B35C0) = {
#include "data_inc/l04/D_L04_001B35C0.inc"
};

MenuTextItem D_L04_001B3628[] DATA_SECTION(D_L04_001B3628) = {
#include "data_inc/l04/D_L04_001B3628.inc"
};
DATA_ALIGNMENT(D_L04_001B3628, u32);

MenuListScreen D_L04_001B3650 DATA_SECTION(D_L04_001B3650) = {
#include "data_inc/l04/D_L04_001B3650.inc"
};

MenuGridCell D_L04_001B36A0[] DATA_SECTION(D_L04_001B36A0) = {
#include "data_inc/l04/D_L04_001B36A0.inc"
};
DATA_ALIGNMENT(D_L04_001B36A0, u16);

MenuPage D_L04_001B3738 DATA_SECTION(D_L04_001B3738) = {
#include "data_inc/l04/D_L04_001B3738.inc"
};

MenuLabelScreen D_L04_001B37C0 DATA_SECTION(D_L04_001B37C0) = {
#include "data_inc/l04/D_L04_001B37C0.inc"
};

u32 D_L04_001B3818[] DATA_SECTION(D_L04_001B3818) = {
#include "data_inc/l04/D_L04_001B3818.inc"
};

u32 D_L04_001B3880[] DATA_SECTION(D_L04_001B3880) = {
#include "data_inc/l04/D_L04_001B3880.inc"
};

u32 D_L04_001B38E8[] DATA_SECTION(D_L04_001B38E8) = {
#include "data_inc/l04/D_L04_001B38E8.inc"
};

MenuPage D_L04_001B3998 DATA_SECTION(D_L04_001B3998) = {
#include "data_inc/l04/D_L04_001B3998.inc"
};

MenuLabelScreen D_L04_001B3A20 DATA_SECTION(D_L04_001B3A20) = {
#include "data_inc/l04/D_L04_001B3A20.inc"
};

MenuLabelScreen D_L04_001B3A78 DATA_SECTION(D_L04_001B3A78) = {
#include "data_inc/l04/D_L04_001B3A78.inc"
};

u32 D_L04_001B3AD0[] DATA_SECTION(D_L04_001B3AD0) = {
#include "data_inc/l04/D_L04_001B3AD0.inc"
};

u32 D_L04_001B3B38[] DATA_SECTION(D_L04_001B3B38) = {
#include "data_inc/l04/D_L04_001B3B38.inc"
};

u32 D_L04_001B3BA0[] DATA_SECTION(D_L04_001B3BA0) = {
#include "data_inc/l04/D_L04_001B3BA0.inc"
};

MenuStreamScreen D_L04_001B3C80 DATA_SECTION(D_L04_001B3C80) = {
#include "data_inc/l04/D_L04_001B3C80.inc"
};

MenuLabelScreen D_L04_001B3CE8 DATA_SECTION(D_L04_001B3CE8) = {
#include "data_inc/l04/D_L04_001B3CE8.inc"
};

u32 D_L04_001B3D40[] DATA_SECTION(D_L04_001B3D40) = {
#include "data_inc/l04/D_L04_001B3D40.inc"
};

MenuLabelScreen D_L04_001B3DC0 DATA_SECTION(D_L04_001B3DC0) = {
#include "data_inc/l04/D_L04_001B3DC0.inc"
};

MenuPage D_L04_001B3E18 DATA_SECTION(D_L04_001B3E18) = {
#include "data_inc/l04/D_L04_001B3E18.inc"
};

MenuStreamScreen D_L04_001B3EA0 DATA_SECTION(D_L04_001B3EA0) = {
#include "data_inc/l04/D_L04_001B3EA0.inc"
};

MenuLabelScreen D_L04_001B3F08 DATA_SECTION(D_L04_001B3F08) = {
#include "data_inc/l04/D_L04_001B3F08.inc"
};

MenuTextItem D_L04_001B3F60[] DATA_SECTION(D_L04_001B3F60) = {
#include "data_inc/l04/D_L04_001B3F60.inc"
};

u32 D_L04_001B3FA8[] DATA_SECTION(D_L04_001B3FA8) = {
#include "data_inc/l04/D_L04_001B3FA8.inc"
};

MenuLabelScreen D_L04_001B3FC0 DATA_SECTION(D_L04_001B3FC0) = {
#include "data_inc/l04/D_L04_001B3FC0.inc"
};

MenuListScreen D_L04_001B4018 DATA_SECTION(D_L04_001B4018) = {
#include "data_inc/l04/D_L04_001B4018.inc"
};

MenuTextItem D_L04_001B4068[] DATA_SECTION(D_L04_001B4068) = {
#include "data_inc/l04/D_L04_001B4068.inc"
};
DATA_ALIGNMENT(D_L04_001B4068, u32);

MenuListScreen D_L04_001B4090 DATA_SECTION(D_L04_001B4090) = {
#include "data_inc/l04/D_L04_001B4090.inc"
};

MenuPage D_L04_001B40E0 DATA_SECTION(D_L04_001B40E0) = {
#include "data_inc/l04/D_L04_001B40E0.inc"
};

MenuLabelScreen D_L04_001B4168 DATA_SECTION(D_L04_001B4168) = {
#include "data_inc/l04/D_L04_001B4168.inc"
};

MenuTextItem D_L04_001B41C0[] DATA_SECTION(D_L04_001B41C0) = {
#include "data_inc/l04/D_L04_001B41C0.inc"
};
DATA_ALIGNMENT(D_L04_001B41C0, u32);

MenuListScreen D_L04_001B48D8 DATA_SECTION(D_L04_001B48D8) = {
#include "data_inc/l04/D_L04_001B48D8.inc"
};

MenuLabelScreen D_L04_001B4928 DATA_SECTION(D_L04_001B4928) = {
#include "data_inc/l04/D_L04_001B4928.inc"
};

MenuPage D_L04_001B4980 DATA_SECTION(D_L04_001B4980) = {
#include "data_inc/l04/D_L04_001B4980.inc"
};

MenuLabelScreen D_L04_001B4A08 DATA_SECTION(D_L04_001B4A08) = {
#include "data_inc/l04/D_L04_001B4A08.inc"
};

u32 D_L04_001B4A60[] DATA_SECTION(D_L04_001B4A60) = {
#include "data_inc/l04/D_L04_001B4A60.inc"
};

MenuPage D_L04_001B4AC8 DATA_SECTION(D_L04_001B4AC8) = {
#include "data_inc/l04/D_L04_001B4AC8.inc"
};

MenuLabelScreen D_L04_001B4B50 DATA_SECTION(D_L04_001B4B50) = {
#include "data_inc/l04/D_L04_001B4B50.inc"
};

u32 D_L04_001B4BA8[] DATA_SECTION(D_L04_001B4BA8) = {
#include "data_inc/l04/D_L04_001B4BA8.inc"
};

MenuListScreen D_L04_001B4CC0 DATA_SECTION(D_L04_001B4CC0) = {
#include "data_inc/l04/D_L04_001B4CC0.inc"
};

MenuStreamScreen D_L04_001B4D10 DATA_SECTION(D_L04_001B4D10) = {
#include "data_inc/l04/D_L04_001B4D10.inc"
};

MenuLabelScreen D_L04_001B4D78 DATA_SECTION(D_L04_001B4D78) = {
#include "data_inc/l04/D_L04_001B4D78.inc"
};

MenuPage D_L04_001B4DD0 DATA_SECTION(D_L04_001B4DD0) = {
#include "data_inc/l04/D_L04_001B4DD0.inc"
};

MenuLabelScreen D_L04_001B4E58 DATA_SECTION(D_L04_001B4E58) = {
#include "data_inc/l04/D_L04_001B4E58.inc"
};

MenuStreamScreen D_L04_001B4EB0 DATA_SECTION(D_L04_001B4EB0) = {
#include "data_inc/l04/D_L04_001B4EB0.inc"
};

MenuTextItem D_L04_001B4F18[] DATA_SECTION(D_L04_001B4F18) = {
#include "data_inc/l04/D_L04_001B4F18.inc"
};

MenuListScreen D_L04_001B4F78 DATA_SECTION(D_L04_001B4F78) = {
#include "data_inc/l04/D_L04_001B4F78.inc"
};

u32 D_L04_001B4FC8[] DATA_SECTION(D_L04_001B4FC8) = {
#include "data_inc/l04/D_L04_001B4FC8.inc"
};

MenuLabelScreen D_L04_001B4FE8 DATA_SECTION(D_L04_001B4FE8) = {
#include "data_inc/l04/D_L04_001B4FE8.inc"
};

MenuPage D_L04_001B5040 DATA_SECTION(D_L04_001B5040) = {
#include "data_inc/l04/D_L04_001B5040.inc"
};

MenuLabelScreen D_L04_001B50C8 DATA_SECTION(D_L04_001B50C8) = {
#include "data_inc/l04/D_L04_001B50C8.inc"
};

u32 D_L04_001B5120[] DATA_SECTION(D_L04_001B5120) = {
#include "data_inc/l04/D_L04_001B5120.inc"
};

u32 D_L04_001B5160[] DATA_SECTION(D_L04_001B5160) = {
#include "data_inc/l04/D_L04_001B5160.inc"
};

MenuPage D_L04_001B51A0 DATA_SECTION(D_L04_001B51A0) = {
#include "data_inc/l04/D_L04_001B51A0.inc"
};

MenuLabelScreen D_L04_001B5228 DATA_SECTION(D_L04_001B5228) = {
#include "data_inc/l04/D_L04_001B5228.inc"
};

u32 D_L04_001B5280[] DATA_SECTION(D_L04_001B5280) = {
#include "data_inc/l04/D_L04_001B5280.inc"
};

MenuStreamScreen D_L04_001B52E8 DATA_SECTION(D_L04_001B52E8) = {
#include "data_inc/l04/D_L04_001B52E8.inc"
};

MenuLabelScreen D_L04_001B5350 DATA_SECTION(D_L04_001B5350) = {
#include "data_inc/l04/D_L04_001B5350.inc"
};

u32 D_L04_001B53A8[] DATA_SECTION(D_L04_001B53A8) = {
#include "data_inc/l04/D_L04_001B53A8.inc"
};

u32 D_L04_001B5468[] DATA_SECTION(D_L04_001B5468) = {
#include "data_inc/l04/D_L04_001B5468.inc"
};

MenuPage D_L04_001B5528 DATA_SECTION(D_L04_001B5528) = {
#include "data_inc/l04/D_L04_001B5528.inc"
};

MenuLabelScreen D_L04_001B55B0 DATA_SECTION(D_L04_001B55B0) = {
#include "data_inc/l04/D_L04_001B55B0.inc"
};

u32 D_L04_001B5608[] DATA_SECTION(D_L04_001B5608) = {
#include "data_inc/l04/D_L04_001B5608.inc"
};

MenuStreamScreen D_L04_001B5670 DATA_SECTION(D_L04_001B5670) = {
#include "data_inc/l04/D_L04_001B5670.inc"
};

MenuLabelScreen D_L04_001B56D8 DATA_SECTION(D_L04_001B56D8) = {
#include "data_inc/l04/D_L04_001B56D8.inc"
};

MenuLabelScreen D_L04_001B5730 DATA_SECTION(D_L04_001B5730) = {
#include "data_inc/l04/D_L04_001B5730.inc"
};

MenuPage D_L04_001B5788 DATA_SECTION(D_L04_001B5788) = {
#include "data_inc/l04/D_L04_001B5788.inc"
};

MenuLabelScreen D_L04_001B5810 DATA_SECTION(D_L04_001B5810) = {
#include "data_inc/l04/D_L04_001B5810.inc"
};

MenuTextItem D_L04_001B5868[] DATA_SECTION(D_L04_001B5868) = {
#include "data_inc/l04/D_L04_001B5868.inc"
};
DATA_ALIGNMENT(D_L04_001B5868, u32);

u32 D_L04_001B5890[] DATA_SECTION(D_L04_001B5890) = {
#include "data_inc/l04/D_L04_001B5890.inc"
};

MenuLabelScreen D_L04_001B5958 DATA_SECTION(D_L04_001B5958) = {
#include "data_inc/l04/D_L04_001B5958.inc"
};

u32 D_L04_001B59B0[] DATA_SECTION(D_L04_001B59B0) = {
#include "data_inc/l04/D_L04_001B59B0.inc"
};

u32 D_L04_001B59D8[] DATA_SECTION(D_L04_001B59D8) = {
#include "data_inc/l04/D_L04_001B59D8.inc"
};

MenuPage D_L04_001B5A18 DATA_SECTION(D_L04_001B5A18) = {
#include "data_inc/l04/D_L04_001B5A18.inc"
};

MenuLabelScreen D_L04_001B5AA0 DATA_SECTION(D_L04_001B5AA0) = {
#include "data_inc/l04/D_L04_001B5AA0.inc"
};

u32 D_L04_001B5AF8[] DATA_SECTION(D_L04_001B5AF8) = {
#include "data_inc/l04/D_L04_001B5AF8.inc"
};

MenuPage D_L04_001B5B48 DATA_SECTION(D_L04_001B5B48) = {
#include "data_inc/l04/D_L04_001B5B48.inc"
};

u32 D_L04_001B5BD0[] DATA_SECTION(D_L04_001B5BD0) = {
#include "data_inc/l04/D_L04_001B5BD0.inc"
};

MenuLabelScreen D_L04_001B5C58 DATA_SECTION(D_L04_001B5C58) = {
#include "data_inc/l04/D_L04_001B5C58.inc"
};

MenuLabelScreen D_L04_001B5CB0 DATA_SECTION(D_L04_001B5CB0) = {
#include "data_inc/l04/D_L04_001B5CB0.inc"
};

u32 D_L04_001B5D08[] DATA_SECTION(D_L04_001B5D08) = {
#include "data_inc/l04/D_L04_001B5D08.inc"
};

u32 D_L04_001B5D60[] DATA_SECTION(D_L04_001B5D60) = {
#include "data_inc/l04/D_L04_001B5D60.inc"
};

u32 D_L04_001B5DB0[] DATA_SECTION(D_L04_001B5DB0) = {
#include "data_inc/l04/D_L04_001B5DB0.inc"
};

MenuTextItem D_L04_001B5E00[] DATA_SECTION(D_L04_001B5E00) = {
#include "data_inc/l04/D_L04_001B5E00.inc"
};
DATA_ALIGNMENT(D_L04_001B5E00, u32);

MenuListScreen D_L04_001B5E28 DATA_SECTION(D_L04_001B5E28) = {
#include "data_inc/l04/D_L04_001B5E28.inc"
};

MenuStreamScreen D_L04_001B5E78 DATA_SECTION(D_L04_001B5E78) = {
#include "data_inc/l04/D_L04_001B5E78.inc"
};

MenuPage D_L04_001B5EE0 DATA_SECTION(D_L04_001B5EE0) = {
#include "data_inc/l04/D_L04_001B5EE0.inc"
};

MenuLabelScreen D_L04_001B5F68 DATA_SECTION(D_L04_001B5F68) = {
#include "data_inc/l04/D_L04_001B5F68.inc"
};

u32 D_L04_001B5FC0[] DATA_SECTION(D_L04_001B5FC0) = {
#include "data_inc/l04/D_L04_001B5FC0.inc"
};

u32 D_L04_001B6020[] DATA_SECTION(D_L04_001B6020) = {
#include "data_inc/l04/D_L04_001B6020.inc"
};

MenuPage D_L04_001B6060 DATA_SECTION(D_L04_001B6060) = {
#include "data_inc/l04/D_L04_001B6060.inc"
};

u32 D_L04_001B60E8[] DATA_SECTION(D_L04_001B60E8) = {
#include "data_inc/l04/D_L04_001B60E8.inc"
};

MenuPage D_L04_001B6138 DATA_SECTION(D_L04_001B6138) = {
#include "data_inc/l04/D_L04_001B6138.inc"
};

MenuLabelScreen D_L04_001B61C0 DATA_SECTION(D_L04_001B61C0) = {
#include "data_inc/l04/D_L04_001B61C0.inc"
};

MenuStreamScreen D_L04_001B6218 DATA_SECTION(D_L04_001B6218) = {
#include "data_inc/l04/D_L04_001B6218.inc"
};

u32 D_L04_001B6280[] DATA_SECTION(D_L04_001B6280) = {
#include "data_inc/l04/D_L04_001B6280.inc"
};

u32 D_L04_001B62E0[] DATA_SECTION(D_L04_001B62E0) = {
#include "data_inc/l04/D_L04_001B62E0.inc"
};

u32 D_L04_001B6348[] DATA_SECTION(D_L04_001B6348) = {
#include "data_inc/l04/D_L04_001B6348.inc"
};

u32 D_L04_001B6408[] DATA_SECTION(D_L04_001B6408) = {
#include "data_inc/l04/D_L04_001B6408.inc"
};

MenuLabelScreen D_L04_001B6430 DATA_SECTION(D_L04_001B6430) = {
#include "data_inc/l04/D_L04_001B6430.inc"
};

u32 D_L04_001B6488[] DATA_SECTION(D_L04_001B6488) = {
#include "data_inc/l04/D_L04_001B6488.inc"
};

MenuLabelScreen D_L04_001B64B0 DATA_SECTION(D_L04_001B64B0) = {
#include "data_inc/l04/D_L04_001B64B0.inc"
};

MenuPage D_L04_001B6508 DATA_SECTION(D_L04_001B6508) = {
#include "data_inc/l04/D_L04_001B6508.inc"
};

MenuStreamScreen D_L04_001B6590 DATA_SECTION(D_L04_001B6590) = {
#include "data_inc/l04/D_L04_001B6590.inc"
};

u32 D_L04_001B65F8[] DATA_SECTION(D_L04_001B65F8) = {
#include "data_inc/l04/D_L04_001B65F8.inc"
};

u32 D_L04_001B6738[] DATA_SECTION(D_L04_001B6738) = {
#include "data_inc/l04/D_L04_001B6738.inc"
};

u32 D_L04_001B67E0[] DATA_SECTION(D_L04_001B67E0) = {
#include "data_inc/l04/D_L04_001B67E0.inc"
};

u32 D_L04_001B6810[] DATA_SECTION(D_L04_001B6810) = {
#include "data_inc/l04/D_L04_001B6810.inc"
};

MenuListScreen D_L04_001B6900 DATA_SECTION(D_L04_001B6900) = {
#include "data_inc/l04/D_L04_001B6900.inc"
};

u32 D_L04_001B6950[] DATA_SECTION(D_L04_001B6950) = {
#include "data_inc/l04/D_L04_001B6950.inc"
};

u32 D_L04_001B69D0[] DATA_SECTION(D_L04_001B69D0) = {
#include "data_inc/l04/D_L04_001B69D0.inc"
};

u32 D_L04_001B6A38[] DATA_SECTION(D_L04_001B6A38) = {
#include "data_inc/l04/D_L04_001B6A38.inc"
};

u32 D_L04_001B6B80[] DATA_SECTION(D_L04_001B6B80) = {
#include "data_inc/l04/D_L04_001B6B80.inc"
};

u32 D_L04_001B6BD0[] DATA_SECTION(D_L04_001B6BD0) = {
#include "data_inc/l04/D_L04_001B6BD0.inc"
};

MenuTextItem D_L04_001B6C28[] DATA_SECTION(D_L04_001B6C28) = {
#include "data_inc/l04/D_L04_001B6C28.inc"
};
DATA_ALIGNMENT(D_L04_001B6C28, u32);

MenuListScreen D_L04_001B6C50 DATA_SECTION(D_L04_001B6C50) = {
#include "data_inc/l04/D_L04_001B6C50.inc"
};

MenuPage D_L04_001B6CA0 DATA_SECTION(D_L04_001B6CA0) = {
#include "data_inc/l04/D_L04_001B6CA0.inc"
};

MenuLabelScreen D_L04_001B6D28 DATA_SECTION(D_L04_001B6D28) = {
#include "data_inc/l04/D_L04_001B6D28.inc"
};

MenuTextItem D_L04_001B6D80[] DATA_SECTION(D_L04_001B6D80) = {
#include "data_inc/l04/D_L04_001B6D80.inc"
};

int D_L04_001B6DF8[] DATA_SECTION(D_L04_001B6DF8) = {
#include "data_inc/l04/D_L04_001B6DF8.inc"
};

MenuLabelScreen D_L04_001B6E20 DATA_SECTION(D_L04_001B6E20) = {
#include "data_inc/l04/D_L04_001B6E20.inc"
};

MenuListScreen D_L04_001B6E78 DATA_SECTION(D_L04_001B6E78) = {
#include "data_inc/l04/D_L04_001B6E78.inc"
};

u32 D_L04_001B6EC8[] DATA_SECTION(D_L04_001B6EC8) = {
#include "data_inc/l04/D_L04_001B6EC8.inc"
};

MenuLabelScreen D_L04_001B7040 DATA_SECTION(D_L04_001B7040) = {
#include "data_inc/l04/D_L04_001B7040.inc"
};

u32 D_L04_001B7098[] DATA_SECTION(D_L04_001B7098) = {
#include "data_inc/l04/D_L04_001B7098.inc"
};

MenuStreamScreen D_L04_001B70F0 DATA_SECTION(D_L04_001B70F0) = {
#include "data_inc/l04/D_L04_001B70F0.inc"
};

MenuStreamScreen D_L04_001B7158 DATA_SECTION(D_L04_001B7158) = {
#include "data_inc/l04/D_L04_001B7158.inc"
};

MenuPage D_L04_001B71C0 DATA_SECTION(D_L04_001B71C0) = {
#include "data_inc/l04/D_L04_001B71C0.inc"
};

MenuLabelScreen D_L04_001B7248 DATA_SECTION(D_L04_001B7248) = {
#include "data_inc/l04/D_L04_001B7248.inc"
};

u32 D_L04_001B72A0[] DATA_SECTION(D_L04_001B72A0) = {
#include "data_inc/l04/D_L04_001B72A0.inc"
};

MenuStreamScreen D_L04_001B72F8 DATA_SECTION(D_L04_001B72F8) = {
#include "data_inc/l04/D_L04_001B72F8.inc"
};

MenuTextItem D_L04_001B7360[] DATA_SECTION(D_L04_001B7360) = {
#include "data_inc/l04/D_L04_001B7360.inc"
};
DATA_ALIGNMENT(D_L04_001B7360, u32);

u32 D_L04_001B74D8[] DATA_SECTION(D_L04_001B74D8) = {
#include "data_inc/l04/D_L04_001B74D8.inc"
};

MenuLabelScreen D_L04_001B75C8 DATA_SECTION(D_L04_001B75C8) = {
#include "data_inc/l04/D_L04_001B75C8.inc"
};

MenuListScreen D_L04_001B7620 DATA_SECTION(D_L04_001B7620) = {
#include "data_inc/l04/D_L04_001B7620.inc"
};

MenuPage D_L04_001B7670 DATA_SECTION(D_L04_001B7670) = {
#include "data_inc/l04/D_L04_001B7670.inc"
};

u32 D_L04_001B76F8[] DATA_SECTION(D_L04_001B76F8) = {
#include "data_inc/l04/D_L04_001B76F8.inc"
};

MenuTextItem D_L04_001B77B8[] DATA_SECTION(D_L04_001B77B8) = {
#include "data_inc/l04/D_L04_001B77B8.inc"
};
DATA_ALIGNMENT(D_L04_001B77B8, u32);

u32 D_L04_001B77E0[] DATA_SECTION(D_L04_001B77E0) = {
#include "data_inc/l04/D_L04_001B77E0.inc"
};

u32 D_L04_001B78E0[] DATA_SECTION(D_L04_001B78E0) = {
#include "data_inc/l04/D_L04_001B78E0.inc"
};

u32 D_L04_001B7938[] DATA_SECTION(D_L04_001B7938) = {
#include "data_inc/l04/D_L04_001B7938.inc"
};

u32 D_L04_001B79C0[] DATA_SECTION(D_L04_001B79C0) = {
#include "data_inc/l04/D_L04_001B79C0.inc"
};

u32 D_L04_001B7A18[] DATA_SECTION(D_L04_001B7A18) = {
#include "data_inc/l04/D_L04_001B7A18.inc"
};

int D_L04_001B7A6C DATA_SECTION(D_L04_001B7A6C) = {0};

MenuStreamScreen D_L04_001B7A70 DATA_SECTION(D_L04_001B7A70) = {
#include "data_inc/l04/D_L04_001B7A70.inc"
};

u32 D_L04_001B7AD8[] DATA_SECTION(D_L04_001B7AD8) = {
#include "data_inc/l04/D_L04_001B7AD8.inc"
};

MenuStreamScreen D_L04_001B7B60 DATA_SECTION(D_L04_001B7B60) = {
#include "data_inc/l04/D_L04_001B7B60.inc"
};

MenuLabelScreen D_L04_001B7BC8 DATA_SECTION(D_L04_001B7BC8) = {
#include "data_inc/l04/D_L04_001B7BC8.inc"
};

MenuTextItem D_L04_001B7C20[] DATA_SECTION(D_L04_001B7C20) = {
#include "data_inc/l04/D_L04_001B7C20.inc"
};

MenuListScreen D_L04_001B7C50 DATA_SECTION(D_L04_001B7C50) = {
#include "data_inc/l04/D_L04_001B7C50.inc"
};

u32 D_L04_001B7CA0[] DATA_SECTION(D_L04_001B7CA0) = {
#include "data_inc/l04/D_L04_001B7CA0.inc"
};

MenuLabelScreen D_L04_001B7D18 DATA_SECTION(D_L04_001B7D18) = {
#include "data_inc/l04/D_L04_001B7D18.inc"
};

MenuPage D_L04_001B7D70 DATA_SECTION(D_L04_001B7D70) = {
#include "data_inc/l04/D_L04_001B7D70.inc"
};

MenuLabelScreen D_L04_001B7DF8 DATA_SECTION(D_L04_001B7DF8) = {
#include "data_inc/l04/D_L04_001B7DF8.inc"
};

MenuTextItem D_L04_001B7E50[] DATA_SECTION(D_L04_001B7E50) = {
#include "data_inc/l04/D_L04_001B7E50.inc"
};

MenuListScreen D_L04_001B7E80 DATA_SECTION(D_L04_001B7E80) = {
#include "data_inc/l04/D_L04_001B7E80.inc"
};

MenuStreamScreen D_L04_001B7ED0 DATA_SECTION(D_L04_001B7ED0) = {
#include "data_inc/l04/D_L04_001B7ED0.inc"
};

MenuTextItem D_L04_001B7F38[] DATA_SECTION(D_L04_001B7F38) = {
#include "data_inc/l04/D_L04_001B7F38.inc"
};
DATA_ALIGNMENT(D_L04_001B7F38, u32);

MenuListScreen D_L04_001B7F60 DATA_SECTION(D_L04_001B7F60) = {
#include "data_inc/l04/D_L04_001B7F60.inc"
};

MenuPage D_L04_001B7FB0 DATA_SECTION(D_L04_001B7FB0) = {
#include "data_inc/l04/D_L04_001B7FB0.inc"
};

MenuLabelScreen D_L04_001B8038 DATA_SECTION(D_L04_001B8038) = {
#include "data_inc/l04/D_L04_001B8038.inc"
};

MenuOption D_L04_001B8090[13] DATA_SECTION(D_L04_001B8090) = {0};
DATA_ALIGNMENT(D_L04_001B8090, u32);

u32 D_L04_001B8198[] DATA_SECTION(D_L04_001B8198) = {
#include "data_inc/l04/D_L04_001B8198.inc"
};

MenuTextItem D_L04_001B81D8[] DATA_SECTION(D_L04_001B81D8) = {
#include "data_inc/l04/D_L04_001B81D8.inc"
};
DATA_ALIGNMENT(D_L04_001B81D8, u32);

MenuListScreen D_L04_001B8200 DATA_SECTION(D_L04_001B8200) = {
#include "data_inc/l04/D_L04_001B8200.inc"
};

MenuPage D_L04_001B8250 DATA_SECTION(D_L04_001B8250) = {
#include "data_inc/l04/D_L04_001B8250.inc"
};

MenuLabelScreen D_L04_001B82D8 DATA_SECTION(D_L04_001B82D8) = {
#include "data_inc/l04/D_L04_001B82D8.inc"
};

MenuTextItem D_L04_001B8330[] DATA_SECTION(D_L04_001B8330) = {
#include "data_inc/l04/D_L04_001B8330.inc"
};
DATA_ALIGNMENT(D_L04_001B8330, u32);

MenuListScreen D_L04_001B8358 DATA_SECTION(D_L04_001B8358) = {
#include "data_inc/l04/D_L04_001B8358.inc"
};

MenuTextItem D_L04_001B83A8[] DATA_SECTION(D_L04_001B83A8) = {
#include "data_inc/l04/D_L04_001B83A8.inc"
};

MenuListScreen D_L04_001B8510 DATA_SECTION(D_L04_001B8510) = {
#include "data_inc/l04/D_L04_001B8510.inc"
};

MenuPage D_L04_001B8560 DATA_SECTION(D_L04_001B8560) = {
#include "data_inc/l04/D_L04_001B8560.inc"
};

MenuLabelScreen D_L04_001B85E8 DATA_SECTION(D_L04_001B85E8) = {
#include "data_inc/l04/D_L04_001B85E8.inc"
};

MenuTextItem D_L04_001B8640[] DATA_SECTION(D_L04_001B8640) = {
#include "data_inc/l04/D_L04_001B8640.inc"
};

MenuTextItem D_L04_001B8670[] DATA_SECTION(D_L04_001B8670) = {
#include "data_inc/l04/D_L04_001B8670.inc"
};
DATA_ALIGNMENT(D_L04_001B8670, u32);

MenuTextItem D_L04_001B86C8[] DATA_SECTION(D_L04_001B86C8) = {
#include "data_inc/l04/D_L04_001B86C8.inc"
};
DATA_ALIGNMENT(D_L04_001B86C8, u32);

MenuTextItem D_L04_001B8708[] DATA_SECTION(D_L04_001B8708) = {
#include "data_inc/l04/D_L04_001B8708.inc"
};

MenuTextItem D_L04_001B8768[] DATA_SECTION(D_L04_001B8768) = {
#include "data_inc/l04/D_L04_001B8768.inc"
};
DATA_ALIGNMENT(D_L04_001B8768, u32);

MenuTextItem D_L04_001B8790[] DATA_SECTION(D_L04_001B8790) = {
#include "data_inc/l04/D_L04_001B8790.inc"
};

MenuTextItem D_L04_001B87D8[] DATA_SECTION(D_L04_001B87D8) = {
#include "data_inc/l04/D_L04_001B87D8.inc"
};
DATA_ALIGNMENT(D_L04_001B87D8, u32);

MenuTextItem D_L04_001B8800[] DATA_SECTION(D_L04_001B8800) = {
#include "data_inc/l04/D_L04_001B8800.inc"
};
DATA_ALIGNMENT(D_L04_001B8800, u32);

MenuTextItem D_L04_001B8840[] DATA_SECTION(D_L04_001B8840) = {
#include "data_inc/l04/D_L04_001B8840.inc"
};

MenuTextItem D_L04_001B88A0[] DATA_SECTION(D_L04_001B88A0) = {
#include "data_inc/l04/D_L04_001B88A0.inc"
};
DATA_ALIGNMENT(D_L04_001B88A0, u32);

MenuTextItem D_L04_001B88C8[] DATA_SECTION(D_L04_001B88C8) = {
#include "data_inc/l04/D_L04_001B88C8.inc"
};
DATA_ALIGNMENT(D_L04_001B88C8, u32);

MenuTextItem D_L04_001B8920[] DATA_SECTION(D_L04_001B8920) = {
#include "data_inc/l04/D_L04_001B8920.inc"
};
DATA_ALIGNMENT(D_L04_001B8920, u32);

MenuTextItem D_L04_001B8960[] DATA_SECTION(D_L04_001B8960) = {
#include "data_inc/l04/D_L04_001B8960.inc"
};
DATA_ALIGNMENT(D_L04_001B8960, u32);

MenuTextItem D_L04_001B89A0[] DATA_SECTION(D_L04_001B89A0) = {
#include "data_inc/l04/D_L04_001B89A0.inc"
};

MenuTextItem D_L04_001B89E8[] DATA_SECTION(D_L04_001B89E8) = {
#include "data_inc/l04/D_L04_001B89E8.inc"
};

MenuTextItem D_L04_001B8A30[] DATA_SECTION(D_L04_001B8A30) = {
#include "data_inc/l04/D_L04_001B8A30.inc"
};

u32 D_L04_001B8A60[] DATA_SECTION(D_L04_001B8A60) = {
#include "data_inc/l04/D_L04_001B8A60.inc"
};

MenuListScreen D_L04_001B8AF8 DATA_SECTION(D_L04_001B8AF8) = {
#include "data_inc/l04/D_L04_001B8AF8.inc"
};

MenuPage D_L04_001B8B48 DATA_SECTION(D_L04_001B8B48) = {
#include "data_inc/l04/D_L04_001B8B48.inc"
};

MenuTextItem D_L04_001B8BD0[] DATA_SECTION(D_L04_001B8BD0) = {
#include "data_inc/l04/D_L04_001B8BD0.inc"
};

MenuTextItem D_L04_001B8BE8[] DATA_SECTION(D_L04_001B8BE8) = {
#include "data_inc/l04/D_L04_001B8BE8.inc"
};

MenuTextItem D_L04_001B8C00[] DATA_SECTION(D_L04_001B8C00) = {
#include "data_inc/l04/D_L04_001B8C00.inc"
};

MenuListScreen D_L04_001B8C18 DATA_SECTION(D_L04_001B8C18) = {
#include "data_inc/l04/D_L04_001B8C18.inc"
};

MenuListScreen D_L04_001B8C68 DATA_SECTION(D_L04_001B8C68) = {
#include "data_inc/l04/D_L04_001B8C68.inc"
};

MenuListScreen D_L04_001B8CB8 DATA_SECTION(D_L04_001B8CB8) = {
#include "data_inc/l04/D_L04_001B8CB8.inc"
};

u32 D_L04_001B8D08[] DATA_SECTION(D_L04_001B8D08) = {
#include "data_inc/l04/D_L04_001B8D08.inc"
};

MenuListScreen D_L04_001B8DE8 DATA_SECTION(D_L04_001B8DE8) = {
#include "data_inc/l04/D_L04_001B8DE8.inc"
};

MenuPage D_L04_001B8E38 DATA_SECTION(D_L04_001B8E38) = {
#include "data_inc/l04/D_L04_001B8E38.inc"
};

MenuPage D_L04_001B8EC0 DATA_SECTION(D_L04_001B8EC0) = {
#include "data_inc/l04/D_L04_001B8EC0.inc"
};

MenuLabelScreen D_L04_001B8F48 DATA_SECTION(D_L04_001B8F48) = {
#include "data_inc/l04/D_L04_001B8F48.inc"
};

MenuTextItem D_L04_001B8FA0[] DATA_SECTION(D_L04_001B8FA0) = {
#include "data_inc/l04/D_L04_001B8FA0.inc"
};

MenuListScreen D_L04_001B8FE8 DATA_SECTION(D_L04_001B8FE8) = {
#include "data_inc/l04/D_L04_001B8FE8.inc"
};

MenuPage D_L04_001B9038 DATA_SECTION(D_L04_001B9038) = {
#include "data_inc/l04/D_L04_001B9038.inc"
};

MenuLabelScreen D_L04_001B90C0 DATA_SECTION(D_L04_001B90C0) = {
#include "data_inc/l04/D_L04_001B90C0.inc"
};

u32 D_L04_001B9118[] DATA_SECTION(D_L04_001B9118) = {
#include "data_inc/l04/D_L04_001B9118.inc"
};

u32 D_L04_001B9140[] DATA_SECTION(D_L04_001B9140) = {
#include "data_inc/l04/D_L04_001B9140.inc"
};

u32 D_L04_001B9180[] DATA_SECTION(D_L04_001B9180) = {
#include "data_inc/l04/D_L04_001B9180.inc"
};

MenuPage D_L04_001B9208 DATA_SECTION(D_L04_001B9208) = {
#include "data_inc/l04/D_L04_001B9208.inc"
};

MenuLabelScreen D_L04_001B9290 DATA_SECTION(D_L04_001B9290) = {
#include "data_inc/l04/D_L04_001B9290.inc"
};

u32 D_L04_001B92E8[] DATA_SECTION(D_L04_001B92E8) = {
#include "data_inc/l04/D_L04_001B92E8.inc"
};

u32 D_L04_001B9338[] DATA_SECTION(D_L04_001B9338) = {
#include "data_inc/l04/D_L04_001B9338.inc"
};

u32 D_L04_001B9368[] DATA_SECTION(D_L04_001B9368) = {
#include "data_inc/l04/D_L04_001B9368.inc"
};

MenuPage D_L04_001B9440 DATA_SECTION(D_L04_001B9440) = {
#include "data_inc/l04/D_L04_001B9440.inc"
};

u32 D_L04_001B94C8[] DATA_SECTION(D_L04_001B94C8) = {
#include "data_inc/l04/D_L04_001B94C8.inc"
};

MenuGridCell D_L04_001BA670[15] DATA_SECTION(D_L04_001BA670) = {0};
DATA_ALIGNMENT(D_L04_001BA670, u16);

int D_L04_001BA708[16] DATA_SECTION(D_L04_001BA708) = {0};

MenuGridCell D_L04_001BA748[14] DATA_SECTION(D_L04_001BA748) = {0};
DATA_ALIGNMENT(D_L04_001BA748, u32);

int D_L04_001BA7D8[14] DATA_SECTION(D_L04_001BA7D8) = {0};

int D_L04_001BA810[14] DATA_SECTION(D_L04_001BA810) = {0};

u32 D_L04_001BA848[70] DATA_SECTION(D_L04_001BA848) = {0};

int eudora_moby_killed[856] DATA_SECTION(D_L04_001BA960) = {0};

u32 eudora_checkpoint_level_state[] DATA_SECTION(D_L04_001BB6C0) = {
#include "data_inc/l04/D_L04_001BB6C0.inc"
};

float D_L04_001BE270[] DATA_SECTION(D_L04_001BE270) = {
#include "data_inc/l04/D_L04_001BE270.inc"
};

u32 D_L04_001BE8D0[] DATA_SECTION(D_L04_001BE8D0) = {
#include "data_inc/l04/D_L04_001BE8D0.inc"
};

float D_L04_001BED70[] DATA_SECTION(D_L04_001BED70) = {
#include "data_inc/l04/D_L04_001BED70.inc"
};

float D_L04_001BF3D0[] DATA_SECTION(D_L04_001BF3D0) = {
#include "data_inc/l04/D_L04_001BF3D0.inc"
};

u32 D_L04_001BF640[] DATA_SECTION(D_L04_001BF640) = {
#include "data_inc/l04/D_L04_001BF640.inc"
};

float D_L04_001BF7C0[] DATA_SECTION(D_L04_001BF7C0) = {
#include "data_inc/l04/D_L04_001BF7C0.inc"
};

float D_L04_001BFA30[] DATA_SECTION(D_L04_001BFA30) = {
#include "data_inc/l04/D_L04_001BFA30.inc"
};

u32 D_L04_001BFD40[] DATA_SECTION(D_L04_001BFD40) = {
#include "data_inc/l04/D_L04_001BFD40.inc"
};

u8 D_L04_001C0000[] DATA_SECTION(D_L04_001C0000) = {
#include "data_inc/l04/D_L04_001C0000.inc"
};

u8 D_L04_001C0003[] DATA_SECTION(D_L04_001C0003) = {
#include "data_inc/l04/D_L04_001C0003.inc"
};

u8 D_L04_001C0005[] DATA_SECTION(D_L04_001C0005) = {
#include "data_inc/l04/D_L04_001C0005.inc"
};

u8 D_L04_001C0017[] DATA_SECTION(D_L04_001C0017) = {
#include "data_inc/l04/D_L04_001C0017.inc"
};

u8 D_L04_001C001C[] DATA_SECTION(D_L04_001C001C) = {
#include "data_inc/l04/D_L04_001C001C.inc"
};

u8 D_L04_001C001F[] DATA_SECTION(D_L04_001C001F) = {
#include "data_inc/l04/D_L04_001C001F.inc"
};

u8 D_L04_001C0025[] DATA_SECTION(D_L04_001C0025) = {
#include "data_inc/l04/D_L04_001C0025.inc"
};

u32 D_L04_001C0040[] DATA_SECTION(D_L04_001C0040) = {
#include "data_inc/l04/D_L04_001C0040.inc"
};

float D_L04_001C0350[] DATA_SECTION(D_L04_001C0350) = {
#include "data_inc/l04/D_L04_001C0350.inc"
};

u32 D_L04_001C05F0[] DATA_SECTION(D_L04_001C05F0) = {
#include "data_inc/l04/D_L04_001C05F0.inc"
};

u32 D_L04_001C07D0[] DATA_SECTION(D_L04_001C07D0) = {
#include "data_inc/l04/D_L04_001C07D0.inc"
};

char D_L04_001C22CC[4] DATA_SECTION(D_L04_001C22CC) =
#include "data_inc/l04/D_L04_001C22CC.inc"
    ;

u32 D_L04_001C22D0[] DATA_SECTION(D_L04_001C22D0) = {
#include "data_inc/l04/D_L04_001C22D0.inc"
};

u32 D_L04_001C2B90[] DATA_SECTION(D_L04_001C2B90) = {
#include "data_inc/l04/D_L04_001C2B90.inc"
};

u32 D_L04_001C2C20[] DATA_SECTION(D_L04_001C2C20) = {
#include "data_inc/l04/D_L04_001C2C20.inc"
};

u32 D_L04_001C31B0[] DATA_SECTION(D_L04_001C31B0) = {
#include "data_inc/l04/D_L04_001C31B0.inc"
};

u32 D_L04_001C33B0[] DATA_SECTION(D_L04_001C33B0) = {
#include "data_inc/l04/D_L04_001C33B0.inc"
};

u32 leg_rig_gait_by_anim[] DATA_SECTION(D_L04_001CABB8) = {
#include "data_inc/l04/D_L04_001CABB8.inc"
};

u32 eudora_wind_state[] DATA_SECTION(D_L04_001CBBC0) = {
#include "data_inc/l04/D_L04_001CBBC0.inc"
};

float D_L04_001CBD60[] DATA_SECTION(D_L04_001CBD60) = {
#include "data_inc/l04/D_L04_001CBD60.inc"
};

u32 D_L04_001CC140[] DATA_SECTION(D_L04_001CC140) = {
#include "data_inc/l04/D_L04_001CC140.inc"
};

float D_L04_001CC320[] DATA_SECTION(D_L04_001CC320) = {
#include "data_inc/l04/D_L04_001CC320.inc"
};

float D_L04_001CC510[] DATA_SECTION(D_L04_001CC510) = {
#include "data_inc/l04/D_L04_001CC510.inc"
};

u32 D_L04_001CC930[] DATA_SECTION(D_L04_001CC930) = {
#include "data_inc/l04/D_L04_001CC930.inc"
};

float D_L04_001CCB30[] DATA_SECTION(D_L04_001CCB30) = {
#include "data_inc/l04/D_L04_001CCB30.inc"
};

float D_L04_001CCD40[] DATA_SECTION(D_L04_001CCD40) = {
#include "data_inc/l04/D_L04_001CCD40.inc"
};

u32 D_L04_001CD160[] DATA_SECTION(D_L04_001CD160) = {
#include "data_inc/l04/D_L04_001CD160.inc"
};

float D_L04_001CD360[] DATA_SECTION(D_L04_001CD360) = {
#include "data_inc/l04/D_L04_001CD360.inc"
};

float D_L04_001CD570[] DATA_SECTION(D_L04_001CD570) = {
#include "data_inc/l04/D_L04_001CD570.inc"
};

u32 D_L04_001CD840[] DATA_SECTION(D_L04_001CD840) = {
#include "data_inc/l04/D_L04_001CD840.inc"
};

u32 D_L04_001CDA00[] DATA_SECTION(D_L04_001CDA00) = {
#include "data_inc/l04/D_L04_001CDA00.inc"
};

u8 D_L04_001D0000 DATA_SECTION(D_L04_001D0000) = 0;

u8 D_L04_001D0001[20] DATA_SECTION(D_L04_001D0001) = {0};

u8 D_L04_001D0015[6] DATA_SECTION(D_L04_001D0015) = {0};

u8 D_L04_001D001B[2] DATA_SECTION(D_L04_001D001B) = {0};

u8 D_L04_001D001D[6] DATA_SECTION(D_L04_001D001D) = {0};

u8 D_L04_001D0023 DATA_SECTION(D_L04_001D0023) = 0;

u16 D_L04_001D0024[5] DATA_SECTION(D_L04_001D0024) = {0};

u16 D_L04_001D002E[] DATA_SECTION(D_L04_001D002E) = {
#include "data_inc/l04/D_L04_001D002E.inc"
};

u32 puff_edge_points[] DATA_SECTION(D_L04_001D2F60) = {
#include "data_inc/l04/D_L04_001D2F60.inc"
};

char D_L04_001DAC10[24] DATA_SECTION(D_L04_001DAC10) =
#include "data_inc/l04/D_L04_001DAC10.inc"
    ;

char D_L04_001DAC28[24] DATA_SECTION(D_L04_001DAC28) =
#include "data_inc/l04/D_L04_001DAC28.inc"
    ;

char D_L04_001DAC40[24] DATA_SECTION(D_L04_001DAC40) =
#include "data_inc/l04/D_L04_001DAC40.inc"
    ;

char D_L04_001DAC58[24] DATA_SECTION(D_L04_001DAC58) =
#include "data_inc/l04/D_L04_001DAC58.inc"
    ;

char D_L04_001DAC70[24] DATA_SECTION(D_L04_001DAC70) =
#include "data_inc/l04/D_L04_001DAC70.inc"
    ;

char D_L04_001DAC88[24] DATA_SECTION(D_L04_001DAC88) =
#include "data_inc/l04/D_L04_001DAC88.inc"
    ;

char D_L04_001DACA0[24] DATA_SECTION(D_L04_001DACA0) =
#include "data_inc/l04/D_L04_001DACA0.inc"
    ;

char D_L04_001DACB8[24] DATA_SECTION(D_L04_001DACB8) =
#include "data_inc/l04/D_L04_001DACB8.inc"
    ;

char D_L04_001DACD0[24] DATA_SECTION(D_L04_001DACD0) =
#include "data_inc/l04/D_L04_001DACD0.inc"
    ;

char D_L04_001DACE8[32] DATA_SECTION(D_L04_001DACE8) =
#include "data_inc/l04/D_L04_001DACE8.inc"
    ;

u32 D_L04_001DAD08[] DATA_SECTION(D_L04_001DAD08) = {
#include "data_inc/l04/D_L04_001DAD08.inc"
};

char invalid_animation_message[144] DATA_SECTION(D_L04_001DB660) =
#include "data_inc/l04/D_L04_001DB660.inc"
    ;

u32 rig_size_message[] DATA_SECTION(D_L04_001DB6F0) = {
#include "data_inc/l04/D_L04_001DB6F0.inc"
};

u32 D_L04_001DBDFC[] DATA_SECTION(D_L04_001DBDFC) = {
#include "data_inc/l04/D_L04_001DBDFC.inc"
};

u32 D_L04_001DBF78[2] DATA_SECTION(D_L04_001DBF78) = {0};

char blarg_trooper_missing_path_fields_format[96] DATA_SECTION(D_L04_001DBF80) =
#include "data_inc/l04/D_L04_001DBF80.inc"
    ;

u32 D_L04_001DC040[] DATA_SECTION(D_L04_001DC040) = {
#include "data_inc/l04/D_L04_001DC040.inc"
};

char cargo_ship_no_path_msg[] DATA_SECTION(D_L04_001DC110) =
#include "data_inc/l04/D_L04_001DC110.inc"
    ;

u32 D_L04_001DC2A8[2] DATA_SECTION(D_L04_001DC2A8) = {0};

u32 D_L04_001DC418[2] DATA_SECTION(D_L04_001DC418) = {0};

u32 D_L04_001DC588[] DATA_SECTION(D_L04_001DC588) = {
#include "data_inc/l04/D_L04_001DC588.inc"
};

u32 eudora_woodcut_bot_joints[] DATA_SECTION(D_L04_001DC750) = {
#include "data_inc/l04/D_L04_001DC750.inc"
};

float eudora_woodcut_bot_angles[] DATA_SECTION(D_L04_001DC768) = {
#include "data_inc/l04/D_L04_001DC768.inc"
};

u32 D_L04_001DC7F4[] DATA_SECTION(D_L04_001DC7F4) = {
#include "data_inc/l04/D_L04_001DC7F4.inc"
};

u32 suck_cannon_no_segment_switch_fmt[] DATA_SECTION(D_L04_001DCA60) = {
#include "data_inc/l04/D_L04_001DCA60.inc"
};
