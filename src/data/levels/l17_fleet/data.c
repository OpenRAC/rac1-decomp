/* Level 17 (Drek's Fleet), its data records
   data: 0x00166980 to 0x001E73D0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/help.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/level_file.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/radar.h"
#include "structs/vector.h"

float D_L17_00166980[] DATA_SECTION(D_L17_00166980) = {
#include "data_inc/l17/D_L17_00166980.inc"
};

u32 l17_camera[80] DATA_SECTION(D_L17_00167600) = {0};

u32 fleet_camera_pos[4] DATA_SECTION(D_L17_00167740) = {0};

u32 fleet_camera_rot[2] DATA_SECTION(D_L17_00167750) = {0};

float fleet_camera_yaw[126] DATA_SECTION(D_L17_00167758) = {0};

u32 fleet_camera_matrix[4] DATA_SECTION(D_L17_00167950) = {0};

u32 fleet_camera_lateral_axis[] DATA_SECTION(D_L17_00167960) = {
#include "data_inc/l17/D_L17_00167960.inc"
};

u32 D_L17_0016A9C0[] DATA_SECTION(D_L17_0016A9C0) = {
#include "data_inc/l17/D_L17_0016A9C0.inc"
};

int fleet_render_setup_packet_default[] DATA_SECTION(D_L17_0016D100) = {
#include "data_inc/l17/D_L17_0016D100.inc"
};

u32 fleet_cutscene_state[161] DATA_SECTION(D_L17_0016D1E0) = {0};

float fleet_view_far_clip[3] DATA_SECTION(D_L17_0016D464) = {0};

float fleet_view_tan_half_fov[420] DATA_SECTION(D_L17_0016D470) = {0};

LevelTextureRow fleet_effect_textures[] DATA_SECTION(D_L17_0016DB00) = {
#include "data_inc/l17/D_L17_0016DB00.inc"
};

u8 D_L17_00170000 DATA_SECTION(D_L17_00170000) = 0;

u8 D_L17_00170001[2] DATA_SECTION(D_L17_00170001) = {0};

u8 D_L17_00170003[4] DATA_SECTION(D_L17_00170003) = {0};

u8 D_L17_00170007[8] DATA_SECTION(D_L17_00170007) = {0};

u8 D_L17_0017000F[3] DATA_SECTION(D_L17_0017000F) = {0};

u8 D_L17_00170012[3] DATA_SECTION(D_L17_00170012) = {0};

u8 D_L17_00170015[2] DATA_SECTION(D_L17_00170015) = {0};

u8 D_L17_00170017[2] DATA_SECTION(D_L17_00170017) = {0};

u8 D_L17_00170019[9] DATA_SECTION(D_L17_00170019) = {0};

u8 D_L17_00170022[31] DATA_SECTION(D_L17_00170022) = {0};

u8 D_L17_00170041[] DATA_SECTION(D_L17_00170041) = {
#include "data_inc/l17/D_L17_00170041.inc"
};

u32 fleet_coll_hit[6] DATA_SECTION(D_L17_001747C0) = {0};

u32 fleet_coll_hit_moby[2] DATA_SECTION(D_L17_001747D8) = {0};

u32 fleet_coll_hit_point[4136] DATA_SECTION(D_L17_001747E0) = {0};

int *fleet_coll_sphere_moby_hits[128] DATA_SECTION(D_L17_00178880) = {0};

u32 fleet_moby_hits[] DATA_SECTION(D_L17_00178A80) = {
#include "data_inc/l17/D_L17_00178A80.inc"
};

HelpState fleet_help_popup_state[] DATA_SECTION(D_L17_00179D90) = {
#include "data_inc/l17/D_L17_00179D90.inc"
};

HeroIdleFidget fleet_idle_fidgets[] DATA_SECTION(D_L17_0017A210) = {
#include "data_inc/l17/D_L17_0017A210.inc"
};

u32 fleet_item_defs[] DATA_SECTION(D_L17_0017A440) = {
#include "data_inc/l17/D_L17_0017A440.inc"
};

u32 fleet_hero_joint_eases[24] DATA_SECTION(D_L17_0017B000) = {0};

u32 fleet_hero_lean_angles[] DATA_SECTION(D_L17_0017B060) = {
#include "data_inc/l17/D_L17_0017B060.inc"
};

HeroAttack fleet_attack_records[] DATA_SECTION(D_L17_0017C5A8) = {
#include "data_inc/l17/D_L17_0017C5A8.inc"
};
DATA_ALIGNMENT(D_L17_0017C5A8, u32);

float fleet_hero_speed_steps[] DATA_SECTION(D_L17_0017C738) = {
#include "data_inc/l17/D_L17_0017C738.inc"
};

float fleet_hero_speed_steps_3[] DATA_SECTION(D_L17_0017C744) = {
#include "data_inc/l17/D_L17_0017C744.inc"
};

u32 fleet_hero_run_jump_anim_ids[] DATA_SECTION(D_L17_0017C758) = {
#include "data_inc/l17/D_L17_0017C758.inc"
};

float fleet_hero_anim_blend_curves[] DATA_SECTION(D_L17_0017C770) = {
#include "data_inc/l17/D_L17_0017C770.inc"
};

HeroVelocityKey fleet_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L17_0017C8A0) = {
#include "data_inc/l17/D_L17_0017C8A0.inc"
};
DATA_ALIGNMENT(D_L17_0017C8A0, u32);

HeroVelocityKey fleet_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L17_0017C8E0) = {
#include "data_inc/l17/D_L17_0017C8E0.inc"
};

u32 fleet_hero_swim_speed_by_frame[] DATA_SECTION(D_L17_0017C940) = {
#include "data_inc/l17/D_L17_0017C940.inc"
};

HudRingSlot D_L17_0017E440[] DATA_SECTION(D_L17_0017E440) = {
#include "data_inc/l17/D_L17_0017E440.inc"
};

u32 D_L17_0017E520[] DATA_SECTION(D_L17_0017E520) = {
#include "data_inc/l17/D_L17_0017E520.inc"
};

u32 D_L17_00180000 DATA_SECTION(D_L17_00180000) = 0;

u8 D_L17_00180004 DATA_SECTION(D_L17_00180004) = 0;

u8 D_L17_00180005[3] DATA_SECTION(D_L17_00180005) = {0};

u16 D_L17_00180008[3] DATA_SECTION(D_L17_00180008) = {0};

u8 D_L17_0018000E[5] DATA_SECTION(D_L17_0018000E) = {0};

u8 D_L17_00180013[5] DATA_SECTION(D_L17_00180013) = {0};

u16 D_L17_00180018 DATA_SECTION(D_L17_00180018) = 0;

u16 D_L17_0018001A[4] DATA_SECTION(D_L17_0018001A) = {0};

u16 D_L17_00180022[11] DATA_SECTION(D_L17_00180022) = {0};

u32 D_L17_00180038[] DATA_SECTION(D_L17_00180038) = {
#include "data_inc/l17/D_L17_00180038.inc"
};

Mission D_L17_001855C0[] DATA_SECTION(D_L17_001855C0) = {
#include "data_inc/l17/D_L17_001855C0.inc"
};

MapIcon D_L17_00185610[] DATA_SECTION(D_L17_00185610) = {
#include "data_inc/l17/D_L17_00185610.inc"
};

Mission D_L17_00185660[] DATA_SECTION(D_L17_00185660) = {
#include "data_inc/l17/D_L17_00185660.inc"
};

MapIcon D_L17_00185728[] DATA_SECTION(D_L17_00185728) = {
#include "data_inc/l17/D_L17_00185728.inc"
};

Mission D_L17_001857F0[] DATA_SECTION(D_L17_001857F0) = {
#include "data_inc/l17/D_L17_001857F0.inc"
};

MapIcon D_L17_001858E0[] DATA_SECTION(D_L17_001858E0) = {
#include "data_inc/l17/D_L17_001858E0.inc"
};

Mission D_L17_001859F8[] DATA_SECTION(D_L17_001859F8) = {
#include "data_inc/l17/D_L17_001859F8.inc"
};

MapIcon D_L17_00185B60[] DATA_SECTION(D_L17_00185B60) = {
#include "data_inc/l17/D_L17_00185B60.inc"
};

Mission D_L17_00185D68[] DATA_SECTION(D_L17_00185D68) = {
#include "data_inc/l17/D_L17_00185D68.inc"
};

MapIcon D_L17_00185DE0[] DATA_SECTION(D_L17_00185DE0) = {
#include "data_inc/l17/D_L17_00185DE0.inc"
};

Mission D_L17_00185E80[] DATA_SECTION(D_L17_00185E80) = {
#include "data_inc/l17/D_L17_00185E80.inc"
};

MapIcon D_L17_00185F70[] DATA_SECTION(D_L17_00185F70) = {
#include "data_inc/l17/D_L17_00185F70.inc"
};

Mission D_L17_00186088[] DATA_SECTION(D_L17_00186088) = {
#include "data_inc/l17/D_L17_00186088.inc"
};

MapIcon D_L17_001861C8[] DATA_SECTION(D_L17_001861C8) = {
#include "data_inc/l17/D_L17_001861C8.inc"
};

Mission D_L17_001862E0[] DATA_SECTION(D_L17_001862E0) = {
#include "data_inc/l17/D_L17_001862E0.inc"
};

MapIcon D_L17_00186380[] DATA_SECTION(D_L17_00186380) = {
#include "data_inc/l17/D_L17_00186380.inc"
};

Mission D_L17_00186420[] DATA_SECTION(D_L17_00186420) = {
#include "data_inc/l17/D_L17_00186420.inc"
};

MapIcon D_L17_00186560[] DATA_SECTION(D_L17_00186560) = {
#include "data_inc/l17/D_L17_00186560.inc"
};

Mission D_L17_001866C8[] DATA_SECTION(D_L17_001866C8) = {
#include "data_inc/l17/D_L17_001866C8.inc"
};

MapIcon D_L17_00186718[] DATA_SECTION(D_L17_00186718) = {
#include "data_inc/l17/D_L17_00186718.inc"
};

Mission D_L17_00186790[] DATA_SECTION(D_L17_00186790) = {
#include "data_inc/l17/D_L17_00186790.inc"
};

MapIcon D_L17_00186920[] DATA_SECTION(D_L17_00186920) = {
#include "data_inc/l17/D_L17_00186920.inc"
};

Mission D_L17_00186A60[] DATA_SECTION(D_L17_00186A60) = {
#include "data_inc/l17/D_L17_00186A60.inc"
};

MapIcon D_L17_00186BC8[] DATA_SECTION(D_L17_00186BC8) = {
#include "data_inc/l17/D_L17_00186BC8.inc"
};

Mission D_L17_00186D58[] DATA_SECTION(D_L17_00186D58) = {
#include "data_inc/l17/D_L17_00186D58.inc"
};

MapIcon D_L17_00186E48[] DATA_SECTION(D_L17_00186E48) = {
#include "data_inc/l17/D_L17_00186E48.inc"
};

Mission D_L17_00186F38[] DATA_SECTION(D_L17_00186F38) = {
#include "data_inc/l17/D_L17_00186F38.inc"
};

MapIcon D_L17_00186FB0[] DATA_SECTION(D_L17_00186FB0) = {
#include "data_inc/l17/D_L17_00186FB0.inc"
};

Mission D_L17_00187050[] DATA_SECTION(D_L17_00187050) = {
#include "data_inc/l17/D_L17_00187050.inc"
};

MapIcon D_L17_00187190[] DATA_SECTION(D_L17_00187190) = {
#include "data_inc/l17/D_L17_00187190.inc"
};

Mission D_L17_001872A8[] DATA_SECTION(D_L17_001872A8) = {
#include "data_inc/l17/D_L17_001872A8.inc"
};

MapIcon D_L17_001873C0[] DATA_SECTION(D_L17_001873C0) = {
#include "data_inc/l17/D_L17_001873C0.inc"
};

Mission D_L17_001874B0[] DATA_SECTION(D_L17_001874B0) = {
#include "data_inc/l17/D_L17_001874B0.inc"
};

MapIcon D_L17_001875C8[] DATA_SECTION(D_L17_001875C8) = {
#include "data_inc/l17/D_L17_001875C8.inc"
};

Mission D_L17_00187690[] DATA_SECTION(D_L17_00187690) = {
#include "data_inc/l17/D_L17_00187690.inc"
};

MapIcon D_L17_00187708[] DATA_SECTION(D_L17_00187708) = {
#include "data_inc/l17/D_L17_00187708.inc"
};

Mission D_L17_001877A8[] DATA_SECTION(D_L17_001877A8) = {
#include "data_inc/l17/D_L17_001877A8.inc"
};

u32 D_L17_001877F8[] DATA_SECTION(D_L17_001877F8) = {
#include "data_inc/l17/D_L17_001877F8.inc"
};

u32 D_L17_0018FFE8[5] DATA_SECTION(D_L17_0018FFE8) = {0};

u32 D_L17_0018FFFC DATA_SECTION(D_L17_0018FFFC) = 0;

u16 D_L17_00190000 DATA_SECTION(D_L17_00190000) = 0;

u8 D_L17_00190002[3] DATA_SECTION(D_L17_00190002) = {0};

u8 D_L17_00190005 DATA_SECTION(D_L17_00190005) = 0;

u8 D_L17_00190006[7] DATA_SECTION(D_L17_00190006) = {0};

u8 D_L17_0019000D[7] DATA_SECTION(D_L17_0019000D) = {0};

u8 D_L17_00190014[3] DATA_SECTION(D_L17_00190014) = {0};

u8 D_L17_00190017[2] DATA_SECTION(D_L17_00190017) = {0};

u8 D_L17_00190019[8] DATA_SECTION(D_L17_00190019) = {0};

u8 D_L17_00190021[15] DATA_SECTION(D_L17_00190021) = {0};

u8 D_L17_00190030[9] DATA_SECTION(D_L17_00190030) = {0};

u8 D_L17_00190039[5336] DATA_SECTION(D_L17_00190039) = {0};

u8 D_L17_00191511[60143] DATA_SECTION(D_L17_00191511) = {0};

u16 D_L17_001A0000[3] DATA_SECTION(D_L17_001A0000) = {0};

u8 D_L17_001A0006[3] DATA_SECTION(D_L17_001A0006) = {0};

u8 D_L17_001A0009[8] DATA_SECTION(D_L17_001A0009) = {0};

u8 D_L17_001A0011[9] DATA_SECTION(D_L17_001A0011) = {0};

u16 D_L17_001A001A DATA_SECTION(D_L17_001A001A) = 0;

u32 D_L17_001A001C[2] DATA_SECTION(D_L17_001A001C) = {0};

u8 D_L17_001A0024 DATA_SECTION(D_L17_001A0024) = 0;

u8 D_L17_001A0025[10] DATA_SECTION(D_L17_001A0025) = {0};

u8 D_L17_001A002F[50193] DATA_SECTION(D_L17_001A002F) = {0};

u32 fleet_moby_groups[3824] DATA_SECTION(D_L17_001AC440) = {0};

u16 D_L17_001B0000 DATA_SECTION(D_L17_001B0000) = 0;

u8 D_L17_001B0002[5] DATA_SECTION(D_L17_001B0002) = {0};

u8 D_L17_001B0007[4] DATA_SECTION(D_L17_001B0007) = {0};

u8 D_L17_001B000B[14] DATA_SECTION(D_L17_001B000B) = {0};

u8 D_L17_001B0019[2] DATA_SECTION(D_L17_001B0019) = {0};

u8 D_L17_001B001B[5] DATA_SECTION(D_L17_001B001B) = {0};

u16 D_L17_001B0020[3] DATA_SECTION(D_L17_001B0020) = {0};

u16 D_L17_001B0026[] DATA_SECTION(D_L17_001B0026) = {
#include "data_inc/l17/D_L17_001B0026.inc"
};

u32 fleet_paths[240] DATA_SECTION(D_L17_001B10B0) = {0};

u32 D_L17_001B1470[] DATA_SECTION(D_L17_001B1470) = {
#include "data_inc/l17/D_L17_001B1470.inc"
};

u32 D_L17_001B1500[] DATA_SECTION(D_L17_001B1500) = {
#include "data_inc/l17/D_L17_001B1500.inc"
};

u32 D_L17_001B1590[] DATA_SECTION(D_L17_001B1590) = {
#include "data_inc/l17/D_L17_001B1590.inc"
};

u32 D_L17_001B15E8[] DATA_SECTION(D_L17_001B15E8) = {
#include "data_inc/l17/D_L17_001B15E8.inc"
};

u32 D_L17_001B1640[] DATA_SECTION(D_L17_001B1640) = {
#include "data_inc/l17/D_L17_001B1640.inc"
};

u32 D_L17_001B1698[] DATA_SECTION(D_L17_001B1698) = {
#include "data_inc/l17/D_L17_001B1698.inc"
};

u32 D_L17_001B16F0[] DATA_SECTION(D_L17_001B16F0) = {
#include "data_inc/l17/D_L17_001B16F0.inc"
};

u32 D_L17_001B1760[] DATA_SECTION(D_L17_001B1760) = {
#include "data_inc/l17/D_L17_001B1760.inc"
};

u32 D_L17_001B17D0[] DATA_SECTION(D_L17_001B17D0) = {
#include "data_inc/l17/D_L17_001B17D0.inc"
};

u32 D_L17_001B1860[] DATA_SECTION(D_L17_001B1860) = {
#include "data_inc/l17/D_L17_001B1860.inc"
};

u32 D_L17_001B1908[] DATA_SECTION(D_L17_001B1908) = {
#include "data_inc/l17/D_L17_001B1908.inc"
};

u32 D_L17_001B1998[] DATA_SECTION(D_L17_001B1998) = {
#include "data_inc/l17/D_L17_001B1998.inc"
};

u32 D_L17_001B19F0[] DATA_SECTION(D_L17_001B19F0) = {
#include "data_inc/l17/D_L17_001B19F0.inc"
};

u32 D_L17_001B1A60[] DATA_SECTION(D_L17_001B1A60) = {
#include "data_inc/l17/D_L17_001B1A60.inc"
};

u32 D_L17_001B1AF0[] DATA_SECTION(D_L17_001B1AF0) = {
#include "data_inc/l17/D_L17_001B1AF0.inc"
};

u32 D_L17_001B1B80[] DATA_SECTION(D_L17_001B1B80) = {
#include "data_inc/l17/D_L17_001B1B80.inc"
};

u32 D_L17_001B1BD8[] DATA_SECTION(D_L17_001B1BD8) = {
#include "data_inc/l17/D_L17_001B1BD8.inc"
};

u32 D_L17_001B1C30[] DATA_SECTION(D_L17_001B1C30) = {
#include "data_inc/l17/D_L17_001B1C30.inc"
};

u32 D_L17_001B1C88[] DATA_SECTION(D_L17_001B1C88) = {
#include "data_inc/l17/D_L17_001B1C88.inc"
};

u32 D_L17_001B1CE0[] DATA_SECTION(D_L17_001B1CE0) = {
#include "data_inc/l17/D_L17_001B1CE0.inc"
};

u32 D_L17_001B1D00[] DATA_SECTION(D_L17_001B1D00) = {
#include "data_inc/l17/D_L17_001B1D00.inc"
};

u32 D_L17_001B1D90[] DATA_SECTION(D_L17_001B1D90) = {
#include "data_inc/l17/D_L17_001B1D90.inc"
};

u32 D_L17_001B1E20[] DATA_SECTION(D_L17_001B1E20) = {
#include "data_inc/l17/D_L17_001B1E20.inc"
};

u32 D_L17_001B1E58[] DATA_SECTION(D_L17_001B1E58) = {
#include "data_inc/l17/D_L17_001B1E58.inc"
};

u32 D_L17_001B1E78[] DATA_SECTION(D_L17_001B1E78) = {
#include "data_inc/l17/D_L17_001B1E78.inc"
};

u32 D_L17_001B1F08[] DATA_SECTION(D_L17_001B1F08) = {
#include "data_inc/l17/D_L17_001B1F08.inc"
};

u32 D_L17_001B1F60[] DATA_SECTION(D_L17_001B1F60) = {
#include "data_inc/l17/D_L17_001B1F60.inc"
};

u32 D_L17_001B1FB8[] DATA_SECTION(D_L17_001B1FB8) = {
#include "data_inc/l17/D_L17_001B1FB8.inc"
};

u32 D_L17_001B2010[] DATA_SECTION(D_L17_001B2010) = {
#include "data_inc/l17/D_L17_001B2010.inc"
};

u32 D_L17_001B2068[] DATA_SECTION(D_L17_001B2068) = {
#include "data_inc/l17/D_L17_001B2068.inc"
};

u32 D_L17_001B20C0[] DATA_SECTION(D_L17_001B20C0) = {
#include "data_inc/l17/D_L17_001B20C0.inc"
};

u32 D_L17_001B2118[] DATA_SECTION(D_L17_001B2118) = {
#include "data_inc/l17/D_L17_001B2118.inc"
};

u32 D_L17_001B2170[] DATA_SECTION(D_L17_001B2170) = {
#include "data_inc/l17/D_L17_001B2170.inc"
};

u32 D_L17_001B21C8[] DATA_SECTION(D_L17_001B21C8) = {
#include "data_inc/l17/D_L17_001B21C8.inc"
};

u32 D_L17_001B2220[] DATA_SECTION(D_L17_001B2220) = {
#include "data_inc/l17/D_L17_001B2220.inc"
};

u32 fleet_part_type53_textures[] DATA_SECTION(D_L17_001B2D54) = {
#include "data_inc/l17/D_L17_001B2D54.inc"
};

u32 D_L17_001B2FF8[] DATA_SECTION(D_L17_001B2FF8) = {
#include "data_inc/l17/D_L17_001B2FF8.inc"
};

MenuTextItem D_L17_001B3078[] DATA_SECTION(D_L17_001B3078) = {
#include "data_inc/l17/D_L17_001B3078.inc"
};
DATA_ALIGNMENT(D_L17_001B3078, u32);

MenuListScreen D_L17_001B30A0 DATA_SECTION(D_L17_001B30A0) = {
#include "data_inc/l17/D_L17_001B30A0.inc"
};

char D_L17_001B30F0[24] DATA_SECTION(D_L17_001B30F0) =
#include "data_inc/l17/D_L17_001B30F0.inc"
    ;

MenuTextItem D_L17_001B3108[] DATA_SECTION(D_L17_001B3108) = {
#include "data_inc/l17/D_L17_001B3108.inc"
};

MenuListScreen D_L17_001B3138 DATA_SECTION(D_L17_001B3138) = {
#include "data_inc/l17/D_L17_001B3138.inc"
};

MenuPage D_L17_001B3188 DATA_SECTION(D_L17_001B3188) = {
#include "data_inc/l17/D_L17_001B3188.inc"
};

MenuTextItem D_L17_001B3210[] DATA_SECTION(D_L17_001B3210) = {
#include "data_inc/l17/D_L17_001B3210.inc"
};

MenuTextItem D_L17_001B3228[] DATA_SECTION(D_L17_001B3228) = {
#include "data_inc/l17/D_L17_001B3228.inc"
};

MenuTextItem D_L17_001B3240[] DATA_SECTION(D_L17_001B3240) = {
#include "data_inc/l17/D_L17_001B3240.inc"
};

MenuTextItem D_L17_001B3258[] DATA_SECTION(D_L17_001B3258) = {
#include "data_inc/l17/D_L17_001B3258.inc"
};

MenuTextItem D_L17_001B3270[] DATA_SECTION(D_L17_001B3270) = {
#include "data_inc/l17/D_L17_001B3270.inc"
};

MenuTextItem D_L17_001B3288[] DATA_SECTION(D_L17_001B3288) = {
#include "data_inc/l17/D_L17_001B3288.inc"
};

MenuTextItem D_L17_001B32A0[] DATA_SECTION(D_L17_001B32A0) = {
#include "data_inc/l17/D_L17_001B32A0.inc"
};

MenuListScreen D_L17_001B32B8 DATA_SECTION(D_L17_001B32B8) = {
#include "data_inc/l17/D_L17_001B32B8.inc"
};

MenuListScreen D_L17_001B3308 DATA_SECTION(D_L17_001B3308) = {
#include "data_inc/l17/D_L17_001B3308.inc"
};

MenuListScreen D_L17_001B3358 DATA_SECTION(D_L17_001B3358) = {
#include "data_inc/l17/D_L17_001B3358.inc"
};

MenuListScreen D_L17_001B33A8 DATA_SECTION(D_L17_001B33A8) = {
#include "data_inc/l17/D_L17_001B33A8.inc"
};

MenuListScreen D_L17_001B33F8 DATA_SECTION(D_L17_001B33F8) = {
#include "data_inc/l17/D_L17_001B33F8.inc"
};

MenuListScreen D_L17_001B3448 DATA_SECTION(D_L17_001B3448) = {
#include "data_inc/l17/D_L17_001B3448.inc"
};

MenuListScreen D_L17_001B3498 DATA_SECTION(D_L17_001B3498) = {
#include "data_inc/l17/D_L17_001B3498.inc"
};

MenuPage D_L17_001B34E8 DATA_SECTION(D_L17_001B34E8) = {
#include "data_inc/l17/D_L17_001B34E8.inc"
};

MenuLabelScreen D_L17_001B3570 DATA_SECTION(D_L17_001B3570) = {
#include "data_inc/l17/D_L17_001B3570.inc"
};

MenuLabelScreen D_L17_001B35C8 DATA_SECTION(D_L17_001B35C8) = {
#include "data_inc/l17/D_L17_001B35C8.inc"
};

MenuLabelScreen D_L17_001B3620 DATA_SECTION(D_L17_001B3620) = {
#include "data_inc/l17/D_L17_001B3620.inc"
};

MenuLabelScreen D_L17_001B3678 DATA_SECTION(D_L17_001B3678) = {
#include "data_inc/l17/D_L17_001B3678.inc"
};

MenuLabelScreen D_L17_001B36D0 DATA_SECTION(D_L17_001B36D0) = {
#include "data_inc/l17/D_L17_001B36D0.inc"
};

MenuLabelScreen D_L17_001B3728 DATA_SECTION(D_L17_001B3728) = {
#include "data_inc/l17/D_L17_001B3728.inc"
};

u32 D_L17_001B3780[] DATA_SECTION(D_L17_001B3780) = {
#include "data_inc/l17/D_L17_001B3780.inc"
};

u32 D_L17_001B37E8[] DATA_SECTION(D_L17_001B37E8) = {
#include "data_inc/l17/D_L17_001B37E8.inc"
};

u32 D_L17_001B3850[] DATA_SECTION(D_L17_001B3850) = {
#include "data_inc/l17/D_L17_001B3850.inc"
};

u32 D_L17_001B38B8[] DATA_SECTION(D_L17_001B38B8) = {
#include "data_inc/l17/D_L17_001B38B8.inc"
};

MenuGridCell D_L17_001B3920[] DATA_SECTION(D_L17_001B3920) = {
#include "data_inc/l17/D_L17_001B3920.inc"
};
DATA_ALIGNMENT(D_L17_001B3920, u32);

MenuGridCell D_L17_001B3960[] DATA_SECTION(D_L17_001B3960) = {
#include "data_inc/l17/D_L17_001B3960.inc"
};
DATA_ALIGNMENT(D_L17_001B3960, u16);

MenuGridCell D_L17_001B3980[] DATA_SECTION(D_L17_001B3980) = {
#include "data_inc/l17/D_L17_001B3980.inc"
};
DATA_ALIGNMENT(D_L17_001B3980, u16);

MenuGridCell D_L17_001B39A0[] DATA_SECTION(D_L17_001B39A0) = {
#include "data_inc/l17/D_L17_001B39A0.inc"
};
DATA_ALIGNMENT(D_L17_001B39A0, u32);

MenuPage D_L17_001B39B8 DATA_SECTION(D_L17_001B39B8) = {
#include "data_inc/l17/D_L17_001B39B8.inc"
};

MenuLabelScreen D_L17_001B3A40 DATA_SECTION(D_L17_001B3A40) = {
#include "data_inc/l17/D_L17_001B3A40.inc"
};

u32 D_L17_001B3A98[] DATA_SECTION(D_L17_001B3A98) = {
#include "data_inc/l17/D_L17_001B3A98.inc"
};

u32 D_L17_001B3B58[] DATA_SECTION(D_L17_001B3B58) = {
#include "data_inc/l17/D_L17_001B3B58.inc"
};

u32 D_L17_001B3C80[] DATA_SECTION(D_L17_001B3C80) = {
#include "data_inc/l17/D_L17_001B3C80.inc"
};

u32 D_L17_001B3D40[] DATA_SECTION(D_L17_001B3D40) = {
#include "data_inc/l17/D_L17_001B3D40.inc"
};

MenuTextItem D_L17_001B3DA8[] DATA_SECTION(D_L17_001B3DA8) = {
#include "data_inc/l17/D_L17_001B3DA8.inc"
};
DATA_ALIGNMENT(D_L17_001B3DA8, u32);

MenuListScreen D_L17_001B3DD0 DATA_SECTION(D_L17_001B3DD0) = {
#include "data_inc/l17/D_L17_001B3DD0.inc"
};

MenuGridCell D_L17_001B3E20[] DATA_SECTION(D_L17_001B3E20) = {
#include "data_inc/l17/D_L17_001B3E20.inc"
};
DATA_ALIGNMENT(D_L17_001B3E20, u16);

MenuPage D_L17_001B3EB8 DATA_SECTION(D_L17_001B3EB8) = {
#include "data_inc/l17/D_L17_001B3EB8.inc"
};

MenuLabelScreen D_L17_001B3F40 DATA_SECTION(D_L17_001B3F40) = {
#include "data_inc/l17/D_L17_001B3F40.inc"
};

u32 D_L17_001B3F98[] DATA_SECTION(D_L17_001B3F98) = {
#include "data_inc/l17/D_L17_001B3F98.inc"
};

u32 D_L17_001B4000[] DATA_SECTION(D_L17_001B4000) = {
#include "data_inc/l17/D_L17_001B4000.inc"
};

u32 D_L17_001B4068[] DATA_SECTION(D_L17_001B4068) = {
#include "data_inc/l17/D_L17_001B4068.inc"
};

MenuPage D_L17_001B4118 DATA_SECTION(D_L17_001B4118) = {
#include "data_inc/l17/D_L17_001B4118.inc"
};

MenuLabelScreen D_L17_001B41A0 DATA_SECTION(D_L17_001B41A0) = {
#include "data_inc/l17/D_L17_001B41A0.inc"
};

MenuLabelScreen D_L17_001B41F8 DATA_SECTION(D_L17_001B41F8) = {
#include "data_inc/l17/D_L17_001B41F8.inc"
};

u32 D_L17_001B4250[] DATA_SECTION(D_L17_001B4250) = {
#include "data_inc/l17/D_L17_001B4250.inc"
};

u32 D_L17_001B42B8[] DATA_SECTION(D_L17_001B42B8) = {
#include "data_inc/l17/D_L17_001B42B8.inc"
};

u32 D_L17_001B4320[] DATA_SECTION(D_L17_001B4320) = {
#include "data_inc/l17/D_L17_001B4320.inc"
};

MenuStreamScreen D_L17_001B4400 DATA_SECTION(D_L17_001B4400) = {
#include "data_inc/l17/D_L17_001B4400.inc"
};

MenuLabelScreen D_L17_001B4468 DATA_SECTION(D_L17_001B4468) = {
#include "data_inc/l17/D_L17_001B4468.inc"
};

u32 D_L17_001B44C0[] DATA_SECTION(D_L17_001B44C0) = {
#include "data_inc/l17/D_L17_001B44C0.inc"
};

MenuLabelScreen D_L17_001B4540 DATA_SECTION(D_L17_001B4540) = {
#include "data_inc/l17/D_L17_001B4540.inc"
};

MenuPage D_L17_001B4598 DATA_SECTION(D_L17_001B4598) = {
#include "data_inc/l17/D_L17_001B4598.inc"
};

MenuStreamScreen D_L17_001B4620 DATA_SECTION(D_L17_001B4620) = {
#include "data_inc/l17/D_L17_001B4620.inc"
};

MenuLabelScreen D_L17_001B4688 DATA_SECTION(D_L17_001B4688) = {
#include "data_inc/l17/D_L17_001B4688.inc"
};

MenuTextItem D_L17_001B46E0[] DATA_SECTION(D_L17_001B46E0) = {
#include "data_inc/l17/D_L17_001B46E0.inc"
};

u32 D_L17_001B4728[] DATA_SECTION(D_L17_001B4728) = {
#include "data_inc/l17/D_L17_001B4728.inc"
};

MenuLabelScreen D_L17_001B4740 DATA_SECTION(D_L17_001B4740) = {
#include "data_inc/l17/D_L17_001B4740.inc"
};

MenuListScreen D_L17_001B4798 DATA_SECTION(D_L17_001B4798) = {
#include "data_inc/l17/D_L17_001B4798.inc"
};

MenuTextItem D_L17_001B47E8[] DATA_SECTION(D_L17_001B47E8) = {
#include "data_inc/l17/D_L17_001B47E8.inc"
};
DATA_ALIGNMENT(D_L17_001B47E8, u32);

MenuListScreen D_L17_001B4810 DATA_SECTION(D_L17_001B4810) = {
#include "data_inc/l17/D_L17_001B4810.inc"
};

MenuPage D_L17_001B4860 DATA_SECTION(D_L17_001B4860) = {
#include "data_inc/l17/D_L17_001B4860.inc"
};

MenuLabelScreen D_L17_001B48E8 DATA_SECTION(D_L17_001B48E8) = {
#include "data_inc/l17/D_L17_001B48E8.inc"
};

MenuTextItem D_L17_001B4940[] DATA_SECTION(D_L17_001B4940) = {
#include "data_inc/l17/D_L17_001B4940.inc"
};
DATA_ALIGNMENT(D_L17_001B4940, u32);

MenuListScreen D_L17_001B5058 DATA_SECTION(D_L17_001B5058) = {
#include "data_inc/l17/D_L17_001B5058.inc"
};

MenuLabelScreen D_L17_001B50A8 DATA_SECTION(D_L17_001B50A8) = {
#include "data_inc/l17/D_L17_001B50A8.inc"
};

MenuPage D_L17_001B5100 DATA_SECTION(D_L17_001B5100) = {
#include "data_inc/l17/D_L17_001B5100.inc"
};

MenuLabelScreen D_L17_001B5188 DATA_SECTION(D_L17_001B5188) = {
#include "data_inc/l17/D_L17_001B5188.inc"
};

u32 D_L17_001B51E0[] DATA_SECTION(D_L17_001B51E0) = {
#include "data_inc/l17/D_L17_001B51E0.inc"
};

MenuPage D_L17_001B5248 DATA_SECTION(D_L17_001B5248) = {
#include "data_inc/l17/D_L17_001B5248.inc"
};

MenuLabelScreen D_L17_001B52D0 DATA_SECTION(D_L17_001B52D0) = {
#include "data_inc/l17/D_L17_001B52D0.inc"
};

u32 D_L17_001B5328[] DATA_SECTION(D_L17_001B5328) = {
#include "data_inc/l17/D_L17_001B5328.inc"
};

MenuListScreen D_L17_001B5440 DATA_SECTION(D_L17_001B5440) = {
#include "data_inc/l17/D_L17_001B5440.inc"
};

MenuStreamScreen D_L17_001B5490 DATA_SECTION(D_L17_001B5490) = {
#include "data_inc/l17/D_L17_001B5490.inc"
};

MenuLabelScreen D_L17_001B54F8 DATA_SECTION(D_L17_001B54F8) = {
#include "data_inc/l17/D_L17_001B54F8.inc"
};

MenuPage D_L17_001B5550 DATA_SECTION(D_L17_001B5550) = {
#include "data_inc/l17/D_L17_001B5550.inc"
};

MenuLabelScreen D_L17_001B55D8 DATA_SECTION(D_L17_001B55D8) = {
#include "data_inc/l17/D_L17_001B55D8.inc"
};

MenuStreamScreen D_L17_001B5630 DATA_SECTION(D_L17_001B5630) = {
#include "data_inc/l17/D_L17_001B5630.inc"
};

MenuTextItem D_L17_001B5698[] DATA_SECTION(D_L17_001B5698) = {
#include "data_inc/l17/D_L17_001B5698.inc"
};

MenuListScreen D_L17_001B56F8 DATA_SECTION(D_L17_001B56F8) = {
#include "data_inc/l17/D_L17_001B56F8.inc"
};

u32 D_L17_001B5748[] DATA_SECTION(D_L17_001B5748) = {
#include "data_inc/l17/D_L17_001B5748.inc"
};

MenuLabelScreen D_L17_001B5768 DATA_SECTION(D_L17_001B5768) = {
#include "data_inc/l17/D_L17_001B5768.inc"
};

MenuPage D_L17_001B57C0 DATA_SECTION(D_L17_001B57C0) = {
#include "data_inc/l17/D_L17_001B57C0.inc"
};

MenuLabelScreen D_L17_001B5848 DATA_SECTION(D_L17_001B5848) = {
#include "data_inc/l17/D_L17_001B5848.inc"
};

u32 D_L17_001B58A0[] DATA_SECTION(D_L17_001B58A0) = {
#include "data_inc/l17/D_L17_001B58A0.inc"
};

u32 D_L17_001B58E0[] DATA_SECTION(D_L17_001B58E0) = {
#include "data_inc/l17/D_L17_001B58E0.inc"
};

MenuPage D_L17_001B5920 DATA_SECTION(D_L17_001B5920) = {
#include "data_inc/l17/D_L17_001B5920.inc"
};

MenuLabelScreen D_L17_001B59A8 DATA_SECTION(D_L17_001B59A8) = {
#include "data_inc/l17/D_L17_001B59A8.inc"
};

u32 D_L17_001B5A00[] DATA_SECTION(D_L17_001B5A00) = {
#include "data_inc/l17/D_L17_001B5A00.inc"
};

MenuStreamScreen D_L17_001B5A68 DATA_SECTION(D_L17_001B5A68) = {
#include "data_inc/l17/D_L17_001B5A68.inc"
};

MenuLabelScreen D_L17_001B5AD0 DATA_SECTION(D_L17_001B5AD0) = {
#include "data_inc/l17/D_L17_001B5AD0.inc"
};

u32 D_L17_001B5B28[] DATA_SECTION(D_L17_001B5B28) = {
#include "data_inc/l17/D_L17_001B5B28.inc"
};

u32 D_L17_001B5BE8[] DATA_SECTION(D_L17_001B5BE8) = {
#include "data_inc/l17/D_L17_001B5BE8.inc"
};

MenuPage D_L17_001B5CA8 DATA_SECTION(D_L17_001B5CA8) = {
#include "data_inc/l17/D_L17_001B5CA8.inc"
};

MenuLabelScreen D_L17_001B5D30 DATA_SECTION(D_L17_001B5D30) = {
#include "data_inc/l17/D_L17_001B5D30.inc"
};

u32 D_L17_001B5D88[] DATA_SECTION(D_L17_001B5D88) = {
#include "data_inc/l17/D_L17_001B5D88.inc"
};

MenuStreamScreen D_L17_001B5DF0 DATA_SECTION(D_L17_001B5DF0) = {
#include "data_inc/l17/D_L17_001B5DF0.inc"
};

MenuLabelScreen D_L17_001B5E58 DATA_SECTION(D_L17_001B5E58) = {
#include "data_inc/l17/D_L17_001B5E58.inc"
};

MenuLabelScreen D_L17_001B5EB0 DATA_SECTION(D_L17_001B5EB0) = {
#include "data_inc/l17/D_L17_001B5EB0.inc"
};

MenuPage D_L17_001B5F08 DATA_SECTION(D_L17_001B5F08) = {
#include "data_inc/l17/D_L17_001B5F08.inc"
};

MenuLabelScreen D_L17_001B5F90 DATA_SECTION(D_L17_001B5F90) = {
#include "data_inc/l17/D_L17_001B5F90.inc"
};

MenuTextItem D_L17_001B5FE8[] DATA_SECTION(D_L17_001B5FE8) = {
#include "data_inc/l17/D_L17_001B5FE8.inc"
};
DATA_ALIGNMENT(D_L17_001B5FE8, u32);

u32 D_L17_001B6010[] DATA_SECTION(D_L17_001B6010) = {
#include "data_inc/l17/D_L17_001B6010.inc"
};

MenuLabelScreen D_L17_001B60D8 DATA_SECTION(D_L17_001B60D8) = {
#include "data_inc/l17/D_L17_001B60D8.inc"
};

u32 D_L17_001B6130[] DATA_SECTION(D_L17_001B6130) = {
#include "data_inc/l17/D_L17_001B6130.inc"
};

u32 D_L17_001B6158[] DATA_SECTION(D_L17_001B6158) = {
#include "data_inc/l17/D_L17_001B6158.inc"
};

MenuPage D_L17_001B6198 DATA_SECTION(D_L17_001B6198) = {
#include "data_inc/l17/D_L17_001B6198.inc"
};

MenuLabelScreen D_L17_001B6220 DATA_SECTION(D_L17_001B6220) = {
#include "data_inc/l17/D_L17_001B6220.inc"
};

u32 D_L17_001B6278[] DATA_SECTION(D_L17_001B6278) = {
#include "data_inc/l17/D_L17_001B6278.inc"
};

MenuPage D_L17_001B62C8 DATA_SECTION(D_L17_001B62C8) = {
#include "data_inc/l17/D_L17_001B62C8.inc"
};

u32 D_L17_001B6350[] DATA_SECTION(D_L17_001B6350) = {
#include "data_inc/l17/D_L17_001B6350.inc"
};

MenuLabelScreen D_L17_001B63D8 DATA_SECTION(D_L17_001B63D8) = {
#include "data_inc/l17/D_L17_001B63D8.inc"
};

MenuLabelScreen D_L17_001B6430 DATA_SECTION(D_L17_001B6430) = {
#include "data_inc/l17/D_L17_001B6430.inc"
};

u32 D_L17_001B6488[] DATA_SECTION(D_L17_001B6488) = {
#include "data_inc/l17/D_L17_001B6488.inc"
};

u32 D_L17_001B64E0[] DATA_SECTION(D_L17_001B64E0) = {
#include "data_inc/l17/D_L17_001B64E0.inc"
};

u32 D_L17_001B6530[] DATA_SECTION(D_L17_001B6530) = {
#include "data_inc/l17/D_L17_001B6530.inc"
};

MenuTextItem D_L17_001B6580[] DATA_SECTION(D_L17_001B6580) = {
#include "data_inc/l17/D_L17_001B6580.inc"
};
DATA_ALIGNMENT(D_L17_001B6580, u32);

MenuListScreen D_L17_001B65A8 DATA_SECTION(D_L17_001B65A8) = {
#include "data_inc/l17/D_L17_001B65A8.inc"
};

MenuStreamScreen D_L17_001B65F8 DATA_SECTION(D_L17_001B65F8) = {
#include "data_inc/l17/D_L17_001B65F8.inc"
};

MenuPage D_L17_001B6660 DATA_SECTION(D_L17_001B6660) = {
#include "data_inc/l17/D_L17_001B6660.inc"
};

MenuLabelScreen D_L17_001B66E8 DATA_SECTION(D_L17_001B66E8) = {
#include "data_inc/l17/D_L17_001B66E8.inc"
};

u32 D_L17_001B6740[] DATA_SECTION(D_L17_001B6740) = {
#include "data_inc/l17/D_L17_001B6740.inc"
};

u32 D_L17_001B67A0[] DATA_SECTION(D_L17_001B67A0) = {
#include "data_inc/l17/D_L17_001B67A0.inc"
};

MenuPage D_L17_001B67E0 DATA_SECTION(D_L17_001B67E0) = {
#include "data_inc/l17/D_L17_001B67E0.inc"
};

u32 D_L17_001B6868[] DATA_SECTION(D_L17_001B6868) = {
#include "data_inc/l17/D_L17_001B6868.inc"
};

MenuPage D_L17_001B68B8 DATA_SECTION(D_L17_001B68B8) = {
#include "data_inc/l17/D_L17_001B68B8.inc"
};

MenuLabelScreen D_L17_001B6940 DATA_SECTION(D_L17_001B6940) = {
#include "data_inc/l17/D_L17_001B6940.inc"
};

MenuStreamScreen D_L17_001B6998 DATA_SECTION(D_L17_001B6998) = {
#include "data_inc/l17/D_L17_001B6998.inc"
};

u32 D_L17_001B6A00[] DATA_SECTION(D_L17_001B6A00) = {
#include "data_inc/l17/D_L17_001B6A00.inc"
};

u32 D_L17_001B6A60[] DATA_SECTION(D_L17_001B6A60) = {
#include "data_inc/l17/D_L17_001B6A60.inc"
};

u32 D_L17_001B6AC8[] DATA_SECTION(D_L17_001B6AC8) = {
#include "data_inc/l17/D_L17_001B6AC8.inc"
};

u32 D_L17_001B6B88[] DATA_SECTION(D_L17_001B6B88) = {
#include "data_inc/l17/D_L17_001B6B88.inc"
};

MenuLabelScreen D_L17_001B6BB0 DATA_SECTION(D_L17_001B6BB0) = {
#include "data_inc/l17/D_L17_001B6BB0.inc"
};

u32 D_L17_001B6C08[] DATA_SECTION(D_L17_001B6C08) = {
#include "data_inc/l17/D_L17_001B6C08.inc"
};

MenuLabelScreen D_L17_001B6C30 DATA_SECTION(D_L17_001B6C30) = {
#include "data_inc/l17/D_L17_001B6C30.inc"
};

MenuPage D_L17_001B6C88 DATA_SECTION(D_L17_001B6C88) = {
#include "data_inc/l17/D_L17_001B6C88.inc"
};

MenuStreamScreen D_L17_001B6D10 DATA_SECTION(D_L17_001B6D10) = {
#include "data_inc/l17/D_L17_001B6D10.inc"
};

u32 D_L17_001B6D78[] DATA_SECTION(D_L17_001B6D78) = {
#include "data_inc/l17/D_L17_001B6D78.inc"
};

u32 D_L17_001B6EB8[] DATA_SECTION(D_L17_001B6EB8) = {
#include "data_inc/l17/D_L17_001B6EB8.inc"
};

u32 D_L17_001B6F60[] DATA_SECTION(D_L17_001B6F60) = {
#include "data_inc/l17/D_L17_001B6F60.inc"
};

u32 D_L17_001B6F90[] DATA_SECTION(D_L17_001B6F90) = {
#include "data_inc/l17/D_L17_001B6F90.inc"
};

MenuListScreen D_L17_001B7080 DATA_SECTION(D_L17_001B7080) = {
#include "data_inc/l17/D_L17_001B7080.inc"
};

u32 D_L17_001B70D0[] DATA_SECTION(D_L17_001B70D0) = {
#include "data_inc/l17/D_L17_001B70D0.inc"
};

u32 D_L17_001B7150[] DATA_SECTION(D_L17_001B7150) = {
#include "data_inc/l17/D_L17_001B7150.inc"
};

u32 D_L17_001B71B8[] DATA_SECTION(D_L17_001B71B8) = {
#include "data_inc/l17/D_L17_001B71B8.inc"
};

u32 D_L17_001B7300[] DATA_SECTION(D_L17_001B7300) = {
#include "data_inc/l17/D_L17_001B7300.inc"
};

u32 D_L17_001B7350[] DATA_SECTION(D_L17_001B7350) = {
#include "data_inc/l17/D_L17_001B7350.inc"
};

MenuTextItem D_L17_001B73A8[] DATA_SECTION(D_L17_001B73A8) = {
#include "data_inc/l17/D_L17_001B73A8.inc"
};
DATA_ALIGNMENT(D_L17_001B73A8, u32);

MenuListScreen D_L17_001B73D0 DATA_SECTION(D_L17_001B73D0) = {
#include "data_inc/l17/D_L17_001B73D0.inc"
};

MenuPage D_L17_001B7420 DATA_SECTION(D_L17_001B7420) = {
#include "data_inc/l17/D_L17_001B7420.inc"
};

MenuLabelScreen D_L17_001B74A8 DATA_SECTION(D_L17_001B74A8) = {
#include "data_inc/l17/D_L17_001B74A8.inc"
};

MenuTextItem D_L17_001B7500[] DATA_SECTION(D_L17_001B7500) = {
#include "data_inc/l17/D_L17_001B7500.inc"
};

int D_L17_001B7578[] DATA_SECTION(D_L17_001B7578) = {
#include "data_inc/l17/D_L17_001B7578.inc"
};

MenuLabelScreen D_L17_001B75A0 DATA_SECTION(D_L17_001B75A0) = {
#include "data_inc/l17/D_L17_001B75A0.inc"
};

MenuListScreen D_L17_001B75F8 DATA_SECTION(D_L17_001B75F8) = {
#include "data_inc/l17/D_L17_001B75F8.inc"
};

u32 D_L17_001B7648[] DATA_SECTION(D_L17_001B7648) = {
#include "data_inc/l17/D_L17_001B7648.inc"
};

MenuLabelScreen D_L17_001B77C0 DATA_SECTION(D_L17_001B77C0) = {
#include "data_inc/l17/D_L17_001B77C0.inc"
};

u32 D_L17_001B7818[] DATA_SECTION(D_L17_001B7818) = {
#include "data_inc/l17/D_L17_001B7818.inc"
};

MenuStreamScreen D_L17_001B7870 DATA_SECTION(D_L17_001B7870) = {
#include "data_inc/l17/D_L17_001B7870.inc"
};

MenuStreamScreen D_L17_001B78D8 DATA_SECTION(D_L17_001B78D8) = {
#include "data_inc/l17/D_L17_001B78D8.inc"
};

MenuPage D_L17_001B7940 DATA_SECTION(D_L17_001B7940) = {
#include "data_inc/l17/D_L17_001B7940.inc"
};

MenuLabelScreen D_L17_001B79C8 DATA_SECTION(D_L17_001B79C8) = {
#include "data_inc/l17/D_L17_001B79C8.inc"
};

u32 D_L17_001B7A20[] DATA_SECTION(D_L17_001B7A20) = {
#include "data_inc/l17/D_L17_001B7A20.inc"
};

MenuStreamScreen D_L17_001B7A78 DATA_SECTION(D_L17_001B7A78) = {
#include "data_inc/l17/D_L17_001B7A78.inc"
};

MenuTextItem D_L17_001B7AE0[] DATA_SECTION(D_L17_001B7AE0) = {
#include "data_inc/l17/D_L17_001B7AE0.inc"
};
DATA_ALIGNMENT(D_L17_001B7AE0, u32);

u32 D_L17_001B7C58[] DATA_SECTION(D_L17_001B7C58) = {
#include "data_inc/l17/D_L17_001B7C58.inc"
};

MenuLabelScreen D_L17_001B7D48 DATA_SECTION(D_L17_001B7D48) = {
#include "data_inc/l17/D_L17_001B7D48.inc"
};

MenuListScreen D_L17_001B7DA0 DATA_SECTION(D_L17_001B7DA0) = {
#include "data_inc/l17/D_L17_001B7DA0.inc"
};

MenuPage D_L17_001B7DF0 DATA_SECTION(D_L17_001B7DF0) = {
#include "data_inc/l17/D_L17_001B7DF0.inc"
};

u32 D_L17_001B7E78[] DATA_SECTION(D_L17_001B7E78) = {
#include "data_inc/l17/D_L17_001B7E78.inc"
};

MenuTextItem D_L17_001B7F38[] DATA_SECTION(D_L17_001B7F38) = {
#include "data_inc/l17/D_L17_001B7F38.inc"
};
DATA_ALIGNMENT(D_L17_001B7F38, u32);

u32 D_L17_001B7F60[] DATA_SECTION(D_L17_001B7F60) = {
#include "data_inc/l17/D_L17_001B7F60.inc"
};

u32 D_L17_001B8060[] DATA_SECTION(D_L17_001B8060) = {
#include "data_inc/l17/D_L17_001B8060.inc"
};

u32 D_L17_001B80B8[] DATA_SECTION(D_L17_001B80B8) = {
#include "data_inc/l17/D_L17_001B80B8.inc"
};

u32 D_L17_001B8140[] DATA_SECTION(D_L17_001B8140) = {
#include "data_inc/l17/D_L17_001B8140.inc"
};

u32 D_L17_001B8198[] DATA_SECTION(D_L17_001B8198) = {
#include "data_inc/l17/D_L17_001B8198.inc"
};

int D_L17_001B81EC DATA_SECTION(D_L17_001B81EC) = {0};

MenuStreamScreen D_L17_001B81F0 DATA_SECTION(D_L17_001B81F0) = {
#include "data_inc/l17/D_L17_001B81F0.inc"
};

u32 D_L17_001B8258[] DATA_SECTION(D_L17_001B8258) = {
#include "data_inc/l17/D_L17_001B8258.inc"
};

MenuStreamScreen D_L17_001B82E0 DATA_SECTION(D_L17_001B82E0) = {
#include "data_inc/l17/D_L17_001B82E0.inc"
};

MenuLabelScreen D_L17_001B8348 DATA_SECTION(D_L17_001B8348) = {
#include "data_inc/l17/D_L17_001B8348.inc"
};

MenuTextItem D_L17_001B83A0[] DATA_SECTION(D_L17_001B83A0) = {
#include "data_inc/l17/D_L17_001B83A0.inc"
};

MenuListScreen D_L17_001B83D0 DATA_SECTION(D_L17_001B83D0) = {
#include "data_inc/l17/D_L17_001B83D0.inc"
};

u32 D_L17_001B8420[] DATA_SECTION(D_L17_001B8420) = {
#include "data_inc/l17/D_L17_001B8420.inc"
};

MenuLabelScreen D_L17_001B8498 DATA_SECTION(D_L17_001B8498) = {
#include "data_inc/l17/D_L17_001B8498.inc"
};

MenuPage D_L17_001B84F0 DATA_SECTION(D_L17_001B84F0) = {
#include "data_inc/l17/D_L17_001B84F0.inc"
};

MenuLabelScreen D_L17_001B8578 DATA_SECTION(D_L17_001B8578) = {
#include "data_inc/l17/D_L17_001B8578.inc"
};

MenuTextItem D_L17_001B85D0[] DATA_SECTION(D_L17_001B85D0) = {
#include "data_inc/l17/D_L17_001B85D0.inc"
};

MenuListScreen D_L17_001B8600 DATA_SECTION(D_L17_001B8600) = {
#include "data_inc/l17/D_L17_001B8600.inc"
};

MenuStreamScreen D_L17_001B8650 DATA_SECTION(D_L17_001B8650) = {
#include "data_inc/l17/D_L17_001B8650.inc"
};

MenuTextItem D_L17_001B86B8[] DATA_SECTION(D_L17_001B86B8) = {
#include "data_inc/l17/D_L17_001B86B8.inc"
};
DATA_ALIGNMENT(D_L17_001B86B8, u32);

MenuListScreen D_L17_001B86E0 DATA_SECTION(D_L17_001B86E0) = {
#include "data_inc/l17/D_L17_001B86E0.inc"
};

MenuPage D_L17_001B8730 DATA_SECTION(D_L17_001B8730) = {
#include "data_inc/l17/D_L17_001B8730.inc"
};

MenuLabelScreen D_L17_001B87B8 DATA_SECTION(D_L17_001B87B8) = {
#include "data_inc/l17/D_L17_001B87B8.inc"
};

MenuOption D_L17_001B8810[13] DATA_SECTION(D_L17_001B8810) = {0};
DATA_ALIGNMENT(D_L17_001B8810, u32);

u32 D_L17_001B8918[] DATA_SECTION(D_L17_001B8918) = {
#include "data_inc/l17/D_L17_001B8918.inc"
};

MenuTextItem D_L17_001B8958[] DATA_SECTION(D_L17_001B8958) = {
#include "data_inc/l17/D_L17_001B8958.inc"
};
DATA_ALIGNMENT(D_L17_001B8958, u32);

MenuListScreen D_L17_001B8980 DATA_SECTION(D_L17_001B8980) = {
#include "data_inc/l17/D_L17_001B8980.inc"
};

MenuPage D_L17_001B89D0 DATA_SECTION(D_L17_001B89D0) = {
#include "data_inc/l17/D_L17_001B89D0.inc"
};

MenuLabelScreen D_L17_001B8A58 DATA_SECTION(D_L17_001B8A58) = {
#include "data_inc/l17/D_L17_001B8A58.inc"
};

MenuTextItem D_L17_001B8AB0[] DATA_SECTION(D_L17_001B8AB0) = {
#include "data_inc/l17/D_L17_001B8AB0.inc"
};
DATA_ALIGNMENT(D_L17_001B8AB0, u32);

MenuListScreen D_L17_001B8AD8 DATA_SECTION(D_L17_001B8AD8) = {
#include "data_inc/l17/D_L17_001B8AD8.inc"
};

MenuTextItem D_L17_001B8B28[] DATA_SECTION(D_L17_001B8B28) = {
#include "data_inc/l17/D_L17_001B8B28.inc"
};

MenuListScreen D_L17_001B8C90 DATA_SECTION(D_L17_001B8C90) = {
#include "data_inc/l17/D_L17_001B8C90.inc"
};

MenuPage D_L17_001B8CE0 DATA_SECTION(D_L17_001B8CE0) = {
#include "data_inc/l17/D_L17_001B8CE0.inc"
};

MenuLabelScreen D_L17_001B8D68 DATA_SECTION(D_L17_001B8D68) = {
#include "data_inc/l17/D_L17_001B8D68.inc"
};

MenuTextItem D_L17_001B8DC0[] DATA_SECTION(D_L17_001B8DC0) = {
#include "data_inc/l17/D_L17_001B8DC0.inc"
};

MenuTextItem D_L17_001B8DF0[] DATA_SECTION(D_L17_001B8DF0) = {
#include "data_inc/l17/D_L17_001B8DF0.inc"
};
DATA_ALIGNMENT(D_L17_001B8DF0, u32);

MenuTextItem D_L17_001B8E48[] DATA_SECTION(D_L17_001B8E48) = {
#include "data_inc/l17/D_L17_001B8E48.inc"
};
DATA_ALIGNMENT(D_L17_001B8E48, u32);

MenuTextItem D_L17_001B8E88[] DATA_SECTION(D_L17_001B8E88) = {
#include "data_inc/l17/D_L17_001B8E88.inc"
};

MenuTextItem D_L17_001B8EE8[] DATA_SECTION(D_L17_001B8EE8) = {
#include "data_inc/l17/D_L17_001B8EE8.inc"
};
DATA_ALIGNMENT(D_L17_001B8EE8, u32);

MenuTextItem D_L17_001B8F10[] DATA_SECTION(D_L17_001B8F10) = {
#include "data_inc/l17/D_L17_001B8F10.inc"
};

MenuTextItem D_L17_001B8F58[] DATA_SECTION(D_L17_001B8F58) = {
#include "data_inc/l17/D_L17_001B8F58.inc"
};
DATA_ALIGNMENT(D_L17_001B8F58, u32);

MenuTextItem D_L17_001B8F80[] DATA_SECTION(D_L17_001B8F80) = {
#include "data_inc/l17/D_L17_001B8F80.inc"
};
DATA_ALIGNMENT(D_L17_001B8F80, u32);

MenuTextItem D_L17_001B8FC0[] DATA_SECTION(D_L17_001B8FC0) = {
#include "data_inc/l17/D_L17_001B8FC0.inc"
};

MenuTextItem D_L17_001B9020[] DATA_SECTION(D_L17_001B9020) = {
#include "data_inc/l17/D_L17_001B9020.inc"
};
DATA_ALIGNMENT(D_L17_001B9020, u32);

MenuTextItem D_L17_001B9048[] DATA_SECTION(D_L17_001B9048) = {
#include "data_inc/l17/D_L17_001B9048.inc"
};
DATA_ALIGNMENT(D_L17_001B9048, u32);

MenuTextItem D_L17_001B90A0[] DATA_SECTION(D_L17_001B90A0) = {
#include "data_inc/l17/D_L17_001B90A0.inc"
};
DATA_ALIGNMENT(D_L17_001B90A0, u32);

MenuTextItem D_L17_001B90E0[] DATA_SECTION(D_L17_001B90E0) = {
#include "data_inc/l17/D_L17_001B90E0.inc"
};
DATA_ALIGNMENT(D_L17_001B90E0, u32);

MenuTextItem D_L17_001B9120[] DATA_SECTION(D_L17_001B9120) = {
#include "data_inc/l17/D_L17_001B9120.inc"
};

MenuTextItem D_L17_001B9168[] DATA_SECTION(D_L17_001B9168) = {
#include "data_inc/l17/D_L17_001B9168.inc"
};

MenuTextItem D_L17_001B91B0[] DATA_SECTION(D_L17_001B91B0) = {
#include "data_inc/l17/D_L17_001B91B0.inc"
};

u32 D_L17_001B91E0[] DATA_SECTION(D_L17_001B91E0) = {
#include "data_inc/l17/D_L17_001B91E0.inc"
};

MenuListScreen D_L17_001B9278 DATA_SECTION(D_L17_001B9278) = {
#include "data_inc/l17/D_L17_001B9278.inc"
};

MenuPage D_L17_001B92C8 DATA_SECTION(D_L17_001B92C8) = {
#include "data_inc/l17/D_L17_001B92C8.inc"
};

MenuTextItem D_L17_001B9350[] DATA_SECTION(D_L17_001B9350) = {
#include "data_inc/l17/D_L17_001B9350.inc"
};

MenuTextItem D_L17_001B9368[] DATA_SECTION(D_L17_001B9368) = {
#include "data_inc/l17/D_L17_001B9368.inc"
};

MenuTextItem D_L17_001B9380[] DATA_SECTION(D_L17_001B9380) = {
#include "data_inc/l17/D_L17_001B9380.inc"
};

MenuListScreen D_L17_001B9398 DATA_SECTION(D_L17_001B9398) = {
#include "data_inc/l17/D_L17_001B9398.inc"
};

MenuListScreen D_L17_001B93E8 DATA_SECTION(D_L17_001B93E8) = {
#include "data_inc/l17/D_L17_001B93E8.inc"
};

MenuListScreen D_L17_001B9438 DATA_SECTION(D_L17_001B9438) = {
#include "data_inc/l17/D_L17_001B9438.inc"
};

u32 D_L17_001B9488[] DATA_SECTION(D_L17_001B9488) = {
#include "data_inc/l17/D_L17_001B9488.inc"
};

MenuListScreen D_L17_001B9568 DATA_SECTION(D_L17_001B9568) = {
#include "data_inc/l17/D_L17_001B9568.inc"
};

MenuPage D_L17_001B95B8 DATA_SECTION(D_L17_001B95B8) = {
#include "data_inc/l17/D_L17_001B95B8.inc"
};

MenuPage D_L17_001B9640 DATA_SECTION(D_L17_001B9640) = {
#include "data_inc/l17/D_L17_001B9640.inc"
};

MenuLabelScreen D_L17_001B96C8 DATA_SECTION(D_L17_001B96C8) = {
#include "data_inc/l17/D_L17_001B96C8.inc"
};

MenuTextItem D_L17_001B9720[] DATA_SECTION(D_L17_001B9720) = {
#include "data_inc/l17/D_L17_001B9720.inc"
};

MenuListScreen D_L17_001B9768 DATA_SECTION(D_L17_001B9768) = {
#include "data_inc/l17/D_L17_001B9768.inc"
};

MenuPage D_L17_001B97B8 DATA_SECTION(D_L17_001B97B8) = {
#include "data_inc/l17/D_L17_001B97B8.inc"
};

MenuLabelScreen D_L17_001B9840 DATA_SECTION(D_L17_001B9840) = {
#include "data_inc/l17/D_L17_001B9840.inc"
};

u32 D_L17_001B9898[] DATA_SECTION(D_L17_001B9898) = {
#include "data_inc/l17/D_L17_001B9898.inc"
};

u32 D_L17_001B98C0[] DATA_SECTION(D_L17_001B98C0) = {
#include "data_inc/l17/D_L17_001B98C0.inc"
};

u32 D_L17_001B9900[] DATA_SECTION(D_L17_001B9900) = {
#include "data_inc/l17/D_L17_001B9900.inc"
};

MenuPage D_L17_001B9988 DATA_SECTION(D_L17_001B9988) = {
#include "data_inc/l17/D_L17_001B9988.inc"
};

MenuLabelScreen D_L17_001B9A10 DATA_SECTION(D_L17_001B9A10) = {
#include "data_inc/l17/D_L17_001B9A10.inc"
};

u32 D_L17_001B9A68[] DATA_SECTION(D_L17_001B9A68) = {
#include "data_inc/l17/D_L17_001B9A68.inc"
};

u32 D_L17_001B9AB8[] DATA_SECTION(D_L17_001B9AB8) = {
#include "data_inc/l17/D_L17_001B9AB8.inc"
};

u32 D_L17_001B9AE8[] DATA_SECTION(D_L17_001B9AE8) = {
#include "data_inc/l17/D_L17_001B9AE8.inc"
};

MenuPage D_L17_001B9BC0 DATA_SECTION(D_L17_001B9BC0) = {
#include "data_inc/l17/D_L17_001B9BC0.inc"
};

u32 D_L17_001B9C48[] DATA_SECTION(D_L17_001B9C48) = {
#include "data_inc/l17/D_L17_001B9C48.inc"
};

MenuGridCell D_L17_001BADF0[15] DATA_SECTION(D_L17_001BADF0) = {0};
DATA_ALIGNMENT(D_L17_001BADF0, u16);

int D_L17_001BAE88[16] DATA_SECTION(D_L17_001BAE88) = {0};

MenuGridCell D_L17_001BAEC8[14] DATA_SECTION(D_L17_001BAEC8) = {0};
DATA_ALIGNMENT(D_L17_001BAEC8, u32);

int D_L17_001BAF58[14] DATA_SECTION(D_L17_001BAF58) = {0};

int D_L17_001BAF90[14] DATA_SECTION(D_L17_001BAF90) = {0};

u32 D_L17_001BAFC8[70] DATA_SECTION(D_L17_001BAFC8) = {0};

int fleet_moby_killed[856] DATA_SECTION(D_L17_001BB0E0) = {0};

u32 fleet_checkpoint_level_state[] DATA_SECTION(D_L17_001BBE40) = {
#include "data_inc/l17/D_L17_001BBE40.inc"
};

float D_L17_001BE9F0[] DATA_SECTION(D_L17_001BE9F0) = {
#include "data_inc/l17/D_L17_001BE9F0.inc"
};

u32 D_L17_001BF050[] DATA_SECTION(D_L17_001BF050) = {
#include "data_inc/l17/D_L17_001BF050.inc"
};

float D_L17_001BF4F0[] DATA_SECTION(D_L17_001BF4F0) = {
#include "data_inc/l17/D_L17_001BF4F0.inc"
};

float D_L17_001BFB50[] DATA_SECTION(D_L17_001BFB50) = {
#include "data_inc/l17/D_L17_001BFB50.inc"
};

u32 D_L17_001BFDC0[] DATA_SECTION(D_L17_001BFDC0) = {
#include "data_inc/l17/D_L17_001BFDC0.inc"
};

float D_L17_001BFF40[] DATA_SECTION(D_L17_001BFF40) = {
#include "data_inc/l17/D_L17_001BFF40.inc"
};

u8 D_L17_001C0000[] DATA_SECTION(D_L17_001C0000) = {
#include "data_inc/l17/D_L17_001C0000.inc"
};

u8 D_L17_001C0003[] DATA_SECTION(D_L17_001C0003) = {
#include "data_inc/l17/D_L17_001C0003.inc"
};

u8 D_L17_001C0005[] DATA_SECTION(D_L17_001C0005) = {
#include "data_inc/l17/D_L17_001C0005.inc"
};

u8 D_L17_001C0017[] DATA_SECTION(D_L17_001C0017) = {
#include "data_inc/l17/D_L17_001C0017.inc"
};

u8 D_L17_001C001C[] DATA_SECTION(D_L17_001C001C) = {
#include "data_inc/l17/D_L17_001C001C.inc"
};

u8 D_L17_001C001F[] DATA_SECTION(D_L17_001C001F) = {
#include "data_inc/l17/D_L17_001C001F.inc"
};

u8 D_L17_001C0025[] DATA_SECTION(D_L17_001C0025) = {
#include "data_inc/l17/D_L17_001C0025.inc"
};

float D_L17_001C01B0[] DATA_SECTION(D_L17_001C01B0) = {
#include "data_inc/l17/D_L17_001C01B0.inc"
};

u32 D_L17_001C04C0[] DATA_SECTION(D_L17_001C04C0) = {
#include "data_inc/l17/D_L17_001C04C0.inc"
};

u32 D_L17_001C07C0[] DATA_SECTION(D_L17_001C07C0) = {
#include "data_inc/l17/D_L17_001C07C0.inc"
};

float D_L17_001C0AD0[] DATA_SECTION(D_L17_001C0AD0) = {
#include "data_inc/l17/D_L17_001C0AD0.inc"
};

u32 D_L17_001C0D70[] DATA_SECTION(D_L17_001C0D70) = {
#include "data_inc/l17/D_L17_001C0D70.inc"
};

u32 D_L17_001C0F50[] DATA_SECTION(D_L17_001C0F50) = {
#include "data_inc/l17/D_L17_001C0F50.inc"
};

char D_L17_001C2A4C[4] DATA_SECTION(D_L17_001C2A4C) =
#include "data_inc/l17/D_L17_001C2A4C.inc"
    ;

u32 D_L17_001C2A50[] DATA_SECTION(D_L17_001C2A50) = {
#include "data_inc/l17/D_L17_001C2A50.inc"
};

u32 D_L17_001C3310[] DATA_SECTION(D_L17_001C3310) = {
#include "data_inc/l17/D_L17_001C3310.inc"
};

u32 D_L17_001C33A0[] DATA_SECTION(D_L17_001C33A0) = {
#include "data_inc/l17/D_L17_001C33A0.inc"
};

u32 D_L17_001C3930[] DATA_SECTION(D_L17_001C3930) = {
#include "data_inc/l17/D_L17_001C3930.inc"
};

u32 D_L17_001C3B30[] DATA_SECTION(D_L17_001C3B30) = {
#include "data_inc/l17/D_L17_001C3B30.inc"
};

u32 fleet_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L17_001C4830) = {
#include "data_inc/l17/D_L17_001C4830.inc"
};

u32 fleet_clank_ledge_shimmy_speeds[] DATA_SECTION(D_L17_001C4870) = {
#include "data_inc/l17/D_L17_001C4870.inc"
};

float D_L17_001CC680[] DATA_SECTION(D_L17_001CC680) = {
#include "data_inc/l17/D_L17_001CC680.inc"
};

u32 D_L17_001CCA60[] DATA_SECTION(D_L17_001CCA60) = {
#include "data_inc/l17/D_L17_001CCA60.inc"
};

float D_L17_001CCC40[] DATA_SECTION(D_L17_001CCC40) = {
#include "data_inc/l17/D_L17_001CCC40.inc"
};

float D_L17_001CCE30[] DATA_SECTION(D_L17_001CCE30) = {
#include "data_inc/l17/D_L17_001CCE30.inc"
};

u32 D_L17_001CD250[] DATA_SECTION(D_L17_001CD250) = {
#include "data_inc/l17/D_L17_001CD250.inc"
};

float D_L17_001CD450[] DATA_SECTION(D_L17_001CD450) = {
#include "data_inc/l17/D_L17_001CD450.inc"
};

float D_L17_001CD660[] DATA_SECTION(D_L17_001CD660) = {
#include "data_inc/l17/D_L17_001CD660.inc"
};

u32 D_L17_001CDA80[] DATA_SECTION(D_L17_001CDA80) = {
#include "data_inc/l17/D_L17_001CDA80.inc"
};

float D_L17_001CDC80[] DATA_SECTION(D_L17_001CDC80) = {
#include "data_inc/l17/D_L17_001CDC80.inc"
};

float D_L17_001CDE90[] DATA_SECTION(D_L17_001CDE90) = {
#include "data_inc/l17/D_L17_001CDE90.inc"
};

u32 D_L17_001CE160[] DATA_SECTION(D_L17_001CE160) = {
#include "data_inc/l17/D_L17_001CE160.inc"
};

u32 D_L17_001CE320[] DATA_SECTION(D_L17_001CE320) = {
#include "data_inc/l17/D_L17_001CE320.inc"
};

u8 D_L17_001D0000 DATA_SECTION(D_L17_001D0000) = 0;

u8 D_L17_001D0001[20] DATA_SECTION(D_L17_001D0001) = {0};

u8 D_L17_001D0015[6] DATA_SECTION(D_L17_001D0015) = {0};

u8 D_L17_001D001B[2] DATA_SECTION(D_L17_001D001B) = {0};

u8 D_L17_001D001D[6] DATA_SECTION(D_L17_001D001D) = {0};

u8 D_L17_001D0023 DATA_SECTION(D_L17_001D0023) = 0;

u16 D_L17_001D0024[5] DATA_SECTION(D_L17_001D0024) = {0};

u16 D_L17_001D002E[] DATA_SECTION(D_L17_001D002E) = {
#include "data_inc/l17/D_L17_001D002E.inc"
};

u32 spinning_blades_quad_base_uvs[] DATA_SECTION(D_L17_001D4240) = {
#include "data_inc/l17/D_L17_001D4240.inc"
};

u32 fleet_hud_ammo_pip_shape[] DATA_SECTION(D_L17_001D9CB0) = {
#include "data_inc/l17/D_L17_001D9CB0.inc"
};

u32 l17_fighter_jet_target_marker_vertices[] DATA_SECTION(D_L17_001D9D90) = {
#include "data_inc/l17/D_L17_001D9D90.inc"
};

RadarIconPicture l17_fighter_jet_radar_contact_icon_definitions[] DATA_SECTION(D_L17_001D9E08) = {
#include "data_inc/l17/D_L17_001D9E08.inc"
};

int fleet_hud_health_clut_backup[] DATA_SECTION(D_L17_001D9E38) = {
#include "data_inc/l17/D_L17_001D9E38.inc"
};

u32 magnet_elevator_local_path_points[] DATA_SECTION(D_L17_001DA240) = {
#include "data_inc/l17/D_L17_001DA240.inc"
};

u32 D_L17_001DA310[] DATA_SECTION(D_L17_001DA310) = {
#include "data_inc/l17/D_L17_001DA310.inc"
};

float D_L17_001DAA00[] DATA_SECTION(D_L17_001DAA00) = {
#include "data_inc/l17/D_L17_001DAA00.inc"
};

float D_L17_001DAA88[] DATA_SECTION(D_L17_001DAA88) = {
#include "data_inc/l17/D_L17_001DAA88.inc"
};

float D_L17_001DAF28[] DATA_SECTION(D_L17_001DAF28) = {
#include "data_inc/l17/D_L17_001DAF28.inc"
};

u32 D_L17_001DAF80[] DATA_SECTION(D_L17_001DAF80) = {
#include "data_inc/l17/D_L17_001DAF80.inc"
};

u32 D_L17_001DB1D0[] DATA_SECTION(D_L17_001DB1D0) = {
#include "data_inc/l17/D_L17_001DB1D0.inc"
};

u32 D_L17_001DB200[444] DATA_SECTION(D_L17_001DB200) = {0};

u32 D_L17_001DB8F0[296] DATA_SECTION(D_L17_001DB8F0) = {0};

u32 D_L17_001DBD90[148] DATA_SECTION(D_L17_001DBD90) = {0};

u32 D_L17_001DBFE0[34] DATA_SECTION(D_L17_001DBFE0) = {0};

u32 D_L17_001DC068[22] DATA_SECTION(D_L17_001DC068) = {0};

u32 D_L17_001DC0C0[12] DATA_SECTION(D_L17_001DC0C0) = {0};

float ring_ripple_template_vertices[] DATA_SECTION(D_L17_001DC0F0) = {
#include "data_inc/l17/D_L17_001DC0F0.inc"
};

float ring_ripple_template_uvs[] DATA_SECTION(D_L17_001DC520) = {
#include "data_inc/l17/D_L17_001DC520.inc"
};

Vec3f ring_ripple_world_vertices[89] DATA_SECTION(D_L17_001DC950) = {0};
DATA_ALIGNMENT(D_L17_001DC950, u32);

float ring_ripple_scrolled_uvs[178] DATA_SECTION(D_L17_001DCD80) = {0};

int ring_ripple_colours[] DATA_SECTION(D_L17_001DD048) = {
#include "data_inc/l17/D_L17_001DD048.inc"
};

Vec3f D_L17_001DD5F0[45] DATA_SECTION(D_L17_001DD5F0) = {0};
DATA_ALIGNMENT(D_L17_001DD5F0, u32);

float D_L17_001DD810[90] DATA_SECTION(D_L17_001DD810) = {0};

int D_L17_001DD978[46] DATA_SECTION(D_L17_001DD978) = {0};

float fleet_light_ring_template_vertices[] DATA_SECTION(D_L17_001DDA30) = {
#include "data_inc/l17/D_L17_001DDA30.inc"
};

u32 fleet_light_ring_template_uvs[] DATA_SECTION(D_L17_001DDC50) = {
#include "data_inc/l17/D_L17_001DDC50.inc"
};

float fleet_light_ring_world_vertices[136] DATA_SECTION(D_L17_001DDE70) = {0};

float fleet_light_ring_scrolled_uvs[90] DATA_SECTION(D_L17_001DE090) = {0};

int fleet_light_ring_colours[46] DATA_SECTION(D_L17_001DE1F8) = {0};

float far_beam_glow_uv_rotation_rate_factors[] DATA_SECTION(D_L17_001DE2B0) = {
#include "data_inc/l17/D_L17_001DE2B0.inc"
};

float far_beam_glow_side_lengths[] DATA_SECTION(D_L17_001DE2C8) = {
#include "data_inc/l17/D_L17_001DE2C8.inc"
};

int far_beam_glow_color_blend_colors_a[] DATA_SECTION(D_L17_001DE2E0) = {
#include "data_inc/l17/D_L17_001DE2E0.inc"
};

int far_beam_glow_color_blend_colors_b[] DATA_SECTION(D_L17_001DE2F8) = {
#include "data_inc/l17/D_L17_001DE2F8.inc"
};

float far_beam_glow_color_blend_factors[] DATA_SECTION(D_L17_001DE310) = {
#include "data_inc/l17/D_L17_001DE310.inc"
};

float far_beam_glow_blend_dir[] DATA_SECTION(D_L17_001DE328) = {
#include "data_inc/l17/D_L17_001DE328.inc"
};

float far_beam_glow_color_blend_rates[] DATA_SECTION(D_L17_001DE340) = {
#include "data_inc/l17/D_L17_001DE340.inc"
};

int far_beam_quad_texture_indices[] DATA_SECTION(D_L17_001DE358) = {
#include "data_inc/l17/D_L17_001DE358.inc"
};

float far_beam_uv_scroll[] DATA_SECTION(D_L17_001DE370) = {
#include "data_inc/l17/D_L17_001DE370.inc"
};

float far_beam_quad_start_half_widths[] DATA_SECTION(D_L17_001DE388) = {
#include "data_inc/l17/D_L17_001DE388.inc"
};

u32 far_beam_glow_uv_rotation_angles[] DATA_SECTION(D_L17_001DE3A0) = {
#include "data_inc/l17/D_L17_001DE3A0.inc"
};

float blarg_ship_positive_y_launch_offset[] DATA_SECTION(D_L17_001DE3E0) = {
#include "data_inc/l17/D_L17_001DE3E0.inc"
};

float blarg_ship_negative_y_launch_offset[] DATA_SECTION(D_L17_001DE3F0) = {
#include "data_inc/l17/D_L17_001DE3F0.inc"
};

float D_L17_001DE420[] DATA_SECTION(D_L17_001DE420) = {
#include "data_inc/l17/D_L17_001DE420.inc"
};

float D_L17_001DE558[] DATA_SECTION(D_L17_001DE558) = {
#include "data_inc/l17/D_L17_001DE558.inc"
};

float D_L17_001DE690[] DATA_SECTION(D_L17_001DE690) = {
#include "data_inc/l17/D_L17_001DE690.inc"
};

float D_L17_001DE760[] DATA_SECTION(D_L17_001DE760) = {
#include "data_inc/l17/D_L17_001DE760.inc"
};

float D_L17_001DE830[] DATA_SECTION(D_L17_001DE830) = {
#include "data_inc/l17/D_L17_001DE830.inc"
};

float D_L17_001DE968[] DATA_SECTION(D_L17_001DE968) = {
#include "data_inc/l17/D_L17_001DE968.inc"
};

u32 D_L17_001DEAA0[] DATA_SECTION(D_L17_001DEAA0) = {
#include "data_inc/l17/D_L17_001DEAA0.inc"
};

u32 D_L17_001DEB08[] DATA_SECTION(D_L17_001DEB08) = {
#include "data_inc/l17/D_L17_001DEB08.inc"
};

u32 reflection_strip_pair0_uv_buffer[300] DATA_SECTION(D_L17_001DEB70) = {0};

float D_L17_001DF020[] DATA_SECTION(D_L17_001DF020) = {
#include "data_inc/l17/D_L17_001DF020.inc"
};

float D_L17_001DF340[] DATA_SECTION(D_L17_001DF340) = {
#include "data_inc/l17/D_L17_001DF340.inc"
};

u32 D_L17_001DF550[] DATA_SECTION(D_L17_001DF550) = {
#include "data_inc/l17/D_L17_001DF550.inc"
};

u32 D_L17_001DF868[] DATA_SECTION(D_L17_001DF868) = {
#include "data_inc/l17/D_L17_001DF868.inc"
};

float reflection_strip0_uv_buffer[] DATA_SECTION(D_L17_001DF970) = {
#include "data_inc/l17/D_L17_001DF970.inc"
};

float D_L17_001DFE40[] DATA_SECTION(D_L17_001DFE40) = {
#include "data_inc/l17/D_L17_001DFE40.inc"
};

float D_L17_001DFEE8[] DATA_SECTION(D_L17_001DFEE8) = {
#include "data_inc/l17/D_L17_001DFEE8.inc"
};

u16 D_L17_001E0000 DATA_SECTION(D_L17_001E0000) =
#include "data_inc/l17/D_L17_001E0000.inc"
    ;

u8 D_L17_001E0002[] DATA_SECTION(D_L17_001E0002) = {
#include "data_inc/l17/D_L17_001E0002.inc"
};

u8 D_L17_001E001D DATA_SECTION(D_L17_001E001D) =
#include "data_inc/l17/D_L17_001E001D.inc"
    ;

u8 D_L17_001E001E[] DATA_SECTION(D_L17_001E001E) = {
#include "data_inc/l17/D_L17_001E001E.inc"
};

u8 D_L17_001E0021[] DATA_SECTION(D_L17_001E0021) = {
#include "data_inc/l17/D_L17_001E0021.inc"
};

u8 D_L17_001E0024[] DATA_SECTION(D_L17_001E0024) = {
#include "data_inc/l17/D_L17_001E0024.inc"
};

u8 D_L17_001E0027[] DATA_SECTION(D_L17_001E0027) = {
#include "data_inc/l17/D_L17_001E0027.inc"
};

float D_L17_001E002C DATA_SECTION(D_L17_001E002C) =
#include "data_inc/l17/D_L17_001E002C.inc"
    ;

float D_L17_001E0030[] DATA_SECTION(D_L17_001E0030) = {
#include "data_inc/l17/D_L17_001E0030.inc"
};

float D_L17_001E0040[] DATA_SECTION(D_L17_001E0040) = {
#include "data_inc/l17/D_L17_001E0040.inc"
};

float D_L17_001E00B0[] DATA_SECTION(D_L17_001E00B0) = {
#include "data_inc/l17/D_L17_001E00B0.inc"
};

float D_L17_001E0190[] DATA_SECTION(D_L17_001E0190) = {
#include "data_inc/l17/D_L17_001E0190.inc"
};

float D_L17_001E0238[] DATA_SECTION(D_L17_001E0238) = {
#include "data_inc/l17/D_L17_001E0238.inc"
};

u32 D_L17_001E0388[] DATA_SECTION(D_L17_001E0388) = {
#include "data_inc/l17/D_L17_001E0388.inc"
};

u32 D_L17_001E03C0[] DATA_SECTION(D_L17_001E03C0) = {
#include "data_inc/l17/D_L17_001E03C0.inc"
};

float D_L17_001E08E0[] DATA_SECTION(D_L17_001E08E0) = {
#include "data_inc/l17/D_L17_001E08E0.inc"
};

float D_L17_001E0B10[] DATA_SECTION(D_L17_001E0B10) = {
#include "data_inc/l17/D_L17_001E0B10.inc"
};

float D_L17_001E0C80[] DATA_SECTION(D_L17_001E0C80) = {
#include "data_inc/l17/D_L17_001E0C80.inc"
};

u32 D_L17_001E0EA8[] DATA_SECTION(D_L17_001E0EA8) = {
#include "data_inc/l17/D_L17_001E0EA8.inc"
};

float D_L17_001E1430[] DATA_SECTION(D_L17_001E1430) = {
#include "data_inc/l17/D_L17_001E1430.inc"
};

float D_L17_001E19C8[] DATA_SECTION(D_L17_001E19C8) = {
#include "data_inc/l17/D_L17_001E19C8.inc"
};

float D_L17_001E1D70[] DATA_SECTION(D_L17_001E1D70) = {
#include "data_inc/l17/D_L17_001E1D70.inc"
};

float D_L17_001E2130[] DATA_SECTION(D_L17_001E2130) = {
#include "data_inc/l17/D_L17_001E2130.inc"
};

float D_L17_001E2398[] DATA_SECTION(D_L17_001E2398) = {
#include "data_inc/l17/D_L17_001E2398.inc"
};

float D_L17_001E2930[] DATA_SECTION(D_L17_001E2930) = {
#include "data_inc/l17/D_L17_001E2930.inc"
};

u32 D_L17_001E2CD0[] DATA_SECTION(D_L17_001E2CD0) = {
#include "data_inc/l17/D_L17_001E2CD0.inc"
};

u32 D_L17_001E2EB0[] DATA_SECTION(D_L17_001E2EB0) = {
#include "data_inc/l17/D_L17_001E2EB0.inc"
};

float D_L17_001E34A0[] DATA_SECTION(D_L17_001E34A0) = {
#include "data_inc/l17/D_L17_001E34A0.inc"
};

float D_L17_001E37C0[] DATA_SECTION(D_L17_001E37C0) = {
#include "data_inc/l17/D_L17_001E37C0.inc"
};

u32 D_L17_001E39D0[] DATA_SECTION(D_L17_001E39D0) = {
#include "data_inc/l17/D_L17_001E39D0.inc"
};

u32 D_L17_001E3CE8[] DATA_SECTION(D_L17_001E3CE8) = {
#include "data_inc/l17/D_L17_001E3CE8.inc"
};

u32 D_L17_001E4D3C DATA_SECTION(D_L17_001E4D3C) = 0;

u32 D_L17_001E4F4C[] DATA_SECTION(D_L17_001E4F4C) = {
#include "data_inc/l17/D_L17_001E4F4C.inc"
};

u32 D_L17_001E51CC[] DATA_SECTION(D_L17_001E51CC) = {
#include "data_inc/l17/D_L17_001E51CC.inc"
};

char D_L17_001E5830[24] DATA_SECTION(D_L17_001E5830) =
#include "data_inc/l17/D_L17_001E5830.inc"
    ;

char D_L17_001E5848[24] DATA_SECTION(D_L17_001E5848) =
#include "data_inc/l17/D_L17_001E5848.inc"
    ;

char D_L17_001E5860[24] DATA_SECTION(D_L17_001E5860) =
#include "data_inc/l17/D_L17_001E5860.inc"
    ;

char D_L17_001E5878[24] DATA_SECTION(D_L17_001E5878) =
#include "data_inc/l17/D_L17_001E5878.inc"
    ;

char D_L17_001E5890[24] DATA_SECTION(D_L17_001E5890) =
#include "data_inc/l17/D_L17_001E5890.inc"
    ;

char D_L17_001E58A8[24] DATA_SECTION(D_L17_001E58A8) =
#include "data_inc/l17/D_L17_001E58A8.inc"
    ;

char D_L17_001E58C0[24] DATA_SECTION(D_L17_001E58C0) =
#include "data_inc/l17/D_L17_001E58C0.inc"
    ;

char D_L17_001E58D8[24] DATA_SECTION(D_L17_001E58D8) =
#include "data_inc/l17/D_L17_001E58D8.inc"
    ;

char D_L17_001E58F0[24] DATA_SECTION(D_L17_001E58F0) =
#include "data_inc/l17/D_L17_001E58F0.inc"
    ;

char D_L17_001E5908[32] DATA_SECTION(D_L17_001E5908) =
#include "data_inc/l17/D_L17_001E5908.inc"
    ;

u32 D_L17_001E5928[] DATA_SECTION(D_L17_001E5928) = {
#include "data_inc/l17/D_L17_001E5928.inc"
};

u32 fleet_beam_quad_uvs[] DATA_SECTION(D_L17_001E6620) = {
#include "data_inc/l17/D_L17_001E6620.inc"
};

u32 D_L17_001E6BC4[] DATA_SECTION(D_L17_001E6BC4) = {
#include "data_inc/l17/D_L17_001E6BC4.inc"
};

u32 D_L17_001E7198[2] DATA_SECTION(D_L17_001E7198) = {0};

char fleet_jet_err_no_jet_point[] DATA_SECTION(D_L17_001E71A0) =
#include "data_inc/l17/D_L17_001E71A0.inc"
    ;

char fleet_jet_err_no_exit_point[56] DATA_SECTION(D_L17_001E71D8) =
#include "data_inc/l17/D_L17_001E71D8.inc"
    ;

u32 D_L17_001E723C DATA_SECTION(D_L17_001E723C) = 0;

u32 D_L17_001E7268[2] DATA_SECTION(D_L17_001E7268) = {0};

u32 D_L17_001E72F4[3] DATA_SECTION(D_L17_001E72F4) = {0};

char fleet_camera_box_missing_ids_msg[64] DATA_SECTION(D_L17_001E7300) =
#include "data_inc/l17/D_L17_001E7300.inc"
    ;

float far_beam_quad_base_uv_coordinates[] DATA_SECTION(D_L17_001E7340) = {
#include "data_inc/l17/D_L17_001E7340.inc"
};

u32 D_L17_001E737C[] DATA_SECTION(D_L17_001E737C) = {
#include "data_inc/l17/D_L17_001E737C.inc"
};
