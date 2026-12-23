/* Level 18 (Veldin (return)), its data records
   data: 0x00166A80 to 0x001F2FA0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/burst_colors.h"
#include "structs/help.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/small_records.h"
#include "structs/vector.h"
#include "structs/water_pool.h"

float D_L18_00166A80[] DATA_SECTION(D_L18_00166A80) = {
#include "data_inc/l18/D_L18_00166A80.inc"
};

u32 l18_camera[80] DATA_SECTION(D_L18_00167700) = {0};

float veldin2_camera_pos[6] DATA_SECTION(D_L18_00167840) = {0};

float veldin2_camera_yaw[126] DATA_SECTION(D_L18_00167858) = {0};

u32 veldin2_camera_matrix[96] DATA_SECTION(D_L18_00167A50) = {0};

u32 veldin2_cameras[2512] DATA_SECTION(D_L18_00167BD0) = {0};

int veldin2_camera_present_flags[] DATA_SECTION(D_L18_0016A310) = {
#include "data_inc/l18/D_L18_0016A310.inc"
};

u32 D_L18_0016AAC0[] DATA_SECTION(D_L18_0016AAC0) = {
#include "data_inc/l18/D_L18_0016AAC0.inc"
};

int veldin2_render_setup_packet_default[] DATA_SECTION(D_L18_0016D200) = {
#include "data_inc/l18/D_L18_0016D200.inc"
};

u32 veldin2_cutscene_state[12] DATA_SECTION(D_L18_0016D2E0) = {0};

int veldin2_cutscene_scene[] DATA_SECTION(D_L18_0016D310) = {
#include "data_inc/l18/D_L18_0016D310.inc"
};

u8 D_L18_00170000 DATA_SECTION(D_L18_00170000) = 0;

u8 D_L18_00170001[2] DATA_SECTION(D_L18_00170001) = {0};

u8 D_L18_00170003[4] DATA_SECTION(D_L18_00170003) = {0};

u8 D_L18_00170007[2] DATA_SECTION(D_L18_00170007) = {0};

u8 D_L18_00170009[6] DATA_SECTION(D_L18_00170009) = {0};

u8 D_L18_0017000F[3] DATA_SECTION(D_L18_0017000F) = {0};

u8 D_L18_00170012[3] DATA_SECTION(D_L18_00170012) = {0};

u8 D_L18_00170015[2] DATA_SECTION(D_L18_00170015) = {0};

u8 D_L18_00170017[2] DATA_SECTION(D_L18_00170017) = {0};

u8 D_L18_00170019[6] DATA_SECTION(D_L18_00170019) = {0};

u8 D_L18_0017001F[3] DATA_SECTION(D_L18_0017001F) = {0};

u8 D_L18_00170022[31] DATA_SECTION(D_L18_00170022) = {0};

u8 D_L18_00170041[] DATA_SECTION(D_L18_00170041) = {
#include "data_inc/l18/D_L18_00170041.inc"
};

u32 veldin2_coll_hit_moby[4138] DATA_SECTION(D_L18_001748D8) = {0};

int *veldin2_coll_sphere_moby_hits[128] DATA_SECTION(D_L18_00178980) = {0};

u32 veldin2_moby_hits[] DATA_SECTION(D_L18_00178B80) = {
#include "data_inc/l18/D_L18_00178B80.inc"
};

HelpState veldin2_help_popup_state[] DATA_SECTION(D_L18_00179E90) = {
#include "data_inc/l18/D_L18_00179E90.inc"
};

HeroIdleFidget veldin2_idle_fidgets[] DATA_SECTION(D_L18_0017A310) = {
#include "data_inc/l18/D_L18_0017A310.inc"
};

u32 veldin2_item_defs[] DATA_SECTION(D_L18_0017A540) = {
#include "data_inc/l18/D_L18_0017A540.inc"
};

u32 veldin2_hero_joint_eases[24] DATA_SECTION(D_L18_0017B100) = {0};

u32 veldin2_hero_lean_angles[] DATA_SECTION(D_L18_0017B160) = {
#include "data_inc/l18/D_L18_0017B160.inc"
};

HeroAttack veldin2_attack_records[] DATA_SECTION(D_L18_0017C6A8) = {
#include "data_inc/l18/D_L18_0017C6A8.inc"
};
DATA_ALIGNMENT(D_L18_0017C6A8, u32);

float veldin2_hero_speed_steps[] DATA_SECTION(D_L18_0017C838) = {
#include "data_inc/l18/D_L18_0017C838.inc"
};

float veldin2_hero_speed_steps_3[] DATA_SECTION(D_L18_0017C844) = {
#include "data_inc/l18/D_L18_0017C844.inc"
};

u32 veldin2_hero_run_jump_anim_ids[] DATA_SECTION(D_L18_0017C858) = {
#include "data_inc/l18/D_L18_0017C858.inc"
};

float veldin2_hero_anim_blend_curves[] DATA_SECTION(D_L18_0017C870) = {
#include "data_inc/l18/D_L18_0017C870.inc"
};

HeroVelocityKey veldin2_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L18_0017C9A0) = {
#include "data_inc/l18/D_L18_0017C9A0.inc"
};
DATA_ALIGNMENT(D_L18_0017C9A0, u32);

HeroVelocityKey veldin2_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L18_0017C9E0) = {
#include "data_inc/l18/D_L18_0017C9E0.inc"
};

u32 veldin2_hero_swim_speed_by_frame[] DATA_SECTION(D_L18_0017CA40) = {
#include "data_inc/l18/D_L18_0017CA40.inc"
};

u32 veldin2_big_head_manipulator[] DATA_SECTION(D_L18_0017CEC0) = {
#include "data_inc/l18/D_L18_0017CEC0.inc"
};

HudRingSlot D_L18_0017E540[] DATA_SECTION(D_L18_0017E540) = {
#include "data_inc/l18/D_L18_0017E540.inc"
};

u32 D_L18_0017E620[] DATA_SECTION(D_L18_0017E620) = {
#include "data_inc/l18/D_L18_0017E620.inc"
};

int veldin2_hud_skip_update[] DATA_SECTION(D_L18_0017EF88) = {
#include "data_inc/l18/D_L18_0017EF88.inc"
};

u8 D_L18_00180000[5] DATA_SECTION(D_L18_00180000) = {0};

u8 D_L18_00180005[2] DATA_SECTION(D_L18_00180005) = {0};

u8 D_L18_00180007 DATA_SECTION(D_L18_00180007) = 0;

u16 D_L18_00180008[3] DATA_SECTION(D_L18_00180008) = {0};

u8 D_L18_0018000E[5] DATA_SECTION(D_L18_0018000E) = {0};

u8 D_L18_00180013 DATA_SECTION(D_L18_00180013) = 0;

u32 D_L18_00180014 DATA_SECTION(D_L18_00180014) = 0;

u16 D_L18_00180018 DATA_SECTION(D_L18_00180018) = 0;

u16 D_L18_0018001A[4] DATA_SECTION(D_L18_0018001A) = {0};

u16 D_L18_00180022[11] DATA_SECTION(D_L18_00180022) = {0};

u32 D_L18_00180038[] DATA_SECTION(D_L18_00180038) = {
#include "data_inc/l18/D_L18_00180038.inc"
};

Mission D_L18_001856C0[] DATA_SECTION(D_L18_001856C0) = {
#include "data_inc/l18/D_L18_001856C0.inc"
};

MapIcon D_L18_00185710[] DATA_SECTION(D_L18_00185710) = {
#include "data_inc/l18/D_L18_00185710.inc"
};

Mission D_L18_00185760[] DATA_SECTION(D_L18_00185760) = {
#include "data_inc/l18/D_L18_00185760.inc"
};

MapIcon D_L18_00185828[] DATA_SECTION(D_L18_00185828) = {
#include "data_inc/l18/D_L18_00185828.inc"
};

Mission D_L18_001858F0[] DATA_SECTION(D_L18_001858F0) = {
#include "data_inc/l18/D_L18_001858F0.inc"
};

MapIcon D_L18_001859E0[] DATA_SECTION(D_L18_001859E0) = {
#include "data_inc/l18/D_L18_001859E0.inc"
};

Mission D_L18_00185AF8[] DATA_SECTION(D_L18_00185AF8) = {
#include "data_inc/l18/D_L18_00185AF8.inc"
};

MapIcon D_L18_00185C60[] DATA_SECTION(D_L18_00185C60) = {
#include "data_inc/l18/D_L18_00185C60.inc"
};

Mission D_L18_00185E68[] DATA_SECTION(D_L18_00185E68) = {
#include "data_inc/l18/D_L18_00185E68.inc"
};

MapIcon D_L18_00185EE0[] DATA_SECTION(D_L18_00185EE0) = {
#include "data_inc/l18/D_L18_00185EE0.inc"
};

Mission D_L18_00185F80[] DATA_SECTION(D_L18_00185F80) = {
#include "data_inc/l18/D_L18_00185F80.inc"
};

MapIcon D_L18_00186070[] DATA_SECTION(D_L18_00186070) = {
#include "data_inc/l18/D_L18_00186070.inc"
};

Mission D_L18_00186188[] DATA_SECTION(D_L18_00186188) = {
#include "data_inc/l18/D_L18_00186188.inc"
};

MapIcon D_L18_001862C8[] DATA_SECTION(D_L18_001862C8) = {
#include "data_inc/l18/D_L18_001862C8.inc"
};

Mission D_L18_001863E0[] DATA_SECTION(D_L18_001863E0) = {
#include "data_inc/l18/D_L18_001863E0.inc"
};

MapIcon D_L18_00186480[] DATA_SECTION(D_L18_00186480) = {
#include "data_inc/l18/D_L18_00186480.inc"
};

Mission D_L18_00186520[] DATA_SECTION(D_L18_00186520) = {
#include "data_inc/l18/D_L18_00186520.inc"
};

MapIcon D_L18_00186660[] DATA_SECTION(D_L18_00186660) = {
#include "data_inc/l18/D_L18_00186660.inc"
};

Mission D_L18_001867C8[] DATA_SECTION(D_L18_001867C8) = {
#include "data_inc/l18/D_L18_001867C8.inc"
};

MapIcon D_L18_00186818[] DATA_SECTION(D_L18_00186818) = {
#include "data_inc/l18/D_L18_00186818.inc"
};

Mission D_L18_00186890[] DATA_SECTION(D_L18_00186890) = {
#include "data_inc/l18/D_L18_00186890.inc"
};

MapIcon D_L18_00186A20[] DATA_SECTION(D_L18_00186A20) = {
#include "data_inc/l18/D_L18_00186A20.inc"
};

Mission D_L18_00186B60[] DATA_SECTION(D_L18_00186B60) = {
#include "data_inc/l18/D_L18_00186B60.inc"
};

MapIcon D_L18_00186CC8[] DATA_SECTION(D_L18_00186CC8) = {
#include "data_inc/l18/D_L18_00186CC8.inc"
};

Mission D_L18_00186E58[] DATA_SECTION(D_L18_00186E58) = {
#include "data_inc/l18/D_L18_00186E58.inc"
};

MapIcon D_L18_00186F48[] DATA_SECTION(D_L18_00186F48) = {
#include "data_inc/l18/D_L18_00186F48.inc"
};

Mission D_L18_00187038[] DATA_SECTION(D_L18_00187038) = {
#include "data_inc/l18/D_L18_00187038.inc"
};

MapIcon D_L18_001870B0[] DATA_SECTION(D_L18_001870B0) = {
#include "data_inc/l18/D_L18_001870B0.inc"
};

Mission D_L18_00187150[] DATA_SECTION(D_L18_00187150) = {
#include "data_inc/l18/D_L18_00187150.inc"
};

MapIcon D_L18_00187290[] DATA_SECTION(D_L18_00187290) = {
#include "data_inc/l18/D_L18_00187290.inc"
};

Mission D_L18_001873A8[] DATA_SECTION(D_L18_001873A8) = {
#include "data_inc/l18/D_L18_001873A8.inc"
};

MapIcon D_L18_001874C0[] DATA_SECTION(D_L18_001874C0) = {
#include "data_inc/l18/D_L18_001874C0.inc"
};

Mission D_L18_001875B0[] DATA_SECTION(D_L18_001875B0) = {
#include "data_inc/l18/D_L18_001875B0.inc"
};

MapIcon D_L18_001876C8[] DATA_SECTION(D_L18_001876C8) = {
#include "data_inc/l18/D_L18_001876C8.inc"
};

Mission D_L18_00187790[] DATA_SECTION(D_L18_00187790) = {
#include "data_inc/l18/D_L18_00187790.inc"
};

MapIcon D_L18_00187808[] DATA_SECTION(D_L18_00187808) = {
#include "data_inc/l18/D_L18_00187808.inc"
};

Mission D_L18_001878A8[] DATA_SECTION(D_L18_001878A8) = {
#include "data_inc/l18/D_L18_001878A8.inc"
};

u32 D_L18_001878F8[] DATA_SECTION(D_L18_001878F8) = {
#include "data_inc/l18/D_L18_001878F8.inc"
};

u16 D_L18_00190000 DATA_SECTION(D_L18_00190000) = 0;

u8 D_L18_00190002[3] DATA_SECTION(D_L18_00190002) = {0};

u8 D_L18_00190005 DATA_SECTION(D_L18_00190005) = 0;

u8 D_L18_00190006[7] DATA_SECTION(D_L18_00190006) = {0};

u8 D_L18_0019000D[7] DATA_SECTION(D_L18_0019000D) = {0};

u8 D_L18_00190014 DATA_SECTION(D_L18_00190014) = 0;

u8 D_L18_00190015[2] DATA_SECTION(D_L18_00190015) = {0};

u8 D_L18_00190017[2] DATA_SECTION(D_L18_00190017) = {0};

u8 D_L18_00190019[7] DATA_SECTION(D_L18_00190019) = {0};

u8 D_L18_00190020 DATA_SECTION(D_L18_00190020) = 0;

u8 D_L18_00190021[15] DATA_SECTION(D_L18_00190021) = {0};

u8 D_L18_00190030[9] DATA_SECTION(D_L18_00190030) = {0};

u8 D_L18_00190039[65479] DATA_SECTION(D_L18_00190039) = {0};

u16 D_L18_001A0000[3] DATA_SECTION(D_L18_001A0000) = {0};

u16 D_L18_001A0006 DATA_SECTION(D_L18_001A0006) = 0;

u8 D_L18_001A0008 DATA_SECTION(D_L18_001A0008) = 0;

u8 D_L18_001A0009[8] DATA_SECTION(D_L18_001A0009) = {0};

u8 D_L18_001A0011[9] DATA_SECTION(D_L18_001A0011) = {0};

u16 D_L18_001A001A DATA_SECTION(D_L18_001A001A) = 0;

u8 D_L18_001A001C[5] DATA_SECTION(D_L18_001A001C) = {0};

u8 D_L18_001A0021[3] DATA_SECTION(D_L18_001A0021) = {0};

u8 D_L18_001A0024 DATA_SECTION(D_L18_001A0024) = 0;

u8 D_L18_001A0025[10] DATA_SECTION(D_L18_001A0025) = {0};

u8 D_L18_001A002F[50449] DATA_SECTION(D_L18_001A002F) = {0};

u32 veldin2_moby_groups[3760] DATA_SECTION(D_L18_001AC540) = {0};

u16 D_L18_001B0000 DATA_SECTION(D_L18_001B0000) = 0;

u8 D_L18_001B0002[5] DATA_SECTION(D_L18_001B0002) = {0};

u8 D_L18_001B0007[4] DATA_SECTION(D_L18_001B0007) = {0};

u8 D_L18_001B000B[10] DATA_SECTION(D_L18_001B000B) = {0};

u8 D_L18_001B0015[4] DATA_SECTION(D_L18_001B0015) = {0};

u8 D_L18_001B0019[2] DATA_SECTION(D_L18_001B0019) = {0};

u8 D_L18_001B001B[5] DATA_SECTION(D_L18_001B001B) = {0};

u16 D_L18_001B0020[3] DATA_SECTION(D_L18_001B0020) = {0};

u16 D_L18_001B0026[] DATA_SECTION(D_L18_001B0026) = {
#include "data_inc/l18/D_L18_001B0026.inc"
};

u32 veldin2_paths[240] DATA_SECTION(D_L18_001B11B0) = {0};

u32 D_L18_001B1570[] DATA_SECTION(D_L18_001B1570) = {
#include "data_inc/l18/D_L18_001B1570.inc"
};

u32 D_L18_001B1600[] DATA_SECTION(D_L18_001B1600) = {
#include "data_inc/l18/D_L18_001B1600.inc"
};

u32 D_L18_001B1690[] DATA_SECTION(D_L18_001B1690) = {
#include "data_inc/l18/D_L18_001B1690.inc"
};

u32 D_L18_001B16E8[] DATA_SECTION(D_L18_001B16E8) = {
#include "data_inc/l18/D_L18_001B16E8.inc"
};

u32 D_L18_001B1740[] DATA_SECTION(D_L18_001B1740) = {
#include "data_inc/l18/D_L18_001B1740.inc"
};

u32 D_L18_001B1798[] DATA_SECTION(D_L18_001B1798) = {
#include "data_inc/l18/D_L18_001B1798.inc"
};

u32 D_L18_001B17F0[] DATA_SECTION(D_L18_001B17F0) = {
#include "data_inc/l18/D_L18_001B17F0.inc"
};

u32 D_L18_001B1860[] DATA_SECTION(D_L18_001B1860) = {
#include "data_inc/l18/D_L18_001B1860.inc"
};

u32 D_L18_001B18D0[] DATA_SECTION(D_L18_001B18D0) = {
#include "data_inc/l18/D_L18_001B18D0.inc"
};

u32 D_L18_001B1960[] DATA_SECTION(D_L18_001B1960) = {
#include "data_inc/l18/D_L18_001B1960.inc"
};

u32 D_L18_001B1A08[] DATA_SECTION(D_L18_001B1A08) = {
#include "data_inc/l18/D_L18_001B1A08.inc"
};

u32 D_L18_001B1A98[] DATA_SECTION(D_L18_001B1A98) = {
#include "data_inc/l18/D_L18_001B1A98.inc"
};

u32 D_L18_001B1AF0[] DATA_SECTION(D_L18_001B1AF0) = {
#include "data_inc/l18/D_L18_001B1AF0.inc"
};

u32 D_L18_001B1B60[] DATA_SECTION(D_L18_001B1B60) = {
#include "data_inc/l18/D_L18_001B1B60.inc"
};

u32 D_L18_001B1BF0[] DATA_SECTION(D_L18_001B1BF0) = {
#include "data_inc/l18/D_L18_001B1BF0.inc"
};

u32 D_L18_001B1C80[] DATA_SECTION(D_L18_001B1C80) = {
#include "data_inc/l18/D_L18_001B1C80.inc"
};

u32 D_L18_001B1CD8[] DATA_SECTION(D_L18_001B1CD8) = {
#include "data_inc/l18/D_L18_001B1CD8.inc"
};

u32 D_L18_001B1D30[] DATA_SECTION(D_L18_001B1D30) = {
#include "data_inc/l18/D_L18_001B1D30.inc"
};

u32 D_L18_001B1D88[] DATA_SECTION(D_L18_001B1D88) = {
#include "data_inc/l18/D_L18_001B1D88.inc"
};

u32 D_L18_001B1DE0[] DATA_SECTION(D_L18_001B1DE0) = {
#include "data_inc/l18/D_L18_001B1DE0.inc"
};

u32 D_L18_001B1E00[] DATA_SECTION(D_L18_001B1E00) = {
#include "data_inc/l18/D_L18_001B1E00.inc"
};

u32 D_L18_001B1E90[] DATA_SECTION(D_L18_001B1E90) = {
#include "data_inc/l18/D_L18_001B1E90.inc"
};

u32 D_L18_001B1F20[] DATA_SECTION(D_L18_001B1F20) = {
#include "data_inc/l18/D_L18_001B1F20.inc"
};

u32 D_L18_001B1F58[] DATA_SECTION(D_L18_001B1F58) = {
#include "data_inc/l18/D_L18_001B1F58.inc"
};

u32 D_L18_001B1F78[] DATA_SECTION(D_L18_001B1F78) = {
#include "data_inc/l18/D_L18_001B1F78.inc"
};

u32 D_L18_001B2008[] DATA_SECTION(D_L18_001B2008) = {
#include "data_inc/l18/D_L18_001B2008.inc"
};

u32 D_L18_001B2060[] DATA_SECTION(D_L18_001B2060) = {
#include "data_inc/l18/D_L18_001B2060.inc"
};

u32 D_L18_001B20B8[] DATA_SECTION(D_L18_001B20B8) = {
#include "data_inc/l18/D_L18_001B20B8.inc"
};

u32 D_L18_001B2110[] DATA_SECTION(D_L18_001B2110) = {
#include "data_inc/l18/D_L18_001B2110.inc"
};

u32 D_L18_001B2168[] DATA_SECTION(D_L18_001B2168) = {
#include "data_inc/l18/D_L18_001B2168.inc"
};

u32 D_L18_001B21C0[] DATA_SECTION(D_L18_001B21C0) = {
#include "data_inc/l18/D_L18_001B21C0.inc"
};

u32 D_L18_001B2218[] DATA_SECTION(D_L18_001B2218) = {
#include "data_inc/l18/D_L18_001B2218.inc"
};

u32 D_L18_001B2270[] DATA_SECTION(D_L18_001B2270) = {
#include "data_inc/l18/D_L18_001B2270.inc"
};

u32 D_L18_001B22C8[] DATA_SECTION(D_L18_001B22C8) = {
#include "data_inc/l18/D_L18_001B22C8.inc"
};

u32 D_L18_001B2320[] DATA_SECTION(D_L18_001B2320) = {
#include "data_inc/l18/D_L18_001B2320.inc"
};

u32 veldin2_part_type23_textures[] DATA_SECTION(D_L18_001B2DDC) = {
#include "data_inc/l18/D_L18_001B2DDC.inc"
};

u32 D_L18_001B30F8[] DATA_SECTION(D_L18_001B30F8) = {
#include "data_inc/l18/D_L18_001B30F8.inc"
};

MenuTextItem D_L18_001B3178[] DATA_SECTION(D_L18_001B3178) = {
#include "data_inc/l18/D_L18_001B3178.inc"
};
DATA_ALIGNMENT(D_L18_001B3178, u32);

MenuListScreen D_L18_001B31A0 DATA_SECTION(D_L18_001B31A0) = {
#include "data_inc/l18/D_L18_001B31A0.inc"
};

char D_L18_001B31F0[24] DATA_SECTION(D_L18_001B31F0) =
#include "data_inc/l18/D_L18_001B31F0.inc"
    ;

MenuTextItem D_L18_001B3208[] DATA_SECTION(D_L18_001B3208) = {
#include "data_inc/l18/D_L18_001B3208.inc"
};

MenuListScreen D_L18_001B3238 DATA_SECTION(D_L18_001B3238) = {
#include "data_inc/l18/D_L18_001B3238.inc"
};

MenuPage D_L18_001B3288 DATA_SECTION(D_L18_001B3288) = {
#include "data_inc/l18/D_L18_001B3288.inc"
};

MenuTextItem D_L18_001B3310[] DATA_SECTION(D_L18_001B3310) = {
#include "data_inc/l18/D_L18_001B3310.inc"
};

MenuTextItem D_L18_001B3328[] DATA_SECTION(D_L18_001B3328) = {
#include "data_inc/l18/D_L18_001B3328.inc"
};

MenuTextItem D_L18_001B3340[] DATA_SECTION(D_L18_001B3340) = {
#include "data_inc/l18/D_L18_001B3340.inc"
};

MenuTextItem D_L18_001B3358[] DATA_SECTION(D_L18_001B3358) = {
#include "data_inc/l18/D_L18_001B3358.inc"
};

MenuTextItem D_L18_001B3370[] DATA_SECTION(D_L18_001B3370) = {
#include "data_inc/l18/D_L18_001B3370.inc"
};

MenuTextItem D_L18_001B3388[] DATA_SECTION(D_L18_001B3388) = {
#include "data_inc/l18/D_L18_001B3388.inc"
};

MenuTextItem D_L18_001B33A0[] DATA_SECTION(D_L18_001B33A0) = {
#include "data_inc/l18/D_L18_001B33A0.inc"
};

MenuListScreen D_L18_001B33B8 DATA_SECTION(D_L18_001B33B8) = {
#include "data_inc/l18/D_L18_001B33B8.inc"
};

MenuListScreen D_L18_001B3408 DATA_SECTION(D_L18_001B3408) = {
#include "data_inc/l18/D_L18_001B3408.inc"
};

MenuListScreen D_L18_001B3458 DATA_SECTION(D_L18_001B3458) = {
#include "data_inc/l18/D_L18_001B3458.inc"
};

MenuListScreen D_L18_001B34A8 DATA_SECTION(D_L18_001B34A8) = {
#include "data_inc/l18/D_L18_001B34A8.inc"
};

MenuListScreen D_L18_001B34F8 DATA_SECTION(D_L18_001B34F8) = {
#include "data_inc/l18/D_L18_001B34F8.inc"
};

MenuListScreen D_L18_001B3548 DATA_SECTION(D_L18_001B3548) = {
#include "data_inc/l18/D_L18_001B3548.inc"
};

MenuListScreen D_L18_001B3598 DATA_SECTION(D_L18_001B3598) = {
#include "data_inc/l18/D_L18_001B3598.inc"
};

MenuPage D_L18_001B35E8 DATA_SECTION(D_L18_001B35E8) = {
#include "data_inc/l18/D_L18_001B35E8.inc"
};

MenuLabelScreen D_L18_001B3670 DATA_SECTION(D_L18_001B3670) = {
#include "data_inc/l18/D_L18_001B3670.inc"
};

MenuLabelScreen D_L18_001B36C8 DATA_SECTION(D_L18_001B36C8) = {
#include "data_inc/l18/D_L18_001B36C8.inc"
};

MenuLabelScreen D_L18_001B3720 DATA_SECTION(D_L18_001B3720) = {
#include "data_inc/l18/D_L18_001B3720.inc"
};

MenuLabelScreen D_L18_001B3778 DATA_SECTION(D_L18_001B3778) = {
#include "data_inc/l18/D_L18_001B3778.inc"
};

MenuLabelScreen D_L18_001B37D0 DATA_SECTION(D_L18_001B37D0) = {
#include "data_inc/l18/D_L18_001B37D0.inc"
};

MenuLabelScreen D_L18_001B3828 DATA_SECTION(D_L18_001B3828) = {
#include "data_inc/l18/D_L18_001B3828.inc"
};

u32 D_L18_001B3880[] DATA_SECTION(D_L18_001B3880) = {
#include "data_inc/l18/D_L18_001B3880.inc"
};

u32 D_L18_001B38E8[] DATA_SECTION(D_L18_001B38E8) = {
#include "data_inc/l18/D_L18_001B38E8.inc"
};

u32 D_L18_001B3950[] DATA_SECTION(D_L18_001B3950) = {
#include "data_inc/l18/D_L18_001B3950.inc"
};

u32 D_L18_001B39B8[] DATA_SECTION(D_L18_001B39B8) = {
#include "data_inc/l18/D_L18_001B39B8.inc"
};

MenuGridCell D_L18_001B3A20[] DATA_SECTION(D_L18_001B3A20) = {
#include "data_inc/l18/D_L18_001B3A20.inc"
};
DATA_ALIGNMENT(D_L18_001B3A20, u32);

MenuGridCell D_L18_001B3A60[] DATA_SECTION(D_L18_001B3A60) = {
#include "data_inc/l18/D_L18_001B3A60.inc"
};
DATA_ALIGNMENT(D_L18_001B3A60, u16);

MenuGridCell D_L18_001B3A80[] DATA_SECTION(D_L18_001B3A80) = {
#include "data_inc/l18/D_L18_001B3A80.inc"
};
DATA_ALIGNMENT(D_L18_001B3A80, u16);

MenuGridCell D_L18_001B3AA0[] DATA_SECTION(D_L18_001B3AA0) = {
#include "data_inc/l18/D_L18_001B3AA0.inc"
};
DATA_ALIGNMENT(D_L18_001B3AA0, u32);

MenuPage D_L18_001B3AB8 DATA_SECTION(D_L18_001B3AB8) = {
#include "data_inc/l18/D_L18_001B3AB8.inc"
};

MenuLabelScreen D_L18_001B3B40 DATA_SECTION(D_L18_001B3B40) = {
#include "data_inc/l18/D_L18_001B3B40.inc"
};

u32 D_L18_001B3B98[] DATA_SECTION(D_L18_001B3B98) = {
#include "data_inc/l18/D_L18_001B3B98.inc"
};

u32 D_L18_001B3C58[] DATA_SECTION(D_L18_001B3C58) = {
#include "data_inc/l18/D_L18_001B3C58.inc"
};

u32 D_L18_001B3D80[] DATA_SECTION(D_L18_001B3D80) = {
#include "data_inc/l18/D_L18_001B3D80.inc"
};

u32 D_L18_001B3E40[] DATA_SECTION(D_L18_001B3E40) = {
#include "data_inc/l18/D_L18_001B3E40.inc"
};

MenuTextItem D_L18_001B3EA8[] DATA_SECTION(D_L18_001B3EA8) = {
#include "data_inc/l18/D_L18_001B3EA8.inc"
};
DATA_ALIGNMENT(D_L18_001B3EA8, u32);

MenuListScreen D_L18_001B3ED0 DATA_SECTION(D_L18_001B3ED0) = {
#include "data_inc/l18/D_L18_001B3ED0.inc"
};

MenuGridCell D_L18_001B3F20[] DATA_SECTION(D_L18_001B3F20) = {
#include "data_inc/l18/D_L18_001B3F20.inc"
};
DATA_ALIGNMENT(D_L18_001B3F20, u16);

MenuPage D_L18_001B3FB8 DATA_SECTION(D_L18_001B3FB8) = {
#include "data_inc/l18/D_L18_001B3FB8.inc"
};

MenuLabelScreen D_L18_001B4040 DATA_SECTION(D_L18_001B4040) = {
#include "data_inc/l18/D_L18_001B4040.inc"
};

u32 D_L18_001B4098[] DATA_SECTION(D_L18_001B4098) = {
#include "data_inc/l18/D_L18_001B4098.inc"
};

u32 D_L18_001B4100[] DATA_SECTION(D_L18_001B4100) = {
#include "data_inc/l18/D_L18_001B4100.inc"
};

u32 D_L18_001B4168[] DATA_SECTION(D_L18_001B4168) = {
#include "data_inc/l18/D_L18_001B4168.inc"
};

MenuPage D_L18_001B4218 DATA_SECTION(D_L18_001B4218) = {
#include "data_inc/l18/D_L18_001B4218.inc"
};

MenuLabelScreen D_L18_001B42A0 DATA_SECTION(D_L18_001B42A0) = {
#include "data_inc/l18/D_L18_001B42A0.inc"
};

MenuLabelScreen D_L18_001B42F8 DATA_SECTION(D_L18_001B42F8) = {
#include "data_inc/l18/D_L18_001B42F8.inc"
};

u32 D_L18_001B4350[] DATA_SECTION(D_L18_001B4350) = {
#include "data_inc/l18/D_L18_001B4350.inc"
};

u32 D_L18_001B43B8[] DATA_SECTION(D_L18_001B43B8) = {
#include "data_inc/l18/D_L18_001B43B8.inc"
};

u32 D_L18_001B4420[] DATA_SECTION(D_L18_001B4420) = {
#include "data_inc/l18/D_L18_001B4420.inc"
};

MenuStreamScreen D_L18_001B4500 DATA_SECTION(D_L18_001B4500) = {
#include "data_inc/l18/D_L18_001B4500.inc"
};

MenuLabelScreen D_L18_001B4568 DATA_SECTION(D_L18_001B4568) = {
#include "data_inc/l18/D_L18_001B4568.inc"
};

u32 D_L18_001B45C0[] DATA_SECTION(D_L18_001B45C0) = {
#include "data_inc/l18/D_L18_001B45C0.inc"
};

MenuLabelScreen D_L18_001B4640 DATA_SECTION(D_L18_001B4640) = {
#include "data_inc/l18/D_L18_001B4640.inc"
};

MenuPage D_L18_001B4698 DATA_SECTION(D_L18_001B4698) = {
#include "data_inc/l18/D_L18_001B4698.inc"
};

MenuStreamScreen D_L18_001B4720 DATA_SECTION(D_L18_001B4720) = {
#include "data_inc/l18/D_L18_001B4720.inc"
};

MenuLabelScreen D_L18_001B4788 DATA_SECTION(D_L18_001B4788) = {
#include "data_inc/l18/D_L18_001B4788.inc"
};

MenuTextItem D_L18_001B47E0[] DATA_SECTION(D_L18_001B47E0) = {
#include "data_inc/l18/D_L18_001B47E0.inc"
};

u32 D_L18_001B4828[] DATA_SECTION(D_L18_001B4828) = {
#include "data_inc/l18/D_L18_001B4828.inc"
};

MenuLabelScreen D_L18_001B4840 DATA_SECTION(D_L18_001B4840) = {
#include "data_inc/l18/D_L18_001B4840.inc"
};

MenuListScreen D_L18_001B4898 DATA_SECTION(D_L18_001B4898) = {
#include "data_inc/l18/D_L18_001B4898.inc"
};

MenuTextItem D_L18_001B48E8[] DATA_SECTION(D_L18_001B48E8) = {
#include "data_inc/l18/D_L18_001B48E8.inc"
};
DATA_ALIGNMENT(D_L18_001B48E8, u32);

MenuListScreen D_L18_001B4910 DATA_SECTION(D_L18_001B4910) = {
#include "data_inc/l18/D_L18_001B4910.inc"
};

MenuPage D_L18_001B4960 DATA_SECTION(D_L18_001B4960) = {
#include "data_inc/l18/D_L18_001B4960.inc"
};

MenuLabelScreen D_L18_001B49E8 DATA_SECTION(D_L18_001B49E8) = {
#include "data_inc/l18/D_L18_001B49E8.inc"
};

MenuTextItem D_L18_001B4A40[] DATA_SECTION(D_L18_001B4A40) = {
#include "data_inc/l18/D_L18_001B4A40.inc"
};
DATA_ALIGNMENT(D_L18_001B4A40, u32);

MenuListScreen D_L18_001B5158 DATA_SECTION(D_L18_001B5158) = {
#include "data_inc/l18/D_L18_001B5158.inc"
};

MenuLabelScreen D_L18_001B51A8 DATA_SECTION(D_L18_001B51A8) = {
#include "data_inc/l18/D_L18_001B51A8.inc"
};

MenuPage D_L18_001B5200 DATA_SECTION(D_L18_001B5200) = {
#include "data_inc/l18/D_L18_001B5200.inc"
};

MenuLabelScreen D_L18_001B5288 DATA_SECTION(D_L18_001B5288) = {
#include "data_inc/l18/D_L18_001B5288.inc"
};

u32 D_L18_001B52E0[] DATA_SECTION(D_L18_001B52E0) = {
#include "data_inc/l18/D_L18_001B52E0.inc"
};

MenuPage D_L18_001B5348 DATA_SECTION(D_L18_001B5348) = {
#include "data_inc/l18/D_L18_001B5348.inc"
};

MenuLabelScreen D_L18_001B53D0 DATA_SECTION(D_L18_001B53D0) = {
#include "data_inc/l18/D_L18_001B53D0.inc"
};

u32 D_L18_001B5428[] DATA_SECTION(D_L18_001B5428) = {
#include "data_inc/l18/D_L18_001B5428.inc"
};

MenuListScreen D_L18_001B5540 DATA_SECTION(D_L18_001B5540) = {
#include "data_inc/l18/D_L18_001B5540.inc"
};

MenuStreamScreen D_L18_001B5590 DATA_SECTION(D_L18_001B5590) = {
#include "data_inc/l18/D_L18_001B5590.inc"
};

MenuLabelScreen D_L18_001B55F8 DATA_SECTION(D_L18_001B55F8) = {
#include "data_inc/l18/D_L18_001B55F8.inc"
};

MenuPage D_L18_001B5650 DATA_SECTION(D_L18_001B5650) = {
#include "data_inc/l18/D_L18_001B5650.inc"
};

MenuLabelScreen D_L18_001B56D8 DATA_SECTION(D_L18_001B56D8) = {
#include "data_inc/l18/D_L18_001B56D8.inc"
};

MenuStreamScreen D_L18_001B5730 DATA_SECTION(D_L18_001B5730) = {
#include "data_inc/l18/D_L18_001B5730.inc"
};

MenuTextItem D_L18_001B5798[] DATA_SECTION(D_L18_001B5798) = {
#include "data_inc/l18/D_L18_001B5798.inc"
};

MenuListScreen D_L18_001B57F8 DATA_SECTION(D_L18_001B57F8) = {
#include "data_inc/l18/D_L18_001B57F8.inc"
};

u32 D_L18_001B5848[] DATA_SECTION(D_L18_001B5848) = {
#include "data_inc/l18/D_L18_001B5848.inc"
};

MenuLabelScreen D_L18_001B5868 DATA_SECTION(D_L18_001B5868) = {
#include "data_inc/l18/D_L18_001B5868.inc"
};

MenuPage D_L18_001B58C0 DATA_SECTION(D_L18_001B58C0) = {
#include "data_inc/l18/D_L18_001B58C0.inc"
};

MenuLabelScreen D_L18_001B5948 DATA_SECTION(D_L18_001B5948) = {
#include "data_inc/l18/D_L18_001B5948.inc"
};

u32 D_L18_001B59A0[] DATA_SECTION(D_L18_001B59A0) = {
#include "data_inc/l18/D_L18_001B59A0.inc"
};

u32 D_L18_001B59E0[] DATA_SECTION(D_L18_001B59E0) = {
#include "data_inc/l18/D_L18_001B59E0.inc"
};

MenuPage D_L18_001B5A20 DATA_SECTION(D_L18_001B5A20) = {
#include "data_inc/l18/D_L18_001B5A20.inc"
};

MenuLabelScreen D_L18_001B5AA8 DATA_SECTION(D_L18_001B5AA8) = {
#include "data_inc/l18/D_L18_001B5AA8.inc"
};

u32 D_L18_001B5B00[] DATA_SECTION(D_L18_001B5B00) = {
#include "data_inc/l18/D_L18_001B5B00.inc"
};

MenuStreamScreen D_L18_001B5B68 DATA_SECTION(D_L18_001B5B68) = {
#include "data_inc/l18/D_L18_001B5B68.inc"
};

MenuLabelScreen D_L18_001B5BD0 DATA_SECTION(D_L18_001B5BD0) = {
#include "data_inc/l18/D_L18_001B5BD0.inc"
};

u32 D_L18_001B5C28[] DATA_SECTION(D_L18_001B5C28) = {
#include "data_inc/l18/D_L18_001B5C28.inc"
};

u32 D_L18_001B5CE8[] DATA_SECTION(D_L18_001B5CE8) = {
#include "data_inc/l18/D_L18_001B5CE8.inc"
};

MenuPage D_L18_001B5DA8 DATA_SECTION(D_L18_001B5DA8) = {
#include "data_inc/l18/D_L18_001B5DA8.inc"
};

MenuLabelScreen D_L18_001B5E30 DATA_SECTION(D_L18_001B5E30) = {
#include "data_inc/l18/D_L18_001B5E30.inc"
};

u32 D_L18_001B5E88[] DATA_SECTION(D_L18_001B5E88) = {
#include "data_inc/l18/D_L18_001B5E88.inc"
};

MenuStreamScreen D_L18_001B5EF0 DATA_SECTION(D_L18_001B5EF0) = {
#include "data_inc/l18/D_L18_001B5EF0.inc"
};

MenuLabelScreen D_L18_001B5F58 DATA_SECTION(D_L18_001B5F58) = {
#include "data_inc/l18/D_L18_001B5F58.inc"
};

MenuLabelScreen D_L18_001B5FB0 DATA_SECTION(D_L18_001B5FB0) = {
#include "data_inc/l18/D_L18_001B5FB0.inc"
};

MenuPage D_L18_001B6008 DATA_SECTION(D_L18_001B6008) = {
#include "data_inc/l18/D_L18_001B6008.inc"
};

MenuLabelScreen D_L18_001B6090 DATA_SECTION(D_L18_001B6090) = {
#include "data_inc/l18/D_L18_001B6090.inc"
};

MenuTextItem D_L18_001B60E8[] DATA_SECTION(D_L18_001B60E8) = {
#include "data_inc/l18/D_L18_001B60E8.inc"
};
DATA_ALIGNMENT(D_L18_001B60E8, u32);

u32 D_L18_001B6110[] DATA_SECTION(D_L18_001B6110) = {
#include "data_inc/l18/D_L18_001B6110.inc"
};

MenuLabelScreen D_L18_001B61D8 DATA_SECTION(D_L18_001B61D8) = {
#include "data_inc/l18/D_L18_001B61D8.inc"
};

u32 D_L18_001B6230[] DATA_SECTION(D_L18_001B6230) = {
#include "data_inc/l18/D_L18_001B6230.inc"
};

u32 D_L18_001B6258[] DATA_SECTION(D_L18_001B6258) = {
#include "data_inc/l18/D_L18_001B6258.inc"
};

MenuPage D_L18_001B6298 DATA_SECTION(D_L18_001B6298) = {
#include "data_inc/l18/D_L18_001B6298.inc"
};

MenuLabelScreen D_L18_001B6320 DATA_SECTION(D_L18_001B6320) = {
#include "data_inc/l18/D_L18_001B6320.inc"
};

u32 D_L18_001B6378[] DATA_SECTION(D_L18_001B6378) = {
#include "data_inc/l18/D_L18_001B6378.inc"
};

MenuPage D_L18_001B63C8 DATA_SECTION(D_L18_001B63C8) = {
#include "data_inc/l18/D_L18_001B63C8.inc"
};

u32 D_L18_001B6450[] DATA_SECTION(D_L18_001B6450) = {
#include "data_inc/l18/D_L18_001B6450.inc"
};

MenuLabelScreen D_L18_001B64D8 DATA_SECTION(D_L18_001B64D8) = {
#include "data_inc/l18/D_L18_001B64D8.inc"
};

MenuLabelScreen D_L18_001B6530 DATA_SECTION(D_L18_001B6530) = {
#include "data_inc/l18/D_L18_001B6530.inc"
};

u32 D_L18_001B6588[] DATA_SECTION(D_L18_001B6588) = {
#include "data_inc/l18/D_L18_001B6588.inc"
};

u32 D_L18_001B65E0[] DATA_SECTION(D_L18_001B65E0) = {
#include "data_inc/l18/D_L18_001B65E0.inc"
};

u32 D_L18_001B6630[] DATA_SECTION(D_L18_001B6630) = {
#include "data_inc/l18/D_L18_001B6630.inc"
};

MenuTextItem D_L18_001B6680[] DATA_SECTION(D_L18_001B6680) = {
#include "data_inc/l18/D_L18_001B6680.inc"
};
DATA_ALIGNMENT(D_L18_001B6680, u32);

MenuListScreen D_L18_001B66A8 DATA_SECTION(D_L18_001B66A8) = {
#include "data_inc/l18/D_L18_001B66A8.inc"
};

MenuStreamScreen D_L18_001B66F8 DATA_SECTION(D_L18_001B66F8) = {
#include "data_inc/l18/D_L18_001B66F8.inc"
};

MenuPage D_L18_001B6760 DATA_SECTION(D_L18_001B6760) = {
#include "data_inc/l18/D_L18_001B6760.inc"
};

MenuLabelScreen D_L18_001B67E8 DATA_SECTION(D_L18_001B67E8) = {
#include "data_inc/l18/D_L18_001B67E8.inc"
};

u32 D_L18_001B6840[] DATA_SECTION(D_L18_001B6840) = {
#include "data_inc/l18/D_L18_001B6840.inc"
};

u32 D_L18_001B68A0[] DATA_SECTION(D_L18_001B68A0) = {
#include "data_inc/l18/D_L18_001B68A0.inc"
};

MenuPage D_L18_001B68E0 DATA_SECTION(D_L18_001B68E0) = {
#include "data_inc/l18/D_L18_001B68E0.inc"
};

u32 D_L18_001B6968[] DATA_SECTION(D_L18_001B6968) = {
#include "data_inc/l18/D_L18_001B6968.inc"
};

MenuPage D_L18_001B69B8 DATA_SECTION(D_L18_001B69B8) = {
#include "data_inc/l18/D_L18_001B69B8.inc"
};

MenuLabelScreen D_L18_001B6A40 DATA_SECTION(D_L18_001B6A40) = {
#include "data_inc/l18/D_L18_001B6A40.inc"
};

MenuStreamScreen D_L18_001B6A98 DATA_SECTION(D_L18_001B6A98) = {
#include "data_inc/l18/D_L18_001B6A98.inc"
};

u32 D_L18_001B6B00[] DATA_SECTION(D_L18_001B6B00) = {
#include "data_inc/l18/D_L18_001B6B00.inc"
};

u32 D_L18_001B6B60[] DATA_SECTION(D_L18_001B6B60) = {
#include "data_inc/l18/D_L18_001B6B60.inc"
};

u32 D_L18_001B6BC8[] DATA_SECTION(D_L18_001B6BC8) = {
#include "data_inc/l18/D_L18_001B6BC8.inc"
};

u32 D_L18_001B6C88[] DATA_SECTION(D_L18_001B6C88) = {
#include "data_inc/l18/D_L18_001B6C88.inc"
};

MenuLabelScreen D_L18_001B6CB0 DATA_SECTION(D_L18_001B6CB0) = {
#include "data_inc/l18/D_L18_001B6CB0.inc"
};

u32 D_L18_001B6D08[] DATA_SECTION(D_L18_001B6D08) = {
#include "data_inc/l18/D_L18_001B6D08.inc"
};

MenuLabelScreen D_L18_001B6D30 DATA_SECTION(D_L18_001B6D30) = {
#include "data_inc/l18/D_L18_001B6D30.inc"
};

MenuPage D_L18_001B6D88 DATA_SECTION(D_L18_001B6D88) = {
#include "data_inc/l18/D_L18_001B6D88.inc"
};

MenuStreamScreen D_L18_001B6E10 DATA_SECTION(D_L18_001B6E10) = {
#include "data_inc/l18/D_L18_001B6E10.inc"
};

u32 D_L18_001B6E78[] DATA_SECTION(D_L18_001B6E78) = {
#include "data_inc/l18/D_L18_001B6E78.inc"
};

u32 D_L18_001B6FB8[] DATA_SECTION(D_L18_001B6FB8) = {
#include "data_inc/l18/D_L18_001B6FB8.inc"
};

u32 D_L18_001B7060[] DATA_SECTION(D_L18_001B7060) = {
#include "data_inc/l18/D_L18_001B7060.inc"
};

u32 D_L18_001B7090[] DATA_SECTION(D_L18_001B7090) = {
#include "data_inc/l18/D_L18_001B7090.inc"
};

MenuListScreen D_L18_001B7180 DATA_SECTION(D_L18_001B7180) = {
#include "data_inc/l18/D_L18_001B7180.inc"
};

u32 D_L18_001B71D0[] DATA_SECTION(D_L18_001B71D0) = {
#include "data_inc/l18/D_L18_001B71D0.inc"
};

u32 D_L18_001B7250[] DATA_SECTION(D_L18_001B7250) = {
#include "data_inc/l18/D_L18_001B7250.inc"
};

u32 D_L18_001B72B8[] DATA_SECTION(D_L18_001B72B8) = {
#include "data_inc/l18/D_L18_001B72B8.inc"
};

u32 D_L18_001B7400[] DATA_SECTION(D_L18_001B7400) = {
#include "data_inc/l18/D_L18_001B7400.inc"
};

u32 D_L18_001B7450[] DATA_SECTION(D_L18_001B7450) = {
#include "data_inc/l18/D_L18_001B7450.inc"
};

MenuTextItem D_L18_001B74A8[] DATA_SECTION(D_L18_001B74A8) = {
#include "data_inc/l18/D_L18_001B74A8.inc"
};
DATA_ALIGNMENT(D_L18_001B74A8, u32);

MenuListScreen D_L18_001B74D0 DATA_SECTION(D_L18_001B74D0) = {
#include "data_inc/l18/D_L18_001B74D0.inc"
};

MenuPage D_L18_001B7520 DATA_SECTION(D_L18_001B7520) = {
#include "data_inc/l18/D_L18_001B7520.inc"
};

MenuLabelScreen D_L18_001B75A8 DATA_SECTION(D_L18_001B75A8) = {
#include "data_inc/l18/D_L18_001B75A8.inc"
};

MenuTextItem D_L18_001B7600[] DATA_SECTION(D_L18_001B7600) = {
#include "data_inc/l18/D_L18_001B7600.inc"
};

int D_L18_001B7678[] DATA_SECTION(D_L18_001B7678) = {
#include "data_inc/l18/D_L18_001B7678.inc"
};

MenuLabelScreen D_L18_001B76A0 DATA_SECTION(D_L18_001B76A0) = {
#include "data_inc/l18/D_L18_001B76A0.inc"
};

MenuListScreen D_L18_001B76F8 DATA_SECTION(D_L18_001B76F8) = {
#include "data_inc/l18/D_L18_001B76F8.inc"
};

u32 D_L18_001B7748[] DATA_SECTION(D_L18_001B7748) = {
#include "data_inc/l18/D_L18_001B7748.inc"
};

MenuLabelScreen D_L18_001B78C0 DATA_SECTION(D_L18_001B78C0) = {
#include "data_inc/l18/D_L18_001B78C0.inc"
};

u32 D_L18_001B7918[] DATA_SECTION(D_L18_001B7918) = {
#include "data_inc/l18/D_L18_001B7918.inc"
};

MenuStreamScreen D_L18_001B7970 DATA_SECTION(D_L18_001B7970) = {
#include "data_inc/l18/D_L18_001B7970.inc"
};

MenuStreamScreen D_L18_001B79D8 DATA_SECTION(D_L18_001B79D8) = {
#include "data_inc/l18/D_L18_001B79D8.inc"
};

MenuPage D_L18_001B7A40 DATA_SECTION(D_L18_001B7A40) = {
#include "data_inc/l18/D_L18_001B7A40.inc"
};

MenuLabelScreen D_L18_001B7AC8 DATA_SECTION(D_L18_001B7AC8) = {
#include "data_inc/l18/D_L18_001B7AC8.inc"
};

u32 D_L18_001B7B20[] DATA_SECTION(D_L18_001B7B20) = {
#include "data_inc/l18/D_L18_001B7B20.inc"
};

MenuStreamScreen D_L18_001B7B78 DATA_SECTION(D_L18_001B7B78) = {
#include "data_inc/l18/D_L18_001B7B78.inc"
};

MenuTextItem D_L18_001B7BE0[] DATA_SECTION(D_L18_001B7BE0) = {
#include "data_inc/l18/D_L18_001B7BE0.inc"
};
DATA_ALIGNMENT(D_L18_001B7BE0, u32);

u32 D_L18_001B7D58[] DATA_SECTION(D_L18_001B7D58) = {
#include "data_inc/l18/D_L18_001B7D58.inc"
};

MenuLabelScreen D_L18_001B7E48 DATA_SECTION(D_L18_001B7E48) = {
#include "data_inc/l18/D_L18_001B7E48.inc"
};

MenuListScreen D_L18_001B7EA0 DATA_SECTION(D_L18_001B7EA0) = {
#include "data_inc/l18/D_L18_001B7EA0.inc"
};

MenuPage D_L18_001B7EF0 DATA_SECTION(D_L18_001B7EF0) = {
#include "data_inc/l18/D_L18_001B7EF0.inc"
};

u32 D_L18_001B7F78[] DATA_SECTION(D_L18_001B7F78) = {
#include "data_inc/l18/D_L18_001B7F78.inc"
};

MenuTextItem D_L18_001B8038[] DATA_SECTION(D_L18_001B8038) = {
#include "data_inc/l18/D_L18_001B8038.inc"
};
DATA_ALIGNMENT(D_L18_001B8038, u32);

u32 D_L18_001B8060[] DATA_SECTION(D_L18_001B8060) = {
#include "data_inc/l18/D_L18_001B8060.inc"
};

u32 D_L18_001B8160[] DATA_SECTION(D_L18_001B8160) = {
#include "data_inc/l18/D_L18_001B8160.inc"
};

u32 D_L18_001B81B8[] DATA_SECTION(D_L18_001B81B8) = {
#include "data_inc/l18/D_L18_001B81B8.inc"
};

u32 D_L18_001B8240[] DATA_SECTION(D_L18_001B8240) = {
#include "data_inc/l18/D_L18_001B8240.inc"
};

u32 D_L18_001B8298[] DATA_SECTION(D_L18_001B8298) = {
#include "data_inc/l18/D_L18_001B8298.inc"
};

int D_L18_001B82EC DATA_SECTION(D_L18_001B82EC) = {0};

MenuStreamScreen D_L18_001B82F0 DATA_SECTION(D_L18_001B82F0) = {
#include "data_inc/l18/D_L18_001B82F0.inc"
};

u32 D_L18_001B8358[] DATA_SECTION(D_L18_001B8358) = {
#include "data_inc/l18/D_L18_001B8358.inc"
};

MenuStreamScreen D_L18_001B83E0 DATA_SECTION(D_L18_001B83E0) = {
#include "data_inc/l18/D_L18_001B83E0.inc"
};

MenuLabelScreen D_L18_001B8448 DATA_SECTION(D_L18_001B8448) = {
#include "data_inc/l18/D_L18_001B8448.inc"
};

MenuTextItem D_L18_001B84A0[] DATA_SECTION(D_L18_001B84A0) = {
#include "data_inc/l18/D_L18_001B84A0.inc"
};

MenuListScreen D_L18_001B84D0 DATA_SECTION(D_L18_001B84D0) = {
#include "data_inc/l18/D_L18_001B84D0.inc"
};

u32 D_L18_001B8520[] DATA_SECTION(D_L18_001B8520) = {
#include "data_inc/l18/D_L18_001B8520.inc"
};

MenuLabelScreen D_L18_001B8598 DATA_SECTION(D_L18_001B8598) = {
#include "data_inc/l18/D_L18_001B8598.inc"
};

MenuPage D_L18_001B85F0 DATA_SECTION(D_L18_001B85F0) = {
#include "data_inc/l18/D_L18_001B85F0.inc"
};

MenuLabelScreen D_L18_001B8678 DATA_SECTION(D_L18_001B8678) = {
#include "data_inc/l18/D_L18_001B8678.inc"
};

MenuTextItem D_L18_001B86D0[] DATA_SECTION(D_L18_001B86D0) = {
#include "data_inc/l18/D_L18_001B86D0.inc"
};

MenuListScreen D_L18_001B8700 DATA_SECTION(D_L18_001B8700) = {
#include "data_inc/l18/D_L18_001B8700.inc"
};

MenuStreamScreen D_L18_001B8750 DATA_SECTION(D_L18_001B8750) = {
#include "data_inc/l18/D_L18_001B8750.inc"
};

MenuTextItem D_L18_001B87B8[] DATA_SECTION(D_L18_001B87B8) = {
#include "data_inc/l18/D_L18_001B87B8.inc"
};
DATA_ALIGNMENT(D_L18_001B87B8, u32);

MenuListScreen D_L18_001B87E0 DATA_SECTION(D_L18_001B87E0) = {
#include "data_inc/l18/D_L18_001B87E0.inc"
};

MenuPage D_L18_001B8830 DATA_SECTION(D_L18_001B8830) = {
#include "data_inc/l18/D_L18_001B8830.inc"
};

MenuLabelScreen D_L18_001B88B8 DATA_SECTION(D_L18_001B88B8) = {
#include "data_inc/l18/D_L18_001B88B8.inc"
};

MenuOption D_L18_001B8910[13] DATA_SECTION(D_L18_001B8910) = {0};
DATA_ALIGNMENT(D_L18_001B8910, u32);

u32 D_L18_001B8A18[] DATA_SECTION(D_L18_001B8A18) = {
#include "data_inc/l18/D_L18_001B8A18.inc"
};

MenuTextItem D_L18_001B8A58[] DATA_SECTION(D_L18_001B8A58) = {
#include "data_inc/l18/D_L18_001B8A58.inc"
};
DATA_ALIGNMENT(D_L18_001B8A58, u32);

MenuListScreen D_L18_001B8A80 DATA_SECTION(D_L18_001B8A80) = {
#include "data_inc/l18/D_L18_001B8A80.inc"
};

MenuPage D_L18_001B8AD0 DATA_SECTION(D_L18_001B8AD0) = {
#include "data_inc/l18/D_L18_001B8AD0.inc"
};

MenuLabelScreen D_L18_001B8B58 DATA_SECTION(D_L18_001B8B58) = {
#include "data_inc/l18/D_L18_001B8B58.inc"
};

MenuTextItem D_L18_001B8BB0[] DATA_SECTION(D_L18_001B8BB0) = {
#include "data_inc/l18/D_L18_001B8BB0.inc"
};
DATA_ALIGNMENT(D_L18_001B8BB0, u32);

MenuListScreen D_L18_001B8BD8 DATA_SECTION(D_L18_001B8BD8) = {
#include "data_inc/l18/D_L18_001B8BD8.inc"
};

MenuTextItem D_L18_001B8C28[] DATA_SECTION(D_L18_001B8C28) = {
#include "data_inc/l18/D_L18_001B8C28.inc"
};

MenuListScreen D_L18_001B8D90 DATA_SECTION(D_L18_001B8D90) = {
#include "data_inc/l18/D_L18_001B8D90.inc"
};

MenuPage D_L18_001B8DE0 DATA_SECTION(D_L18_001B8DE0) = {
#include "data_inc/l18/D_L18_001B8DE0.inc"
};

MenuLabelScreen D_L18_001B8E68 DATA_SECTION(D_L18_001B8E68) = {
#include "data_inc/l18/D_L18_001B8E68.inc"
};

MenuTextItem D_L18_001B8EC0[] DATA_SECTION(D_L18_001B8EC0) = {
#include "data_inc/l18/D_L18_001B8EC0.inc"
};

MenuTextItem D_L18_001B8EF0[] DATA_SECTION(D_L18_001B8EF0) = {
#include "data_inc/l18/D_L18_001B8EF0.inc"
};
DATA_ALIGNMENT(D_L18_001B8EF0, u32);

MenuTextItem D_L18_001B8F48[] DATA_SECTION(D_L18_001B8F48) = {
#include "data_inc/l18/D_L18_001B8F48.inc"
};
DATA_ALIGNMENT(D_L18_001B8F48, u32);

MenuTextItem D_L18_001B8F88[] DATA_SECTION(D_L18_001B8F88) = {
#include "data_inc/l18/D_L18_001B8F88.inc"
};

MenuTextItem D_L18_001B8FE8[] DATA_SECTION(D_L18_001B8FE8) = {
#include "data_inc/l18/D_L18_001B8FE8.inc"
};
DATA_ALIGNMENT(D_L18_001B8FE8, u32);

MenuTextItem D_L18_001B9010[] DATA_SECTION(D_L18_001B9010) = {
#include "data_inc/l18/D_L18_001B9010.inc"
};

MenuTextItem D_L18_001B9058[] DATA_SECTION(D_L18_001B9058) = {
#include "data_inc/l18/D_L18_001B9058.inc"
};
DATA_ALIGNMENT(D_L18_001B9058, u32);

MenuTextItem D_L18_001B9080[] DATA_SECTION(D_L18_001B9080) = {
#include "data_inc/l18/D_L18_001B9080.inc"
};
DATA_ALIGNMENT(D_L18_001B9080, u32);

MenuTextItem D_L18_001B90C0[] DATA_SECTION(D_L18_001B90C0) = {
#include "data_inc/l18/D_L18_001B90C0.inc"
};

MenuTextItem D_L18_001B9120[] DATA_SECTION(D_L18_001B9120) = {
#include "data_inc/l18/D_L18_001B9120.inc"
};
DATA_ALIGNMENT(D_L18_001B9120, u32);

MenuTextItem D_L18_001B9148[] DATA_SECTION(D_L18_001B9148) = {
#include "data_inc/l18/D_L18_001B9148.inc"
};
DATA_ALIGNMENT(D_L18_001B9148, u32);

MenuTextItem D_L18_001B91A0[] DATA_SECTION(D_L18_001B91A0) = {
#include "data_inc/l18/D_L18_001B91A0.inc"
};
DATA_ALIGNMENT(D_L18_001B91A0, u32);

MenuTextItem D_L18_001B91E0[] DATA_SECTION(D_L18_001B91E0) = {
#include "data_inc/l18/D_L18_001B91E0.inc"
};
DATA_ALIGNMENT(D_L18_001B91E0, u32);

MenuTextItem D_L18_001B9220[] DATA_SECTION(D_L18_001B9220) = {
#include "data_inc/l18/D_L18_001B9220.inc"
};

MenuTextItem D_L18_001B9268[] DATA_SECTION(D_L18_001B9268) = {
#include "data_inc/l18/D_L18_001B9268.inc"
};

MenuTextItem D_L18_001B92B0[] DATA_SECTION(D_L18_001B92B0) = {
#include "data_inc/l18/D_L18_001B92B0.inc"
};

u32 D_L18_001B92E0[] DATA_SECTION(D_L18_001B92E0) = {
#include "data_inc/l18/D_L18_001B92E0.inc"
};

MenuListScreen D_L18_001B9378 DATA_SECTION(D_L18_001B9378) = {
#include "data_inc/l18/D_L18_001B9378.inc"
};

MenuPage D_L18_001B93C8 DATA_SECTION(D_L18_001B93C8) = {
#include "data_inc/l18/D_L18_001B93C8.inc"
};

MenuTextItem D_L18_001B9450[] DATA_SECTION(D_L18_001B9450) = {
#include "data_inc/l18/D_L18_001B9450.inc"
};

MenuTextItem D_L18_001B9468[] DATA_SECTION(D_L18_001B9468) = {
#include "data_inc/l18/D_L18_001B9468.inc"
};

MenuTextItem D_L18_001B9480[] DATA_SECTION(D_L18_001B9480) = {
#include "data_inc/l18/D_L18_001B9480.inc"
};

MenuListScreen D_L18_001B9498 DATA_SECTION(D_L18_001B9498) = {
#include "data_inc/l18/D_L18_001B9498.inc"
};

MenuListScreen D_L18_001B94E8 DATA_SECTION(D_L18_001B94E8) = {
#include "data_inc/l18/D_L18_001B94E8.inc"
};

MenuListScreen D_L18_001B9538 DATA_SECTION(D_L18_001B9538) = {
#include "data_inc/l18/D_L18_001B9538.inc"
};

u32 D_L18_001B9588[] DATA_SECTION(D_L18_001B9588) = {
#include "data_inc/l18/D_L18_001B9588.inc"
};

MenuListScreen D_L18_001B9668 DATA_SECTION(D_L18_001B9668) = {
#include "data_inc/l18/D_L18_001B9668.inc"
};

MenuPage D_L18_001B96B8 DATA_SECTION(D_L18_001B96B8) = {
#include "data_inc/l18/D_L18_001B96B8.inc"
};

MenuPage D_L18_001B9740 DATA_SECTION(D_L18_001B9740) = {
#include "data_inc/l18/D_L18_001B9740.inc"
};

MenuLabelScreen D_L18_001B97C8 DATA_SECTION(D_L18_001B97C8) = {
#include "data_inc/l18/D_L18_001B97C8.inc"
};

MenuTextItem D_L18_001B9820[] DATA_SECTION(D_L18_001B9820) = {
#include "data_inc/l18/D_L18_001B9820.inc"
};

MenuListScreen D_L18_001B9868 DATA_SECTION(D_L18_001B9868) = {
#include "data_inc/l18/D_L18_001B9868.inc"
};

MenuPage D_L18_001B98B8 DATA_SECTION(D_L18_001B98B8) = {
#include "data_inc/l18/D_L18_001B98B8.inc"
};

MenuLabelScreen D_L18_001B9940 DATA_SECTION(D_L18_001B9940) = {
#include "data_inc/l18/D_L18_001B9940.inc"
};

u32 D_L18_001B9998[] DATA_SECTION(D_L18_001B9998) = {
#include "data_inc/l18/D_L18_001B9998.inc"
};

u32 D_L18_001B99C0[] DATA_SECTION(D_L18_001B99C0) = {
#include "data_inc/l18/D_L18_001B99C0.inc"
};

u32 D_L18_001B9A00[] DATA_SECTION(D_L18_001B9A00) = {
#include "data_inc/l18/D_L18_001B9A00.inc"
};

MenuPage D_L18_001B9A88 DATA_SECTION(D_L18_001B9A88) = {
#include "data_inc/l18/D_L18_001B9A88.inc"
};

MenuLabelScreen D_L18_001B9B10 DATA_SECTION(D_L18_001B9B10) = {
#include "data_inc/l18/D_L18_001B9B10.inc"
};

u32 D_L18_001B9B68[] DATA_SECTION(D_L18_001B9B68) = {
#include "data_inc/l18/D_L18_001B9B68.inc"
};

u32 D_L18_001B9BB8[] DATA_SECTION(D_L18_001B9BB8) = {
#include "data_inc/l18/D_L18_001B9BB8.inc"
};

u32 D_L18_001B9BE8[] DATA_SECTION(D_L18_001B9BE8) = {
#include "data_inc/l18/D_L18_001B9BE8.inc"
};

MenuPage D_L18_001B9CC0 DATA_SECTION(D_L18_001B9CC0) = {
#include "data_inc/l18/D_L18_001B9CC0.inc"
};

u32 D_L18_001B9D48[] DATA_SECTION(D_L18_001B9D48) = {
#include "data_inc/l18/D_L18_001B9D48.inc"
};

u32 l18_menu_system[320] DATA_SECTION(D_L18_001BA9F0) = {0};

MenuGridCell D_L18_001BAEF0[15] DATA_SECTION(D_L18_001BAEF0) = {0};
DATA_ALIGNMENT(D_L18_001BAEF0, u16);

int D_L18_001BAF88[16] DATA_SECTION(D_L18_001BAF88) = {0};

MenuGridCell D_L18_001BAFC8[14] DATA_SECTION(D_L18_001BAFC8) = {0};
DATA_ALIGNMENT(D_L18_001BAFC8, u32);

int D_L18_001BB058[14] DATA_SECTION(D_L18_001BB058) = {0};

int D_L18_001BB090[14] DATA_SECTION(D_L18_001BB090) = {0};

u32 D_L18_001BB0C8[] DATA_SECTION(D_L18_001BB0C8) = {
#include "data_inc/l18/D_L18_001BB0C8.inc"
};

float D_L18_001BEAF0[] DATA_SECTION(D_L18_001BEAF0) = {
#include "data_inc/l18/D_L18_001BEAF0.inc"
};

u32 D_L18_001BF150[] DATA_SECTION(D_L18_001BF150) = {
#include "data_inc/l18/D_L18_001BF150.inc"
};

float D_L18_001BF5F0[] DATA_SECTION(D_L18_001BF5F0) = {
#include "data_inc/l18/D_L18_001BF5F0.inc"
};

float D_L18_001BFC50[] DATA_SECTION(D_L18_001BFC50) = {
#include "data_inc/l18/D_L18_001BFC50.inc"
};

u32 D_L18_001BFEC0[] DATA_SECTION(D_L18_001BFEC0) = {
#include "data_inc/l18/D_L18_001BFEC0.inc"
};

u8 D_L18_001C0000[] DATA_SECTION(D_L18_001C0000) = {
#include "data_inc/l18/D_L18_001C0000.inc"
};

u8 D_L18_001C0003[] DATA_SECTION(D_L18_001C0003) = {
#include "data_inc/l18/D_L18_001C0003.inc"
};

u8 D_L18_001C0005[] DATA_SECTION(D_L18_001C0005) = {
#include "data_inc/l18/D_L18_001C0005.inc"
};

u8 D_L18_001C0017[] DATA_SECTION(D_L18_001C0017) = {
#include "data_inc/l18/D_L18_001C0017.inc"
};

u8 D_L18_001C001C[] DATA_SECTION(D_L18_001C001C) = {
#include "data_inc/l18/D_L18_001C001C.inc"
};

u8 D_L18_001C001F[] DATA_SECTION(D_L18_001C001F) = {
#include "data_inc/l18/D_L18_001C001F.inc"
};

u8 D_L18_001C0023[] DATA_SECTION(D_L18_001C0023) = {
#include "data_inc/l18/D_L18_001C0023.inc"
};

u8 D_L18_001C0025[] DATA_SECTION(D_L18_001C0025) = {
#include "data_inc/l18/D_L18_001C0025.inc"
};

float D_L18_001C0040[] DATA_SECTION(D_L18_001C0040) = {
#include "data_inc/l18/D_L18_001C0040.inc"
};

float D_L18_001C02B0[] DATA_SECTION(D_L18_001C02B0) = {
#include "data_inc/l18/D_L18_001C02B0.inc"
};

u32 D_L18_001C05C0[] DATA_SECTION(D_L18_001C05C0) = {
#include "data_inc/l18/D_L18_001C05C0.inc"
};

u32 D_L18_001C08C0[] DATA_SECTION(D_L18_001C08C0) = {
#include "data_inc/l18/D_L18_001C08C0.inc"
};

float D_L18_001C0BD0[] DATA_SECTION(D_L18_001C0BD0) = {
#include "data_inc/l18/D_L18_001C0BD0.inc"
};

u32 D_L18_001C0E70[] DATA_SECTION(D_L18_001C0E70) = {
#include "data_inc/l18/D_L18_001C0E70.inc"
};

u32 D_L18_001C1050[] DATA_SECTION(D_L18_001C1050) = {
#include "data_inc/l18/D_L18_001C1050.inc"
};

char D_L18_001C2B4C[4] DATA_SECTION(D_L18_001C2B4C) =
#include "data_inc/l18/D_L18_001C2B4C.inc"
    ;

u32 D_L18_001C2B50[] DATA_SECTION(D_L18_001C2B50) = {
#include "data_inc/l18/D_L18_001C2B50.inc"
};

u32 D_L18_001C3410[] DATA_SECTION(D_L18_001C3410) = {
#include "data_inc/l18/D_L18_001C3410.inc"
};

u32 D_L18_001C34A0[] DATA_SECTION(D_L18_001C34A0) = {
#include "data_inc/l18/D_L18_001C34A0.inc"
};

u32 D_L18_001C3A30[] DATA_SECTION(D_L18_001C3A30) = {
#include "data_inc/l18/D_L18_001C3A30.inc"
};

u32 D_L18_001C3C30[] DATA_SECTION(D_L18_001C3C30) = {
#include "data_inc/l18/D_L18_001C3C30.inc"
};

u32 veldin2_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L18_001C4930) = {
#include "data_inc/l18/D_L18_001C4930.inc"
};

u32 veldin2_tie_classes[192] DATA_SECTION(D_L18_001C6480) = {0};

u32 l18_block_indices_by_lookup_index[] DATA_SECTION(D_L18_001C6780) = {
#include "data_inc/l18/D_L18_001C6780.inc"
};

float D_L18_001CC5E0[] DATA_SECTION(D_L18_001CC5E0) = {
#include "data_inc/l18/D_L18_001CC5E0.inc"
};

u32 D_L18_001CC9C0[] DATA_SECTION(D_L18_001CC9C0) = {
#include "data_inc/l18/D_L18_001CC9C0.inc"
};

float D_L18_001CCBA0[] DATA_SECTION(D_L18_001CCBA0) = {
#include "data_inc/l18/D_L18_001CCBA0.inc"
};

float D_L18_001CCD90[] DATA_SECTION(D_L18_001CCD90) = {
#include "data_inc/l18/D_L18_001CCD90.inc"
};

u32 D_L18_001CD1B0[] DATA_SECTION(D_L18_001CD1B0) = {
#include "data_inc/l18/D_L18_001CD1B0.inc"
};

float D_L18_001CD3B0[] DATA_SECTION(D_L18_001CD3B0) = {
#include "data_inc/l18/D_L18_001CD3B0.inc"
};

float D_L18_001CD5C0[] DATA_SECTION(D_L18_001CD5C0) = {
#include "data_inc/l18/D_L18_001CD5C0.inc"
};

u32 D_L18_001CD9E0[] DATA_SECTION(D_L18_001CD9E0) = {
#include "data_inc/l18/D_L18_001CD9E0.inc"
};

float D_L18_001CDBE0[] DATA_SECTION(D_L18_001CDBE0) = {
#include "data_inc/l18/D_L18_001CDBE0.inc"
};

float D_L18_001CDDF0[] DATA_SECTION(D_L18_001CDDF0) = {
#include "data_inc/l18/D_L18_001CDDF0.inc"
};

u32 D_L18_001CE0C0[] DATA_SECTION(D_L18_001CE0C0) = {
#include "data_inc/l18/D_L18_001CE0C0.inc"
};

u32 D_L18_001CE280[] DATA_SECTION(D_L18_001CE280) = {
#include "data_inc/l18/D_L18_001CE280.inc"
};

u8 D_L18_001D0000 DATA_SECTION(D_L18_001D0000) = 0;

u8 D_L18_001D0001[20] DATA_SECTION(D_L18_001D0001) = {0};

u8 D_L18_001D0015[6] DATA_SECTION(D_L18_001D0015) = {0};

u8 D_L18_001D001B[2] DATA_SECTION(D_L18_001D001B) = {0};

u8 D_L18_001D001D DATA_SECTION(D_L18_001D001D) = 0;

u16 D_L18_001D001E[2] DATA_SECTION(D_L18_001D001E) = {0};

u8 D_L18_001D0022 DATA_SECTION(D_L18_001D0022) = 0;

u8 D_L18_001D0023 DATA_SECTION(D_L18_001D0023) = 0;

u16 D_L18_001D0024[5] DATA_SECTION(D_L18_001D0024) = {0};

u16 D_L18_001D002E[] DATA_SECTION(D_L18_001D002E) = {
#include "data_inc/l18/D_L18_001D002E.inc"
};

float rocket_target_pulse_quad_corners[] DATA_SECTION(D_L18_001D3900) = {
#include "data_inc/l18/D_L18_001D3900.inc"
};

u32 rocket_target_pulse_quad_uvs[] DATA_SECTION(D_L18_001D3940) = {
#include "data_inc/l18/D_L18_001D3940.inc"
};

float expanding_projectile_ring_quad_uvs[] DATA_SECTION(D_L18_001D45E0) = {
#include "data_inc/l18/D_L18_001D45E0.inc"
};

u32 drek_boss_damage_ring_quad_uvs[] DATA_SECTION(D_L18_001D4600) = {
#include "data_inc/l18/D_L18_001D4600.inc"
};

float electric_ball_quad_uvs[] DATA_SECTION(D_L18_001D9E20) = {
#include "data_inc/l18/D_L18_001D9E20.inc"
};

float electric_ball_quad_vertices[] DATA_SECTION(D_L18_001D9E40) = {
#include "data_inc/l18/D_L18_001D9E40.inc"
};

int electric_ball_plume_first_color_choices[] DATA_SECTION(D_L18_001D9F40) = {
#include "data_inc/l18/D_L18_001D9F40.inc"
};

u32 electric_ball_plume_second_color_choices[] DATA_SECTION(D_L18_001D9F58) = {
#include "data_inc/l18/D_L18_001D9F58.inc"
};

float electric_bolt_quad_corners[] DATA_SECTION(D_L18_001D9F70) = {
#include "data_inc/l18/D_L18_001D9F70.inc"
};

QuadUv electric_bolt_quad_uvs[] DATA_SECTION(D_L18_001D9FB0) = {
#include "data_inc/l18/D_L18_001D9FB0.inc"
};

float electric_bolt_points_prev[] DATA_SECTION(D_L18_001D9FC0) = {
#include "data_inc/l18/D_L18_001D9FC0.inc"
};

Vec4 electric_bolt_points[40] DATA_SECTION(D_L18_001D9FD0) = {0};

float electric_bolt_wave_heights[20] DATA_SECTION(D_L18_001DA250) = {0};

Vec4 electric_bolt_twist_offsets[20] DATA_SECTION(D_L18_001DA2A0) = {0};

float electric_bolt_twist_heights[16] DATA_SECTION(D_L18_001DA3E0) = {0};

u32 electric_bolt_branch_points_prev[4] DATA_SECTION(D_L18_001DA420) = {0};

Vec4 electric_bolt_branch_points DATA_SECTION(D_L18_001DA430) = {0};

u32 D_L18_001DA440[] DATA_SECTION(D_L18_001DA440) = {
#include "data_inc/l18/D_L18_001DA440.inc"
};

float drek_missile_trail_texture_coordinates[] DATA_SECTION(D_L18_001DA5C0) = {
#include "data_inc/l18/D_L18_001DA5C0.inc"
};

float trespasser_barrier_quad_uvs[] DATA_SECTION(D_L18_001DA620) = {
#include "data_inc/l18/D_L18_001DA620.inc"
};

float trespasser_barrier_quad_base_positions[] DATA_SECTION(D_L18_001DA640) = {
#include "data_inc/l18/D_L18_001DA640.inc"
};

float pool_mesh_25_vertices[] DATA_SECTION(D_L18_001DA680) = {
#include "data_inc/l18/D_L18_001DA680.inc"
};

u32 pool_mesh_25_quads[] DATA_SECTION(D_L18_001DA8D0) = {
#include "data_inc/l18/D_L18_001DA8D0.inc"
};

float pool_mesh_25_uvs[] DATA_SECTION(D_L18_001DAA60) = {
#include "data_inc/l18/D_L18_001DAA60.inc"
};

float pool_mesh_38_vertices[] DATA_SECTION(D_L18_001DAB90) = {
#include "data_inc/l18/D_L18_001DAB90.inc"
};

u32 pool_mesh_38_quads[] DATA_SECTION(D_L18_001DAEE0) = {
#include "data_inc/l18/D_L18_001DAEE0.inc"
};

float pool_mesh_38_uvs[] DATA_SECTION(D_L18_001DB140) = {
#include "data_inc/l18/D_L18_001DB140.inc"
};

float pool_mesh_22_vertices[] DATA_SECTION(D_L18_001DB2F0) = {
#include "data_inc/l18/D_L18_001DB2F0.inc"
};

u32 pool_mesh_22_quads[] DATA_SECTION(D_L18_001DB500) = {
#include "data_inc/l18/D_L18_001DB500.inc"
};

float pool_mesh_22_uvs[] DATA_SECTION(D_L18_001DB660) = {
#include "data_inc/l18/D_L18_001DB660.inc"
};

PoolTile veldin2_pool_tiles[4] DATA_SECTION(D_L18_001DB7C0) = {0};

s16 drek_boss_attacks_by_phase[] DATA_SECTION(D_L18_001DFE00) = {
#include "data_inc/l18/D_L18_001DFE00.inc"
};

float veldin2_deplanetizer_quad_corners[] DATA_SECTION(D_L18_001DFE50) = {
#include "data_inc/l18/D_L18_001DFE50.inc"
};

float deplanetizer_beam_quad_corners[] DATA_SECTION(D_L18_001DFE90) = {
#include "data_inc/l18/D_L18_001DFE90.inc"
};

u16 D_L18_001E0000 DATA_SECTION(D_L18_001E0000) = 0;

u8 D_L18_001E0002[13] DATA_SECTION(D_L18_001E0002) = {0};

u8 D_L18_001E000F[14] DATA_SECTION(D_L18_001E000F) = {0};

u8 D_L18_001E001D DATA_SECTION(D_L18_001E001D) = 0;

u8 D_L18_001E001E[3] DATA_SECTION(D_L18_001E001E) = {0};

u8 D_L18_001E0021[3] DATA_SECTION(D_L18_001E0021) = {0};

u8 D_L18_001E0024[3] DATA_SECTION(D_L18_001E0024) = {0};

u8 D_L18_001E0027[5] DATA_SECTION(D_L18_001E0027) = {0};

u32 D_L18_001E002C DATA_SECTION(D_L18_001E002C) = 0;

u32 D_L18_001E0030 DATA_SECTION(D_L18_001E0030) = 0;

float D_L18_001E0034[] DATA_SECTION(D_L18_001E0034) = {
#include "data_inc/l18/D_L18_001E0034.inc"
};

float gadgebot_launch_glow_quad_uvs[] DATA_SECTION(D_L18_001EFF90) = {
#include "data_inc/l18/D_L18_001EFF90.inc"
};

u32 D_L18_001F0000[6] DATA_SECTION(D_L18_001F0000) = {0};

u8 D_L18_001F0018 DATA_SECTION(D_L18_001F0018) = 0;

u8 D_L18_001F0019[4] DATA_SECTION(D_L18_001F0019) = {0};

u8 D_L18_001F001D[2] DATA_SECTION(D_L18_001F001D) = {0};

u8 D_L18_001F001F[2] DATA_SECTION(D_L18_001F001F) = {0};

u8 D_L18_001F0021 DATA_SECTION(D_L18_001F0021) = 0;

u16 D_L18_001F0022[3] DATA_SECTION(D_L18_001F0022) = {0};

u8 D_L18_001F0028[5] DATA_SECTION(D_L18_001F0028) = {0};

u8 D_L18_001F002D[4] DATA_SECTION(D_L18_001F002D) = {0};

u8 D_L18_001F0031[] DATA_SECTION(D_L18_001F0031) = {
#include "data_inc/l18/D_L18_001F0031.inc"
};

u32 D_L18_001F0A4C DATA_SECTION(D_L18_001F0A4C) = 0;

u32 D_L18_001F0C5C DATA_SECTION(D_L18_001F0C5C) = 0;

u32 D_L18_001F0CA4[] DATA_SECTION(D_L18_001F0CA4) = {
#include "data_inc/l18/D_L18_001F0CA4.inc"
};

u32 D_L18_001F0F2C[] DATA_SECTION(D_L18_001F0F2C) = {
#include "data_inc/l18/D_L18_001F0F2C.inc"
};

char D_L18_001F1590[24] DATA_SECTION(D_L18_001F1590) =
#include "data_inc/l18/D_L18_001F1590.inc"
    ;

char D_L18_001F15A8[24] DATA_SECTION(D_L18_001F15A8) =
#include "data_inc/l18/D_L18_001F15A8.inc"
    ;

char D_L18_001F15C0[24] DATA_SECTION(D_L18_001F15C0) =
#include "data_inc/l18/D_L18_001F15C0.inc"
    ;

char D_L18_001F15D8[24] DATA_SECTION(D_L18_001F15D8) =
#include "data_inc/l18/D_L18_001F15D8.inc"
    ;

char D_L18_001F15F0[24] DATA_SECTION(D_L18_001F15F0) =
#include "data_inc/l18/D_L18_001F15F0.inc"
    ;

char D_L18_001F1608[24] DATA_SECTION(D_L18_001F1608) =
#include "data_inc/l18/D_L18_001F1608.inc"
    ;

char D_L18_001F1620[24] DATA_SECTION(D_L18_001F1620) =
#include "data_inc/l18/D_L18_001F1620.inc"
    ;

char D_L18_001F1638[24] DATA_SECTION(D_L18_001F1638) =
#include "data_inc/l18/D_L18_001F1638.inc"
    ;

char D_L18_001F1650[24] DATA_SECTION(D_L18_001F1650) =
#include "data_inc/l18/D_L18_001F1650.inc"
    ;

char D_L18_001F1668[32] DATA_SECTION(D_L18_001F1668) =
#include "data_inc/l18/D_L18_001F1668.inc"
    ;

u32 D_L18_001F1688[] DATA_SECTION(D_L18_001F1688) = {
#include "data_inc/l18/D_L18_001F1688.inc"
};

u32 D_L18_001F2934[] DATA_SECTION(D_L18_001F2934) = {
#include "data_inc/l18/D_L18_001F2934.inc"
};

u32 D_L18_001F2978[2] DATA_SECTION(D_L18_001F2978) = {0};

u32 D_L18_001F2998[] DATA_SECTION(D_L18_001F2998) = {
#include "data_inc/l18/D_L18_001F2998.inc"
};

u32 D_L18_001F2A48[] DATA_SECTION(D_L18_001F2A48) = {
#include "data_inc/l18/D_L18_001F2A48.inc"
};

BurstColors destructible_burst_first_colors DATA_SECTION(D_L18_001F2C90) = {
#include "data_inc/l18/D_L18_001F2C90.inc"
};

BurstColors destructible_burst_second_colors[] DATA_SECTION(D_L18_001F2CA8) = {
#include "data_inc/l18/D_L18_001F2CA8.inc"
};

u32 D_L18_001F2ECC DATA_SECTION(D_L18_001F2ECC) = 0;

u32 D_L18_001F2EE8[2] DATA_SECTION(D_L18_001F2EE8) = {0};

u32 D_L18_001F2F08[2] DATA_SECTION(D_L18_001F2F08) = {0};

u32 l18_deplanetizer_object_trail_base_radii[] DATA_SECTION(D_L18_001F2F10) = {
#include "data_inc/l18/D_L18_001F2F10.inc"
};

u32 D_L18_001F2F74[] DATA_SECTION(D_L18_001F2F74) = {
#include "data_inc/l18/D_L18_001F2F74.inc"
};
