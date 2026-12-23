/* Level 11 (Pokitaru), its data records
   data: 0x00166A80 to 0x0021BBD0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/checkpoint.h"
#include "structs/dialog.h"
#include "structs/gs.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_speed_step.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/radar.h"
#include "structs/small_records.h"
#include "structs/vector.h"

float D_L11_00166A80[] DATA_SECTION(D_L11_00166A80) = {
#include "data_inc/l11/D_L11_00166A80.inc"
};

u32 l11_camera[80] DATA_SECTION(D_L11_00167700) = {0};

float pokitaru_camera_pos[2] DATA_SECTION(D_L11_00167840) = {0};

float pokitaru_camera_pos_z[2] DATA_SECTION(D_L11_00167848) = {0};

float pokitaru_camera_rot[2] DATA_SECTION(D_L11_00167850) = {0};

float pokitaru_camera_yaw[126] DATA_SECTION(D_L11_00167858) = {0};

u32 pokitaru_camera_matrix[4] DATA_SECTION(D_L11_00167A50) = {0};

u32 pokitaru_camera_lateral_axis[] DATA_SECTION(D_L11_00167A60) = {
#include "data_inc/l11/D_L11_00167A60.inc"
};

u32 D_L11_0016AAC0[] DATA_SECTION(D_L11_0016AAC0) = {
#include "data_inc/l11/D_L11_0016AAC0.inc"
};

int pokitaru_render_setup_packet_default[] DATA_SECTION(D_L11_0016D200) = {
#include "data_inc/l11/D_L11_0016D200.inc"
};

u32 pokitaru_cutscene_state[4] DATA_SECTION(D_L11_0016D2E0) = {0};

u32 pokitaru_cutscene_hero_pos[116] DATA_SECTION(D_L11_0016D2F0) = {0};

u32 pokitaru_view_params[44] DATA_SECTION(D_L11_0016D4C0) = {0};

float pokitaru_view_tan_half_fov[420] DATA_SECTION(D_L11_0016D570) = {0};

EffectTexture pokitaru_effect_textures[] DATA_SECTION(D_L11_0016DC00) = {
#include "data_inc/l11/D_L11_0016DC00.inc"
};

u8 D_L11_00170000 DATA_SECTION(D_L11_00170000) = 0;

u8 D_L11_00170001[2] DATA_SECTION(D_L11_00170001) = {0};

u8 D_L11_00170003[4] DATA_SECTION(D_L11_00170003) = {0};

u8 D_L11_00170007[8] DATA_SECTION(D_L11_00170007) = {0};

u8 D_L11_0017000F[3] DATA_SECTION(D_L11_0017000F) = {0};

u8 D_L11_00170012[3] DATA_SECTION(D_L11_00170012) = {0};

u8 D_L11_00170015[2] DATA_SECTION(D_L11_00170015) = {0};

u8 D_L11_00170017[2] DATA_SECTION(D_L11_00170017) = {0};

u8 D_L11_00170019[9] DATA_SECTION(D_L11_00170019) = {0};

u8 D_L11_00170022[31] DATA_SECTION(D_L11_00170022) = {0};

u8 D_L11_00170041[] DATA_SECTION(D_L11_00170041) = {
#include "data_inc/l11/D_L11_00170041.inc"
};

u32 pokitaru_coll_hit[6] DATA_SECTION(D_L11_001748C0) = {0};

u32 pokitaru_coll_hit_moby[2] DATA_SECTION(D_L11_001748D8) = {0};

Vec4 pokitaru_coll_hit_point[2] DATA_SECTION(D_L11_001748E0) = {0};

Vec4 pokitaru_coll_hit_normal[1032] DATA_SECTION(D_L11_00174900) = {0};

u32 pokitaru_coll_sphere_moby_hits[1158] DATA_SECTION(D_L11_00178980) = {0};

u32 pokitaru_banner_text[] DATA_SECTION(D_L11_00179B98) = {
#include "data_inc/l11/D_L11_00179B98.inc"
};

HeroIdleFidget pokitaru_idle_fidgets[] DATA_SECTION(D_L11_0017A310) = {
#include "data_inc/l11/D_L11_0017A310.inc"
};

u32 pokitaru_item_defs[] DATA_SECTION(D_L11_0017A540) = {
#include "data_inc/l11/D_L11_0017A540.inc"
};

u32 pokitaru_hero_joint_eases[] DATA_SECTION(D_L11_0017B100) = {
#include "data_inc/l11/D_L11_0017B100.inc"
};

HeroAttack pokitaru_attack_records[] DATA_SECTION(D_L11_0017C6A8) = {
#include "data_inc/l11/D_L11_0017C6A8.inc"
};
DATA_ALIGNMENT(D_L11_0017C6A8, u32);

HeroSpeedStep pokitaru_hero_speed_steps[] DATA_SECTION(D_L11_0017C838) = {
#include "data_inc/l11/D_L11_0017C838.inc"
};

u32 pokitaru_hero_run_jump_anim_ids[] DATA_SECTION(D_L11_0017C858) = {
#include "data_inc/l11/D_L11_0017C858.inc"
};

float pokitaru_hero_anim_blend_curves[] DATA_SECTION(D_L11_0017C870) = {
#include "data_inc/l11/D_L11_0017C870.inc"
};

HeroVelocityKey pokitaru_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L11_0017C9A0) = {
#include "data_inc/l11/D_L11_0017C9A0.inc"
};
DATA_ALIGNMENT(D_L11_0017C9A0, u32);

HeroVelocityKey pokitaru_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L11_0017C9E0) = {
#include "data_inc/l11/D_L11_0017C9E0.inc"
};

u32 pokitaru_hero_swim_speed_by_frame[] DATA_SECTION(D_L11_0017CA40) = {
#include "data_inc/l11/D_L11_0017CA40.inc"
};

HudRingSlot D_L11_0017E540[] DATA_SECTION(D_L11_0017E540) = {
#include "data_inc/l11/D_L11_0017E540.inc"
};

u32 D_L11_0017E620[] DATA_SECTION(D_L11_0017E620) = {
#include "data_inc/l11/D_L11_0017E620.inc"
};

u16 D_L11_00180000 DATA_SECTION(D_L11_00180000) = 0;

u16 D_L11_00180002 DATA_SECTION(D_L11_00180002) = 0;

u8 D_L11_00180004 DATA_SECTION(D_L11_00180004) = 0;

u8 D_L11_00180005[3] DATA_SECTION(D_L11_00180005) = {0};

u16 D_L11_00180008[3] DATA_SECTION(D_L11_00180008) = {0};

u16 D_L11_0018000E DATA_SECTION(D_L11_0018000E) = 0;

u8 D_L11_00180010[3] DATA_SECTION(D_L11_00180010) = {0};

u8 D_L11_00180013[5] DATA_SECTION(D_L11_00180013) = {0};

u16 D_L11_00180018 DATA_SECTION(D_L11_00180018) = 0;

u8 D_L11_0018001A[3] DATA_SECTION(D_L11_0018001A) = {0};

u8 D_L11_0018001D DATA_SECTION(D_L11_0018001D) = 0;

u16 D_L11_0018001E[2] DATA_SECTION(D_L11_0018001E) = {0};

u16 D_L11_00180022[11] DATA_SECTION(D_L11_00180022) = {0};

u32 D_L11_00180038[578] DATA_SECTION(D_L11_00180038) = {0};

u32 pokitaru_directional_lights[] DATA_SECTION(D_L11_00180940) = {
#include "data_inc/l11/D_L11_00180940.inc"
};

Mission D_L11_001856C0[] DATA_SECTION(D_L11_001856C0) = {
#include "data_inc/l11/D_L11_001856C0.inc"
};

MapIcon D_L11_00185710[] DATA_SECTION(D_L11_00185710) = {
#include "data_inc/l11/D_L11_00185710.inc"
};

Mission D_L11_00185760[] DATA_SECTION(D_L11_00185760) = {
#include "data_inc/l11/D_L11_00185760.inc"
};

MapIcon D_L11_00185828[] DATA_SECTION(D_L11_00185828) = {
#include "data_inc/l11/D_L11_00185828.inc"
};

Mission D_L11_001858F0[] DATA_SECTION(D_L11_001858F0) = {
#include "data_inc/l11/D_L11_001858F0.inc"
};

MapIcon D_L11_001859E0[] DATA_SECTION(D_L11_001859E0) = {
#include "data_inc/l11/D_L11_001859E0.inc"
};

Mission D_L11_00185AF8[] DATA_SECTION(D_L11_00185AF8) = {
#include "data_inc/l11/D_L11_00185AF8.inc"
};

MapIcon D_L11_00185C60[] DATA_SECTION(D_L11_00185C60) = {
#include "data_inc/l11/D_L11_00185C60.inc"
};

Mission D_L11_00185E68[] DATA_SECTION(D_L11_00185E68) = {
#include "data_inc/l11/D_L11_00185E68.inc"
};

MapIcon D_L11_00185EE0[] DATA_SECTION(D_L11_00185EE0) = {
#include "data_inc/l11/D_L11_00185EE0.inc"
};

Mission D_L11_00185F80[] DATA_SECTION(D_L11_00185F80) = {
#include "data_inc/l11/D_L11_00185F80.inc"
};

MapIcon D_L11_00186070[] DATA_SECTION(D_L11_00186070) = {
#include "data_inc/l11/D_L11_00186070.inc"
};

Mission D_L11_00186188[] DATA_SECTION(D_L11_00186188) = {
#include "data_inc/l11/D_L11_00186188.inc"
};

MapIcon D_L11_001862C8[] DATA_SECTION(D_L11_001862C8) = {
#include "data_inc/l11/D_L11_001862C8.inc"
};

Mission D_L11_001863E0[] DATA_SECTION(D_L11_001863E0) = {
#include "data_inc/l11/D_L11_001863E0.inc"
};

MapIcon D_L11_00186480[] DATA_SECTION(D_L11_00186480) = {
#include "data_inc/l11/D_L11_00186480.inc"
};

Mission D_L11_00186520[] DATA_SECTION(D_L11_00186520) = {
#include "data_inc/l11/D_L11_00186520.inc"
};

MapIcon D_L11_00186660[] DATA_SECTION(D_L11_00186660) = {
#include "data_inc/l11/D_L11_00186660.inc"
};

Mission D_L11_001867C8[] DATA_SECTION(D_L11_001867C8) = {
#include "data_inc/l11/D_L11_001867C8.inc"
};

MapIcon D_L11_00186818[] DATA_SECTION(D_L11_00186818) = {
#include "data_inc/l11/D_L11_00186818.inc"
};

Mission D_L11_00186890[] DATA_SECTION(D_L11_00186890) = {
#include "data_inc/l11/D_L11_00186890.inc"
};

MapIcon D_L11_00186A20[] DATA_SECTION(D_L11_00186A20) = {
#include "data_inc/l11/D_L11_00186A20.inc"
};

Mission D_L11_00186B60[] DATA_SECTION(D_L11_00186B60) = {
#include "data_inc/l11/D_L11_00186B60.inc"
};

MapIcon D_L11_00186CC8[] DATA_SECTION(D_L11_00186CC8) = {
#include "data_inc/l11/D_L11_00186CC8.inc"
};

Mission D_L11_00186E58[] DATA_SECTION(D_L11_00186E58) = {
#include "data_inc/l11/D_L11_00186E58.inc"
};

MapIcon D_L11_00186F48[] DATA_SECTION(D_L11_00186F48) = {
#include "data_inc/l11/D_L11_00186F48.inc"
};

Mission D_L11_00187038[] DATA_SECTION(D_L11_00187038) = {
#include "data_inc/l11/D_L11_00187038.inc"
};

MapIcon D_L11_001870B0[] DATA_SECTION(D_L11_001870B0) = {
#include "data_inc/l11/D_L11_001870B0.inc"
};

Mission D_L11_00187150[] DATA_SECTION(D_L11_00187150) = {
#include "data_inc/l11/D_L11_00187150.inc"
};

MapIcon D_L11_00187290[] DATA_SECTION(D_L11_00187290) = {
#include "data_inc/l11/D_L11_00187290.inc"
};

Mission D_L11_001873A8[] DATA_SECTION(D_L11_001873A8) = {
#include "data_inc/l11/D_L11_001873A8.inc"
};

MapIcon D_L11_001874C0[] DATA_SECTION(D_L11_001874C0) = {
#include "data_inc/l11/D_L11_001874C0.inc"
};

Mission D_L11_001875B0[] DATA_SECTION(D_L11_001875B0) = {
#include "data_inc/l11/D_L11_001875B0.inc"
};

MapIcon D_L11_001876C8[] DATA_SECTION(D_L11_001876C8) = {
#include "data_inc/l11/D_L11_001876C8.inc"
};

Mission D_L11_00187790[] DATA_SECTION(D_L11_00187790) = {
#include "data_inc/l11/D_L11_00187790.inc"
};

MapIcon D_L11_00187808[] DATA_SECTION(D_L11_00187808) = {
#include "data_inc/l11/D_L11_00187808.inc"
};

Mission D_L11_001878A8[] DATA_SECTION(D_L11_001878A8) = {
#include "data_inc/l11/D_L11_001878A8.inc"
};

u16 D_L11_001878F8[] DATA_SECTION(D_L11_001878F8) = {
#include "data_inc/l11/D_L11_001878F8.inc"
};

u8 D_L11_0018FFE2 DATA_SECTION(D_L11_0018FFE2) = 0;

u8 D_L11_0018FFE3[5] DATA_SECTION(D_L11_0018FFE3) = {0};

u32 D_L11_0018FFE8[2] DATA_SECTION(D_L11_0018FFE8) = {0};

u32 D_L11_0018FFF0[2] DATA_SECTION(D_L11_0018FFF0) = {0};

u32 D_L11_0018FFF8 DATA_SECTION(D_L11_0018FFF8) = 0;

u16 D_L11_0018FFFC DATA_SECTION(D_L11_0018FFFC) = 0;

u16 D_L11_0018FFFE DATA_SECTION(D_L11_0018FFFE) = 0;

u16 D_L11_00190000 DATA_SECTION(D_L11_00190000) = 0;

u16 D_L11_00190002 DATA_SECTION(D_L11_00190002) = 0;

u8 D_L11_00190004 DATA_SECTION(D_L11_00190004) = 0;

u8 D_L11_00190005 DATA_SECTION(D_L11_00190005) = 0;

u8 D_L11_00190006[7] DATA_SECTION(D_L11_00190006) = {0};

u8 D_L11_0019000D[7] DATA_SECTION(D_L11_0019000D) = {0};

u8 D_L11_00190014[3] DATA_SECTION(D_L11_00190014) = {0};

u8 D_L11_00190017[2] DATA_SECTION(D_L11_00190017) = {0};

u8 D_L11_00190019[8] DATA_SECTION(D_L11_00190019) = {0};

u8 D_L11_00190021[15] DATA_SECTION(D_L11_00190021) = {0};

u8 D_L11_00190030[9] DATA_SECTION(D_L11_00190030) = {0};

u8 D_L11_00190039[65454] DATA_SECTION(D_L11_00190039) = {0};

u8 D_L11_0019FFE7[21] DATA_SECTION(D_L11_0019FFE7) = {0};

u32 D_L11_0019FFFC DATA_SECTION(D_L11_0019FFFC) = 0;

u16 D_L11_001A0000[3] DATA_SECTION(D_L11_001A0000) = {0};

u8 D_L11_001A0006[3] DATA_SECTION(D_L11_001A0006) = {0};

u8 D_L11_001A0009[8] DATA_SECTION(D_L11_001A0009) = {0};

u8 D_L11_001A0011[9] DATA_SECTION(D_L11_001A0011) = {0};

u16 D_L11_001A001A DATA_SECTION(D_L11_001A001A) = 0;

u32 D_L11_001A001C[2] DATA_SECTION(D_L11_001A001C) = {0};

u8 D_L11_001A0024 DATA_SECTION(D_L11_001A0024) = 0;

u8 D_L11_001A0025[10] DATA_SECTION(D_L11_001A0025) = {0};

u8 D_L11_001A002F[50449] DATA_SECTION(D_L11_001A002F) = {0};

u32 pokitaru_moby_groups[3760] DATA_SECTION(D_L11_001AC540) = {0};

u16 D_L11_001B0000 DATA_SECTION(D_L11_001B0000) = 0;

u8 D_L11_001B0002[5] DATA_SECTION(D_L11_001B0002) = {0};

u8 D_L11_001B0007[4] DATA_SECTION(D_L11_001B0007) = {0};

u8 D_L11_001B000B[14] DATA_SECTION(D_L11_001B000B) = {0};

u8 D_L11_001B0019[2] DATA_SECTION(D_L11_001B0019) = {0};

u8 D_L11_001B001B DATA_SECTION(D_L11_001B001B) = 0;

u8 D_L11_001B001C DATA_SECTION(D_L11_001B001C) = 0;

u8 D_L11_001B001D[3] DATA_SECTION(D_L11_001B001D) = {0};

u16 D_L11_001B0020[3] DATA_SECTION(D_L11_001B0020) = {0};

u16 D_L11_001B0026[] DATA_SECTION(D_L11_001B0026) = {
#include "data_inc/l11/D_L11_001B0026.inc"
};

u32 D_L11_001B0EB0[] DATA_SECTION(D_L11_001B0EB0) = {
#include "data_inc/l11/D_L11_001B0EB0.inc"
};

u32 pokitaru_paths[240] DATA_SECTION(D_L11_001B11B0) = {0};

DialogStep D_L11_001B1570[] DATA_SECTION(D_L11_001B1570) = {
#include "data_inc/l11/D_L11_001B1570.inc"
};
DATA_ALIGNMENT(D_L11_001B1570, u32);

DialogStep D_L11_001B1600[] DATA_SECTION(D_L11_001B1600) = {
#include "data_inc/l11/D_L11_001B1600.inc"
};
DATA_ALIGNMENT(D_L11_001B1600, u32);

DialogStep D_L11_001B1690[] DATA_SECTION(D_L11_001B1690) = {
#include "data_inc/l11/D_L11_001B1690.inc"
};
DATA_ALIGNMENT(D_L11_001B1690, u32);

DialogStep D_L11_001B16E8[] DATA_SECTION(D_L11_001B16E8) = {
#include "data_inc/l11/D_L11_001B16E8.inc"
};
DATA_ALIGNMENT(D_L11_001B16E8, u32);

DialogStep D_L11_001B1740[] DATA_SECTION(D_L11_001B1740) = {
#include "data_inc/l11/D_L11_001B1740.inc"
};
DATA_ALIGNMENT(D_L11_001B1740, u32);

DialogStep D_L11_001B1798[] DATA_SECTION(D_L11_001B1798) = {
#include "data_inc/l11/D_L11_001B1798.inc"
};
DATA_ALIGNMENT(D_L11_001B1798, u32);

DialogStep D_L11_001B17F0[] DATA_SECTION(D_L11_001B17F0) = {
#include "data_inc/l11/D_L11_001B17F0.inc"
};

DialogStep D_L11_001B1860[] DATA_SECTION(D_L11_001B1860) = {
#include "data_inc/l11/D_L11_001B1860.inc"
};

DialogStep D_L11_001B18D0[] DATA_SECTION(D_L11_001B18D0) = {
#include "data_inc/l11/D_L11_001B18D0.inc"
};
DATA_ALIGNMENT(D_L11_001B18D0, u32);

DialogStep D_L11_001B1960[] DATA_SECTION(D_L11_001B1960) = {
#include "data_inc/l11/D_L11_001B1960.inc"
};

DialogStep D_L11_001B1A08[] DATA_SECTION(D_L11_001B1A08) = {
#include "data_inc/l11/D_L11_001B1A08.inc"
};
DATA_ALIGNMENT(D_L11_001B1A08, u32);

DialogStep D_L11_001B1A98[] DATA_SECTION(D_L11_001B1A98) = {
#include "data_inc/l11/D_L11_001B1A98.inc"
};
DATA_ALIGNMENT(D_L11_001B1A98, u32);

DialogStep D_L11_001B1AF0[] DATA_SECTION(D_L11_001B1AF0) = {
#include "data_inc/l11/D_L11_001B1AF0.inc"
};

DialogStep D_L11_001B1B60[] DATA_SECTION(D_L11_001B1B60) = {
#include "data_inc/l11/D_L11_001B1B60.inc"
};
DATA_ALIGNMENT(D_L11_001B1B60, u32);

DialogStep D_L11_001B1BF0[] DATA_SECTION(D_L11_001B1BF0) = {
#include "data_inc/l11/D_L11_001B1BF0.inc"
};
DATA_ALIGNMENT(D_L11_001B1BF0, u32);

DialogStep D_L11_001B1C80[] DATA_SECTION(D_L11_001B1C80) = {
#include "data_inc/l11/D_L11_001B1C80.inc"
};
DATA_ALIGNMENT(D_L11_001B1C80, u32);

DialogStep D_L11_001B1CD8[] DATA_SECTION(D_L11_001B1CD8) = {
#include "data_inc/l11/D_L11_001B1CD8.inc"
};
DATA_ALIGNMENT(D_L11_001B1CD8, u32);

DialogStep D_L11_001B1D30[] DATA_SECTION(D_L11_001B1D30) = {
#include "data_inc/l11/D_L11_001B1D30.inc"
};
DATA_ALIGNMENT(D_L11_001B1D30, u32);

DialogStep D_L11_001B1D88[] DATA_SECTION(D_L11_001B1D88) = {
#include "data_inc/l11/D_L11_001B1D88.inc"
};
DATA_ALIGNMENT(D_L11_001B1D88, u32);

DialogStep D_L11_001B1DE0 DATA_SECTION(D_L11_001B1DE0) = {
#include "data_inc/l11/D_L11_001B1DE0.inc"
};
DATA_ALIGNMENT(D_L11_001B1DE0, u32);

DialogStep D_L11_001B1E00[] DATA_SECTION(D_L11_001B1E00) = {
#include "data_inc/l11/D_L11_001B1E00.inc"
};
DATA_ALIGNMENT(D_L11_001B1E00, u32);

DialogStep D_L11_001B1E90[] DATA_SECTION(D_L11_001B1E90) = {
#include "data_inc/l11/D_L11_001B1E90.inc"
};
DATA_ALIGNMENT(D_L11_001B1E90, u32);

DialogStep D_L11_001B1F20[] DATA_SECTION(D_L11_001B1F20) = {
#include "data_inc/l11/D_L11_001B1F20.inc"
};

DialogStep D_L11_001B1F58 DATA_SECTION(D_L11_001B1F58) = {
#include "data_inc/l11/D_L11_001B1F58.inc"
};
DATA_ALIGNMENT(D_L11_001B1F58, u32);

DialogStep D_L11_001B1F78[] DATA_SECTION(D_L11_001B1F78) = {
#include "data_inc/l11/D_L11_001B1F78.inc"
};
DATA_ALIGNMENT(D_L11_001B1F78, u32);

DialogStep D_L11_001B2008[] DATA_SECTION(D_L11_001B2008) = {
#include "data_inc/l11/D_L11_001B2008.inc"
};
DATA_ALIGNMENT(D_L11_001B2008, u32);

DialogStep D_L11_001B2060[] DATA_SECTION(D_L11_001B2060) = {
#include "data_inc/l11/D_L11_001B2060.inc"
};
DATA_ALIGNMENT(D_L11_001B2060, u32);

DialogStep D_L11_001B20B8[] DATA_SECTION(D_L11_001B20B8) = {
#include "data_inc/l11/D_L11_001B20B8.inc"
};
DATA_ALIGNMENT(D_L11_001B20B8, u32);

DialogStep D_L11_001B2110[] DATA_SECTION(D_L11_001B2110) = {
#include "data_inc/l11/D_L11_001B2110.inc"
};
DATA_ALIGNMENT(D_L11_001B2110, u32);

DialogStep D_L11_001B2168[] DATA_SECTION(D_L11_001B2168) = {
#include "data_inc/l11/D_L11_001B2168.inc"
};
DATA_ALIGNMENT(D_L11_001B2168, u32);

DialogStep D_L11_001B21C0[] DATA_SECTION(D_L11_001B21C0) = {
#include "data_inc/l11/D_L11_001B21C0.inc"
};
DATA_ALIGNMENT(D_L11_001B21C0, u32);

DialogStep D_L11_001B2218[] DATA_SECTION(D_L11_001B2218) = {
#include "data_inc/l11/D_L11_001B2218.inc"
};
DATA_ALIGNMENT(D_L11_001B2218, u32);

DialogStep D_L11_001B2270[] DATA_SECTION(D_L11_001B2270) = {
#include "data_inc/l11/D_L11_001B2270.inc"
};
DATA_ALIGNMENT(D_L11_001B2270, u32);

DialogStep D_L11_001B22C8[] DATA_SECTION(D_L11_001B22C8) = {
#include "data_inc/l11/D_L11_001B22C8.inc"
};
DATA_ALIGNMENT(D_L11_001B22C8, u32);

u32 D_L11_001B2320[] DATA_SECTION(D_L11_001B2320) = {
#include "data_inc/l11/D_L11_001B2320.inc"
};

u32 pokitaru_part_type_textures[] DATA_SECTION(D_L11_001B2D80) = {
#include "data_inc/l11/D_L11_001B2D80.inc"
};

u32 D_L11_001B30F8[] DATA_SECTION(D_L11_001B30F8) = {
#include "data_inc/l11/D_L11_001B30F8.inc"
};

MenuTextItem D_L11_001B3178[] DATA_SECTION(D_L11_001B3178) = {
#include "data_inc/l11/D_L11_001B3178.inc"
};
DATA_ALIGNMENT(D_L11_001B3178, u32);

MenuListScreen D_L11_001B31A0 DATA_SECTION(D_L11_001B31A0) = {
#include "data_inc/l11/D_L11_001B31A0.inc"
};

char D_L11_001B31F0[24] DATA_SECTION(D_L11_001B31F0) =
#include "data_inc/l11/D_L11_001B31F0.inc"
    ;

MenuTextItem D_L11_001B3208[] DATA_SECTION(D_L11_001B3208) = {
#include "data_inc/l11/D_L11_001B3208.inc"
};

MenuListScreen D_L11_001B3238 DATA_SECTION(D_L11_001B3238) = {
#include "data_inc/l11/D_L11_001B3238.inc"
};

MenuPage D_L11_001B3288 DATA_SECTION(D_L11_001B3288) = {
#include "data_inc/l11/D_L11_001B3288.inc"
};

MenuTextItem D_L11_001B3310[] DATA_SECTION(D_L11_001B3310) = {
#include "data_inc/l11/D_L11_001B3310.inc"
};

MenuTextItem D_L11_001B3328[] DATA_SECTION(D_L11_001B3328) = {
#include "data_inc/l11/D_L11_001B3328.inc"
};

MenuTextItem D_L11_001B3340[] DATA_SECTION(D_L11_001B3340) = {
#include "data_inc/l11/D_L11_001B3340.inc"
};

MenuTextItem D_L11_001B3358[] DATA_SECTION(D_L11_001B3358) = {
#include "data_inc/l11/D_L11_001B3358.inc"
};

MenuTextItem D_L11_001B3370[] DATA_SECTION(D_L11_001B3370) = {
#include "data_inc/l11/D_L11_001B3370.inc"
};

MenuTextItem D_L11_001B3388[] DATA_SECTION(D_L11_001B3388) = {
#include "data_inc/l11/D_L11_001B3388.inc"
};

MenuTextItem D_L11_001B33A0[] DATA_SECTION(D_L11_001B33A0) = {
#include "data_inc/l11/D_L11_001B33A0.inc"
};

MenuListScreen D_L11_001B33B8 DATA_SECTION(D_L11_001B33B8) = {
#include "data_inc/l11/D_L11_001B33B8.inc"
};

MenuListScreen D_L11_001B3408 DATA_SECTION(D_L11_001B3408) = {
#include "data_inc/l11/D_L11_001B3408.inc"
};

MenuListScreen D_L11_001B3458 DATA_SECTION(D_L11_001B3458) = {
#include "data_inc/l11/D_L11_001B3458.inc"
};

MenuListScreen D_L11_001B34A8 DATA_SECTION(D_L11_001B34A8) = {
#include "data_inc/l11/D_L11_001B34A8.inc"
};

MenuListScreen D_L11_001B34F8 DATA_SECTION(D_L11_001B34F8) = {
#include "data_inc/l11/D_L11_001B34F8.inc"
};

MenuListScreen D_L11_001B3548 DATA_SECTION(D_L11_001B3548) = {
#include "data_inc/l11/D_L11_001B3548.inc"
};

MenuListScreen D_L11_001B3598 DATA_SECTION(D_L11_001B3598) = {
#include "data_inc/l11/D_L11_001B3598.inc"
};

MenuPage D_L11_001B35E8 DATA_SECTION(D_L11_001B35E8) = {
#include "data_inc/l11/D_L11_001B35E8.inc"
};

MenuLabelScreen D_L11_001B3670 DATA_SECTION(D_L11_001B3670) = {
#include "data_inc/l11/D_L11_001B3670.inc"
};

MenuLabelScreen D_L11_001B36C8 DATA_SECTION(D_L11_001B36C8) = {
#include "data_inc/l11/D_L11_001B36C8.inc"
};

MenuLabelScreen D_L11_001B3720 DATA_SECTION(D_L11_001B3720) = {
#include "data_inc/l11/D_L11_001B3720.inc"
};

MenuLabelScreen D_L11_001B3778 DATA_SECTION(D_L11_001B3778) = {
#include "data_inc/l11/D_L11_001B3778.inc"
};

MenuLabelScreen D_L11_001B37D0 DATA_SECTION(D_L11_001B37D0) = {
#include "data_inc/l11/D_L11_001B37D0.inc"
};

MenuLabelScreen D_L11_001B3828 DATA_SECTION(D_L11_001B3828) = {
#include "data_inc/l11/D_L11_001B3828.inc"
};

u32 D_L11_001B3880[] DATA_SECTION(D_L11_001B3880) = {
#include "data_inc/l11/D_L11_001B3880.inc"
};

u32 D_L11_001B38E8[] DATA_SECTION(D_L11_001B38E8) = {
#include "data_inc/l11/D_L11_001B38E8.inc"
};

u32 D_L11_001B3950[] DATA_SECTION(D_L11_001B3950) = {
#include "data_inc/l11/D_L11_001B3950.inc"
};

u32 D_L11_001B39B8[] DATA_SECTION(D_L11_001B39B8) = {
#include "data_inc/l11/D_L11_001B39B8.inc"
};

MenuGridCell D_L11_001B3A20[] DATA_SECTION(D_L11_001B3A20) = {
#include "data_inc/l11/D_L11_001B3A20.inc"
};
DATA_ALIGNMENT(D_L11_001B3A20, u32);

MenuGridCell D_L11_001B3A60[] DATA_SECTION(D_L11_001B3A60) = {
#include "data_inc/l11/D_L11_001B3A60.inc"
};
DATA_ALIGNMENT(D_L11_001B3A60, u16);

MenuGridCell D_L11_001B3A80[] DATA_SECTION(D_L11_001B3A80) = {
#include "data_inc/l11/D_L11_001B3A80.inc"
};
DATA_ALIGNMENT(D_L11_001B3A80, u16);

MenuGridCell D_L11_001B3AA0[] DATA_SECTION(D_L11_001B3AA0) = {
#include "data_inc/l11/D_L11_001B3AA0.inc"
};
DATA_ALIGNMENT(D_L11_001B3AA0, u32);

MenuPage D_L11_001B3AB8 DATA_SECTION(D_L11_001B3AB8) = {
#include "data_inc/l11/D_L11_001B3AB8.inc"
};

MenuLabelScreen D_L11_001B3B40 DATA_SECTION(D_L11_001B3B40) = {
#include "data_inc/l11/D_L11_001B3B40.inc"
};

u32 D_L11_001B3B98[] DATA_SECTION(D_L11_001B3B98) = {
#include "data_inc/l11/D_L11_001B3B98.inc"
};

u32 D_L11_001B3C58[] DATA_SECTION(D_L11_001B3C58) = {
#include "data_inc/l11/D_L11_001B3C58.inc"
};

u32 D_L11_001B3D80[] DATA_SECTION(D_L11_001B3D80) = {
#include "data_inc/l11/D_L11_001B3D80.inc"
};

u32 D_L11_001B3E40[] DATA_SECTION(D_L11_001B3E40) = {
#include "data_inc/l11/D_L11_001B3E40.inc"
};

MenuTextItem D_L11_001B3EA8[] DATA_SECTION(D_L11_001B3EA8) = {
#include "data_inc/l11/D_L11_001B3EA8.inc"
};
DATA_ALIGNMENT(D_L11_001B3EA8, u32);

MenuListScreen D_L11_001B3ED0 DATA_SECTION(D_L11_001B3ED0) = {
#include "data_inc/l11/D_L11_001B3ED0.inc"
};

MenuGridCell D_L11_001B3F20[] DATA_SECTION(D_L11_001B3F20) = {
#include "data_inc/l11/D_L11_001B3F20.inc"
};
DATA_ALIGNMENT(D_L11_001B3F20, u16);

MenuPage D_L11_001B3FB8 DATA_SECTION(D_L11_001B3FB8) = {
#include "data_inc/l11/D_L11_001B3FB8.inc"
};

MenuLabelScreen D_L11_001B4040 DATA_SECTION(D_L11_001B4040) = {
#include "data_inc/l11/D_L11_001B4040.inc"
};

u32 D_L11_001B4098[] DATA_SECTION(D_L11_001B4098) = {
#include "data_inc/l11/D_L11_001B4098.inc"
};

u32 D_L11_001B4100[] DATA_SECTION(D_L11_001B4100) = {
#include "data_inc/l11/D_L11_001B4100.inc"
};

u32 D_L11_001B4168[] DATA_SECTION(D_L11_001B4168) = {
#include "data_inc/l11/D_L11_001B4168.inc"
};

MenuPage D_L11_001B4218 DATA_SECTION(D_L11_001B4218) = {
#include "data_inc/l11/D_L11_001B4218.inc"
};

MenuLabelScreen D_L11_001B42A0 DATA_SECTION(D_L11_001B42A0) = {
#include "data_inc/l11/D_L11_001B42A0.inc"
};

MenuLabelScreen D_L11_001B42F8 DATA_SECTION(D_L11_001B42F8) = {
#include "data_inc/l11/D_L11_001B42F8.inc"
};

u32 D_L11_001B4350[] DATA_SECTION(D_L11_001B4350) = {
#include "data_inc/l11/D_L11_001B4350.inc"
};

u32 D_L11_001B43B8[] DATA_SECTION(D_L11_001B43B8) = {
#include "data_inc/l11/D_L11_001B43B8.inc"
};

u32 D_L11_001B4420[] DATA_SECTION(D_L11_001B4420) = {
#include "data_inc/l11/D_L11_001B4420.inc"
};

MenuStreamScreen D_L11_001B4500 DATA_SECTION(D_L11_001B4500) = {
#include "data_inc/l11/D_L11_001B4500.inc"
};

MenuLabelScreen D_L11_001B4568 DATA_SECTION(D_L11_001B4568) = {
#include "data_inc/l11/D_L11_001B4568.inc"
};

u32 D_L11_001B45C0[] DATA_SECTION(D_L11_001B45C0) = {
#include "data_inc/l11/D_L11_001B45C0.inc"
};

MenuLabelScreen D_L11_001B4640 DATA_SECTION(D_L11_001B4640) = {
#include "data_inc/l11/D_L11_001B4640.inc"
};

MenuPage D_L11_001B4698 DATA_SECTION(D_L11_001B4698) = {
#include "data_inc/l11/D_L11_001B4698.inc"
};

MenuStreamScreen D_L11_001B4720 DATA_SECTION(D_L11_001B4720) = {
#include "data_inc/l11/D_L11_001B4720.inc"
};

MenuLabelScreen D_L11_001B4788 DATA_SECTION(D_L11_001B4788) = {
#include "data_inc/l11/D_L11_001B4788.inc"
};

MenuTextItem D_L11_001B47E0[] DATA_SECTION(D_L11_001B47E0) = {
#include "data_inc/l11/D_L11_001B47E0.inc"
};

u32 D_L11_001B4828[] DATA_SECTION(D_L11_001B4828) = {
#include "data_inc/l11/D_L11_001B4828.inc"
};

MenuLabelScreen D_L11_001B4840 DATA_SECTION(D_L11_001B4840) = {
#include "data_inc/l11/D_L11_001B4840.inc"
};

MenuListScreen D_L11_001B4898 DATA_SECTION(D_L11_001B4898) = {
#include "data_inc/l11/D_L11_001B4898.inc"
};

MenuTextItem D_L11_001B48E8[] DATA_SECTION(D_L11_001B48E8) = {
#include "data_inc/l11/D_L11_001B48E8.inc"
};
DATA_ALIGNMENT(D_L11_001B48E8, u32);

MenuListScreen D_L11_001B4910 DATA_SECTION(D_L11_001B4910) = {
#include "data_inc/l11/D_L11_001B4910.inc"
};

MenuPage D_L11_001B4960 DATA_SECTION(D_L11_001B4960) = {
#include "data_inc/l11/D_L11_001B4960.inc"
};

MenuLabelScreen D_L11_001B49E8 DATA_SECTION(D_L11_001B49E8) = {
#include "data_inc/l11/D_L11_001B49E8.inc"
};

MenuTextItem D_L11_001B4A40[] DATA_SECTION(D_L11_001B4A40) = {
#include "data_inc/l11/D_L11_001B4A40.inc"
};
DATA_ALIGNMENT(D_L11_001B4A40, u32);

MenuListScreen D_L11_001B5158 DATA_SECTION(D_L11_001B5158) = {
#include "data_inc/l11/D_L11_001B5158.inc"
};

MenuLabelScreen D_L11_001B51A8 DATA_SECTION(D_L11_001B51A8) = {
#include "data_inc/l11/D_L11_001B51A8.inc"
};

MenuPage D_L11_001B5200 DATA_SECTION(D_L11_001B5200) = {
#include "data_inc/l11/D_L11_001B5200.inc"
};

MenuLabelScreen D_L11_001B5288 DATA_SECTION(D_L11_001B5288) = {
#include "data_inc/l11/D_L11_001B5288.inc"
};

u32 D_L11_001B52E0[] DATA_SECTION(D_L11_001B52E0) = {
#include "data_inc/l11/D_L11_001B52E0.inc"
};

MenuPage D_L11_001B5348 DATA_SECTION(D_L11_001B5348) = {
#include "data_inc/l11/D_L11_001B5348.inc"
};

MenuLabelScreen D_L11_001B53D0 DATA_SECTION(D_L11_001B53D0) = {
#include "data_inc/l11/D_L11_001B53D0.inc"
};

u32 D_L11_001B5428[] DATA_SECTION(D_L11_001B5428) = {
#include "data_inc/l11/D_L11_001B5428.inc"
};

MenuListScreen D_L11_001B5540 DATA_SECTION(D_L11_001B5540) = {
#include "data_inc/l11/D_L11_001B5540.inc"
};

MenuStreamScreen D_L11_001B5590 DATA_SECTION(D_L11_001B5590) = {
#include "data_inc/l11/D_L11_001B5590.inc"
};

MenuLabelScreen D_L11_001B55F8 DATA_SECTION(D_L11_001B55F8) = {
#include "data_inc/l11/D_L11_001B55F8.inc"
};

MenuPage D_L11_001B5650 DATA_SECTION(D_L11_001B5650) = {
#include "data_inc/l11/D_L11_001B5650.inc"
};

MenuLabelScreen D_L11_001B56D8 DATA_SECTION(D_L11_001B56D8) = {
#include "data_inc/l11/D_L11_001B56D8.inc"
};

MenuStreamScreen D_L11_001B5730 DATA_SECTION(D_L11_001B5730) = {
#include "data_inc/l11/D_L11_001B5730.inc"
};

MenuTextItem D_L11_001B5798[] DATA_SECTION(D_L11_001B5798) = {
#include "data_inc/l11/D_L11_001B5798.inc"
};

MenuListScreen D_L11_001B57F8 DATA_SECTION(D_L11_001B57F8) = {
#include "data_inc/l11/D_L11_001B57F8.inc"
};

u32 D_L11_001B5848[] DATA_SECTION(D_L11_001B5848) = {
#include "data_inc/l11/D_L11_001B5848.inc"
};

MenuLabelScreen D_L11_001B5868 DATA_SECTION(D_L11_001B5868) = {
#include "data_inc/l11/D_L11_001B5868.inc"
};

MenuPage D_L11_001B58C0 DATA_SECTION(D_L11_001B58C0) = {
#include "data_inc/l11/D_L11_001B58C0.inc"
};

MenuLabelScreen D_L11_001B5948 DATA_SECTION(D_L11_001B5948) = {
#include "data_inc/l11/D_L11_001B5948.inc"
};

u32 D_L11_001B59A0[] DATA_SECTION(D_L11_001B59A0) = {
#include "data_inc/l11/D_L11_001B59A0.inc"
};

u32 D_L11_001B59E0[] DATA_SECTION(D_L11_001B59E0) = {
#include "data_inc/l11/D_L11_001B59E0.inc"
};

MenuPage D_L11_001B5A20 DATA_SECTION(D_L11_001B5A20) = {
#include "data_inc/l11/D_L11_001B5A20.inc"
};

MenuLabelScreen D_L11_001B5AA8 DATA_SECTION(D_L11_001B5AA8) = {
#include "data_inc/l11/D_L11_001B5AA8.inc"
};

u32 D_L11_001B5B00[] DATA_SECTION(D_L11_001B5B00) = {
#include "data_inc/l11/D_L11_001B5B00.inc"
};

MenuStreamScreen D_L11_001B5B68 DATA_SECTION(D_L11_001B5B68) = {
#include "data_inc/l11/D_L11_001B5B68.inc"
};

MenuLabelScreen D_L11_001B5BD0 DATA_SECTION(D_L11_001B5BD0) = {
#include "data_inc/l11/D_L11_001B5BD0.inc"
};

u32 D_L11_001B5C28[] DATA_SECTION(D_L11_001B5C28) = {
#include "data_inc/l11/D_L11_001B5C28.inc"
};

u32 D_L11_001B5CE8[] DATA_SECTION(D_L11_001B5CE8) = {
#include "data_inc/l11/D_L11_001B5CE8.inc"
};

MenuPage D_L11_001B5DA8 DATA_SECTION(D_L11_001B5DA8) = {
#include "data_inc/l11/D_L11_001B5DA8.inc"
};

MenuLabelScreen D_L11_001B5E30 DATA_SECTION(D_L11_001B5E30) = {
#include "data_inc/l11/D_L11_001B5E30.inc"
};

u32 D_L11_001B5E88[] DATA_SECTION(D_L11_001B5E88) = {
#include "data_inc/l11/D_L11_001B5E88.inc"
};

MenuStreamScreen D_L11_001B5EF0 DATA_SECTION(D_L11_001B5EF0) = {
#include "data_inc/l11/D_L11_001B5EF0.inc"
};

MenuLabelScreen D_L11_001B5F58 DATA_SECTION(D_L11_001B5F58) = {
#include "data_inc/l11/D_L11_001B5F58.inc"
};

MenuLabelScreen D_L11_001B5FB0 DATA_SECTION(D_L11_001B5FB0) = {
#include "data_inc/l11/D_L11_001B5FB0.inc"
};

MenuPage D_L11_001B6008 DATA_SECTION(D_L11_001B6008) = {
#include "data_inc/l11/D_L11_001B6008.inc"
};

MenuLabelScreen D_L11_001B6090 DATA_SECTION(D_L11_001B6090) = {
#include "data_inc/l11/D_L11_001B6090.inc"
};

MenuTextItem D_L11_001B60E8[] DATA_SECTION(D_L11_001B60E8) = {
#include "data_inc/l11/D_L11_001B60E8.inc"
};
DATA_ALIGNMENT(D_L11_001B60E8, u32);

u32 D_L11_001B6110[] DATA_SECTION(D_L11_001B6110) = {
#include "data_inc/l11/D_L11_001B6110.inc"
};

MenuLabelScreen D_L11_001B61D8 DATA_SECTION(D_L11_001B61D8) = {
#include "data_inc/l11/D_L11_001B61D8.inc"
};

u32 D_L11_001B6230[] DATA_SECTION(D_L11_001B6230) = {
#include "data_inc/l11/D_L11_001B6230.inc"
};

u32 D_L11_001B6258[] DATA_SECTION(D_L11_001B6258) = {
#include "data_inc/l11/D_L11_001B6258.inc"
};

MenuPage D_L11_001B6298 DATA_SECTION(D_L11_001B6298) = {
#include "data_inc/l11/D_L11_001B6298.inc"
};

MenuLabelScreen D_L11_001B6320 DATA_SECTION(D_L11_001B6320) = {
#include "data_inc/l11/D_L11_001B6320.inc"
};

u32 D_L11_001B6378[] DATA_SECTION(D_L11_001B6378) = {
#include "data_inc/l11/D_L11_001B6378.inc"
};

MenuPage D_L11_001B63C8 DATA_SECTION(D_L11_001B63C8) = {
#include "data_inc/l11/D_L11_001B63C8.inc"
};

u32 D_L11_001B6450[] DATA_SECTION(D_L11_001B6450) = {
#include "data_inc/l11/D_L11_001B6450.inc"
};

MenuLabelScreen D_L11_001B64D8 DATA_SECTION(D_L11_001B64D8) = {
#include "data_inc/l11/D_L11_001B64D8.inc"
};

MenuLabelScreen D_L11_001B6530 DATA_SECTION(D_L11_001B6530) = {
#include "data_inc/l11/D_L11_001B6530.inc"
};

u32 D_L11_001B6588[] DATA_SECTION(D_L11_001B6588) = {
#include "data_inc/l11/D_L11_001B6588.inc"
};

u32 D_L11_001B65E0[] DATA_SECTION(D_L11_001B65E0) = {
#include "data_inc/l11/D_L11_001B65E0.inc"
};

u32 D_L11_001B6630[] DATA_SECTION(D_L11_001B6630) = {
#include "data_inc/l11/D_L11_001B6630.inc"
};

MenuTextItem D_L11_001B6680[] DATA_SECTION(D_L11_001B6680) = {
#include "data_inc/l11/D_L11_001B6680.inc"
};
DATA_ALIGNMENT(D_L11_001B6680, u32);

MenuListScreen D_L11_001B66A8 DATA_SECTION(D_L11_001B66A8) = {
#include "data_inc/l11/D_L11_001B66A8.inc"
};

MenuStreamScreen D_L11_001B66F8 DATA_SECTION(D_L11_001B66F8) = {
#include "data_inc/l11/D_L11_001B66F8.inc"
};

MenuPage D_L11_001B6760 DATA_SECTION(D_L11_001B6760) = {
#include "data_inc/l11/D_L11_001B6760.inc"
};

MenuLabelScreen D_L11_001B67E8 DATA_SECTION(D_L11_001B67E8) = {
#include "data_inc/l11/D_L11_001B67E8.inc"
};

u32 D_L11_001B6840[] DATA_SECTION(D_L11_001B6840) = {
#include "data_inc/l11/D_L11_001B6840.inc"
};

u32 D_L11_001B68A0[] DATA_SECTION(D_L11_001B68A0) = {
#include "data_inc/l11/D_L11_001B68A0.inc"
};

MenuPage D_L11_001B68E0 DATA_SECTION(D_L11_001B68E0) = {
#include "data_inc/l11/D_L11_001B68E0.inc"
};

u32 D_L11_001B6968[] DATA_SECTION(D_L11_001B6968) = {
#include "data_inc/l11/D_L11_001B6968.inc"
};

MenuPage D_L11_001B69B8 DATA_SECTION(D_L11_001B69B8) = {
#include "data_inc/l11/D_L11_001B69B8.inc"
};

MenuLabelScreen D_L11_001B6A40 DATA_SECTION(D_L11_001B6A40) = {
#include "data_inc/l11/D_L11_001B6A40.inc"
};

MenuStreamScreen D_L11_001B6A98 DATA_SECTION(D_L11_001B6A98) = {
#include "data_inc/l11/D_L11_001B6A98.inc"
};

u32 D_L11_001B6B00[] DATA_SECTION(D_L11_001B6B00) = {
#include "data_inc/l11/D_L11_001B6B00.inc"
};

u32 D_L11_001B6B60[] DATA_SECTION(D_L11_001B6B60) = {
#include "data_inc/l11/D_L11_001B6B60.inc"
};

u32 D_L11_001B6BC8[] DATA_SECTION(D_L11_001B6BC8) = {
#include "data_inc/l11/D_L11_001B6BC8.inc"
};

u32 D_L11_001B6C88[] DATA_SECTION(D_L11_001B6C88) = {
#include "data_inc/l11/D_L11_001B6C88.inc"
};

MenuLabelScreen D_L11_001B6CB0 DATA_SECTION(D_L11_001B6CB0) = {
#include "data_inc/l11/D_L11_001B6CB0.inc"
};

u32 D_L11_001B6D08[] DATA_SECTION(D_L11_001B6D08) = {
#include "data_inc/l11/D_L11_001B6D08.inc"
};

MenuLabelScreen D_L11_001B6D30 DATA_SECTION(D_L11_001B6D30) = {
#include "data_inc/l11/D_L11_001B6D30.inc"
};

MenuPage D_L11_001B6D88 DATA_SECTION(D_L11_001B6D88) = {
#include "data_inc/l11/D_L11_001B6D88.inc"
};

MenuStreamScreen D_L11_001B6E10 DATA_SECTION(D_L11_001B6E10) = {
#include "data_inc/l11/D_L11_001B6E10.inc"
};

u32 D_L11_001B6E78[] DATA_SECTION(D_L11_001B6E78) = {
#include "data_inc/l11/D_L11_001B6E78.inc"
};

u32 D_L11_001B6FB8[] DATA_SECTION(D_L11_001B6FB8) = {
#include "data_inc/l11/D_L11_001B6FB8.inc"
};

u32 D_L11_001B7060[] DATA_SECTION(D_L11_001B7060) = {
#include "data_inc/l11/D_L11_001B7060.inc"
};

u32 D_L11_001B7090[] DATA_SECTION(D_L11_001B7090) = {
#include "data_inc/l11/D_L11_001B7090.inc"
};

MenuListScreen D_L11_001B7180 DATA_SECTION(D_L11_001B7180) = {
#include "data_inc/l11/D_L11_001B7180.inc"
};

u32 D_L11_001B71D0[] DATA_SECTION(D_L11_001B71D0) = {
#include "data_inc/l11/D_L11_001B71D0.inc"
};

u32 D_L11_001B7250[] DATA_SECTION(D_L11_001B7250) = {
#include "data_inc/l11/D_L11_001B7250.inc"
};

u32 D_L11_001B72B8[] DATA_SECTION(D_L11_001B72B8) = {
#include "data_inc/l11/D_L11_001B72B8.inc"
};

u32 D_L11_001B7400[] DATA_SECTION(D_L11_001B7400) = {
#include "data_inc/l11/D_L11_001B7400.inc"
};

u32 D_L11_001B7450[] DATA_SECTION(D_L11_001B7450) = {
#include "data_inc/l11/D_L11_001B7450.inc"
};

MenuTextItem D_L11_001B74A8[] DATA_SECTION(D_L11_001B74A8) = {
#include "data_inc/l11/D_L11_001B74A8.inc"
};
DATA_ALIGNMENT(D_L11_001B74A8, u32);

MenuListScreen D_L11_001B74D0 DATA_SECTION(D_L11_001B74D0) = {
#include "data_inc/l11/D_L11_001B74D0.inc"
};

MenuPage D_L11_001B7520 DATA_SECTION(D_L11_001B7520) = {
#include "data_inc/l11/D_L11_001B7520.inc"
};

MenuLabelScreen D_L11_001B75A8 DATA_SECTION(D_L11_001B75A8) = {
#include "data_inc/l11/D_L11_001B75A8.inc"
};

MenuTextItem D_L11_001B7600[] DATA_SECTION(D_L11_001B7600) = {
#include "data_inc/l11/D_L11_001B7600.inc"
};

int D_L11_001B7678[] DATA_SECTION(D_L11_001B7678) = {
#include "data_inc/l11/D_L11_001B7678.inc"
};

MenuLabelScreen D_L11_001B76A0 DATA_SECTION(D_L11_001B76A0) = {
#include "data_inc/l11/D_L11_001B76A0.inc"
};

MenuListScreen D_L11_001B76F8 DATA_SECTION(D_L11_001B76F8) = {
#include "data_inc/l11/D_L11_001B76F8.inc"
};

u32 D_L11_001B7748[] DATA_SECTION(D_L11_001B7748) = {
#include "data_inc/l11/D_L11_001B7748.inc"
};

MenuLabelScreen D_L11_001B78C0 DATA_SECTION(D_L11_001B78C0) = {
#include "data_inc/l11/D_L11_001B78C0.inc"
};

u32 D_L11_001B7918[] DATA_SECTION(D_L11_001B7918) = {
#include "data_inc/l11/D_L11_001B7918.inc"
};

MenuStreamScreen D_L11_001B7970 DATA_SECTION(D_L11_001B7970) = {
#include "data_inc/l11/D_L11_001B7970.inc"
};

MenuStreamScreen D_L11_001B79D8 DATA_SECTION(D_L11_001B79D8) = {
#include "data_inc/l11/D_L11_001B79D8.inc"
};

MenuPage D_L11_001B7A40 DATA_SECTION(D_L11_001B7A40) = {
#include "data_inc/l11/D_L11_001B7A40.inc"
};

MenuLabelScreen D_L11_001B7AC8 DATA_SECTION(D_L11_001B7AC8) = {
#include "data_inc/l11/D_L11_001B7AC8.inc"
};

u32 D_L11_001B7B20[] DATA_SECTION(D_L11_001B7B20) = {
#include "data_inc/l11/D_L11_001B7B20.inc"
};

MenuStreamScreen D_L11_001B7B78 DATA_SECTION(D_L11_001B7B78) = {
#include "data_inc/l11/D_L11_001B7B78.inc"
};

MenuTextItem D_L11_001B7BE0[] DATA_SECTION(D_L11_001B7BE0) = {
#include "data_inc/l11/D_L11_001B7BE0.inc"
};
DATA_ALIGNMENT(D_L11_001B7BE0, u32);

u32 D_L11_001B7D58[] DATA_SECTION(D_L11_001B7D58) = {
#include "data_inc/l11/D_L11_001B7D58.inc"
};

MenuLabelScreen D_L11_001B7E48 DATA_SECTION(D_L11_001B7E48) = {
#include "data_inc/l11/D_L11_001B7E48.inc"
};

MenuListScreen D_L11_001B7EA0 DATA_SECTION(D_L11_001B7EA0) = {
#include "data_inc/l11/D_L11_001B7EA0.inc"
};

MenuPage D_L11_001B7EF0 DATA_SECTION(D_L11_001B7EF0) = {
#include "data_inc/l11/D_L11_001B7EF0.inc"
};

u32 D_L11_001B7F78[] DATA_SECTION(D_L11_001B7F78) = {
#include "data_inc/l11/D_L11_001B7F78.inc"
};

MenuTextItem D_L11_001B8038[] DATA_SECTION(D_L11_001B8038) = {
#include "data_inc/l11/D_L11_001B8038.inc"
};
DATA_ALIGNMENT(D_L11_001B8038, u32);

u32 D_L11_001B8060[] DATA_SECTION(D_L11_001B8060) = {
#include "data_inc/l11/D_L11_001B8060.inc"
};

u32 D_L11_001B8160[] DATA_SECTION(D_L11_001B8160) = {
#include "data_inc/l11/D_L11_001B8160.inc"
};

u32 D_L11_001B81B8[] DATA_SECTION(D_L11_001B81B8) = {
#include "data_inc/l11/D_L11_001B81B8.inc"
};

u32 D_L11_001B8240[] DATA_SECTION(D_L11_001B8240) = {
#include "data_inc/l11/D_L11_001B8240.inc"
};

u32 D_L11_001B8298[] DATA_SECTION(D_L11_001B8298) = {
#include "data_inc/l11/D_L11_001B8298.inc"
};

int D_L11_001B82EC DATA_SECTION(D_L11_001B82EC) = {0};

MenuStreamScreen D_L11_001B82F0 DATA_SECTION(D_L11_001B82F0) = {
#include "data_inc/l11/D_L11_001B82F0.inc"
};

u32 D_L11_001B8358[] DATA_SECTION(D_L11_001B8358) = {
#include "data_inc/l11/D_L11_001B8358.inc"
};

MenuStreamScreen D_L11_001B83E0 DATA_SECTION(D_L11_001B83E0) = {
#include "data_inc/l11/D_L11_001B83E0.inc"
};

MenuLabelScreen D_L11_001B8448 DATA_SECTION(D_L11_001B8448) = {
#include "data_inc/l11/D_L11_001B8448.inc"
};

MenuTextItem D_L11_001B84A0[] DATA_SECTION(D_L11_001B84A0) = {
#include "data_inc/l11/D_L11_001B84A0.inc"
};

MenuListScreen D_L11_001B84D0 DATA_SECTION(D_L11_001B84D0) = {
#include "data_inc/l11/D_L11_001B84D0.inc"
};

u32 D_L11_001B8520[] DATA_SECTION(D_L11_001B8520) = {
#include "data_inc/l11/D_L11_001B8520.inc"
};

MenuLabelScreen D_L11_001B8598 DATA_SECTION(D_L11_001B8598) = {
#include "data_inc/l11/D_L11_001B8598.inc"
};

MenuPage D_L11_001B85F0 DATA_SECTION(D_L11_001B85F0) = {
#include "data_inc/l11/D_L11_001B85F0.inc"
};

MenuLabelScreen D_L11_001B8678 DATA_SECTION(D_L11_001B8678) = {
#include "data_inc/l11/D_L11_001B8678.inc"
};

MenuTextItem D_L11_001B86D0[] DATA_SECTION(D_L11_001B86D0) = {
#include "data_inc/l11/D_L11_001B86D0.inc"
};

MenuListScreen D_L11_001B8700 DATA_SECTION(D_L11_001B8700) = {
#include "data_inc/l11/D_L11_001B8700.inc"
};

MenuStreamScreen D_L11_001B8750 DATA_SECTION(D_L11_001B8750) = {
#include "data_inc/l11/D_L11_001B8750.inc"
};

MenuTextItem D_L11_001B87B8[] DATA_SECTION(D_L11_001B87B8) = {
#include "data_inc/l11/D_L11_001B87B8.inc"
};
DATA_ALIGNMENT(D_L11_001B87B8, u32);

MenuListScreen D_L11_001B87E0 DATA_SECTION(D_L11_001B87E0) = {
#include "data_inc/l11/D_L11_001B87E0.inc"
};

MenuPage D_L11_001B8830 DATA_SECTION(D_L11_001B8830) = {
#include "data_inc/l11/D_L11_001B8830.inc"
};

MenuLabelScreen D_L11_001B88B8 DATA_SECTION(D_L11_001B88B8) = {
#include "data_inc/l11/D_L11_001B88B8.inc"
};

MenuOption D_L11_001B8910[13] DATA_SECTION(D_L11_001B8910) = {0};
DATA_ALIGNMENT(D_L11_001B8910, u32);

u32 D_L11_001B8A18[] DATA_SECTION(D_L11_001B8A18) = {
#include "data_inc/l11/D_L11_001B8A18.inc"
};

MenuTextItem D_L11_001B8A58[] DATA_SECTION(D_L11_001B8A58) = {
#include "data_inc/l11/D_L11_001B8A58.inc"
};
DATA_ALIGNMENT(D_L11_001B8A58, u32);

MenuListScreen D_L11_001B8A80 DATA_SECTION(D_L11_001B8A80) = {
#include "data_inc/l11/D_L11_001B8A80.inc"
};

MenuPage D_L11_001B8AD0 DATA_SECTION(D_L11_001B8AD0) = {
#include "data_inc/l11/D_L11_001B8AD0.inc"
};

MenuLabelScreen D_L11_001B8B58 DATA_SECTION(D_L11_001B8B58) = {
#include "data_inc/l11/D_L11_001B8B58.inc"
};

MenuTextItem D_L11_001B8BB0[] DATA_SECTION(D_L11_001B8BB0) = {
#include "data_inc/l11/D_L11_001B8BB0.inc"
};
DATA_ALIGNMENT(D_L11_001B8BB0, u32);

MenuListScreen D_L11_001B8BD8 DATA_SECTION(D_L11_001B8BD8) = {
#include "data_inc/l11/D_L11_001B8BD8.inc"
};

MenuTextItem D_L11_001B8C28[] DATA_SECTION(D_L11_001B8C28) = {
#include "data_inc/l11/D_L11_001B8C28.inc"
};

MenuListScreen D_L11_001B8D90 DATA_SECTION(D_L11_001B8D90) = {
#include "data_inc/l11/D_L11_001B8D90.inc"
};

MenuPage D_L11_001B8DE0 DATA_SECTION(D_L11_001B8DE0) = {
#include "data_inc/l11/D_L11_001B8DE0.inc"
};

MenuLabelScreen D_L11_001B8E68 DATA_SECTION(D_L11_001B8E68) = {
#include "data_inc/l11/D_L11_001B8E68.inc"
};

MenuTextItem D_L11_001B8EC0[] DATA_SECTION(D_L11_001B8EC0) = {
#include "data_inc/l11/D_L11_001B8EC0.inc"
};

MenuTextItem D_L11_001B8EF0[] DATA_SECTION(D_L11_001B8EF0) = {
#include "data_inc/l11/D_L11_001B8EF0.inc"
};
DATA_ALIGNMENT(D_L11_001B8EF0, u32);

MenuTextItem D_L11_001B8F48[] DATA_SECTION(D_L11_001B8F48) = {
#include "data_inc/l11/D_L11_001B8F48.inc"
};
DATA_ALIGNMENT(D_L11_001B8F48, u32);

MenuTextItem D_L11_001B8F88[] DATA_SECTION(D_L11_001B8F88) = {
#include "data_inc/l11/D_L11_001B8F88.inc"
};

MenuTextItem D_L11_001B8FE8[] DATA_SECTION(D_L11_001B8FE8) = {
#include "data_inc/l11/D_L11_001B8FE8.inc"
};
DATA_ALIGNMENT(D_L11_001B8FE8, u32);

MenuTextItem D_L11_001B9010[] DATA_SECTION(D_L11_001B9010) = {
#include "data_inc/l11/D_L11_001B9010.inc"
};

MenuTextItem D_L11_001B9058[] DATA_SECTION(D_L11_001B9058) = {
#include "data_inc/l11/D_L11_001B9058.inc"
};
DATA_ALIGNMENT(D_L11_001B9058, u32);

MenuTextItem D_L11_001B9080[] DATA_SECTION(D_L11_001B9080) = {
#include "data_inc/l11/D_L11_001B9080.inc"
};
DATA_ALIGNMENT(D_L11_001B9080, u32);

MenuTextItem D_L11_001B90C0[] DATA_SECTION(D_L11_001B90C0) = {
#include "data_inc/l11/D_L11_001B90C0.inc"
};

MenuTextItem D_L11_001B9120[] DATA_SECTION(D_L11_001B9120) = {
#include "data_inc/l11/D_L11_001B9120.inc"
};
DATA_ALIGNMENT(D_L11_001B9120, u32);

MenuTextItem D_L11_001B9148[] DATA_SECTION(D_L11_001B9148) = {
#include "data_inc/l11/D_L11_001B9148.inc"
};
DATA_ALIGNMENT(D_L11_001B9148, u32);

MenuTextItem D_L11_001B91A0[] DATA_SECTION(D_L11_001B91A0) = {
#include "data_inc/l11/D_L11_001B91A0.inc"
};
DATA_ALIGNMENT(D_L11_001B91A0, u32);

MenuTextItem D_L11_001B91E0[] DATA_SECTION(D_L11_001B91E0) = {
#include "data_inc/l11/D_L11_001B91E0.inc"
};
DATA_ALIGNMENT(D_L11_001B91E0, u32);

MenuTextItem D_L11_001B9220[] DATA_SECTION(D_L11_001B9220) = {
#include "data_inc/l11/D_L11_001B9220.inc"
};

MenuTextItem D_L11_001B9268[] DATA_SECTION(D_L11_001B9268) = {
#include "data_inc/l11/D_L11_001B9268.inc"
};

MenuTextItem D_L11_001B92B0[] DATA_SECTION(D_L11_001B92B0) = {
#include "data_inc/l11/D_L11_001B92B0.inc"
};

u32 D_L11_001B92E0[] DATA_SECTION(D_L11_001B92E0) = {
#include "data_inc/l11/D_L11_001B92E0.inc"
};

MenuListScreen D_L11_001B9378 DATA_SECTION(D_L11_001B9378) = {
#include "data_inc/l11/D_L11_001B9378.inc"
};

MenuPage D_L11_001B93C8 DATA_SECTION(D_L11_001B93C8) = {
#include "data_inc/l11/D_L11_001B93C8.inc"
};

MenuTextItem D_L11_001B9450[] DATA_SECTION(D_L11_001B9450) = {
#include "data_inc/l11/D_L11_001B9450.inc"
};

MenuTextItem D_L11_001B9468[] DATA_SECTION(D_L11_001B9468) = {
#include "data_inc/l11/D_L11_001B9468.inc"
};

MenuTextItem D_L11_001B9480[] DATA_SECTION(D_L11_001B9480) = {
#include "data_inc/l11/D_L11_001B9480.inc"
};

MenuListScreen D_L11_001B9498 DATA_SECTION(D_L11_001B9498) = {
#include "data_inc/l11/D_L11_001B9498.inc"
};

MenuListScreen D_L11_001B94E8 DATA_SECTION(D_L11_001B94E8) = {
#include "data_inc/l11/D_L11_001B94E8.inc"
};

MenuListScreen D_L11_001B9538 DATA_SECTION(D_L11_001B9538) = {
#include "data_inc/l11/D_L11_001B9538.inc"
};

u32 D_L11_001B9588[] DATA_SECTION(D_L11_001B9588) = {
#include "data_inc/l11/D_L11_001B9588.inc"
};

MenuListScreen D_L11_001B9668 DATA_SECTION(D_L11_001B9668) = {
#include "data_inc/l11/D_L11_001B9668.inc"
};

MenuPage D_L11_001B96B8 DATA_SECTION(D_L11_001B96B8) = {
#include "data_inc/l11/D_L11_001B96B8.inc"
};

MenuPage D_L11_001B9740 DATA_SECTION(D_L11_001B9740) = {
#include "data_inc/l11/D_L11_001B9740.inc"
};

MenuLabelScreen D_L11_001B97C8 DATA_SECTION(D_L11_001B97C8) = {
#include "data_inc/l11/D_L11_001B97C8.inc"
};

MenuTextItem D_L11_001B9820[] DATA_SECTION(D_L11_001B9820) = {
#include "data_inc/l11/D_L11_001B9820.inc"
};

MenuListScreen D_L11_001B9868 DATA_SECTION(D_L11_001B9868) = {
#include "data_inc/l11/D_L11_001B9868.inc"
};

MenuPage D_L11_001B98B8 DATA_SECTION(D_L11_001B98B8) = {
#include "data_inc/l11/D_L11_001B98B8.inc"
};

MenuLabelScreen D_L11_001B9940 DATA_SECTION(D_L11_001B9940) = {
#include "data_inc/l11/D_L11_001B9940.inc"
};

u32 D_L11_001B9998[] DATA_SECTION(D_L11_001B9998) = {
#include "data_inc/l11/D_L11_001B9998.inc"
};

u32 D_L11_001B99C0[] DATA_SECTION(D_L11_001B99C0) = {
#include "data_inc/l11/D_L11_001B99C0.inc"
};

u32 D_L11_001B9A00[] DATA_SECTION(D_L11_001B9A00) = {
#include "data_inc/l11/D_L11_001B9A00.inc"
};

MenuPage D_L11_001B9A88 DATA_SECTION(D_L11_001B9A88) = {
#include "data_inc/l11/D_L11_001B9A88.inc"
};

MenuLabelScreen D_L11_001B9B10 DATA_SECTION(D_L11_001B9B10) = {
#include "data_inc/l11/D_L11_001B9B10.inc"
};

u32 D_L11_001B9B68[] DATA_SECTION(D_L11_001B9B68) = {
#include "data_inc/l11/D_L11_001B9B68.inc"
};

u32 D_L11_001B9BB8[] DATA_SECTION(D_L11_001B9BB8) = {
#include "data_inc/l11/D_L11_001B9BB8.inc"
};

u32 D_L11_001B9BE8[] DATA_SECTION(D_L11_001B9BE8) = {
#include "data_inc/l11/D_L11_001B9BE8.inc"
};

MenuPage D_L11_001B9CC0 DATA_SECTION(D_L11_001B9CC0) = {
#include "data_inc/l11/D_L11_001B9CC0.inc"
};

u32 D_L11_001B9D48[] DATA_SECTION(D_L11_001B9D48) = {
#include "data_inc/l11/D_L11_001B9D48.inc"
};

MenuGridCell D_L11_001BAEF0[15] DATA_SECTION(D_L11_001BAEF0) = {0};
DATA_ALIGNMENT(D_L11_001BAEF0, u16);

int D_L11_001BAF88[16] DATA_SECTION(D_L11_001BAF88) = {0};

MenuGridCell D_L11_001BAFC8[14] DATA_SECTION(D_L11_001BAFC8) = {0};
DATA_ALIGNMENT(D_L11_001BAFC8, u32);

int D_L11_001BB058[14] DATA_SECTION(D_L11_001BB058) = {0};

int D_L11_001BB090[14] DATA_SECTION(D_L11_001BB090) = {0};

u32 D_L11_001BB0C8[134] DATA_SECTION(D_L11_001BB0C8) = {0};

CheckpointState pokitaru_current_level_state DATA_SECTION(D_L11_001BB2E0) = {0};

u32 pokitaru_checkpoint_level_state[] DATA_SECTION(D_L11_001BBF40) = {
#include "data_inc/l11/D_L11_001BBF40.inc"
};

float D_L11_001BEAF0[] DATA_SECTION(D_L11_001BEAF0) = {
#include "data_inc/l11/D_L11_001BEAF0.inc"
};

u32 D_L11_001BF150[] DATA_SECTION(D_L11_001BF150) = {
#include "data_inc/l11/D_L11_001BF150.inc"
};

float D_L11_001BF5F0[] DATA_SECTION(D_L11_001BF5F0) = {
#include "data_inc/l11/D_L11_001BF5F0.inc"
};

float D_L11_001BFC50[] DATA_SECTION(D_L11_001BFC50) = {
#include "data_inc/l11/D_L11_001BFC50.inc"
};

u8 D_L11_001BFEC0[] DATA_SECTION(D_L11_001BFEC0) = {
#include "data_inc/l11/D_L11_001BFEC0.inc"
};

u8 D_L11_001BFFE3 DATA_SECTION(D_L11_001BFFE3) = 0;

u32 D_L11_001BFFE4[] DATA_SECTION(D_L11_001BFFE4) = {
#include "data_inc/l11/D_L11_001BFFE4.inc"
};

u8 D_L11_001C0000[] DATA_SECTION(D_L11_001C0000) = {
#include "data_inc/l11/D_L11_001C0000.inc"
};

u8 D_L11_001C0003[] DATA_SECTION(D_L11_001C0003) = {
#include "data_inc/l11/D_L11_001C0003.inc"
};

u8 D_L11_001C0005[] DATA_SECTION(D_L11_001C0005) = {
#include "data_inc/l11/D_L11_001C0005.inc"
};

u8 D_L11_001C0017[] DATA_SECTION(D_L11_001C0017) = {
#include "data_inc/l11/D_L11_001C0017.inc"
};

u8 D_L11_001C001B DATA_SECTION(D_L11_001C001B) = 0;

u8 D_L11_001C001C[] DATA_SECTION(D_L11_001C001C) = {
#include "data_inc/l11/D_L11_001C001C.inc"
};

u8 D_L11_001C001F[] DATA_SECTION(D_L11_001C001F) = {
#include "data_inc/l11/D_L11_001C001F.inc"
};

u8 D_L11_001C0025[] DATA_SECTION(D_L11_001C0025) = {
#include "data_inc/l11/D_L11_001C0025.inc"
};

float D_L11_001C0040[] DATA_SECTION(D_L11_001C0040) = {
#include "data_inc/l11/D_L11_001C0040.inc"
};

float D_L11_001C02B0[] DATA_SECTION(D_L11_001C02B0) = {
#include "data_inc/l11/D_L11_001C02B0.inc"
};

u32 D_L11_001C05C0[] DATA_SECTION(D_L11_001C05C0) = {
#include "data_inc/l11/D_L11_001C05C0.inc"
};

u32 D_L11_001C08C0[] DATA_SECTION(D_L11_001C08C0) = {
#include "data_inc/l11/D_L11_001C08C0.inc"
};

float D_L11_001C0BD0[] DATA_SECTION(D_L11_001C0BD0) = {
#include "data_inc/l11/D_L11_001C0BD0.inc"
};

u32 D_L11_001C0E70[] DATA_SECTION(D_L11_001C0E70) = {
#include "data_inc/l11/D_L11_001C0E70.inc"
};

u32 D_L11_001C1050[] DATA_SECTION(D_L11_001C1050) = {
#include "data_inc/l11/D_L11_001C1050.inc"
};

char D_L11_001C2B4C[4] DATA_SECTION(D_L11_001C2B4C) =
#include "data_inc/l11/D_L11_001C2B4C.inc"
    ;

u32 D_L11_001C2B50[] DATA_SECTION(D_L11_001C2B50) = {
#include "data_inc/l11/D_L11_001C2B50.inc"
};

u32 D_L11_001C3410[] DATA_SECTION(D_L11_001C3410) = {
#include "data_inc/l11/D_L11_001C3410.inc"
};

u32 D_L11_001C34A0[] DATA_SECTION(D_L11_001C34A0) = {
#include "data_inc/l11/D_L11_001C34A0.inc"
};

u32 D_L11_001C3A30[] DATA_SECTION(D_L11_001C3A30) = {
#include "data_inc/l11/D_L11_001C3A30.inc"
};

u32 D_L11_001C3C30[] DATA_SECTION(D_L11_001C3C30) = {
#include "data_inc/l11/D_L11_001C3C30.inc"
};

u32 pokitaru_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L11_001C4930) = {
#include "data_inc/l11/D_L11_001C4930.inc"
};

u32 l11_water_tile_light[] DATA_SECTION(D_L11_001CB500) = {
#include "data_inc/l11/D_L11_001CB500.inc"
};

float D_L11_001CC5E0[] DATA_SECTION(D_L11_001CC5E0) = {
#include "data_inc/l11/D_L11_001CC5E0.inc"
};

u32 D_L11_001CC9C0[] DATA_SECTION(D_L11_001CC9C0) = {
#include "data_inc/l11/D_L11_001CC9C0.inc"
};

float D_L11_001CCBA0[] DATA_SECTION(D_L11_001CCBA0) = {
#include "data_inc/l11/D_L11_001CCBA0.inc"
};

float D_L11_001CCD90[] DATA_SECTION(D_L11_001CCD90) = {
#include "data_inc/l11/D_L11_001CCD90.inc"
};

u32 D_L11_001CD1B0[] DATA_SECTION(D_L11_001CD1B0) = {
#include "data_inc/l11/D_L11_001CD1B0.inc"
};

float D_L11_001CD3B0[] DATA_SECTION(D_L11_001CD3B0) = {
#include "data_inc/l11/D_L11_001CD3B0.inc"
};

float D_L11_001CD5C0[] DATA_SECTION(D_L11_001CD5C0) = {
#include "data_inc/l11/D_L11_001CD5C0.inc"
};

u32 D_L11_001CD9E0[] DATA_SECTION(D_L11_001CD9E0) = {
#include "data_inc/l11/D_L11_001CD9E0.inc"
};

float D_L11_001CDBE0[] DATA_SECTION(D_L11_001CDBE0) = {
#include "data_inc/l11/D_L11_001CDBE0.inc"
};

float D_L11_001CDDF0[] DATA_SECTION(D_L11_001CDDF0) = {
#include "data_inc/l11/D_L11_001CDDF0.inc"
};

u32 D_L11_001CE0C0[] DATA_SECTION(D_L11_001CE0C0) = {
#include "data_inc/l11/D_L11_001CE0C0.inc"
};

u8 D_L11_001CE280[] DATA_SECTION(D_L11_001CE280) = {
#include "data_inc/l11/D_L11_001CE280.inc"
};

u8 D_L11_001CFFE5[27] DATA_SECTION(D_L11_001CFFE5) = {0};

u8 D_L11_001D0000 DATA_SECTION(D_L11_001D0000) = 0;

u8 D_L11_001D0001[19] DATA_SECTION(D_L11_001D0001) = {0};

u8 D_L11_001D0014 DATA_SECTION(D_L11_001D0014) = 0;

u8 D_L11_001D0015[3] DATA_SECTION(D_L11_001D0015) = {0};

u8 D_L11_001D0018[3] DATA_SECTION(D_L11_001D0018) = {0};

u8 D_L11_001D001B[2] DATA_SECTION(D_L11_001D001B) = {0};

u8 D_L11_001D001D[6] DATA_SECTION(D_L11_001D001D) = {0};

u8 D_L11_001D0023 DATA_SECTION(D_L11_001D0023) = 0;

u16 D_L11_001D0024[5] DATA_SECTION(D_L11_001D0024) = {0};

u16 D_L11_001D002E[] DATA_SECTION(D_L11_001D002E) = {
#include "data_inc/l11/D_L11_001D002E.inc"
};

u32 teleporter_ring_quad_uvs[] DATA_SECTION(D_L11_001D3800) = {
#include "data_inc/l11/D_L11_001D3800.inc"
};

float pokitaru_wave_scroll_speed[] DATA_SECTION(D_L11_001D9DC0) = {
#include "data_inc/l11/D_L11_001D9DC0.inc"
};

Vec3f l11_ocean_strip_vertex_positions[64] DATA_SECTION(D_L11_001D9DD8) = {0};

int ocean_strip_vertex_colors[64] DATA_SECTION(D_L11_001DA0D8) = {0};

u32 l11_ocean_wave_grid_vertex_positions DATA_SECTION(D_L11_001DA1D8) = 0;

u32 D_L11_001DA1DC DATA_SECTION(D_L11_001DA1DC) = 0;

u32 D_L11_001DA1E0[190] DATA_SECTION(D_L11_001DA1E0) = {0};

int pokitaru_water_sheet_colors[66] DATA_SECTION(D_L11_001DA4D8) = {0};

u32 l11_ocean_strip_vertex_uvs[128] DATA_SECTION(D_L11_001DA5E0) = {0};

u32 l11_ocean_wave_grid_vertex_uvs DATA_SECTION(D_L11_001DA7E0) = 0;

u32 D_L11_001DA7E4[127] DATA_SECTION(D_L11_001DA7E4) = {0};

u32 building_bridge_arch_mobys[] DATA_SECTION(D_L11_001DA9E0) = {
#include "data_inc/l11/D_L11_001DA9E0.inc"
};

u32 pokitaru_pool_tile_places[80] DATA_SECTION(D_L11_001DAA00) = {0};

u8 l11_water_grids[21669] DATA_SECTION(D_L11_001DAB40) = {0};

u8 D_L11_001DFFE5[3] DATA_SECTION(D_L11_001DFFE5) = {0};

u32 D_L11_001DFFE8 DATA_SECTION(D_L11_001DFFE8) = 0;

u32 D_L11_001DFFEC[5] DATA_SECTION(D_L11_001DFFEC) = {0};

u16 D_L11_001E0000 DATA_SECTION(D_L11_001E0000) = 0;

u16 D_L11_001E0002[9] DATA_SECTION(D_L11_001E0002) = {0};

u32 D_L11_001E0014 DATA_SECTION(D_L11_001E0014) = 0;

u8 D_L11_001E0018[5] DATA_SECTION(D_L11_001E0018) = {0};

u8 D_L11_001E001D DATA_SECTION(D_L11_001E001D) = 0;

u8 D_L11_001E001E[3] DATA_SECTION(D_L11_001E001E) = {0};

u8 D_L11_001E0021[3] DATA_SECTION(D_L11_001E0021) = {0};

u8 D_L11_001E0024[3] DATA_SECTION(D_L11_001E0024) = {0};

u8 D_L11_001E0027[5] DATA_SECTION(D_L11_001E0027) = {0};

u32 D_L11_001E002C DATA_SECTION(D_L11_001E002C) = 0;

u32 D_L11_001E0030[16366] DATA_SECTION(D_L11_001E0030) = {0};

u32 D_L11_001EFFE8 DATA_SECTION(D_L11_001EFFE8) = 0;

u16 D_L11_001EFFEC[5] DATA_SECTION(D_L11_001EFFEC) = {0};

u16 D_L11_001EFFF6[5] DATA_SECTION(D_L11_001EFFF6) = {0};

u32 D_L11_001F0000[6] DATA_SECTION(D_L11_001F0000) = {0};

u8 D_L11_001F0018[5] DATA_SECTION(D_L11_001F0018) = {0};

u8 D_L11_001F001D[2] DATA_SECTION(D_L11_001F001D) = {0};

u8 D_L11_001F001F[3] DATA_SECTION(D_L11_001F001F) = {0};

u16 D_L11_001F0022[3] DATA_SECTION(D_L11_001F0022) = {0};

u8 D_L11_001F0028[5] DATA_SECTION(D_L11_001F0028) = {0};

u8 D_L11_001F002D[4] DATA_SECTION(D_L11_001F002D) = {0};

u8 D_L11_001F0031[] DATA_SECTION(D_L11_001F0031) = {
#include "data_inc/l11/D_L11_001F0031.inc"
};

u32 ship_hud_missile_pip[] DATA_SECTION(D_L11_001F0FB8) = {
#include "data_inc/l11/D_L11_001F0FB8.inc"
};

RadarIconPicture l11_ship_radar_icon_definitions[] DATA_SECTION(D_L11_001F1318) = {
#include "data_inc/l11/D_L11_001F1318.inc"
};

int ship_hud_clut_backup[] DATA_SECTION(D_L11_001F1348) = {
#include "data_inc/l11/D_L11_001F1348.inc"
};

float blarg_ship_trail_uvs[] DATA_SECTION(D_L11_001F1750) = {
#include "data_inc/l11/D_L11_001F1750.inc"
};

float blarg_ship_positive_y_local_shot_offset[] DATA_SECTION(D_L11_001F1770) = {
#include "data_inc/l11/D_L11_001F1770.inc"
};

float blarg_ship_negative_y_local_shot_offset[] DATA_SECTION(D_L11_001F1780) = {
#include "data_inc/l11/D_L11_001F1780.inc"
};

float D_L11_001F17F0[] DATA_SECTION(D_L11_001F17F0) = {
#include "data_inc/l11/D_L11_001F17F0.inc"
};

float D_L11_001F1EE0[] DATA_SECTION(D_L11_001F1EE0) = {
#include "data_inc/l11/D_L11_001F1EE0.inc"
};

float D_L11_001F20A0[] DATA_SECTION(D_L11_001F20A0) = {
#include "data_inc/l11/D_L11_001F20A0.inc"
};

float D_L11_001F2790[] DATA_SECTION(D_L11_001F2790) = {
#include "data_inc/l11/D_L11_001F2790.inc"
};

float D_L11_001F2960[] DATA_SECTION(D_L11_001F2960) = {
#include "data_inc/l11/D_L11_001F2960.inc"
};

float D_L11_001F2E00[] DATA_SECTION(D_L11_001F2E00) = {
#include "data_inc/l11/D_L11_001F2E00.inc"
};

float D_L11_001F2F30[] DATA_SECTION(D_L11_001F2F30) = {
#include "data_inc/l11/D_L11_001F2F30.inc"
};

float D_L11_001F33D0[] DATA_SECTION(D_L11_001F33D0) = {
#include "data_inc/l11/D_L11_001F33D0.inc"
};

float D_L11_001F3500[] DATA_SECTION(D_L11_001F3500) = {
#include "data_inc/l11/D_L11_001F3500.inc"
};

float D_L11_001F3BF0[] DATA_SECTION(D_L11_001F3BF0) = {
#include "data_inc/l11/D_L11_001F3BF0.inc"
};

float D_L11_001F3DB0[] DATA_SECTION(D_L11_001F3DB0) = {
#include "data_inc/l11/D_L11_001F3DB0.inc"
};

float D_L11_001F44A0[] DATA_SECTION(D_L11_001F44A0) = {
#include "data_inc/l11/D_L11_001F44A0.inc"
};

u32 D_L11_001F4668[] DATA_SECTION(D_L11_001F4668) = {
#include "data_inc/l11/D_L11_001F4668.inc"
};

u32 D_L11_001F48B8[] DATA_SECTION(D_L11_001F48B8) = {
#include "data_inc/l11/D_L11_001F48B8.inc"
};

u32 D_L11_001F4950[] DATA_SECTION(D_L11_001F4950) = {
#include "data_inc/l11/D_L11_001F4950.inc"
};

u32 D_L11_001F4BA0[] DATA_SECTION(D_L11_001F4BA0) = {
#include "data_inc/l11/D_L11_001F4BA0.inc"
};

int green_pool_half_gray_vertex_counts[] DATA_SECTION(D_L11_001F4C38) = {
#include "data_inc/l11/D_L11_001F4C38.inc"
};

float D_L11_001F4D20[] DATA_SECTION(D_L11_001F4D20) = {
#include "data_inc/l11/D_L11_001F4D20.inc"
};

float D_L11_001F4F58[] DATA_SECTION(D_L11_001F4F58) = {
#include "data_inc/l11/D_L11_001F4F58.inc"
};

float D_L11_001F5190[] DATA_SECTION(D_L11_001F5190) = {
#include "data_inc/l11/D_L11_001F5190.inc"
};

float D_L11_001F53D0[] DATA_SECTION(D_L11_001F53D0) = {
#include "data_inc/l11/D_L11_001F53D0.inc"
};

float D_L11_001F5610[] DATA_SECTION(D_L11_001F5610) = {
#include "data_inc/l11/D_L11_001F5610.inc"
};

float D_L11_001F5848[] DATA_SECTION(D_L11_001F5848) = {
#include "data_inc/l11/D_L11_001F5848.inc"
};

float D_L11_001F5B28[] DATA_SECTION(D_L11_001F5B28) = {
#include "data_inc/l11/D_L11_001F5B28.inc"
};

float D_L11_001F5DB0[] DATA_SECTION(D_L11_001F5DB0) = {
#include "data_inc/l11/D_L11_001F5DB0.inc"
};

float D_L11_001F5FA0[] DATA_SECTION(D_L11_001F5FA0) = {
#include "data_inc/l11/D_L11_001F5FA0.inc"
};

float D_L11_001F61C0[] DATA_SECTION(D_L11_001F61C0) = {
#include "data_inc/l11/D_L11_001F61C0.inc"
};

float D_L11_001F6440[] DATA_SECTION(D_L11_001F6440) = {
#include "data_inc/l11/D_L11_001F6440.inc"
};

float D_L11_001F6780[] DATA_SECTION(D_L11_001F6780) = {
#include "data_inc/l11/D_L11_001F6780.inc"
};

float D_L11_001F6900[] DATA_SECTION(D_L11_001F6900) = {
#include "data_inc/l11/D_L11_001F6900.inc"
};

float D_L11_001F6A80[] DATA_SECTION(D_L11_001F6A80) = {
#include "data_inc/l11/D_L11_001F6A80.inc"
};

float D_L11_001F6C00[] DATA_SECTION(D_L11_001F6C00) = {
#include "data_inc/l11/D_L11_001F6C00.inc"
};

float D_L11_001F6D80[] DATA_SECTION(D_L11_001F6D80) = {
#include "data_inc/l11/D_L11_001F6D80.inc"
};

float D_L11_001F6F00[] DATA_SECTION(D_L11_001F6F00) = {
#include "data_inc/l11/D_L11_001F6F00.inc"
};

float D_L11_001F70F0[] DATA_SECTION(D_L11_001F70F0) = {
#include "data_inc/l11/D_L11_001F70F0.inc"
};

float D_L11_001F72A0[] DATA_SECTION(D_L11_001F72A0) = {
#include "data_inc/l11/D_L11_001F72A0.inc"
};

float D_L11_001F73F0[] DATA_SECTION(D_L11_001F73F0) = {
#include "data_inc/l11/D_L11_001F73F0.inc"
};

float D_L11_001F7560[] DATA_SECTION(D_L11_001F7560) = {
#include "data_inc/l11/D_L11_001F7560.inc"
};

float D_L11_001F7710[] DATA_SECTION(D_L11_001F7710) = {
#include "data_inc/l11/D_L11_001F7710.inc"
};

float D_L11_001F7938[] DATA_SECTION(D_L11_001F7938) = {
#include "data_inc/l11/D_L11_001F7938.inc"
};

float D_L11_001F7B70[] DATA_SECTION(D_L11_001F7B70) = {
#include "data_inc/l11/D_L11_001F7B70.inc"
};

float D_L11_001F7DA8[] DATA_SECTION(D_L11_001F7DA8) = {
#include "data_inc/l11/D_L11_001F7DA8.inc"
};

float D_L11_001F7FE8[] DATA_SECTION(D_L11_001F7FE8) = {
#include "data_inc/l11/D_L11_001F7FE8.inc"
};

float D_L11_001F8228[] DATA_SECTION(D_L11_001F8228) = {
#include "data_inc/l11/D_L11_001F8228.inc"
};

float D_L11_001F8460[] DATA_SECTION(D_L11_001F8460) = {
#include "data_inc/l11/D_L11_001F8460.inc"
};

float D_L11_001F8740[] DATA_SECTION(D_L11_001F8740) = {
#include "data_inc/l11/D_L11_001F8740.inc"
};

float D_L11_001F89C8[] DATA_SECTION(D_L11_001F89C8) = {
#include "data_inc/l11/D_L11_001F89C8.inc"
};

float D_L11_001F8BB8[] DATA_SECTION(D_L11_001F8BB8) = {
#include "data_inc/l11/D_L11_001F8BB8.inc"
};

u32 D_L11_001F8DD8[] DATA_SECTION(D_L11_001F8DD8) = {
#include "data_inc/l11/D_L11_001F8DD8.inc"
};

float D_L11_001F9058[] DATA_SECTION(D_L11_001F9058) = {
#include "data_inc/l11/D_L11_001F9058.inc"
};

u32 D_L11_001F9398[] DATA_SECTION(D_L11_001F9398) = {
#include "data_inc/l11/D_L11_001F9398.inc"
};

u32 D_L11_001F9458[] DATA_SECTION(D_L11_001F9458) = {
#include "data_inc/l11/D_L11_001F9458.inc"
};

u32 D_L11_001F9518[] DATA_SECTION(D_L11_001F9518) = {
#include "data_inc/l11/D_L11_001F9518.inc"
};

u32 D_L11_001F95D8[] DATA_SECTION(D_L11_001F95D8) = {
#include "data_inc/l11/D_L11_001F95D8.inc"
};

u32 D_L11_001F9698[] DATA_SECTION(D_L11_001F9698) = {
#include "data_inc/l11/D_L11_001F9698.inc"
};

u32 D_L11_001F9758[] DATA_SECTION(D_L11_001F9758) = {
#include "data_inc/l11/D_L11_001F9758.inc"
};

u32 D_L11_001F9850[] DATA_SECTION(D_L11_001F9850) = {
#include "data_inc/l11/D_L11_001F9850.inc"
};

u32 D_L11_001F9928[] DATA_SECTION(D_L11_001F9928) = {
#include "data_inc/l11/D_L11_001F9928.inc"
};

u32 D_L11_001F99D0[] DATA_SECTION(D_L11_001F99D0) = {
#include "data_inc/l11/D_L11_001F99D0.inc"
};

u32 D_L11_001F9A88[] DATA_SECTION(D_L11_001F9A88) = {
#include "data_inc/l11/D_L11_001F9A88.inc"
};

u32 D_L11_001F9B60[] DATA_SECTION(D_L11_001F9B60) = {
#include "data_inc/l11/D_L11_001F9B60.inc"
};

int green_pool_half_gray_rgba_tables[] DATA_SECTION(D_L11_001F9D08) = {
#include "data_inc/l11/D_L11_001F9D08.inc"
};

int green_pool_quarter_gray_vertex_counts[] DATA_SECTION(D_L11_001F9D38) = {
#include "data_inc/l11/D_L11_001F9D38.inc"
};

float D_L11_001F9DE0[] DATA_SECTION(D_L11_001F9DE0) = {
#include "data_inc/l11/D_L11_001F9DE0.inc"
};

float D_L11_001FA2D0[] DATA_SECTION(D_L11_001FA2D0) = {
#include "data_inc/l11/D_L11_001FA2D0.inc"
};

float D_L11_001FA3B8[] DATA_SECTION(D_L11_001FA3B8) = {
#include "data_inc/l11/D_L11_001FA3B8.inc"
};

float D_L11_001FAA28[] DATA_SECTION(D_L11_001FAA28) = {
#include "data_inc/l11/D_L11_001FAA28.inc"
};

float D_L11_001FAA58[] DATA_SECTION(D_L11_001FAA58) = {
#include "data_inc/l11/D_L11_001FAA58.inc"
};

float D_L11_001FB148[] DATA_SECTION(D_L11_001FB148) = {
#include "data_inc/l11/D_L11_001FB148.inc"
};

float D_L11_001FB218[] DATA_SECTION(D_L11_001FB218) = {
#include "data_inc/l11/D_L11_001FB218.inc"
};

float D_L11_001FB908[] DATA_SECTION(D_L11_001FB908) = {
#include "data_inc/l11/D_L11_001FB908.inc"
};

float D_L11_001FBC70[] DATA_SECTION(D_L11_001FBC70) = {
#include "data_inc/l11/D_L11_001FBC70.inc"
};

float D_L11_001FBFC0[] DATA_SECTION(D_L11_001FBFC0) = {
#include "data_inc/l11/D_L11_001FBFC0.inc"
};

float D_L11_001FC060[] DATA_SECTION(D_L11_001FC060) = {
#include "data_inc/l11/D_L11_001FC060.inc"
};

float D_L11_001FC4B0[] DATA_SECTION(D_L11_001FC4B0) = {
#include "data_inc/l11/D_L11_001FC4B0.inc"
};

float D_L11_001FC4D0[] DATA_SECTION(D_L11_001FC4D0) = {
#include "data_inc/l11/D_L11_001FC4D0.inc"
};

float D_L11_001FC970[] DATA_SECTION(D_L11_001FC970) = {
#include "data_inc/l11/D_L11_001FC970.inc"
};

float D_L11_001FCA00[] DATA_SECTION(D_L11_001FCA00) = {
#include "data_inc/l11/D_L11_001FCA00.inc"
};

float D_L11_001FCEA0[] DATA_SECTION(D_L11_001FCEA0) = {
#include "data_inc/l11/D_L11_001FCEA0.inc"
};

float D_L11_001FD0E0[] DATA_SECTION(D_L11_001FD0E0) = {
#include "data_inc/l11/D_L11_001FD0E0.inc"
};

float D_L11_001FD5D0[] DATA_SECTION(D_L11_001FD5D0) = {
#include "data_inc/l11/D_L11_001FD5D0.inc"
};

u32 D_L11_001FD6B8[] DATA_SECTION(D_L11_001FD6B8) = {
#include "data_inc/l11/D_L11_001FD6B8.inc"
};

float D_L11_001FDD28[] DATA_SECTION(D_L11_001FDD28) = {
#include "data_inc/l11/D_L11_001FDD28.inc"
};

float D_L11_001FDD58[] DATA_SECTION(D_L11_001FDD58) = {
#include "data_inc/l11/D_L11_001FDD58.inc"
};

float D_L11_001FE448[] DATA_SECTION(D_L11_001FE448) = {
#include "data_inc/l11/D_L11_001FE448.inc"
};

u32 D_L11_001FE518[] DATA_SECTION(D_L11_001FE518) = {
#include "data_inc/l11/D_L11_001FE518.inc"
};

float D_L11_001FEC08[] DATA_SECTION(D_L11_001FEC08) = {
#include "data_inc/l11/D_L11_001FEC08.inc"
};

u32 D_L11_001FEF68[] DATA_SECTION(D_L11_001FEF68) = {
#include "data_inc/l11/D_L11_001FEF68.inc"
};

u32 D_L11_001FF110[] DATA_SECTION(D_L11_001FF110) = {
#include "data_inc/l11/D_L11_001FF110.inc"
};

u32 D_L11_001FF160[] DATA_SECTION(D_L11_001FF160) = {
#include "data_inc/l11/D_L11_001FF160.inc"
};

u32 D_L11_001FF388[] DATA_SECTION(D_L11_001FF388) = {
#include "data_inc/l11/D_L11_001FF388.inc"
};

u32 D_L11_001FF5D8[] DATA_SECTION(D_L11_001FF5D8) = {
#include "data_inc/l11/D_L11_001FF5D8.inc"
};

u32 D_L11_001FF620[] DATA_SECTION(D_L11_001FF620) = {
#include "data_inc/l11/D_L11_001FF620.inc"
};

u32 D_L11_001FF870[] DATA_SECTION(D_L11_001FF870) = {
#include "data_inc/l11/D_L11_001FF870.inc"
};

int green_pool_quarter_gray_rgba_tables[] DATA_SECTION(D_L11_001FF9F0) = {
#include "data_inc/l11/D_L11_001FF9F0.inc"
};

u32 green_pool_uv_scroll[2] DATA_SECTION(D_L11_001FFA10) = {0};

int green_pool_sine_output_pair[6] DATA_SECTION(D_L11_001FFA18) = {0};

int green_pool_scrolled_uvs[372] DATA_SECTION(D_L11_001FFA30) = {0};

u8 D_L11_00200000 DATA_SECTION(D_L11_00200000) = 0;

u8 D_L11_00200001[2] DATA_SECTION(D_L11_00200001) = {0};

u8 D_L11_00200003[13] DATA_SECTION(D_L11_00200003) = {0};

u8 D_L11_00200010[3] DATA_SECTION(D_L11_00200010) = {0};

u8 D_L11_00200013[3] DATA_SECTION(D_L11_00200013) = {0};

u8 D_L11_00200016[5] DATA_SECTION(D_L11_00200016) = {0};

u8 D_L11_0020001B[2] DATA_SECTION(D_L11_0020001B) = {0};

u8 D_L11_0020001D DATA_SECTION(D_L11_0020001D) = 0;

u16 D_L11_0020001E DATA_SECTION(D_L11_0020001E) = 0;

u8 D_L11_00200020 DATA_SECTION(D_L11_00200020) = 0;

u8 D_L11_00200021[8] DATA_SECTION(D_L11_00200021) = {0};

u8 D_L11_00200029[215] DATA_SECTION(D_L11_00200029) = {0};

float D_L11_00200100[] DATA_SECTION(D_L11_00200100) = {
#include "data_inc/l11/D_L11_00200100.inc"
};

int green_falls_texture_2a_batch_vertex_counts[] DATA_SECTION(D_L11_002009E8) = {
#include "data_inc/l11/D_L11_002009E8.inc"
};

float D_L11_00200AA0[] DATA_SECTION(D_L11_00200AA0) = {
#include "data_inc/l11/D_L11_00200AA0.inc"
};

float D_L11_00201190[] DATA_SECTION(D_L11_00201190) = {
#include "data_inc/l11/D_L11_00201190.inc"
};

float D_L11_00201800[] DATA_SECTION(D_L11_00201800) = {
#include "data_inc/l11/D_L11_00201800.inc"
};

float D_L11_00201CD8[] DATA_SECTION(D_L11_00201CD8) = {
#include "data_inc/l11/D_L11_00201CD8.inc"
};

u8 D_L11_00201D08[] DATA_SECTION(D_L11_00201D08) = {
#include "data_inc/l11/D_L11_00201D08.inc"
};

u8 D_L11_0020207F DATA_SECTION(D_L11_0020207F) =
#include "data_inc/l11/D_L11_0020207F.inc"
    ;

float D_L11_00202080[] DATA_SECTION(D_L11_00202080) = {
#include "data_inc/l11/D_L11_00202080.inc"
};

float D_L11_002020D8[] DATA_SECTION(D_L11_002020D8) = {
#include "data_inc/l11/D_L11_002020D8.inc"
};

float D_L11_00202690[] DATA_SECTION(D_L11_00202690) = {
#include "data_inc/l11/D_L11_00202690.inc"
};

float D_L11_00202AC8[] DATA_SECTION(D_L11_00202AC8) = {
#include "data_inc/l11/D_L11_00202AC8.inc"
};

float D_L11_00202F88[] DATA_SECTION(D_L11_00202F88) = {
#include "data_inc/l11/D_L11_00202F88.inc"
};

float D_L11_00203020[] DATA_SECTION(D_L11_00203020) = {
#include "data_inc/l11/D_L11_00203020.inc"
};

float D_L11_002034C0[] DATA_SECTION(D_L11_002034C0) = {
#include "data_inc/l11/D_L11_002034C0.inc"
};

float D_L11_00203910[] DATA_SECTION(D_L11_00203910) = {
#include "data_inc/l11/D_L11_00203910.inc"
};

float D_L11_00203C50[] DATA_SECTION(D_L11_00203C50) = {
#include "data_inc/l11/D_L11_00203C50.inc"
};

float D_L11_00203C70[] DATA_SECTION(D_L11_00203C70) = {
#include "data_inc/l11/D_L11_00203C70.inc"
};

float D_L11_00203F00[] DATA_SECTION(D_L11_00203F00) = {
#include "data_inc/l11/D_L11_00203F00.inc"
};

float D_L11_002042D0[] DATA_SECTION(D_L11_002042D0) = {
#include "data_inc/l11/D_L11_002042D0.inc"
};

float D_L11_002045A0[] DATA_SECTION(D_L11_002045A0) = {
#include "data_inc/l11/D_L11_002045A0.inc"
};

float D_L11_002048D0[] DATA_SECTION(D_L11_002048D0) = {
#include "data_inc/l11/D_L11_002048D0.inc"
};

float D_L11_00204930[] DATA_SECTION(D_L11_00204930) = {
#include "data_inc/l11/D_L11_00204930.inc"
};

float D_L11_00205020[] DATA_SECTION(D_L11_00205020) = {
#include "data_inc/l11/D_L11_00205020.inc"
};

float D_L11_00205690[] DATA_SECTION(D_L11_00205690) = {
#include "data_inc/l11/D_L11_00205690.inc"
};

float D_L11_002058B0[] DATA_SECTION(D_L11_002058B0) = {
#include "data_inc/l11/D_L11_002058B0.inc"
};

float D_L11_00205B68[] DATA_SECTION(D_L11_00205B68) = {
#include "data_inc/l11/D_L11_00205B68.inc"
};

float D_L11_00205B98[] DATA_SECTION(D_L11_00205B98) = {
#include "data_inc/l11/D_L11_00205B98.inc"
};

u32 D_L11_00205F68[] DATA_SECTION(D_L11_00205F68) = {
#include "data_inc/l11/D_L11_00205F68.inc"
};

float D_L11_00206520[] DATA_SECTION(D_L11_00206520) = {
#include "data_inc/l11/D_L11_00206520.inc"
};

float D_L11_00206958[] DATA_SECTION(D_L11_00206958) = {
#include "data_inc/l11/D_L11_00206958.inc"
};

float D_L11_00206E18[] DATA_SECTION(D_L11_00206E18) = {
#include "data_inc/l11/D_L11_00206E18.inc"
};

u32 D_L11_00206EA8[] DATA_SECTION(D_L11_00206EA8) = {
#include "data_inc/l11/D_L11_00206EA8.inc"
};

u32 D_L11_002070F8[] DATA_SECTION(D_L11_002070F8) = {
#include "data_inc/l11/D_L11_002070F8.inc"
};

u32 D_L11_00207320[] DATA_SECTION(D_L11_00207320) = {
#include "data_inc/l11/D_L11_00207320.inc"
};

u32 D_L11_002074C0[] DATA_SECTION(D_L11_002074C0) = {
#include "data_inc/l11/D_L11_002074C0.inc"
};

u32 D_L11_00207608[] DATA_SECTION(D_L11_00207608) = {
#include "data_inc/l11/D_L11_00207608.inc"
};

u32 D_L11_002077F0[] DATA_SECTION(D_L11_002077F0) = {
#include "data_inc/l11/D_L11_002077F0.inc"
};

u32 D_L11_00207958[] DATA_SECTION(D_L11_00207958) = {
#include "data_inc/l11/D_L11_00207958.inc"
};

u32 D_L11_00207AF0[] DATA_SECTION(D_L11_00207AF0) = {
#include "data_inc/l11/D_L11_00207AF0.inc"
};

int green_falls_texture_2a_batch_position_tables[] DATA_SECTION(D_L11_00207B20) = {
#include "data_inc/l11/D_L11_00207B20.inc"
};

int green_falls_texture_2a_batch_uv_tables[] DATA_SECTION(D_L11_00207B48) = {
#include "data_inc/l11/D_L11_00207B48.inc"
};

int green_falls_texture_2a_batch_color_tables[] DATA_SECTION(D_L11_00207B98) = {
#include "data_inc/l11/D_L11_00207B98.inc"
};

int green_falls_batch_vertex_counts[] DATA_SECTION(D_L11_00207BC0) = {
#include "data_inc/l11/D_L11_00207BC0.inc"
};

float D_L11_00207D20[] DATA_SECTION(D_L11_00207D20) = {
#include "data_inc/l11/D_L11_00207D20.inc"
};

float D_L11_00208080[] DATA_SECTION(D_L11_00208080) = {
#include "data_inc/l11/D_L11_00208080.inc"
};

float D_L11_00208410[] DATA_SECTION(D_L11_00208410) = {
#include "data_inc/l11/D_L11_00208410.inc"
};

float D_L11_00208B00[] DATA_SECTION(D_L11_00208B00) = {
#include "data_inc/l11/D_L11_00208B00.inc"
};

float D_L11_00208BB8[] DATA_SECTION(D_L11_00208BB8) = {
#include "data_inc/l11/D_L11_00208BB8.inc"
};

float D_L11_00208D00[] DATA_SECTION(D_L11_00208D00) = {
#include "data_inc/l11/D_L11_00208D00.inc"
};

float D_L11_002092B8[] DATA_SECTION(D_L11_002092B8) = {
#include "data_inc/l11/D_L11_002092B8.inc"
};

float D_L11_00209988[] DATA_SECTION(D_L11_00209988) = {
#include "data_inc/l11/D_L11_00209988.inc"
};

float D_L11_0020A078[] DATA_SECTION(D_L11_0020A078) = {
#include "data_inc/l11/D_L11_0020A078.inc"
};

float D_L11_0020A768[] DATA_SECTION(D_L11_0020A768) = {
#include "data_inc/l11/D_L11_0020A768.inc"
};

float D_L11_0020AA90[] DATA_SECTION(D_L11_0020AA90) = {
#include "data_inc/l11/D_L11_0020AA90.inc"
};

float D_L11_0020AB30[] DATA_SECTION(D_L11_0020AB30) = {
#include "data_inc/l11/D_L11_0020AB30.inc"
};

float D_L11_0020AC18[] DATA_SECTION(D_L11_0020AC18) = {
#include "data_inc/l11/D_L11_0020AC18.inc"
};

float D_L11_0020AD60[] DATA_SECTION(D_L11_0020AD60) = {
#include "data_inc/l11/D_L11_0020AD60.inc"
};

float D_L11_0020B450[] DATA_SECTION(D_L11_0020B450) = {
#include "data_inc/l11/D_L11_0020B450.inc"
};

float D_L11_0020BB40[] DATA_SECTION(D_L11_0020BB40) = {
#include "data_inc/l11/D_L11_0020BB40.inc"
};

float D_L11_0020BEF8[] DATA_SECTION(D_L11_0020BEF8) = {
#include "data_inc/l11/D_L11_0020BEF8.inc"
};

float D_L11_0020C0E8[] DATA_SECTION(D_L11_0020C0E8) = {
#include "data_inc/l11/D_L11_0020C0E8.inc"
};

float D_L11_0020C4B0[] DATA_SECTION(D_L11_0020C4B0) = {
#include "data_inc/l11/D_L11_0020C4B0.inc"
};

float D_L11_0020C950[] DATA_SECTION(D_L11_0020C950) = {
#include "data_inc/l11/D_L11_0020C950.inc"
};

float D_L11_0020CDF0[] DATA_SECTION(D_L11_0020CDF0) = {
#include "data_inc/l11/D_L11_0020CDF0.inc"
};

float D_L11_0020CE70[] DATA_SECTION(D_L11_0020CE70) = {
#include "data_inc/l11/D_L11_0020CE70.inc"
};

float D_L11_0020CF50[] DATA_SECTION(D_L11_0020CF50) = {
#include "data_inc/l11/D_L11_0020CF50.inc"
};

float D_L11_0020D320[] DATA_SECTION(D_L11_0020D320) = {
#include "data_inc/l11/D_L11_0020D320.inc"
};

float D_L11_0020D7B0[] DATA_SECTION(D_L11_0020D7B0) = {
#include "data_inc/l11/D_L11_0020D7B0.inc"
};

float D_L11_0020DC50[] DATA_SECTION(D_L11_0020DC50) = {
#include "data_inc/l11/D_L11_0020DC50.inc"
};

float D_L11_0020E0F0[] DATA_SECTION(D_L11_0020E0F0) = {
#include "data_inc/l11/D_L11_0020E0F0.inc"
};

float D_L11_0020E310[] DATA_SECTION(D_L11_0020E310) = {
#include "data_inc/l11/D_L11_0020E310.inc"
};

float D_L11_0020E380[] DATA_SECTION(D_L11_0020E380) = {
#include "data_inc/l11/D_L11_0020E380.inc"
};

float D_L11_0020E420[] DATA_SECTION(D_L11_0020E420) = {
#include "data_inc/l11/D_L11_0020E420.inc"
};

float D_L11_0020E500[] DATA_SECTION(D_L11_0020E500) = {
#include "data_inc/l11/D_L11_0020E500.inc"
};

float D_L11_0020E9A0[] DATA_SECTION(D_L11_0020E9A0) = {
#include "data_inc/l11/D_L11_0020E9A0.inc"
};

float D_L11_0020EE40[] DATA_SECTION(D_L11_0020EE40) = {
#include "data_inc/l11/D_L11_0020EE40.inc"
};

float D_L11_0020F0C0[] DATA_SECTION(D_L11_0020F0C0) = {
#include "data_inc/l11/D_L11_0020F0C0.inc"
};

float D_L11_0020F210[] DATA_SECTION(D_L11_0020F210) = {
#include "data_inc/l11/D_L11_0020F210.inc"
};

u32 D_L11_0020F490[] DATA_SECTION(D_L11_0020F490) = {
#include "data_inc/l11/D_L11_0020F490.inc"
};

u32 D_L11_0020FB80[] DATA_SECTION(D_L11_0020FB80) = {
#include "data_inc/l11/D_L11_0020FB80.inc"
};

float D_L11_0020FF20[] DATA_SECTION(D_L11_0020FF20) = {
#include "data_inc/l11/D_L11_0020FF20.inc"
};

float D_L11_0020FFB0[] DATA_SECTION(D_L11_0020FFB0) = {
#include "data_inc/l11/D_L11_0020FFB0.inc"
};

float D_L11_0020FFD0[] DATA_SECTION(D_L11_0020FFD0) = {
#include "data_inc/l11/D_L11_0020FFD0.inc"
};

float D_L11_0020FFF0[] DATA_SECTION(D_L11_0020FFF0) = {
#include "data_inc/l11/D_L11_0020FFF0.inc"
};

u16 D_L11_00210000[] DATA_SECTION(D_L11_00210000) = {
#include "data_inc/l11/D_L11_00210000.inc"
};

u8 D_L11_00210012[] DATA_SECTION(D_L11_00210012) = {
#include "data_inc/l11/D_L11_00210012.inc"
};

u8 D_L11_00210019[] DATA_SECTION(D_L11_00210019) = {
#include "data_inc/l11/D_L11_00210019.inc"
};

u16 D_L11_0021001C DATA_SECTION(D_L11_0021001C) =
#include "data_inc/l11/D_L11_0021001C.inc"
    ;

u8 D_L11_0021001E[] DATA_SECTION(D_L11_0021001E) = {
#include "data_inc/l11/D_L11_0021001E.inc"
};

u8 D_L11_00210021[] DATA_SECTION(D_L11_00210021) = {
#include "data_inc/l11/D_L11_00210021.inc"
};

u8 D_L11_00210023[] DATA_SECTION(D_L11_00210023) = {
#include "data_inc/l11/D_L11_00210023.inc"
};

u32 D_L11_00210270[] DATA_SECTION(D_L11_00210270) = {
#include "data_inc/l11/D_L11_00210270.inc"
};

float D_L11_00210328[] DATA_SECTION(D_L11_00210328) = {
#include "data_inc/l11/D_L11_00210328.inc"
};

float D_L11_00210470[] DATA_SECTION(D_L11_00210470) = {
#include "data_inc/l11/D_L11_00210470.inc"
};

float D_L11_00210A28[] DATA_SECTION(D_L11_00210A28) = {
#include "data_inc/l11/D_L11_00210A28.inc"
};

float D_L11_002110F8[] DATA_SECTION(D_L11_002110F8) = {
#include "data_inc/l11/D_L11_002110F8.inc"
};

float D_L11_002117E8[] DATA_SECTION(D_L11_002117E8) = {
#include "data_inc/l11/D_L11_002117E8.inc"
};

float D_L11_00211ED8[] DATA_SECTION(D_L11_00211ED8) = {
#include "data_inc/l11/D_L11_00211ED8.inc"
};

float D_L11_00212200[] DATA_SECTION(D_L11_00212200) = {
#include "data_inc/l11/D_L11_00212200.inc"
};

float D_L11_002122A0[] DATA_SECTION(D_L11_002122A0) = {
#include "data_inc/l11/D_L11_002122A0.inc"
};

float D_L11_00212388[] DATA_SECTION(D_L11_00212388) = {
#include "data_inc/l11/D_L11_00212388.inc"
};

u32 D_L11_002124D0[] DATA_SECTION(D_L11_002124D0) = {
#include "data_inc/l11/D_L11_002124D0.inc"
};

u32 D_L11_00212BC0[] DATA_SECTION(D_L11_00212BC0) = {
#include "data_inc/l11/D_L11_00212BC0.inc"
};

u32 D_L11_002132B0[] DATA_SECTION(D_L11_002132B0) = {
#include "data_inc/l11/D_L11_002132B0.inc"
};

float D_L11_00213668[] DATA_SECTION(D_L11_00213668) = {
#include "data_inc/l11/D_L11_00213668.inc"
};

u32 D_L11_00213858[] DATA_SECTION(D_L11_00213858) = {
#include "data_inc/l11/D_L11_00213858.inc"
};

u32 D_L11_00213C18[] DATA_SECTION(D_L11_00213C18) = {
#include "data_inc/l11/D_L11_00213C18.inc"
};

u32 D_L11_00213E68[] DATA_SECTION(D_L11_00213E68) = {
#include "data_inc/l11/D_L11_00213E68.inc"
};

u32 D_L11_002140B8[] DATA_SECTION(D_L11_002140B8) = {
#include "data_inc/l11/D_L11_002140B8.inc"
};

u32 D_L11_002140F8[] DATA_SECTION(D_L11_002140F8) = {
#include "data_inc/l11/D_L11_002140F8.inc"
};

u32 D_L11_00214168[] DATA_SECTION(D_L11_00214168) = {
#include "data_inc/l11/D_L11_00214168.inc"
};

u32 D_L11_00214350[] DATA_SECTION(D_L11_00214350) = {
#include "data_inc/l11/D_L11_00214350.inc"
};

u32 D_L11_00214598[] DATA_SECTION(D_L11_00214598) = {
#include "data_inc/l11/D_L11_00214598.inc"
};

u32 D_L11_002147E8[] DATA_SECTION(D_L11_002147E8) = {
#include "data_inc/l11/D_L11_002147E8.inc"
};

u32 D_L11_00214A38[] DATA_SECTION(D_L11_00214A38) = {
#include "data_inc/l11/D_L11_00214A38.inc"
};

u32 D_L11_00214B48[] DATA_SECTION(D_L11_00214B48) = {
#include "data_inc/l11/D_L11_00214B48.inc"
};

u32 D_L11_00214B80[] DATA_SECTION(D_L11_00214B80) = {
#include "data_inc/l11/D_L11_00214B80.inc"
};

u32 D_L11_00214BD0[] DATA_SECTION(D_L11_00214BD0) = {
#include "data_inc/l11/D_L11_00214BD0.inc"
};

u32 D_L11_00214C40[] DATA_SECTION(D_L11_00214C40) = {
#include "data_inc/l11/D_L11_00214C40.inc"
};

u32 D_L11_00214E90[] DATA_SECTION(D_L11_00214E90) = {
#include "data_inc/l11/D_L11_00214E90.inc"
};

u32 D_L11_002150E0[] DATA_SECTION(D_L11_002150E0) = {
#include "data_inc/l11/D_L11_002150E0.inc"
};

u32 D_L11_00215220[] DATA_SECTION(D_L11_00215220) = {
#include "data_inc/l11/D_L11_00215220.inc"
};

u32 D_L11_002152C8[] DATA_SECTION(D_L11_002152C8) = {
#include "data_inc/l11/D_L11_002152C8.inc"
};

int green_falls_batch_position_tables[] DATA_SECTION(D_L11_00215408) = {
#include "data_inc/l11/D_L11_00215408.inc"
};

int green_falls_batch_uv_tables[] DATA_SECTION(D_L11_00215450) = {
#include "data_inc/l11/D_L11_00215450.inc"
};

int green_falls_batch_color_tables[] DATA_SECTION(D_L11_002154E0) = {
#include "data_inc/l11/D_L11_002154E0.inc"
};

int green_falls_texture_2b_batch_vertex_counts[] DATA_SECTION(D_L11_00215528) = {
#include "data_inc/l11/D_L11_00215528.inc"
};

float D_L11_00215590[] DATA_SECTION(D_L11_00215590) = {
#include "data_inc/l11/D_L11_00215590.inc"
};

float D_L11_002157B8[] DATA_SECTION(D_L11_002157B8) = {
#include "data_inc/l11/D_L11_002157B8.inc"
};

float D_L11_00215948[] DATA_SECTION(D_L11_00215948) = {
#include "data_inc/l11/D_L11_00215948.inc"
};

float D_L11_00215DE0[] DATA_SECTION(D_L11_00215DE0) = {
#include "data_inc/l11/D_L11_00215DE0.inc"
};

float D_L11_00215FF0[] DATA_SECTION(D_L11_00215FF0) = {
#include "data_inc/l11/D_L11_00215FF0.inc"
};

float D_L11_002161A0[] DATA_SECTION(D_L11_002161A0) = {
#include "data_inc/l11/D_L11_002161A0.inc"
};

float D_L11_00216310[] DATA_SECTION(D_L11_00216310) = {
#include "data_inc/l11/D_L11_00216310.inc"
};

float D_L11_00216420[] DATA_SECTION(D_L11_00216420) = {
#include "data_inc/l11/D_L11_00216420.inc"
};

float D_L11_00216730[] DATA_SECTION(D_L11_00216730) = {
#include "data_inc/l11/D_L11_00216730.inc"
};

float D_L11_00216890[] DATA_SECTION(D_L11_00216890) = {
#include "data_inc/l11/D_L11_00216890.inc"
};

u32 D_L11_002169A8[] DATA_SECTION(D_L11_002169A8) = {
#include "data_inc/l11/D_L11_002169A8.inc"
};

float D_L11_00216BD0[] DATA_SECTION(D_L11_00216BD0) = {
#include "data_inc/l11/D_L11_00216BD0.inc"
};

float D_L11_00216D60[] DATA_SECTION(D_L11_00216D60) = {
#include "data_inc/l11/D_L11_00216D60.inc"
};

float D_L11_002171F8[] DATA_SECTION(D_L11_002171F8) = {
#include "data_inc/l11/D_L11_002171F8.inc"
};

float D_L11_00217408[] DATA_SECTION(D_L11_00217408) = {
#include "data_inc/l11/D_L11_00217408.inc"
};

u32 D_L11_002175B0[] DATA_SECTION(D_L11_002175B0) = {
#include "data_inc/l11/D_L11_002175B0.inc"
};

u32 D_L11_00217668[] DATA_SECTION(D_L11_00217668) = {
#include "data_inc/l11/D_L11_00217668.inc"
};

u32 D_L11_002176F0[] DATA_SECTION(D_L11_002176F0) = {
#include "data_inc/l11/D_L11_002176F0.inc"
};

u32 D_L11_00217878[] DATA_SECTION(D_L11_00217878) = {
#include "data_inc/l11/D_L11_00217878.inc"
};

u32 D_L11_00217928[] DATA_SECTION(D_L11_00217928) = {
#include "data_inc/l11/D_L11_00217928.inc"
};

int green_falls_texture_2b_batch_position_tables[] DATA_SECTION(D_L11_002179B8) = {
#include "data_inc/l11/D_L11_002179B8.inc"
};

int green_falls_texture_2b_batch_uv_tables[] DATA_SECTION(D_L11_002179D0) = {
#include "data_inc/l11/D_L11_002179D0.inc"
};

int green_falls_texture_2b_batch_color_tables[] DATA_SECTION(D_L11_00217A00) = {
#include "data_inc/l11/D_L11_00217A00.inc"
};

IntPair green_falls_uv_offsets DATA_SECTION(D_L11_00217A18) = {0};

int green_falls_sine_output_pair[4] DATA_SECTION(D_L11_00217A20) = {0};

u32 green_falls_scrolled_uvs[] DATA_SECTION(D_L11_00217A30) = {
#include "data_inc/l11/D_L11_00217A30.inc"
};

u32 D_L11_0021946C DATA_SECTION(D_L11_0021946C) = 0;

u32 D_L11_0021967C DATA_SECTION(D_L11_0021967C) = 0;

u32 D_L11_002196C4[] DATA_SECTION(D_L11_002196C4) = {
#include "data_inc/l11/D_L11_002196C4.inc"
};

u32 D_L11_0021994C[] DATA_SECTION(D_L11_0021994C) = {
#include "data_inc/l11/D_L11_0021994C.inc"
};

char D_L11_00219FB0[24] DATA_SECTION(D_L11_00219FB0) =
#include "data_inc/l11/D_L11_00219FB0.inc"
    ;

char D_L11_00219FC8[24] DATA_SECTION(D_L11_00219FC8) =
#include "data_inc/l11/D_L11_00219FC8.inc"
    ;

char D_L11_00219FE0[24] DATA_SECTION(D_L11_00219FE0) =
#include "data_inc/l11/D_L11_00219FE0.inc"
    ;

char D_L11_00219FF8[24] DATA_SECTION(D_L11_00219FF8) =
#include "data_inc/l11/D_L11_00219FF8.inc"
    ;

char D_L11_0021A010[24] DATA_SECTION(D_L11_0021A010) =
#include "data_inc/l11/D_L11_0021A010.inc"
    ;

char D_L11_0021A028[24] DATA_SECTION(D_L11_0021A028) =
#include "data_inc/l11/D_L11_0021A028.inc"
    ;

char D_L11_0021A040[24] DATA_SECTION(D_L11_0021A040) =
#include "data_inc/l11/D_L11_0021A040.inc"
    ;

char D_L11_0021A058[24] DATA_SECTION(D_L11_0021A058) =
#include "data_inc/l11/D_L11_0021A058.inc"
    ;

char D_L11_0021A070[24] DATA_SECTION(D_L11_0021A070) =
#include "data_inc/l11/D_L11_0021A070.inc"
    ;

char D_L11_0021A088[32] DATA_SECTION(D_L11_0021A088) =
#include "data_inc/l11/D_L11_0021A088.inc"
    ;

u32 D_L11_0021A0A8[] DATA_SECTION(D_L11_0021A0A8) = {
#include "data_inc/l11/D_L11_0021A0A8.inc"
};

u32 raritanium_acquired_text[] DATA_SECTION(D_L11_0021ABF0) = {
#include "data_inc/l11/D_L11_0021ABF0.inc"
};

u32 D_L11_0021AD68[2] DATA_SECTION(D_L11_0021AD68) = {0};

u32 D_L11_0021AE34[] DATA_SECTION(D_L11_0021AE34) = {
#include "data_inc/l11/D_L11_0021AE34.inc"
};

u32 D_L11_0021B364[3] DATA_SECTION(D_L11_0021B364) = {0};

u32 D_L11_0021B384[] DATA_SECTION(D_L11_0021B384) = {
#include "data_inc/l11/D_L11_0021B384.inc"
};

u32 D_L11_0021B768[2] DATA_SECTION(D_L11_0021B768) = {0};

u32 D_L11_0021B784[3] DATA_SECTION(D_L11_0021B784) = {0};

u32 D_L11_0021B7A8[2] DATA_SECTION(D_L11_0021B7A8) = {0};

char pokitaru_pool_tile_overflow_msg[80] DATA_SECTION(D_L11_0021B7B0) =
#include "data_inc/l11/D_L11_0021B7B0.inc"
    ;

u32 D_L11_0021B818[2] DATA_SECTION(D_L11_0021B818) = {0};

char parachute_hit_fmt[48] DATA_SECTION(D_L11_0021B820) =
#include "data_inc/l11/D_L11_0021B820.inc"
    ;

u32 D_L11_0021B894[3] DATA_SECTION(D_L11_0021B894) = {0};

u32 D_L11_0021B8C4[3] DATA_SECTION(D_L11_0021B8C4) = {0};

char jet_fighter_missing_park_point_format[] DATA_SECTION(D_L11_0021B900) =
#include "data_inc/l11/D_L11_0021B900.inc"
    ;

char jet_fighter_missing_hero_point_format[56] DATA_SECTION(D_L11_0021B938) =
#include "data_inc/l11/D_L11_0021B938.inc"
    ;

u32 D_L11_0021B99C DATA_SECTION(D_L11_0021B99C) = 0;

u32 D_L11_0021B9F4[3] DATA_SECTION(D_L11_0021B9F4) = {0};

u32 D_L11_0021BA4C[] DATA_SECTION(D_L11_0021BA4C) = {
#include "data_inc/l11/D_L11_0021BA4C.inc"
};

u32 D_L11_0021BB0C[] DATA_SECTION(D_L11_0021BB0C) = {
#include "data_inc/l11/D_L11_0021BB0C.inc"
};
