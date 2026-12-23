/* Level 15 (Quartu), its data records
   data: 0x00166680 to 0x001E3940
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/burst_colors.h"
#include "structs/camera.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/moby.h"
#include "structs/small_records.h"
#include "structs/vector.h"

float D_L15_00166680[] DATA_SECTION(D_L15_00166680) = {
#include "data_inc/l15/D_L15_00166680.inc"
};

u32 l15_camera[80] DATA_SECTION(D_L15_00167300) = {0};

float quartu_camera_pos[6] DATA_SECTION(D_L15_00167440) = {0};

float quartu_camera_yaw[10] DATA_SECTION(D_L15_00167458) = {0};

u32 quartu_current_camera[4] DATA_SECTION(D_L15_00167480) = {0};

CameraFollow quartu_camera_follow[2] DATA_SECTION(D_L15_00167490) = {0};

u32 D_L15_00167650[] DATA_SECTION(D_L15_00167650) = {
#include "data_inc/l15/D_L15_00167650.inc"
};

u32 D_L15_0016A6C0[] DATA_SECTION(D_L15_0016A6C0) = {
#include "data_inc/l15/D_L15_0016A6C0.inc"
};

int quartu_render_setup_packet_default[] DATA_SECTION(D_L15_0016CE00) = {
#include "data_inc/l15/D_L15_0016CE00.inc"
};

u32 quartu_cutscene_state[] DATA_SECTION(D_L15_0016CEE0) = {
#include "data_inc/l15/D_L15_0016CEE0.inc"
};

u8 D_L15_00170000 DATA_SECTION(D_L15_00170000) = 0;

u8 D_L15_00170001[2] DATA_SECTION(D_L15_00170001) = {0};

u8 D_L15_00170003[4] DATA_SECTION(D_L15_00170003) = {0};

u8 D_L15_00170007[8] DATA_SECTION(D_L15_00170007) = {0};

u8 D_L15_0017000F[3] DATA_SECTION(D_L15_0017000F) = {0};

u8 D_L15_00170012[3] DATA_SECTION(D_L15_00170012) = {0};

u8 D_L15_00170015[2] DATA_SECTION(D_L15_00170015) = {0};

u8 D_L15_00170017[2] DATA_SECTION(D_L15_00170017) = {0};

u8 D_L15_00170019[9] DATA_SECTION(D_L15_00170019) = {0};

u8 D_L15_00170022[31] DATA_SECTION(D_L15_00170022) = {0};

u8 D_L15_00170041[] DATA_SECTION(D_L15_00170041) = {
#include "data_inc/l15/D_L15_00170041.inc"
};

u32 quartu_coll_hit[6] DATA_SECTION(D_L15_001744C0) = {0};

int quartu_coll_hit_moby DATA_SECTION(D_L15_001744D8) = {0};

u32 quartu_coll_hit_type DATA_SECTION(D_L15_001744DC) = 0;

u32 quartu_coll_hit_point[4] DATA_SECTION(D_L15_001744E0) = {0};

u32 D_L15_001744F0[4132] DATA_SECTION(D_L15_001744F0) = {0};

Moby *quartu_coll_sphere_moby_hits[128] DATA_SECTION(D_L15_00178580) = {0};

u32 quartu_moby_hits[] DATA_SECTION(D_L15_00178780) = {
#include "data_inc/l15/D_L15_00178780.inc"
};

HelpState quartu_help_popup_state[] DATA_SECTION(D_L15_00179A90) = {
#include "data_inc/l15/D_L15_00179A90.inc"
};

u32 quartu_idle_fidgets[] DATA_SECTION(D_L15_00179F10) = {
#include "data_inc/l15/D_L15_00179F10.inc"
};

u32 quartu_idle_fidget_wait_timers[] DATA_SECTION(D_L15_00179F70) = {
#include "data_inc/l15/D_L15_00179F70.inc"
};

u32 quartu_item_defs[] DATA_SECTION(D_L15_0017A140) = {
#include "data_inc/l15/D_L15_0017A140.inc"
};

u32 quartu_hero_joint_eases[16] DATA_SECTION(D_L15_0017AD00) = {0};

u32 quartu_hero_bob_attach_euler[] DATA_SECTION(D_L15_0017AD40) = {
#include "data_inc/l15/D_L15_0017AD40.inc"
};

u32 quartu_clank_joint_ease_big_head_scale[] DATA_SECTION(D_L15_0017C0EC) = {
#include "data_inc/l15/D_L15_0017C0EC.inc"
};

u32 quartu_hologuise_joint_ease_head_scale[] DATA_SECTION(D_L15_0017C24C) = {
#include "data_inc/l15/D_L15_0017C24C.inc"
};

HeroAttack quartu_attack_records[] DATA_SECTION(D_L15_0017C2A8) = {
#include "data_inc/l15/D_L15_0017C2A8.inc"
};
DATA_ALIGNMENT(D_L15_0017C2A8, u32);

float quartu_hero_speed_steps[] DATA_SECTION(D_L15_0017C438) = {
#include "data_inc/l15/D_L15_0017C438.inc"
};

float quartu_hero_speed_steps_3[] DATA_SECTION(D_L15_0017C444) = {
#include "data_inc/l15/D_L15_0017C444.inc"
};

u32 quartu_hero_run_jump_anim_ids[] DATA_SECTION(D_L15_0017C458) = {
#include "data_inc/l15/D_L15_0017C458.inc"
};

float quartu_hero_anim_blend_curves[] DATA_SECTION(D_L15_0017C470) = {
#include "data_inc/l15/D_L15_0017C470.inc"
};

HeroVelocityKey quartu_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L15_0017C5A0) = {
#include "data_inc/l15/D_L15_0017C5A0.inc"
};
DATA_ALIGNMENT(D_L15_0017C5A0, u32);

HeroVelocityKey quartu_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L15_0017C5E0) = {
#include "data_inc/l15/D_L15_0017C5E0.inc"
};

u32 quartu_hero_swim_speed_by_frame[] DATA_SECTION(D_L15_0017C640) = {
#include "data_inc/l15/D_L15_0017C640.inc"
};

HudRingSlot D_L15_0017E140[] DATA_SECTION(D_L15_0017E140) = {
#include "data_inc/l15/D_L15_0017E140.inc"
};

u32 D_L15_0017E220[] DATA_SECTION(D_L15_0017E220) = {
#include "data_inc/l15/D_L15_0017E220.inc"
};

u8 D_L15_00180000[5] DATA_SECTION(D_L15_00180000) = {0};

u8 D_L15_00180005[3] DATA_SECTION(D_L15_00180005) = {0};

u16 D_L15_00180008[3] DATA_SECTION(D_L15_00180008) = {0};

u8 D_L15_0018000E[5] DATA_SECTION(D_L15_0018000E) = {0};

u8 D_L15_00180013[5] DATA_SECTION(D_L15_00180013) = {0};

u16 D_L15_00180018 DATA_SECTION(D_L15_00180018) = 0;

u16 D_L15_0018001A[4] DATA_SECTION(D_L15_0018001A) = {0};

u16 D_L15_00180022[11] DATA_SECTION(D_L15_00180022) = {0};

u32 D_L15_00180038[578] DATA_SECTION(D_L15_00180038) = {0};

u32 quartu_point_lights[] DATA_SECTION(D_L15_00180940) = {
#include "data_inc/l15/D_L15_00180940.inc"
};

int quartu_map_filter_unlocked_flags DATA_SECTION(D_L15_00184B28) = {0};

u32 quartu_map_filter_unlocked_flags_1[] DATA_SECTION(D_L15_00184B2C) = {
#include "data_inc/l15/D_L15_00184B2C.inc"
};

Mission D_L15_001852C0[] DATA_SECTION(D_L15_001852C0) = {
#include "data_inc/l15/D_L15_001852C0.inc"
};

MapIcon D_L15_00185310[] DATA_SECTION(D_L15_00185310) = {
#include "data_inc/l15/D_L15_00185310.inc"
};

Mission D_L15_00185360[] DATA_SECTION(D_L15_00185360) = {
#include "data_inc/l15/D_L15_00185360.inc"
};

MapIcon D_L15_00185428[] DATA_SECTION(D_L15_00185428) = {
#include "data_inc/l15/D_L15_00185428.inc"
};

Mission D_L15_001854F0[] DATA_SECTION(D_L15_001854F0) = {
#include "data_inc/l15/D_L15_001854F0.inc"
};

MapIcon D_L15_001855E0[] DATA_SECTION(D_L15_001855E0) = {
#include "data_inc/l15/D_L15_001855E0.inc"
};

Mission D_L15_001856F8[] DATA_SECTION(D_L15_001856F8) = {
#include "data_inc/l15/D_L15_001856F8.inc"
};

MapIcon D_L15_00185860[] DATA_SECTION(D_L15_00185860) = {
#include "data_inc/l15/D_L15_00185860.inc"
};

Mission D_L15_00185A68[] DATA_SECTION(D_L15_00185A68) = {
#include "data_inc/l15/D_L15_00185A68.inc"
};

MapIcon D_L15_00185AE0[] DATA_SECTION(D_L15_00185AE0) = {
#include "data_inc/l15/D_L15_00185AE0.inc"
};

Mission D_L15_00185B80[] DATA_SECTION(D_L15_00185B80) = {
#include "data_inc/l15/D_L15_00185B80.inc"
};

MapIcon D_L15_00185C70[] DATA_SECTION(D_L15_00185C70) = {
#include "data_inc/l15/D_L15_00185C70.inc"
};

Mission D_L15_00185D88[] DATA_SECTION(D_L15_00185D88) = {
#include "data_inc/l15/D_L15_00185D88.inc"
};

MapIcon D_L15_00185EC8[] DATA_SECTION(D_L15_00185EC8) = {
#include "data_inc/l15/D_L15_00185EC8.inc"
};

Mission D_L15_00185FE0[] DATA_SECTION(D_L15_00185FE0) = {
#include "data_inc/l15/D_L15_00185FE0.inc"
};

MapIcon D_L15_00186080[] DATA_SECTION(D_L15_00186080) = {
#include "data_inc/l15/D_L15_00186080.inc"
};

Mission D_L15_00186120[] DATA_SECTION(D_L15_00186120) = {
#include "data_inc/l15/D_L15_00186120.inc"
};

MapIcon D_L15_00186260[] DATA_SECTION(D_L15_00186260) = {
#include "data_inc/l15/D_L15_00186260.inc"
};

Mission D_L15_001863C8[] DATA_SECTION(D_L15_001863C8) = {
#include "data_inc/l15/D_L15_001863C8.inc"
};

MapIcon D_L15_00186418[] DATA_SECTION(D_L15_00186418) = {
#include "data_inc/l15/D_L15_00186418.inc"
};

Mission D_L15_00186490[] DATA_SECTION(D_L15_00186490) = {
#include "data_inc/l15/D_L15_00186490.inc"
};

MapIcon D_L15_00186620[] DATA_SECTION(D_L15_00186620) = {
#include "data_inc/l15/D_L15_00186620.inc"
};

Mission D_L15_00186760[] DATA_SECTION(D_L15_00186760) = {
#include "data_inc/l15/D_L15_00186760.inc"
};

MapIcon D_L15_001868C8[] DATA_SECTION(D_L15_001868C8) = {
#include "data_inc/l15/D_L15_001868C8.inc"
};

Mission D_L15_00186A58[] DATA_SECTION(D_L15_00186A58) = {
#include "data_inc/l15/D_L15_00186A58.inc"
};

MapIcon D_L15_00186B48[] DATA_SECTION(D_L15_00186B48) = {
#include "data_inc/l15/D_L15_00186B48.inc"
};

Mission D_L15_00186C38[] DATA_SECTION(D_L15_00186C38) = {
#include "data_inc/l15/D_L15_00186C38.inc"
};

MapIcon D_L15_00186CB0[] DATA_SECTION(D_L15_00186CB0) = {
#include "data_inc/l15/D_L15_00186CB0.inc"
};

Mission D_L15_00186D50[] DATA_SECTION(D_L15_00186D50) = {
#include "data_inc/l15/D_L15_00186D50.inc"
};

MapIcon D_L15_00186E90[] DATA_SECTION(D_L15_00186E90) = {
#include "data_inc/l15/D_L15_00186E90.inc"
};

Mission D_L15_00186FA8[] DATA_SECTION(D_L15_00186FA8) = {
#include "data_inc/l15/D_L15_00186FA8.inc"
};

MapIcon D_L15_001870C0[] DATA_SECTION(D_L15_001870C0) = {
#include "data_inc/l15/D_L15_001870C0.inc"
};

Mission D_L15_001871B0[] DATA_SECTION(D_L15_001871B0) = {
#include "data_inc/l15/D_L15_001871B0.inc"
};

MapIcon D_L15_001872C8[] DATA_SECTION(D_L15_001872C8) = {
#include "data_inc/l15/D_L15_001872C8.inc"
};

Mission D_L15_00187390[] DATA_SECTION(D_L15_00187390) = {
#include "data_inc/l15/D_L15_00187390.inc"
};

MapIcon D_L15_00187408[] DATA_SECTION(D_L15_00187408) = {
#include "data_inc/l15/D_L15_00187408.inc"
};

Mission D_L15_001874A8[] DATA_SECTION(D_L15_001874A8) = {
#include "data_inc/l15/D_L15_001874A8.inc"
};

u32 D_L15_001874F8[] DATA_SECTION(D_L15_001874F8) = {
#include "data_inc/l15/D_L15_001874F8.inc"
};

u16 D_L15_00190000 DATA_SECTION(D_L15_00190000) = 0;

u8 D_L15_00190002[3] DATA_SECTION(D_L15_00190002) = {0};

u8 D_L15_00190005 DATA_SECTION(D_L15_00190005) = 0;

u8 D_L15_00190006[7] DATA_SECTION(D_L15_00190006) = {0};

u8 D_L15_0019000D[7] DATA_SECTION(D_L15_0019000D) = {0};

u8 D_L15_00190014[3] DATA_SECTION(D_L15_00190014) = {0};

u8 D_L15_00190017[2] DATA_SECTION(D_L15_00190017) = {0};

u8 D_L15_00190019[8] DATA_SECTION(D_L15_00190019) = {0};

u8 D_L15_00190021[15] DATA_SECTION(D_L15_00190021) = {0};

u8 D_L15_00190030[9] DATA_SECTION(D_L15_00190030) = {0};

u8 D_L15_00190039[5336] DATA_SECTION(D_L15_00190039) = {0};

u8 D_L15_00191511[60143] DATA_SECTION(D_L15_00191511) = {0};

u16 D_L15_001A0000[3] DATA_SECTION(D_L15_001A0000) = {0};

u8 D_L15_001A0006[3] DATA_SECTION(D_L15_001A0006) = {0};

u8 D_L15_001A0009[8] DATA_SECTION(D_L15_001A0009) = {0};

u8 D_L15_001A0011[9] DATA_SECTION(D_L15_001A0011) = {0};

u16 D_L15_001A001A DATA_SECTION(D_L15_001A001A) = 0;

u32 D_L15_001A001C[2] DATA_SECTION(D_L15_001A001C) = {0};

u8 D_L15_001A0024 DATA_SECTION(D_L15_001A0024) = 0;

u8 D_L15_001A0025[10] DATA_SECTION(D_L15_001A0025) = {0};

u8 D_L15_001A002F[49425] DATA_SECTION(D_L15_001A002F) = {0};

int quartu_moby_groups[4016] DATA_SECTION(D_L15_001AC140) = {0};

u16 D_L15_001B0000 DATA_SECTION(D_L15_001B0000) = 0;

u8 D_L15_001B0002[5] DATA_SECTION(D_L15_001B0002) = {0};

u8 D_L15_001B0007[4] DATA_SECTION(D_L15_001B0007) = {0};

u8 D_L15_001B000B[14] DATA_SECTION(D_L15_001B000B) = {0};

u8 D_L15_001B0019[2] DATA_SECTION(D_L15_001B0019) = {0};

u8 D_L15_001B001B[5] DATA_SECTION(D_L15_001B001B) = {0};

u16 D_L15_001B0020[3] DATA_SECTION(D_L15_001B0020) = {0};

u16 D_L15_001B0026[] DATA_SECTION(D_L15_001B0026) = {
#include "data_inc/l15/D_L15_001B0026.inc"
};

u32 quartu_paths[176] DATA_SECTION(D_L15_001B0DB0) = {0};

u32 quartu_active_homing_missiles[64] DATA_SECTION(D_L15_001B1070) = {0};

DialogStep D_L15_001B1170[] DATA_SECTION(D_L15_001B1170) = {
#include "data_inc/l15/D_L15_001B1170.inc"
};
DATA_ALIGNMENT(D_L15_001B1170, u32);

DialogStep D_L15_001B1200[] DATA_SECTION(D_L15_001B1200) = {
#include "data_inc/l15/D_L15_001B1200.inc"
};
DATA_ALIGNMENT(D_L15_001B1200, u32);

DialogStep D_L15_001B1290[] DATA_SECTION(D_L15_001B1290) = {
#include "data_inc/l15/D_L15_001B1290.inc"
};
DATA_ALIGNMENT(D_L15_001B1290, u32);

DialogStep D_L15_001B12E8[] DATA_SECTION(D_L15_001B12E8) = {
#include "data_inc/l15/D_L15_001B12E8.inc"
};
DATA_ALIGNMENT(D_L15_001B12E8, u32);

DialogStep D_L15_001B1340[] DATA_SECTION(D_L15_001B1340) = {
#include "data_inc/l15/D_L15_001B1340.inc"
};
DATA_ALIGNMENT(D_L15_001B1340, u32);

DialogStep D_L15_001B1398[] DATA_SECTION(D_L15_001B1398) = {
#include "data_inc/l15/D_L15_001B1398.inc"
};
DATA_ALIGNMENT(D_L15_001B1398, u32);

DialogStep D_L15_001B13F0[] DATA_SECTION(D_L15_001B13F0) = {
#include "data_inc/l15/D_L15_001B13F0.inc"
};

DialogStep D_L15_001B1460[] DATA_SECTION(D_L15_001B1460) = {
#include "data_inc/l15/D_L15_001B1460.inc"
};

DialogStep D_L15_001B14D0[] DATA_SECTION(D_L15_001B14D0) = {
#include "data_inc/l15/D_L15_001B14D0.inc"
};
DATA_ALIGNMENT(D_L15_001B14D0, u32);

DialogStep D_L15_001B1560[] DATA_SECTION(D_L15_001B1560) = {
#include "data_inc/l15/D_L15_001B1560.inc"
};

DialogStep D_L15_001B1608[] DATA_SECTION(D_L15_001B1608) = {
#include "data_inc/l15/D_L15_001B1608.inc"
};
DATA_ALIGNMENT(D_L15_001B1608, u32);

DialogStep D_L15_001B1698[] DATA_SECTION(D_L15_001B1698) = {
#include "data_inc/l15/D_L15_001B1698.inc"
};
DATA_ALIGNMENT(D_L15_001B1698, u32);

DialogStep D_L15_001B16F0[] DATA_SECTION(D_L15_001B16F0) = {
#include "data_inc/l15/D_L15_001B16F0.inc"
};

DialogStep D_L15_001B1760[] DATA_SECTION(D_L15_001B1760) = {
#include "data_inc/l15/D_L15_001B1760.inc"
};
DATA_ALIGNMENT(D_L15_001B1760, u32);

DialogStep D_L15_001B17F0[] DATA_SECTION(D_L15_001B17F0) = {
#include "data_inc/l15/D_L15_001B17F0.inc"
};
DATA_ALIGNMENT(D_L15_001B17F0, u32);

DialogStep D_L15_001B1880[] DATA_SECTION(D_L15_001B1880) = {
#include "data_inc/l15/D_L15_001B1880.inc"
};
DATA_ALIGNMENT(D_L15_001B1880, u32);

DialogStep D_L15_001B18D8[] DATA_SECTION(D_L15_001B18D8) = {
#include "data_inc/l15/D_L15_001B18D8.inc"
};
DATA_ALIGNMENT(D_L15_001B18D8, u32);

DialogStep D_L15_001B1930[] DATA_SECTION(D_L15_001B1930) = {
#include "data_inc/l15/D_L15_001B1930.inc"
};
DATA_ALIGNMENT(D_L15_001B1930, u32);

DialogStep D_L15_001B1988[] DATA_SECTION(D_L15_001B1988) = {
#include "data_inc/l15/D_L15_001B1988.inc"
};
DATA_ALIGNMENT(D_L15_001B1988, u32);

DialogStep D_L15_001B19E0 DATA_SECTION(D_L15_001B19E0) = {
#include "data_inc/l15/D_L15_001B19E0.inc"
};
DATA_ALIGNMENT(D_L15_001B19E0, u32);

DialogStep D_L15_001B1A00[] DATA_SECTION(D_L15_001B1A00) = {
#include "data_inc/l15/D_L15_001B1A00.inc"
};
DATA_ALIGNMENT(D_L15_001B1A00, u32);

DialogStep D_L15_001B1A90[] DATA_SECTION(D_L15_001B1A90) = {
#include "data_inc/l15/D_L15_001B1A90.inc"
};
DATA_ALIGNMENT(D_L15_001B1A90, u32);

DialogStep D_L15_001B1B20[] DATA_SECTION(D_L15_001B1B20) = {
#include "data_inc/l15/D_L15_001B1B20.inc"
};

DialogStep D_L15_001B1B58 DATA_SECTION(D_L15_001B1B58) = {
#include "data_inc/l15/D_L15_001B1B58.inc"
};
DATA_ALIGNMENT(D_L15_001B1B58, u32);

DialogStep D_L15_001B1B78[] DATA_SECTION(D_L15_001B1B78) = {
#include "data_inc/l15/D_L15_001B1B78.inc"
};
DATA_ALIGNMENT(D_L15_001B1B78, u32);

DialogStep D_L15_001B1C08[] DATA_SECTION(D_L15_001B1C08) = {
#include "data_inc/l15/D_L15_001B1C08.inc"
};
DATA_ALIGNMENT(D_L15_001B1C08, u32);

DialogStep D_L15_001B1C60[] DATA_SECTION(D_L15_001B1C60) = {
#include "data_inc/l15/D_L15_001B1C60.inc"
};
DATA_ALIGNMENT(D_L15_001B1C60, u32);

DialogStep D_L15_001B1CB8[] DATA_SECTION(D_L15_001B1CB8) = {
#include "data_inc/l15/D_L15_001B1CB8.inc"
};
DATA_ALIGNMENT(D_L15_001B1CB8, u32);

DialogStep D_L15_001B1D10[] DATA_SECTION(D_L15_001B1D10) = {
#include "data_inc/l15/D_L15_001B1D10.inc"
};
DATA_ALIGNMENT(D_L15_001B1D10, u32);

DialogStep D_L15_001B1D68[] DATA_SECTION(D_L15_001B1D68) = {
#include "data_inc/l15/D_L15_001B1D68.inc"
};
DATA_ALIGNMENT(D_L15_001B1D68, u32);

DialogStep D_L15_001B1DC0[] DATA_SECTION(D_L15_001B1DC0) = {
#include "data_inc/l15/D_L15_001B1DC0.inc"
};
DATA_ALIGNMENT(D_L15_001B1DC0, u32);

DialogStep D_L15_001B1E18[] DATA_SECTION(D_L15_001B1E18) = {
#include "data_inc/l15/D_L15_001B1E18.inc"
};
DATA_ALIGNMENT(D_L15_001B1E18, u32);

DialogStep D_L15_001B1E70[] DATA_SECTION(D_L15_001B1E70) = {
#include "data_inc/l15/D_L15_001B1E70.inc"
};
DATA_ALIGNMENT(D_L15_001B1E70, u32);

DialogStep D_L15_001B1EC8[] DATA_SECTION(D_L15_001B1EC8) = {
#include "data_inc/l15/D_L15_001B1EC8.inc"
};
DATA_ALIGNMENT(D_L15_001B1EC8, u32);

u32 D_L15_001B1F20[] DATA_SECTION(D_L15_001B1F20) = {
#include "data_inc/l15/D_L15_001B1F20.inc"
};

u32 quartu_part_type11_textures[12] DATA_SECTION(D_L15_001B29AC) = {0};

u32 quartu_part_type23_textures[37] DATA_SECTION(D_L15_001B29DC) = {0};

u32 quartu_part_type71_textures[] DATA_SECTION(D_L15_001B2A70) = {
#include "data_inc/l15/D_L15_001B2A70.inc"
};

u32 D_L15_001B2CF8[] DATA_SECTION(D_L15_001B2CF8) = {
#include "data_inc/l15/D_L15_001B2CF8.inc"
};

MenuTextItem D_L15_001B2D78[] DATA_SECTION(D_L15_001B2D78) = {
#include "data_inc/l15/D_L15_001B2D78.inc"
};
DATA_ALIGNMENT(D_L15_001B2D78, u32);

MenuListScreen D_L15_001B2DA0 DATA_SECTION(D_L15_001B2DA0) = {
#include "data_inc/l15/D_L15_001B2DA0.inc"
};

char D_L15_001B2DF0[24] DATA_SECTION(D_L15_001B2DF0) =
#include "data_inc/l15/D_L15_001B2DF0.inc"
    ;

MenuTextItem D_L15_001B2E08[] DATA_SECTION(D_L15_001B2E08) = {
#include "data_inc/l15/D_L15_001B2E08.inc"
};

MenuListScreen D_L15_001B2E38 DATA_SECTION(D_L15_001B2E38) = {
#include "data_inc/l15/D_L15_001B2E38.inc"
};

MenuPage D_L15_001B2E88 DATA_SECTION(D_L15_001B2E88) = {
#include "data_inc/l15/D_L15_001B2E88.inc"
};

MenuTextItem D_L15_001B2F10[] DATA_SECTION(D_L15_001B2F10) = {
#include "data_inc/l15/D_L15_001B2F10.inc"
};

MenuTextItem D_L15_001B2F28[] DATA_SECTION(D_L15_001B2F28) = {
#include "data_inc/l15/D_L15_001B2F28.inc"
};

MenuTextItem D_L15_001B2F40[] DATA_SECTION(D_L15_001B2F40) = {
#include "data_inc/l15/D_L15_001B2F40.inc"
};

MenuTextItem D_L15_001B2F58[] DATA_SECTION(D_L15_001B2F58) = {
#include "data_inc/l15/D_L15_001B2F58.inc"
};

MenuTextItem D_L15_001B2F70[] DATA_SECTION(D_L15_001B2F70) = {
#include "data_inc/l15/D_L15_001B2F70.inc"
};

MenuTextItem D_L15_001B2F88[] DATA_SECTION(D_L15_001B2F88) = {
#include "data_inc/l15/D_L15_001B2F88.inc"
};

MenuTextItem D_L15_001B2FA0[] DATA_SECTION(D_L15_001B2FA0) = {
#include "data_inc/l15/D_L15_001B2FA0.inc"
};

MenuListScreen D_L15_001B2FB8 DATA_SECTION(D_L15_001B2FB8) = {
#include "data_inc/l15/D_L15_001B2FB8.inc"
};

MenuListScreen D_L15_001B3008 DATA_SECTION(D_L15_001B3008) = {
#include "data_inc/l15/D_L15_001B3008.inc"
};

MenuListScreen D_L15_001B3058 DATA_SECTION(D_L15_001B3058) = {
#include "data_inc/l15/D_L15_001B3058.inc"
};

MenuListScreen D_L15_001B30A8 DATA_SECTION(D_L15_001B30A8) = {
#include "data_inc/l15/D_L15_001B30A8.inc"
};

MenuListScreen D_L15_001B30F8 DATA_SECTION(D_L15_001B30F8) = {
#include "data_inc/l15/D_L15_001B30F8.inc"
};

MenuListScreen D_L15_001B3148 DATA_SECTION(D_L15_001B3148) = {
#include "data_inc/l15/D_L15_001B3148.inc"
};

MenuListScreen D_L15_001B3198 DATA_SECTION(D_L15_001B3198) = {
#include "data_inc/l15/D_L15_001B3198.inc"
};

MenuPage D_L15_001B31E8 DATA_SECTION(D_L15_001B31E8) = {
#include "data_inc/l15/D_L15_001B31E8.inc"
};

MenuLabelScreen D_L15_001B3270 DATA_SECTION(D_L15_001B3270) = {
#include "data_inc/l15/D_L15_001B3270.inc"
};

MenuLabelScreen D_L15_001B32C8 DATA_SECTION(D_L15_001B32C8) = {
#include "data_inc/l15/D_L15_001B32C8.inc"
};

MenuLabelScreen D_L15_001B3320 DATA_SECTION(D_L15_001B3320) = {
#include "data_inc/l15/D_L15_001B3320.inc"
};

MenuLabelScreen D_L15_001B3378 DATA_SECTION(D_L15_001B3378) = {
#include "data_inc/l15/D_L15_001B3378.inc"
};

MenuLabelScreen D_L15_001B33D0 DATA_SECTION(D_L15_001B33D0) = {
#include "data_inc/l15/D_L15_001B33D0.inc"
};

MenuLabelScreen D_L15_001B3428 DATA_SECTION(D_L15_001B3428) = {
#include "data_inc/l15/D_L15_001B3428.inc"
};

u32 D_L15_001B3480[] DATA_SECTION(D_L15_001B3480) = {
#include "data_inc/l15/D_L15_001B3480.inc"
};

u32 D_L15_001B34E8[] DATA_SECTION(D_L15_001B34E8) = {
#include "data_inc/l15/D_L15_001B34E8.inc"
};

u32 D_L15_001B3550[] DATA_SECTION(D_L15_001B3550) = {
#include "data_inc/l15/D_L15_001B3550.inc"
};

u32 D_L15_001B35B8[] DATA_SECTION(D_L15_001B35B8) = {
#include "data_inc/l15/D_L15_001B35B8.inc"
};

MenuGridCell D_L15_001B3620[] DATA_SECTION(D_L15_001B3620) = {
#include "data_inc/l15/D_L15_001B3620.inc"
};
DATA_ALIGNMENT(D_L15_001B3620, u32);

MenuGridCell D_L15_001B3660[] DATA_SECTION(D_L15_001B3660) = {
#include "data_inc/l15/D_L15_001B3660.inc"
};
DATA_ALIGNMENT(D_L15_001B3660, u16);

MenuGridCell D_L15_001B3680[] DATA_SECTION(D_L15_001B3680) = {
#include "data_inc/l15/D_L15_001B3680.inc"
};
DATA_ALIGNMENT(D_L15_001B3680, u16);

MenuGridCell D_L15_001B36A0[] DATA_SECTION(D_L15_001B36A0) = {
#include "data_inc/l15/D_L15_001B36A0.inc"
};
DATA_ALIGNMENT(D_L15_001B36A0, u32);

MenuPage D_L15_001B36B8 DATA_SECTION(D_L15_001B36B8) = {
#include "data_inc/l15/D_L15_001B36B8.inc"
};

MenuLabelScreen D_L15_001B3740 DATA_SECTION(D_L15_001B3740) = {
#include "data_inc/l15/D_L15_001B3740.inc"
};

u32 D_L15_001B3798[] DATA_SECTION(D_L15_001B3798) = {
#include "data_inc/l15/D_L15_001B3798.inc"
};

u32 D_L15_001B3858[] DATA_SECTION(D_L15_001B3858) = {
#include "data_inc/l15/D_L15_001B3858.inc"
};

u32 D_L15_001B3980[] DATA_SECTION(D_L15_001B3980) = {
#include "data_inc/l15/D_L15_001B3980.inc"
};

u32 D_L15_001B3A40[] DATA_SECTION(D_L15_001B3A40) = {
#include "data_inc/l15/D_L15_001B3A40.inc"
};

MenuTextItem D_L15_001B3AA8[] DATA_SECTION(D_L15_001B3AA8) = {
#include "data_inc/l15/D_L15_001B3AA8.inc"
};
DATA_ALIGNMENT(D_L15_001B3AA8, u32);

MenuListScreen D_L15_001B3AD0 DATA_SECTION(D_L15_001B3AD0) = {
#include "data_inc/l15/D_L15_001B3AD0.inc"
};

MenuGridCell D_L15_001B3B20[] DATA_SECTION(D_L15_001B3B20) = {
#include "data_inc/l15/D_L15_001B3B20.inc"
};
DATA_ALIGNMENT(D_L15_001B3B20, u16);

MenuPage D_L15_001B3BB8 DATA_SECTION(D_L15_001B3BB8) = {
#include "data_inc/l15/D_L15_001B3BB8.inc"
};

MenuLabelScreen D_L15_001B3C40 DATA_SECTION(D_L15_001B3C40) = {
#include "data_inc/l15/D_L15_001B3C40.inc"
};

u32 D_L15_001B3C98[] DATA_SECTION(D_L15_001B3C98) = {
#include "data_inc/l15/D_L15_001B3C98.inc"
};

u32 D_L15_001B3D00[] DATA_SECTION(D_L15_001B3D00) = {
#include "data_inc/l15/D_L15_001B3D00.inc"
};

u32 D_L15_001B3D68[] DATA_SECTION(D_L15_001B3D68) = {
#include "data_inc/l15/D_L15_001B3D68.inc"
};

MenuPage D_L15_001B3E18 DATA_SECTION(D_L15_001B3E18) = {
#include "data_inc/l15/D_L15_001B3E18.inc"
};

MenuLabelScreen D_L15_001B3EA0 DATA_SECTION(D_L15_001B3EA0) = {
#include "data_inc/l15/D_L15_001B3EA0.inc"
};

MenuLabelScreen D_L15_001B3EF8 DATA_SECTION(D_L15_001B3EF8) = {
#include "data_inc/l15/D_L15_001B3EF8.inc"
};

u32 D_L15_001B3F50[] DATA_SECTION(D_L15_001B3F50) = {
#include "data_inc/l15/D_L15_001B3F50.inc"
};

u32 D_L15_001B3FB8[] DATA_SECTION(D_L15_001B3FB8) = {
#include "data_inc/l15/D_L15_001B3FB8.inc"
};

u32 D_L15_001B4020[] DATA_SECTION(D_L15_001B4020) = {
#include "data_inc/l15/D_L15_001B4020.inc"
};

MenuStreamScreen D_L15_001B4100 DATA_SECTION(D_L15_001B4100) = {
#include "data_inc/l15/D_L15_001B4100.inc"
};

MenuLabelScreen D_L15_001B4168 DATA_SECTION(D_L15_001B4168) = {
#include "data_inc/l15/D_L15_001B4168.inc"
};

u32 D_L15_001B41C0[] DATA_SECTION(D_L15_001B41C0) = {
#include "data_inc/l15/D_L15_001B41C0.inc"
};

MenuLabelScreen D_L15_001B4240 DATA_SECTION(D_L15_001B4240) = {
#include "data_inc/l15/D_L15_001B4240.inc"
};

MenuPage D_L15_001B4298 DATA_SECTION(D_L15_001B4298) = {
#include "data_inc/l15/D_L15_001B4298.inc"
};

MenuStreamScreen D_L15_001B4320 DATA_SECTION(D_L15_001B4320) = {
#include "data_inc/l15/D_L15_001B4320.inc"
};

MenuLabelScreen D_L15_001B4388 DATA_SECTION(D_L15_001B4388) = {
#include "data_inc/l15/D_L15_001B4388.inc"
};

MenuTextItem D_L15_001B43E0[] DATA_SECTION(D_L15_001B43E0) = {
#include "data_inc/l15/D_L15_001B43E0.inc"
};

u32 D_L15_001B4428[] DATA_SECTION(D_L15_001B4428) = {
#include "data_inc/l15/D_L15_001B4428.inc"
};

MenuLabelScreen D_L15_001B4440 DATA_SECTION(D_L15_001B4440) = {
#include "data_inc/l15/D_L15_001B4440.inc"
};

MenuListScreen D_L15_001B4498 DATA_SECTION(D_L15_001B4498) = {
#include "data_inc/l15/D_L15_001B4498.inc"
};

MenuTextItem D_L15_001B44E8[] DATA_SECTION(D_L15_001B44E8) = {
#include "data_inc/l15/D_L15_001B44E8.inc"
};
DATA_ALIGNMENT(D_L15_001B44E8, u32);

MenuListScreen D_L15_001B4510 DATA_SECTION(D_L15_001B4510) = {
#include "data_inc/l15/D_L15_001B4510.inc"
};

MenuPage D_L15_001B4560 DATA_SECTION(D_L15_001B4560) = {
#include "data_inc/l15/D_L15_001B4560.inc"
};

MenuLabelScreen D_L15_001B45E8 DATA_SECTION(D_L15_001B45E8) = {
#include "data_inc/l15/D_L15_001B45E8.inc"
};

MenuTextItem D_L15_001B4640[] DATA_SECTION(D_L15_001B4640) = {
#include "data_inc/l15/D_L15_001B4640.inc"
};
DATA_ALIGNMENT(D_L15_001B4640, u32);

MenuListScreen D_L15_001B4D58 DATA_SECTION(D_L15_001B4D58) = {
#include "data_inc/l15/D_L15_001B4D58.inc"
};

MenuLabelScreen D_L15_001B4DA8 DATA_SECTION(D_L15_001B4DA8) = {
#include "data_inc/l15/D_L15_001B4DA8.inc"
};

MenuPage D_L15_001B4E00 DATA_SECTION(D_L15_001B4E00) = {
#include "data_inc/l15/D_L15_001B4E00.inc"
};

MenuLabelScreen D_L15_001B4E88 DATA_SECTION(D_L15_001B4E88) = {
#include "data_inc/l15/D_L15_001B4E88.inc"
};

u32 D_L15_001B4EE0[] DATA_SECTION(D_L15_001B4EE0) = {
#include "data_inc/l15/D_L15_001B4EE0.inc"
};

MenuPage D_L15_001B4F48 DATA_SECTION(D_L15_001B4F48) = {
#include "data_inc/l15/D_L15_001B4F48.inc"
};

MenuLabelScreen D_L15_001B4FD0 DATA_SECTION(D_L15_001B4FD0) = {
#include "data_inc/l15/D_L15_001B4FD0.inc"
};

u32 D_L15_001B5028[] DATA_SECTION(D_L15_001B5028) = {
#include "data_inc/l15/D_L15_001B5028.inc"
};

MenuListScreen D_L15_001B5140 DATA_SECTION(D_L15_001B5140) = {
#include "data_inc/l15/D_L15_001B5140.inc"
};

MenuStreamScreen D_L15_001B5190 DATA_SECTION(D_L15_001B5190) = {
#include "data_inc/l15/D_L15_001B5190.inc"
};

MenuLabelScreen D_L15_001B51F8 DATA_SECTION(D_L15_001B51F8) = {
#include "data_inc/l15/D_L15_001B51F8.inc"
};

MenuPage D_L15_001B5250 DATA_SECTION(D_L15_001B5250) = {
#include "data_inc/l15/D_L15_001B5250.inc"
};

MenuLabelScreen D_L15_001B52D8 DATA_SECTION(D_L15_001B52D8) = {
#include "data_inc/l15/D_L15_001B52D8.inc"
};

MenuStreamScreen D_L15_001B5330 DATA_SECTION(D_L15_001B5330) = {
#include "data_inc/l15/D_L15_001B5330.inc"
};

MenuTextItem D_L15_001B5398[] DATA_SECTION(D_L15_001B5398) = {
#include "data_inc/l15/D_L15_001B5398.inc"
};

MenuListScreen D_L15_001B53F8 DATA_SECTION(D_L15_001B53F8) = {
#include "data_inc/l15/D_L15_001B53F8.inc"
};

u32 D_L15_001B5448[] DATA_SECTION(D_L15_001B5448) = {
#include "data_inc/l15/D_L15_001B5448.inc"
};

MenuLabelScreen D_L15_001B5468 DATA_SECTION(D_L15_001B5468) = {
#include "data_inc/l15/D_L15_001B5468.inc"
};

MenuPage D_L15_001B54C0 DATA_SECTION(D_L15_001B54C0) = {
#include "data_inc/l15/D_L15_001B54C0.inc"
};

MenuLabelScreen D_L15_001B5548 DATA_SECTION(D_L15_001B5548) = {
#include "data_inc/l15/D_L15_001B5548.inc"
};

u32 D_L15_001B55A0[] DATA_SECTION(D_L15_001B55A0) = {
#include "data_inc/l15/D_L15_001B55A0.inc"
};

u32 D_L15_001B55E0[] DATA_SECTION(D_L15_001B55E0) = {
#include "data_inc/l15/D_L15_001B55E0.inc"
};

MenuPage D_L15_001B5620 DATA_SECTION(D_L15_001B5620) = {
#include "data_inc/l15/D_L15_001B5620.inc"
};

MenuLabelScreen D_L15_001B56A8 DATA_SECTION(D_L15_001B56A8) = {
#include "data_inc/l15/D_L15_001B56A8.inc"
};

u32 D_L15_001B5700[] DATA_SECTION(D_L15_001B5700) = {
#include "data_inc/l15/D_L15_001B5700.inc"
};

MenuStreamScreen D_L15_001B5768 DATA_SECTION(D_L15_001B5768) = {
#include "data_inc/l15/D_L15_001B5768.inc"
};

MenuLabelScreen D_L15_001B57D0 DATA_SECTION(D_L15_001B57D0) = {
#include "data_inc/l15/D_L15_001B57D0.inc"
};

u32 D_L15_001B5828[] DATA_SECTION(D_L15_001B5828) = {
#include "data_inc/l15/D_L15_001B5828.inc"
};

u32 D_L15_001B58E8[] DATA_SECTION(D_L15_001B58E8) = {
#include "data_inc/l15/D_L15_001B58E8.inc"
};

MenuPage D_L15_001B59A8 DATA_SECTION(D_L15_001B59A8) = {
#include "data_inc/l15/D_L15_001B59A8.inc"
};

MenuLabelScreen D_L15_001B5A30 DATA_SECTION(D_L15_001B5A30) = {
#include "data_inc/l15/D_L15_001B5A30.inc"
};

u32 D_L15_001B5A88[] DATA_SECTION(D_L15_001B5A88) = {
#include "data_inc/l15/D_L15_001B5A88.inc"
};

MenuStreamScreen D_L15_001B5AF0 DATA_SECTION(D_L15_001B5AF0) = {
#include "data_inc/l15/D_L15_001B5AF0.inc"
};

MenuLabelScreen D_L15_001B5B58 DATA_SECTION(D_L15_001B5B58) = {
#include "data_inc/l15/D_L15_001B5B58.inc"
};

MenuLabelScreen D_L15_001B5BB0 DATA_SECTION(D_L15_001B5BB0) = {
#include "data_inc/l15/D_L15_001B5BB0.inc"
};

MenuPage D_L15_001B5C08 DATA_SECTION(D_L15_001B5C08) = {
#include "data_inc/l15/D_L15_001B5C08.inc"
};

MenuLabelScreen D_L15_001B5C90 DATA_SECTION(D_L15_001B5C90) = {
#include "data_inc/l15/D_L15_001B5C90.inc"
};

MenuTextItem D_L15_001B5CE8[] DATA_SECTION(D_L15_001B5CE8) = {
#include "data_inc/l15/D_L15_001B5CE8.inc"
};
DATA_ALIGNMENT(D_L15_001B5CE8, u32);

u32 D_L15_001B5D10[] DATA_SECTION(D_L15_001B5D10) = {
#include "data_inc/l15/D_L15_001B5D10.inc"
};

MenuLabelScreen D_L15_001B5DD8 DATA_SECTION(D_L15_001B5DD8) = {
#include "data_inc/l15/D_L15_001B5DD8.inc"
};

u32 D_L15_001B5E30[] DATA_SECTION(D_L15_001B5E30) = {
#include "data_inc/l15/D_L15_001B5E30.inc"
};

u32 D_L15_001B5E58[] DATA_SECTION(D_L15_001B5E58) = {
#include "data_inc/l15/D_L15_001B5E58.inc"
};

MenuPage D_L15_001B5E98 DATA_SECTION(D_L15_001B5E98) = {
#include "data_inc/l15/D_L15_001B5E98.inc"
};

MenuLabelScreen D_L15_001B5F20 DATA_SECTION(D_L15_001B5F20) = {
#include "data_inc/l15/D_L15_001B5F20.inc"
};

u32 D_L15_001B5F78[] DATA_SECTION(D_L15_001B5F78) = {
#include "data_inc/l15/D_L15_001B5F78.inc"
};

MenuPage D_L15_001B5FC8 DATA_SECTION(D_L15_001B5FC8) = {
#include "data_inc/l15/D_L15_001B5FC8.inc"
};

u32 D_L15_001B6050[] DATA_SECTION(D_L15_001B6050) = {
#include "data_inc/l15/D_L15_001B6050.inc"
};

MenuLabelScreen D_L15_001B60D8 DATA_SECTION(D_L15_001B60D8) = {
#include "data_inc/l15/D_L15_001B60D8.inc"
};

MenuLabelScreen D_L15_001B6130 DATA_SECTION(D_L15_001B6130) = {
#include "data_inc/l15/D_L15_001B6130.inc"
};

u32 D_L15_001B6188[] DATA_SECTION(D_L15_001B6188) = {
#include "data_inc/l15/D_L15_001B6188.inc"
};

u32 D_L15_001B61E0[] DATA_SECTION(D_L15_001B61E0) = {
#include "data_inc/l15/D_L15_001B61E0.inc"
};

u32 D_L15_001B6230[] DATA_SECTION(D_L15_001B6230) = {
#include "data_inc/l15/D_L15_001B6230.inc"
};

MenuTextItem D_L15_001B6280[] DATA_SECTION(D_L15_001B6280) = {
#include "data_inc/l15/D_L15_001B6280.inc"
};
DATA_ALIGNMENT(D_L15_001B6280, u32);

MenuListScreen D_L15_001B62A8 DATA_SECTION(D_L15_001B62A8) = {
#include "data_inc/l15/D_L15_001B62A8.inc"
};

MenuStreamScreen D_L15_001B62F8 DATA_SECTION(D_L15_001B62F8) = {
#include "data_inc/l15/D_L15_001B62F8.inc"
};

MenuPage D_L15_001B6360 DATA_SECTION(D_L15_001B6360) = {
#include "data_inc/l15/D_L15_001B6360.inc"
};

MenuLabelScreen D_L15_001B63E8 DATA_SECTION(D_L15_001B63E8) = {
#include "data_inc/l15/D_L15_001B63E8.inc"
};

u32 D_L15_001B6440[] DATA_SECTION(D_L15_001B6440) = {
#include "data_inc/l15/D_L15_001B6440.inc"
};

u32 D_L15_001B64A0[] DATA_SECTION(D_L15_001B64A0) = {
#include "data_inc/l15/D_L15_001B64A0.inc"
};

MenuPage D_L15_001B64E0 DATA_SECTION(D_L15_001B64E0) = {
#include "data_inc/l15/D_L15_001B64E0.inc"
};

u32 D_L15_001B6568[] DATA_SECTION(D_L15_001B6568) = {
#include "data_inc/l15/D_L15_001B6568.inc"
};

MenuPage D_L15_001B65B8 DATA_SECTION(D_L15_001B65B8) = {
#include "data_inc/l15/D_L15_001B65B8.inc"
};

MenuLabelScreen D_L15_001B6640 DATA_SECTION(D_L15_001B6640) = {
#include "data_inc/l15/D_L15_001B6640.inc"
};

MenuStreamScreen D_L15_001B6698 DATA_SECTION(D_L15_001B6698) = {
#include "data_inc/l15/D_L15_001B6698.inc"
};

u32 D_L15_001B6700[] DATA_SECTION(D_L15_001B6700) = {
#include "data_inc/l15/D_L15_001B6700.inc"
};

u32 D_L15_001B6760[] DATA_SECTION(D_L15_001B6760) = {
#include "data_inc/l15/D_L15_001B6760.inc"
};

u32 D_L15_001B67C8[] DATA_SECTION(D_L15_001B67C8) = {
#include "data_inc/l15/D_L15_001B67C8.inc"
};

u32 D_L15_001B6888[] DATA_SECTION(D_L15_001B6888) = {
#include "data_inc/l15/D_L15_001B6888.inc"
};

MenuLabelScreen D_L15_001B68B0 DATA_SECTION(D_L15_001B68B0) = {
#include "data_inc/l15/D_L15_001B68B0.inc"
};

u32 D_L15_001B6908[] DATA_SECTION(D_L15_001B6908) = {
#include "data_inc/l15/D_L15_001B6908.inc"
};

MenuLabelScreen D_L15_001B6930 DATA_SECTION(D_L15_001B6930) = {
#include "data_inc/l15/D_L15_001B6930.inc"
};

MenuPage D_L15_001B6988 DATA_SECTION(D_L15_001B6988) = {
#include "data_inc/l15/D_L15_001B6988.inc"
};

MenuStreamScreen D_L15_001B6A10 DATA_SECTION(D_L15_001B6A10) = {
#include "data_inc/l15/D_L15_001B6A10.inc"
};

u32 D_L15_001B6A78[] DATA_SECTION(D_L15_001B6A78) = {
#include "data_inc/l15/D_L15_001B6A78.inc"
};

u32 D_L15_001B6BB8[] DATA_SECTION(D_L15_001B6BB8) = {
#include "data_inc/l15/D_L15_001B6BB8.inc"
};

u32 D_L15_001B6C60[] DATA_SECTION(D_L15_001B6C60) = {
#include "data_inc/l15/D_L15_001B6C60.inc"
};

u32 D_L15_001B6C90[] DATA_SECTION(D_L15_001B6C90) = {
#include "data_inc/l15/D_L15_001B6C90.inc"
};

MenuListScreen D_L15_001B6D80 DATA_SECTION(D_L15_001B6D80) = {
#include "data_inc/l15/D_L15_001B6D80.inc"
};

u32 D_L15_001B6DD0[] DATA_SECTION(D_L15_001B6DD0) = {
#include "data_inc/l15/D_L15_001B6DD0.inc"
};

u32 D_L15_001B6E50[] DATA_SECTION(D_L15_001B6E50) = {
#include "data_inc/l15/D_L15_001B6E50.inc"
};

u32 D_L15_001B6EB8[] DATA_SECTION(D_L15_001B6EB8) = {
#include "data_inc/l15/D_L15_001B6EB8.inc"
};

u32 D_L15_001B7000[] DATA_SECTION(D_L15_001B7000) = {
#include "data_inc/l15/D_L15_001B7000.inc"
};

u32 D_L15_001B7050[] DATA_SECTION(D_L15_001B7050) = {
#include "data_inc/l15/D_L15_001B7050.inc"
};

MenuTextItem D_L15_001B70A8[] DATA_SECTION(D_L15_001B70A8) = {
#include "data_inc/l15/D_L15_001B70A8.inc"
};
DATA_ALIGNMENT(D_L15_001B70A8, u32);

MenuListScreen D_L15_001B70D0 DATA_SECTION(D_L15_001B70D0) = {
#include "data_inc/l15/D_L15_001B70D0.inc"
};

MenuPage D_L15_001B7120 DATA_SECTION(D_L15_001B7120) = {
#include "data_inc/l15/D_L15_001B7120.inc"
};

MenuLabelScreen D_L15_001B71A8 DATA_SECTION(D_L15_001B71A8) = {
#include "data_inc/l15/D_L15_001B71A8.inc"
};

MenuTextItem D_L15_001B7200[] DATA_SECTION(D_L15_001B7200) = {
#include "data_inc/l15/D_L15_001B7200.inc"
};

int D_L15_001B7278[] DATA_SECTION(D_L15_001B7278) = {
#include "data_inc/l15/D_L15_001B7278.inc"
};

MenuLabelScreen D_L15_001B72A0 DATA_SECTION(D_L15_001B72A0) = {
#include "data_inc/l15/D_L15_001B72A0.inc"
};

MenuListScreen D_L15_001B72F8 DATA_SECTION(D_L15_001B72F8) = {
#include "data_inc/l15/D_L15_001B72F8.inc"
};

u32 D_L15_001B7348[] DATA_SECTION(D_L15_001B7348) = {
#include "data_inc/l15/D_L15_001B7348.inc"
};

MenuLabelScreen D_L15_001B74C0 DATA_SECTION(D_L15_001B74C0) = {
#include "data_inc/l15/D_L15_001B74C0.inc"
};

u32 D_L15_001B7518[] DATA_SECTION(D_L15_001B7518) = {
#include "data_inc/l15/D_L15_001B7518.inc"
};

MenuStreamScreen D_L15_001B7570 DATA_SECTION(D_L15_001B7570) = {
#include "data_inc/l15/D_L15_001B7570.inc"
};

MenuStreamScreen D_L15_001B75D8 DATA_SECTION(D_L15_001B75D8) = {
#include "data_inc/l15/D_L15_001B75D8.inc"
};

MenuPage D_L15_001B7640 DATA_SECTION(D_L15_001B7640) = {
#include "data_inc/l15/D_L15_001B7640.inc"
};

MenuLabelScreen D_L15_001B76C8 DATA_SECTION(D_L15_001B76C8) = {
#include "data_inc/l15/D_L15_001B76C8.inc"
};

u32 D_L15_001B7720[] DATA_SECTION(D_L15_001B7720) = {
#include "data_inc/l15/D_L15_001B7720.inc"
};

MenuStreamScreen D_L15_001B7778 DATA_SECTION(D_L15_001B7778) = {
#include "data_inc/l15/D_L15_001B7778.inc"
};

MenuTextItem D_L15_001B77E0[] DATA_SECTION(D_L15_001B77E0) = {
#include "data_inc/l15/D_L15_001B77E0.inc"
};
DATA_ALIGNMENT(D_L15_001B77E0, u32);

u32 D_L15_001B7958[] DATA_SECTION(D_L15_001B7958) = {
#include "data_inc/l15/D_L15_001B7958.inc"
};

MenuLabelScreen D_L15_001B7A48 DATA_SECTION(D_L15_001B7A48) = {
#include "data_inc/l15/D_L15_001B7A48.inc"
};

MenuListScreen D_L15_001B7AA0 DATA_SECTION(D_L15_001B7AA0) = {
#include "data_inc/l15/D_L15_001B7AA0.inc"
};

MenuPage D_L15_001B7AF0 DATA_SECTION(D_L15_001B7AF0) = {
#include "data_inc/l15/D_L15_001B7AF0.inc"
};

u32 D_L15_001B7B78[] DATA_SECTION(D_L15_001B7B78) = {
#include "data_inc/l15/D_L15_001B7B78.inc"
};

MenuTextItem D_L15_001B7C38[] DATA_SECTION(D_L15_001B7C38) = {
#include "data_inc/l15/D_L15_001B7C38.inc"
};
DATA_ALIGNMENT(D_L15_001B7C38, u32);

u32 D_L15_001B7C60[] DATA_SECTION(D_L15_001B7C60) = {
#include "data_inc/l15/D_L15_001B7C60.inc"
};

u32 D_L15_001B7D60[] DATA_SECTION(D_L15_001B7D60) = {
#include "data_inc/l15/D_L15_001B7D60.inc"
};

u32 D_L15_001B7DB8[] DATA_SECTION(D_L15_001B7DB8) = {
#include "data_inc/l15/D_L15_001B7DB8.inc"
};

u32 D_L15_001B7E40[] DATA_SECTION(D_L15_001B7E40) = {
#include "data_inc/l15/D_L15_001B7E40.inc"
};

u32 D_L15_001B7E98[] DATA_SECTION(D_L15_001B7E98) = {
#include "data_inc/l15/D_L15_001B7E98.inc"
};

int D_L15_001B7EEC DATA_SECTION(D_L15_001B7EEC) = {0};

MenuStreamScreen D_L15_001B7EF0 DATA_SECTION(D_L15_001B7EF0) = {
#include "data_inc/l15/D_L15_001B7EF0.inc"
};

u32 D_L15_001B7F58[] DATA_SECTION(D_L15_001B7F58) = {
#include "data_inc/l15/D_L15_001B7F58.inc"
};

MenuStreamScreen D_L15_001B7FE0 DATA_SECTION(D_L15_001B7FE0) = {
#include "data_inc/l15/D_L15_001B7FE0.inc"
};

MenuLabelScreen D_L15_001B8048 DATA_SECTION(D_L15_001B8048) = {
#include "data_inc/l15/D_L15_001B8048.inc"
};

MenuTextItem D_L15_001B80A0[] DATA_SECTION(D_L15_001B80A0) = {
#include "data_inc/l15/D_L15_001B80A0.inc"
};

MenuListScreen D_L15_001B80D0 DATA_SECTION(D_L15_001B80D0) = {
#include "data_inc/l15/D_L15_001B80D0.inc"
};

u32 D_L15_001B8120[] DATA_SECTION(D_L15_001B8120) = {
#include "data_inc/l15/D_L15_001B8120.inc"
};

MenuLabelScreen D_L15_001B8198 DATA_SECTION(D_L15_001B8198) = {
#include "data_inc/l15/D_L15_001B8198.inc"
};

MenuPage D_L15_001B81F0 DATA_SECTION(D_L15_001B81F0) = {
#include "data_inc/l15/D_L15_001B81F0.inc"
};

MenuLabelScreen D_L15_001B8278 DATA_SECTION(D_L15_001B8278) = {
#include "data_inc/l15/D_L15_001B8278.inc"
};

MenuTextItem D_L15_001B82D0[] DATA_SECTION(D_L15_001B82D0) = {
#include "data_inc/l15/D_L15_001B82D0.inc"
};

MenuListScreen D_L15_001B8300 DATA_SECTION(D_L15_001B8300) = {
#include "data_inc/l15/D_L15_001B8300.inc"
};

MenuStreamScreen D_L15_001B8350 DATA_SECTION(D_L15_001B8350) = {
#include "data_inc/l15/D_L15_001B8350.inc"
};

MenuTextItem D_L15_001B83B8[] DATA_SECTION(D_L15_001B83B8) = {
#include "data_inc/l15/D_L15_001B83B8.inc"
};
DATA_ALIGNMENT(D_L15_001B83B8, u32);

MenuListScreen D_L15_001B83E0 DATA_SECTION(D_L15_001B83E0) = {
#include "data_inc/l15/D_L15_001B83E0.inc"
};

MenuPage D_L15_001B8430 DATA_SECTION(D_L15_001B8430) = {
#include "data_inc/l15/D_L15_001B8430.inc"
};

MenuLabelScreen D_L15_001B84B8 DATA_SECTION(D_L15_001B84B8) = {
#include "data_inc/l15/D_L15_001B84B8.inc"
};

MenuOption D_L15_001B8510[13] DATA_SECTION(D_L15_001B8510) = {0};
DATA_ALIGNMENT(D_L15_001B8510, u32);

u32 D_L15_001B8618[] DATA_SECTION(D_L15_001B8618) = {
#include "data_inc/l15/D_L15_001B8618.inc"
};

MenuTextItem D_L15_001B8658[] DATA_SECTION(D_L15_001B8658) = {
#include "data_inc/l15/D_L15_001B8658.inc"
};
DATA_ALIGNMENT(D_L15_001B8658, u32);

MenuListScreen D_L15_001B8680 DATA_SECTION(D_L15_001B8680) = {
#include "data_inc/l15/D_L15_001B8680.inc"
};

MenuPage D_L15_001B86D0 DATA_SECTION(D_L15_001B86D0) = {
#include "data_inc/l15/D_L15_001B86D0.inc"
};

MenuLabelScreen D_L15_001B8758 DATA_SECTION(D_L15_001B8758) = {
#include "data_inc/l15/D_L15_001B8758.inc"
};

MenuTextItem D_L15_001B87B0[] DATA_SECTION(D_L15_001B87B0) = {
#include "data_inc/l15/D_L15_001B87B0.inc"
};
DATA_ALIGNMENT(D_L15_001B87B0, u32);

MenuListScreen D_L15_001B87D8 DATA_SECTION(D_L15_001B87D8) = {
#include "data_inc/l15/D_L15_001B87D8.inc"
};

MenuTextItem D_L15_001B8828[] DATA_SECTION(D_L15_001B8828) = {
#include "data_inc/l15/D_L15_001B8828.inc"
};

MenuListScreen D_L15_001B8990 DATA_SECTION(D_L15_001B8990) = {
#include "data_inc/l15/D_L15_001B8990.inc"
};

MenuPage D_L15_001B89E0 DATA_SECTION(D_L15_001B89E0) = {
#include "data_inc/l15/D_L15_001B89E0.inc"
};

MenuLabelScreen D_L15_001B8A68 DATA_SECTION(D_L15_001B8A68) = {
#include "data_inc/l15/D_L15_001B8A68.inc"
};

MenuTextItem D_L15_001B8AC0[] DATA_SECTION(D_L15_001B8AC0) = {
#include "data_inc/l15/D_L15_001B8AC0.inc"
};

MenuTextItem D_L15_001B8AF0[] DATA_SECTION(D_L15_001B8AF0) = {
#include "data_inc/l15/D_L15_001B8AF0.inc"
};
DATA_ALIGNMENT(D_L15_001B8AF0, u32);

MenuTextItem D_L15_001B8B48[] DATA_SECTION(D_L15_001B8B48) = {
#include "data_inc/l15/D_L15_001B8B48.inc"
};
DATA_ALIGNMENT(D_L15_001B8B48, u32);

MenuTextItem D_L15_001B8B88[] DATA_SECTION(D_L15_001B8B88) = {
#include "data_inc/l15/D_L15_001B8B88.inc"
};

MenuTextItem D_L15_001B8BE8[] DATA_SECTION(D_L15_001B8BE8) = {
#include "data_inc/l15/D_L15_001B8BE8.inc"
};
DATA_ALIGNMENT(D_L15_001B8BE8, u32);

MenuTextItem D_L15_001B8C10[] DATA_SECTION(D_L15_001B8C10) = {
#include "data_inc/l15/D_L15_001B8C10.inc"
};

MenuTextItem D_L15_001B8C58[] DATA_SECTION(D_L15_001B8C58) = {
#include "data_inc/l15/D_L15_001B8C58.inc"
};
DATA_ALIGNMENT(D_L15_001B8C58, u32);

MenuTextItem D_L15_001B8C80[] DATA_SECTION(D_L15_001B8C80) = {
#include "data_inc/l15/D_L15_001B8C80.inc"
};
DATA_ALIGNMENT(D_L15_001B8C80, u32);

MenuTextItem D_L15_001B8CC0[] DATA_SECTION(D_L15_001B8CC0) = {
#include "data_inc/l15/D_L15_001B8CC0.inc"
};

MenuTextItem D_L15_001B8D20[] DATA_SECTION(D_L15_001B8D20) = {
#include "data_inc/l15/D_L15_001B8D20.inc"
};
DATA_ALIGNMENT(D_L15_001B8D20, u32);

MenuTextItem D_L15_001B8D48[] DATA_SECTION(D_L15_001B8D48) = {
#include "data_inc/l15/D_L15_001B8D48.inc"
};
DATA_ALIGNMENT(D_L15_001B8D48, u32);

MenuTextItem D_L15_001B8DA0[] DATA_SECTION(D_L15_001B8DA0) = {
#include "data_inc/l15/D_L15_001B8DA0.inc"
};
DATA_ALIGNMENT(D_L15_001B8DA0, u32);

MenuTextItem D_L15_001B8DE0[] DATA_SECTION(D_L15_001B8DE0) = {
#include "data_inc/l15/D_L15_001B8DE0.inc"
};
DATA_ALIGNMENT(D_L15_001B8DE0, u32);

MenuTextItem D_L15_001B8E20[] DATA_SECTION(D_L15_001B8E20) = {
#include "data_inc/l15/D_L15_001B8E20.inc"
};

MenuTextItem D_L15_001B8E68[] DATA_SECTION(D_L15_001B8E68) = {
#include "data_inc/l15/D_L15_001B8E68.inc"
};

MenuTextItem D_L15_001B8EB0[] DATA_SECTION(D_L15_001B8EB0) = {
#include "data_inc/l15/D_L15_001B8EB0.inc"
};

u32 D_L15_001B8EE0[] DATA_SECTION(D_L15_001B8EE0) = {
#include "data_inc/l15/D_L15_001B8EE0.inc"
};

MenuListScreen D_L15_001B8F78 DATA_SECTION(D_L15_001B8F78) = {
#include "data_inc/l15/D_L15_001B8F78.inc"
};

MenuPage D_L15_001B8FC8 DATA_SECTION(D_L15_001B8FC8) = {
#include "data_inc/l15/D_L15_001B8FC8.inc"
};

MenuTextItem D_L15_001B9050[] DATA_SECTION(D_L15_001B9050) = {
#include "data_inc/l15/D_L15_001B9050.inc"
};

MenuTextItem D_L15_001B9068[] DATA_SECTION(D_L15_001B9068) = {
#include "data_inc/l15/D_L15_001B9068.inc"
};

MenuTextItem D_L15_001B9080[] DATA_SECTION(D_L15_001B9080) = {
#include "data_inc/l15/D_L15_001B9080.inc"
};

MenuListScreen D_L15_001B9098 DATA_SECTION(D_L15_001B9098) = {
#include "data_inc/l15/D_L15_001B9098.inc"
};

MenuListScreen D_L15_001B90E8 DATA_SECTION(D_L15_001B90E8) = {
#include "data_inc/l15/D_L15_001B90E8.inc"
};

MenuListScreen D_L15_001B9138 DATA_SECTION(D_L15_001B9138) = {
#include "data_inc/l15/D_L15_001B9138.inc"
};

u32 D_L15_001B9188[] DATA_SECTION(D_L15_001B9188) = {
#include "data_inc/l15/D_L15_001B9188.inc"
};

MenuListScreen D_L15_001B9268 DATA_SECTION(D_L15_001B9268) = {
#include "data_inc/l15/D_L15_001B9268.inc"
};

MenuPage D_L15_001B92B8 DATA_SECTION(D_L15_001B92B8) = {
#include "data_inc/l15/D_L15_001B92B8.inc"
};

MenuPage D_L15_001B9340 DATA_SECTION(D_L15_001B9340) = {
#include "data_inc/l15/D_L15_001B9340.inc"
};

MenuLabelScreen D_L15_001B93C8 DATA_SECTION(D_L15_001B93C8) = {
#include "data_inc/l15/D_L15_001B93C8.inc"
};

MenuTextItem D_L15_001B9420[] DATA_SECTION(D_L15_001B9420) = {
#include "data_inc/l15/D_L15_001B9420.inc"
};

MenuListScreen D_L15_001B9468 DATA_SECTION(D_L15_001B9468) = {
#include "data_inc/l15/D_L15_001B9468.inc"
};

MenuPage D_L15_001B94B8 DATA_SECTION(D_L15_001B94B8) = {
#include "data_inc/l15/D_L15_001B94B8.inc"
};

MenuLabelScreen D_L15_001B9540 DATA_SECTION(D_L15_001B9540) = {
#include "data_inc/l15/D_L15_001B9540.inc"
};

u32 D_L15_001B9598[] DATA_SECTION(D_L15_001B9598) = {
#include "data_inc/l15/D_L15_001B9598.inc"
};

u32 D_L15_001B95C0[] DATA_SECTION(D_L15_001B95C0) = {
#include "data_inc/l15/D_L15_001B95C0.inc"
};

u32 D_L15_001B9600[] DATA_SECTION(D_L15_001B9600) = {
#include "data_inc/l15/D_L15_001B9600.inc"
};

MenuPage D_L15_001B9688 DATA_SECTION(D_L15_001B9688) = {
#include "data_inc/l15/D_L15_001B9688.inc"
};

MenuLabelScreen D_L15_001B9710 DATA_SECTION(D_L15_001B9710) = {
#include "data_inc/l15/D_L15_001B9710.inc"
};

u32 D_L15_001B9768[] DATA_SECTION(D_L15_001B9768) = {
#include "data_inc/l15/D_L15_001B9768.inc"
};

u32 D_L15_001B97B8[] DATA_SECTION(D_L15_001B97B8) = {
#include "data_inc/l15/D_L15_001B97B8.inc"
};

u32 D_L15_001B97E8[] DATA_SECTION(D_L15_001B97E8) = {
#include "data_inc/l15/D_L15_001B97E8.inc"
};

MenuPage D_L15_001B98C0 DATA_SECTION(D_L15_001B98C0) = {
#include "data_inc/l15/D_L15_001B98C0.inc"
};

u32 D_L15_001B9948[] DATA_SECTION(D_L15_001B9948) = {
#include "data_inc/l15/D_L15_001B9948.inc"
};

MenuGridCell D_L15_001BAAF0[15] DATA_SECTION(D_L15_001BAAF0) = {0};
DATA_ALIGNMENT(D_L15_001BAAF0, u16);

int D_L15_001BAB88[16] DATA_SECTION(D_L15_001BAB88) = {0};

MenuGridCell D_L15_001BABC8[14] DATA_SECTION(D_L15_001BABC8) = {0};
DATA_ALIGNMENT(D_L15_001BABC8, u32);

int D_L15_001BAC58[14] DATA_SECTION(D_L15_001BAC58) = {0};

int D_L15_001BAC90[14] DATA_SECTION(D_L15_001BAC90) = {0};

u32 D_L15_001BACC8[70] DATA_SECTION(D_L15_001BACC8) = {0};

int quartu_session_moby_killed[64] DATA_SECTION(D_L15_001BADE0) = {0};

u32 quartu_current_level_state[277] DATA_SECTION(D_L15_001BAEE0) = {0};

u32 quartu_current_level_state_moby_flags[515] DATA_SECTION(D_L15_001BB334) = {0};

u32 quartu_checkpoint_level_state[277] DATA_SECTION(D_L15_001BBB40) = {0};

u32 quartu_checkpoint_level_state_killed[] DATA_SECTION(D_L15_001BBF94) = {
#include "data_inc/l15/D_L15_001BBF94.inc"
};

float D_L15_001BE6F0[] DATA_SECTION(D_L15_001BE6F0) = {
#include "data_inc/l15/D_L15_001BE6F0.inc"
};

u32 D_L15_001BED50[] DATA_SECTION(D_L15_001BED50) = {
#include "data_inc/l15/D_L15_001BED50.inc"
};

float D_L15_001BF1F0[] DATA_SECTION(D_L15_001BF1F0) = {
#include "data_inc/l15/D_L15_001BF1F0.inc"
};

float D_L15_001BF850[] DATA_SECTION(D_L15_001BF850) = {
#include "data_inc/l15/D_L15_001BF850.inc"
};

u32 D_L15_001BFAC0[] DATA_SECTION(D_L15_001BFAC0) = {
#include "data_inc/l15/D_L15_001BFAC0.inc"
};

float D_L15_001BFC40[] DATA_SECTION(D_L15_001BFC40) = {
#include "data_inc/l15/D_L15_001BFC40.inc"
};

float D_L15_001BFEB0[] DATA_SECTION(D_L15_001BFEB0) = {
#include "data_inc/l15/D_L15_001BFEB0.inc"
};

u8 D_L15_001C0000[] DATA_SECTION(D_L15_001C0000) = {
#include "data_inc/l15/D_L15_001C0000.inc"
};

u8 D_L15_001C0003[] DATA_SECTION(D_L15_001C0003) = {
#include "data_inc/l15/D_L15_001C0003.inc"
};

u8 D_L15_001C0005[] DATA_SECTION(D_L15_001C0005) = {
#include "data_inc/l15/D_L15_001C0005.inc"
};

u8 D_L15_001C0017[] DATA_SECTION(D_L15_001C0017) = {
#include "data_inc/l15/D_L15_001C0017.inc"
};

u8 D_L15_001C001C[] DATA_SECTION(D_L15_001C001C) = {
#include "data_inc/l15/D_L15_001C001C.inc"
};

char D_L15_001C001F[] DATA_SECTION(D_L15_001C001F) =
#include "data_inc/l15/D_L15_001C001F.inc"
    ;

u8 D_L15_001C0025[] DATA_SECTION(D_L15_001C0025) = {
#include "data_inc/l15/D_L15_001C0025.inc"
};

u32 D_L15_001C01C0[] DATA_SECTION(D_L15_001C01C0) = {
#include "data_inc/l15/D_L15_001C01C0.inc"
};

u32 D_L15_001C04C0[] DATA_SECTION(D_L15_001C04C0) = {
#include "data_inc/l15/D_L15_001C04C0.inc"
};

float D_L15_001C07D0[] DATA_SECTION(D_L15_001C07D0) = {
#include "data_inc/l15/D_L15_001C07D0.inc"
};

u32 D_L15_001C0A70[] DATA_SECTION(D_L15_001C0A70) = {
#include "data_inc/l15/D_L15_001C0A70.inc"
};

u32 D_L15_001C0C50[] DATA_SECTION(D_L15_001C0C50) = {
#include "data_inc/l15/D_L15_001C0C50.inc"
};

char D_L15_001C274C[4] DATA_SECTION(D_L15_001C274C) =
#include "data_inc/l15/D_L15_001C274C.inc"
    ;

u32 D_L15_001C2750[] DATA_SECTION(D_L15_001C2750) = {
#include "data_inc/l15/D_L15_001C2750.inc"
};

u32 D_L15_001C3010[] DATA_SECTION(D_L15_001C3010) = {
#include "data_inc/l15/D_L15_001C3010.inc"
};

u32 D_L15_001C30A0[] DATA_SECTION(D_L15_001C30A0) = {
#include "data_inc/l15/D_L15_001C30A0.inc"
};

u32 D_L15_001C3630[] DATA_SECTION(D_L15_001C3630) = {
#include "data_inc/l15/D_L15_001C3630.inc"
};

u32 D_L15_001C3830[] DATA_SECTION(D_L15_001C3830) = {
#include "data_inc/l15/D_L15_001C3830.inc"
};

u32 quartu_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L15_001C4530) = {
#include "data_inc/l15/D_L15_001C4530.inc"
};

float sentrybot_turn_left_yaws[] DATA_SECTION(D_L15_001CC260) = {
#include "data_inc/l15/D_L15_001CC260.inc"
};

u32 sentrybot_turn_right_yaws[] DATA_SECTION(D_L15_001CC2E0) = {
#include "data_inc/l15/D_L15_001CC2E0.inc"
};

u32 sentrybot_turn_around_yaws[] DATA_SECTION(D_L15_001CC360) = {
#include "data_inc/l15/D_L15_001CC360.inc"
};

float D_L15_001CC400[] DATA_SECTION(D_L15_001CC400) = {
#include "data_inc/l15/D_L15_001CC400.inc"
};

u32 D_L15_001CC7E0[] DATA_SECTION(D_L15_001CC7E0) = {
#include "data_inc/l15/D_L15_001CC7E0.inc"
};

float D_L15_001CC9C0[] DATA_SECTION(D_L15_001CC9C0) = {
#include "data_inc/l15/D_L15_001CC9C0.inc"
};

float D_L15_001CCBB0[] DATA_SECTION(D_L15_001CCBB0) = {
#include "data_inc/l15/D_L15_001CCBB0.inc"
};

u32 D_L15_001CCFD0[] DATA_SECTION(D_L15_001CCFD0) = {
#include "data_inc/l15/D_L15_001CCFD0.inc"
};

float D_L15_001CD1D0[] DATA_SECTION(D_L15_001CD1D0) = {
#include "data_inc/l15/D_L15_001CD1D0.inc"
};

float D_L15_001CD3E0[] DATA_SECTION(D_L15_001CD3E0) = {
#include "data_inc/l15/D_L15_001CD3E0.inc"
};

u32 D_L15_001CD800[] DATA_SECTION(D_L15_001CD800) = {
#include "data_inc/l15/D_L15_001CD800.inc"
};

float D_L15_001CDA00[] DATA_SECTION(D_L15_001CDA00) = {
#include "data_inc/l15/D_L15_001CDA00.inc"
};

float D_L15_001CDC10[] DATA_SECTION(D_L15_001CDC10) = {
#include "data_inc/l15/D_L15_001CDC10.inc"
};

u32 D_L15_001CDEE0[] DATA_SECTION(D_L15_001CDEE0) = {
#include "data_inc/l15/D_L15_001CDEE0.inc"
};

u32 D_L15_001CE0A0[] DATA_SECTION(D_L15_001CE0A0) = {
#include "data_inc/l15/D_L15_001CE0A0.inc"
};

float seeking_mine_glow_corners[] DATA_SECTION(D_L15_001CE390) = {
#include "data_inc/l15/D_L15_001CE390.inc"
};

QuadUv seeking_mine_glow_uvs[] DATA_SECTION(D_L15_001CE490) = {
#include "data_inc/l15/D_L15_001CE490.inc"
};

int force_field_colors[] DATA_SECTION(D_L15_001CE4B0) = {
#include "data_inc/l15/D_L15_001CE4B0.inc"
};

float force_field_wave_lengths[] DATA_SECTION(D_L15_001CE4D0) = {
#include "data_inc/l15/D_L15_001CE4D0.inc"
};

int force_field_wave_is_cosine[] DATA_SECTION(D_L15_001CE510) = {
#include "data_inc/l15/D_L15_001CE510.inc"
};

float force_field_uvs[] DATA_SECTION(D_L15_001CE550) = {
#include "data_inc/l15/D_L15_001CE550.inc"
};

float force_field_top_corners[] DATA_SECTION(D_L15_001CE570) = {
#include "data_inc/l15/D_L15_001CE570.inc"
};

u32 force_field_corners[] DATA_SECTION(D_L15_001CE5B0) = {
#include "data_inc/l15/D_L15_001CE5B0.inc"
};

u8 D_L15_001D0000 DATA_SECTION(D_L15_001D0000) = 0;

u8 D_L15_001D0001[20] DATA_SECTION(D_L15_001D0001) = {0};

u8 D_L15_001D0015[6] DATA_SECTION(D_L15_001D0015) = {0};

u8 D_L15_001D001B[2] DATA_SECTION(D_L15_001D001B) = {0};

u8 D_L15_001D001D[6] DATA_SECTION(D_L15_001D001D) = {0};

u8 D_L15_001D0023 DATA_SECTION(D_L15_001D0023) = 0;

u16 D_L15_001D0024[5] DATA_SECTION(D_L15_001D0024) = {0};

u16 D_L15_001D002E[] DATA_SECTION(D_L15_001D002E) = {
#include "data_inc/l15/D_L15_001D002E.inc"
};

float water_bolt_glow_corners[] DATA_SECTION(D_L15_001D39C0) = {
#include "data_inc/l15/D_L15_001D39C0.inc"
};

float water_bolt_glow_uvs[] DATA_SECTION(D_L15_001D3A00) = {
#include "data_inc/l15/D_L15_001D3A00.inc"
};

float water_bolt_points_prev[] DATA_SECTION(D_L15_001D3A10) = {
#include "data_inc/l15/D_L15_001D3A10.inc"
};

Vec4 water_bolt_points[40] DATA_SECTION(D_L15_001D3A20) = {0};

float water_bolt_wave_heights[20] DATA_SECTION(D_L15_001D3CA0) = {0};

Vec4 water_bolt_twist_offsets[20] DATA_SECTION(D_L15_001D3CF0) = {0};

float water_bolt_twist_heights[16] DATA_SECTION(D_L15_001D3E30) = {0};

u32 water_bolt_branch_points_prev[4] DATA_SECTION(D_L15_001D3E70) = {0};

Vec4 water_bolt_branch_points DATA_SECTION(D_L15_001D3E80) = {0};

u32 D_L15_001D3E90[] DATA_SECTION(D_L15_001D3E90) = {
#include "data_inc/l15/D_L15_001D3E90.inc"
};

float D_L15_001DA110[] DATA_SECTION(D_L15_001DA110) = {
#include "data_inc/l15/D_L15_001DA110.inc"
};

float D_L15_001DA800[] DATA_SECTION(D_L15_001DA800) = {
#include "data_inc/l15/D_L15_001DA800.inc"
};

float D_L15_001DAEF0[] DATA_SECTION(D_L15_001DAEF0) = {
#include "data_inc/l15/D_L15_001DAEF0.inc"
};

float D_L15_001DB068[] DATA_SECTION(D_L15_001DB068) = {
#include "data_inc/l15/D_L15_001DB068.inc"
};

float D_L15_001DB508[] DATA_SECTION(D_L15_001DB508) = {
#include "data_inc/l15/D_L15_001DB508.inc"
};

float D_L15_001DB9A8[] DATA_SECTION(D_L15_001DB9A8) = {
#include "data_inc/l15/D_L15_001DB9A8.inc"
};

u32 D_L15_001DBAA0[] DATA_SECTION(D_L15_001DBAA0) = {
#include "data_inc/l15/D_L15_001DBAA0.inc"
};

u32 D_L15_001DBCF0[] DATA_SECTION(D_L15_001DBCF0) = {
#include "data_inc/l15/D_L15_001DBCF0.inc"
};

u32 D_L15_001DBF40[] DATA_SECTION(D_L15_001DBF40) = {
#include "data_inc/l15/D_L15_001DBF40.inc"
};

u32 D_L15_001DBFC0[444] DATA_SECTION(D_L15_001DBFC0) = {0};

u32 D_L15_001DC6B0[296] DATA_SECTION(D_L15_001DC6B0) = {0};

u32 D_L15_001DCB50[148] DATA_SECTION(D_L15_001DCB50) = {0};

u32 D_L15_001DCDA0[444] DATA_SECTION(D_L15_001DCDA0) = {0};

u32 D_L15_001DD490[296] DATA_SECTION(D_L15_001DD490) = {0};

u32 D_L15_001DD930[148] DATA_SECTION(D_L15_001DD930) = {0};

u32 D_L15_001DDB80[94] DATA_SECTION(D_L15_001DDB80) = {0};

u32 D_L15_001DDCF8[62] DATA_SECTION(D_L15_001DDCF8) = {0};

u32 D_L15_001DDDF0[32] DATA_SECTION(D_L15_001DDDF0) = {0};

float ripple_mesh_template_vertices[] DATA_SECTION(D_L15_001DDE70) = {
#include "data_inc/l15/D_L15_001DDE70.inc"
};

u32 ripple_mesh_template_uvs[] DATA_SECTION(D_L15_001DE1A0) = {
#include "data_inc/l15/D_L15_001DE1A0.inc"
};

float ripple_mesh_world_vertices[204] DATA_SECTION(D_L15_001DE4D0) = {0};

float ripple_mesh_scrolled_uvs[136] DATA_SECTION(D_L15_001DE800) = {0};

int ripple_mesh_colours[68] DATA_SECTION(D_L15_001DEA20) = {0};

float scaled_ripple_template_vertices[] DATA_SECTION(D_L15_001DEB30) = {
#include "data_inc/l15/D_L15_001DEB30.inc"
};

u32 scaled_ripple_template_uvs[] DATA_SECTION(D_L15_001DED58) = {
#include "data_inc/l15/D_L15_001DED58.inc"
};

float scaled_ripple_world_vertices[138] DATA_SECTION(D_L15_001DEF80) = {0};

float scaled_ripple_scrolled_uvs[92] DATA_SECTION(D_L15_001DF1A8) = {0};

int scaled_ripple_colours[46] DATA_SECTION(D_L15_001DF318) = {0};

float ripple_88_template_vertices[] DATA_SECTION(D_L15_001DF3D0) = {
#include "data_inc/l15/D_L15_001DF3D0.inc"
};

u32 ripple_88_template_uvs[] DATA_SECTION(D_L15_001DF7F0) = {
#include "data_inc/l15/D_L15_001DF7F0.inc"
};

float ripple_88_world_vertices[252] DATA_SECTION(D_L15_001DFC10) = {0};

u16 D_L15_001E0000 DATA_SECTION(D_L15_001E0000) = 0;

u8 D_L15_001E0002[27] DATA_SECTION(D_L15_001E0002) = {0};

u8 D_L15_001E001D DATA_SECTION(D_L15_001E001D) = 0;

u8 D_L15_001E001E[3] DATA_SECTION(D_L15_001E001E) = {0};

u8 D_L15_001E0021[3] DATA_SECTION(D_L15_001E0021) = {0};

u8 D_L15_001E0024[3] DATA_SECTION(D_L15_001E0024) = {0};

u8 D_L15_001E0027[5] DATA_SECTION(D_L15_001E0027) = {0};

u32 D_L15_001E002C DATA_SECTION(D_L15_001E002C) = 0;

float ripple_88_scrolled_uvs[176] DATA_SECTION(D_L15_001E0030) = {0};

int ripple_88_colours[] DATA_SECTION(D_L15_001E02F0) = {
#include "data_inc/l15/D_L15_001E02F0.inc"
};

u32 D_L15_001E0EEC DATA_SECTION(D_L15_001E0EEC) = 0;

u32 D_L15_001E10FC DATA_SECTION(D_L15_001E10FC) = 0;

u32 D_L15_001E1144[] DATA_SECTION(D_L15_001E1144) = {
#include "data_inc/l15/D_L15_001E1144.inc"
};

u32 D_L15_001E13CC[] DATA_SECTION(D_L15_001E13CC) = {
#include "data_inc/l15/D_L15_001E13CC.inc"
};

char D_L15_001E1A30[24] DATA_SECTION(D_L15_001E1A30) =
#include "data_inc/l15/D_L15_001E1A30.inc"
    ;

char D_L15_001E1A48[24] DATA_SECTION(D_L15_001E1A48) =
#include "data_inc/l15/D_L15_001E1A48.inc"
    ;

char D_L15_001E1A60[24] DATA_SECTION(D_L15_001E1A60) =
#include "data_inc/l15/D_L15_001E1A60.inc"
    ;

char D_L15_001E1A78[24] DATA_SECTION(D_L15_001E1A78) =
#include "data_inc/l15/D_L15_001E1A78.inc"
    ;

char D_L15_001E1A90[24] DATA_SECTION(D_L15_001E1A90) =
#include "data_inc/l15/D_L15_001E1A90.inc"
    ;

char D_L15_001E1AA8[24] DATA_SECTION(D_L15_001E1AA8) =
#include "data_inc/l15/D_L15_001E1AA8.inc"
    ;

char D_L15_001E1AC0[24] DATA_SECTION(D_L15_001E1AC0) =
#include "data_inc/l15/D_L15_001E1AC0.inc"
    ;

char D_L15_001E1AD8[24] DATA_SECTION(D_L15_001E1AD8) =
#include "data_inc/l15/D_L15_001E1AD8.inc"
    ;

char D_L15_001E1AF0[24] DATA_SECTION(D_L15_001E1AF0) =
#include "data_inc/l15/D_L15_001E1AF0.inc"
    ;

char D_L15_001E1B08[32] DATA_SECTION(D_L15_001E1B08) =
#include "data_inc/l15/D_L15_001E1B08.inc"
    ;

u32 D_L15_001E1B28[] DATA_SECTION(D_L15_001E1B28) = {
#include "data_inc/l15/D_L15_001E1B28.inc"
};

u32 D_L15_001E2904[3] DATA_SECTION(D_L15_001E2904) = {0};

u32 clank_missile_flash[] DATA_SECTION(D_L15_001E2910) = {
#include "data_inc/l15/D_L15_001E2910.inc"
};

BurstColors clank_missile_burst_colors_a DATA_SECTION(D_L15_001E2960) = {
#include "data_inc/l15/D_L15_001E2960.inc"
};

u32 clank_missile_burst_colors_b[] DATA_SECTION(D_L15_001E2978) = {
#include "data_inc/l15/D_L15_001E2978.inc"
};

u32 D_L15_001E2A48[2] DATA_SECTION(D_L15_001E2A48) = {0};

u32 D_L15_001E2A64[] DATA_SECTION(D_L15_001E2A64) = {
#include "data_inc/l15/D_L15_001E2A64.inc"
};

u32 spiderbot_beam_uvs[] DATA_SECTION(D_L15_001E2AF0) = {
#include "data_inc/l15/D_L15_001E2AF0.inc"
};

u32 D_L15_001E2F8C[] DATA_SECTION(D_L15_001E2F8C) = {
#include "data_inc/l15/D_L15_001E2F8C.inc"
};

u32 D_L15_001E308C[] DATA_SECTION(D_L15_001E308C) = {
#include "data_inc/l15/D_L15_001E308C.inc"
};

u32 D_L15_001E3214[] DATA_SECTION(D_L15_001E3214) = {
#include "data_inc/l15/D_L15_001E3214.inc"
};

u32 D_L15_001E330C[] DATA_SECTION(D_L15_001E330C) = {
#include "data_inc/l15/D_L15_001E330C.inc"
};

u32 D_L15_001E3444[3] DATA_SECTION(D_L15_001E3444) = {0};

u32 D_L15_001E349C[] DATA_SECTION(D_L15_001E349C) = {
#include "data_inc/l15/D_L15_001E349C.inc"
};

u32 D_L15_001E37D4[] DATA_SECTION(D_L15_001E37D4) = {
#include "data_inc/l15/D_L15_001E37D4.inc"
};

u32 D_L15_001E3894[3] DATA_SECTION(D_L15_001E3894) = {0};

u32 D_L15_001E38B4[3] DATA_SECTION(D_L15_001E38B4) = {0};

u32 D_L15_001E38E4[] DATA_SECTION(D_L15_001E38E4) = {
#include "data_inc/l15/D_L15_001E38E4.inc"
};
