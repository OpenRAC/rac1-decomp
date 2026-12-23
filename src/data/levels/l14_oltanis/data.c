/* Level 14 (Oltanis), its data records
   data: 0x00166800 to 0x001FD5D0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/dialog.h"
#include "structs/hero_attack.h"
#include "structs/hero_speed_step.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L14_00166800[] DATA_SECTION(D_L14_00166800) = {
#include "data_inc/l14/D_L14_00166800.inc"
};

u32 l14_camera[80] DATA_SECTION(D_L14_00167480) = {0};

u32 oltanis_camera_pos[6] DATA_SECTION(D_L14_001675C0) = {0};

float oltanis_camera_yaw[10] DATA_SECTION(D_L14_001675D8) = {0};

u32 oltanis_current_camera[54] DATA_SECTION(D_L14_00167600) = {0};

float oltanis_camera_fade_rate[62] DATA_SECTION(D_L14_001676D8) = {0};

u32 oltanis_camera_matrix[] DATA_SECTION(D_L14_001677D0) = {
#include "data_inc/l14/D_L14_001677D0.inc"
};

u32 D_L14_0016A840[] DATA_SECTION(D_L14_0016A840) = {
#include "data_inc/l14/D_L14_0016A840.inc"
};

int oltanis_render_setup_packet_default[] DATA_SECTION(D_L14_0016CF80) = {
#include "data_inc/l14/D_L14_0016CF80.inc"
};

u32 oltanis_cutscene_state[120] DATA_SECTION(D_L14_0016D060) = {0};

u32 oltanis_view_params[44] DATA_SECTION(D_L14_0016D240) = {0};

u32 D_L14_0016D2F0[] DATA_SECTION(D_L14_0016D2F0) = {
#include "data_inc/l14/D_L14_0016D2F0.inc"
};

u8 D_L14_00170000 DATA_SECTION(D_L14_00170000) = 0;

u8 D_L14_00170001[2] DATA_SECTION(D_L14_00170001) = {0};

u8 D_L14_00170003[4] DATA_SECTION(D_L14_00170003) = {0};

u8 D_L14_00170007[8] DATA_SECTION(D_L14_00170007) = {0};

u8 D_L14_0017000F[3] DATA_SECTION(D_L14_0017000F) = {0};

u8 D_L14_00170012[3] DATA_SECTION(D_L14_00170012) = {0};

u8 D_L14_00170015[2] DATA_SECTION(D_L14_00170015) = {0};

u8 D_L14_00170017[2] DATA_SECTION(D_L14_00170017) = {0};

u8 D_L14_00170019[9] DATA_SECTION(D_L14_00170019) = {0};

u8 D_L14_00170022[31] DATA_SECTION(D_L14_00170022) = {0};

u8 D_L14_00170041[] DATA_SECTION(D_L14_00170041) = {
#include "data_inc/l14/D_L14_00170041.inc"
};

u32 oltanis_coll_hit[6] DATA_SECTION(D_L14_00174640) = {0};

u32 oltanis_coll_hit_moby[2] DATA_SECTION(D_L14_00174658) = {0};

u32 oltanis_coll_hit_point[2] DATA_SECTION(D_L14_00174660) = {0};

float oltanis_coll_hit_point_z[6] DATA_SECTION(D_L14_00174668) = {0};

u32 oltanis_coll_hit_normal[4128] DATA_SECTION(D_L14_00174680) = {0};

int *oltanis_coll_sphere_moby_hits[128] DATA_SECTION(D_L14_00178700) = {0};

u32 oltanis_moby_hits[] DATA_SECTION(D_L14_00178900) = {
#include "data_inc/l14/D_L14_00178900.inc"
};

HeroIdleFidget oltanis_idle_fidgets[] DATA_SECTION(D_L14_0017A090) = {
#include "data_inc/l14/D_L14_0017A090.inc"
};

u32 oltanis_item_defs[] DATA_SECTION(D_L14_0017A2C0) = {
#include "data_inc/l14/D_L14_0017A2C0.inc"
};

u32 oltanis_hero_joint_eases[24] DATA_SECTION(D_L14_0017AE80) = {0};

u32 oltanis_hero_lean_angles[] DATA_SECTION(D_L14_0017AEE0) = {
#include "data_inc/l14/D_L14_0017AEE0.inc"
};

HeroAttack oltanis_attack_records[] DATA_SECTION(D_L14_0017C428) = {
#include "data_inc/l14/D_L14_0017C428.inc"
};
DATA_ALIGNMENT(D_L14_0017C428, u32);

HeroSpeedStep oltanis_hero_speed_steps[] DATA_SECTION(D_L14_0017C5B8) = {
#include "data_inc/l14/D_L14_0017C5B8.inc"
};

u32 oltanis_hero_run_jump_anim_ids[] DATA_SECTION(D_L14_0017C5D8) = {
#include "data_inc/l14/D_L14_0017C5D8.inc"
};

float oltanis_hero_anim_blend_curves[] DATA_SECTION(D_L14_0017C5F0) = {
#include "data_inc/l14/D_L14_0017C5F0.inc"
};

u32 oltanis_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L14_0017C720) = {
#include "data_inc/l14/D_L14_0017C720.inc"
};

HudRingSlot D_L14_0017E2C0[] DATA_SECTION(D_L14_0017E2C0) = {
#include "data_inc/l14/D_L14_0017E2C0.inc"
};

u32 D_L14_0017E3A0[] DATA_SECTION(D_L14_0017E3A0) = {
#include "data_inc/l14/D_L14_0017E3A0.inc"
};

u8 D_L14_00180000[5] DATA_SECTION(D_L14_00180000) = {0};

u8 D_L14_00180005[3] DATA_SECTION(D_L14_00180005) = {0};

u16 D_L14_00180008[3] DATA_SECTION(D_L14_00180008) = {0};

u8 D_L14_0018000E[5] DATA_SECTION(D_L14_0018000E) = {0};

u8 D_L14_00180013[5] DATA_SECTION(D_L14_00180013) = {0};

u16 D_L14_00180018 DATA_SECTION(D_L14_00180018) = 0;

u16 D_L14_0018001A[4] DATA_SECTION(D_L14_0018001A) = {0};

u16 D_L14_00180022[11] DATA_SECTION(D_L14_00180022) = {0};

u32 D_L14_00180038[674] DATA_SECTION(D_L14_00180038) = {0};

u32 oltanis_point_lights[] DATA_SECTION(D_L14_00180AC0) = {
#include "data_inc/l14/D_L14_00180AC0.inc"
};

Mission D_L14_00185440[] DATA_SECTION(D_L14_00185440) = {
#include "data_inc/l14/D_L14_00185440.inc"
};

MapIcon D_L14_00185490[] DATA_SECTION(D_L14_00185490) = {
#include "data_inc/l14/D_L14_00185490.inc"
};

Mission D_L14_001854E0[] DATA_SECTION(D_L14_001854E0) = {
#include "data_inc/l14/D_L14_001854E0.inc"
};

MapIcon D_L14_001855A8[] DATA_SECTION(D_L14_001855A8) = {
#include "data_inc/l14/D_L14_001855A8.inc"
};

Mission D_L14_00185670[] DATA_SECTION(D_L14_00185670) = {
#include "data_inc/l14/D_L14_00185670.inc"
};

MapIcon D_L14_00185760[] DATA_SECTION(D_L14_00185760) = {
#include "data_inc/l14/D_L14_00185760.inc"
};

Mission D_L14_00185878[] DATA_SECTION(D_L14_00185878) = {
#include "data_inc/l14/D_L14_00185878.inc"
};

MapIcon D_L14_001859E0[] DATA_SECTION(D_L14_001859E0) = {
#include "data_inc/l14/D_L14_001859E0.inc"
};

Mission D_L14_00185BE8[] DATA_SECTION(D_L14_00185BE8) = {
#include "data_inc/l14/D_L14_00185BE8.inc"
};

MapIcon D_L14_00185C60[] DATA_SECTION(D_L14_00185C60) = {
#include "data_inc/l14/D_L14_00185C60.inc"
};

Mission D_L14_00185D00[] DATA_SECTION(D_L14_00185D00) = {
#include "data_inc/l14/D_L14_00185D00.inc"
};

MapIcon D_L14_00185DF0[] DATA_SECTION(D_L14_00185DF0) = {
#include "data_inc/l14/D_L14_00185DF0.inc"
};

Mission D_L14_00185F08[] DATA_SECTION(D_L14_00185F08) = {
#include "data_inc/l14/D_L14_00185F08.inc"
};

MapIcon D_L14_00186048[] DATA_SECTION(D_L14_00186048) = {
#include "data_inc/l14/D_L14_00186048.inc"
};

Mission D_L14_00186160[] DATA_SECTION(D_L14_00186160) = {
#include "data_inc/l14/D_L14_00186160.inc"
};

MapIcon D_L14_00186200[] DATA_SECTION(D_L14_00186200) = {
#include "data_inc/l14/D_L14_00186200.inc"
};

Mission D_L14_001862A0[] DATA_SECTION(D_L14_001862A0) = {
#include "data_inc/l14/D_L14_001862A0.inc"
};

MapIcon D_L14_001863E0[] DATA_SECTION(D_L14_001863E0) = {
#include "data_inc/l14/D_L14_001863E0.inc"
};

Mission D_L14_00186548[] DATA_SECTION(D_L14_00186548) = {
#include "data_inc/l14/D_L14_00186548.inc"
};

MapIcon D_L14_00186598[] DATA_SECTION(D_L14_00186598) = {
#include "data_inc/l14/D_L14_00186598.inc"
};

Mission D_L14_00186610[] DATA_SECTION(D_L14_00186610) = {
#include "data_inc/l14/D_L14_00186610.inc"
};

MapIcon D_L14_001867A0[] DATA_SECTION(D_L14_001867A0) = {
#include "data_inc/l14/D_L14_001867A0.inc"
};

Mission D_L14_001868E0[] DATA_SECTION(D_L14_001868E0) = {
#include "data_inc/l14/D_L14_001868E0.inc"
};

MapIcon D_L14_00186A48[] DATA_SECTION(D_L14_00186A48) = {
#include "data_inc/l14/D_L14_00186A48.inc"
};

Mission D_L14_00186BD8[] DATA_SECTION(D_L14_00186BD8) = {
#include "data_inc/l14/D_L14_00186BD8.inc"
};

MapIcon D_L14_00186CC8[] DATA_SECTION(D_L14_00186CC8) = {
#include "data_inc/l14/D_L14_00186CC8.inc"
};

Mission D_L14_00186DB8[] DATA_SECTION(D_L14_00186DB8) = {
#include "data_inc/l14/D_L14_00186DB8.inc"
};

MapIcon D_L14_00186E30[] DATA_SECTION(D_L14_00186E30) = {
#include "data_inc/l14/D_L14_00186E30.inc"
};

Mission D_L14_00186ED0[] DATA_SECTION(D_L14_00186ED0) = {
#include "data_inc/l14/D_L14_00186ED0.inc"
};

MapIcon D_L14_00187010[] DATA_SECTION(D_L14_00187010) = {
#include "data_inc/l14/D_L14_00187010.inc"
};

Mission D_L14_00187128[] DATA_SECTION(D_L14_00187128) = {
#include "data_inc/l14/D_L14_00187128.inc"
};

MapIcon D_L14_00187240[] DATA_SECTION(D_L14_00187240) = {
#include "data_inc/l14/D_L14_00187240.inc"
};

Mission D_L14_00187330[] DATA_SECTION(D_L14_00187330) = {
#include "data_inc/l14/D_L14_00187330.inc"
};

MapIcon D_L14_00187448[] DATA_SECTION(D_L14_00187448) = {
#include "data_inc/l14/D_L14_00187448.inc"
};

Mission D_L14_00187510[] DATA_SECTION(D_L14_00187510) = {
#include "data_inc/l14/D_L14_00187510.inc"
};

MapIcon D_L14_00187588[] DATA_SECTION(D_L14_00187588) = {
#include "data_inc/l14/D_L14_00187588.inc"
};

Mission D_L14_00187628[] DATA_SECTION(D_L14_00187628) = {
#include "data_inc/l14/D_L14_00187628.inc"
};

u32 D_L14_00187678[] DATA_SECTION(D_L14_00187678) = {
#include "data_inc/l14/D_L14_00187678.inc"
};

u16 D_L14_00190000 DATA_SECTION(D_L14_00190000) = 0;

u8 D_L14_00190002[3] DATA_SECTION(D_L14_00190002) = {0};

u8 D_L14_00190005 DATA_SECTION(D_L14_00190005) = 0;

u8 D_L14_00190006[7] DATA_SECTION(D_L14_00190006) = {0};

u8 D_L14_0019000D[7] DATA_SECTION(D_L14_0019000D) = {0};

u8 D_L14_00190014[3] DATA_SECTION(D_L14_00190014) = {0};

u8 D_L14_00190017[2] DATA_SECTION(D_L14_00190017) = {0};

u8 D_L14_00190019[8] DATA_SECTION(D_L14_00190019) = {0};

u8 D_L14_00190021[15] DATA_SECTION(D_L14_00190021) = {0};

u8 D_L14_00190030[9] DATA_SECTION(D_L14_00190030) = {0};

u8 D_L14_00190039[6343] DATA_SECTION(D_L14_00190039) = {0};

u32 D_L14_00191900[14784] DATA_SECTION(D_L14_00191900) = {0};

u16 D_L14_001A0000[3] DATA_SECTION(D_L14_001A0000) = {0};

u8 D_L14_001A0006[3] DATA_SECTION(D_L14_001A0006) = {0};

u8 D_L14_001A0009[8] DATA_SECTION(D_L14_001A0009) = {0};

u8 D_L14_001A0011[9] DATA_SECTION(D_L14_001A0011) = {0};

u16 D_L14_001A001A DATA_SECTION(D_L14_001A001A) = 0;

u32 D_L14_001A001C[2] DATA_SECTION(D_L14_001A001C) = {0};

u8 D_L14_001A0024 DATA_SECTION(D_L14_001A0024) = 0;

u8 D_L14_001A0025[10] DATA_SECTION(D_L14_001A0025) = {0};

u8 D_L14_001A002F[49809] DATA_SECTION(D_L14_001A002F) = {0};

u32 oltanis_moby_groups[3920] DATA_SECTION(D_L14_001AC2C0) = {0};

u16 D_L14_001B0000 DATA_SECTION(D_L14_001B0000) = 0;

u8 D_L14_001B0002[5] DATA_SECTION(D_L14_001B0002) = {0};

u8 D_L14_001B0007[4] DATA_SECTION(D_L14_001B0007) = {0};

u8 D_L14_001B000B[14] DATA_SECTION(D_L14_001B000B) = {0};

u8 D_L14_001B0019[2] DATA_SECTION(D_L14_001B0019) = {0};

u8 D_L14_001B001B[5] DATA_SECTION(D_L14_001B001B) = {0};

u16 D_L14_001B0020[3] DATA_SECTION(D_L14_001B0020) = {0};

u16 D_L14_001B0026[1477] DATA_SECTION(D_L14_001B0026) = {0};

u32 D_L14_001B0BB0[] DATA_SECTION(D_L14_001B0BB0) = {
#include "data_inc/l14/D_L14_001B0BB0.inc"
};

u32 oltanis_paths[240] DATA_SECTION(D_L14_001B0F30) = {0};

DialogStep D_L14_001B12F0[] DATA_SECTION(D_L14_001B12F0) = {
#include "data_inc/l14/D_L14_001B12F0.inc"
};
DATA_ALIGNMENT(D_L14_001B12F0, u32);

DialogStep D_L14_001B1380[] DATA_SECTION(D_L14_001B1380) = {
#include "data_inc/l14/D_L14_001B1380.inc"
};
DATA_ALIGNMENT(D_L14_001B1380, u32);

DialogStep D_L14_001B1410[] DATA_SECTION(D_L14_001B1410) = {
#include "data_inc/l14/D_L14_001B1410.inc"
};
DATA_ALIGNMENT(D_L14_001B1410, u32);

DialogStep D_L14_001B1468[] DATA_SECTION(D_L14_001B1468) = {
#include "data_inc/l14/D_L14_001B1468.inc"
};
DATA_ALIGNMENT(D_L14_001B1468, u32);

DialogStep D_L14_001B14C0[] DATA_SECTION(D_L14_001B14C0) = {
#include "data_inc/l14/D_L14_001B14C0.inc"
};
DATA_ALIGNMENT(D_L14_001B14C0, u32);

DialogStep D_L14_001B1518[] DATA_SECTION(D_L14_001B1518) = {
#include "data_inc/l14/D_L14_001B1518.inc"
};
DATA_ALIGNMENT(D_L14_001B1518, u32);

DialogStep D_L14_001B1570[] DATA_SECTION(D_L14_001B1570) = {
#include "data_inc/l14/D_L14_001B1570.inc"
};

DialogStep D_L14_001B15E0[] DATA_SECTION(D_L14_001B15E0) = {
#include "data_inc/l14/D_L14_001B15E0.inc"
};

DialogStep D_L14_001B1650[] DATA_SECTION(D_L14_001B1650) = {
#include "data_inc/l14/D_L14_001B1650.inc"
};
DATA_ALIGNMENT(D_L14_001B1650, u32);

DialogStep D_L14_001B16E0[] DATA_SECTION(D_L14_001B16E0) = {
#include "data_inc/l14/D_L14_001B16E0.inc"
};

DialogStep D_L14_001B1788[] DATA_SECTION(D_L14_001B1788) = {
#include "data_inc/l14/D_L14_001B1788.inc"
};
DATA_ALIGNMENT(D_L14_001B1788, u32);

DialogStep D_L14_001B1818[] DATA_SECTION(D_L14_001B1818) = {
#include "data_inc/l14/D_L14_001B1818.inc"
};
DATA_ALIGNMENT(D_L14_001B1818, u32);

DialogStep D_L14_001B1870[] DATA_SECTION(D_L14_001B1870) = {
#include "data_inc/l14/D_L14_001B1870.inc"
};

DialogStep D_L14_001B18E0[] DATA_SECTION(D_L14_001B18E0) = {
#include "data_inc/l14/D_L14_001B18E0.inc"
};
DATA_ALIGNMENT(D_L14_001B18E0, u32);

DialogStep D_L14_001B1970[] DATA_SECTION(D_L14_001B1970) = {
#include "data_inc/l14/D_L14_001B1970.inc"
};
DATA_ALIGNMENT(D_L14_001B1970, u32);

DialogStep D_L14_001B1A00[] DATA_SECTION(D_L14_001B1A00) = {
#include "data_inc/l14/D_L14_001B1A00.inc"
};
DATA_ALIGNMENT(D_L14_001B1A00, u32);

DialogStep D_L14_001B1A58[] DATA_SECTION(D_L14_001B1A58) = {
#include "data_inc/l14/D_L14_001B1A58.inc"
};
DATA_ALIGNMENT(D_L14_001B1A58, u32);

DialogStep D_L14_001B1AB0[] DATA_SECTION(D_L14_001B1AB0) = {
#include "data_inc/l14/D_L14_001B1AB0.inc"
};
DATA_ALIGNMENT(D_L14_001B1AB0, u32);

DialogStep D_L14_001B1B08[] DATA_SECTION(D_L14_001B1B08) = {
#include "data_inc/l14/D_L14_001B1B08.inc"
};
DATA_ALIGNMENT(D_L14_001B1B08, u32);

DialogStep D_L14_001B1B60 DATA_SECTION(D_L14_001B1B60) = {
#include "data_inc/l14/D_L14_001B1B60.inc"
};
DATA_ALIGNMENT(D_L14_001B1B60, u32);

DialogStep D_L14_001B1B80[] DATA_SECTION(D_L14_001B1B80) = {
#include "data_inc/l14/D_L14_001B1B80.inc"
};
DATA_ALIGNMENT(D_L14_001B1B80, u32);

DialogStep D_L14_001B1C10[] DATA_SECTION(D_L14_001B1C10) = {
#include "data_inc/l14/D_L14_001B1C10.inc"
};
DATA_ALIGNMENT(D_L14_001B1C10, u32);

DialogStep D_L14_001B1CA0[] DATA_SECTION(D_L14_001B1CA0) = {
#include "data_inc/l14/D_L14_001B1CA0.inc"
};

DialogStep D_L14_001B1CD8 DATA_SECTION(D_L14_001B1CD8) = {
#include "data_inc/l14/D_L14_001B1CD8.inc"
};
DATA_ALIGNMENT(D_L14_001B1CD8, u32);

DialogStep D_L14_001B1CF8[] DATA_SECTION(D_L14_001B1CF8) = {
#include "data_inc/l14/D_L14_001B1CF8.inc"
};
DATA_ALIGNMENT(D_L14_001B1CF8, u32);

DialogStep D_L14_001B1D88[] DATA_SECTION(D_L14_001B1D88) = {
#include "data_inc/l14/D_L14_001B1D88.inc"
};
DATA_ALIGNMENT(D_L14_001B1D88, u32);

DialogStep D_L14_001B1DE0[] DATA_SECTION(D_L14_001B1DE0) = {
#include "data_inc/l14/D_L14_001B1DE0.inc"
};
DATA_ALIGNMENT(D_L14_001B1DE0, u32);

DialogStep D_L14_001B1E38[] DATA_SECTION(D_L14_001B1E38) = {
#include "data_inc/l14/D_L14_001B1E38.inc"
};
DATA_ALIGNMENT(D_L14_001B1E38, u32);

DialogStep D_L14_001B1E90[] DATA_SECTION(D_L14_001B1E90) = {
#include "data_inc/l14/D_L14_001B1E90.inc"
};
DATA_ALIGNMENT(D_L14_001B1E90, u32);

DialogStep D_L14_001B1EE8[] DATA_SECTION(D_L14_001B1EE8) = {
#include "data_inc/l14/D_L14_001B1EE8.inc"
};
DATA_ALIGNMENT(D_L14_001B1EE8, u32);

DialogStep D_L14_001B1F40[] DATA_SECTION(D_L14_001B1F40) = {
#include "data_inc/l14/D_L14_001B1F40.inc"
};
DATA_ALIGNMENT(D_L14_001B1F40, u32);

DialogStep D_L14_001B1F98[] DATA_SECTION(D_L14_001B1F98) = {
#include "data_inc/l14/D_L14_001B1F98.inc"
};
DATA_ALIGNMENT(D_L14_001B1F98, u32);

DialogStep D_L14_001B1FF0[] DATA_SECTION(D_L14_001B1FF0) = {
#include "data_inc/l14/D_L14_001B1FF0.inc"
};
DATA_ALIGNMENT(D_L14_001B1FF0, u32);

DialogStep D_L14_001B2048[] DATA_SECTION(D_L14_001B2048) = {
#include "data_inc/l14/D_L14_001B2048.inc"
};
DATA_ALIGNMENT(D_L14_001B2048, u32);

u32 D_L14_001B20A0[] DATA_SECTION(D_L14_001B20A0) = {
#include "data_inc/l14/D_L14_001B20A0.inc"
};

u32 D_L14_001B2E78[] DATA_SECTION(D_L14_001B2E78) = {
#include "data_inc/l14/D_L14_001B2E78.inc"
};

MenuTextItem D_L14_001B2EF8[] DATA_SECTION(D_L14_001B2EF8) = {
#include "data_inc/l14/D_L14_001B2EF8.inc"
};
DATA_ALIGNMENT(D_L14_001B2EF8, u32);

MenuListScreen D_L14_001B2F20 DATA_SECTION(D_L14_001B2F20) = {
#include "data_inc/l14/D_L14_001B2F20.inc"
};

char D_L14_001B2F70[24] DATA_SECTION(D_L14_001B2F70) =
#include "data_inc/l14/D_L14_001B2F70.inc"
    ;

MenuTextItem D_L14_001B2F88[] DATA_SECTION(D_L14_001B2F88) = {
#include "data_inc/l14/D_L14_001B2F88.inc"
};

MenuListScreen D_L14_001B2FB8 DATA_SECTION(D_L14_001B2FB8) = {
#include "data_inc/l14/D_L14_001B2FB8.inc"
};

MenuPage D_L14_001B3008 DATA_SECTION(D_L14_001B3008) = {
#include "data_inc/l14/D_L14_001B3008.inc"
};

MenuTextItem D_L14_001B3090[] DATA_SECTION(D_L14_001B3090) = {
#include "data_inc/l14/D_L14_001B3090.inc"
};

MenuTextItem D_L14_001B30A8[] DATA_SECTION(D_L14_001B30A8) = {
#include "data_inc/l14/D_L14_001B30A8.inc"
};

MenuTextItem D_L14_001B30C0[] DATA_SECTION(D_L14_001B30C0) = {
#include "data_inc/l14/D_L14_001B30C0.inc"
};

MenuTextItem D_L14_001B30D8[] DATA_SECTION(D_L14_001B30D8) = {
#include "data_inc/l14/D_L14_001B30D8.inc"
};

MenuTextItem D_L14_001B30F0[] DATA_SECTION(D_L14_001B30F0) = {
#include "data_inc/l14/D_L14_001B30F0.inc"
};

MenuTextItem D_L14_001B3108[] DATA_SECTION(D_L14_001B3108) = {
#include "data_inc/l14/D_L14_001B3108.inc"
};

MenuTextItem D_L14_001B3120[] DATA_SECTION(D_L14_001B3120) = {
#include "data_inc/l14/D_L14_001B3120.inc"
};

MenuListScreen D_L14_001B3138 DATA_SECTION(D_L14_001B3138) = {
#include "data_inc/l14/D_L14_001B3138.inc"
};

MenuListScreen D_L14_001B3188 DATA_SECTION(D_L14_001B3188) = {
#include "data_inc/l14/D_L14_001B3188.inc"
};

MenuListScreen D_L14_001B31D8 DATA_SECTION(D_L14_001B31D8) = {
#include "data_inc/l14/D_L14_001B31D8.inc"
};

MenuListScreen D_L14_001B3228 DATA_SECTION(D_L14_001B3228) = {
#include "data_inc/l14/D_L14_001B3228.inc"
};

MenuListScreen D_L14_001B3278 DATA_SECTION(D_L14_001B3278) = {
#include "data_inc/l14/D_L14_001B3278.inc"
};

MenuListScreen D_L14_001B32C8 DATA_SECTION(D_L14_001B32C8) = {
#include "data_inc/l14/D_L14_001B32C8.inc"
};

MenuListScreen D_L14_001B3318 DATA_SECTION(D_L14_001B3318) = {
#include "data_inc/l14/D_L14_001B3318.inc"
};

MenuPage D_L14_001B3368 DATA_SECTION(D_L14_001B3368) = {
#include "data_inc/l14/D_L14_001B3368.inc"
};

MenuLabelScreen D_L14_001B33F0 DATA_SECTION(D_L14_001B33F0) = {
#include "data_inc/l14/D_L14_001B33F0.inc"
};

MenuLabelScreen D_L14_001B3448 DATA_SECTION(D_L14_001B3448) = {
#include "data_inc/l14/D_L14_001B3448.inc"
};

MenuLabelScreen D_L14_001B34A0 DATA_SECTION(D_L14_001B34A0) = {
#include "data_inc/l14/D_L14_001B34A0.inc"
};

MenuLabelScreen D_L14_001B34F8 DATA_SECTION(D_L14_001B34F8) = {
#include "data_inc/l14/D_L14_001B34F8.inc"
};

MenuLabelScreen D_L14_001B3550 DATA_SECTION(D_L14_001B3550) = {
#include "data_inc/l14/D_L14_001B3550.inc"
};

MenuLabelScreen D_L14_001B35A8 DATA_SECTION(D_L14_001B35A8) = {
#include "data_inc/l14/D_L14_001B35A8.inc"
};

u32 D_L14_001B3600[] DATA_SECTION(D_L14_001B3600) = {
#include "data_inc/l14/D_L14_001B3600.inc"
};

u32 D_L14_001B3668[] DATA_SECTION(D_L14_001B3668) = {
#include "data_inc/l14/D_L14_001B3668.inc"
};

u32 D_L14_001B36D0[] DATA_SECTION(D_L14_001B36D0) = {
#include "data_inc/l14/D_L14_001B36D0.inc"
};

u32 D_L14_001B3738[] DATA_SECTION(D_L14_001B3738) = {
#include "data_inc/l14/D_L14_001B3738.inc"
};

MenuGridCell D_L14_001B37A0[] DATA_SECTION(D_L14_001B37A0) = {
#include "data_inc/l14/D_L14_001B37A0.inc"
};
DATA_ALIGNMENT(D_L14_001B37A0, u32);

MenuGridCell D_L14_001B37E0[] DATA_SECTION(D_L14_001B37E0) = {
#include "data_inc/l14/D_L14_001B37E0.inc"
};
DATA_ALIGNMENT(D_L14_001B37E0, u16);

MenuGridCell D_L14_001B3800[] DATA_SECTION(D_L14_001B3800) = {
#include "data_inc/l14/D_L14_001B3800.inc"
};
DATA_ALIGNMENT(D_L14_001B3800, u16);

MenuGridCell D_L14_001B3820[] DATA_SECTION(D_L14_001B3820) = {
#include "data_inc/l14/D_L14_001B3820.inc"
};
DATA_ALIGNMENT(D_L14_001B3820, u32);

MenuPage D_L14_001B3838 DATA_SECTION(D_L14_001B3838) = {
#include "data_inc/l14/D_L14_001B3838.inc"
};

MenuLabelScreen D_L14_001B38C0 DATA_SECTION(D_L14_001B38C0) = {
#include "data_inc/l14/D_L14_001B38C0.inc"
};

u32 D_L14_001B3918[] DATA_SECTION(D_L14_001B3918) = {
#include "data_inc/l14/D_L14_001B3918.inc"
};

u32 D_L14_001B39D8[] DATA_SECTION(D_L14_001B39D8) = {
#include "data_inc/l14/D_L14_001B39D8.inc"
};

u32 D_L14_001B3B00[] DATA_SECTION(D_L14_001B3B00) = {
#include "data_inc/l14/D_L14_001B3B00.inc"
};

u32 D_L14_001B3BC0[] DATA_SECTION(D_L14_001B3BC0) = {
#include "data_inc/l14/D_L14_001B3BC0.inc"
};

MenuTextItem D_L14_001B3C28[] DATA_SECTION(D_L14_001B3C28) = {
#include "data_inc/l14/D_L14_001B3C28.inc"
};
DATA_ALIGNMENT(D_L14_001B3C28, u32);

MenuListScreen D_L14_001B3C50 DATA_SECTION(D_L14_001B3C50) = {
#include "data_inc/l14/D_L14_001B3C50.inc"
};

MenuGridCell D_L14_001B3CA0[] DATA_SECTION(D_L14_001B3CA0) = {
#include "data_inc/l14/D_L14_001B3CA0.inc"
};
DATA_ALIGNMENT(D_L14_001B3CA0, u16);

MenuPage D_L14_001B3D38 DATA_SECTION(D_L14_001B3D38) = {
#include "data_inc/l14/D_L14_001B3D38.inc"
};

MenuLabelScreen D_L14_001B3DC0 DATA_SECTION(D_L14_001B3DC0) = {
#include "data_inc/l14/D_L14_001B3DC0.inc"
};

u32 D_L14_001B3E18[] DATA_SECTION(D_L14_001B3E18) = {
#include "data_inc/l14/D_L14_001B3E18.inc"
};

u32 D_L14_001B3E80[] DATA_SECTION(D_L14_001B3E80) = {
#include "data_inc/l14/D_L14_001B3E80.inc"
};

u32 D_L14_001B3EE8[] DATA_SECTION(D_L14_001B3EE8) = {
#include "data_inc/l14/D_L14_001B3EE8.inc"
};

MenuPage D_L14_001B3F98 DATA_SECTION(D_L14_001B3F98) = {
#include "data_inc/l14/D_L14_001B3F98.inc"
};

MenuLabelScreen D_L14_001B4020 DATA_SECTION(D_L14_001B4020) = {
#include "data_inc/l14/D_L14_001B4020.inc"
};

MenuLabelScreen D_L14_001B4078 DATA_SECTION(D_L14_001B4078) = {
#include "data_inc/l14/D_L14_001B4078.inc"
};

u32 D_L14_001B40D0[] DATA_SECTION(D_L14_001B40D0) = {
#include "data_inc/l14/D_L14_001B40D0.inc"
};

u32 D_L14_001B4138[] DATA_SECTION(D_L14_001B4138) = {
#include "data_inc/l14/D_L14_001B4138.inc"
};

u32 D_L14_001B41A0[] DATA_SECTION(D_L14_001B41A0) = {
#include "data_inc/l14/D_L14_001B41A0.inc"
};

MenuStreamScreen D_L14_001B4280 DATA_SECTION(D_L14_001B4280) = {
#include "data_inc/l14/D_L14_001B4280.inc"
};

MenuLabelScreen D_L14_001B42E8 DATA_SECTION(D_L14_001B42E8) = {
#include "data_inc/l14/D_L14_001B42E8.inc"
};

u32 D_L14_001B4340[] DATA_SECTION(D_L14_001B4340) = {
#include "data_inc/l14/D_L14_001B4340.inc"
};

MenuLabelScreen D_L14_001B43C0 DATA_SECTION(D_L14_001B43C0) = {
#include "data_inc/l14/D_L14_001B43C0.inc"
};

MenuPage D_L14_001B4418 DATA_SECTION(D_L14_001B4418) = {
#include "data_inc/l14/D_L14_001B4418.inc"
};

MenuStreamScreen D_L14_001B44A0 DATA_SECTION(D_L14_001B44A0) = {
#include "data_inc/l14/D_L14_001B44A0.inc"
};

MenuLabelScreen D_L14_001B4508 DATA_SECTION(D_L14_001B4508) = {
#include "data_inc/l14/D_L14_001B4508.inc"
};

MenuTextItem D_L14_001B4560[] DATA_SECTION(D_L14_001B4560) = {
#include "data_inc/l14/D_L14_001B4560.inc"
};

u32 D_L14_001B45A8[] DATA_SECTION(D_L14_001B45A8) = {
#include "data_inc/l14/D_L14_001B45A8.inc"
};

MenuLabelScreen D_L14_001B45C0 DATA_SECTION(D_L14_001B45C0) = {
#include "data_inc/l14/D_L14_001B45C0.inc"
};

MenuListScreen D_L14_001B4618 DATA_SECTION(D_L14_001B4618) = {
#include "data_inc/l14/D_L14_001B4618.inc"
};

MenuTextItem D_L14_001B4668[] DATA_SECTION(D_L14_001B4668) = {
#include "data_inc/l14/D_L14_001B4668.inc"
};
DATA_ALIGNMENT(D_L14_001B4668, u32);

MenuListScreen D_L14_001B4690 DATA_SECTION(D_L14_001B4690) = {
#include "data_inc/l14/D_L14_001B4690.inc"
};

MenuPage D_L14_001B46E0 DATA_SECTION(D_L14_001B46E0) = {
#include "data_inc/l14/D_L14_001B46E0.inc"
};

MenuLabelScreen D_L14_001B4768 DATA_SECTION(D_L14_001B4768) = {
#include "data_inc/l14/D_L14_001B4768.inc"
};

MenuTextItem D_L14_001B47C0[] DATA_SECTION(D_L14_001B47C0) = {
#include "data_inc/l14/D_L14_001B47C0.inc"
};
DATA_ALIGNMENT(D_L14_001B47C0, u32);

MenuListScreen D_L14_001B4ED8 DATA_SECTION(D_L14_001B4ED8) = {
#include "data_inc/l14/D_L14_001B4ED8.inc"
};

MenuLabelScreen D_L14_001B4F28 DATA_SECTION(D_L14_001B4F28) = {
#include "data_inc/l14/D_L14_001B4F28.inc"
};

MenuPage D_L14_001B4F80 DATA_SECTION(D_L14_001B4F80) = {
#include "data_inc/l14/D_L14_001B4F80.inc"
};

MenuLabelScreen D_L14_001B5008 DATA_SECTION(D_L14_001B5008) = {
#include "data_inc/l14/D_L14_001B5008.inc"
};

u32 D_L14_001B5060[] DATA_SECTION(D_L14_001B5060) = {
#include "data_inc/l14/D_L14_001B5060.inc"
};

MenuPage D_L14_001B50C8 DATA_SECTION(D_L14_001B50C8) = {
#include "data_inc/l14/D_L14_001B50C8.inc"
};

MenuLabelScreen D_L14_001B5150 DATA_SECTION(D_L14_001B5150) = {
#include "data_inc/l14/D_L14_001B5150.inc"
};

u32 D_L14_001B51A8[] DATA_SECTION(D_L14_001B51A8) = {
#include "data_inc/l14/D_L14_001B51A8.inc"
};

MenuListScreen D_L14_001B52C0 DATA_SECTION(D_L14_001B52C0) = {
#include "data_inc/l14/D_L14_001B52C0.inc"
};

MenuStreamScreen D_L14_001B5310 DATA_SECTION(D_L14_001B5310) = {
#include "data_inc/l14/D_L14_001B5310.inc"
};

MenuLabelScreen D_L14_001B5378 DATA_SECTION(D_L14_001B5378) = {
#include "data_inc/l14/D_L14_001B5378.inc"
};

MenuPage D_L14_001B53D0 DATA_SECTION(D_L14_001B53D0) = {
#include "data_inc/l14/D_L14_001B53D0.inc"
};

MenuLabelScreen D_L14_001B5458 DATA_SECTION(D_L14_001B5458) = {
#include "data_inc/l14/D_L14_001B5458.inc"
};

MenuStreamScreen D_L14_001B54B0 DATA_SECTION(D_L14_001B54B0) = {
#include "data_inc/l14/D_L14_001B54B0.inc"
};

MenuTextItem D_L14_001B5518[] DATA_SECTION(D_L14_001B5518) = {
#include "data_inc/l14/D_L14_001B5518.inc"
};

MenuListScreen D_L14_001B5578 DATA_SECTION(D_L14_001B5578) = {
#include "data_inc/l14/D_L14_001B5578.inc"
};

u32 D_L14_001B55C8[] DATA_SECTION(D_L14_001B55C8) = {
#include "data_inc/l14/D_L14_001B55C8.inc"
};

MenuLabelScreen D_L14_001B55E8 DATA_SECTION(D_L14_001B55E8) = {
#include "data_inc/l14/D_L14_001B55E8.inc"
};

MenuPage D_L14_001B5640 DATA_SECTION(D_L14_001B5640) = {
#include "data_inc/l14/D_L14_001B5640.inc"
};

MenuLabelScreen D_L14_001B56C8 DATA_SECTION(D_L14_001B56C8) = {
#include "data_inc/l14/D_L14_001B56C8.inc"
};

u32 D_L14_001B5720[] DATA_SECTION(D_L14_001B5720) = {
#include "data_inc/l14/D_L14_001B5720.inc"
};

u32 D_L14_001B5760[] DATA_SECTION(D_L14_001B5760) = {
#include "data_inc/l14/D_L14_001B5760.inc"
};

MenuPage D_L14_001B57A0 DATA_SECTION(D_L14_001B57A0) = {
#include "data_inc/l14/D_L14_001B57A0.inc"
};

MenuLabelScreen D_L14_001B5828 DATA_SECTION(D_L14_001B5828) = {
#include "data_inc/l14/D_L14_001B5828.inc"
};

u32 D_L14_001B5880[] DATA_SECTION(D_L14_001B5880) = {
#include "data_inc/l14/D_L14_001B5880.inc"
};

MenuStreamScreen D_L14_001B58E8 DATA_SECTION(D_L14_001B58E8) = {
#include "data_inc/l14/D_L14_001B58E8.inc"
};

MenuLabelScreen D_L14_001B5950 DATA_SECTION(D_L14_001B5950) = {
#include "data_inc/l14/D_L14_001B5950.inc"
};

u32 D_L14_001B59A8[] DATA_SECTION(D_L14_001B59A8) = {
#include "data_inc/l14/D_L14_001B59A8.inc"
};

u32 D_L14_001B5A68[] DATA_SECTION(D_L14_001B5A68) = {
#include "data_inc/l14/D_L14_001B5A68.inc"
};

MenuPage D_L14_001B5B28 DATA_SECTION(D_L14_001B5B28) = {
#include "data_inc/l14/D_L14_001B5B28.inc"
};

MenuLabelScreen D_L14_001B5BB0 DATA_SECTION(D_L14_001B5BB0) = {
#include "data_inc/l14/D_L14_001B5BB0.inc"
};

u32 D_L14_001B5C08[] DATA_SECTION(D_L14_001B5C08) = {
#include "data_inc/l14/D_L14_001B5C08.inc"
};

MenuStreamScreen D_L14_001B5C70 DATA_SECTION(D_L14_001B5C70) = {
#include "data_inc/l14/D_L14_001B5C70.inc"
};

MenuLabelScreen D_L14_001B5CD8 DATA_SECTION(D_L14_001B5CD8) = {
#include "data_inc/l14/D_L14_001B5CD8.inc"
};

MenuLabelScreen D_L14_001B5D30 DATA_SECTION(D_L14_001B5D30) = {
#include "data_inc/l14/D_L14_001B5D30.inc"
};

MenuPage D_L14_001B5D88 DATA_SECTION(D_L14_001B5D88) = {
#include "data_inc/l14/D_L14_001B5D88.inc"
};

MenuLabelScreen D_L14_001B5E10 DATA_SECTION(D_L14_001B5E10) = {
#include "data_inc/l14/D_L14_001B5E10.inc"
};

MenuTextItem D_L14_001B5E68[] DATA_SECTION(D_L14_001B5E68) = {
#include "data_inc/l14/D_L14_001B5E68.inc"
};
DATA_ALIGNMENT(D_L14_001B5E68, u32);

u32 D_L14_001B5E90[] DATA_SECTION(D_L14_001B5E90) = {
#include "data_inc/l14/D_L14_001B5E90.inc"
};

MenuLabelScreen D_L14_001B5F58 DATA_SECTION(D_L14_001B5F58) = {
#include "data_inc/l14/D_L14_001B5F58.inc"
};

u32 D_L14_001B5FB0[] DATA_SECTION(D_L14_001B5FB0) = {
#include "data_inc/l14/D_L14_001B5FB0.inc"
};

u32 D_L14_001B5FD8[] DATA_SECTION(D_L14_001B5FD8) = {
#include "data_inc/l14/D_L14_001B5FD8.inc"
};

MenuPage D_L14_001B6018 DATA_SECTION(D_L14_001B6018) = {
#include "data_inc/l14/D_L14_001B6018.inc"
};

MenuLabelScreen D_L14_001B60A0 DATA_SECTION(D_L14_001B60A0) = {
#include "data_inc/l14/D_L14_001B60A0.inc"
};

u32 D_L14_001B60F8[] DATA_SECTION(D_L14_001B60F8) = {
#include "data_inc/l14/D_L14_001B60F8.inc"
};

MenuPage D_L14_001B6148 DATA_SECTION(D_L14_001B6148) = {
#include "data_inc/l14/D_L14_001B6148.inc"
};

u32 D_L14_001B61D0[] DATA_SECTION(D_L14_001B61D0) = {
#include "data_inc/l14/D_L14_001B61D0.inc"
};

MenuLabelScreen D_L14_001B6258 DATA_SECTION(D_L14_001B6258) = {
#include "data_inc/l14/D_L14_001B6258.inc"
};

MenuLabelScreen D_L14_001B62B0 DATA_SECTION(D_L14_001B62B0) = {
#include "data_inc/l14/D_L14_001B62B0.inc"
};

u32 D_L14_001B6308[] DATA_SECTION(D_L14_001B6308) = {
#include "data_inc/l14/D_L14_001B6308.inc"
};

u32 D_L14_001B6360[] DATA_SECTION(D_L14_001B6360) = {
#include "data_inc/l14/D_L14_001B6360.inc"
};

u32 D_L14_001B63B0[] DATA_SECTION(D_L14_001B63B0) = {
#include "data_inc/l14/D_L14_001B63B0.inc"
};

MenuTextItem D_L14_001B6400[] DATA_SECTION(D_L14_001B6400) = {
#include "data_inc/l14/D_L14_001B6400.inc"
};
DATA_ALIGNMENT(D_L14_001B6400, u32);

MenuListScreen D_L14_001B6428 DATA_SECTION(D_L14_001B6428) = {
#include "data_inc/l14/D_L14_001B6428.inc"
};

MenuStreamScreen D_L14_001B6478 DATA_SECTION(D_L14_001B6478) = {
#include "data_inc/l14/D_L14_001B6478.inc"
};

MenuPage D_L14_001B64E0 DATA_SECTION(D_L14_001B64E0) = {
#include "data_inc/l14/D_L14_001B64E0.inc"
};

MenuLabelScreen D_L14_001B6568 DATA_SECTION(D_L14_001B6568) = {
#include "data_inc/l14/D_L14_001B6568.inc"
};

u32 D_L14_001B65C0[] DATA_SECTION(D_L14_001B65C0) = {
#include "data_inc/l14/D_L14_001B65C0.inc"
};

u32 D_L14_001B6620[] DATA_SECTION(D_L14_001B6620) = {
#include "data_inc/l14/D_L14_001B6620.inc"
};

MenuPage D_L14_001B6660 DATA_SECTION(D_L14_001B6660) = {
#include "data_inc/l14/D_L14_001B6660.inc"
};

u32 D_L14_001B66E8[] DATA_SECTION(D_L14_001B66E8) = {
#include "data_inc/l14/D_L14_001B66E8.inc"
};

MenuPage D_L14_001B6738 DATA_SECTION(D_L14_001B6738) = {
#include "data_inc/l14/D_L14_001B6738.inc"
};

MenuLabelScreen D_L14_001B67C0 DATA_SECTION(D_L14_001B67C0) = {
#include "data_inc/l14/D_L14_001B67C0.inc"
};

MenuStreamScreen D_L14_001B6818 DATA_SECTION(D_L14_001B6818) = {
#include "data_inc/l14/D_L14_001B6818.inc"
};

u32 D_L14_001B6880[] DATA_SECTION(D_L14_001B6880) = {
#include "data_inc/l14/D_L14_001B6880.inc"
};

u32 D_L14_001B68E0[] DATA_SECTION(D_L14_001B68E0) = {
#include "data_inc/l14/D_L14_001B68E0.inc"
};

u32 D_L14_001B6948[] DATA_SECTION(D_L14_001B6948) = {
#include "data_inc/l14/D_L14_001B6948.inc"
};

u32 D_L14_001B6A08[] DATA_SECTION(D_L14_001B6A08) = {
#include "data_inc/l14/D_L14_001B6A08.inc"
};

MenuLabelScreen D_L14_001B6A30 DATA_SECTION(D_L14_001B6A30) = {
#include "data_inc/l14/D_L14_001B6A30.inc"
};

u32 D_L14_001B6A88[] DATA_SECTION(D_L14_001B6A88) = {
#include "data_inc/l14/D_L14_001B6A88.inc"
};

MenuLabelScreen D_L14_001B6AB0 DATA_SECTION(D_L14_001B6AB0) = {
#include "data_inc/l14/D_L14_001B6AB0.inc"
};

MenuPage D_L14_001B6B08 DATA_SECTION(D_L14_001B6B08) = {
#include "data_inc/l14/D_L14_001B6B08.inc"
};

MenuStreamScreen D_L14_001B6B90 DATA_SECTION(D_L14_001B6B90) = {
#include "data_inc/l14/D_L14_001B6B90.inc"
};

u32 D_L14_001B6BF8[] DATA_SECTION(D_L14_001B6BF8) = {
#include "data_inc/l14/D_L14_001B6BF8.inc"
};

u32 D_L14_001B6D38[] DATA_SECTION(D_L14_001B6D38) = {
#include "data_inc/l14/D_L14_001B6D38.inc"
};

u32 D_L14_001B6DE0[] DATA_SECTION(D_L14_001B6DE0) = {
#include "data_inc/l14/D_L14_001B6DE0.inc"
};

u32 D_L14_001B6E10[] DATA_SECTION(D_L14_001B6E10) = {
#include "data_inc/l14/D_L14_001B6E10.inc"
};

MenuListScreen D_L14_001B6F00 DATA_SECTION(D_L14_001B6F00) = {
#include "data_inc/l14/D_L14_001B6F00.inc"
};

u32 D_L14_001B6F50[] DATA_SECTION(D_L14_001B6F50) = {
#include "data_inc/l14/D_L14_001B6F50.inc"
};

u32 D_L14_001B6FD0[] DATA_SECTION(D_L14_001B6FD0) = {
#include "data_inc/l14/D_L14_001B6FD0.inc"
};

u32 D_L14_001B7038[] DATA_SECTION(D_L14_001B7038) = {
#include "data_inc/l14/D_L14_001B7038.inc"
};

u32 D_L14_001B7180[] DATA_SECTION(D_L14_001B7180) = {
#include "data_inc/l14/D_L14_001B7180.inc"
};

u32 D_L14_001B71D0[] DATA_SECTION(D_L14_001B71D0) = {
#include "data_inc/l14/D_L14_001B71D0.inc"
};

MenuTextItem D_L14_001B7228[] DATA_SECTION(D_L14_001B7228) = {
#include "data_inc/l14/D_L14_001B7228.inc"
};
DATA_ALIGNMENT(D_L14_001B7228, u32);

MenuListScreen D_L14_001B7250 DATA_SECTION(D_L14_001B7250) = {
#include "data_inc/l14/D_L14_001B7250.inc"
};

MenuPage D_L14_001B72A0 DATA_SECTION(D_L14_001B72A0) = {
#include "data_inc/l14/D_L14_001B72A0.inc"
};

MenuLabelScreen D_L14_001B7328 DATA_SECTION(D_L14_001B7328) = {
#include "data_inc/l14/D_L14_001B7328.inc"
};

MenuTextItem D_L14_001B7380[] DATA_SECTION(D_L14_001B7380) = {
#include "data_inc/l14/D_L14_001B7380.inc"
};

int D_L14_001B73F8[] DATA_SECTION(D_L14_001B73F8) = {
#include "data_inc/l14/D_L14_001B73F8.inc"
};

MenuLabelScreen D_L14_001B7420 DATA_SECTION(D_L14_001B7420) = {
#include "data_inc/l14/D_L14_001B7420.inc"
};

MenuListScreen D_L14_001B7478 DATA_SECTION(D_L14_001B7478) = {
#include "data_inc/l14/D_L14_001B7478.inc"
};

u32 D_L14_001B74C8[] DATA_SECTION(D_L14_001B74C8) = {
#include "data_inc/l14/D_L14_001B74C8.inc"
};

MenuLabelScreen D_L14_001B7640 DATA_SECTION(D_L14_001B7640) = {
#include "data_inc/l14/D_L14_001B7640.inc"
};

u32 D_L14_001B7698[] DATA_SECTION(D_L14_001B7698) = {
#include "data_inc/l14/D_L14_001B7698.inc"
};

MenuStreamScreen D_L14_001B76F0 DATA_SECTION(D_L14_001B76F0) = {
#include "data_inc/l14/D_L14_001B76F0.inc"
};

MenuStreamScreen D_L14_001B7758 DATA_SECTION(D_L14_001B7758) = {
#include "data_inc/l14/D_L14_001B7758.inc"
};

MenuPage D_L14_001B77C0 DATA_SECTION(D_L14_001B77C0) = {
#include "data_inc/l14/D_L14_001B77C0.inc"
};

MenuLabelScreen D_L14_001B7848 DATA_SECTION(D_L14_001B7848) = {
#include "data_inc/l14/D_L14_001B7848.inc"
};

u32 D_L14_001B78A0[] DATA_SECTION(D_L14_001B78A0) = {
#include "data_inc/l14/D_L14_001B78A0.inc"
};

MenuStreamScreen D_L14_001B78F8 DATA_SECTION(D_L14_001B78F8) = {
#include "data_inc/l14/D_L14_001B78F8.inc"
};

MenuTextItem D_L14_001B7960[] DATA_SECTION(D_L14_001B7960) = {
#include "data_inc/l14/D_L14_001B7960.inc"
};
DATA_ALIGNMENT(D_L14_001B7960, u32);

u32 D_L14_001B7AD8[] DATA_SECTION(D_L14_001B7AD8) = {
#include "data_inc/l14/D_L14_001B7AD8.inc"
};

MenuLabelScreen D_L14_001B7BC8 DATA_SECTION(D_L14_001B7BC8) = {
#include "data_inc/l14/D_L14_001B7BC8.inc"
};

MenuListScreen D_L14_001B7C20 DATA_SECTION(D_L14_001B7C20) = {
#include "data_inc/l14/D_L14_001B7C20.inc"
};

MenuPage D_L14_001B7C70 DATA_SECTION(D_L14_001B7C70) = {
#include "data_inc/l14/D_L14_001B7C70.inc"
};

u32 D_L14_001B7CF8[] DATA_SECTION(D_L14_001B7CF8) = {
#include "data_inc/l14/D_L14_001B7CF8.inc"
};

MenuTextItem D_L14_001B7DB8[] DATA_SECTION(D_L14_001B7DB8) = {
#include "data_inc/l14/D_L14_001B7DB8.inc"
};
DATA_ALIGNMENT(D_L14_001B7DB8, u32);

u32 D_L14_001B7DE0[] DATA_SECTION(D_L14_001B7DE0) = {
#include "data_inc/l14/D_L14_001B7DE0.inc"
};

u32 D_L14_001B7EE0[] DATA_SECTION(D_L14_001B7EE0) = {
#include "data_inc/l14/D_L14_001B7EE0.inc"
};

u32 D_L14_001B7F38[] DATA_SECTION(D_L14_001B7F38) = {
#include "data_inc/l14/D_L14_001B7F38.inc"
};

u32 D_L14_001B7FC0[] DATA_SECTION(D_L14_001B7FC0) = {
#include "data_inc/l14/D_L14_001B7FC0.inc"
};

u32 D_L14_001B8018[] DATA_SECTION(D_L14_001B8018) = {
#include "data_inc/l14/D_L14_001B8018.inc"
};

int D_L14_001B806C DATA_SECTION(D_L14_001B806C) = {0};

MenuStreamScreen D_L14_001B8070 DATA_SECTION(D_L14_001B8070) = {
#include "data_inc/l14/D_L14_001B8070.inc"
};

u32 D_L14_001B80D8[] DATA_SECTION(D_L14_001B80D8) = {
#include "data_inc/l14/D_L14_001B80D8.inc"
};

MenuStreamScreen D_L14_001B8160 DATA_SECTION(D_L14_001B8160) = {
#include "data_inc/l14/D_L14_001B8160.inc"
};

MenuLabelScreen D_L14_001B81C8 DATA_SECTION(D_L14_001B81C8) = {
#include "data_inc/l14/D_L14_001B81C8.inc"
};

MenuTextItem D_L14_001B8220[] DATA_SECTION(D_L14_001B8220) = {
#include "data_inc/l14/D_L14_001B8220.inc"
};

MenuListScreen D_L14_001B8250 DATA_SECTION(D_L14_001B8250) = {
#include "data_inc/l14/D_L14_001B8250.inc"
};

u32 D_L14_001B82A0[] DATA_SECTION(D_L14_001B82A0) = {
#include "data_inc/l14/D_L14_001B82A0.inc"
};

MenuLabelScreen D_L14_001B8318 DATA_SECTION(D_L14_001B8318) = {
#include "data_inc/l14/D_L14_001B8318.inc"
};

MenuPage D_L14_001B8370 DATA_SECTION(D_L14_001B8370) = {
#include "data_inc/l14/D_L14_001B8370.inc"
};

MenuLabelScreen D_L14_001B83F8 DATA_SECTION(D_L14_001B83F8) = {
#include "data_inc/l14/D_L14_001B83F8.inc"
};

MenuTextItem D_L14_001B8450[] DATA_SECTION(D_L14_001B8450) = {
#include "data_inc/l14/D_L14_001B8450.inc"
};

MenuListScreen D_L14_001B8480 DATA_SECTION(D_L14_001B8480) = {
#include "data_inc/l14/D_L14_001B8480.inc"
};

MenuStreamScreen D_L14_001B84D0 DATA_SECTION(D_L14_001B84D0) = {
#include "data_inc/l14/D_L14_001B84D0.inc"
};

MenuTextItem D_L14_001B8538[] DATA_SECTION(D_L14_001B8538) = {
#include "data_inc/l14/D_L14_001B8538.inc"
};
DATA_ALIGNMENT(D_L14_001B8538, u32);

MenuListScreen D_L14_001B8560 DATA_SECTION(D_L14_001B8560) = {
#include "data_inc/l14/D_L14_001B8560.inc"
};

MenuPage D_L14_001B85B0 DATA_SECTION(D_L14_001B85B0) = {
#include "data_inc/l14/D_L14_001B85B0.inc"
};

MenuLabelScreen D_L14_001B8638 DATA_SECTION(D_L14_001B8638) = {
#include "data_inc/l14/D_L14_001B8638.inc"
};

MenuOption D_L14_001B8690[13] DATA_SECTION(D_L14_001B8690) = {0};
DATA_ALIGNMENT(D_L14_001B8690, u32);

u32 D_L14_001B8798[] DATA_SECTION(D_L14_001B8798) = {
#include "data_inc/l14/D_L14_001B8798.inc"
};

MenuTextItem D_L14_001B87D8[] DATA_SECTION(D_L14_001B87D8) = {
#include "data_inc/l14/D_L14_001B87D8.inc"
};
DATA_ALIGNMENT(D_L14_001B87D8, u32);

MenuListScreen D_L14_001B8800 DATA_SECTION(D_L14_001B8800) = {
#include "data_inc/l14/D_L14_001B8800.inc"
};

MenuPage D_L14_001B8850 DATA_SECTION(D_L14_001B8850) = {
#include "data_inc/l14/D_L14_001B8850.inc"
};

MenuLabelScreen D_L14_001B88D8 DATA_SECTION(D_L14_001B88D8) = {
#include "data_inc/l14/D_L14_001B88D8.inc"
};

MenuTextItem D_L14_001B8930[] DATA_SECTION(D_L14_001B8930) = {
#include "data_inc/l14/D_L14_001B8930.inc"
};
DATA_ALIGNMENT(D_L14_001B8930, u32);

MenuListScreen D_L14_001B8958 DATA_SECTION(D_L14_001B8958) = {
#include "data_inc/l14/D_L14_001B8958.inc"
};

MenuTextItem D_L14_001B89A8[] DATA_SECTION(D_L14_001B89A8) = {
#include "data_inc/l14/D_L14_001B89A8.inc"
};

MenuListScreen D_L14_001B8B10 DATA_SECTION(D_L14_001B8B10) = {
#include "data_inc/l14/D_L14_001B8B10.inc"
};

MenuPage D_L14_001B8B60 DATA_SECTION(D_L14_001B8B60) = {
#include "data_inc/l14/D_L14_001B8B60.inc"
};

MenuLabelScreen D_L14_001B8BE8 DATA_SECTION(D_L14_001B8BE8) = {
#include "data_inc/l14/D_L14_001B8BE8.inc"
};

MenuTextItem D_L14_001B8C40[] DATA_SECTION(D_L14_001B8C40) = {
#include "data_inc/l14/D_L14_001B8C40.inc"
};

MenuTextItem D_L14_001B8C70[] DATA_SECTION(D_L14_001B8C70) = {
#include "data_inc/l14/D_L14_001B8C70.inc"
};
DATA_ALIGNMENT(D_L14_001B8C70, u32);

MenuTextItem D_L14_001B8CC8[] DATA_SECTION(D_L14_001B8CC8) = {
#include "data_inc/l14/D_L14_001B8CC8.inc"
};
DATA_ALIGNMENT(D_L14_001B8CC8, u32);

MenuTextItem D_L14_001B8D08[] DATA_SECTION(D_L14_001B8D08) = {
#include "data_inc/l14/D_L14_001B8D08.inc"
};

MenuTextItem D_L14_001B8D68[] DATA_SECTION(D_L14_001B8D68) = {
#include "data_inc/l14/D_L14_001B8D68.inc"
};
DATA_ALIGNMENT(D_L14_001B8D68, u32);

MenuTextItem D_L14_001B8D90[] DATA_SECTION(D_L14_001B8D90) = {
#include "data_inc/l14/D_L14_001B8D90.inc"
};

MenuTextItem D_L14_001B8DD8[] DATA_SECTION(D_L14_001B8DD8) = {
#include "data_inc/l14/D_L14_001B8DD8.inc"
};
DATA_ALIGNMENT(D_L14_001B8DD8, u32);

MenuTextItem D_L14_001B8E00[] DATA_SECTION(D_L14_001B8E00) = {
#include "data_inc/l14/D_L14_001B8E00.inc"
};
DATA_ALIGNMENT(D_L14_001B8E00, u32);

MenuTextItem D_L14_001B8E40[] DATA_SECTION(D_L14_001B8E40) = {
#include "data_inc/l14/D_L14_001B8E40.inc"
};

MenuTextItem D_L14_001B8EA0[] DATA_SECTION(D_L14_001B8EA0) = {
#include "data_inc/l14/D_L14_001B8EA0.inc"
};
DATA_ALIGNMENT(D_L14_001B8EA0, u32);

MenuTextItem D_L14_001B8EC8[] DATA_SECTION(D_L14_001B8EC8) = {
#include "data_inc/l14/D_L14_001B8EC8.inc"
};
DATA_ALIGNMENT(D_L14_001B8EC8, u32);

MenuTextItem D_L14_001B8F20[] DATA_SECTION(D_L14_001B8F20) = {
#include "data_inc/l14/D_L14_001B8F20.inc"
};
DATA_ALIGNMENT(D_L14_001B8F20, u32);

MenuTextItem D_L14_001B8F60[] DATA_SECTION(D_L14_001B8F60) = {
#include "data_inc/l14/D_L14_001B8F60.inc"
};
DATA_ALIGNMENT(D_L14_001B8F60, u32);

MenuTextItem D_L14_001B8FA0[] DATA_SECTION(D_L14_001B8FA0) = {
#include "data_inc/l14/D_L14_001B8FA0.inc"
};

MenuTextItem D_L14_001B8FE8[] DATA_SECTION(D_L14_001B8FE8) = {
#include "data_inc/l14/D_L14_001B8FE8.inc"
};

MenuTextItem D_L14_001B9030[] DATA_SECTION(D_L14_001B9030) = {
#include "data_inc/l14/D_L14_001B9030.inc"
};

u32 D_L14_001B9060[] DATA_SECTION(D_L14_001B9060) = {
#include "data_inc/l14/D_L14_001B9060.inc"
};

MenuListScreen D_L14_001B90F8 DATA_SECTION(D_L14_001B90F8) = {
#include "data_inc/l14/D_L14_001B90F8.inc"
};

MenuPage D_L14_001B9148 DATA_SECTION(D_L14_001B9148) = {
#include "data_inc/l14/D_L14_001B9148.inc"
};

MenuTextItem D_L14_001B91D0[] DATA_SECTION(D_L14_001B91D0) = {
#include "data_inc/l14/D_L14_001B91D0.inc"
};

MenuTextItem D_L14_001B91E8[] DATA_SECTION(D_L14_001B91E8) = {
#include "data_inc/l14/D_L14_001B91E8.inc"
};

MenuTextItem D_L14_001B9200[] DATA_SECTION(D_L14_001B9200) = {
#include "data_inc/l14/D_L14_001B9200.inc"
};

MenuListScreen D_L14_001B9218 DATA_SECTION(D_L14_001B9218) = {
#include "data_inc/l14/D_L14_001B9218.inc"
};

MenuListScreen D_L14_001B9268 DATA_SECTION(D_L14_001B9268) = {
#include "data_inc/l14/D_L14_001B9268.inc"
};

MenuListScreen D_L14_001B92B8 DATA_SECTION(D_L14_001B92B8) = {
#include "data_inc/l14/D_L14_001B92B8.inc"
};

u32 D_L14_001B9308[] DATA_SECTION(D_L14_001B9308) = {
#include "data_inc/l14/D_L14_001B9308.inc"
};

MenuListScreen D_L14_001B93E8 DATA_SECTION(D_L14_001B93E8) = {
#include "data_inc/l14/D_L14_001B93E8.inc"
};

MenuPage D_L14_001B9438 DATA_SECTION(D_L14_001B9438) = {
#include "data_inc/l14/D_L14_001B9438.inc"
};

MenuPage D_L14_001B94C0 DATA_SECTION(D_L14_001B94C0) = {
#include "data_inc/l14/D_L14_001B94C0.inc"
};

MenuLabelScreen D_L14_001B9548 DATA_SECTION(D_L14_001B9548) = {
#include "data_inc/l14/D_L14_001B9548.inc"
};

MenuTextItem D_L14_001B95A0[] DATA_SECTION(D_L14_001B95A0) = {
#include "data_inc/l14/D_L14_001B95A0.inc"
};

MenuListScreen D_L14_001B95E8 DATA_SECTION(D_L14_001B95E8) = {
#include "data_inc/l14/D_L14_001B95E8.inc"
};

MenuPage D_L14_001B9638 DATA_SECTION(D_L14_001B9638) = {
#include "data_inc/l14/D_L14_001B9638.inc"
};

MenuLabelScreen D_L14_001B96C0 DATA_SECTION(D_L14_001B96C0) = {
#include "data_inc/l14/D_L14_001B96C0.inc"
};

u32 D_L14_001B9718[] DATA_SECTION(D_L14_001B9718) = {
#include "data_inc/l14/D_L14_001B9718.inc"
};

u32 D_L14_001B9740[] DATA_SECTION(D_L14_001B9740) = {
#include "data_inc/l14/D_L14_001B9740.inc"
};

u32 D_L14_001B9780[] DATA_SECTION(D_L14_001B9780) = {
#include "data_inc/l14/D_L14_001B9780.inc"
};

MenuPage D_L14_001B9808 DATA_SECTION(D_L14_001B9808) = {
#include "data_inc/l14/D_L14_001B9808.inc"
};

MenuLabelScreen D_L14_001B9890 DATA_SECTION(D_L14_001B9890) = {
#include "data_inc/l14/D_L14_001B9890.inc"
};

u32 D_L14_001B98E8[] DATA_SECTION(D_L14_001B98E8) = {
#include "data_inc/l14/D_L14_001B98E8.inc"
};

u32 D_L14_001B9938[] DATA_SECTION(D_L14_001B9938) = {
#include "data_inc/l14/D_L14_001B9938.inc"
};

u32 D_L14_001B9968[] DATA_SECTION(D_L14_001B9968) = {
#include "data_inc/l14/D_L14_001B9968.inc"
};

MenuPage D_L14_001B9A40 DATA_SECTION(D_L14_001B9A40) = {
#include "data_inc/l14/D_L14_001B9A40.inc"
};

u32 D_L14_001B9AC8[] DATA_SECTION(D_L14_001B9AC8) = {
#include "data_inc/l14/D_L14_001B9AC8.inc"
};

MenuGridCell D_L14_001BAC70[15] DATA_SECTION(D_L14_001BAC70) = {0};
DATA_ALIGNMENT(D_L14_001BAC70, u16);

int D_L14_001BAD08[16] DATA_SECTION(D_L14_001BAD08) = {0};

MenuGridCell D_L14_001BAD48[14] DATA_SECTION(D_L14_001BAD48) = {0};
DATA_ALIGNMENT(D_L14_001BAD48, u32);

int D_L14_001BADD8[14] DATA_SECTION(D_L14_001BADD8) = {0};

int D_L14_001BAE10[14] DATA_SECTION(D_L14_001BAE10) = {0};

u32 D_L14_001BAE48[70] DATA_SECTION(D_L14_001BAE48) = {0};

int oltanis_moby_killed[856] DATA_SECTION(D_L14_001BAF60) = {0};

u32 oltanis_checkpoint_level_state[] DATA_SECTION(D_L14_001BBCC0) = {
#include "data_inc/l14/D_L14_001BBCC0.inc"
};

float D_L14_001BE870[] DATA_SECTION(D_L14_001BE870) = {
#include "data_inc/l14/D_L14_001BE870.inc"
};

u32 D_L14_001BEED0[] DATA_SECTION(D_L14_001BEED0) = {
#include "data_inc/l14/D_L14_001BEED0.inc"
};

float D_L14_001BF370[] DATA_SECTION(D_L14_001BF370) = {
#include "data_inc/l14/D_L14_001BF370.inc"
};

float D_L14_001BF9D0[] DATA_SECTION(D_L14_001BF9D0) = {
#include "data_inc/l14/D_L14_001BF9D0.inc"
};

u32 D_L14_001BFC40[] DATA_SECTION(D_L14_001BFC40) = {
#include "data_inc/l14/D_L14_001BFC40.inc"
};

float D_L14_001BFDC0[] DATA_SECTION(D_L14_001BFDC0) = {
#include "data_inc/l14/D_L14_001BFDC0.inc"
};

u8 D_L14_001C0000[] DATA_SECTION(D_L14_001C0000) = {
#include "data_inc/l14/D_L14_001C0000.inc"
};

u8 D_L14_001C0003[] DATA_SECTION(D_L14_001C0003) = {
#include "data_inc/l14/D_L14_001C0003.inc"
};

u8 D_L14_001C0005[] DATA_SECTION(D_L14_001C0005) = {
#include "data_inc/l14/D_L14_001C0005.inc"
};

u8 D_L14_001C0017[] DATA_SECTION(D_L14_001C0017) = {
#include "data_inc/l14/D_L14_001C0017.inc"
};

u8 D_L14_001C001C[] DATA_SECTION(D_L14_001C001C) = {
#include "data_inc/l14/D_L14_001C001C.inc"
};

u8 D_L14_001C001F[] DATA_SECTION(D_L14_001C001F) = {
#include "data_inc/l14/D_L14_001C001F.inc"
};

u8 D_L14_001C0025[] DATA_SECTION(D_L14_001C0025) = {
#include "data_inc/l14/D_L14_001C0025.inc"
};

float D_L14_001C0030[] DATA_SECTION(D_L14_001C0030) = {
#include "data_inc/l14/D_L14_001C0030.inc"
};

u32 D_L14_001C0340[] DATA_SECTION(D_L14_001C0340) = {
#include "data_inc/l14/D_L14_001C0340.inc"
};

u32 D_L14_001C0640[] DATA_SECTION(D_L14_001C0640) = {
#include "data_inc/l14/D_L14_001C0640.inc"
};

float D_L14_001C0950[] DATA_SECTION(D_L14_001C0950) = {
#include "data_inc/l14/D_L14_001C0950.inc"
};

u32 D_L14_001C0BF0[] DATA_SECTION(D_L14_001C0BF0) = {
#include "data_inc/l14/D_L14_001C0BF0.inc"
};

u32 D_L14_001C0DD0[] DATA_SECTION(D_L14_001C0DD0) = {
#include "data_inc/l14/D_L14_001C0DD0.inc"
};

char D_L14_001C28CC[4] DATA_SECTION(D_L14_001C28CC) =
#include "data_inc/l14/D_L14_001C28CC.inc"
    ;

u32 D_L14_001C28D0[] DATA_SECTION(D_L14_001C28D0) = {
#include "data_inc/l14/D_L14_001C28D0.inc"
};

u32 D_L14_001C3190[] DATA_SECTION(D_L14_001C3190) = {
#include "data_inc/l14/D_L14_001C3190.inc"
};

u32 D_L14_001C3220[] DATA_SECTION(D_L14_001C3220) = {
#include "data_inc/l14/D_L14_001C3220.inc"
};

u32 D_L14_001C37B0[] DATA_SECTION(D_L14_001C37B0) = {
#include "data_inc/l14/D_L14_001C37B0.inc"
};

u32 D_L14_001C39B0[] DATA_SECTION(D_L14_001C39B0) = {
#include "data_inc/l14/D_L14_001C39B0.inc"
};

u32 oltanis_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L14_001C46B0) = {
#include "data_inc/l14/D_L14_001C46B0.inc"
};

u8 D_L14_001D0000 DATA_SECTION(D_L14_001D0000) = 0;

u8 D_L14_001D0001[20] DATA_SECTION(D_L14_001D0001) = {0};

u8 D_L14_001D0015[6] DATA_SECTION(D_L14_001D0015) = {0};

u8 D_L14_001D001B[2] DATA_SECTION(D_L14_001D001B) = {0};

u8 D_L14_001D001D[6] DATA_SECTION(D_L14_001D001D) = {0};

u8 D_L14_001D0023 DATA_SECTION(D_L14_001D0023) = 0;

u16 D_L14_001D0024[5] DATA_SECTION(D_L14_001D0024) = {0};

u16 D_L14_001D002E[16025] DATA_SECTION(D_L14_001D002E) = {0};

u32 blarg_heavy_interceptor_light_ring_vertex_positions[] DATA_SECTION(D_L14_001D7D60) = {
#include "data_inc/l14/D_L14_001D7D60.inc"
};

float blarg_heavy_interceptor_light_ring_texture_coordinates[] DATA_SECTION(D_L14_001D8138) = {
#include "data_inc/l14/D_L14_001D8138.inc"
};

s32 blarg_heavy_interceptor_light_ring_vertex_colors[] DATA_SECTION(D_L14_001D83C8) = {
#include "data_inc/l14/D_L14_001D83C8.inc"
};

int blarg_heavy_interceptor_light_ring_fade_values[] DATA_SECTION(D_L14_001D8510) = {
#include "data_inc/l14/D_L14_001D8510.inc"
};

float interceptor_quad_corners[] DATA_SECTION(D_L14_001D8900) = {
#include "data_inc/l14/D_L14_001D8900.inc"
};

float oltanis_glow_quad_corners[] DATA_SECTION(D_L14_001D8940) = {
#include "data_inc/l14/D_L14_001D8940.inc"
};

int interceptor_drawn_save_ids[] DATA_SECTION(D_L14_001D8980) = {
#include "data_inc/l14/D_L14_001D8980.inc"
};

float plasmabot_effect_quad_corners[] DATA_SECTION(D_L14_001D8B50) = {
#include "data_inc/l14/D_L14_001D8B50.inc"
};

float plasmabot_glow_quad_vertex_offsets[] DATA_SECTION(D_L14_001D8B90) = {
#include "data_inc/l14/D_L14_001D8B90.inc"
};

u32 hovertank_bomb_release_flash[] DATA_SECTION(D_L14_001D8BD0) = {
#include "data_inc/l14/D_L14_001D8BD0.inc"
};

float D_L14_001D8C20[] DATA_SECTION(D_L14_001D8C20) = {
#include "data_inc/l14/D_L14_001D8C20.inc"
};

u32 D_L14_001D9000[] DATA_SECTION(D_L14_001D9000) = {
#include "data_inc/l14/D_L14_001D9000.inc"
};

float D_L14_001D91E0[] DATA_SECTION(D_L14_001D91E0) = {
#include "data_inc/l14/D_L14_001D91E0.inc"
};

float D_L14_001D93D0[] DATA_SECTION(D_L14_001D93D0) = {
#include "data_inc/l14/D_L14_001D93D0.inc"
};

u32 D_L14_001D97F0[] DATA_SECTION(D_L14_001D97F0) = {
#include "data_inc/l14/D_L14_001D97F0.inc"
};

float D_L14_001D99F0[] DATA_SECTION(D_L14_001D99F0) = {
#include "data_inc/l14/D_L14_001D99F0.inc"
};

float D_L14_001D9C00[] DATA_SECTION(D_L14_001D9C00) = {
#include "data_inc/l14/D_L14_001D9C00.inc"
};

u32 D_L14_001DA020[] DATA_SECTION(D_L14_001DA020) = {
#include "data_inc/l14/D_L14_001DA020.inc"
};

float D_L14_001DA220[] DATA_SECTION(D_L14_001DA220) = {
#include "data_inc/l14/D_L14_001DA220.inc"
};

float D_L14_001DA430[] DATA_SECTION(D_L14_001DA430) = {
#include "data_inc/l14/D_L14_001DA430.inc"
};

u32 D_L14_001DA700[] DATA_SECTION(D_L14_001DA700) = {
#include "data_inc/l14/D_L14_001DA700.inc"
};

u32 D_L14_001DA8C0[] DATA_SECTION(D_L14_001DA8C0) = {
#include "data_inc/l14/D_L14_001DA8C0.inc"
};

u32 racer_glow_quad_corners[] DATA_SECTION(D_L14_001DE840) = {
#include "data_inc/l14/D_L14_001DE840.inc"
};

u16 D_L14_001E0000 DATA_SECTION(D_L14_001E0000) =
#include "data_inc/l14/D_L14_001E0000.inc"
    ;

u8 D_L14_001E0002[] DATA_SECTION(D_L14_001E0002) = {
#include "data_inc/l14/D_L14_001E0002.inc"
};

u8 D_L14_001E001D DATA_SECTION(D_L14_001E001D) = 0;

u8 D_L14_001E001E[] DATA_SECTION(D_L14_001E001E) = {
#include "data_inc/l14/D_L14_001E001E.inc"
};

u8 D_L14_001E0021[] DATA_SECTION(D_L14_001E0021) = {
#include "data_inc/l14/D_L14_001E0021.inc"
};

u8 D_L14_001E0024[] DATA_SECTION(D_L14_001E0024) = {
#include "data_inc/l14/D_L14_001E0024.inc"
};

u8 D_L14_001E0027[] DATA_SECTION(D_L14_001E0027) = {
#include "data_inc/l14/D_L14_001E0027.inc"
};

float D_L14_001E002C DATA_SECTION(D_L14_001E002C) =
#include "data_inc/l14/D_L14_001E002C.inc"
    ;

float D_L14_001E0030[] DATA_SECTION(D_L14_001E0030) = {
#include "data_inc/l14/D_L14_001E0030.inc"
};

float wind_spark_quad_corners[] DATA_SECTION(D_L14_001E0090) = {
#include "data_inc/l14/D_L14_001E0090.inc"
};

float lightning_main_arc_points[4] DATA_SECTION(D_L14_001E00D0) = {0};

u32 D_L14_001E00E0[148] DATA_SECTION(D_L14_001E00E0) = {0};

float lightning_main_arc_penultimate_point[8] DATA_SECTION(D_L14_001E0330) = {0};

unsigned short lightning_main_arc_point_ages[40] DATA_SECTION(D_L14_001E0350) = {0};

float lightning_branch_points[192] DATA_SECTION(D_L14_001E03A0) = {0};

unsigned short lightning_branch_point_ages[48] DATA_SECTION(D_L14_001E06A0) = {0};

u32 city_lift_rail_points[] DATA_SECTION(D_L14_001E0700) = {
#include "data_inc/l14/D_L14_001E0700.inc"
};

u32 electric_beam_base_uv[] DATA_SECTION(D_L14_001E6320) = {
#include "data_inc/l14/D_L14_001E6320.inc"
};

u32 D_L14_001E6380[] DATA_SECTION(D_L14_001E6380) = {
#include "data_inc/l14/D_L14_001E6380.inc"
};

u32 D_L14_001E9F80[] DATA_SECTION(D_L14_001E9F80) = {
#include "data_inc/l14/D_L14_001E9F80.inc"
};

u32 oltanis_textured_grid[] DATA_SECTION(D_L14_001E9FA0) = {
#include "data_inc/l14/D_L14_001E9FA0.inc"
};

float D_L14_001EA000[] DATA_SECTION(D_L14_001EA000) = {
#include "data_inc/l14/D_L14_001EA000.inc"
};

u32 swing_target_heights[] DATA_SECTION(D_L14_001EE920) = {
#include "data_inc/l14/D_L14_001EE920.inc"
};

float D_L14_001EEA40[] DATA_SECTION(D_L14_001EEA40) = {
#include "data_inc/l14/D_L14_001EEA40.inc"
};

float D_L14_001EEA70[] DATA_SECTION(D_L14_001EEA70) = {
#include "data_inc/l14/D_L14_001EEA70.inc"
};

float D_L14_001EEAA0[] DATA_SECTION(D_L14_001EEAA0) = {
#include "data_inc/l14/D_L14_001EEAA0.inc"
};

float D_L14_001EF1A0[] DATA_SECTION(D_L14_001EF1A0) = {
#include "data_inc/l14/D_L14_001EF1A0.inc"
};

float D_L14_001EF6C0[] DATA_SECTION(D_L14_001EF6C0) = {
#include "data_inc/l14/D_L14_001EF6C0.inc"
};

float D_L14_001EF7D0[] DATA_SECTION(D_L14_001EF7D0) = {
#include "data_inc/l14/D_L14_001EF7D0.inc"
};

float D_L14_001EF860[] DATA_SECTION(D_L14_001EF860) = {
#include "data_inc/l14/D_L14_001EF860.inc"
};

float D_L14_001EF900[] DATA_SECTION(D_L14_001EF900) = {
#include "data_inc/l14/D_L14_001EF900.inc"
};

u16 D_L14_001EFD20[] DATA_SECTION(D_L14_001EFD20) = {
#include "data_inc/l14/D_L14_001EFD20.inc"
};

u16 D_L14_001EFFF6[] DATA_SECTION(D_L14_001EFFF6) = {
#include "data_inc/l14/D_L14_001EFFF6.inc"
};

float D_L14_001F0000[] DATA_SECTION(D_L14_001F0000) = {
#include "data_inc/l14/D_L14_001F0000.inc"
};

u8 D_L14_001F0018[] DATA_SECTION(D_L14_001F0018) = {
#include "data_inc/l14/D_L14_001F0018.inc"
};

u8 D_L14_001F001D[] DATA_SECTION(D_L14_001F001D) = {
#include "data_inc/l14/D_L14_001F001D.inc"
};

u8 D_L14_001F001F[] DATA_SECTION(D_L14_001F001F) = {
#include "data_inc/l14/D_L14_001F001F.inc"
};

u16 D_L14_001F0022[] DATA_SECTION(D_L14_001F0022) = {
#include "data_inc/l14/D_L14_001F0022.inc"
};

u8 D_L14_001F0028[] DATA_SECTION(D_L14_001F0028) = {
#include "data_inc/l14/D_L14_001F0028.inc"
};

u8 D_L14_001F002D[] DATA_SECTION(D_L14_001F002D) = {
#include "data_inc/l14/D_L14_001F002D.inc"
};

u8 D_L14_001F0031[] DATA_SECTION(D_L14_001F0031) = {
#include "data_inc/l14/D_L14_001F0031.inc"
};

float D_L14_001F0140[] DATA_SECTION(D_L14_001F0140) = {
#include "data_inc/l14/D_L14_001F0140.inc"
};

float D_L14_001F07B0[] DATA_SECTION(D_L14_001F07B0) = {
#include "data_inc/l14/D_L14_001F07B0.inc"
};

float D_L14_001F08A0[] DATA_SECTION(D_L14_001F08A0) = {
#include "data_inc/l14/D_L14_001F08A0.inc"
};

float D_L14_001F0CC0[] DATA_SECTION(D_L14_001F0CC0) = {
#include "data_inc/l14/D_L14_001F0CC0.inc"
};

float D_L14_001F0D60[] DATA_SECTION(D_L14_001F0D60) = {
#include "data_inc/l14/D_L14_001F0D60.inc"
};

float D_L14_001F0F80[] DATA_SECTION(D_L14_001F0F80) = {
#include "data_inc/l14/D_L14_001F0F80.inc"
};

float D_L14_001F1070[] DATA_SECTION(D_L14_001F1070) = {
#include "data_inc/l14/D_L14_001F1070.inc"
};

float D_L14_001F1300[] DATA_SECTION(D_L14_001F1300) = {
#include "data_inc/l14/D_L14_001F1300.inc"
};

float D_L14_001F13F0[] DATA_SECTION(D_L14_001F13F0) = {
#include "data_inc/l14/D_L14_001F13F0.inc"
};

float D_L14_001F1540[] DATA_SECTION(D_L14_001F1540) = {
#include "data_inc/l14/D_L14_001F1540.inc"
};

float D_L14_001F1760[] DATA_SECTION(D_L14_001F1760) = {
#include "data_inc/l14/D_L14_001F1760.inc"
};

float D_L14_001F1780[] DATA_SECTION(D_L14_001F1780) = {
#include "data_inc/l14/D_L14_001F1780.inc"
};

float D_L14_001F17A0[] DATA_SECTION(D_L14_001F17A0) = {
#include "data_inc/l14/D_L14_001F17A0.inc"
};

float D_L14_001F1C50[] DATA_SECTION(D_L14_001F1C50) = {
#include "data_inc/l14/D_L14_001F1C50.inc"
};

float D_L14_001F1FC0[] DATA_SECTION(D_L14_001F1FC0) = {
#include "data_inc/l14/D_L14_001F1FC0.inc"
};

float D_L14_001F2070[] DATA_SECTION(D_L14_001F2070) = {
#include "data_inc/l14/D_L14_001F2070.inc"
};

float D_L14_001F20D0[] DATA_SECTION(D_L14_001F20D0) = {
#include "data_inc/l14/D_L14_001F20D0.inc"
};

float D_L14_001F2140[] DATA_SECTION(D_L14_001F2140) = {
#include "data_inc/l14/D_L14_001F2140.inc"
};

float D_L14_001F2400[] DATA_SECTION(D_L14_001F2400) = {
#include "data_inc/l14/D_L14_001F2400.inc"
};

float D_L14_001F26C0[] DATA_SECTION(D_L14_001F26C0) = {
#include "data_inc/l14/D_L14_001F26C0.inc"
};

float D_L14_001F2B10[] DATA_SECTION(D_L14_001F2B10) = {
#include "data_inc/l14/D_L14_001F2B10.inc"
};

float D_L14_001F2BB0[] DATA_SECTION(D_L14_001F2BB0) = {
#include "data_inc/l14/D_L14_001F2BB0.inc"
};

float D_L14_001F2E70[] DATA_SECTION(D_L14_001F2E70) = {
#include "data_inc/l14/D_L14_001F2E70.inc"
};

float D_L14_001F2EE0[] DATA_SECTION(D_L14_001F2EE0) = {
#include "data_inc/l14/D_L14_001F2EE0.inc"
};

float D_L14_001F3050[] DATA_SECTION(D_L14_001F3050) = {
#include "data_inc/l14/D_L14_001F3050.inc"
};

float D_L14_001F30F0[] DATA_SECTION(D_L14_001F30F0) = {
#include "data_inc/l14/D_L14_001F30F0.inc"
};

float D_L14_001F32A0[] DATA_SECTION(D_L14_001F32A0) = {
#include "data_inc/l14/D_L14_001F32A0.inc"
};

float D_L14_001F3340[] DATA_SECTION(D_L14_001F3340) = {
#include "data_inc/l14/D_L14_001F3340.inc"
};

float D_L14_001F3420[] DATA_SECTION(D_L14_001F3420) = {
#include "data_inc/l14/D_L14_001F3420.inc"
};

float D_L14_001F3590[] DATA_SECTION(D_L14_001F3590) = {
#include "data_inc/l14/D_L14_001F3590.inc"
};

float D_L14_001F35C0[] DATA_SECTION(D_L14_001F35C0) = {
#include "data_inc/l14/D_L14_001F35C0.inc"
};

u32 D_L14_001F35F0[] DATA_SECTION(D_L14_001F35F0) = {
#include "data_inc/l14/D_L14_001F35F0.inc"
};

u32 D_L14_001F3CF0[] DATA_SECTION(D_L14_001F3CF0) = {
#include "data_inc/l14/D_L14_001F3CF0.inc"
};

float D_L14_001F4210[] DATA_SECTION(D_L14_001F4210) = {
#include "data_inc/l14/D_L14_001F4210.inc"
};

u32 D_L14_001F4320[] DATA_SECTION(D_L14_001F4320) = {
#include "data_inc/l14/D_L14_001F4320.inc"
};

float D_L14_001F43B0[] DATA_SECTION(D_L14_001F43B0) = {
#include "data_inc/l14/D_L14_001F43B0.inc"
};

u32 D_L14_001F4450[] DATA_SECTION(D_L14_001F4450) = {
#include "data_inc/l14/D_L14_001F4450.inc"
};

u32 D_L14_001F4870[] DATA_SECTION(D_L14_001F4870) = {
#include "data_inc/l14/D_L14_001F4870.inc"
};

u32 D_L14_001F4C90[] DATA_SECTION(D_L14_001F4C90) = {
#include "data_inc/l14/D_L14_001F4C90.inc"
};

u32 D_L14_001F5300[] DATA_SECTION(D_L14_001F5300) = {
#include "data_inc/l14/D_L14_001F5300.inc"
};

u32 D_L14_001F53F0[] DATA_SECTION(D_L14_001F53F0) = {
#include "data_inc/l14/D_L14_001F53F0.inc"
};

u32 D_L14_001F5810[] DATA_SECTION(D_L14_001F5810) = {
#include "data_inc/l14/D_L14_001F5810.inc"
};

u32 D_L14_001F58B0[] DATA_SECTION(D_L14_001F58B0) = {
#include "data_inc/l14/D_L14_001F58B0.inc"
};

float D_L14_001F5AD0[] DATA_SECTION(D_L14_001F5AD0) = {
#include "data_inc/l14/D_L14_001F5AD0.inc"
};

float D_L14_001F5BC0[] DATA_SECTION(D_L14_001F5BC0) = {
#include "data_inc/l14/D_L14_001F5BC0.inc"
};

float D_L14_001F5E50[] DATA_SECTION(D_L14_001F5E50) = {
#include "data_inc/l14/D_L14_001F5E50.inc"
};

u32 D_L14_001F5F40[] DATA_SECTION(D_L14_001F5F40) = {
#include "data_inc/l14/D_L14_001F5F40.inc"
};

u32 D_L14_001F6090[] DATA_SECTION(D_L14_001F6090) = {
#include "data_inc/l14/D_L14_001F6090.inc"
};

u32 level14_textured_effect_list[] DATA_SECTION(D_L14_001F62C0) = {
#include "data_inc/l14/D_L14_001F62C0.inc"
};

RaceCameraKey race_camera_keys[] DATA_SECTION(D_L14_001F67C8) = {
#include "data_inc/l14/D_L14_001F67C8.inc"
};

float race_robot_fire_progress[] DATA_SECTION(D_L14_001F6F48) = {
#include "data_inc/l14/D_L14_001F6F48.inc"
};

float race_lean_progress[] DATA_SECTION(D_L14_001F6F78) = {
#include "data_inc/l14/D_L14_001F6F78.inc"
};

u32 race_rail_distances[] DATA_SECTION(D_L14_001F6FC0) = {
#include "data_inc/l14/D_L14_001F6FC0.inc"
};

u32 D_L14_001FA6E8[2] DATA_SECTION(D_L14_001FA6E8) = {0};

u32 D_L14_001FA8F8[2] DATA_SECTION(D_L14_001FA8F8) = {0};

u32 D_L14_001FA944[] DATA_SECTION(D_L14_001FA944) = {
#include "data_inc/l14/D_L14_001FA944.inc"
};

u32 D_L14_001FABCC[] DATA_SECTION(D_L14_001FABCC) = {
#include "data_inc/l14/D_L14_001FABCC.inc"
};

char D_L14_001FB230[24] DATA_SECTION(D_L14_001FB230) =
#include "data_inc/l14/D_L14_001FB230.inc"
    ;

char D_L14_001FB248[24] DATA_SECTION(D_L14_001FB248) =
#include "data_inc/l14/D_L14_001FB248.inc"
    ;

char D_L14_001FB260[24] DATA_SECTION(D_L14_001FB260) =
#include "data_inc/l14/D_L14_001FB260.inc"
    ;

char D_L14_001FB278[24] DATA_SECTION(D_L14_001FB278) =
#include "data_inc/l14/D_L14_001FB278.inc"
    ;

char D_L14_001FB290[24] DATA_SECTION(D_L14_001FB290) =
#include "data_inc/l14/D_L14_001FB290.inc"
    ;

char D_L14_001FB2A8[24] DATA_SECTION(D_L14_001FB2A8) =
#include "data_inc/l14/D_L14_001FB2A8.inc"
    ;

char D_L14_001FB2C0[24] DATA_SECTION(D_L14_001FB2C0) =
#include "data_inc/l14/D_L14_001FB2C0.inc"
    ;

char D_L14_001FB2D8[24] DATA_SECTION(D_L14_001FB2D8) =
#include "data_inc/l14/D_L14_001FB2D8.inc"
    ;

char D_L14_001FB2F0[24] DATA_SECTION(D_L14_001FB2F0) =
#include "data_inc/l14/D_L14_001FB2F0.inc"
    ;

char D_L14_001FB308[32] DATA_SECTION(D_L14_001FB308) =
#include "data_inc/l14/D_L14_001FB308.inc"
    ;

u32 D_L14_001FB328[] DATA_SECTION(D_L14_001FB328) = {
#include "data_inc/l14/D_L14_001FB328.inc"
};

u32 D_L14_001FBE78[2] DATA_SECTION(D_L14_001FBE78) = {0};

u32 D_L14_001FBEC4[3] DATA_SECTION(D_L14_001FBEC4) = {0};

char plasmabot_missing_intro_path_format[64] DATA_SECTION(D_L14_001FBED0) =
#include "data_inc/l14/D_L14_001FBED0.inc"
    ;

char plasmabot_empty_intro_path_format[88] DATA_SECTION(D_L14_001FBF10) =
#include "data_inc/l14/D_L14_001FBF10.inc"
    ;

char plasmabot_missing_bound_path_format[64] DATA_SECTION(D_L14_001FBF68) =
#include "data_inc/l14/D_L14_001FBF68.inc"
    ;

char plasmabot_empty_bound_path_format[88] DATA_SECTION(D_L14_001FBFA8) =
#include "data_inc/l14/D_L14_001FBFA8.inc"
    ;

char plasmabot_missing_hatch_index_format[80] DATA_SECTION(D_L14_001FC000) =
#include "data_inc/l14/D_L14_001FC000.inc"
    ;

u32 D_L14_001FC088[2] DATA_SECTION(D_L14_001FC088) = {0};

char machinegun_turret_no_aiming_cuboid_msg[40] DATA_SECTION(D_L14_001FC0C0) =
#include "data_inc/l14/D_L14_001FC0C0.inc"
    ;

char machinegun_turret_no_waking_cuboid_msg[40] DATA_SECTION(D_L14_001FC0E8) =
#include "data_inc/l14/D_L14_001FC0E8.inc"
    ;

u32 D_L14_001FC12C DATA_SECTION(D_L14_001FC12C) = 0;

char hovertank_no_intro_path_msg[40] DATA_SECTION(D_L14_001FC160) =
#include "data_inc/l14/D_L14_001FC160.inc"
    ;

char hovertank_empty_intro_path_msg[64] DATA_SECTION(D_L14_001FC188) =
#include "data_inc/l14/D_L14_001FC188.inc"
    ;

char hovertank_no_bound_path_msg[40] DATA_SECTION(D_L14_001FC1C8) =
#include "data_inc/l14/D_L14_001FC1C8.inc"
    ;

char hovertank_empty_bound_path_msg[64] DATA_SECTION(D_L14_001FC1F0) =
#include "data_inc/l14/D_L14_001FC1F0.inc"
    ;

char hovertank_no_bomb_path_msg[40] DATA_SECTION(D_L14_001FC230) =
#include "data_inc/l14/D_L14_001FC230.inc"
    ;

char hovertank_empty_bomb_path_msg[] DATA_SECTION(D_L14_001FC258) =
#include "data_inc/l14/D_L14_001FC258.inc"
    ;

char hovertank_no_exit_path_msg[40] DATA_SECTION(D_L14_001FC290) =
#include "data_inc/l14/D_L14_001FC290.inc"
    ;

char hovertank_empty_exit_path_msg[] DATA_SECTION(D_L14_001FC2B8) =
#include "data_inc/l14/D_L14_001FC2B8.inc"
    ;

u32 D_L14_001FC318[2] DATA_SECTION(D_L14_001FC318) = {0};

u32 D_L14_001FC350[] DATA_SECTION(D_L14_001FC350) = {
#include "data_inc/l14/D_L14_001FC350.inc"
};

u32 D_L14_001FC8BC[] DATA_SECTION(D_L14_001FC8BC) = {
#include "data_inc/l14/D_L14_001FC8BC.inc"
};

u32 D_L14_001FC978[] DATA_SECTION(D_L14_001FC978) = {
#include "data_inc/l14/D_L14_001FC978.inc"
};

u32 swing_shuttle_no_target_msg[] DATA_SECTION(D_L14_001FCBB0) = {
#include "data_inc/l14/D_L14_001FCBB0.inc"
};

char wind_control_no_push_cuboid_msg[96] DATA_SECTION(D_L14_001FCCF0) =
#include "data_inc/l14/D_L14_001FCCF0.inc"
    ;

char wind_control_no_fx_area_msg[] DATA_SECTION(D_L14_001FCD50) =
#include "data_inc/l14/D_L14_001FCD50.inc"
    ;

char wind_control_no_fx_act_msg[96] DATA_SECTION(D_L14_001FCDA8) =
#include "data_inc/l14/D_L14_001FCDA8.inc"
    ;

char path_mine_no_path_msg[64] DATA_SECTION(D_L14_001FCE08) =
#include "data_inc/l14/D_L14_001FCE08.inc"
    ;

u32 path_mine_empty_path_msg[] DATA_SECTION(D_L14_001FCE48) = {
#include "data_inc/l14/D_L14_001FCE48.inc"
};

u32 D_L14_001FCEB4[] DATA_SECTION(D_L14_001FCEB4) = {
#include "data_inc/l14/D_L14_001FCEB4.inc"
};

u32 D_L14_001FCF24[3] DATA_SECTION(D_L14_001FCF24) = {0};

u32 D_L14_001FCF44[] DATA_SECTION(D_L14_001FCF44) = {
#include "data_inc/l14/D_L14_001FCF44.inc"
};

char enemy_fighter_no_path_msg[] DATA_SECTION(D_L14_001FD180) =
#include "data_inc/l14/D_L14_001FD180.inc"
    ;

char enemy_fighter_path_unset_msg[80] DATA_SECTION(D_L14_001FD1B8) =
#include "data_inc/l14/D_L14_001FD1B8.inc"
    ;

char enemy_fighter_921_no_path_msg[] DATA_SECTION(D_L14_001FD208) =
#include "data_inc/l14/D_L14_001FD208.inc"
    ;

char enemy_fighter_921_path_unset_msg[80] DATA_SECTION(D_L14_001FD240) =
#include "data_inc/l14/D_L14_001FD240.inc"
    ;

char minebot_no_fly_path_msg[56] DATA_SECTION(D_L14_001FD290) =
#include "data_inc/l14/D_L14_001FD290.inc"
    ;

char minebot_empty_fly_path_msg[72] DATA_SECTION(D_L14_001FD2C8) =
#include "data_inc/l14/D_L14_001FD2C8.inc"
    ;

char minebot_no_exit_path_msg[56] DATA_SECTION(D_L14_001FD310) =
#include "data_inc/l14/D_L14_001FD310.inc"
    ;

char minebot_empty_exit_path_msg[72] DATA_SECTION(D_L14_001FD348) =
#include "data_inc/l14/D_L14_001FD348.inc"
    ;

char minebot_no_activation_cuboid_msg[64] DATA_SECTION(D_L14_001FD390) =
#include "data_inc/l14/D_L14_001FD390.inc"
    ;

u32 D_L14_001FD3EC[] DATA_SECTION(D_L14_001FD3EC) = {
#include "data_inc/l14/D_L14_001FD3EC.inc"
};

char flying_car_no_path_msg[56] DATA_SECTION(D_L14_001FD488) =
#include "data_inc/l14/D_L14_001FD488.inc"
    ;

u32 flying_car_path_unset_msg[] DATA_SECTION(D_L14_001FD4C0) = {
#include "data_inc/l14/D_L14_001FD4C0.inc"
};
