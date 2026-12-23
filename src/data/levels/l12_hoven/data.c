/* Level 12 (Hoven), its data records
   data: 0x00166500 to 0x0020CE70
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L12_00166500[] DATA_SECTION(D_L12_00166500) = {
#include "data_inc/l12/D_L12_00166500.inc"
};

u32 l12_camera[80] DATA_SECTION(D_L12_00167180) = {0};

u32 hoven_camera_pos[6] DATA_SECTION(D_L12_001672C0) = {0};

float hoven_camera_yaw[126] DATA_SECTION(D_L12_001672D8) = {0};

u32 D_L12_001674D0[] DATA_SECTION(D_L12_001674D0) = {
#include "data_inc/l12/D_L12_001674D0.inc"
};

u32 D_L12_0016A540[] DATA_SECTION(D_L12_0016A540) = {
#include "data_inc/l12/D_L12_0016A540.inc"
};

int hoven_render_setup_packet_default[] DATA_SECTION(D_L12_0016CC80) = {
#include "data_inc/l12/D_L12_0016CC80.inc"
};

u32 hoven_cutscene_state[4] DATA_SECTION(D_L12_0016CD60) = {0};

u32 hoven_cutscene_hero_pos[] DATA_SECTION(D_L12_0016CD70) = {
#include "data_inc/l12/D_L12_0016CD70.inc"
};

u8 D_L12_00170000 DATA_SECTION(D_L12_00170000) = 0;

u8 D_L12_00170001[2] DATA_SECTION(D_L12_00170001) = {0};

u8 D_L12_00170003[4] DATA_SECTION(D_L12_00170003) = {0};

u8 D_L12_00170007[8] DATA_SECTION(D_L12_00170007) = {0};

u8 D_L12_0017000F[3] DATA_SECTION(D_L12_0017000F) = {0};

u8 D_L12_00170012[3] DATA_SECTION(D_L12_00170012) = {0};

u8 D_L12_00170015[2] DATA_SECTION(D_L12_00170015) = {0};

u8 D_L12_00170017[2] DATA_SECTION(D_L12_00170017) = {0};

u8 D_L12_00170019[9] DATA_SECTION(D_L12_00170019) = {0};

u8 D_L12_00170022[31] DATA_SECTION(D_L12_00170022) = {0};

u8 D_L12_00170041[] DATA_SECTION(D_L12_00170041) = {
#include "data_inc/l12/D_L12_00170041.inc"
};

u32 hoven_coll_hit[6] DATA_SECTION(D_L12_00174340) = {0};

u32 hoven_coll_hit_moby[2] DATA_SECTION(D_L12_00174358) = {0};

u32 hoven_coll_hit_point[4136] DATA_SECTION(D_L12_00174360) = {0};

u32 hoven_coll_sphere_moby_hits[] DATA_SECTION(D_L12_00178400) = {
#include "data_inc/l12/D_L12_00178400.inc"
};

HeroIdleFidget hoven_idle_fidgets[] DATA_SECTION(D_L12_00179D90) = {
#include "data_inc/l12/D_L12_00179D90.inc"
};

u32 hoven_item_defs[] DATA_SECTION(D_L12_00179FC0) = {
#include "data_inc/l12/D_L12_00179FC0.inc"
};

u32 hoven_hero_joint_eases[] DATA_SECTION(D_L12_0017AB80) = {
#include "data_inc/l12/D_L12_0017AB80.inc"
};

HeroAttack hoven_attack_records[] DATA_SECTION(D_L12_0017C128) = {
#include "data_inc/l12/D_L12_0017C128.inc"
};
DATA_ALIGNMENT(D_L12_0017C128, u32);

float hoven_hero_speed_steps[] DATA_SECTION(D_L12_0017C2B8) = {
#include "data_inc/l12/D_L12_0017C2B8.inc"
};

float hoven_hero_speed_steps_6[] DATA_SECTION(D_L12_0017C2D0) = {
#include "data_inc/l12/D_L12_0017C2D0.inc"
};

u32 hoven_hero_run_jump_anim_ids[] DATA_SECTION(D_L12_0017C2D8) = {
#include "data_inc/l12/D_L12_0017C2D8.inc"
};

float hoven_hero_anim_blend_curves[] DATA_SECTION(D_L12_0017C2F0) = {
#include "data_inc/l12/D_L12_0017C2F0.inc"
};

HeroVelocityKey hoven_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L12_0017C420) = {
#include "data_inc/l12/D_L12_0017C420.inc"
};
DATA_ALIGNMENT(D_L12_0017C420, u32);

HeroVelocityKey hoven_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L12_0017C460) = {
#include "data_inc/l12/D_L12_0017C460.inc"
};

u32 hoven_hero_swim_speed_by_frame[] DATA_SECTION(D_L12_0017C4C0) = {
#include "data_inc/l12/D_L12_0017C4C0.inc"
};

u32 hoven_big_head_manipulator[] DATA_SECTION(D_L12_0017C940) = {
#include "data_inc/l12/D_L12_0017C940.inc"
};

HudRingSlot D_L12_0017DFC0[] DATA_SECTION(D_L12_0017DFC0) = {
#include "data_inc/l12/D_L12_0017DFC0.inc"
};

u32 D_L12_0017E0A0[] DATA_SECTION(D_L12_0017E0A0) = {
#include "data_inc/l12/D_L12_0017E0A0.inc"
};

u8 D_L12_00180000[5] DATA_SECTION(D_L12_00180000) = {0};

u8 D_L12_00180005[3] DATA_SECTION(D_L12_00180005) = {0};

u16 D_L12_00180008[3] DATA_SECTION(D_L12_00180008) = {0};

u8 D_L12_0018000E[5] DATA_SECTION(D_L12_0018000E) = {0};

u8 D_L12_00180013[5] DATA_SECTION(D_L12_00180013) = {0};

u16 D_L12_00180018 DATA_SECTION(D_L12_00180018) = 0;

u16 D_L12_0018001A[4] DATA_SECTION(D_L12_0018001A) = {0};

u16 D_L12_00180022[11] DATA_SECTION(D_L12_00180022) = {0};

u32 D_L12_00180038[226] DATA_SECTION(D_L12_00180038) = {0};

u32 hoven_directional_lights[] DATA_SECTION(D_L12_001803C0) = {
#include "data_inc/l12/D_L12_001803C0.inc"
};

Mission D_L12_00185140[] DATA_SECTION(D_L12_00185140) = {
#include "data_inc/l12/D_L12_00185140.inc"
};

MapIcon D_L12_00185190[] DATA_SECTION(D_L12_00185190) = {
#include "data_inc/l12/D_L12_00185190.inc"
};

Mission D_L12_001851E0[] DATA_SECTION(D_L12_001851E0) = {
#include "data_inc/l12/D_L12_001851E0.inc"
};

MapIcon D_L12_001852A8[] DATA_SECTION(D_L12_001852A8) = {
#include "data_inc/l12/D_L12_001852A8.inc"
};

Mission D_L12_00185370[] DATA_SECTION(D_L12_00185370) = {
#include "data_inc/l12/D_L12_00185370.inc"
};

MapIcon D_L12_00185460[] DATA_SECTION(D_L12_00185460) = {
#include "data_inc/l12/D_L12_00185460.inc"
};

Mission D_L12_00185578[] DATA_SECTION(D_L12_00185578) = {
#include "data_inc/l12/D_L12_00185578.inc"
};

MapIcon D_L12_001856E0[] DATA_SECTION(D_L12_001856E0) = {
#include "data_inc/l12/D_L12_001856E0.inc"
};

Mission D_L12_001858E8[] DATA_SECTION(D_L12_001858E8) = {
#include "data_inc/l12/D_L12_001858E8.inc"
};

MapIcon D_L12_00185960[] DATA_SECTION(D_L12_00185960) = {
#include "data_inc/l12/D_L12_00185960.inc"
};

Mission D_L12_00185A00[] DATA_SECTION(D_L12_00185A00) = {
#include "data_inc/l12/D_L12_00185A00.inc"
};

MapIcon D_L12_00185AF0[] DATA_SECTION(D_L12_00185AF0) = {
#include "data_inc/l12/D_L12_00185AF0.inc"
};

Mission D_L12_00185C08[] DATA_SECTION(D_L12_00185C08) = {
#include "data_inc/l12/D_L12_00185C08.inc"
};

MapIcon D_L12_00185D48[] DATA_SECTION(D_L12_00185D48) = {
#include "data_inc/l12/D_L12_00185D48.inc"
};

Mission D_L12_00185E60[] DATA_SECTION(D_L12_00185E60) = {
#include "data_inc/l12/D_L12_00185E60.inc"
};

MapIcon D_L12_00185F00[] DATA_SECTION(D_L12_00185F00) = {
#include "data_inc/l12/D_L12_00185F00.inc"
};

Mission D_L12_00185FA0[] DATA_SECTION(D_L12_00185FA0) = {
#include "data_inc/l12/D_L12_00185FA0.inc"
};

MapIcon D_L12_001860E0[] DATA_SECTION(D_L12_001860E0) = {
#include "data_inc/l12/D_L12_001860E0.inc"
};

Mission D_L12_00186248[] DATA_SECTION(D_L12_00186248) = {
#include "data_inc/l12/D_L12_00186248.inc"
};

MapIcon D_L12_00186298[] DATA_SECTION(D_L12_00186298) = {
#include "data_inc/l12/D_L12_00186298.inc"
};

Mission D_L12_00186310[] DATA_SECTION(D_L12_00186310) = {
#include "data_inc/l12/D_L12_00186310.inc"
};

MapIcon D_L12_001864A0[] DATA_SECTION(D_L12_001864A0) = {
#include "data_inc/l12/D_L12_001864A0.inc"
};

Mission D_L12_001865E0[] DATA_SECTION(D_L12_001865E0) = {
#include "data_inc/l12/D_L12_001865E0.inc"
};

MapIcon D_L12_00186748[] DATA_SECTION(D_L12_00186748) = {
#include "data_inc/l12/D_L12_00186748.inc"
};

Mission D_L12_001868D8[] DATA_SECTION(D_L12_001868D8) = {
#include "data_inc/l12/D_L12_001868D8.inc"
};

MapIcon D_L12_001869C8[] DATA_SECTION(D_L12_001869C8) = {
#include "data_inc/l12/D_L12_001869C8.inc"
};

Mission D_L12_00186AB8[] DATA_SECTION(D_L12_00186AB8) = {
#include "data_inc/l12/D_L12_00186AB8.inc"
};

MapIcon D_L12_00186B30[] DATA_SECTION(D_L12_00186B30) = {
#include "data_inc/l12/D_L12_00186B30.inc"
};

Mission D_L12_00186BD0[] DATA_SECTION(D_L12_00186BD0) = {
#include "data_inc/l12/D_L12_00186BD0.inc"
};

MapIcon D_L12_00186D10[] DATA_SECTION(D_L12_00186D10) = {
#include "data_inc/l12/D_L12_00186D10.inc"
};

Mission D_L12_00186E28[] DATA_SECTION(D_L12_00186E28) = {
#include "data_inc/l12/D_L12_00186E28.inc"
};

MapIcon D_L12_00186F40[] DATA_SECTION(D_L12_00186F40) = {
#include "data_inc/l12/D_L12_00186F40.inc"
};

Mission D_L12_00187030[] DATA_SECTION(D_L12_00187030) = {
#include "data_inc/l12/D_L12_00187030.inc"
};

MapIcon D_L12_00187148[] DATA_SECTION(D_L12_00187148) = {
#include "data_inc/l12/D_L12_00187148.inc"
};

Mission D_L12_00187210[] DATA_SECTION(D_L12_00187210) = {
#include "data_inc/l12/D_L12_00187210.inc"
};

MapIcon D_L12_00187288[] DATA_SECTION(D_L12_00187288) = {
#include "data_inc/l12/D_L12_00187288.inc"
};

Mission D_L12_00187328[] DATA_SECTION(D_L12_00187328) = {
#include "data_inc/l12/D_L12_00187328.inc"
};

u32 D_L12_00187378[] DATA_SECTION(D_L12_00187378) = {
#include "data_inc/l12/D_L12_00187378.inc"
};

u16 D_L12_00190000 DATA_SECTION(D_L12_00190000) = 0;

u8 D_L12_00190002[3] DATA_SECTION(D_L12_00190002) = {0};

u8 D_L12_00190005 DATA_SECTION(D_L12_00190005) = 0;

u8 D_L12_00190006[7] DATA_SECTION(D_L12_00190006) = {0};

u8 D_L12_0019000D[7] DATA_SECTION(D_L12_0019000D) = {0};

u8 D_L12_00190014[3] DATA_SECTION(D_L12_00190014) = {0};

u8 D_L12_00190017[2] DATA_SECTION(D_L12_00190017) = {0};

u8 D_L12_00190019[8] DATA_SECTION(D_L12_00190019) = {0};

u8 D_L12_00190021[15] DATA_SECTION(D_L12_00190021) = {0};

u8 D_L12_00190030[9] DATA_SECTION(D_L12_00190030) = {0};

u8 D_L12_00190039[65479] DATA_SECTION(D_L12_00190039) = {0};

u16 D_L12_001A0000[3] DATA_SECTION(D_L12_001A0000) = {0};

u8 D_L12_001A0006[3] DATA_SECTION(D_L12_001A0006) = {0};

u8 D_L12_001A0009[8] DATA_SECTION(D_L12_001A0009) = {0};

u8 D_L12_001A0011[9] DATA_SECTION(D_L12_001A0011) = {0};

u16 D_L12_001A001A DATA_SECTION(D_L12_001A001A) = 0;

u32 D_L12_001A001C[2] DATA_SECTION(D_L12_001A001C) = {0};

u8 D_L12_001A0024 DATA_SECTION(D_L12_001A0024) = 0;

u8 D_L12_001A0025[10] DATA_SECTION(D_L12_001A0025) = {0};

u8 D_L12_001A002F[65489] DATA_SECTION(D_L12_001A002F) = {0};

u16 D_L12_001B0000 DATA_SECTION(D_L12_001B0000) = 0;

u8 D_L12_001B0002[5] DATA_SECTION(D_L12_001B0002) = {0};

u8 D_L12_001B0007[4] DATA_SECTION(D_L12_001B0007) = {0};

u8 D_L12_001B000B[14] DATA_SECTION(D_L12_001B000B) = {0};

u8 D_L12_001B0019[2] DATA_SECTION(D_L12_001B0019) = {0};

u8 D_L12_001B001B[5] DATA_SECTION(D_L12_001B001B) = {0};

u16 D_L12_001B0020[3] DATA_SECTION(D_L12_001B0020) = {0};

u16 D_L12_001B0026[] DATA_SECTION(D_L12_001B0026) = {
#include "data_inc/l12/D_L12_001B0026.inc"
};

u32 hoven_paths[240] DATA_SECTION(D_L12_001B0C30) = {0};

DialogStep D_L12_001B0FF0[] DATA_SECTION(D_L12_001B0FF0) = {
#include "data_inc/l12/D_L12_001B0FF0.inc"
};
DATA_ALIGNMENT(D_L12_001B0FF0, u32);

DialogStep D_L12_001B1080[] DATA_SECTION(D_L12_001B1080) = {
#include "data_inc/l12/D_L12_001B1080.inc"
};
DATA_ALIGNMENT(D_L12_001B1080, u32);

DialogStep D_L12_001B1110[] DATA_SECTION(D_L12_001B1110) = {
#include "data_inc/l12/D_L12_001B1110.inc"
};
DATA_ALIGNMENT(D_L12_001B1110, u32);

DialogStep D_L12_001B1168[] DATA_SECTION(D_L12_001B1168) = {
#include "data_inc/l12/D_L12_001B1168.inc"
};
DATA_ALIGNMENT(D_L12_001B1168, u32);

DialogStep D_L12_001B11C0[] DATA_SECTION(D_L12_001B11C0) = {
#include "data_inc/l12/D_L12_001B11C0.inc"
};
DATA_ALIGNMENT(D_L12_001B11C0, u32);

DialogStep D_L12_001B1218[] DATA_SECTION(D_L12_001B1218) = {
#include "data_inc/l12/D_L12_001B1218.inc"
};
DATA_ALIGNMENT(D_L12_001B1218, u32);

DialogStep D_L12_001B1270[] DATA_SECTION(D_L12_001B1270) = {
#include "data_inc/l12/D_L12_001B1270.inc"
};

DialogStep D_L12_001B12E0[] DATA_SECTION(D_L12_001B12E0) = {
#include "data_inc/l12/D_L12_001B12E0.inc"
};

DialogStep D_L12_001B1350[] DATA_SECTION(D_L12_001B1350) = {
#include "data_inc/l12/D_L12_001B1350.inc"
};
DATA_ALIGNMENT(D_L12_001B1350, u32);

DialogStep D_L12_001B13E0[] DATA_SECTION(D_L12_001B13E0) = {
#include "data_inc/l12/D_L12_001B13E0.inc"
};

DialogStep D_L12_001B1488[] DATA_SECTION(D_L12_001B1488) = {
#include "data_inc/l12/D_L12_001B1488.inc"
};
DATA_ALIGNMENT(D_L12_001B1488, u32);

DialogStep D_L12_001B1518[] DATA_SECTION(D_L12_001B1518) = {
#include "data_inc/l12/D_L12_001B1518.inc"
};
DATA_ALIGNMENT(D_L12_001B1518, u32);

DialogStep D_L12_001B1570[] DATA_SECTION(D_L12_001B1570) = {
#include "data_inc/l12/D_L12_001B1570.inc"
};

DialogStep D_L12_001B15E0[] DATA_SECTION(D_L12_001B15E0) = {
#include "data_inc/l12/D_L12_001B15E0.inc"
};
DATA_ALIGNMENT(D_L12_001B15E0, u32);

DialogStep D_L12_001B1670[] DATA_SECTION(D_L12_001B1670) = {
#include "data_inc/l12/D_L12_001B1670.inc"
};
DATA_ALIGNMENT(D_L12_001B1670, u32);

DialogStep D_L12_001B1700[] DATA_SECTION(D_L12_001B1700) = {
#include "data_inc/l12/D_L12_001B1700.inc"
};
DATA_ALIGNMENT(D_L12_001B1700, u32);

DialogStep D_L12_001B1758[] DATA_SECTION(D_L12_001B1758) = {
#include "data_inc/l12/D_L12_001B1758.inc"
};
DATA_ALIGNMENT(D_L12_001B1758, u32);

DialogStep D_L12_001B17B0[] DATA_SECTION(D_L12_001B17B0) = {
#include "data_inc/l12/D_L12_001B17B0.inc"
};
DATA_ALIGNMENT(D_L12_001B17B0, u32);

DialogStep D_L12_001B1808[] DATA_SECTION(D_L12_001B1808) = {
#include "data_inc/l12/D_L12_001B1808.inc"
};
DATA_ALIGNMENT(D_L12_001B1808, u32);

DialogStep D_L12_001B1860 DATA_SECTION(D_L12_001B1860) = {
#include "data_inc/l12/D_L12_001B1860.inc"
};
DATA_ALIGNMENT(D_L12_001B1860, u32);

DialogStep D_L12_001B1880[] DATA_SECTION(D_L12_001B1880) = {
#include "data_inc/l12/D_L12_001B1880.inc"
};
DATA_ALIGNMENT(D_L12_001B1880, u32);

DialogStep D_L12_001B1910[] DATA_SECTION(D_L12_001B1910) = {
#include "data_inc/l12/D_L12_001B1910.inc"
};
DATA_ALIGNMENT(D_L12_001B1910, u32);

DialogStep D_L12_001B19A0[] DATA_SECTION(D_L12_001B19A0) = {
#include "data_inc/l12/D_L12_001B19A0.inc"
};

DialogStep D_L12_001B19D8 DATA_SECTION(D_L12_001B19D8) = {
#include "data_inc/l12/D_L12_001B19D8.inc"
};
DATA_ALIGNMENT(D_L12_001B19D8, u32);

DialogStep D_L12_001B19F8[] DATA_SECTION(D_L12_001B19F8) = {
#include "data_inc/l12/D_L12_001B19F8.inc"
};
DATA_ALIGNMENT(D_L12_001B19F8, u32);

DialogStep D_L12_001B1A88[] DATA_SECTION(D_L12_001B1A88) = {
#include "data_inc/l12/D_L12_001B1A88.inc"
};
DATA_ALIGNMENT(D_L12_001B1A88, u32);

DialogStep D_L12_001B1AE0[] DATA_SECTION(D_L12_001B1AE0) = {
#include "data_inc/l12/D_L12_001B1AE0.inc"
};
DATA_ALIGNMENT(D_L12_001B1AE0, u32);

DialogStep D_L12_001B1B38[] DATA_SECTION(D_L12_001B1B38) = {
#include "data_inc/l12/D_L12_001B1B38.inc"
};
DATA_ALIGNMENT(D_L12_001B1B38, u32);

DialogStep D_L12_001B1B90[] DATA_SECTION(D_L12_001B1B90) = {
#include "data_inc/l12/D_L12_001B1B90.inc"
};
DATA_ALIGNMENT(D_L12_001B1B90, u32);

DialogStep D_L12_001B1BE8[] DATA_SECTION(D_L12_001B1BE8) = {
#include "data_inc/l12/D_L12_001B1BE8.inc"
};
DATA_ALIGNMENT(D_L12_001B1BE8, u32);

DialogStep D_L12_001B1C40[] DATA_SECTION(D_L12_001B1C40) = {
#include "data_inc/l12/D_L12_001B1C40.inc"
};
DATA_ALIGNMENT(D_L12_001B1C40, u32);

DialogStep D_L12_001B1C98[] DATA_SECTION(D_L12_001B1C98) = {
#include "data_inc/l12/D_L12_001B1C98.inc"
};
DATA_ALIGNMENT(D_L12_001B1C98, u32);

DialogStep D_L12_001B1CF0[] DATA_SECTION(D_L12_001B1CF0) = {
#include "data_inc/l12/D_L12_001B1CF0.inc"
};
DATA_ALIGNMENT(D_L12_001B1CF0, u32);

DialogStep D_L12_001B1D48[] DATA_SECTION(D_L12_001B1D48) = {
#include "data_inc/l12/D_L12_001B1D48.inc"
};
DATA_ALIGNMENT(D_L12_001B1D48, u32);

u32 D_L12_001B1DA0[] DATA_SECTION(D_L12_001B1DA0) = {
#include "data_inc/l12/D_L12_001B1DA0.inc"
};

u32 D_L12_001B2B78[] DATA_SECTION(D_L12_001B2B78) = {
#include "data_inc/l12/D_L12_001B2B78.inc"
};

MenuTextItem D_L12_001B2BF8[] DATA_SECTION(D_L12_001B2BF8) = {
#include "data_inc/l12/D_L12_001B2BF8.inc"
};
DATA_ALIGNMENT(D_L12_001B2BF8, u32);

MenuListScreen D_L12_001B2C20 DATA_SECTION(D_L12_001B2C20) = {
#include "data_inc/l12/D_L12_001B2C20.inc"
};

char D_L12_001B2C70[24] DATA_SECTION(D_L12_001B2C70) =
#include "data_inc/l12/D_L12_001B2C70.inc"
    ;

MenuTextItem D_L12_001B2C88[] DATA_SECTION(D_L12_001B2C88) = {
#include "data_inc/l12/D_L12_001B2C88.inc"
};

MenuListScreen D_L12_001B2CB8 DATA_SECTION(D_L12_001B2CB8) = {
#include "data_inc/l12/D_L12_001B2CB8.inc"
};

MenuPage D_L12_001B2D08 DATA_SECTION(D_L12_001B2D08) = {
#include "data_inc/l12/D_L12_001B2D08.inc"
};

MenuTextItem D_L12_001B2D90[] DATA_SECTION(D_L12_001B2D90) = {
#include "data_inc/l12/D_L12_001B2D90.inc"
};

MenuTextItem D_L12_001B2DA8[] DATA_SECTION(D_L12_001B2DA8) = {
#include "data_inc/l12/D_L12_001B2DA8.inc"
};

MenuTextItem D_L12_001B2DC0[] DATA_SECTION(D_L12_001B2DC0) = {
#include "data_inc/l12/D_L12_001B2DC0.inc"
};

MenuTextItem D_L12_001B2DD8[] DATA_SECTION(D_L12_001B2DD8) = {
#include "data_inc/l12/D_L12_001B2DD8.inc"
};

MenuTextItem D_L12_001B2DF0[] DATA_SECTION(D_L12_001B2DF0) = {
#include "data_inc/l12/D_L12_001B2DF0.inc"
};

MenuTextItem D_L12_001B2E08[] DATA_SECTION(D_L12_001B2E08) = {
#include "data_inc/l12/D_L12_001B2E08.inc"
};

MenuTextItem D_L12_001B2E20[] DATA_SECTION(D_L12_001B2E20) = {
#include "data_inc/l12/D_L12_001B2E20.inc"
};

MenuListScreen D_L12_001B2E38 DATA_SECTION(D_L12_001B2E38) = {
#include "data_inc/l12/D_L12_001B2E38.inc"
};

MenuListScreen D_L12_001B2E88 DATA_SECTION(D_L12_001B2E88) = {
#include "data_inc/l12/D_L12_001B2E88.inc"
};

MenuListScreen D_L12_001B2ED8 DATA_SECTION(D_L12_001B2ED8) = {
#include "data_inc/l12/D_L12_001B2ED8.inc"
};

MenuListScreen D_L12_001B2F28 DATA_SECTION(D_L12_001B2F28) = {
#include "data_inc/l12/D_L12_001B2F28.inc"
};

MenuListScreen D_L12_001B2F78 DATA_SECTION(D_L12_001B2F78) = {
#include "data_inc/l12/D_L12_001B2F78.inc"
};

MenuListScreen D_L12_001B2FC8 DATA_SECTION(D_L12_001B2FC8) = {
#include "data_inc/l12/D_L12_001B2FC8.inc"
};

MenuListScreen D_L12_001B3018 DATA_SECTION(D_L12_001B3018) = {
#include "data_inc/l12/D_L12_001B3018.inc"
};

MenuPage D_L12_001B3068 DATA_SECTION(D_L12_001B3068) = {
#include "data_inc/l12/D_L12_001B3068.inc"
};

MenuLabelScreen D_L12_001B30F0 DATA_SECTION(D_L12_001B30F0) = {
#include "data_inc/l12/D_L12_001B30F0.inc"
};

MenuLabelScreen D_L12_001B3148 DATA_SECTION(D_L12_001B3148) = {
#include "data_inc/l12/D_L12_001B3148.inc"
};

MenuLabelScreen D_L12_001B31A0 DATA_SECTION(D_L12_001B31A0) = {
#include "data_inc/l12/D_L12_001B31A0.inc"
};

MenuLabelScreen D_L12_001B31F8 DATA_SECTION(D_L12_001B31F8) = {
#include "data_inc/l12/D_L12_001B31F8.inc"
};

MenuLabelScreen D_L12_001B3250 DATA_SECTION(D_L12_001B3250) = {
#include "data_inc/l12/D_L12_001B3250.inc"
};

MenuLabelScreen D_L12_001B32A8 DATA_SECTION(D_L12_001B32A8) = {
#include "data_inc/l12/D_L12_001B32A8.inc"
};

u32 D_L12_001B3300[] DATA_SECTION(D_L12_001B3300) = {
#include "data_inc/l12/D_L12_001B3300.inc"
};

u32 D_L12_001B3368[] DATA_SECTION(D_L12_001B3368) = {
#include "data_inc/l12/D_L12_001B3368.inc"
};

u32 D_L12_001B33D0[] DATA_SECTION(D_L12_001B33D0) = {
#include "data_inc/l12/D_L12_001B33D0.inc"
};

u32 D_L12_001B3438[] DATA_SECTION(D_L12_001B3438) = {
#include "data_inc/l12/D_L12_001B3438.inc"
};

MenuGridCell D_L12_001B34A0[] DATA_SECTION(D_L12_001B34A0) = {
#include "data_inc/l12/D_L12_001B34A0.inc"
};
DATA_ALIGNMENT(D_L12_001B34A0, u32);

MenuGridCell D_L12_001B34E0[] DATA_SECTION(D_L12_001B34E0) = {
#include "data_inc/l12/D_L12_001B34E0.inc"
};
DATA_ALIGNMENT(D_L12_001B34E0, u16);

MenuGridCell D_L12_001B3500[] DATA_SECTION(D_L12_001B3500) = {
#include "data_inc/l12/D_L12_001B3500.inc"
};
DATA_ALIGNMENT(D_L12_001B3500, u16);

MenuGridCell D_L12_001B3520[] DATA_SECTION(D_L12_001B3520) = {
#include "data_inc/l12/D_L12_001B3520.inc"
};
DATA_ALIGNMENT(D_L12_001B3520, u32);

MenuPage D_L12_001B3538 DATA_SECTION(D_L12_001B3538) = {
#include "data_inc/l12/D_L12_001B3538.inc"
};

MenuLabelScreen D_L12_001B35C0 DATA_SECTION(D_L12_001B35C0) = {
#include "data_inc/l12/D_L12_001B35C0.inc"
};

u32 D_L12_001B3618[] DATA_SECTION(D_L12_001B3618) = {
#include "data_inc/l12/D_L12_001B3618.inc"
};

u32 D_L12_001B36D8[] DATA_SECTION(D_L12_001B36D8) = {
#include "data_inc/l12/D_L12_001B36D8.inc"
};

u32 D_L12_001B3800[] DATA_SECTION(D_L12_001B3800) = {
#include "data_inc/l12/D_L12_001B3800.inc"
};

u32 D_L12_001B38C0[] DATA_SECTION(D_L12_001B38C0) = {
#include "data_inc/l12/D_L12_001B38C0.inc"
};

MenuTextItem D_L12_001B3928[] DATA_SECTION(D_L12_001B3928) = {
#include "data_inc/l12/D_L12_001B3928.inc"
};
DATA_ALIGNMENT(D_L12_001B3928, u32);

MenuListScreen D_L12_001B3950 DATA_SECTION(D_L12_001B3950) = {
#include "data_inc/l12/D_L12_001B3950.inc"
};

MenuGridCell D_L12_001B39A0[] DATA_SECTION(D_L12_001B39A0) = {
#include "data_inc/l12/D_L12_001B39A0.inc"
};
DATA_ALIGNMENT(D_L12_001B39A0, u16);

MenuPage D_L12_001B3A38 DATA_SECTION(D_L12_001B3A38) = {
#include "data_inc/l12/D_L12_001B3A38.inc"
};

MenuLabelScreen D_L12_001B3AC0 DATA_SECTION(D_L12_001B3AC0) = {
#include "data_inc/l12/D_L12_001B3AC0.inc"
};

u32 D_L12_001B3B18[] DATA_SECTION(D_L12_001B3B18) = {
#include "data_inc/l12/D_L12_001B3B18.inc"
};

u32 D_L12_001B3B80[] DATA_SECTION(D_L12_001B3B80) = {
#include "data_inc/l12/D_L12_001B3B80.inc"
};

u32 D_L12_001B3BE8[] DATA_SECTION(D_L12_001B3BE8) = {
#include "data_inc/l12/D_L12_001B3BE8.inc"
};

MenuPage D_L12_001B3C98 DATA_SECTION(D_L12_001B3C98) = {
#include "data_inc/l12/D_L12_001B3C98.inc"
};

MenuLabelScreen D_L12_001B3D20 DATA_SECTION(D_L12_001B3D20) = {
#include "data_inc/l12/D_L12_001B3D20.inc"
};

MenuLabelScreen D_L12_001B3D78 DATA_SECTION(D_L12_001B3D78) = {
#include "data_inc/l12/D_L12_001B3D78.inc"
};

u32 D_L12_001B3DD0[] DATA_SECTION(D_L12_001B3DD0) = {
#include "data_inc/l12/D_L12_001B3DD0.inc"
};

u32 D_L12_001B3E38[] DATA_SECTION(D_L12_001B3E38) = {
#include "data_inc/l12/D_L12_001B3E38.inc"
};

u32 D_L12_001B3EA0[] DATA_SECTION(D_L12_001B3EA0) = {
#include "data_inc/l12/D_L12_001B3EA0.inc"
};

MenuStreamScreen D_L12_001B3F80 DATA_SECTION(D_L12_001B3F80) = {
#include "data_inc/l12/D_L12_001B3F80.inc"
};

MenuLabelScreen D_L12_001B3FE8 DATA_SECTION(D_L12_001B3FE8) = {
#include "data_inc/l12/D_L12_001B3FE8.inc"
};

u32 D_L12_001B4040[] DATA_SECTION(D_L12_001B4040) = {
#include "data_inc/l12/D_L12_001B4040.inc"
};

MenuLabelScreen D_L12_001B40C0 DATA_SECTION(D_L12_001B40C0) = {
#include "data_inc/l12/D_L12_001B40C0.inc"
};

MenuPage D_L12_001B4118 DATA_SECTION(D_L12_001B4118) = {
#include "data_inc/l12/D_L12_001B4118.inc"
};

MenuStreamScreen D_L12_001B41A0 DATA_SECTION(D_L12_001B41A0) = {
#include "data_inc/l12/D_L12_001B41A0.inc"
};

MenuLabelScreen D_L12_001B4208 DATA_SECTION(D_L12_001B4208) = {
#include "data_inc/l12/D_L12_001B4208.inc"
};

MenuTextItem D_L12_001B4260[] DATA_SECTION(D_L12_001B4260) = {
#include "data_inc/l12/D_L12_001B4260.inc"
};

u32 D_L12_001B42A8[] DATA_SECTION(D_L12_001B42A8) = {
#include "data_inc/l12/D_L12_001B42A8.inc"
};

MenuLabelScreen D_L12_001B42C0 DATA_SECTION(D_L12_001B42C0) = {
#include "data_inc/l12/D_L12_001B42C0.inc"
};

MenuListScreen D_L12_001B4318 DATA_SECTION(D_L12_001B4318) = {
#include "data_inc/l12/D_L12_001B4318.inc"
};

MenuTextItem D_L12_001B4368[] DATA_SECTION(D_L12_001B4368) = {
#include "data_inc/l12/D_L12_001B4368.inc"
};
DATA_ALIGNMENT(D_L12_001B4368, u32);

MenuListScreen D_L12_001B4390 DATA_SECTION(D_L12_001B4390) = {
#include "data_inc/l12/D_L12_001B4390.inc"
};

MenuPage D_L12_001B43E0 DATA_SECTION(D_L12_001B43E0) = {
#include "data_inc/l12/D_L12_001B43E0.inc"
};

MenuLabelScreen D_L12_001B4468 DATA_SECTION(D_L12_001B4468) = {
#include "data_inc/l12/D_L12_001B4468.inc"
};

MenuTextItem D_L12_001B44C0[] DATA_SECTION(D_L12_001B44C0) = {
#include "data_inc/l12/D_L12_001B44C0.inc"
};
DATA_ALIGNMENT(D_L12_001B44C0, u32);

MenuListScreen D_L12_001B4BD8 DATA_SECTION(D_L12_001B4BD8) = {
#include "data_inc/l12/D_L12_001B4BD8.inc"
};

MenuLabelScreen D_L12_001B4C28 DATA_SECTION(D_L12_001B4C28) = {
#include "data_inc/l12/D_L12_001B4C28.inc"
};

MenuPage D_L12_001B4C80 DATA_SECTION(D_L12_001B4C80) = {
#include "data_inc/l12/D_L12_001B4C80.inc"
};

MenuLabelScreen D_L12_001B4D08 DATA_SECTION(D_L12_001B4D08) = {
#include "data_inc/l12/D_L12_001B4D08.inc"
};

u32 D_L12_001B4D60[] DATA_SECTION(D_L12_001B4D60) = {
#include "data_inc/l12/D_L12_001B4D60.inc"
};

MenuPage D_L12_001B4DC8 DATA_SECTION(D_L12_001B4DC8) = {
#include "data_inc/l12/D_L12_001B4DC8.inc"
};

MenuLabelScreen D_L12_001B4E50 DATA_SECTION(D_L12_001B4E50) = {
#include "data_inc/l12/D_L12_001B4E50.inc"
};

u32 D_L12_001B4EA8[] DATA_SECTION(D_L12_001B4EA8) = {
#include "data_inc/l12/D_L12_001B4EA8.inc"
};

MenuListScreen D_L12_001B4FC0 DATA_SECTION(D_L12_001B4FC0) = {
#include "data_inc/l12/D_L12_001B4FC0.inc"
};

MenuStreamScreen D_L12_001B5010 DATA_SECTION(D_L12_001B5010) = {
#include "data_inc/l12/D_L12_001B5010.inc"
};

MenuLabelScreen D_L12_001B5078 DATA_SECTION(D_L12_001B5078) = {
#include "data_inc/l12/D_L12_001B5078.inc"
};

MenuPage D_L12_001B50D0 DATA_SECTION(D_L12_001B50D0) = {
#include "data_inc/l12/D_L12_001B50D0.inc"
};

MenuLabelScreen D_L12_001B5158 DATA_SECTION(D_L12_001B5158) = {
#include "data_inc/l12/D_L12_001B5158.inc"
};

MenuStreamScreen D_L12_001B51B0 DATA_SECTION(D_L12_001B51B0) = {
#include "data_inc/l12/D_L12_001B51B0.inc"
};

MenuTextItem D_L12_001B5218[] DATA_SECTION(D_L12_001B5218) = {
#include "data_inc/l12/D_L12_001B5218.inc"
};

MenuListScreen D_L12_001B5278 DATA_SECTION(D_L12_001B5278) = {
#include "data_inc/l12/D_L12_001B5278.inc"
};

u32 D_L12_001B52C8[] DATA_SECTION(D_L12_001B52C8) = {
#include "data_inc/l12/D_L12_001B52C8.inc"
};

MenuLabelScreen D_L12_001B52E8 DATA_SECTION(D_L12_001B52E8) = {
#include "data_inc/l12/D_L12_001B52E8.inc"
};

MenuPage D_L12_001B5340 DATA_SECTION(D_L12_001B5340) = {
#include "data_inc/l12/D_L12_001B5340.inc"
};

MenuLabelScreen D_L12_001B53C8 DATA_SECTION(D_L12_001B53C8) = {
#include "data_inc/l12/D_L12_001B53C8.inc"
};

u32 D_L12_001B5420[] DATA_SECTION(D_L12_001B5420) = {
#include "data_inc/l12/D_L12_001B5420.inc"
};

u32 D_L12_001B5460[] DATA_SECTION(D_L12_001B5460) = {
#include "data_inc/l12/D_L12_001B5460.inc"
};

MenuPage D_L12_001B54A0 DATA_SECTION(D_L12_001B54A0) = {
#include "data_inc/l12/D_L12_001B54A0.inc"
};

MenuLabelScreen D_L12_001B5528 DATA_SECTION(D_L12_001B5528) = {
#include "data_inc/l12/D_L12_001B5528.inc"
};

u32 D_L12_001B5580[] DATA_SECTION(D_L12_001B5580) = {
#include "data_inc/l12/D_L12_001B5580.inc"
};

MenuStreamScreen D_L12_001B55E8 DATA_SECTION(D_L12_001B55E8) = {
#include "data_inc/l12/D_L12_001B55E8.inc"
};

MenuLabelScreen D_L12_001B5650 DATA_SECTION(D_L12_001B5650) = {
#include "data_inc/l12/D_L12_001B5650.inc"
};

u32 D_L12_001B56A8[] DATA_SECTION(D_L12_001B56A8) = {
#include "data_inc/l12/D_L12_001B56A8.inc"
};

u32 D_L12_001B5768[] DATA_SECTION(D_L12_001B5768) = {
#include "data_inc/l12/D_L12_001B5768.inc"
};

MenuPage D_L12_001B5828 DATA_SECTION(D_L12_001B5828) = {
#include "data_inc/l12/D_L12_001B5828.inc"
};

MenuLabelScreen D_L12_001B58B0 DATA_SECTION(D_L12_001B58B0) = {
#include "data_inc/l12/D_L12_001B58B0.inc"
};

u32 D_L12_001B5908[] DATA_SECTION(D_L12_001B5908) = {
#include "data_inc/l12/D_L12_001B5908.inc"
};

MenuStreamScreen D_L12_001B5970 DATA_SECTION(D_L12_001B5970) = {
#include "data_inc/l12/D_L12_001B5970.inc"
};

MenuLabelScreen D_L12_001B59D8 DATA_SECTION(D_L12_001B59D8) = {
#include "data_inc/l12/D_L12_001B59D8.inc"
};

MenuLabelScreen D_L12_001B5A30 DATA_SECTION(D_L12_001B5A30) = {
#include "data_inc/l12/D_L12_001B5A30.inc"
};

MenuPage D_L12_001B5A88 DATA_SECTION(D_L12_001B5A88) = {
#include "data_inc/l12/D_L12_001B5A88.inc"
};

MenuLabelScreen D_L12_001B5B10 DATA_SECTION(D_L12_001B5B10) = {
#include "data_inc/l12/D_L12_001B5B10.inc"
};

MenuTextItem D_L12_001B5B68[] DATA_SECTION(D_L12_001B5B68) = {
#include "data_inc/l12/D_L12_001B5B68.inc"
};
DATA_ALIGNMENT(D_L12_001B5B68, u32);

u32 D_L12_001B5B90[] DATA_SECTION(D_L12_001B5B90) = {
#include "data_inc/l12/D_L12_001B5B90.inc"
};

MenuLabelScreen D_L12_001B5C58 DATA_SECTION(D_L12_001B5C58) = {
#include "data_inc/l12/D_L12_001B5C58.inc"
};

u32 D_L12_001B5CB0[] DATA_SECTION(D_L12_001B5CB0) = {
#include "data_inc/l12/D_L12_001B5CB0.inc"
};

u32 D_L12_001B5CD8[] DATA_SECTION(D_L12_001B5CD8) = {
#include "data_inc/l12/D_L12_001B5CD8.inc"
};

MenuPage D_L12_001B5D18 DATA_SECTION(D_L12_001B5D18) = {
#include "data_inc/l12/D_L12_001B5D18.inc"
};

MenuLabelScreen D_L12_001B5DA0 DATA_SECTION(D_L12_001B5DA0) = {
#include "data_inc/l12/D_L12_001B5DA0.inc"
};

u32 D_L12_001B5DF8[] DATA_SECTION(D_L12_001B5DF8) = {
#include "data_inc/l12/D_L12_001B5DF8.inc"
};

MenuPage D_L12_001B5E48 DATA_SECTION(D_L12_001B5E48) = {
#include "data_inc/l12/D_L12_001B5E48.inc"
};

u32 D_L12_001B5ED0[] DATA_SECTION(D_L12_001B5ED0) = {
#include "data_inc/l12/D_L12_001B5ED0.inc"
};

MenuLabelScreen D_L12_001B5F58 DATA_SECTION(D_L12_001B5F58) = {
#include "data_inc/l12/D_L12_001B5F58.inc"
};

MenuLabelScreen D_L12_001B5FB0 DATA_SECTION(D_L12_001B5FB0) = {
#include "data_inc/l12/D_L12_001B5FB0.inc"
};

u32 D_L12_001B6008[] DATA_SECTION(D_L12_001B6008) = {
#include "data_inc/l12/D_L12_001B6008.inc"
};

u32 D_L12_001B6060[] DATA_SECTION(D_L12_001B6060) = {
#include "data_inc/l12/D_L12_001B6060.inc"
};

u32 D_L12_001B60B0[] DATA_SECTION(D_L12_001B60B0) = {
#include "data_inc/l12/D_L12_001B60B0.inc"
};

MenuTextItem D_L12_001B6100[] DATA_SECTION(D_L12_001B6100) = {
#include "data_inc/l12/D_L12_001B6100.inc"
};
DATA_ALIGNMENT(D_L12_001B6100, u32);

MenuListScreen D_L12_001B6128 DATA_SECTION(D_L12_001B6128) = {
#include "data_inc/l12/D_L12_001B6128.inc"
};

MenuStreamScreen D_L12_001B6178 DATA_SECTION(D_L12_001B6178) = {
#include "data_inc/l12/D_L12_001B6178.inc"
};

MenuPage D_L12_001B61E0 DATA_SECTION(D_L12_001B61E0) = {
#include "data_inc/l12/D_L12_001B61E0.inc"
};

MenuLabelScreen D_L12_001B6268 DATA_SECTION(D_L12_001B6268) = {
#include "data_inc/l12/D_L12_001B6268.inc"
};

u32 D_L12_001B62C0[] DATA_SECTION(D_L12_001B62C0) = {
#include "data_inc/l12/D_L12_001B62C0.inc"
};

u32 D_L12_001B6320[] DATA_SECTION(D_L12_001B6320) = {
#include "data_inc/l12/D_L12_001B6320.inc"
};

MenuPage D_L12_001B6360 DATA_SECTION(D_L12_001B6360) = {
#include "data_inc/l12/D_L12_001B6360.inc"
};

u32 D_L12_001B63E8[] DATA_SECTION(D_L12_001B63E8) = {
#include "data_inc/l12/D_L12_001B63E8.inc"
};

MenuPage D_L12_001B6438 DATA_SECTION(D_L12_001B6438) = {
#include "data_inc/l12/D_L12_001B6438.inc"
};

MenuLabelScreen D_L12_001B64C0 DATA_SECTION(D_L12_001B64C0) = {
#include "data_inc/l12/D_L12_001B64C0.inc"
};

MenuStreamScreen D_L12_001B6518 DATA_SECTION(D_L12_001B6518) = {
#include "data_inc/l12/D_L12_001B6518.inc"
};

u32 D_L12_001B6580[] DATA_SECTION(D_L12_001B6580) = {
#include "data_inc/l12/D_L12_001B6580.inc"
};

u32 D_L12_001B65E0[] DATA_SECTION(D_L12_001B65E0) = {
#include "data_inc/l12/D_L12_001B65E0.inc"
};

u32 D_L12_001B6648[] DATA_SECTION(D_L12_001B6648) = {
#include "data_inc/l12/D_L12_001B6648.inc"
};

u32 D_L12_001B6708[] DATA_SECTION(D_L12_001B6708) = {
#include "data_inc/l12/D_L12_001B6708.inc"
};

MenuLabelScreen D_L12_001B6730 DATA_SECTION(D_L12_001B6730) = {
#include "data_inc/l12/D_L12_001B6730.inc"
};

u32 D_L12_001B6788[] DATA_SECTION(D_L12_001B6788) = {
#include "data_inc/l12/D_L12_001B6788.inc"
};

MenuLabelScreen D_L12_001B67B0 DATA_SECTION(D_L12_001B67B0) = {
#include "data_inc/l12/D_L12_001B67B0.inc"
};

MenuPage D_L12_001B6808 DATA_SECTION(D_L12_001B6808) = {
#include "data_inc/l12/D_L12_001B6808.inc"
};

MenuStreamScreen D_L12_001B6890 DATA_SECTION(D_L12_001B6890) = {
#include "data_inc/l12/D_L12_001B6890.inc"
};

u32 D_L12_001B68F8[] DATA_SECTION(D_L12_001B68F8) = {
#include "data_inc/l12/D_L12_001B68F8.inc"
};

u32 D_L12_001B6A38[] DATA_SECTION(D_L12_001B6A38) = {
#include "data_inc/l12/D_L12_001B6A38.inc"
};

u32 D_L12_001B6AE0[] DATA_SECTION(D_L12_001B6AE0) = {
#include "data_inc/l12/D_L12_001B6AE0.inc"
};

u32 D_L12_001B6B10[] DATA_SECTION(D_L12_001B6B10) = {
#include "data_inc/l12/D_L12_001B6B10.inc"
};

MenuListScreen D_L12_001B6C00 DATA_SECTION(D_L12_001B6C00) = {
#include "data_inc/l12/D_L12_001B6C00.inc"
};

u32 D_L12_001B6C50[] DATA_SECTION(D_L12_001B6C50) = {
#include "data_inc/l12/D_L12_001B6C50.inc"
};

u32 D_L12_001B6CD0[] DATA_SECTION(D_L12_001B6CD0) = {
#include "data_inc/l12/D_L12_001B6CD0.inc"
};

u32 D_L12_001B6D38[] DATA_SECTION(D_L12_001B6D38) = {
#include "data_inc/l12/D_L12_001B6D38.inc"
};

u32 D_L12_001B6E80[] DATA_SECTION(D_L12_001B6E80) = {
#include "data_inc/l12/D_L12_001B6E80.inc"
};

u32 D_L12_001B6ED0[] DATA_SECTION(D_L12_001B6ED0) = {
#include "data_inc/l12/D_L12_001B6ED0.inc"
};

MenuTextItem D_L12_001B6F28[] DATA_SECTION(D_L12_001B6F28) = {
#include "data_inc/l12/D_L12_001B6F28.inc"
};
DATA_ALIGNMENT(D_L12_001B6F28, u32);

MenuListScreen D_L12_001B6F50 DATA_SECTION(D_L12_001B6F50) = {
#include "data_inc/l12/D_L12_001B6F50.inc"
};

MenuPage D_L12_001B6FA0 DATA_SECTION(D_L12_001B6FA0) = {
#include "data_inc/l12/D_L12_001B6FA0.inc"
};

MenuLabelScreen D_L12_001B7028 DATA_SECTION(D_L12_001B7028) = {
#include "data_inc/l12/D_L12_001B7028.inc"
};

MenuTextItem D_L12_001B7080[] DATA_SECTION(D_L12_001B7080) = {
#include "data_inc/l12/D_L12_001B7080.inc"
};

int D_L12_001B70F8[] DATA_SECTION(D_L12_001B70F8) = {
#include "data_inc/l12/D_L12_001B70F8.inc"
};

MenuLabelScreen D_L12_001B7120 DATA_SECTION(D_L12_001B7120) = {
#include "data_inc/l12/D_L12_001B7120.inc"
};

MenuListScreen D_L12_001B7178 DATA_SECTION(D_L12_001B7178) = {
#include "data_inc/l12/D_L12_001B7178.inc"
};

u32 D_L12_001B71C8[] DATA_SECTION(D_L12_001B71C8) = {
#include "data_inc/l12/D_L12_001B71C8.inc"
};

MenuLabelScreen D_L12_001B7340 DATA_SECTION(D_L12_001B7340) = {
#include "data_inc/l12/D_L12_001B7340.inc"
};

u32 D_L12_001B7398[] DATA_SECTION(D_L12_001B7398) = {
#include "data_inc/l12/D_L12_001B7398.inc"
};

MenuStreamScreen D_L12_001B73F0 DATA_SECTION(D_L12_001B73F0) = {
#include "data_inc/l12/D_L12_001B73F0.inc"
};

MenuStreamScreen D_L12_001B7458 DATA_SECTION(D_L12_001B7458) = {
#include "data_inc/l12/D_L12_001B7458.inc"
};

MenuPage D_L12_001B74C0 DATA_SECTION(D_L12_001B74C0) = {
#include "data_inc/l12/D_L12_001B74C0.inc"
};

MenuLabelScreen D_L12_001B7548 DATA_SECTION(D_L12_001B7548) = {
#include "data_inc/l12/D_L12_001B7548.inc"
};

u32 D_L12_001B75A0[] DATA_SECTION(D_L12_001B75A0) = {
#include "data_inc/l12/D_L12_001B75A0.inc"
};

MenuStreamScreen D_L12_001B75F8 DATA_SECTION(D_L12_001B75F8) = {
#include "data_inc/l12/D_L12_001B75F8.inc"
};

MenuTextItem D_L12_001B7660[] DATA_SECTION(D_L12_001B7660) = {
#include "data_inc/l12/D_L12_001B7660.inc"
};
DATA_ALIGNMENT(D_L12_001B7660, u32);

u32 D_L12_001B77D8[] DATA_SECTION(D_L12_001B77D8) = {
#include "data_inc/l12/D_L12_001B77D8.inc"
};

MenuLabelScreen D_L12_001B78C8 DATA_SECTION(D_L12_001B78C8) = {
#include "data_inc/l12/D_L12_001B78C8.inc"
};

MenuListScreen D_L12_001B7920 DATA_SECTION(D_L12_001B7920) = {
#include "data_inc/l12/D_L12_001B7920.inc"
};

MenuPage D_L12_001B7970 DATA_SECTION(D_L12_001B7970) = {
#include "data_inc/l12/D_L12_001B7970.inc"
};

u32 D_L12_001B79F8[] DATA_SECTION(D_L12_001B79F8) = {
#include "data_inc/l12/D_L12_001B79F8.inc"
};

MenuTextItem D_L12_001B7AB8[] DATA_SECTION(D_L12_001B7AB8) = {
#include "data_inc/l12/D_L12_001B7AB8.inc"
};
DATA_ALIGNMENT(D_L12_001B7AB8, u32);

u32 D_L12_001B7AE0[] DATA_SECTION(D_L12_001B7AE0) = {
#include "data_inc/l12/D_L12_001B7AE0.inc"
};

u32 D_L12_001B7BE0[] DATA_SECTION(D_L12_001B7BE0) = {
#include "data_inc/l12/D_L12_001B7BE0.inc"
};

u32 D_L12_001B7C38[] DATA_SECTION(D_L12_001B7C38) = {
#include "data_inc/l12/D_L12_001B7C38.inc"
};

u32 D_L12_001B7CC0[] DATA_SECTION(D_L12_001B7CC0) = {
#include "data_inc/l12/D_L12_001B7CC0.inc"
};

u32 D_L12_001B7D18[] DATA_SECTION(D_L12_001B7D18) = {
#include "data_inc/l12/D_L12_001B7D18.inc"
};

int D_L12_001B7D6C DATA_SECTION(D_L12_001B7D6C) = {0};

MenuStreamScreen D_L12_001B7D70 DATA_SECTION(D_L12_001B7D70) = {
#include "data_inc/l12/D_L12_001B7D70.inc"
};

u32 D_L12_001B7DD8[] DATA_SECTION(D_L12_001B7DD8) = {
#include "data_inc/l12/D_L12_001B7DD8.inc"
};

MenuStreamScreen D_L12_001B7E60 DATA_SECTION(D_L12_001B7E60) = {
#include "data_inc/l12/D_L12_001B7E60.inc"
};

MenuLabelScreen D_L12_001B7EC8 DATA_SECTION(D_L12_001B7EC8) = {
#include "data_inc/l12/D_L12_001B7EC8.inc"
};

MenuTextItem D_L12_001B7F20[] DATA_SECTION(D_L12_001B7F20) = {
#include "data_inc/l12/D_L12_001B7F20.inc"
};

MenuListScreen D_L12_001B7F50 DATA_SECTION(D_L12_001B7F50) = {
#include "data_inc/l12/D_L12_001B7F50.inc"
};

u32 D_L12_001B7FA0[] DATA_SECTION(D_L12_001B7FA0) = {
#include "data_inc/l12/D_L12_001B7FA0.inc"
};

MenuLabelScreen D_L12_001B8018 DATA_SECTION(D_L12_001B8018) = {
#include "data_inc/l12/D_L12_001B8018.inc"
};

MenuPage D_L12_001B8070 DATA_SECTION(D_L12_001B8070) = {
#include "data_inc/l12/D_L12_001B8070.inc"
};

MenuLabelScreen D_L12_001B80F8 DATA_SECTION(D_L12_001B80F8) = {
#include "data_inc/l12/D_L12_001B80F8.inc"
};

MenuTextItem D_L12_001B8150[] DATA_SECTION(D_L12_001B8150) = {
#include "data_inc/l12/D_L12_001B8150.inc"
};

MenuListScreen D_L12_001B8180 DATA_SECTION(D_L12_001B8180) = {
#include "data_inc/l12/D_L12_001B8180.inc"
};

MenuStreamScreen D_L12_001B81D0 DATA_SECTION(D_L12_001B81D0) = {
#include "data_inc/l12/D_L12_001B81D0.inc"
};

MenuTextItem D_L12_001B8238[] DATA_SECTION(D_L12_001B8238) = {
#include "data_inc/l12/D_L12_001B8238.inc"
};
DATA_ALIGNMENT(D_L12_001B8238, u32);

MenuListScreen D_L12_001B8260 DATA_SECTION(D_L12_001B8260) = {
#include "data_inc/l12/D_L12_001B8260.inc"
};

MenuPage D_L12_001B82B0 DATA_SECTION(D_L12_001B82B0) = {
#include "data_inc/l12/D_L12_001B82B0.inc"
};

MenuLabelScreen D_L12_001B8338 DATA_SECTION(D_L12_001B8338) = {
#include "data_inc/l12/D_L12_001B8338.inc"
};

MenuOption D_L12_001B8390[13] DATA_SECTION(D_L12_001B8390) = {0};
DATA_ALIGNMENT(D_L12_001B8390, u32);

u32 D_L12_001B8498[] DATA_SECTION(D_L12_001B8498) = {
#include "data_inc/l12/D_L12_001B8498.inc"
};

MenuTextItem D_L12_001B84D8[] DATA_SECTION(D_L12_001B84D8) = {
#include "data_inc/l12/D_L12_001B84D8.inc"
};
DATA_ALIGNMENT(D_L12_001B84D8, u32);

MenuListScreen D_L12_001B8500 DATA_SECTION(D_L12_001B8500) = {
#include "data_inc/l12/D_L12_001B8500.inc"
};

MenuPage D_L12_001B8550 DATA_SECTION(D_L12_001B8550) = {
#include "data_inc/l12/D_L12_001B8550.inc"
};

MenuLabelScreen D_L12_001B85D8 DATA_SECTION(D_L12_001B85D8) = {
#include "data_inc/l12/D_L12_001B85D8.inc"
};

MenuTextItem D_L12_001B8630[] DATA_SECTION(D_L12_001B8630) = {
#include "data_inc/l12/D_L12_001B8630.inc"
};
DATA_ALIGNMENT(D_L12_001B8630, u32);

MenuListScreen D_L12_001B8658 DATA_SECTION(D_L12_001B8658) = {
#include "data_inc/l12/D_L12_001B8658.inc"
};

MenuTextItem D_L12_001B86A8[] DATA_SECTION(D_L12_001B86A8) = {
#include "data_inc/l12/D_L12_001B86A8.inc"
};

MenuListScreen D_L12_001B8810 DATA_SECTION(D_L12_001B8810) = {
#include "data_inc/l12/D_L12_001B8810.inc"
};

MenuPage D_L12_001B8860 DATA_SECTION(D_L12_001B8860) = {
#include "data_inc/l12/D_L12_001B8860.inc"
};

MenuLabelScreen D_L12_001B88E8 DATA_SECTION(D_L12_001B88E8) = {
#include "data_inc/l12/D_L12_001B88E8.inc"
};

MenuTextItem D_L12_001B8940[] DATA_SECTION(D_L12_001B8940) = {
#include "data_inc/l12/D_L12_001B8940.inc"
};

MenuTextItem D_L12_001B8970[] DATA_SECTION(D_L12_001B8970) = {
#include "data_inc/l12/D_L12_001B8970.inc"
};
DATA_ALIGNMENT(D_L12_001B8970, u32);

MenuTextItem D_L12_001B89C8[] DATA_SECTION(D_L12_001B89C8) = {
#include "data_inc/l12/D_L12_001B89C8.inc"
};
DATA_ALIGNMENT(D_L12_001B89C8, u32);

MenuTextItem D_L12_001B8A08[] DATA_SECTION(D_L12_001B8A08) = {
#include "data_inc/l12/D_L12_001B8A08.inc"
};

MenuTextItem D_L12_001B8A68[] DATA_SECTION(D_L12_001B8A68) = {
#include "data_inc/l12/D_L12_001B8A68.inc"
};
DATA_ALIGNMENT(D_L12_001B8A68, u32);

MenuTextItem D_L12_001B8A90[] DATA_SECTION(D_L12_001B8A90) = {
#include "data_inc/l12/D_L12_001B8A90.inc"
};

MenuTextItem D_L12_001B8AD8[] DATA_SECTION(D_L12_001B8AD8) = {
#include "data_inc/l12/D_L12_001B8AD8.inc"
};
DATA_ALIGNMENT(D_L12_001B8AD8, u32);

MenuTextItem D_L12_001B8B00[] DATA_SECTION(D_L12_001B8B00) = {
#include "data_inc/l12/D_L12_001B8B00.inc"
};
DATA_ALIGNMENT(D_L12_001B8B00, u32);

MenuTextItem D_L12_001B8B40[] DATA_SECTION(D_L12_001B8B40) = {
#include "data_inc/l12/D_L12_001B8B40.inc"
};

MenuTextItem D_L12_001B8BA0[] DATA_SECTION(D_L12_001B8BA0) = {
#include "data_inc/l12/D_L12_001B8BA0.inc"
};
DATA_ALIGNMENT(D_L12_001B8BA0, u32);

MenuTextItem D_L12_001B8BC8[] DATA_SECTION(D_L12_001B8BC8) = {
#include "data_inc/l12/D_L12_001B8BC8.inc"
};
DATA_ALIGNMENT(D_L12_001B8BC8, u32);

MenuTextItem D_L12_001B8C20[] DATA_SECTION(D_L12_001B8C20) = {
#include "data_inc/l12/D_L12_001B8C20.inc"
};
DATA_ALIGNMENT(D_L12_001B8C20, u32);

MenuTextItem D_L12_001B8C60[] DATA_SECTION(D_L12_001B8C60) = {
#include "data_inc/l12/D_L12_001B8C60.inc"
};
DATA_ALIGNMENT(D_L12_001B8C60, u32);

MenuTextItem D_L12_001B8CA0[] DATA_SECTION(D_L12_001B8CA0) = {
#include "data_inc/l12/D_L12_001B8CA0.inc"
};

MenuTextItem D_L12_001B8CE8[] DATA_SECTION(D_L12_001B8CE8) = {
#include "data_inc/l12/D_L12_001B8CE8.inc"
};

MenuTextItem D_L12_001B8D30[] DATA_SECTION(D_L12_001B8D30) = {
#include "data_inc/l12/D_L12_001B8D30.inc"
};

u32 D_L12_001B8D60[] DATA_SECTION(D_L12_001B8D60) = {
#include "data_inc/l12/D_L12_001B8D60.inc"
};

MenuListScreen D_L12_001B8DF8 DATA_SECTION(D_L12_001B8DF8) = {
#include "data_inc/l12/D_L12_001B8DF8.inc"
};

MenuPage D_L12_001B8E48 DATA_SECTION(D_L12_001B8E48) = {
#include "data_inc/l12/D_L12_001B8E48.inc"
};

MenuTextItem D_L12_001B8ED0[] DATA_SECTION(D_L12_001B8ED0) = {
#include "data_inc/l12/D_L12_001B8ED0.inc"
};

MenuTextItem D_L12_001B8EE8[] DATA_SECTION(D_L12_001B8EE8) = {
#include "data_inc/l12/D_L12_001B8EE8.inc"
};

MenuTextItem D_L12_001B8F00[] DATA_SECTION(D_L12_001B8F00) = {
#include "data_inc/l12/D_L12_001B8F00.inc"
};

MenuListScreen D_L12_001B8F18 DATA_SECTION(D_L12_001B8F18) = {
#include "data_inc/l12/D_L12_001B8F18.inc"
};

MenuListScreen D_L12_001B8F68 DATA_SECTION(D_L12_001B8F68) = {
#include "data_inc/l12/D_L12_001B8F68.inc"
};

MenuListScreen D_L12_001B8FB8 DATA_SECTION(D_L12_001B8FB8) = {
#include "data_inc/l12/D_L12_001B8FB8.inc"
};

u32 D_L12_001B9008[] DATA_SECTION(D_L12_001B9008) = {
#include "data_inc/l12/D_L12_001B9008.inc"
};

MenuListScreen D_L12_001B90E8 DATA_SECTION(D_L12_001B90E8) = {
#include "data_inc/l12/D_L12_001B90E8.inc"
};

MenuPage D_L12_001B9138 DATA_SECTION(D_L12_001B9138) = {
#include "data_inc/l12/D_L12_001B9138.inc"
};

MenuPage D_L12_001B91C0 DATA_SECTION(D_L12_001B91C0) = {
#include "data_inc/l12/D_L12_001B91C0.inc"
};

MenuLabelScreen D_L12_001B9248 DATA_SECTION(D_L12_001B9248) = {
#include "data_inc/l12/D_L12_001B9248.inc"
};

MenuTextItem D_L12_001B92A0[] DATA_SECTION(D_L12_001B92A0) = {
#include "data_inc/l12/D_L12_001B92A0.inc"
};

MenuListScreen D_L12_001B92E8 DATA_SECTION(D_L12_001B92E8) = {
#include "data_inc/l12/D_L12_001B92E8.inc"
};

MenuPage D_L12_001B9338 DATA_SECTION(D_L12_001B9338) = {
#include "data_inc/l12/D_L12_001B9338.inc"
};

MenuLabelScreen D_L12_001B93C0 DATA_SECTION(D_L12_001B93C0) = {
#include "data_inc/l12/D_L12_001B93C0.inc"
};

u32 D_L12_001B9418[] DATA_SECTION(D_L12_001B9418) = {
#include "data_inc/l12/D_L12_001B9418.inc"
};

u32 D_L12_001B9440[] DATA_SECTION(D_L12_001B9440) = {
#include "data_inc/l12/D_L12_001B9440.inc"
};

u32 D_L12_001B9480[] DATA_SECTION(D_L12_001B9480) = {
#include "data_inc/l12/D_L12_001B9480.inc"
};

MenuPage D_L12_001B9508 DATA_SECTION(D_L12_001B9508) = {
#include "data_inc/l12/D_L12_001B9508.inc"
};

MenuLabelScreen D_L12_001B9590 DATA_SECTION(D_L12_001B9590) = {
#include "data_inc/l12/D_L12_001B9590.inc"
};

u32 D_L12_001B95E8[] DATA_SECTION(D_L12_001B95E8) = {
#include "data_inc/l12/D_L12_001B95E8.inc"
};

u32 D_L12_001B9638[] DATA_SECTION(D_L12_001B9638) = {
#include "data_inc/l12/D_L12_001B9638.inc"
};

u32 D_L12_001B9668[] DATA_SECTION(D_L12_001B9668) = {
#include "data_inc/l12/D_L12_001B9668.inc"
};

MenuPage D_L12_001B9740 DATA_SECTION(D_L12_001B9740) = {
#include "data_inc/l12/D_L12_001B9740.inc"
};

u32 D_L12_001B97C8[] DATA_SECTION(D_L12_001B97C8) = {
#include "data_inc/l12/D_L12_001B97C8.inc"
};

MenuGridCell D_L12_001BA970[15] DATA_SECTION(D_L12_001BA970) = {0};
DATA_ALIGNMENT(D_L12_001BA970, u16);

int D_L12_001BAA08[16] DATA_SECTION(D_L12_001BAA08) = {0};

MenuGridCell D_L12_001BAA48[14] DATA_SECTION(D_L12_001BAA48) = {0};
DATA_ALIGNMENT(D_L12_001BAA48, u32);

int D_L12_001BAAD8[14] DATA_SECTION(D_L12_001BAAD8) = {0};

int D_L12_001BAB10[14] DATA_SECTION(D_L12_001BAB10) = {0};

u32 D_L12_001BAB48[] DATA_SECTION(D_L12_001BAB48) = {
#include "data_inc/l12/D_L12_001BAB48.inc"
};

float D_L12_001BE570[] DATA_SECTION(D_L12_001BE570) = {
#include "data_inc/l12/D_L12_001BE570.inc"
};

u32 D_L12_001BEBD0[] DATA_SECTION(D_L12_001BEBD0) = {
#include "data_inc/l12/D_L12_001BEBD0.inc"
};

float D_L12_001BF070[] DATA_SECTION(D_L12_001BF070) = {
#include "data_inc/l12/D_L12_001BF070.inc"
};

float D_L12_001BF6D0[] DATA_SECTION(D_L12_001BF6D0) = {
#include "data_inc/l12/D_L12_001BF6D0.inc"
};

u32 D_L12_001BF940[] DATA_SECTION(D_L12_001BF940) = {
#include "data_inc/l12/D_L12_001BF940.inc"
};

float D_L12_001BFAC0[] DATA_SECTION(D_L12_001BFAC0) = {
#include "data_inc/l12/D_L12_001BFAC0.inc"
};

float D_L12_001BFD30[] DATA_SECTION(D_L12_001BFD30) = {
#include "data_inc/l12/D_L12_001BFD30.inc"
};

u8 D_L12_001C0000[] DATA_SECTION(D_L12_001C0000) = {
#include "data_inc/l12/D_L12_001C0000.inc"
};

u8 D_L12_001C0003[] DATA_SECTION(D_L12_001C0003) = {
#include "data_inc/l12/D_L12_001C0003.inc"
};

u8 D_L12_001C0005[] DATA_SECTION(D_L12_001C0005) = {
#include "data_inc/l12/D_L12_001C0005.inc"
};

u8 D_L12_001C0017[] DATA_SECTION(D_L12_001C0017) = {
#include "data_inc/l12/D_L12_001C0017.inc"
};

u8 D_L12_001C001C[] DATA_SECTION(D_L12_001C001C) = {
#include "data_inc/l12/D_L12_001C001C.inc"
};

u8 D_L12_001C001F[] DATA_SECTION(D_L12_001C001F) = {
#include "data_inc/l12/D_L12_001C001F.inc"
};

u8 D_L12_001C0025[] DATA_SECTION(D_L12_001C0025) = {
#include "data_inc/l12/D_L12_001C0025.inc"
};

u32 D_L12_001C0040[] DATA_SECTION(D_L12_001C0040) = {
#include "data_inc/l12/D_L12_001C0040.inc"
};

u32 D_L12_001C0340[] DATA_SECTION(D_L12_001C0340) = {
#include "data_inc/l12/D_L12_001C0340.inc"
};

float D_L12_001C0650[] DATA_SECTION(D_L12_001C0650) = {
#include "data_inc/l12/D_L12_001C0650.inc"
};

u32 D_L12_001C08F0[] DATA_SECTION(D_L12_001C08F0) = {
#include "data_inc/l12/D_L12_001C08F0.inc"
};

u32 D_L12_001C0AD0[] DATA_SECTION(D_L12_001C0AD0) = {
#include "data_inc/l12/D_L12_001C0AD0.inc"
};

char D_L12_001C25CC[4] DATA_SECTION(D_L12_001C25CC) =
#include "data_inc/l12/D_L12_001C25CC.inc"
    ;

u32 D_L12_001C25D0[] DATA_SECTION(D_L12_001C25D0) = {
#include "data_inc/l12/D_L12_001C25D0.inc"
};

u32 D_L12_001C2E90[] DATA_SECTION(D_L12_001C2E90) = {
#include "data_inc/l12/D_L12_001C2E90.inc"
};

u32 D_L12_001C2F20[] DATA_SECTION(D_L12_001C2F20) = {
#include "data_inc/l12/D_L12_001C2F20.inc"
};

u32 D_L12_001C34B0[] DATA_SECTION(D_L12_001C34B0) = {
#include "data_inc/l12/D_L12_001C34B0.inc"
};

u32 D_L12_001C36B0[] DATA_SECTION(D_L12_001C36B0) = {
#include "data_inc/l12/D_L12_001C36B0.inc"
};

u32 hoven_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L12_001C43B0) = {
#include "data_inc/l12/D_L12_001C43B0.inc"
};

u32 hoven_water_render_params[] DATA_SECTION(D_L12_001CAF80) = {
#include "data_inc/l12/D_L12_001CAF80.inc"
};

u32 textured_effect_gs_state_packet[] DATA_SECTION(D_L12_001CBA20) = {
#include "data_inc/l12/D_L12_001CBA20.inc"
};

int hoven_pool_tile_places[80] DATA_SECTION(D_L12_001CC080) = {0};

u32 hoven_ripple_patches[3984] DATA_SECTION(D_L12_001CC1C0) = {0};

u8 D_L12_001D0000 DATA_SECTION(D_L12_001D0000) = 0;

u8 D_L12_001D0001[20] DATA_SECTION(D_L12_001D0001) = {0};

u8 D_L12_001D0015[6] DATA_SECTION(D_L12_001D0015) = {0};

u8 D_L12_001D001B[2] DATA_SECTION(D_L12_001D001B) = {0};

u8 D_L12_001D001D[6] DATA_SECTION(D_L12_001D001D) = {0};

u8 D_L12_001D0023 DATA_SECTION(D_L12_001D0023) = 0;

u16 D_L12_001D0024[5] DATA_SECTION(D_L12_001D0024) = {0};

u16 D_L12_001D002E[30249] DATA_SECTION(D_L12_001D002E) = {0};

float D_L12_001DEC80[] DATA_SECTION(D_L12_001DEC80) = {
#include "data_inc/l12/D_L12_001DEC80.inc"
};

u32 D_L12_001DF060[] DATA_SECTION(D_L12_001DF060) = {
#include "data_inc/l12/D_L12_001DF060.inc"
};

float D_L12_001DF240[] DATA_SECTION(D_L12_001DF240) = {
#include "data_inc/l12/D_L12_001DF240.inc"
};

float D_L12_001DF430[] DATA_SECTION(D_L12_001DF430) = {
#include "data_inc/l12/D_L12_001DF430.inc"
};

u32 D_L12_001DF850[] DATA_SECTION(D_L12_001DF850) = {
#include "data_inc/l12/D_L12_001DF850.inc"
};

float D_L12_001DFA50[] DATA_SECTION(D_L12_001DFA50) = {
#include "data_inc/l12/D_L12_001DFA50.inc"
};

float D_L12_001DFC60[] DATA_SECTION(D_L12_001DFC60) = {
#include "data_inc/l12/D_L12_001DFC60.inc"
};

u16 D_L12_001E0000 DATA_SECTION(D_L12_001E0000) =
#include "data_inc/l12/D_L12_001E0000.inc"
    ;

u8 D_L12_001E0002[] DATA_SECTION(D_L12_001E0002) = {
#include "data_inc/l12/D_L12_001E0002.inc"
};

u8 D_L12_001E001D DATA_SECTION(D_L12_001E001D) = 0;

u8 D_L12_001E001E[] DATA_SECTION(D_L12_001E001E) = {
#include "data_inc/l12/D_L12_001E001E.inc"
};

u8 D_L12_001E0021[] DATA_SECTION(D_L12_001E0021) = {
#include "data_inc/l12/D_L12_001E0021.inc"
};

u8 D_L12_001E0024[] DATA_SECTION(D_L12_001E0024) = {
#include "data_inc/l12/D_L12_001E0024.inc"
};

u8 D_L12_001E0027[] DATA_SECTION(D_L12_001E0027) = {
#include "data_inc/l12/D_L12_001E0027.inc"
};

float D_L12_001E002C DATA_SECTION(D_L12_001E002C) =
#include "data_inc/l12/D_L12_001E002C.inc"
    ;

float D_L12_001E0030[] DATA_SECTION(D_L12_001E0030) = {
#include "data_inc/l12/D_L12_001E0030.inc"
};

u32 D_L12_001E0080[] DATA_SECTION(D_L12_001E0080) = {
#include "data_inc/l12/D_L12_001E0080.inc"
};

float D_L12_001E0280[] DATA_SECTION(D_L12_001E0280) = {
#include "data_inc/l12/D_L12_001E0280.inc"
};

float D_L12_001E0490[] DATA_SECTION(D_L12_001E0490) = {
#include "data_inc/l12/D_L12_001E0490.inc"
};

u32 D_L12_001E0760[] DATA_SECTION(D_L12_001E0760) = {
#include "data_inc/l12/D_L12_001E0760.inc"
};

u32 D_L12_001E0920[] DATA_SECTION(D_L12_001E0920) = {
#include "data_inc/l12/D_L12_001E0920.inc"
};

float D_L12_001E5E80[] DATA_SECTION(D_L12_001E5E80) = {
#include "data_inc/l12/D_L12_001E5E80.inc"
};

float D_L12_001E5F60[] DATA_SECTION(D_L12_001E5F60) = {
#include "data_inc/l12/D_L12_001E5F60.inc"
};

float D_L12_001E5FF0[] DATA_SECTION(D_L12_001E5FF0) = {
#include "data_inc/l12/D_L12_001E5FF0.inc"
};

float D_L12_001E60D0[] DATA_SECTION(D_L12_001E60D0) = {
#include "data_inc/l12/D_L12_001E60D0.inc"
};

float D_L12_001E63E0[] DATA_SECTION(D_L12_001E63E0) = {
#include "data_inc/l12/D_L12_001E63E0.inc"
};

u32 D_L12_001E65F0[] DATA_SECTION(D_L12_001E65F0) = {
#include "data_inc/l12/D_L12_001E65F0.inc"
};

float D_L12_001E6900[] DATA_SECTION(D_L12_001E6900) = {
#include "data_inc/l12/D_L12_001E6900.inc"
};

float D_L12_001E6960[] DATA_SECTION(D_L12_001E6960) = {
#include "data_inc/l12/D_L12_001E6960.inc"
};

u32 D_L12_001E69A0[] DATA_SECTION(D_L12_001E69A0) = {
#include "data_inc/l12/D_L12_001E69A0.inc"
};

float D_L12_001E6A00[] DATA_SECTION(D_L12_001E6A00) = {
#include "data_inc/l12/D_L12_001E6A00.inc"
};

float D_L12_001E6A30[] DATA_SECTION(D_L12_001E6A30) = {
#include "data_inc/l12/D_L12_001E6A30.inc"
};

float D_L12_001E6A50[] DATA_SECTION(D_L12_001E6A50) = {
#include "data_inc/l12/D_L12_001E6A50.inc"
};

float D_L12_001E6A80[] DATA_SECTION(D_L12_001E6A80) = {
#include "data_inc/l12/D_L12_001E6A80.inc"
};

float D_L12_001E6AE0[] DATA_SECTION(D_L12_001E6AE0) = {
#include "data_inc/l12/D_L12_001E6AE0.inc"
};

u32 D_L12_001E6B20[] DATA_SECTION(D_L12_001E6B20) = {
#include "data_inc/l12/D_L12_001E6B20.inc"
};

float D_L12_001E6B80[] DATA_SECTION(D_L12_001E6B80) = {
#include "data_inc/l12/D_L12_001E6B80.inc"
};

float D_L12_001E6BB0[] DATA_SECTION(D_L12_001E6BB0) = {
#include "data_inc/l12/D_L12_001E6BB0.inc"
};

u32 D_L12_001E6BD0[] DATA_SECTION(D_L12_001E6BD0) = {
#include "data_inc/l12/D_L12_001E6BD0.inc"
};

float D_L12_001E6C00[] DATA_SECTION(D_L12_001E6C00) = {
#include "data_inc/l12/D_L12_001E6C00.inc"
};

float D_L12_001E6C80[] DATA_SECTION(D_L12_001E6C80) = {
#include "data_inc/l12/D_L12_001E6C80.inc"
};

u32 D_L12_001E6CD0[] DATA_SECTION(D_L12_001E6CD0) = {
#include "data_inc/l12/D_L12_001E6CD0.inc"
};

float D_L12_001E6D50[] DATA_SECTION(D_L12_001E6D50) = {
#include "data_inc/l12/D_L12_001E6D50.inc"
};

float D_L12_001E6E90[] DATA_SECTION(D_L12_001E6E90) = {
#include "data_inc/l12/D_L12_001E6E90.inc"
};

float D_L12_001E6F60[] DATA_SECTION(D_L12_001E6F60) = {
#include "data_inc/l12/D_L12_001E6F60.inc"
};

float D_L12_001E70A0[] DATA_SECTION(D_L12_001E70A0) = {
#include "data_inc/l12/D_L12_001E70A0.inc"
};

float D_L12_001E71E0[] DATA_SECTION(D_L12_001E71E0) = {
#include "data_inc/l12/D_L12_001E71E0.inc"
};

float D_L12_001E72B0[] DATA_SECTION(D_L12_001E72B0) = {
#include "data_inc/l12/D_L12_001E72B0.inc"
};

float D_L12_001E73F0[] DATA_SECTION(D_L12_001E73F0) = {
#include "data_inc/l12/D_L12_001E73F0.inc"
};

float D_L12_001E7530[] DATA_SECTION(D_L12_001E7530) = {
#include "data_inc/l12/D_L12_001E7530.inc"
};

u32 D_L12_001E7600[] DATA_SECTION(D_L12_001E7600) = {
#include "data_inc/l12/D_L12_001E7600.inc"
};

float D_L12_001E7740[] DATA_SECTION(D_L12_001E7740) = {
#include "data_inc/l12/D_L12_001E7740.inc"
};

float D_L12_001E7AB0[] DATA_SECTION(D_L12_001E7AB0) = {
#include "data_inc/l12/D_L12_001E7AB0.inc"
};

u32 D_L12_001E7D00[] DATA_SECTION(D_L12_001E7D00) = {
#include "data_inc/l12/D_L12_001E7D00.inc"
};

float D_L12_001E8070[] DATA_SECTION(D_L12_001E8070) = {
#include "data_inc/l12/D_L12_001E8070.inc"
};

float D_L12_001E8280[] DATA_SECTION(D_L12_001E8280) = {
#include "data_inc/l12/D_L12_001E8280.inc"
};

u32 D_L12_001E83E0[] DATA_SECTION(D_L12_001E83E0) = {
#include "data_inc/l12/D_L12_001E83E0.inc"
};

float D_L12_001E85F0[] DATA_SECTION(D_L12_001E85F0) = {
#include "data_inc/l12/D_L12_001E85F0.inc"
};

float D_L12_001E8620[] DATA_SECTION(D_L12_001E8620) = {
#include "data_inc/l12/D_L12_001E8620.inc"
};

float D_L12_001E8640[] DATA_SECTION(D_L12_001E8640) = {
#include "data_inc/l12/D_L12_001E8640.inc"
};

float D_L12_001E8670[] DATA_SECTION(D_L12_001E8670) = {
#include "data_inc/l12/D_L12_001E8670.inc"
};

float D_L12_001E8880[] DATA_SECTION(D_L12_001E8880) = {
#include "data_inc/l12/D_L12_001E8880.inc"
};

u32 D_L12_001E89E0[] DATA_SECTION(D_L12_001E89E0) = {
#include "data_inc/l12/D_L12_001E89E0.inc"
};

float D_L12_001E8BF0[] DATA_SECTION(D_L12_001E8BF0) = {
#include "data_inc/l12/D_L12_001E8BF0.inc"
};

float D_L12_001E8C20[] DATA_SECTION(D_L12_001E8C20) = {
#include "data_inc/l12/D_L12_001E8C20.inc"
};

float D_L12_001E8C40[] DATA_SECTION(D_L12_001E8C40) = {
#include "data_inc/l12/D_L12_001E8C40.inc"
};

float D_L12_001E8C70[] DATA_SECTION(D_L12_001E8C70) = {
#include "data_inc/l12/D_L12_001E8C70.inc"
};

float D_L12_001E8D00[] DATA_SECTION(D_L12_001E8D00) = {
#include "data_inc/l12/D_L12_001E8D00.inc"
};

float D_L12_001E8D60[] DATA_SECTION(D_L12_001E8D60) = {
#include "data_inc/l12/D_L12_001E8D60.inc"
};

float D_L12_001E8DF0[] DATA_SECTION(D_L12_001E8DF0) = {
#include "data_inc/l12/D_L12_001E8DF0.inc"
};

float D_L12_001E8E20[] DATA_SECTION(D_L12_001E8E20) = {
#include "data_inc/l12/D_L12_001E8E20.inc"
};

float D_L12_001E8E40[] DATA_SECTION(D_L12_001E8E40) = {
#include "data_inc/l12/D_L12_001E8E40.inc"
};

float D_L12_001E8E70[] DATA_SECTION(D_L12_001E8E70) = {
#include "data_inc/l12/D_L12_001E8E70.inc"
};

float D_L12_001E9230[] DATA_SECTION(D_L12_001E9230) = {
#include "data_inc/l12/D_L12_001E9230.inc"
};

u32 D_L12_001E94B0[] DATA_SECTION(D_L12_001E94B0) = {
#include "data_inc/l12/D_L12_001E94B0.inc"
};

float D_L12_001E9870[] DATA_SECTION(D_L12_001E9870) = {
#include "data_inc/l12/D_L12_001E9870.inc"
};

float D_L12_001E98A0[] DATA_SECTION(D_L12_001E98A0) = {
#include "data_inc/l12/D_L12_001E98A0.inc"
};

float D_L12_001E98C0[] DATA_SECTION(D_L12_001E98C0) = {
#include "data_inc/l12/D_L12_001E98C0.inc"
};

float D_L12_001E98F0[] DATA_SECTION(D_L12_001E98F0) = {
#include "data_inc/l12/D_L12_001E98F0.inc"
};

float D_L12_001E9CB0[] DATA_SECTION(D_L12_001E9CB0) = {
#include "data_inc/l12/D_L12_001E9CB0.inc"
};

u32 D_L12_001E9F30[] DATA_SECTION(D_L12_001E9F30) = {
#include "data_inc/l12/D_L12_001E9F30.inc"
};

float D_L12_001EA2F0[] DATA_SECTION(D_L12_001EA2F0) = {
#include "data_inc/l12/D_L12_001EA2F0.inc"
};

float D_L12_001EA320[] DATA_SECTION(D_L12_001EA320) = {
#include "data_inc/l12/D_L12_001EA320.inc"
};

float D_L12_001EA340[] DATA_SECTION(D_L12_001EA340) = {
#include "data_inc/l12/D_L12_001EA340.inc"
};

float D_L12_001EA370[] DATA_SECTION(D_L12_001EA370) = {
#include "data_inc/l12/D_L12_001EA370.inc"
};

float D_L12_001EA5C0[] DATA_SECTION(D_L12_001EA5C0) = {
#include "data_inc/l12/D_L12_001EA5C0.inc"
};

u32 D_L12_001EA750[] DATA_SECTION(D_L12_001EA750) = {
#include "data_inc/l12/D_L12_001EA750.inc"
};

float D_L12_001EA9A0[] DATA_SECTION(D_L12_001EA9A0) = {
#include "data_inc/l12/D_L12_001EA9A0.inc"
};

float D_L12_001EAB30[] DATA_SECTION(D_L12_001EAB30) = {
#include "data_inc/l12/D_L12_001EAB30.inc"
};

float D_L12_001EAC40[] DATA_SECTION(D_L12_001EAC40) = {
#include "data_inc/l12/D_L12_001EAC40.inc"
};

float D_L12_001EADD0[] DATA_SECTION(D_L12_001EADD0) = {
#include "data_inc/l12/D_L12_001EADD0.inc"
};

float D_L12_001EB020[] DATA_SECTION(D_L12_001EB020) = {
#include "data_inc/l12/D_L12_001EB020.inc"
};

float D_L12_001EB1B0[] DATA_SECTION(D_L12_001EB1B0) = {
#include "data_inc/l12/D_L12_001EB1B0.inc"
};

float D_L12_001EB400[] DATA_SECTION(D_L12_001EB400) = {
#include "data_inc/l12/D_L12_001EB400.inc"
};

float D_L12_001EB7C0[] DATA_SECTION(D_L12_001EB7C0) = {
#include "data_inc/l12/D_L12_001EB7C0.inc"
};

u32 D_L12_001EBA40[] DATA_SECTION(D_L12_001EBA40) = {
#include "data_inc/l12/D_L12_001EBA40.inc"
};

float D_L12_001EBE00[] DATA_SECTION(D_L12_001EBE00) = {
#include "data_inc/l12/D_L12_001EBE00.inc"
};

float D_L12_001EBE30[] DATA_SECTION(D_L12_001EBE30) = {
#include "data_inc/l12/D_L12_001EBE30.inc"
};

u32 D_L12_001EBE50[] DATA_SECTION(D_L12_001EBE50) = {
#include "data_inc/l12/D_L12_001EBE50.inc"
};

float D_L12_001EBE80[] DATA_SECTION(D_L12_001EBE80) = {
#include "data_inc/l12/D_L12_001EBE80.inc"
};

float D_L12_001EC240[] DATA_SECTION(D_L12_001EC240) = {
#include "data_inc/l12/D_L12_001EC240.inc"
};

u32 D_L12_001EC4C0[] DATA_SECTION(D_L12_001EC4C0) = {
#include "data_inc/l12/D_L12_001EC4C0.inc"
};

float D_L12_001EC880[] DATA_SECTION(D_L12_001EC880) = {
#include "data_inc/l12/D_L12_001EC880.inc"
};

float D_L12_001EC8B0[] DATA_SECTION(D_L12_001EC8B0) = {
#include "data_inc/l12/D_L12_001EC8B0.inc"
};

u32 D_L12_001EC8D0[] DATA_SECTION(D_L12_001EC8D0) = {
#include "data_inc/l12/D_L12_001EC8D0.inc"
};

float D_L12_001EC900[] DATA_SECTION(D_L12_001EC900) = {
#include "data_inc/l12/D_L12_001EC900.inc"
};

float D_L12_001ECCA0[] DATA_SECTION(D_L12_001ECCA0) = {
#include "data_inc/l12/D_L12_001ECCA0.inc"
};

u32 D_L12_001ECF10[] DATA_SECTION(D_L12_001ECF10) = {
#include "data_inc/l12/D_L12_001ECF10.inc"
};

float D_L12_001ED2B0[] DATA_SECTION(D_L12_001ED2B0) = {
#include "data_inc/l12/D_L12_001ED2B0.inc"
};

float D_L12_001ED420[] DATA_SECTION(D_L12_001ED420) = {
#include "data_inc/l12/D_L12_001ED420.inc"
};

u32 D_L12_001ED510[] DATA_SECTION(D_L12_001ED510) = {
#include "data_inc/l12/D_L12_001ED510.inc"
};

float D_L12_001ED680[] DATA_SECTION(D_L12_001ED680) = {
#include "data_inc/l12/D_L12_001ED680.inc"
};

float D_L12_001ED6B0[] DATA_SECTION(D_L12_001ED6B0) = {
#include "data_inc/l12/D_L12_001ED6B0.inc"
};

float D_L12_001ED6D0[] DATA_SECTION(D_L12_001ED6D0) = {
#include "data_inc/l12/D_L12_001ED6D0.inc"
};

float D_L12_001ED700[] DATA_SECTION(D_L12_001ED700) = {
#include "data_inc/l12/D_L12_001ED700.inc"
};

float D_L12_001ED9A0[] DATA_SECTION(D_L12_001ED9A0) = {
#include "data_inc/l12/D_L12_001ED9A0.inc"
};

u32 D_L12_001EDB60[] DATA_SECTION(D_L12_001EDB60) = {
#include "data_inc/l12/D_L12_001EDB60.inc"
};

float D_L12_001EDE00[] DATA_SECTION(D_L12_001EDE00) = {
#include "data_inc/l12/D_L12_001EDE00.inc"
};

float D_L12_001EE170[] DATA_SECTION(D_L12_001EE170) = {
#include "data_inc/l12/D_L12_001EE170.inc"
};

u32 D_L12_001EE3C0[] DATA_SECTION(D_L12_001EE3C0) = {
#include "data_inc/l12/D_L12_001EE3C0.inc"
};

float D_L12_001EE730[] DATA_SECTION(D_L12_001EE730) = {
#include "data_inc/l12/D_L12_001EE730.inc"
};

float D_L12_001EE940[] DATA_SECTION(D_L12_001EE940) = {
#include "data_inc/l12/D_L12_001EE940.inc"
};

u32 D_L12_001EEAA0[] DATA_SECTION(D_L12_001EEAA0) = {
#include "data_inc/l12/D_L12_001EEAA0.inc"
};

float D_L12_001EECB0[] DATA_SECTION(D_L12_001EECB0) = {
#include "data_inc/l12/D_L12_001EECB0.inc"
};

float D_L12_001EECE0[] DATA_SECTION(D_L12_001EECE0) = {
#include "data_inc/l12/D_L12_001EECE0.inc"
};

float D_L12_001EED00[] DATA_SECTION(D_L12_001EED00) = {
#include "data_inc/l12/D_L12_001EED00.inc"
};

float D_L12_001EED30[] DATA_SECTION(D_L12_001EED30) = {
#include "data_inc/l12/D_L12_001EED30.inc"
};

float D_L12_001EEFF0[] DATA_SECTION(D_L12_001EEFF0) = {
#include "data_inc/l12/D_L12_001EEFF0.inc"
};

u32 D_L12_001EF1C0[] DATA_SECTION(D_L12_001EF1C0) = {
#include "data_inc/l12/D_L12_001EF1C0.inc"
};

float D_L12_001EF480[] DATA_SECTION(D_L12_001EF480) = {
#include "data_inc/l12/D_L12_001EF480.inc"
};

float D_L12_001EF780[] DATA_SECTION(D_L12_001EF780) = {
#include "data_inc/l12/D_L12_001EF780.inc"
};

u32 D_L12_001EF980[] DATA_SECTION(D_L12_001EF980) = {
#include "data_inc/l12/D_L12_001EF980.inc"
};

float D_L12_001EFC80[] DATA_SECTION(D_L12_001EFC80) = {
#include "data_inc/l12/D_L12_001EFC80.inc"
};

u16 D_L12_001EFF90[] DATA_SECTION(D_L12_001EFF90) = {
#include "data_inc/l12/D_L12_001EFF90.inc"
};

u16 D_L12_001EFFF6[] DATA_SECTION(D_L12_001EFFF6) = {
#include "data_inc/l12/D_L12_001EFFF6.inc"
};

float D_L12_001F0000[] DATA_SECTION(D_L12_001F0000) = {
#include "data_inc/l12/D_L12_001F0000.inc"
};

u8 D_L12_001F0018[] DATA_SECTION(D_L12_001F0018) = {
#include "data_inc/l12/D_L12_001F0018.inc"
};

u8 D_L12_001F001D[] DATA_SECTION(D_L12_001F001D) = {
#include "data_inc/l12/D_L12_001F001D.inc"
};

char D_L12_001F001F[3] DATA_SECTION(D_L12_001F001F) =
#include "data_inc/l12/D_L12_001F001F.inc"
    ;

u16 D_L12_001F0022[] DATA_SECTION(D_L12_001F0022) = {
#include "data_inc/l12/D_L12_001F0022.inc"
};

u8 D_L12_001F0028[] DATA_SECTION(D_L12_001F0028) = {
#include "data_inc/l12/D_L12_001F0028.inc"
};

u8 D_L12_001F002D[4] DATA_SECTION(D_L12_001F002D) = {0};

u8 D_L12_001F0031[] DATA_SECTION(D_L12_001F0031) = {
#include "data_inc/l12/D_L12_001F0031.inc"
};

u32 D_L12_001F01A0[] DATA_SECTION(D_L12_001F01A0) = {
#include "data_inc/l12/D_L12_001F01A0.inc"
};

float D_L12_001F04B0[] DATA_SECTION(D_L12_001F04B0) = {
#include "data_inc/l12/D_L12_001F04B0.inc"
};

float D_L12_001F0810[] DATA_SECTION(D_L12_001F0810) = {
#include "data_inc/l12/D_L12_001F0810.inc"
};

u32 D_L12_001F0A50[] DATA_SECTION(D_L12_001F0A50) = {
#include "data_inc/l12/D_L12_001F0A50.inc"
};

float D_L12_001F0DB0[] DATA_SECTION(D_L12_001F0DB0) = {
#include "data_inc/l12/D_L12_001F0DB0.inc"
};

float D_L12_001F1160[] DATA_SECTION(D_L12_001F1160) = {
#include "data_inc/l12/D_L12_001F1160.inc"
};

u32 D_L12_001F13D0[] DATA_SECTION(D_L12_001F13D0) = {
#include "data_inc/l12/D_L12_001F13D0.inc"
};

float D_L12_001F1780[] DATA_SECTION(D_L12_001F1780) = {
#include "data_inc/l12/D_L12_001F1780.inc"
};

float D_L12_001F1B30[] DATA_SECTION(D_L12_001F1B30) = {
#include "data_inc/l12/D_L12_001F1B30.inc"
};

u32 D_L12_001F1DA0[] DATA_SECTION(D_L12_001F1DA0) = {
#include "data_inc/l12/D_L12_001F1DA0.inc"
};

float D_L12_001F2150[] DATA_SECTION(D_L12_001F2150) = {
#include "data_inc/l12/D_L12_001F2150.inc"
};

float D_L12_001F2500[] DATA_SECTION(D_L12_001F2500) = {
#include "data_inc/l12/D_L12_001F2500.inc"
};

u32 D_L12_001F2770[] DATA_SECTION(D_L12_001F2770) = {
#include "data_inc/l12/D_L12_001F2770.inc"
};

float D_L12_001F2B20[] DATA_SECTION(D_L12_001F2B20) = {
#include "data_inc/l12/D_L12_001F2B20.inc"
};

float D_L12_001F2ED0[] DATA_SECTION(D_L12_001F2ED0) = {
#include "data_inc/l12/D_L12_001F2ED0.inc"
};

u32 D_L12_001F3140[] DATA_SECTION(D_L12_001F3140) = {
#include "data_inc/l12/D_L12_001F3140.inc"
};

float D_L12_001F34F0[] DATA_SECTION(D_L12_001F34F0) = {
#include "data_inc/l12/D_L12_001F34F0.inc"
};

float D_L12_001F3890[] DATA_SECTION(D_L12_001F3890) = {
#include "data_inc/l12/D_L12_001F3890.inc"
};

u32 D_L12_001F3B00[] DATA_SECTION(D_L12_001F3B00) = {
#include "data_inc/l12/D_L12_001F3B00.inc"
};

float D_L12_001F3EA0[] DATA_SECTION(D_L12_001F3EA0) = {
#include "data_inc/l12/D_L12_001F3EA0.inc"
};

float D_L12_001F4200[] DATA_SECTION(D_L12_001F4200) = {
#include "data_inc/l12/D_L12_001F4200.inc"
};

u32 D_L12_001F4440[] DATA_SECTION(D_L12_001F4440) = {
#include "data_inc/l12/D_L12_001F4440.inc"
};

float D_L12_001F47A0[] DATA_SECTION(D_L12_001F47A0) = {
#include "data_inc/l12/D_L12_001F47A0.inc"
};

float D_L12_001F4A60[] DATA_SECTION(D_L12_001F4A60) = {
#include "data_inc/l12/D_L12_001F4A60.inc"
};

u32 D_L12_001F4C30[] DATA_SECTION(D_L12_001F4C30) = {
#include "data_inc/l12/D_L12_001F4C30.inc"
};

float D_L12_001F4EF0[] DATA_SECTION(D_L12_001F4EF0) = {
#include "data_inc/l12/D_L12_001F4EF0.inc"
};

float D_L12_001F5200[] DATA_SECTION(D_L12_001F5200) = {
#include "data_inc/l12/D_L12_001F5200.inc"
};

u32 D_L12_001F5410[] DATA_SECTION(D_L12_001F5410) = {
#include "data_inc/l12/D_L12_001F5410.inc"
};

u32 level_12_effect_entries[] DATA_SECTION(D_L12_001F5740) = {
#include "data_inc/l12/D_L12_001F5740.inc"
};

u32 water_reservoir_quad_vertex_template[] DATA_SECTION(D_L12_001F5DE0) = {
#include "data_inc/l12/D_L12_001F5DE0.inc"
};

float electric_arc_uvs[] DATA_SECTION(D_L12_001FB7D0) = {
#include "data_inc/l12/D_L12_001FB7D0.inc"
};

float electric_arc_corner_offsets[] DATA_SECTION(D_L12_001FB7F0) = {
#include "data_inc/l12/D_L12_001FB7F0.inc"
};

float electric_arc_copy_rotations[] DATA_SECTION(D_L12_001FB870) = {
#include "data_inc/l12/D_L12_001FB870.inc"
};

int planetbuster_maximus_gun_part_slots[] DATA_SECTION(D_L12_001FB930) = {
#include "data_inc/l12/D_L12_001FB930.inc"
};

int planetbuster_detached_part_ids[17] DATA_SECTION(D_L12_001FB948) = {0};

u32 D_L12_001FB98C DATA_SECTION(D_L12_001FB98C) = 0;

float electric_barrier_base_uvs[] DATA_SECTION(D_L12_001FB990) = {
#include "data_inc/l12/D_L12_001FB990.inc"
};

float electric_barrier_back_corners[] DATA_SECTION(D_L12_001FB9B0) = {
#include "data_inc/l12/D_L12_001FB9B0.inc"
};

float electric_barrier_front_corners[] DATA_SECTION(D_L12_001FB9F0) = {
#include "data_inc/l12/D_L12_001FB9F0.inc"
};

int hoven_scrolling_clipped_vertex_counts[] DATA_SECTION(D_L12_001FBFD0) = {
#include "data_inc/l12/D_L12_001FBFD0.inc"
};

float D_L12_001FC0A0[] DATA_SECTION(D_L12_001FC0A0) = {
#include "data_inc/l12/D_L12_001FC0A0.inc"
};

float D_L12_001FC790[] DATA_SECTION(D_L12_001FC790) = {
#include "data_inc/l12/D_L12_001FC790.inc"
};

float D_L12_001FCCA0[] DATA_SECTION(D_L12_001FCCA0) = {
#include "data_inc/l12/D_L12_001FCCA0.inc"
};

float D_L12_001FD298[] DATA_SECTION(D_L12_001FD298) = {
#include "data_inc/l12/D_L12_001FD298.inc"
};

float D_L12_001FD988[] DATA_SECTION(D_L12_001FD988) = {
#include "data_inc/l12/D_L12_001FD988.inc"
};

float D_L12_001FDA30[] DATA_SECTION(D_L12_001FDA30) = {
#include "data_inc/l12/D_L12_001FDA30.inc"
};

float D_L12_001FE120[] DATA_SECTION(D_L12_001FE120) = {
#include "data_inc/l12/D_L12_001FE120.inc"
};

float D_L12_001FE7D8[] DATA_SECTION(D_L12_001FE7D8) = {
#include "data_inc/l12/D_L12_001FE7D8.inc"
};

float D_L12_001FEEC8[] DATA_SECTION(D_L12_001FEEC8) = {
#include "data_inc/l12/D_L12_001FEEC8.inc"
};

float D_L12_001FF138[] DATA_SECTION(D_L12_001FF138) = {
#include "data_inc/l12/D_L12_001FF138.inc"
};

float D_L12_001FF4A0[] DATA_SECTION(D_L12_001FF4A0) = {
#include "data_inc/l12/D_L12_001FF4A0.inc"
};

float D_L12_001FF940[] DATA_SECTION(D_L12_001FF940) = {
#include "data_inc/l12/D_L12_001FF940.inc"
};

float D_L12_001FFCA0[] DATA_SECTION(D_L12_001FFCA0) = {
#include "data_inc/l12/D_L12_001FFCA0.inc"
};

u8 D_L12_00200000 DATA_SECTION(D_L12_00200000) =
#include "data_inc/l12/D_L12_00200000.inc"
    ;

u8 D_L12_00200001[] DATA_SECTION(D_L12_00200001) = {
#include "data_inc/l12/D_L12_00200001.inc"
};

u8 D_L12_00200003[] DATA_SECTION(D_L12_00200003) = {
#include "data_inc/l12/D_L12_00200003.inc"
};

u8 D_L12_00200010[] DATA_SECTION(D_L12_00200010) = {
#include "data_inc/l12/D_L12_00200010.inc"
};

u8 D_L12_00200013[] DATA_SECTION(D_L12_00200013) = {
#include "data_inc/l12/D_L12_00200013.inc"
};

u8 D_L12_00200016[] DATA_SECTION(D_L12_00200016) = {
#include "data_inc/l12/D_L12_00200016.inc"
};

u8 D_L12_0020001B[] DATA_SECTION(D_L12_0020001B) = {
#include "data_inc/l12/D_L12_0020001B.inc"
};

u8 D_L12_0020001D DATA_SECTION(D_L12_0020001D) =
#include "data_inc/l12/D_L12_0020001D.inc"
    ;

u16 D_L12_0020001E DATA_SECTION(D_L12_0020001E) =
#include "data_inc/l12/D_L12_0020001E.inc"
    ;

u8 D_L12_00200020 DATA_SECTION(D_L12_00200020) =
#include "data_inc/l12/D_L12_00200020.inc"
    ;

u8 D_L12_00200021[] DATA_SECTION(D_L12_00200021) = {
#include "data_inc/l12/D_L12_00200021.inc"
};

u8 D_L12_00200029[] DATA_SECTION(D_L12_00200029) = {
#include "data_inc/l12/D_L12_00200029.inc"
};

float D_L12_002000A0[] DATA_SECTION(D_L12_002000A0) = {
#include "data_inc/l12/D_L12_002000A0.inc"
};

float D_L12_00200100[] DATA_SECTION(D_L12_00200100) = {
#include "data_inc/l12/D_L12_00200100.inc"
};

float D_L12_00200540[] DATA_SECTION(D_L12_00200540) = {
#include "data_inc/l12/D_L12_00200540.inc"
};

float D_L12_002005B0[] DATA_SECTION(D_L12_002005B0) = {
#include "data_inc/l12/D_L12_002005B0.inc"
};

float D_L12_00200A50[] DATA_SECTION(D_L12_00200A50) = {
#include "data_inc/l12/D_L12_00200A50.inc"
};

float D_L12_00200ED0[] DATA_SECTION(D_L12_00200ED0) = {
#include "data_inc/l12/D_L12_00200ED0.inc"
};

float D_L12_00201370[] DATA_SECTION(D_L12_00201370) = {
#include "data_inc/l12/D_L12_00201370.inc"
};

float D_L12_00201510[] DATA_SECTION(D_L12_00201510) = {
#include "data_inc/l12/D_L12_00201510.inc"
};

float D_L12_00201750[] DATA_SECTION(D_L12_00201750) = {
#include "data_inc/l12/D_L12_00201750.inc"
};

u8 D_L12_00201E40[] DATA_SECTION(D_L12_00201E40) = {
#include "data_inc/l12/D_L12_00201E40.inc"
};

u8 D_L12_0020207F DATA_SECTION(D_L12_0020207F) =
#include "data_inc/l12/D_L12_0020207F.inc"
    ;

float D_L12_00202080[] DATA_SECTION(D_L12_00202080) = {
#include "data_inc/l12/D_L12_00202080.inc"
};

float D_L12_00202350[] DATA_SECTION(D_L12_00202350) = {
#include "data_inc/l12/D_L12_00202350.inc"
};

float D_L12_00202948[] DATA_SECTION(D_L12_00202948) = {
#include "data_inc/l12/D_L12_00202948.inc"
};

float D_L12_00203038[] DATA_SECTION(D_L12_00203038) = {
#include "data_inc/l12/D_L12_00203038.inc"
};

float D_L12_002030E0[] DATA_SECTION(D_L12_002030E0) = {
#include "data_inc/l12/D_L12_002030E0.inc"
};

float D_L12_002037D0[] DATA_SECTION(D_L12_002037D0) = {
#include "data_inc/l12/D_L12_002037D0.inc"
};

u32 D_L12_00203E88[] DATA_SECTION(D_L12_00203E88) = {
#include "data_inc/l12/D_L12_00203E88.inc"
};

float D_L12_00204578[] DATA_SECTION(D_L12_00204578) = {
#include "data_inc/l12/D_L12_00204578.inc"
};

float D_L12_002047E8[] DATA_SECTION(D_L12_002047E8) = {
#include "data_inc/l12/D_L12_002047E8.inc"
};

u32 D_L12_00204B48[] DATA_SECTION(D_L12_00204B48) = {
#include "data_inc/l12/D_L12_00204B48.inc"
};

u32 D_L12_00204D98[] DATA_SECTION(D_L12_00204D98) = {
#include "data_inc/l12/D_L12_00204D98.inc"
};

u32 D_L12_00204F48[] DATA_SECTION(D_L12_00204F48) = {
#include "data_inc/l12/D_L12_00204F48.inc"
};

u32 D_L12_00205148[] DATA_SECTION(D_L12_00205148) = {
#include "data_inc/l12/D_L12_00205148.inc"
};

u32 D_L12_00205398[] DATA_SECTION(D_L12_00205398) = {
#include "data_inc/l12/D_L12_00205398.inc"
};

u32 D_L12_002053D0[] DATA_SECTION(D_L12_002053D0) = {
#include "data_inc/l12/D_L12_002053D0.inc"
};

u32 D_L12_00205620[] DATA_SECTION(D_L12_00205620) = {
#include "data_inc/l12/D_L12_00205620.inc"
};

u32 D_L12_00205860[] DATA_SECTION(D_L12_00205860) = {
#include "data_inc/l12/D_L12_00205860.inc"
};

u32 D_L12_002058B0[] DATA_SECTION(D_L12_002058B0) = {
#include "data_inc/l12/D_L12_002058B0.inc"
};

u32 D_L12_00205AB0[] DATA_SECTION(D_L12_00205AB0) = {
#include "data_inc/l12/D_L12_00205AB0.inc"
};

u32 D_L12_00205B80[] DATA_SECTION(D_L12_00205B80) = {
#include "data_inc/l12/D_L12_00205B80.inc"
};

int hoven_scrolling_clipped_vertex_position_tables[] DATA_SECTION(D_L12_00205CA0) = {
#include "data_inc/l12/D_L12_00205CA0.inc"
};

int hoven_scrolling_clipped_base_uv_tables[] DATA_SECTION(D_L12_00205CC8) = {
#include "data_inc/l12/D_L12_00205CC8.inc"
};

int hoven_scrolling_clipped_vertex_color_tables[] DATA_SECTION(D_L12_00205D18) = {
#include "data_inc/l12/D_L12_00205D18.inc"
};

int hoven_scrolling_vertex_counts[] DATA_SECTION(D_L12_00205D40) = {
#include "data_inc/l12/D_L12_00205D40.inc"
};

float D_L12_00205DB0[] DATA_SECTION(D_L12_00205DB0) = {
#include "data_inc/l12/D_L12_00205DB0.inc"
};

float D_L12_00205E40[] DATA_SECTION(D_L12_00205E40) = {
#include "data_inc/l12/D_L12_00205E40.inc"
};

float D_L12_00206020[] DATA_SECTION(D_L12_00206020) = {
#include "data_inc/l12/D_L12_00206020.inc"
};

float D_L12_00206510[] DATA_SECTION(D_L12_00206510) = {
#include "data_inc/l12/D_L12_00206510.inc"
};

float D_L12_00206C00[] DATA_SECTION(D_L12_00206C00) = {
#include "data_inc/l12/D_L12_00206C00.inc"
};

float D_L12_00206D90[] DATA_SECTION(D_L12_00206D90) = {
#include "data_inc/l12/D_L12_00206D90.inc"
};

float D_L12_00206DF0[] DATA_SECTION(D_L12_00206DF0) = {
#include "data_inc/l12/D_L12_00206DF0.inc"
};

float D_L12_00206F30[] DATA_SECTION(D_L12_00206F30) = {
#include "data_inc/l12/D_L12_00206F30.inc"
};

float D_L12_00207280[] DATA_SECTION(D_L12_00207280) = {
#include "data_inc/l12/D_L12_00207280.inc"
};

float D_L12_00207720[] DATA_SECTION(D_L12_00207720) = {
#include "data_inc/l12/D_L12_00207720.inc"
};

float D_L12_00207828[] DATA_SECTION(D_L12_00207828) = {
#include "data_inc/l12/D_L12_00207828.inc"
};

u32 D_L12_002078B8[] DATA_SECTION(D_L12_002078B8) = {
#include "data_inc/l12/D_L12_002078B8.inc"
};

u32 D_L12_00207A98[] DATA_SECTION(D_L12_00207A98) = {
#include "data_inc/l12/D_L12_00207A98.inc"
};

float D_L12_00207F88[] DATA_SECTION(D_L12_00207F88) = {
#include "data_inc/l12/D_L12_00207F88.inc"
};

float D_L12_00208080[] DATA_SECTION(D_L12_00208080) = {
#include "data_inc/l12/D_L12_00208080.inc"
};

float D_L12_00208678[] DATA_SECTION(D_L12_00208678) = {
#include "data_inc/l12/D_L12_00208678.inc"
};

int D_L12_00208808[] DATA_SECTION(D_L12_00208808) = {
#include "data_inc/l12/D_L12_00208808.inc"
};

int D_L12_00208838[] DATA_SECTION(D_L12_00208838) = {
#include "data_inc/l12/D_L12_00208838.inc"
};

int D_L12_002088D8[] DATA_SECTION(D_L12_002088D8) = {
#include "data_inc/l12/D_L12_002088D8.inc"
};

int D_L12_00208A80[] DATA_SECTION(D_L12_00208A80) = {
#include "data_inc/l12/D_L12_00208A80.inc"
};

u32 D_L12_00208CD0[] DATA_SECTION(D_L12_00208CD0) = {
#include "data_inc/l12/D_L12_00208CD0.inc"
};

int *hoven_scrolling_color_tables[] DATA_SECTION(D_L12_00208DA0) = {
#include "data_inc/l12/D_L12_00208DA0.inc"
};

u32 hoven_scrolling_clipped_scrolled_uv_buffer[] DATA_SECTION(D_L12_00208DC0) = {
#include "data_inc/l12/D_L12_00208DC0.inc"
};

u32 D_L12_0020A7FC DATA_SECTION(D_L12_0020A7FC) = 0;

u32 D_L12_0020AA0C DATA_SECTION(D_L12_0020AA0C) = 0;

u32 D_L12_0020AA54[] DATA_SECTION(D_L12_0020AA54) = {
#include "data_inc/l12/D_L12_0020AA54.inc"
};

u32 D_L12_0020ACDC[] DATA_SECTION(D_L12_0020ACDC) = {
#include "data_inc/l12/D_L12_0020ACDC.inc"
};

char D_L12_0020B340[24] DATA_SECTION(D_L12_0020B340) =
#include "data_inc/l12/D_L12_0020B340.inc"
    ;

char D_L12_0020B358[24] DATA_SECTION(D_L12_0020B358) =
#include "data_inc/l12/D_L12_0020B358.inc"
    ;

char D_L12_0020B370[24] DATA_SECTION(D_L12_0020B370) =
#include "data_inc/l12/D_L12_0020B370.inc"
    ;

char D_L12_0020B388[24] DATA_SECTION(D_L12_0020B388) =
#include "data_inc/l12/D_L12_0020B388.inc"
    ;

char D_L12_0020B3A0[24] DATA_SECTION(D_L12_0020B3A0) =
#include "data_inc/l12/D_L12_0020B3A0.inc"
    ;

char D_L12_0020B3B8[24] DATA_SECTION(D_L12_0020B3B8) =
#include "data_inc/l12/D_L12_0020B3B8.inc"
    ;

char D_L12_0020B3D0[24] DATA_SECTION(D_L12_0020B3D0) =
#include "data_inc/l12/D_L12_0020B3D0.inc"
    ;

char D_L12_0020B3E8[24] DATA_SECTION(D_L12_0020B3E8) =
#include "data_inc/l12/D_L12_0020B3E8.inc"
    ;

char D_L12_0020B400[24] DATA_SECTION(D_L12_0020B400) =
#include "data_inc/l12/D_L12_0020B400.inc"
    ;

char D_L12_0020B418[32] DATA_SECTION(D_L12_0020B418) =
#include "data_inc/l12/D_L12_0020B418.inc"
    ;

u32 D_L12_0020B438[] DATA_SECTION(D_L12_0020B438) = {
#include "data_inc/l12/D_L12_0020B438.inc"
};

u32 water_tile_limit_message[] DATA_SECTION(D_L12_0020BF80) = {
#include "data_inc/l12/D_L12_0020BF80.inc"
};

u32 D_L12_0020C778[2] DATA_SECTION(D_L12_0020C778) = {0};

u32 D_L12_0020C794[] DATA_SECTION(D_L12_0020C794) = {
#include "data_inc/l12/D_L12_0020C794.inc"
};

u32 D_L12_0020C7E8[] DATA_SECTION(D_L12_0020C7E8) = {
#include "data_inc/l12/D_L12_0020C7E8.inc"
};

u32 D_L12_0020C84C[] DATA_SECTION(D_L12_0020C84C) = {
#include "data_inc/l12/D_L12_0020C84C.inc"
};

u32 D_L12_0020CCE4[3] DATA_SECTION(D_L12_0020CCE4) = {0};

u32 D_L12_0020CD04[3] DATA_SECTION(D_L12_0020CD04) = {0};

u32 D_L12_0020CD28[] DATA_SECTION(D_L12_0020CD28) = {
#include "data_inc/l12/D_L12_0020CD28.inc"
};
