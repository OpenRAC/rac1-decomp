/* Level 16 (Kalebo III), its data records
   data: 0x00166480 to 0x001E8BE0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_speed_step.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L16_00166480[] DATA_SECTION(D_L16_00166480) = {
#include "data_inc/l16/D_L16_00166480.inc"
};

u32 l16_camera[80] DATA_SECTION(D_L16_00167100) = {0};

u32 kalebo3_camera_pos[6] DATA_SECTION(D_L16_00167240) = {0};

float kalebo3_camera_yaw[126] DATA_SECTION(D_L16_00167258) = {0};

u32 D_L16_00167450[] DATA_SECTION(D_L16_00167450) = {
#include "data_inc/l16/D_L16_00167450.inc"
};

u32 D_L16_0016A4C0[] DATA_SECTION(D_L16_0016A4C0) = {
#include "data_inc/l16/D_L16_0016A4C0.inc"
};

int kalebo3_render_setup_packet_default[] DATA_SECTION(D_L16_0016CC00) = {
#include "data_inc/l16/D_L16_0016CC00.inc"
};

u32 kalebo3_cutscene_state[12] DATA_SECTION(D_L16_0016CCE0) = {0};

int kalebo3_cutscene_scene[] DATA_SECTION(D_L16_0016CD10) = {
#include "data_inc/l16/D_L16_0016CD10.inc"
};

u8 D_L16_00170000 DATA_SECTION(D_L16_00170000) = 0;

u8 D_L16_00170001[2] DATA_SECTION(D_L16_00170001) = {0};

u8 D_L16_00170003[4] DATA_SECTION(D_L16_00170003) = {0};

u8 D_L16_00170007[8] DATA_SECTION(D_L16_00170007) = {0};

u8 D_L16_0017000F[3] DATA_SECTION(D_L16_0017000F) = {0};

u8 D_L16_00170012[3] DATA_SECTION(D_L16_00170012) = {0};

u8 D_L16_00170015[2] DATA_SECTION(D_L16_00170015) = {0};

u8 D_L16_00170017[2] DATA_SECTION(D_L16_00170017) = {0};

u8 D_L16_00170019[9] DATA_SECTION(D_L16_00170019) = {0};

u8 D_L16_00170022[31] DATA_SECTION(D_L16_00170022) = {0};

u8 D_L16_00170041[] DATA_SECTION(D_L16_00170041) = {
#include "data_inc/l16/D_L16_00170041.inc"
};

u32 kalebo3_coll_hit[6] DATA_SECTION(D_L16_001742C0) = {0};

u32 kalebo3_coll_hit_moby[2] DATA_SECTION(D_L16_001742D8) = {0};

u32 kalebo3_coll_hit_point[4] DATA_SECTION(D_L16_001742E0) = {0};

u32 kalebo3_coll_resolved_pos[4] DATA_SECTION(D_L16_001742F0) = {0};

u32 D_L16_00174300[4128] DATA_SECTION(D_L16_00174300) = {0};

u32 kalebo3_coll_sphere_moby_hits[] DATA_SECTION(D_L16_00178380) = {
#include "data_inc/l16/D_L16_00178380.inc"
};

float kalebo3_hoverboard_trick_pivots[] DATA_SECTION(D_L16_00179C60) = {
#include "data_inc/l16/D_L16_00179C60.inc"
};

HeroIdleFidget kalebo3_idle_fidgets[] DATA_SECTION(D_L16_00179D70) = {
#include "data_inc/l16/D_L16_00179D70.inc"
};

u32 kalebo3_item_defs[] DATA_SECTION(D_L16_00179FA0) = {
#include "data_inc/l16/D_L16_00179FA0.inc"
};

u32 kalebo3_hero_joint_eases[24] DATA_SECTION(D_L16_0017AB60) = {0};

u32 kalebo3_hero_lean_angles[] DATA_SECTION(D_L16_0017ABC0) = {
#include "data_inc/l16/D_L16_0017ABC0.inc"
};

HeroAttack kalebo3_attack_records[] DATA_SECTION(D_L16_0017C108) = {
#include "data_inc/l16/D_L16_0017C108.inc"
};
DATA_ALIGNMENT(D_L16_0017C108, u32);

HeroSpeedStep kalebo3_hero_speed_steps[] DATA_SECTION(D_L16_0017C298) = {
#include "data_inc/l16/D_L16_0017C298.inc"
};

u32 kalebo3_hero_run_jump_anim_ids[] DATA_SECTION(D_L16_0017C2B8) = {
#include "data_inc/l16/D_L16_0017C2B8.inc"
};

float kalebo3_hero_anim_blend_curves[] DATA_SECTION(D_L16_0017C2D0) = {
#include "data_inc/l16/D_L16_0017C2D0.inc"
};

HeroVelocityKey kalebo3_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L16_0017C400) = {
#include "data_inc/l16/D_L16_0017C400.inc"
};
DATA_ALIGNMENT(D_L16_0017C400, u32);

HeroVelocityKey kalebo3_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L16_0017C440) = {
#include "data_inc/l16/D_L16_0017C440.inc"
};

u32 kalebo3_hero_swim_speed_by_frame[] DATA_SECTION(D_L16_0017C4A0) = {
#include "data_inc/l16/D_L16_0017C4A0.inc"
};

HudRingSlot D_L16_0017DFC0[] DATA_SECTION(D_L16_0017DFC0) = {
#include "data_inc/l16/D_L16_0017DFC0.inc"
};

u32 D_L16_0017E0A0[] DATA_SECTION(D_L16_0017E0A0) = {
#include "data_inc/l16/D_L16_0017E0A0.inc"
};

u8 D_L16_00180000[5] DATA_SECTION(D_L16_00180000) = {0};

u8 D_L16_00180005[3] DATA_SECTION(D_L16_00180005) = {0};

u16 D_L16_00180008[3] DATA_SECTION(D_L16_00180008) = {0};

u8 D_L16_0018000E[5] DATA_SECTION(D_L16_0018000E) = {0};

u8 D_L16_00180013[5] DATA_SECTION(D_L16_00180013) = {0};

u16 D_L16_00180018 DATA_SECTION(D_L16_00180018) = 0;

u16 D_L16_0018001A[4] DATA_SECTION(D_L16_0018001A) = {0};

u16 D_L16_00180022[11] DATA_SECTION(D_L16_00180022) = {0};

u32 D_L16_00180038[] DATA_SECTION(D_L16_00180038) = {
#include "data_inc/l16/D_L16_00180038.inc"
};

Mission D_L16_00185140[] DATA_SECTION(D_L16_00185140) = {
#include "data_inc/l16/D_L16_00185140.inc"
};

MapIcon D_L16_00185190[] DATA_SECTION(D_L16_00185190) = {
#include "data_inc/l16/D_L16_00185190.inc"
};

Mission D_L16_001851E0[] DATA_SECTION(D_L16_001851E0) = {
#include "data_inc/l16/D_L16_001851E0.inc"
};

MapIcon D_L16_001852A8[] DATA_SECTION(D_L16_001852A8) = {
#include "data_inc/l16/D_L16_001852A8.inc"
};

Mission D_L16_00185370[] DATA_SECTION(D_L16_00185370) = {
#include "data_inc/l16/D_L16_00185370.inc"
};

MapIcon D_L16_00185460[] DATA_SECTION(D_L16_00185460) = {
#include "data_inc/l16/D_L16_00185460.inc"
};

Mission D_L16_00185578[] DATA_SECTION(D_L16_00185578) = {
#include "data_inc/l16/D_L16_00185578.inc"
};

MapIcon D_L16_001856E0[] DATA_SECTION(D_L16_001856E0) = {
#include "data_inc/l16/D_L16_001856E0.inc"
};

Mission D_L16_001858E8[] DATA_SECTION(D_L16_001858E8) = {
#include "data_inc/l16/D_L16_001858E8.inc"
};

MapIcon D_L16_00185960[] DATA_SECTION(D_L16_00185960) = {
#include "data_inc/l16/D_L16_00185960.inc"
};

Mission D_L16_00185A00[] DATA_SECTION(D_L16_00185A00) = {
#include "data_inc/l16/D_L16_00185A00.inc"
};

MapIcon D_L16_00185AF0[] DATA_SECTION(D_L16_00185AF0) = {
#include "data_inc/l16/D_L16_00185AF0.inc"
};

Mission D_L16_00185C08[] DATA_SECTION(D_L16_00185C08) = {
#include "data_inc/l16/D_L16_00185C08.inc"
};

MapIcon D_L16_00185D48[] DATA_SECTION(D_L16_00185D48) = {
#include "data_inc/l16/D_L16_00185D48.inc"
};

Mission D_L16_00185E60[] DATA_SECTION(D_L16_00185E60) = {
#include "data_inc/l16/D_L16_00185E60.inc"
};

MapIcon D_L16_00185F00[] DATA_SECTION(D_L16_00185F00) = {
#include "data_inc/l16/D_L16_00185F00.inc"
};

Mission D_L16_00185FA0[] DATA_SECTION(D_L16_00185FA0) = {
#include "data_inc/l16/D_L16_00185FA0.inc"
};

MapIcon D_L16_001860E0[] DATA_SECTION(D_L16_001860E0) = {
#include "data_inc/l16/D_L16_001860E0.inc"
};

Mission D_L16_00186248[] DATA_SECTION(D_L16_00186248) = {
#include "data_inc/l16/D_L16_00186248.inc"
};

MapIcon D_L16_00186298[] DATA_SECTION(D_L16_00186298) = {
#include "data_inc/l16/D_L16_00186298.inc"
};

Mission D_L16_00186310[] DATA_SECTION(D_L16_00186310) = {
#include "data_inc/l16/D_L16_00186310.inc"
};

MapIcon D_L16_001864A0[] DATA_SECTION(D_L16_001864A0) = {
#include "data_inc/l16/D_L16_001864A0.inc"
};

Mission D_L16_001865E0[] DATA_SECTION(D_L16_001865E0) = {
#include "data_inc/l16/D_L16_001865E0.inc"
};

MapIcon D_L16_00186748[] DATA_SECTION(D_L16_00186748) = {
#include "data_inc/l16/D_L16_00186748.inc"
};

Mission D_L16_001868D8[] DATA_SECTION(D_L16_001868D8) = {
#include "data_inc/l16/D_L16_001868D8.inc"
};

MapIcon D_L16_001869C8[] DATA_SECTION(D_L16_001869C8) = {
#include "data_inc/l16/D_L16_001869C8.inc"
};

Mission D_L16_00186AB8[] DATA_SECTION(D_L16_00186AB8) = {
#include "data_inc/l16/D_L16_00186AB8.inc"
};

MapIcon D_L16_00186B30[] DATA_SECTION(D_L16_00186B30) = {
#include "data_inc/l16/D_L16_00186B30.inc"
};

Mission D_L16_00186BD0[] DATA_SECTION(D_L16_00186BD0) = {
#include "data_inc/l16/D_L16_00186BD0.inc"
};

MapIcon D_L16_00186D10[] DATA_SECTION(D_L16_00186D10) = {
#include "data_inc/l16/D_L16_00186D10.inc"
};

Mission D_L16_00186E28[] DATA_SECTION(D_L16_00186E28) = {
#include "data_inc/l16/D_L16_00186E28.inc"
};

MapIcon D_L16_00186F40[] DATA_SECTION(D_L16_00186F40) = {
#include "data_inc/l16/D_L16_00186F40.inc"
};

Mission D_L16_00187030[] DATA_SECTION(D_L16_00187030) = {
#include "data_inc/l16/D_L16_00187030.inc"
};

MapIcon D_L16_00187148[] DATA_SECTION(D_L16_00187148) = {
#include "data_inc/l16/D_L16_00187148.inc"
};

Mission D_L16_00187210[] DATA_SECTION(D_L16_00187210) = {
#include "data_inc/l16/D_L16_00187210.inc"
};

MapIcon D_L16_00187288[] DATA_SECTION(D_L16_00187288) = {
#include "data_inc/l16/D_L16_00187288.inc"
};

Mission D_L16_00187328[] DATA_SECTION(D_L16_00187328) = {
#include "data_inc/l16/D_L16_00187328.inc"
};

u32 D_L16_00187378[] DATA_SECTION(D_L16_00187378) = {
#include "data_inc/l16/D_L16_00187378.inc"
};

u16 D_L16_00190000 DATA_SECTION(D_L16_00190000) = 0;

u8 D_L16_00190002[3] DATA_SECTION(D_L16_00190002) = {0};

u8 D_L16_00190005 DATA_SECTION(D_L16_00190005) = 0;

u8 D_L16_00190006[7] DATA_SECTION(D_L16_00190006) = {0};

u8 D_L16_0019000D[7] DATA_SECTION(D_L16_0019000D) = {0};

u8 D_L16_00190014[3] DATA_SECTION(D_L16_00190014) = {0};

u8 D_L16_00190017[2] DATA_SECTION(D_L16_00190017) = {0};

u8 D_L16_00190019[8] DATA_SECTION(D_L16_00190019) = {0};

u8 D_L16_00190021[15] DATA_SECTION(D_L16_00190021) = {0};

u8 D_L16_00190030[9] DATA_SECTION(D_L16_00190030) = {0};

u8 D_L16_00190039[65479] DATA_SECTION(D_L16_00190039) = {0};

u16 D_L16_001A0000[3] DATA_SECTION(D_L16_001A0000) = {0};

u8 D_L16_001A0006[3] DATA_SECTION(D_L16_001A0006) = {0};

u8 D_L16_001A0009[8] DATA_SECTION(D_L16_001A0009) = {0};

u8 D_L16_001A0011[9] DATA_SECTION(D_L16_001A0011) = {0};

u16 D_L16_001A001A DATA_SECTION(D_L16_001A001A) = 0;

u32 D_L16_001A001C[2] DATA_SECTION(D_L16_001A001C) = {0};

u8 D_L16_001A0024 DATA_SECTION(D_L16_001A0024) = 0;

u8 D_L16_001A0025[10] DATA_SECTION(D_L16_001A0025) = {0};

u8 D_L16_001A002F[49041] DATA_SECTION(D_L16_001A002F) = {0};

u32 kalebo3_moby_groups[4112] DATA_SECTION(D_L16_001ABFC0) = {0};

u16 D_L16_001B0000 DATA_SECTION(D_L16_001B0000) = 0;

u8 D_L16_001B0002[5] DATA_SECTION(D_L16_001B0002) = {0};

u8 D_L16_001B0007[4] DATA_SECTION(D_L16_001B0007) = {0};

u8 D_L16_001B000B[14] DATA_SECTION(D_L16_001B000B) = {0};

u8 D_L16_001B0019[2] DATA_SECTION(D_L16_001B0019) = {0};

u8 D_L16_001B001B[5] DATA_SECTION(D_L16_001B001B) = {0};

u16 D_L16_001B0020[3] DATA_SECTION(D_L16_001B0020) = {0};

u16 D_L16_001B0026[] DATA_SECTION(D_L16_001B0026) = {
#include "data_inc/l16/D_L16_001B0026.inc"
};

u32 kalebo3_paths[240] DATA_SECTION(D_L16_001B0C30) = {0};

DialogStep D_L16_001B0FF0[] DATA_SECTION(D_L16_001B0FF0) = {
#include "data_inc/l16/D_L16_001B0FF0.inc"
};
DATA_ALIGNMENT(D_L16_001B0FF0, u32);

DialogStep D_L16_001B1080[] DATA_SECTION(D_L16_001B1080) = {
#include "data_inc/l16/D_L16_001B1080.inc"
};
DATA_ALIGNMENT(D_L16_001B1080, u32);

DialogStep D_L16_001B1110[] DATA_SECTION(D_L16_001B1110) = {
#include "data_inc/l16/D_L16_001B1110.inc"
};
DATA_ALIGNMENT(D_L16_001B1110, u32);

DialogStep D_L16_001B1168[] DATA_SECTION(D_L16_001B1168) = {
#include "data_inc/l16/D_L16_001B1168.inc"
};
DATA_ALIGNMENT(D_L16_001B1168, u32);

DialogStep D_L16_001B11C0[] DATA_SECTION(D_L16_001B11C0) = {
#include "data_inc/l16/D_L16_001B11C0.inc"
};
DATA_ALIGNMENT(D_L16_001B11C0, u32);

DialogStep D_L16_001B1218[] DATA_SECTION(D_L16_001B1218) = {
#include "data_inc/l16/D_L16_001B1218.inc"
};
DATA_ALIGNMENT(D_L16_001B1218, u32);

DialogStep D_L16_001B1270[] DATA_SECTION(D_L16_001B1270) = {
#include "data_inc/l16/D_L16_001B1270.inc"
};

DialogStep D_L16_001B12E0[] DATA_SECTION(D_L16_001B12E0) = {
#include "data_inc/l16/D_L16_001B12E0.inc"
};

DialogStep D_L16_001B1350[] DATA_SECTION(D_L16_001B1350) = {
#include "data_inc/l16/D_L16_001B1350.inc"
};
DATA_ALIGNMENT(D_L16_001B1350, u32);

DialogStep D_L16_001B13E0[] DATA_SECTION(D_L16_001B13E0) = {
#include "data_inc/l16/D_L16_001B13E0.inc"
};

DialogStep D_L16_001B1488[] DATA_SECTION(D_L16_001B1488) = {
#include "data_inc/l16/D_L16_001B1488.inc"
};
DATA_ALIGNMENT(D_L16_001B1488, u32);

DialogStep D_L16_001B1518[] DATA_SECTION(D_L16_001B1518) = {
#include "data_inc/l16/D_L16_001B1518.inc"
};
DATA_ALIGNMENT(D_L16_001B1518, u32);

DialogStep D_L16_001B1570[] DATA_SECTION(D_L16_001B1570) = {
#include "data_inc/l16/D_L16_001B1570.inc"
};

DialogStep D_L16_001B15E0[] DATA_SECTION(D_L16_001B15E0) = {
#include "data_inc/l16/D_L16_001B15E0.inc"
};
DATA_ALIGNMENT(D_L16_001B15E0, u32);

DialogStep D_L16_001B1670[] DATA_SECTION(D_L16_001B1670) = {
#include "data_inc/l16/D_L16_001B1670.inc"
};
DATA_ALIGNMENT(D_L16_001B1670, u32);

DialogStep D_L16_001B1700[] DATA_SECTION(D_L16_001B1700) = {
#include "data_inc/l16/D_L16_001B1700.inc"
};
DATA_ALIGNMENT(D_L16_001B1700, u32);

DialogStep D_L16_001B1758[] DATA_SECTION(D_L16_001B1758) = {
#include "data_inc/l16/D_L16_001B1758.inc"
};
DATA_ALIGNMENT(D_L16_001B1758, u32);

DialogStep D_L16_001B17B0[] DATA_SECTION(D_L16_001B17B0) = {
#include "data_inc/l16/D_L16_001B17B0.inc"
};
DATA_ALIGNMENT(D_L16_001B17B0, u32);

DialogStep D_L16_001B1808[] DATA_SECTION(D_L16_001B1808) = {
#include "data_inc/l16/D_L16_001B1808.inc"
};
DATA_ALIGNMENT(D_L16_001B1808, u32);

DialogStep D_L16_001B1860 DATA_SECTION(D_L16_001B1860) = {
#include "data_inc/l16/D_L16_001B1860.inc"
};
DATA_ALIGNMENT(D_L16_001B1860, u32);

DialogStep D_L16_001B1880[] DATA_SECTION(D_L16_001B1880) = {
#include "data_inc/l16/D_L16_001B1880.inc"
};
DATA_ALIGNMENT(D_L16_001B1880, u32);

DialogStep D_L16_001B1910[] DATA_SECTION(D_L16_001B1910) = {
#include "data_inc/l16/D_L16_001B1910.inc"
};
DATA_ALIGNMENT(D_L16_001B1910, u32);

DialogStep D_L16_001B19A0[] DATA_SECTION(D_L16_001B19A0) = {
#include "data_inc/l16/D_L16_001B19A0.inc"
};

DialogStep D_L16_001B19D8 DATA_SECTION(D_L16_001B19D8) = {
#include "data_inc/l16/D_L16_001B19D8.inc"
};
DATA_ALIGNMENT(D_L16_001B19D8, u32);

DialogStep D_L16_001B19F8[] DATA_SECTION(D_L16_001B19F8) = {
#include "data_inc/l16/D_L16_001B19F8.inc"
};
DATA_ALIGNMENT(D_L16_001B19F8, u32);

DialogStep D_L16_001B1A88[] DATA_SECTION(D_L16_001B1A88) = {
#include "data_inc/l16/D_L16_001B1A88.inc"
};
DATA_ALIGNMENT(D_L16_001B1A88, u32);

DialogStep D_L16_001B1AE0[] DATA_SECTION(D_L16_001B1AE0) = {
#include "data_inc/l16/D_L16_001B1AE0.inc"
};
DATA_ALIGNMENT(D_L16_001B1AE0, u32);

DialogStep D_L16_001B1B38[] DATA_SECTION(D_L16_001B1B38) = {
#include "data_inc/l16/D_L16_001B1B38.inc"
};
DATA_ALIGNMENT(D_L16_001B1B38, u32);

DialogStep D_L16_001B1B90[] DATA_SECTION(D_L16_001B1B90) = {
#include "data_inc/l16/D_L16_001B1B90.inc"
};
DATA_ALIGNMENT(D_L16_001B1B90, u32);

DialogStep D_L16_001B1BE8[] DATA_SECTION(D_L16_001B1BE8) = {
#include "data_inc/l16/D_L16_001B1BE8.inc"
};
DATA_ALIGNMENT(D_L16_001B1BE8, u32);

DialogStep D_L16_001B1C40[] DATA_SECTION(D_L16_001B1C40) = {
#include "data_inc/l16/D_L16_001B1C40.inc"
};
DATA_ALIGNMENT(D_L16_001B1C40, u32);

DialogStep D_L16_001B1C98[] DATA_SECTION(D_L16_001B1C98) = {
#include "data_inc/l16/D_L16_001B1C98.inc"
};
DATA_ALIGNMENT(D_L16_001B1C98, u32);

DialogStep D_L16_001B1CF0[] DATA_SECTION(D_L16_001B1CF0) = {
#include "data_inc/l16/D_L16_001B1CF0.inc"
};
DATA_ALIGNMENT(D_L16_001B1CF0, u32);

DialogStep D_L16_001B1D48[] DATA_SECTION(D_L16_001B1D48) = {
#include "data_inc/l16/D_L16_001B1D48.inc"
};
DATA_ALIGNMENT(D_L16_001B1D48, u32);

u32 D_L16_001B1DA0[] DATA_SECTION(D_L16_001B1DA0) = {
#include "data_inc/l16/D_L16_001B1DA0.inc"
};

u32 kalebo3_part_type23_textures[] DATA_SECTION(D_L16_001B285C) = {
#include "data_inc/l16/D_L16_001B285C.inc"
};

u32 D_L16_001B2B78[] DATA_SECTION(D_L16_001B2B78) = {
#include "data_inc/l16/D_L16_001B2B78.inc"
};

MenuTextItem D_L16_001B2BF8[] DATA_SECTION(D_L16_001B2BF8) = {
#include "data_inc/l16/D_L16_001B2BF8.inc"
};
DATA_ALIGNMENT(D_L16_001B2BF8, u32);

MenuListScreen D_L16_001B2C20 DATA_SECTION(D_L16_001B2C20) = {
#include "data_inc/l16/D_L16_001B2C20.inc"
};

char D_L16_001B2C70[24] DATA_SECTION(D_L16_001B2C70) =
#include "data_inc/l16/D_L16_001B2C70.inc"
    ;

MenuTextItem D_L16_001B2C88[] DATA_SECTION(D_L16_001B2C88) = {
#include "data_inc/l16/D_L16_001B2C88.inc"
};

MenuListScreen D_L16_001B2CB8 DATA_SECTION(D_L16_001B2CB8) = {
#include "data_inc/l16/D_L16_001B2CB8.inc"
};

MenuPage D_L16_001B2D08 DATA_SECTION(D_L16_001B2D08) = {
#include "data_inc/l16/D_L16_001B2D08.inc"
};

MenuTextItem D_L16_001B2D90[] DATA_SECTION(D_L16_001B2D90) = {
#include "data_inc/l16/D_L16_001B2D90.inc"
};

MenuTextItem D_L16_001B2DA8[] DATA_SECTION(D_L16_001B2DA8) = {
#include "data_inc/l16/D_L16_001B2DA8.inc"
};

MenuTextItem D_L16_001B2DC0[] DATA_SECTION(D_L16_001B2DC0) = {
#include "data_inc/l16/D_L16_001B2DC0.inc"
};

MenuTextItem D_L16_001B2DD8[] DATA_SECTION(D_L16_001B2DD8) = {
#include "data_inc/l16/D_L16_001B2DD8.inc"
};

MenuTextItem D_L16_001B2DF0[] DATA_SECTION(D_L16_001B2DF0) = {
#include "data_inc/l16/D_L16_001B2DF0.inc"
};

MenuTextItem D_L16_001B2E08[] DATA_SECTION(D_L16_001B2E08) = {
#include "data_inc/l16/D_L16_001B2E08.inc"
};

MenuTextItem D_L16_001B2E20[] DATA_SECTION(D_L16_001B2E20) = {
#include "data_inc/l16/D_L16_001B2E20.inc"
};

MenuListScreen D_L16_001B2E38 DATA_SECTION(D_L16_001B2E38) = {
#include "data_inc/l16/D_L16_001B2E38.inc"
};

MenuListScreen D_L16_001B2E88 DATA_SECTION(D_L16_001B2E88) = {
#include "data_inc/l16/D_L16_001B2E88.inc"
};

MenuListScreen D_L16_001B2ED8 DATA_SECTION(D_L16_001B2ED8) = {
#include "data_inc/l16/D_L16_001B2ED8.inc"
};

MenuListScreen D_L16_001B2F28 DATA_SECTION(D_L16_001B2F28) = {
#include "data_inc/l16/D_L16_001B2F28.inc"
};

MenuListScreen D_L16_001B2F78 DATA_SECTION(D_L16_001B2F78) = {
#include "data_inc/l16/D_L16_001B2F78.inc"
};

MenuListScreen D_L16_001B2FC8 DATA_SECTION(D_L16_001B2FC8) = {
#include "data_inc/l16/D_L16_001B2FC8.inc"
};

MenuListScreen D_L16_001B3018 DATA_SECTION(D_L16_001B3018) = {
#include "data_inc/l16/D_L16_001B3018.inc"
};

MenuPage D_L16_001B3068 DATA_SECTION(D_L16_001B3068) = {
#include "data_inc/l16/D_L16_001B3068.inc"
};

MenuLabelScreen D_L16_001B30F0 DATA_SECTION(D_L16_001B30F0) = {
#include "data_inc/l16/D_L16_001B30F0.inc"
};

MenuLabelScreen D_L16_001B3148 DATA_SECTION(D_L16_001B3148) = {
#include "data_inc/l16/D_L16_001B3148.inc"
};

MenuLabelScreen D_L16_001B31A0 DATA_SECTION(D_L16_001B31A0) = {
#include "data_inc/l16/D_L16_001B31A0.inc"
};

MenuLabelScreen D_L16_001B31F8 DATA_SECTION(D_L16_001B31F8) = {
#include "data_inc/l16/D_L16_001B31F8.inc"
};

MenuLabelScreen D_L16_001B3250 DATA_SECTION(D_L16_001B3250) = {
#include "data_inc/l16/D_L16_001B3250.inc"
};

MenuLabelScreen D_L16_001B32A8 DATA_SECTION(D_L16_001B32A8) = {
#include "data_inc/l16/D_L16_001B32A8.inc"
};

u32 D_L16_001B3300[] DATA_SECTION(D_L16_001B3300) = {
#include "data_inc/l16/D_L16_001B3300.inc"
};

u32 D_L16_001B3368[] DATA_SECTION(D_L16_001B3368) = {
#include "data_inc/l16/D_L16_001B3368.inc"
};

u32 D_L16_001B33D0[] DATA_SECTION(D_L16_001B33D0) = {
#include "data_inc/l16/D_L16_001B33D0.inc"
};

u32 D_L16_001B3438[] DATA_SECTION(D_L16_001B3438) = {
#include "data_inc/l16/D_L16_001B3438.inc"
};

MenuGridCell D_L16_001B34A0[] DATA_SECTION(D_L16_001B34A0) = {
#include "data_inc/l16/D_L16_001B34A0.inc"
};
DATA_ALIGNMENT(D_L16_001B34A0, u32);

MenuGridCell D_L16_001B34E0[] DATA_SECTION(D_L16_001B34E0) = {
#include "data_inc/l16/D_L16_001B34E0.inc"
};
DATA_ALIGNMENT(D_L16_001B34E0, u16);

MenuGridCell D_L16_001B3500[] DATA_SECTION(D_L16_001B3500) = {
#include "data_inc/l16/D_L16_001B3500.inc"
};
DATA_ALIGNMENT(D_L16_001B3500, u16);

MenuGridCell D_L16_001B3520[] DATA_SECTION(D_L16_001B3520) = {
#include "data_inc/l16/D_L16_001B3520.inc"
};
DATA_ALIGNMENT(D_L16_001B3520, u32);

MenuPage D_L16_001B3538 DATA_SECTION(D_L16_001B3538) = {
#include "data_inc/l16/D_L16_001B3538.inc"
};

MenuLabelScreen D_L16_001B35C0 DATA_SECTION(D_L16_001B35C0) = {
#include "data_inc/l16/D_L16_001B35C0.inc"
};

u32 D_L16_001B3618[] DATA_SECTION(D_L16_001B3618) = {
#include "data_inc/l16/D_L16_001B3618.inc"
};

u32 D_L16_001B36D8[] DATA_SECTION(D_L16_001B36D8) = {
#include "data_inc/l16/D_L16_001B36D8.inc"
};

u32 D_L16_001B3800[] DATA_SECTION(D_L16_001B3800) = {
#include "data_inc/l16/D_L16_001B3800.inc"
};

u32 D_L16_001B38C0[] DATA_SECTION(D_L16_001B38C0) = {
#include "data_inc/l16/D_L16_001B38C0.inc"
};

MenuTextItem D_L16_001B3928[] DATA_SECTION(D_L16_001B3928) = {
#include "data_inc/l16/D_L16_001B3928.inc"
};
DATA_ALIGNMENT(D_L16_001B3928, u32);

MenuListScreen D_L16_001B3950 DATA_SECTION(D_L16_001B3950) = {
#include "data_inc/l16/D_L16_001B3950.inc"
};

MenuGridCell D_L16_001B39A0[] DATA_SECTION(D_L16_001B39A0) = {
#include "data_inc/l16/D_L16_001B39A0.inc"
};
DATA_ALIGNMENT(D_L16_001B39A0, u16);

MenuPage D_L16_001B3A38 DATA_SECTION(D_L16_001B3A38) = {
#include "data_inc/l16/D_L16_001B3A38.inc"
};

MenuLabelScreen D_L16_001B3AC0 DATA_SECTION(D_L16_001B3AC0) = {
#include "data_inc/l16/D_L16_001B3AC0.inc"
};

u32 D_L16_001B3B18[] DATA_SECTION(D_L16_001B3B18) = {
#include "data_inc/l16/D_L16_001B3B18.inc"
};

u32 D_L16_001B3B80[] DATA_SECTION(D_L16_001B3B80) = {
#include "data_inc/l16/D_L16_001B3B80.inc"
};

u32 D_L16_001B3BE8[] DATA_SECTION(D_L16_001B3BE8) = {
#include "data_inc/l16/D_L16_001B3BE8.inc"
};

MenuPage D_L16_001B3C98 DATA_SECTION(D_L16_001B3C98) = {
#include "data_inc/l16/D_L16_001B3C98.inc"
};

MenuLabelScreen D_L16_001B3D20 DATA_SECTION(D_L16_001B3D20) = {
#include "data_inc/l16/D_L16_001B3D20.inc"
};

MenuLabelScreen D_L16_001B3D78 DATA_SECTION(D_L16_001B3D78) = {
#include "data_inc/l16/D_L16_001B3D78.inc"
};

u32 D_L16_001B3DD0[] DATA_SECTION(D_L16_001B3DD0) = {
#include "data_inc/l16/D_L16_001B3DD0.inc"
};

u32 D_L16_001B3E38[] DATA_SECTION(D_L16_001B3E38) = {
#include "data_inc/l16/D_L16_001B3E38.inc"
};

u32 D_L16_001B3EA0[] DATA_SECTION(D_L16_001B3EA0) = {
#include "data_inc/l16/D_L16_001B3EA0.inc"
};

MenuStreamScreen D_L16_001B3F80 DATA_SECTION(D_L16_001B3F80) = {
#include "data_inc/l16/D_L16_001B3F80.inc"
};

MenuLabelScreen D_L16_001B3FE8 DATA_SECTION(D_L16_001B3FE8) = {
#include "data_inc/l16/D_L16_001B3FE8.inc"
};

u32 D_L16_001B4040[] DATA_SECTION(D_L16_001B4040) = {
#include "data_inc/l16/D_L16_001B4040.inc"
};

MenuLabelScreen D_L16_001B40C0 DATA_SECTION(D_L16_001B40C0) = {
#include "data_inc/l16/D_L16_001B40C0.inc"
};

MenuPage D_L16_001B4118 DATA_SECTION(D_L16_001B4118) = {
#include "data_inc/l16/D_L16_001B4118.inc"
};

MenuStreamScreen D_L16_001B41A0 DATA_SECTION(D_L16_001B41A0) = {
#include "data_inc/l16/D_L16_001B41A0.inc"
};

MenuLabelScreen D_L16_001B4208 DATA_SECTION(D_L16_001B4208) = {
#include "data_inc/l16/D_L16_001B4208.inc"
};

MenuTextItem D_L16_001B4260[] DATA_SECTION(D_L16_001B4260) = {
#include "data_inc/l16/D_L16_001B4260.inc"
};

u32 D_L16_001B42A8[] DATA_SECTION(D_L16_001B42A8) = {
#include "data_inc/l16/D_L16_001B42A8.inc"
};

MenuLabelScreen D_L16_001B42C0 DATA_SECTION(D_L16_001B42C0) = {
#include "data_inc/l16/D_L16_001B42C0.inc"
};

MenuListScreen D_L16_001B4318 DATA_SECTION(D_L16_001B4318) = {
#include "data_inc/l16/D_L16_001B4318.inc"
};

MenuTextItem D_L16_001B4368[] DATA_SECTION(D_L16_001B4368) = {
#include "data_inc/l16/D_L16_001B4368.inc"
};
DATA_ALIGNMENT(D_L16_001B4368, u32);

MenuListScreen D_L16_001B4390 DATA_SECTION(D_L16_001B4390) = {
#include "data_inc/l16/D_L16_001B4390.inc"
};

MenuPage D_L16_001B43E0 DATA_SECTION(D_L16_001B43E0) = {
#include "data_inc/l16/D_L16_001B43E0.inc"
};

MenuLabelScreen D_L16_001B4468 DATA_SECTION(D_L16_001B4468) = {
#include "data_inc/l16/D_L16_001B4468.inc"
};

MenuTextItem D_L16_001B44C0[] DATA_SECTION(D_L16_001B44C0) = {
#include "data_inc/l16/D_L16_001B44C0.inc"
};
DATA_ALIGNMENT(D_L16_001B44C0, u32);

MenuListScreen D_L16_001B4BD8 DATA_SECTION(D_L16_001B4BD8) = {
#include "data_inc/l16/D_L16_001B4BD8.inc"
};

MenuLabelScreen D_L16_001B4C28 DATA_SECTION(D_L16_001B4C28) = {
#include "data_inc/l16/D_L16_001B4C28.inc"
};

MenuPage D_L16_001B4C80 DATA_SECTION(D_L16_001B4C80) = {
#include "data_inc/l16/D_L16_001B4C80.inc"
};

MenuLabelScreen D_L16_001B4D08 DATA_SECTION(D_L16_001B4D08) = {
#include "data_inc/l16/D_L16_001B4D08.inc"
};

u32 D_L16_001B4D60[] DATA_SECTION(D_L16_001B4D60) = {
#include "data_inc/l16/D_L16_001B4D60.inc"
};

MenuPage D_L16_001B4DC8 DATA_SECTION(D_L16_001B4DC8) = {
#include "data_inc/l16/D_L16_001B4DC8.inc"
};

MenuLabelScreen D_L16_001B4E50 DATA_SECTION(D_L16_001B4E50) = {
#include "data_inc/l16/D_L16_001B4E50.inc"
};

u32 D_L16_001B4EA8[] DATA_SECTION(D_L16_001B4EA8) = {
#include "data_inc/l16/D_L16_001B4EA8.inc"
};

MenuListScreen D_L16_001B4FC0 DATA_SECTION(D_L16_001B4FC0) = {
#include "data_inc/l16/D_L16_001B4FC0.inc"
};

MenuStreamScreen D_L16_001B5010 DATA_SECTION(D_L16_001B5010) = {
#include "data_inc/l16/D_L16_001B5010.inc"
};

MenuLabelScreen D_L16_001B5078 DATA_SECTION(D_L16_001B5078) = {
#include "data_inc/l16/D_L16_001B5078.inc"
};

MenuPage D_L16_001B50D0 DATA_SECTION(D_L16_001B50D0) = {
#include "data_inc/l16/D_L16_001B50D0.inc"
};

MenuLabelScreen D_L16_001B5158 DATA_SECTION(D_L16_001B5158) = {
#include "data_inc/l16/D_L16_001B5158.inc"
};

MenuStreamScreen D_L16_001B51B0 DATA_SECTION(D_L16_001B51B0) = {
#include "data_inc/l16/D_L16_001B51B0.inc"
};

MenuTextItem D_L16_001B5218[] DATA_SECTION(D_L16_001B5218) = {
#include "data_inc/l16/D_L16_001B5218.inc"
};

MenuListScreen D_L16_001B5278 DATA_SECTION(D_L16_001B5278) = {
#include "data_inc/l16/D_L16_001B5278.inc"
};

u32 D_L16_001B52C8[] DATA_SECTION(D_L16_001B52C8) = {
#include "data_inc/l16/D_L16_001B52C8.inc"
};

MenuLabelScreen D_L16_001B52E8 DATA_SECTION(D_L16_001B52E8) = {
#include "data_inc/l16/D_L16_001B52E8.inc"
};

MenuPage D_L16_001B5340 DATA_SECTION(D_L16_001B5340) = {
#include "data_inc/l16/D_L16_001B5340.inc"
};

MenuLabelScreen D_L16_001B53C8 DATA_SECTION(D_L16_001B53C8) = {
#include "data_inc/l16/D_L16_001B53C8.inc"
};

u32 D_L16_001B5420[] DATA_SECTION(D_L16_001B5420) = {
#include "data_inc/l16/D_L16_001B5420.inc"
};

u32 D_L16_001B5460[] DATA_SECTION(D_L16_001B5460) = {
#include "data_inc/l16/D_L16_001B5460.inc"
};

MenuPage D_L16_001B54A0 DATA_SECTION(D_L16_001B54A0) = {
#include "data_inc/l16/D_L16_001B54A0.inc"
};

MenuLabelScreen D_L16_001B5528 DATA_SECTION(D_L16_001B5528) = {
#include "data_inc/l16/D_L16_001B5528.inc"
};

u32 D_L16_001B5580[] DATA_SECTION(D_L16_001B5580) = {
#include "data_inc/l16/D_L16_001B5580.inc"
};

MenuStreamScreen D_L16_001B55E8 DATA_SECTION(D_L16_001B55E8) = {
#include "data_inc/l16/D_L16_001B55E8.inc"
};

MenuLabelScreen D_L16_001B5650 DATA_SECTION(D_L16_001B5650) = {
#include "data_inc/l16/D_L16_001B5650.inc"
};

u32 D_L16_001B56A8[] DATA_SECTION(D_L16_001B56A8) = {
#include "data_inc/l16/D_L16_001B56A8.inc"
};

u32 D_L16_001B5768[] DATA_SECTION(D_L16_001B5768) = {
#include "data_inc/l16/D_L16_001B5768.inc"
};

MenuPage D_L16_001B5828 DATA_SECTION(D_L16_001B5828) = {
#include "data_inc/l16/D_L16_001B5828.inc"
};

MenuLabelScreen D_L16_001B58B0 DATA_SECTION(D_L16_001B58B0) = {
#include "data_inc/l16/D_L16_001B58B0.inc"
};

u32 D_L16_001B5908[] DATA_SECTION(D_L16_001B5908) = {
#include "data_inc/l16/D_L16_001B5908.inc"
};

MenuStreamScreen D_L16_001B5970 DATA_SECTION(D_L16_001B5970) = {
#include "data_inc/l16/D_L16_001B5970.inc"
};

MenuLabelScreen D_L16_001B59D8 DATA_SECTION(D_L16_001B59D8) = {
#include "data_inc/l16/D_L16_001B59D8.inc"
};

MenuLabelScreen D_L16_001B5A30 DATA_SECTION(D_L16_001B5A30) = {
#include "data_inc/l16/D_L16_001B5A30.inc"
};

MenuPage D_L16_001B5A88 DATA_SECTION(D_L16_001B5A88) = {
#include "data_inc/l16/D_L16_001B5A88.inc"
};

MenuLabelScreen D_L16_001B5B10 DATA_SECTION(D_L16_001B5B10) = {
#include "data_inc/l16/D_L16_001B5B10.inc"
};

MenuTextItem D_L16_001B5B68[] DATA_SECTION(D_L16_001B5B68) = {
#include "data_inc/l16/D_L16_001B5B68.inc"
};
DATA_ALIGNMENT(D_L16_001B5B68, u32);

u32 D_L16_001B5B90[] DATA_SECTION(D_L16_001B5B90) = {
#include "data_inc/l16/D_L16_001B5B90.inc"
};

MenuLabelScreen D_L16_001B5C58 DATA_SECTION(D_L16_001B5C58) = {
#include "data_inc/l16/D_L16_001B5C58.inc"
};

u32 D_L16_001B5CB0[] DATA_SECTION(D_L16_001B5CB0) = {
#include "data_inc/l16/D_L16_001B5CB0.inc"
};

u32 D_L16_001B5CD8[] DATA_SECTION(D_L16_001B5CD8) = {
#include "data_inc/l16/D_L16_001B5CD8.inc"
};

MenuPage D_L16_001B5D18 DATA_SECTION(D_L16_001B5D18) = {
#include "data_inc/l16/D_L16_001B5D18.inc"
};

MenuLabelScreen D_L16_001B5DA0 DATA_SECTION(D_L16_001B5DA0) = {
#include "data_inc/l16/D_L16_001B5DA0.inc"
};

u32 D_L16_001B5DF8[] DATA_SECTION(D_L16_001B5DF8) = {
#include "data_inc/l16/D_L16_001B5DF8.inc"
};

MenuPage D_L16_001B5E48 DATA_SECTION(D_L16_001B5E48) = {
#include "data_inc/l16/D_L16_001B5E48.inc"
};

u32 D_L16_001B5ED0[] DATA_SECTION(D_L16_001B5ED0) = {
#include "data_inc/l16/D_L16_001B5ED0.inc"
};

MenuLabelScreen D_L16_001B5F58 DATA_SECTION(D_L16_001B5F58) = {
#include "data_inc/l16/D_L16_001B5F58.inc"
};

MenuLabelScreen D_L16_001B5FB0 DATA_SECTION(D_L16_001B5FB0) = {
#include "data_inc/l16/D_L16_001B5FB0.inc"
};

u32 D_L16_001B6008[] DATA_SECTION(D_L16_001B6008) = {
#include "data_inc/l16/D_L16_001B6008.inc"
};

u32 D_L16_001B6060[] DATA_SECTION(D_L16_001B6060) = {
#include "data_inc/l16/D_L16_001B6060.inc"
};

u32 D_L16_001B60B0[] DATA_SECTION(D_L16_001B60B0) = {
#include "data_inc/l16/D_L16_001B60B0.inc"
};

MenuTextItem D_L16_001B6100[] DATA_SECTION(D_L16_001B6100) = {
#include "data_inc/l16/D_L16_001B6100.inc"
};
DATA_ALIGNMENT(D_L16_001B6100, u32);

MenuListScreen D_L16_001B6128 DATA_SECTION(D_L16_001B6128) = {
#include "data_inc/l16/D_L16_001B6128.inc"
};

MenuStreamScreen D_L16_001B6178 DATA_SECTION(D_L16_001B6178) = {
#include "data_inc/l16/D_L16_001B6178.inc"
};

MenuPage D_L16_001B61E0 DATA_SECTION(D_L16_001B61E0) = {
#include "data_inc/l16/D_L16_001B61E0.inc"
};

MenuLabelScreen D_L16_001B6268 DATA_SECTION(D_L16_001B6268) = {
#include "data_inc/l16/D_L16_001B6268.inc"
};

u32 D_L16_001B62C0[] DATA_SECTION(D_L16_001B62C0) = {
#include "data_inc/l16/D_L16_001B62C0.inc"
};

u32 D_L16_001B6320[] DATA_SECTION(D_L16_001B6320) = {
#include "data_inc/l16/D_L16_001B6320.inc"
};

MenuPage D_L16_001B6360 DATA_SECTION(D_L16_001B6360) = {
#include "data_inc/l16/D_L16_001B6360.inc"
};

u32 D_L16_001B63E8[] DATA_SECTION(D_L16_001B63E8) = {
#include "data_inc/l16/D_L16_001B63E8.inc"
};

MenuPage D_L16_001B6438 DATA_SECTION(D_L16_001B6438) = {
#include "data_inc/l16/D_L16_001B6438.inc"
};

MenuLabelScreen D_L16_001B64C0 DATA_SECTION(D_L16_001B64C0) = {
#include "data_inc/l16/D_L16_001B64C0.inc"
};

MenuStreamScreen D_L16_001B6518 DATA_SECTION(D_L16_001B6518) = {
#include "data_inc/l16/D_L16_001B6518.inc"
};

u32 D_L16_001B6580[] DATA_SECTION(D_L16_001B6580) = {
#include "data_inc/l16/D_L16_001B6580.inc"
};

u32 D_L16_001B65E0[] DATA_SECTION(D_L16_001B65E0) = {
#include "data_inc/l16/D_L16_001B65E0.inc"
};

u32 D_L16_001B6648[] DATA_SECTION(D_L16_001B6648) = {
#include "data_inc/l16/D_L16_001B6648.inc"
};

u32 D_L16_001B6708[] DATA_SECTION(D_L16_001B6708) = {
#include "data_inc/l16/D_L16_001B6708.inc"
};

MenuLabelScreen D_L16_001B6730 DATA_SECTION(D_L16_001B6730) = {
#include "data_inc/l16/D_L16_001B6730.inc"
};

u32 D_L16_001B6788[] DATA_SECTION(D_L16_001B6788) = {
#include "data_inc/l16/D_L16_001B6788.inc"
};

MenuLabelScreen D_L16_001B67B0 DATA_SECTION(D_L16_001B67B0) = {
#include "data_inc/l16/D_L16_001B67B0.inc"
};

MenuPage D_L16_001B6808 DATA_SECTION(D_L16_001B6808) = {
#include "data_inc/l16/D_L16_001B6808.inc"
};

MenuStreamScreen D_L16_001B6890 DATA_SECTION(D_L16_001B6890) = {
#include "data_inc/l16/D_L16_001B6890.inc"
};

u32 D_L16_001B68F8[] DATA_SECTION(D_L16_001B68F8) = {
#include "data_inc/l16/D_L16_001B68F8.inc"
};

u32 D_L16_001B6A38[] DATA_SECTION(D_L16_001B6A38) = {
#include "data_inc/l16/D_L16_001B6A38.inc"
};

u32 D_L16_001B6AE0[] DATA_SECTION(D_L16_001B6AE0) = {
#include "data_inc/l16/D_L16_001B6AE0.inc"
};

u32 D_L16_001B6B10[] DATA_SECTION(D_L16_001B6B10) = {
#include "data_inc/l16/D_L16_001B6B10.inc"
};

MenuListScreen D_L16_001B6C00 DATA_SECTION(D_L16_001B6C00) = {
#include "data_inc/l16/D_L16_001B6C00.inc"
};

u32 D_L16_001B6C50[] DATA_SECTION(D_L16_001B6C50) = {
#include "data_inc/l16/D_L16_001B6C50.inc"
};

u32 D_L16_001B6CD0[] DATA_SECTION(D_L16_001B6CD0) = {
#include "data_inc/l16/D_L16_001B6CD0.inc"
};

u32 D_L16_001B6D38[] DATA_SECTION(D_L16_001B6D38) = {
#include "data_inc/l16/D_L16_001B6D38.inc"
};

u32 D_L16_001B6E80[] DATA_SECTION(D_L16_001B6E80) = {
#include "data_inc/l16/D_L16_001B6E80.inc"
};

u32 D_L16_001B6ED0[] DATA_SECTION(D_L16_001B6ED0) = {
#include "data_inc/l16/D_L16_001B6ED0.inc"
};

MenuTextItem D_L16_001B6F28[] DATA_SECTION(D_L16_001B6F28) = {
#include "data_inc/l16/D_L16_001B6F28.inc"
};
DATA_ALIGNMENT(D_L16_001B6F28, u32);

MenuListScreen D_L16_001B6F50 DATA_SECTION(D_L16_001B6F50) = {
#include "data_inc/l16/D_L16_001B6F50.inc"
};

MenuPage D_L16_001B6FA0 DATA_SECTION(D_L16_001B6FA0) = {
#include "data_inc/l16/D_L16_001B6FA0.inc"
};

MenuLabelScreen D_L16_001B7028 DATA_SECTION(D_L16_001B7028) = {
#include "data_inc/l16/D_L16_001B7028.inc"
};

MenuTextItem D_L16_001B7080[] DATA_SECTION(D_L16_001B7080) = {
#include "data_inc/l16/D_L16_001B7080.inc"
};

int D_L16_001B70F8[] DATA_SECTION(D_L16_001B70F8) = {
#include "data_inc/l16/D_L16_001B70F8.inc"
};

MenuLabelScreen D_L16_001B7120 DATA_SECTION(D_L16_001B7120) = {
#include "data_inc/l16/D_L16_001B7120.inc"
};

MenuListScreen D_L16_001B7178 DATA_SECTION(D_L16_001B7178) = {
#include "data_inc/l16/D_L16_001B7178.inc"
};

u32 D_L16_001B71C8[] DATA_SECTION(D_L16_001B71C8) = {
#include "data_inc/l16/D_L16_001B71C8.inc"
};

MenuLabelScreen D_L16_001B7340 DATA_SECTION(D_L16_001B7340) = {
#include "data_inc/l16/D_L16_001B7340.inc"
};

u32 D_L16_001B7398[] DATA_SECTION(D_L16_001B7398) = {
#include "data_inc/l16/D_L16_001B7398.inc"
};

MenuStreamScreen D_L16_001B73F0 DATA_SECTION(D_L16_001B73F0) = {
#include "data_inc/l16/D_L16_001B73F0.inc"
};

MenuStreamScreen D_L16_001B7458 DATA_SECTION(D_L16_001B7458) = {
#include "data_inc/l16/D_L16_001B7458.inc"
};

MenuPage D_L16_001B74C0 DATA_SECTION(D_L16_001B74C0) = {
#include "data_inc/l16/D_L16_001B74C0.inc"
};

MenuLabelScreen D_L16_001B7548 DATA_SECTION(D_L16_001B7548) = {
#include "data_inc/l16/D_L16_001B7548.inc"
};

u32 D_L16_001B75A0[] DATA_SECTION(D_L16_001B75A0) = {
#include "data_inc/l16/D_L16_001B75A0.inc"
};

MenuStreamScreen D_L16_001B75F8 DATA_SECTION(D_L16_001B75F8) = {
#include "data_inc/l16/D_L16_001B75F8.inc"
};

MenuTextItem D_L16_001B7660[] DATA_SECTION(D_L16_001B7660) = {
#include "data_inc/l16/D_L16_001B7660.inc"
};
DATA_ALIGNMENT(D_L16_001B7660, u32);

u32 D_L16_001B77D8[] DATA_SECTION(D_L16_001B77D8) = {
#include "data_inc/l16/D_L16_001B77D8.inc"
};

MenuLabelScreen D_L16_001B78C8 DATA_SECTION(D_L16_001B78C8) = {
#include "data_inc/l16/D_L16_001B78C8.inc"
};

MenuListScreen D_L16_001B7920 DATA_SECTION(D_L16_001B7920) = {
#include "data_inc/l16/D_L16_001B7920.inc"
};

MenuPage D_L16_001B7970 DATA_SECTION(D_L16_001B7970) = {
#include "data_inc/l16/D_L16_001B7970.inc"
};

u32 D_L16_001B79F8[] DATA_SECTION(D_L16_001B79F8) = {
#include "data_inc/l16/D_L16_001B79F8.inc"
};

MenuTextItem D_L16_001B7AB8[] DATA_SECTION(D_L16_001B7AB8) = {
#include "data_inc/l16/D_L16_001B7AB8.inc"
};
DATA_ALIGNMENT(D_L16_001B7AB8, u32);

u32 D_L16_001B7AE0[] DATA_SECTION(D_L16_001B7AE0) = {
#include "data_inc/l16/D_L16_001B7AE0.inc"
};

u32 D_L16_001B7BE0[] DATA_SECTION(D_L16_001B7BE0) = {
#include "data_inc/l16/D_L16_001B7BE0.inc"
};

u32 D_L16_001B7C38[] DATA_SECTION(D_L16_001B7C38) = {
#include "data_inc/l16/D_L16_001B7C38.inc"
};

u32 D_L16_001B7CC0[] DATA_SECTION(D_L16_001B7CC0) = {
#include "data_inc/l16/D_L16_001B7CC0.inc"
};

u32 D_L16_001B7D18[] DATA_SECTION(D_L16_001B7D18) = {
#include "data_inc/l16/D_L16_001B7D18.inc"
};

int D_L16_001B7D6C DATA_SECTION(D_L16_001B7D6C) = {0};

MenuStreamScreen D_L16_001B7D70 DATA_SECTION(D_L16_001B7D70) = {
#include "data_inc/l16/D_L16_001B7D70.inc"
};

u32 D_L16_001B7DD8[] DATA_SECTION(D_L16_001B7DD8) = {
#include "data_inc/l16/D_L16_001B7DD8.inc"
};

MenuStreamScreen D_L16_001B7E60 DATA_SECTION(D_L16_001B7E60) = {
#include "data_inc/l16/D_L16_001B7E60.inc"
};

MenuLabelScreen D_L16_001B7EC8 DATA_SECTION(D_L16_001B7EC8) = {
#include "data_inc/l16/D_L16_001B7EC8.inc"
};

MenuTextItem D_L16_001B7F20[] DATA_SECTION(D_L16_001B7F20) = {
#include "data_inc/l16/D_L16_001B7F20.inc"
};

MenuListScreen D_L16_001B7F50 DATA_SECTION(D_L16_001B7F50) = {
#include "data_inc/l16/D_L16_001B7F50.inc"
};

u32 D_L16_001B7FA0[] DATA_SECTION(D_L16_001B7FA0) = {
#include "data_inc/l16/D_L16_001B7FA0.inc"
};

MenuLabelScreen D_L16_001B8018 DATA_SECTION(D_L16_001B8018) = {
#include "data_inc/l16/D_L16_001B8018.inc"
};

MenuPage D_L16_001B8070 DATA_SECTION(D_L16_001B8070) = {
#include "data_inc/l16/D_L16_001B8070.inc"
};

MenuLabelScreen D_L16_001B80F8 DATA_SECTION(D_L16_001B80F8) = {
#include "data_inc/l16/D_L16_001B80F8.inc"
};

MenuTextItem D_L16_001B8150[] DATA_SECTION(D_L16_001B8150) = {
#include "data_inc/l16/D_L16_001B8150.inc"
};

MenuListScreen D_L16_001B8180 DATA_SECTION(D_L16_001B8180) = {
#include "data_inc/l16/D_L16_001B8180.inc"
};

MenuStreamScreen D_L16_001B81D0 DATA_SECTION(D_L16_001B81D0) = {
#include "data_inc/l16/D_L16_001B81D0.inc"
};

MenuTextItem D_L16_001B8238[] DATA_SECTION(D_L16_001B8238) = {
#include "data_inc/l16/D_L16_001B8238.inc"
};
DATA_ALIGNMENT(D_L16_001B8238, u32);

MenuListScreen D_L16_001B8260 DATA_SECTION(D_L16_001B8260) = {
#include "data_inc/l16/D_L16_001B8260.inc"
};

MenuPage D_L16_001B82B0 DATA_SECTION(D_L16_001B82B0) = {
#include "data_inc/l16/D_L16_001B82B0.inc"
};

MenuLabelScreen D_L16_001B8338 DATA_SECTION(D_L16_001B8338) = {
#include "data_inc/l16/D_L16_001B8338.inc"
};

MenuOption D_L16_001B8390[13] DATA_SECTION(D_L16_001B8390) = {0};
DATA_ALIGNMENT(D_L16_001B8390, u32);

u32 D_L16_001B8498[] DATA_SECTION(D_L16_001B8498) = {
#include "data_inc/l16/D_L16_001B8498.inc"
};

MenuTextItem D_L16_001B84D8[] DATA_SECTION(D_L16_001B84D8) = {
#include "data_inc/l16/D_L16_001B84D8.inc"
};
DATA_ALIGNMENT(D_L16_001B84D8, u32);

MenuListScreen D_L16_001B8500 DATA_SECTION(D_L16_001B8500) = {
#include "data_inc/l16/D_L16_001B8500.inc"
};

MenuPage D_L16_001B8550 DATA_SECTION(D_L16_001B8550) = {
#include "data_inc/l16/D_L16_001B8550.inc"
};

MenuLabelScreen D_L16_001B85D8 DATA_SECTION(D_L16_001B85D8) = {
#include "data_inc/l16/D_L16_001B85D8.inc"
};

MenuTextItem D_L16_001B8630[] DATA_SECTION(D_L16_001B8630) = {
#include "data_inc/l16/D_L16_001B8630.inc"
};
DATA_ALIGNMENT(D_L16_001B8630, u32);

MenuListScreen D_L16_001B8658 DATA_SECTION(D_L16_001B8658) = {
#include "data_inc/l16/D_L16_001B8658.inc"
};

MenuTextItem D_L16_001B86A8[] DATA_SECTION(D_L16_001B86A8) = {
#include "data_inc/l16/D_L16_001B86A8.inc"
};

MenuListScreen D_L16_001B8810 DATA_SECTION(D_L16_001B8810) = {
#include "data_inc/l16/D_L16_001B8810.inc"
};

MenuPage D_L16_001B8860 DATA_SECTION(D_L16_001B8860) = {
#include "data_inc/l16/D_L16_001B8860.inc"
};

MenuLabelScreen D_L16_001B88E8 DATA_SECTION(D_L16_001B88E8) = {
#include "data_inc/l16/D_L16_001B88E8.inc"
};

MenuTextItem D_L16_001B8940[] DATA_SECTION(D_L16_001B8940) = {
#include "data_inc/l16/D_L16_001B8940.inc"
};

MenuTextItem D_L16_001B8970[] DATA_SECTION(D_L16_001B8970) = {
#include "data_inc/l16/D_L16_001B8970.inc"
};
DATA_ALIGNMENT(D_L16_001B8970, u32);

MenuTextItem D_L16_001B89C8[] DATA_SECTION(D_L16_001B89C8) = {
#include "data_inc/l16/D_L16_001B89C8.inc"
};
DATA_ALIGNMENT(D_L16_001B89C8, u32);

MenuTextItem D_L16_001B8A08[] DATA_SECTION(D_L16_001B8A08) = {
#include "data_inc/l16/D_L16_001B8A08.inc"
};

MenuTextItem D_L16_001B8A68[] DATA_SECTION(D_L16_001B8A68) = {
#include "data_inc/l16/D_L16_001B8A68.inc"
};
DATA_ALIGNMENT(D_L16_001B8A68, u32);

MenuTextItem D_L16_001B8A90[] DATA_SECTION(D_L16_001B8A90) = {
#include "data_inc/l16/D_L16_001B8A90.inc"
};

MenuTextItem D_L16_001B8AD8[] DATA_SECTION(D_L16_001B8AD8) = {
#include "data_inc/l16/D_L16_001B8AD8.inc"
};
DATA_ALIGNMENT(D_L16_001B8AD8, u32);

MenuTextItem D_L16_001B8B00[] DATA_SECTION(D_L16_001B8B00) = {
#include "data_inc/l16/D_L16_001B8B00.inc"
};
DATA_ALIGNMENT(D_L16_001B8B00, u32);

MenuTextItem D_L16_001B8B40[] DATA_SECTION(D_L16_001B8B40) = {
#include "data_inc/l16/D_L16_001B8B40.inc"
};

MenuTextItem D_L16_001B8BA0[] DATA_SECTION(D_L16_001B8BA0) = {
#include "data_inc/l16/D_L16_001B8BA0.inc"
};
DATA_ALIGNMENT(D_L16_001B8BA0, u32);

MenuTextItem D_L16_001B8BC8[] DATA_SECTION(D_L16_001B8BC8) = {
#include "data_inc/l16/D_L16_001B8BC8.inc"
};
DATA_ALIGNMENT(D_L16_001B8BC8, u32);

MenuTextItem D_L16_001B8C20[] DATA_SECTION(D_L16_001B8C20) = {
#include "data_inc/l16/D_L16_001B8C20.inc"
};
DATA_ALIGNMENT(D_L16_001B8C20, u32);

MenuTextItem D_L16_001B8C60[] DATA_SECTION(D_L16_001B8C60) = {
#include "data_inc/l16/D_L16_001B8C60.inc"
};
DATA_ALIGNMENT(D_L16_001B8C60, u32);

MenuTextItem D_L16_001B8CA0[] DATA_SECTION(D_L16_001B8CA0) = {
#include "data_inc/l16/D_L16_001B8CA0.inc"
};

MenuTextItem D_L16_001B8CE8[] DATA_SECTION(D_L16_001B8CE8) = {
#include "data_inc/l16/D_L16_001B8CE8.inc"
};

MenuTextItem D_L16_001B8D30[] DATA_SECTION(D_L16_001B8D30) = {
#include "data_inc/l16/D_L16_001B8D30.inc"
};

u32 D_L16_001B8D60[] DATA_SECTION(D_L16_001B8D60) = {
#include "data_inc/l16/D_L16_001B8D60.inc"
};

MenuListScreen D_L16_001B8DF8 DATA_SECTION(D_L16_001B8DF8) = {
#include "data_inc/l16/D_L16_001B8DF8.inc"
};

MenuPage D_L16_001B8E48 DATA_SECTION(D_L16_001B8E48) = {
#include "data_inc/l16/D_L16_001B8E48.inc"
};

MenuTextItem D_L16_001B8ED0[] DATA_SECTION(D_L16_001B8ED0) = {
#include "data_inc/l16/D_L16_001B8ED0.inc"
};

MenuTextItem D_L16_001B8EE8[] DATA_SECTION(D_L16_001B8EE8) = {
#include "data_inc/l16/D_L16_001B8EE8.inc"
};

MenuTextItem D_L16_001B8F00[] DATA_SECTION(D_L16_001B8F00) = {
#include "data_inc/l16/D_L16_001B8F00.inc"
};

MenuListScreen D_L16_001B8F18 DATA_SECTION(D_L16_001B8F18) = {
#include "data_inc/l16/D_L16_001B8F18.inc"
};

MenuListScreen D_L16_001B8F68 DATA_SECTION(D_L16_001B8F68) = {
#include "data_inc/l16/D_L16_001B8F68.inc"
};

MenuListScreen D_L16_001B8FB8 DATA_SECTION(D_L16_001B8FB8) = {
#include "data_inc/l16/D_L16_001B8FB8.inc"
};

u32 D_L16_001B9008[] DATA_SECTION(D_L16_001B9008) = {
#include "data_inc/l16/D_L16_001B9008.inc"
};

MenuListScreen D_L16_001B90E8 DATA_SECTION(D_L16_001B90E8) = {
#include "data_inc/l16/D_L16_001B90E8.inc"
};

MenuPage D_L16_001B9138 DATA_SECTION(D_L16_001B9138) = {
#include "data_inc/l16/D_L16_001B9138.inc"
};

MenuPage D_L16_001B91C0 DATA_SECTION(D_L16_001B91C0) = {
#include "data_inc/l16/D_L16_001B91C0.inc"
};

MenuLabelScreen D_L16_001B9248 DATA_SECTION(D_L16_001B9248) = {
#include "data_inc/l16/D_L16_001B9248.inc"
};

MenuTextItem D_L16_001B92A0[] DATA_SECTION(D_L16_001B92A0) = {
#include "data_inc/l16/D_L16_001B92A0.inc"
};

MenuListScreen D_L16_001B92E8 DATA_SECTION(D_L16_001B92E8) = {
#include "data_inc/l16/D_L16_001B92E8.inc"
};

MenuPage D_L16_001B9338 DATA_SECTION(D_L16_001B9338) = {
#include "data_inc/l16/D_L16_001B9338.inc"
};

MenuLabelScreen D_L16_001B93C0 DATA_SECTION(D_L16_001B93C0) = {
#include "data_inc/l16/D_L16_001B93C0.inc"
};

u32 D_L16_001B9418[] DATA_SECTION(D_L16_001B9418) = {
#include "data_inc/l16/D_L16_001B9418.inc"
};

u32 D_L16_001B9440[] DATA_SECTION(D_L16_001B9440) = {
#include "data_inc/l16/D_L16_001B9440.inc"
};

u32 D_L16_001B9480[] DATA_SECTION(D_L16_001B9480) = {
#include "data_inc/l16/D_L16_001B9480.inc"
};

MenuPage D_L16_001B9508 DATA_SECTION(D_L16_001B9508) = {
#include "data_inc/l16/D_L16_001B9508.inc"
};

MenuLabelScreen D_L16_001B9590 DATA_SECTION(D_L16_001B9590) = {
#include "data_inc/l16/D_L16_001B9590.inc"
};

u32 D_L16_001B95E8[] DATA_SECTION(D_L16_001B95E8) = {
#include "data_inc/l16/D_L16_001B95E8.inc"
};

u32 D_L16_001B9638[] DATA_SECTION(D_L16_001B9638) = {
#include "data_inc/l16/D_L16_001B9638.inc"
};

u32 D_L16_001B9668[] DATA_SECTION(D_L16_001B9668) = {
#include "data_inc/l16/D_L16_001B9668.inc"
};

MenuPage D_L16_001B9740 DATA_SECTION(D_L16_001B9740) = {
#include "data_inc/l16/D_L16_001B9740.inc"
};

u32 D_L16_001B97C8[] DATA_SECTION(D_L16_001B97C8) = {
#include "data_inc/l16/D_L16_001B97C8.inc"
};

MenuGridCell D_L16_001BA970[15] DATA_SECTION(D_L16_001BA970) = {0};
DATA_ALIGNMENT(D_L16_001BA970, u16);

int D_L16_001BAA08[16] DATA_SECTION(D_L16_001BAA08) = {0};

MenuGridCell D_L16_001BAA48[14] DATA_SECTION(D_L16_001BAA48) = {0};
DATA_ALIGNMENT(D_L16_001BAA48, u32);

int D_L16_001BAAD8[14] DATA_SECTION(D_L16_001BAAD8) = {0};

int D_L16_001BAB10[14] DATA_SECTION(D_L16_001BAB10) = {0};

u32 D_L16_001BAB48[] DATA_SECTION(D_L16_001BAB48) = {
#include "data_inc/l16/D_L16_001BAB48.inc"
};

float D_L16_001BE570[] DATA_SECTION(D_L16_001BE570) = {
#include "data_inc/l16/D_L16_001BE570.inc"
};

u32 D_L16_001BEBD0[] DATA_SECTION(D_L16_001BEBD0) = {
#include "data_inc/l16/D_L16_001BEBD0.inc"
};

float D_L16_001BF070[] DATA_SECTION(D_L16_001BF070) = {
#include "data_inc/l16/D_L16_001BF070.inc"
};

float D_L16_001BF6D0[] DATA_SECTION(D_L16_001BF6D0) = {
#include "data_inc/l16/D_L16_001BF6D0.inc"
};

u32 D_L16_001BF940[] DATA_SECTION(D_L16_001BF940) = {
#include "data_inc/l16/D_L16_001BF940.inc"
};

float D_L16_001BFAC0[] DATA_SECTION(D_L16_001BFAC0) = {
#include "data_inc/l16/D_L16_001BFAC0.inc"
};

float D_L16_001BFD30[] DATA_SECTION(D_L16_001BFD30) = {
#include "data_inc/l16/D_L16_001BFD30.inc"
};

u8 D_L16_001C0000[] DATA_SECTION(D_L16_001C0000) = {
#include "data_inc/l16/D_L16_001C0000.inc"
};

u8 D_L16_001C0003[] DATA_SECTION(D_L16_001C0003) = {
#include "data_inc/l16/D_L16_001C0003.inc"
};

u8 D_L16_001C0005[] DATA_SECTION(D_L16_001C0005) = {
#include "data_inc/l16/D_L16_001C0005.inc"
};

u8 D_L16_001C0017[] DATA_SECTION(D_L16_001C0017) = {
#include "data_inc/l16/D_L16_001C0017.inc"
};

u8 D_L16_001C001C[] DATA_SECTION(D_L16_001C001C) = {
#include "data_inc/l16/D_L16_001C001C.inc"
};

u8 D_L16_001C001F[] DATA_SECTION(D_L16_001C001F) = {
#include "data_inc/l16/D_L16_001C001F.inc"
};

u8 D_L16_001C0025[] DATA_SECTION(D_L16_001C0025) = {
#include "data_inc/l16/D_L16_001C0025.inc"
};

u32 D_L16_001C0040[] DATA_SECTION(D_L16_001C0040) = {
#include "data_inc/l16/D_L16_001C0040.inc"
};

u32 D_L16_001C0340[] DATA_SECTION(D_L16_001C0340) = {
#include "data_inc/l16/D_L16_001C0340.inc"
};

float D_L16_001C0650[] DATA_SECTION(D_L16_001C0650) = {
#include "data_inc/l16/D_L16_001C0650.inc"
};

u32 D_L16_001C08F0[] DATA_SECTION(D_L16_001C08F0) = {
#include "data_inc/l16/D_L16_001C08F0.inc"
};

u32 D_L16_001C0AD0[] DATA_SECTION(D_L16_001C0AD0) = {
#include "data_inc/l16/D_L16_001C0AD0.inc"
};

char D_L16_001C25CC[4] DATA_SECTION(D_L16_001C25CC) =
#include "data_inc/l16/D_L16_001C25CC.inc"
    ;

u32 D_L16_001C25D0[] DATA_SECTION(D_L16_001C25D0) = {
#include "data_inc/l16/D_L16_001C25D0.inc"
};

u32 D_L16_001C2E90[] DATA_SECTION(D_L16_001C2E90) = {
#include "data_inc/l16/D_L16_001C2E90.inc"
};

u32 D_L16_001C2F20[] DATA_SECTION(D_L16_001C2F20) = {
#include "data_inc/l16/D_L16_001C2F20.inc"
};

u32 D_L16_001C34B0[] DATA_SECTION(D_L16_001C34B0) = {
#include "data_inc/l16/D_L16_001C34B0.inc"
};

u32 D_L16_001C36B0[] DATA_SECTION(D_L16_001C36B0) = {
#include "data_inc/l16/D_L16_001C36B0.inc"
};

u32 kalebo3_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L16_001C43B0) = {
#include "data_inc/l16/D_L16_001C43B0.inc"
};

float D_L16_001CC060[] DATA_SECTION(D_L16_001CC060) = {
#include "data_inc/l16/D_L16_001CC060.inc"
};

u32 D_L16_001CC440[] DATA_SECTION(D_L16_001CC440) = {
#include "data_inc/l16/D_L16_001CC440.inc"
};

float D_L16_001CC620[] DATA_SECTION(D_L16_001CC620) = {
#include "data_inc/l16/D_L16_001CC620.inc"
};

float D_L16_001CC810[] DATA_SECTION(D_L16_001CC810) = {
#include "data_inc/l16/D_L16_001CC810.inc"
};

u32 D_L16_001CCC30[] DATA_SECTION(D_L16_001CCC30) = {
#include "data_inc/l16/D_L16_001CCC30.inc"
};

float D_L16_001CCE30[] DATA_SECTION(D_L16_001CCE30) = {
#include "data_inc/l16/D_L16_001CCE30.inc"
};

float D_L16_001CD040[] DATA_SECTION(D_L16_001CD040) = {
#include "data_inc/l16/D_L16_001CD040.inc"
};

u32 D_L16_001CD460[] DATA_SECTION(D_L16_001CD460) = {
#include "data_inc/l16/D_L16_001CD460.inc"
};

float D_L16_001CD660[] DATA_SECTION(D_L16_001CD660) = {
#include "data_inc/l16/D_L16_001CD660.inc"
};

float D_L16_001CD870[] DATA_SECTION(D_L16_001CD870) = {
#include "data_inc/l16/D_L16_001CD870.inc"
};

u32 D_L16_001CDB40[] DATA_SECTION(D_L16_001CDB40) = {
#include "data_inc/l16/D_L16_001CDB40.inc"
};

u32 D_L16_001CDD00[] DATA_SECTION(D_L16_001CDD00) = {
#include "data_inc/l16/D_L16_001CDD00.inc"
};

u8 D_L16_001D0000 DATA_SECTION(D_L16_001D0000) = 0;

u8 D_L16_001D0001[20] DATA_SECTION(D_L16_001D0001) = {0};

u8 D_L16_001D0015[6] DATA_SECTION(D_L16_001D0015) = {0};

u8 D_L16_001D001B[2] DATA_SECTION(D_L16_001D001B) = {0};

u8 D_L16_001D001D[6] DATA_SECTION(D_L16_001D001D) = {0};

u8 D_L16_001D0023 DATA_SECTION(D_L16_001D0023) = 0;

u16 D_L16_001D0024[5] DATA_SECTION(D_L16_001D0024) = {0};

u16 D_L16_001D002E[] DATA_SECTION(D_L16_001D002E) = {
#include "data_inc/l16/D_L16_001D002E.inc"
};

float conveyor_belt_pulse_uvs[] DATA_SECTION(D_L16_001D32C0) = {
#include "data_inc/l16/D_L16_001D32C0.inc"
};

float conveyor_belt_scrolling_uvs[] DATA_SECTION(D_L16_001D32E0) = {
#include "data_inc/l16/D_L16_001D32E0.inc"
};

float conveyor_belt_quad_points[] DATA_SECTION(D_L16_001D3300) = {
#include "data_inc/l16/D_L16_001D3300.inc"
};

float test_dummy_glow_quad_points[] DATA_SECTION(D_L16_001D3400) = {
#include "data_inc/l16/D_L16_001D3400.inc"
};

float kalebo3_barrier_corners[] DATA_SECTION(D_L16_001D3440) = {
#include "data_inc/l16/D_L16_001D3440.inc"
};

u32 kalebo3_barrier_uvs[] DATA_SECTION(D_L16_001D3480) = {
#include "data_inc/l16/D_L16_001D3480.inc"
};

float armed_transport_passenger_attachment_offset[] DATA_SECTION(D_L16_001D9950) = {
#include "data_inc/l16/D_L16_001D9950.inc"
};

float help_desk_hero_reset_pose[] DATA_SECTION(D_L16_001D9990) = {
#include "data_inc/l16/D_L16_001D9990.inc"
};

float taxi_barrier_points_l16[] DATA_SECTION(D_L16_001D99B0) = {
#include "data_inc/l16/D_L16_001D99B0.inc"
};

float grindrail_gate_local_trigger_bounds[] DATA_SECTION(D_L16_001D9A20) = {
#include "data_inc/l16/D_L16_001D9A20.inc"
};

float small_grindrail_gate_box[] DATA_SECTION(D_L16_001D9A38) = {
#include "data_inc/l16/D_L16_001D9A38.inc"
};

float grindrail_barrier_ring_uvs[] DATA_SECTION(D_L16_001D9A50) = {
#include "data_inc/l16/D_L16_001D9A50.inc"
};

float grindrail_barrier_accent_uvs[] DATA_SECTION(D_L16_001D9A70) = {
#include "data_inc/l16/D_L16_001D9A70.inc"
};

float grindrail_barrier_ring_vertex_positions[] DATA_SECTION(D_L16_001D9A90) = {
#include "data_inc/l16/D_L16_001D9A90.inc"
};

float grindrail_barrier_accent_vertex_positions[] DATA_SECTION(D_L16_001D9AD0) = {
#include "data_inc/l16/D_L16_001D9AD0.inc"
};

float race_places[] DATA_SECTION(D_L16_001D9B10) = {
#include "data_inc/l16/D_L16_001D9B10.inc"
};

float gadgetron_ceo_hero_return_pose[] DATA_SECTION(D_L16_001D9B30) = {
#include "data_inc/l16/D_L16_001D9B30.inc"
};

float elevator_ring_quad_uvs[] DATA_SECTION(D_L16_001D9B50) = {
#include "data_inc/l16/D_L16_001D9B50.inc"
};

float D_L16_001D9BA0[] DATA_SECTION(D_L16_001D9BA0) = {
#include "data_inc/l16/D_L16_001D9BA0.inc"
};

float D_L16_001DA290[] DATA_SECTION(D_L16_001DA290) = {
#include "data_inc/l16/D_L16_001DA290.inc"
};

float D_L16_001DA980[] DATA_SECTION(D_L16_001DA980) = {
#include "data_inc/l16/D_L16_001DA980.inc"
};

float D_L16_001DAAB0[] DATA_SECTION(D_L16_001DAAB0) = {
#include "data_inc/l16/D_L16_001DAAB0.inc"
};

float D_L16_001DAF50[] DATA_SECTION(D_L16_001DAF50) = {
#include "data_inc/l16/D_L16_001DAF50.inc"
};

float D_L16_001DB3F0[] DATA_SECTION(D_L16_001DB3F0) = {
#include "data_inc/l16/D_L16_001DB3F0.inc"
};

u32 D_L16_001DB4B8[] DATA_SECTION(D_L16_001DB4B8) = {
#include "data_inc/l16/D_L16_001DB4B8.inc"
};

u32 D_L16_001DBBA8[] DATA_SECTION(D_L16_001DBBA8) = {
#include "data_inc/l16/D_L16_001DBBA8.inc"
};

u32 D_L16_001DC298[] DATA_SECTION(D_L16_001DC298) = {
#include "data_inc/l16/D_L16_001DC298.inc"
};

u32 D_L16_001DC3C8[] DATA_SECTION(D_L16_001DC3C8) = {
#include "data_inc/l16/D_L16_001DC3C8.inc"
};

u32 D_L16_001DC618[] DATA_SECTION(D_L16_001DC618) = {
#include "data_inc/l16/D_L16_001DC618.inc"
};

u32 D_L16_001DC868[] DATA_SECTION(D_L16_001DC868) = {
#include "data_inc/l16/D_L16_001DC868.inc"
};

u32 reflection_mesh_trio_bounding_spheres[12] DATA_SECTION(D_L16_001DC8D0) = {0};

u32 reflection_mesh_trio_uvs[300] DATA_SECTION(D_L16_001DC900) = {0};

float D_L16_001DCDB0[] DATA_SECTION(D_L16_001DCDB0) = {
#include "data_inc/l16/D_L16_001DCDB0.inc"
};

float D_L16_001DD390[] DATA_SECTION(D_L16_001DD390) = {
#include "data_inc/l16/D_L16_001DD390.inc"
};

float D_L16_001DD778[] DATA_SECTION(D_L16_001DD778) = {
#include "data_inc/l16/D_L16_001DD778.inc"
};

u32 D_L16_001DDD58[] DATA_SECTION(D_L16_001DDD58) = {
#include "data_inc/l16/D_L16_001DDD58.inc"
};

float single_reflection_mesh_uvs[] DATA_SECTION(D_L16_001DDF50) = {
#include "data_inc/l16/D_L16_001DDF50.inc"
};

float D_L16_001DE420[] DATA_SECTION(D_L16_001DE420) = {
#include "data_inc/l16/D_L16_001DE420.inc"
};

float D_L16_001DE948[] DATA_SECTION(D_L16_001DE948) = {
#include "data_inc/l16/D_L16_001DE948.inc"
};

float D_L16_001DE9F0[] DATA_SECTION(D_L16_001DE9F0) = {
#include "data_inc/l16/D_L16_001DE9F0.inc"
};

float D_L16_001DED60[] DATA_SECTION(D_L16_001DED60) = {
#include "data_inc/l16/D_L16_001DED60.inc"
};

float D_L16_001DEDC8[] DATA_SECTION(D_L16_001DEDC8) = {
#include "data_inc/l16/D_L16_001DEDC8.inc"
};

float D_L16_001DF2F0[] DATA_SECTION(D_L16_001DF2F0) = {
#include "data_inc/l16/D_L16_001DF2F0.inc"
};

u32 D_L16_001DF390[] DATA_SECTION(D_L16_001DF390) = {
#include "data_inc/l16/D_L16_001DF390.inc"
};

u32 D_L16_001DF548[] DATA_SECTION(D_L16_001DF548) = {
#include "data_inc/l16/D_L16_001DF548.inc"
};

u32 reflection_mesh_pair_bounding_spheres[8] DATA_SECTION(D_L16_001DF580) = {0};

float reflection_mesh_pair_uvs[] DATA_SECTION(D_L16_001DF5A0) = {
#include "data_inc/l16/D_L16_001DF5A0.inc"
};

float D_L16_001DFA80[] DATA_SECTION(D_L16_001DFA80) = {
#include "data_inc/l16/D_L16_001DFA80.inc"
};

u16 D_L16_001E0000 DATA_SECTION(D_L16_001E0000) =
#include "data_inc/l16/D_L16_001E0000.inc"
    ;

u8 D_L16_001E0002[] DATA_SECTION(D_L16_001E0002) = {
#include "data_inc/l16/D_L16_001E0002.inc"
};

u8 D_L16_001E001D DATA_SECTION(D_L16_001E001D) =
#include "data_inc/l16/D_L16_001E001D.inc"
    ;

u8 D_L16_001E001E[] DATA_SECTION(D_L16_001E001E) = {
#include "data_inc/l16/D_L16_001E001E.inc"
};

u8 D_L16_001E0021[] DATA_SECTION(D_L16_001E0021) = {
#include "data_inc/l16/D_L16_001E0021.inc"
};

u8 D_L16_001E0024[] DATA_SECTION(D_L16_001E0024) = {
#include "data_inc/l16/D_L16_001E0024.inc"
};

u8 D_L16_001E0027[] DATA_SECTION(D_L16_001E0027) = {
#include "data_inc/l16/D_L16_001E0027.inc"
};

float D_L16_001E002C DATA_SECTION(D_L16_001E002C) =
#include "data_inc/l16/D_L16_001E002C.inc"
    ;

float D_L16_001E0030[] DATA_SECTION(D_L16_001E0030) = {
#include "data_inc/l16/D_L16_001E0030.inc"
};

float D_L16_001E0170[] DATA_SECTION(D_L16_001E0170) = {
#include "data_inc/l16/D_L16_001E0170.inc"
};

float D_L16_001E0860[] DATA_SECTION(D_L16_001E0860) = {
#include "data_inc/l16/D_L16_001E0860.inc"
};

float D_L16_001E0AE0[] DATA_SECTION(D_L16_001E0AE0) = {
#include "data_inc/l16/D_L16_001E0AE0.inc"
};

float D_L16_001E0F80[] DATA_SECTION(D_L16_001E0F80) = {
#include "data_inc/l16/D_L16_001E0F80.inc"
};

float D_L16_001E1420[] DATA_SECTION(D_L16_001E1420) = {
#include "data_inc/l16/D_L16_001E1420.inc"
};

u32 D_L16_001E15C8[] DATA_SECTION(D_L16_001E15C8) = {
#include "data_inc/l16/D_L16_001E15C8.inc"
};

u32 D_L16_001E1CB8[] DATA_SECTION(D_L16_001E1CB8) = {
#include "data_inc/l16/D_L16_001E1CB8.inc"
};

u32 D_L16_001E23A8[] DATA_SECTION(D_L16_001E23A8) = {
#include "data_inc/l16/D_L16_001E23A8.inc"
};

u32 D_L16_001E2628[] DATA_SECTION(D_L16_001E2628) = {
#include "data_inc/l16/D_L16_001E2628.inc"
};

u32 D_L16_001E2878[] DATA_SECTION(D_L16_001E2878) = {
#include "data_inc/l16/D_L16_001E2878.inc"
};

u32 D_L16_001E2AC8[] DATA_SECTION(D_L16_001E2AC8) = {
#include "data_inc/l16/D_L16_001E2AC8.inc"
};

float reflection_mesh_batch_uvs[] DATA_SECTION(D_L16_001E2BA0) = {
#include "data_inc/l16/D_L16_001E2BA0.inc"
};

float D_L16_001E3080[] DATA_SECTION(D_L16_001E3080) = {
#include "data_inc/l16/D_L16_001E3080.inc"
};

float D_L16_001E3770[] DATA_SECTION(D_L16_001E3770) = {
#include "data_inc/l16/D_L16_001E3770.inc"
};

float D_L16_001E3AF8[] DATA_SECTION(D_L16_001E3AF8) = {
#include "data_inc/l16/D_L16_001E3AF8.inc"
};

float D_L16_001E3D20[] DATA_SECTION(D_L16_001E3D20) = {
#include "data_inc/l16/D_L16_001E3D20.inc"
};

float D_L16_001E41C0[] DATA_SECTION(D_L16_001E41C0) = {
#include "data_inc/l16/D_L16_001E41C0.inc"
};

float D_L16_001E4420[] DATA_SECTION(D_L16_001E4420) = {
#include "data_inc/l16/D_L16_001E4420.inc"
};

float D_L16_001E4588[] DATA_SECTION(D_L16_001E4588) = {
#include "data_inc/l16/D_L16_001E4588.inc"
};

float D_L16_001E4C78[] DATA_SECTION(D_L16_001E4C78) = {
#include "data_inc/l16/D_L16_001E4C78.inc"
};

float D_L16_001E5000[] DATA_SECTION(D_L16_001E5000) = {
#include "data_inc/l16/D_L16_001E5000.inc"
};

u32 D_L16_001E5220[] DATA_SECTION(D_L16_001E5220) = {
#include "data_inc/l16/D_L16_001E5220.inc"
};

u32 D_L16_001E5470[] DATA_SECTION(D_L16_001E5470) = {
#include "data_inc/l16/D_L16_001E5470.inc"
};

u32 D_L16_001E55A0[] DATA_SECTION(D_L16_001E55A0) = {
#include "data_inc/l16/D_L16_001E55A0.inc"
};

u32 reflection_mesh_trio_b_bounding_spheres[] DATA_SECTION(D_L16_001E5660) = {
#include "data_inc/l16/D_L16_001E5660.inc"
};

u32 D_L16_001E65DC DATA_SECTION(D_L16_001E65DC) = 0;

u32 D_L16_001E67EC DATA_SECTION(D_L16_001E67EC) = 0;

u32 D_L16_001E6834[] DATA_SECTION(D_L16_001E6834) = {
#include "data_inc/l16/D_L16_001E6834.inc"
};

u32 D_L16_001E6ADC[] DATA_SECTION(D_L16_001E6ADC) = {
#include "data_inc/l16/D_L16_001E6ADC.inc"
};

char D_L16_001E7140[24] DATA_SECTION(D_L16_001E7140) =
#include "data_inc/l16/D_L16_001E7140.inc"
    ;

char D_L16_001E7158[24] DATA_SECTION(D_L16_001E7158) =
#include "data_inc/l16/D_L16_001E7158.inc"
    ;

char D_L16_001E7170[24] DATA_SECTION(D_L16_001E7170) =
#include "data_inc/l16/D_L16_001E7170.inc"
    ;

char D_L16_001E7188[24] DATA_SECTION(D_L16_001E7188) =
#include "data_inc/l16/D_L16_001E7188.inc"
    ;

char D_L16_001E71A0[24] DATA_SECTION(D_L16_001E71A0) =
#include "data_inc/l16/D_L16_001E71A0.inc"
    ;

char D_L16_001E71B8[24] DATA_SECTION(D_L16_001E71B8) =
#include "data_inc/l16/D_L16_001E71B8.inc"
    ;

char D_L16_001E71D0[24] DATA_SECTION(D_L16_001E71D0) =
#include "data_inc/l16/D_L16_001E71D0.inc"
    ;

char D_L16_001E71E8[24] DATA_SECTION(D_L16_001E71E8) =
#include "data_inc/l16/D_L16_001E71E8.inc"
    ;

char D_L16_001E7200[24] DATA_SECTION(D_L16_001E7200) =
#include "data_inc/l16/D_L16_001E7200.inc"
    ;

char D_L16_001E7218[32] DATA_SECTION(D_L16_001E7218) =
#include "data_inc/l16/D_L16_001E7218.inc"
    ;

u32 D_L16_001E7238[] DATA_SECTION(D_L16_001E7238) = {
#include "data_inc/l16/D_L16_001E7238.inc"
};

u32 D_L16_001E857C[] DATA_SECTION(D_L16_001E857C) = {
#include "data_inc/l16/D_L16_001E857C.inc"
};

u32 D_L16_001E85CC DATA_SECTION(D_L16_001E85CC) = 0;

u32 elite_commando_death_spark_start_colors[] DATA_SECTION(D_L16_001E8600) = {
#include "data_inc/l16/D_L16_001E8600.inc"
};

u32 elite_commando_death_spark_end_colors[] DATA_SECTION(D_L16_001E8618) = {
#include "data_inc/l16/D_L16_001E8618.inc"
};

u32 D_L16_001E864C[] DATA_SECTION(D_L16_001E864C) = {
#include "data_inc/l16/D_L16_001E864C.inc"
};

u32 D_L16_001E8994[3] DATA_SECTION(D_L16_001E8994) = {0};

char kalebo3_minebot_no_path_msg[56] DATA_SECTION(D_L16_001E89A0) =
#include "data_inc/l16/D_L16_001E89A0.inc"
    ;

char kalebo3_minebot_empty_path_msg[72] DATA_SECTION(D_L16_001E89D8) =
#include "data_inc/l16/D_L16_001E89D8.inc"
    ;

char kalebo3_minebot_no_other_path_msg[56] DATA_SECTION(D_L16_001E8A20) =
#include "data_inc/l16/D_L16_001E8A20.inc"
    ;

char kalebo3_minebot_empty_other_path_msg[72] DATA_SECTION(D_L16_001E8A58) =
#include "data_inc/l16/D_L16_001E8A58.inc"
    ;

char kalebo3_minebot_no_trigger_msg[64] DATA_SECTION(D_L16_001E8AA0) =
#include "data_inc/l16/D_L16_001E8AA0.inc"
    ;

u32 D_L16_001E8AFC DATA_SECTION(D_L16_001E8AFC) = 0;

u32 D_L16_001E8B1C DATA_SECTION(D_L16_001E8B1C) = 0;

u32 D_L16_001E8B34[3] DATA_SECTION(D_L16_001E8B34) = {0};

u32 D_L16_001E8B64[3] DATA_SECTION(D_L16_001E8B64) = {0};

u32 D_L16_001E8B84[] DATA_SECTION(D_L16_001E8B84) = {
#include "data_inc/l16/D_L16_001E8B84.inc"
};
