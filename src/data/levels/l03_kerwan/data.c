/* Level 03 (Kerwan), its data records
   data: 0x00166180 to 0x001E3B10
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_speed_step.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L03_00166180[] DATA_SECTION(D_L03_00166180) = {
#include "data_inc/l03/D_L03_00166180.inc"
};

u32 l03_camera[80] DATA_SECTION(D_L03_00166E00) = {0};

u32 kerwan_camera_pos[6] DATA_SECTION(D_L03_00166F40) = {0};

float kerwan_camera_yaw[22] DATA_SECTION(D_L03_00166F58) = {0};

float kerwan_camera_view_up_axis[4] DATA_SECTION(D_L03_00166FB0) = {0};

u32 kerwan_camera_view_vertical_axis[77] DATA_SECTION(D_L03_00166FC0) = {0};

u32 kerwan_camera_orbit_blend_frames[23] DATA_SECTION(D_L03_001670F4) = {0};

u32 D_L03_00167150[] DATA_SECTION(D_L03_00167150) = {
#include "data_inc/l03/D_L03_00167150.inc"
};

u32 D_L03_0016A1C0[] DATA_SECTION(D_L03_0016A1C0) = {
#include "data_inc/l03/D_L03_0016A1C0.inc"
};

int kerwan_render_setup_packet_default[] DATA_SECTION(D_L03_0016C900) = {
#include "data_inc/l03/D_L03_0016C900.inc"
};

u32 kerwan_cutscene_state[] DATA_SECTION(D_L03_0016C9E0) = {
#include "data_inc/l03/D_L03_0016C9E0.inc"
};

u8 D_L03_00170000 DATA_SECTION(D_L03_00170000) = 0;

u8 D_L03_00170001[2] DATA_SECTION(D_L03_00170001) = {0};

u8 D_L03_00170003[4] DATA_SECTION(D_L03_00170003) = {0};

u8 D_L03_00170007[8] DATA_SECTION(D_L03_00170007) = {0};

u8 D_L03_0017000F[3] DATA_SECTION(D_L03_0017000F) = {0};

u8 D_L03_00170012[3] DATA_SECTION(D_L03_00170012) = {0};

u8 D_L03_00170015[2] DATA_SECTION(D_L03_00170015) = {0};

u8 D_L03_00170017[2] DATA_SECTION(D_L03_00170017) = {0};

u8 D_L03_00170019[9] DATA_SECTION(D_L03_00170019) = {0};

u8 D_L03_00170022[31] DATA_SECTION(D_L03_00170022) = {0};

u8 D_L03_00170041[] DATA_SECTION(D_L03_00170041) = {
#include "data_inc/l03/D_L03_00170041.inc"
};

u32 kerwan_coll_hit[6] DATA_SECTION(D_L03_00173FC0) = {0};

u32 kerwan_coll_hit_moby[2] DATA_SECTION(D_L03_00173FD8) = {0};

u32 kerwan_coll_hit_point[4] DATA_SECTION(D_L03_00173FE0) = {0};

u32 kerwan_coll_resolved_pos[4] DATA_SECTION(D_L03_00173FF0) = {0};

u32 kerwan_coll_hit_normal[4128] DATA_SECTION(D_L03_00174000) = {0};

u32 kerwan_coll_sphere_moby_hits[] DATA_SECTION(D_L03_00178080) = {
#include "data_inc/l03/D_L03_00178080.inc"
};

HelpState kerwan_help_popup_state[] DATA_SECTION(D_L03_00179590) = {
#include "data_inc/l03/D_L03_00179590.inc"
};

HeroIdleFidget kerwan_idle_fidgets[] DATA_SECTION(D_L03_00179A10) = {
#include "data_inc/l03/D_L03_00179A10.inc"
};

u32 kerwan_item_defs[] DATA_SECTION(D_L03_00179C40) = {
#include "data_inc/l03/D_L03_00179C40.inc"
};

u32 kerwan_hero_joint_eases[] DATA_SECTION(D_L03_0017A800) = {
#include "data_inc/l03/D_L03_0017A800.inc"
};

HeroAttack kerwan_attack_records[] DATA_SECTION(D_L03_0017BDA8) = {
#include "data_inc/l03/D_L03_0017BDA8.inc"
};
DATA_ALIGNMENT(D_L03_0017BDA8, u32);

HeroSpeedStep kerwan_hero_speed_steps[] DATA_SECTION(D_L03_0017BF38) = {
#include "data_inc/l03/D_L03_0017BF38.inc"
};

u32 kerwan_hero_run_jump_anim_ids[] DATA_SECTION(D_L03_0017BF58) = {
#include "data_inc/l03/D_L03_0017BF58.inc"
};

float kerwan_hero_anim_blend_curves[] DATA_SECTION(D_L03_0017BF70) = {
#include "data_inc/l03/D_L03_0017BF70.inc"
};

HeroVelocityKey kerwan_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L03_0017C0A0) = {
#include "data_inc/l03/D_L03_0017C0A0.inc"
};
DATA_ALIGNMENT(D_L03_0017C0A0, u32);

HeroVelocityKey kerwan_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L03_0017C0E0) = {
#include "data_inc/l03/D_L03_0017C0E0.inc"
};

u32 kerwan_hero_swim_speed_by_frame[] DATA_SECTION(D_L03_0017C140) = {
#include "data_inc/l03/D_L03_0017C140.inc"
};

u32 kerwan_big_head_manipulator[] DATA_SECTION(D_L03_0017C5C0) = {
#include "data_inc/l03/D_L03_0017C5C0.inc"
};

HudRingSlot D_L03_0017DC40[] DATA_SECTION(D_L03_0017DC40) = {
#include "data_inc/l03/D_L03_0017DC40.inc"
};

u32 D_L03_0017DD20[] DATA_SECTION(D_L03_0017DD20) = {
#include "data_inc/l03/D_L03_0017DD20.inc"
};

u8 D_L03_00180000[5] DATA_SECTION(D_L03_00180000) = {0};

u8 D_L03_00180005[3] DATA_SECTION(D_L03_00180005) = {0};

u16 D_L03_00180008[3] DATA_SECTION(D_L03_00180008) = {0};

u8 D_L03_0018000E[5] DATA_SECTION(D_L03_0018000E) = {0};

u8 D_L03_00180013[5] DATA_SECTION(D_L03_00180013) = {0};

u16 D_L03_00180018 DATA_SECTION(D_L03_00180018) = 0;

u16 D_L03_0018001A[4] DATA_SECTION(D_L03_0018001A) = {0};

u16 D_L03_00180022[11] DATA_SECTION(D_L03_00180022) = {0};

u32 D_L03_00180038[] DATA_SECTION(D_L03_00180038) = {
#include "data_inc/l03/D_L03_00180038.inc"
};

Mission D_L03_00184DC0[] DATA_SECTION(D_L03_00184DC0) = {
#include "data_inc/l03/D_L03_00184DC0.inc"
};

MapIcon D_L03_00184E10[] DATA_SECTION(D_L03_00184E10) = {
#include "data_inc/l03/D_L03_00184E10.inc"
};

Mission D_L03_00184E60[] DATA_SECTION(D_L03_00184E60) = {
#include "data_inc/l03/D_L03_00184E60.inc"
};

MapIcon D_L03_00184F28[] DATA_SECTION(D_L03_00184F28) = {
#include "data_inc/l03/D_L03_00184F28.inc"
};

Mission D_L03_00184FF0[] DATA_SECTION(D_L03_00184FF0) = {
#include "data_inc/l03/D_L03_00184FF0.inc"
};

MapIcon D_L03_001850E0[] DATA_SECTION(D_L03_001850E0) = {
#include "data_inc/l03/D_L03_001850E0.inc"
};

Mission D_L03_001851F8[] DATA_SECTION(D_L03_001851F8) = {
#include "data_inc/l03/D_L03_001851F8.inc"
};

MapIcon D_L03_00185360[] DATA_SECTION(D_L03_00185360) = {
#include "data_inc/l03/D_L03_00185360.inc"
};

Mission D_L03_00185568[] DATA_SECTION(D_L03_00185568) = {
#include "data_inc/l03/D_L03_00185568.inc"
};

MapIcon D_L03_001855E0[] DATA_SECTION(D_L03_001855E0) = {
#include "data_inc/l03/D_L03_001855E0.inc"
};

Mission D_L03_00185680[] DATA_SECTION(D_L03_00185680) = {
#include "data_inc/l03/D_L03_00185680.inc"
};

MapIcon D_L03_00185770[] DATA_SECTION(D_L03_00185770) = {
#include "data_inc/l03/D_L03_00185770.inc"
};

Mission D_L03_00185888[] DATA_SECTION(D_L03_00185888) = {
#include "data_inc/l03/D_L03_00185888.inc"
};

MapIcon D_L03_001859C8[] DATA_SECTION(D_L03_001859C8) = {
#include "data_inc/l03/D_L03_001859C8.inc"
};

Mission D_L03_00185AE0[] DATA_SECTION(D_L03_00185AE0) = {
#include "data_inc/l03/D_L03_00185AE0.inc"
};

MapIcon D_L03_00185B80[] DATA_SECTION(D_L03_00185B80) = {
#include "data_inc/l03/D_L03_00185B80.inc"
};

Mission D_L03_00185C20[] DATA_SECTION(D_L03_00185C20) = {
#include "data_inc/l03/D_L03_00185C20.inc"
};

MapIcon D_L03_00185D60[] DATA_SECTION(D_L03_00185D60) = {
#include "data_inc/l03/D_L03_00185D60.inc"
};

Mission D_L03_00185EC8[] DATA_SECTION(D_L03_00185EC8) = {
#include "data_inc/l03/D_L03_00185EC8.inc"
};

MapIcon D_L03_00185F18[] DATA_SECTION(D_L03_00185F18) = {
#include "data_inc/l03/D_L03_00185F18.inc"
};

Mission D_L03_00185F90[] DATA_SECTION(D_L03_00185F90) = {
#include "data_inc/l03/D_L03_00185F90.inc"
};

MapIcon D_L03_00186120[] DATA_SECTION(D_L03_00186120) = {
#include "data_inc/l03/D_L03_00186120.inc"
};

Mission D_L03_00186260[] DATA_SECTION(D_L03_00186260) = {
#include "data_inc/l03/D_L03_00186260.inc"
};

MapIcon D_L03_001863C8[] DATA_SECTION(D_L03_001863C8) = {
#include "data_inc/l03/D_L03_001863C8.inc"
};

Mission D_L03_00186558[] DATA_SECTION(D_L03_00186558) = {
#include "data_inc/l03/D_L03_00186558.inc"
};

MapIcon D_L03_00186648[] DATA_SECTION(D_L03_00186648) = {
#include "data_inc/l03/D_L03_00186648.inc"
};

Mission D_L03_00186738[] DATA_SECTION(D_L03_00186738) = {
#include "data_inc/l03/D_L03_00186738.inc"
};

MapIcon D_L03_001867B0[] DATA_SECTION(D_L03_001867B0) = {
#include "data_inc/l03/D_L03_001867B0.inc"
};

Mission D_L03_00186850[] DATA_SECTION(D_L03_00186850) = {
#include "data_inc/l03/D_L03_00186850.inc"
};

MapIcon D_L03_00186990[] DATA_SECTION(D_L03_00186990) = {
#include "data_inc/l03/D_L03_00186990.inc"
};

Mission D_L03_00186AA8[] DATA_SECTION(D_L03_00186AA8) = {
#include "data_inc/l03/D_L03_00186AA8.inc"
};

MapIcon D_L03_00186BC0[] DATA_SECTION(D_L03_00186BC0) = {
#include "data_inc/l03/D_L03_00186BC0.inc"
};

Mission D_L03_00186CB0[] DATA_SECTION(D_L03_00186CB0) = {
#include "data_inc/l03/D_L03_00186CB0.inc"
};

MapIcon D_L03_00186DC8[] DATA_SECTION(D_L03_00186DC8) = {
#include "data_inc/l03/D_L03_00186DC8.inc"
};

Mission D_L03_00186E90[] DATA_SECTION(D_L03_00186E90) = {
#include "data_inc/l03/D_L03_00186E90.inc"
};

MapIcon D_L03_00186F08[] DATA_SECTION(D_L03_00186F08) = {
#include "data_inc/l03/D_L03_00186F08.inc"
};

Mission D_L03_00186FA8[] DATA_SECTION(D_L03_00186FA8) = {
#include "data_inc/l03/D_L03_00186FA8.inc"
};

u32 D_L03_00186FF8[] DATA_SECTION(D_L03_00186FF8) = {
#include "data_inc/l03/D_L03_00186FF8.inc"
};

u16 D_L03_00190000 DATA_SECTION(D_L03_00190000) = 0;

u8 D_L03_00190002[3] DATA_SECTION(D_L03_00190002) = {0};

u8 D_L03_00190005 DATA_SECTION(D_L03_00190005) = 0;

u8 D_L03_00190006[7] DATA_SECTION(D_L03_00190006) = {0};

u8 D_L03_0019000D[7] DATA_SECTION(D_L03_0019000D) = {0};

u8 D_L03_00190014[3] DATA_SECTION(D_L03_00190014) = {0};

u8 D_L03_00190017[2] DATA_SECTION(D_L03_00190017) = {0};

u8 D_L03_00190019[8] DATA_SECTION(D_L03_00190019) = {0};

u8 D_L03_00190021[15] DATA_SECTION(D_L03_00190021) = {0};

u8 D_L03_00190030[9] DATA_SECTION(D_L03_00190030) = {0};

u8 D_L03_00190039[65479] DATA_SECTION(D_L03_00190039) = {0};

u16 D_L03_001A0000[3] DATA_SECTION(D_L03_001A0000) = {0};

u8 D_L03_001A0006[3] DATA_SECTION(D_L03_001A0006) = {0};

u8 D_L03_001A0009[8] DATA_SECTION(D_L03_001A0009) = {0};

u8 D_L03_001A0011[9] DATA_SECTION(D_L03_001A0011) = {0};

u16 D_L03_001A001A DATA_SECTION(D_L03_001A001A) = 0;

u32 D_L03_001A001C[2] DATA_SECTION(D_L03_001A001C) = {0};

u8 D_L03_001A0024 DATA_SECTION(D_L03_001A0024) = 0;

u8 D_L03_001A0025[10] DATA_SECTION(D_L03_001A0025) = {0};

u8 D_L03_001A002F[65489] DATA_SECTION(D_L03_001A002F) = {0};

u16 D_L03_001B0000 DATA_SECTION(D_L03_001B0000) = 0;

u8 D_L03_001B0002[5] DATA_SECTION(D_L03_001B0002) = {0};

u8 D_L03_001B0007[4] DATA_SECTION(D_L03_001B0007) = {0};

u8 D_L03_001B000B[14] DATA_SECTION(D_L03_001B000B) = {0};

u8 D_L03_001B0019[2] DATA_SECTION(D_L03_001B0019) = {0};

u8 D_L03_001B001B[5] DATA_SECTION(D_L03_001B001B) = {0};

u16 D_L03_001B0020[3] DATA_SECTION(D_L03_001B0020) = {0};

u16 D_L03_001B0026[] DATA_SECTION(D_L03_001B0026) = {
#include "data_inc/l03/D_L03_001B0026.inc"
};

u32 D_L03_001B05B0[] DATA_SECTION(D_L03_001B05B0) = {
#include "data_inc/l03/D_L03_001B05B0.inc"
};

u32 kerwan_paths[192] DATA_SECTION(D_L03_001B08B0) = {0};

u32 kerwan_thrown_mine_list[48] DATA_SECTION(D_L03_001B0BB0) = {0};

DialogStep D_L03_001B0C70[] DATA_SECTION(D_L03_001B0C70) = {
#include "data_inc/l03/D_L03_001B0C70.inc"
};
DATA_ALIGNMENT(D_L03_001B0C70, u32);

DialogStep D_L03_001B0D00[] DATA_SECTION(D_L03_001B0D00) = {
#include "data_inc/l03/D_L03_001B0D00.inc"
};
DATA_ALIGNMENT(D_L03_001B0D00, u32);

DialogStep D_L03_001B0D90[] DATA_SECTION(D_L03_001B0D90) = {
#include "data_inc/l03/D_L03_001B0D90.inc"
};
DATA_ALIGNMENT(D_L03_001B0D90, u32);

DialogStep D_L03_001B0DE8[] DATA_SECTION(D_L03_001B0DE8) = {
#include "data_inc/l03/D_L03_001B0DE8.inc"
};
DATA_ALIGNMENT(D_L03_001B0DE8, u32);

DialogStep D_L03_001B0E40[] DATA_SECTION(D_L03_001B0E40) = {
#include "data_inc/l03/D_L03_001B0E40.inc"
};
DATA_ALIGNMENT(D_L03_001B0E40, u32);

DialogStep D_L03_001B0E98[] DATA_SECTION(D_L03_001B0E98) = {
#include "data_inc/l03/D_L03_001B0E98.inc"
};
DATA_ALIGNMENT(D_L03_001B0E98, u32);

DialogStep D_L03_001B0EF0[] DATA_SECTION(D_L03_001B0EF0) = {
#include "data_inc/l03/D_L03_001B0EF0.inc"
};

DialogStep D_L03_001B0F60[] DATA_SECTION(D_L03_001B0F60) = {
#include "data_inc/l03/D_L03_001B0F60.inc"
};

DialogStep D_L03_001B0FD0[] DATA_SECTION(D_L03_001B0FD0) = {
#include "data_inc/l03/D_L03_001B0FD0.inc"
};
DATA_ALIGNMENT(D_L03_001B0FD0, u32);

DialogStep D_L03_001B1060[] DATA_SECTION(D_L03_001B1060) = {
#include "data_inc/l03/D_L03_001B1060.inc"
};

DialogStep D_L03_001B1108[] DATA_SECTION(D_L03_001B1108) = {
#include "data_inc/l03/D_L03_001B1108.inc"
};
DATA_ALIGNMENT(D_L03_001B1108, u32);

DialogStep D_L03_001B1198[] DATA_SECTION(D_L03_001B1198) = {
#include "data_inc/l03/D_L03_001B1198.inc"
};
DATA_ALIGNMENT(D_L03_001B1198, u32);

DialogStep D_L03_001B11F0[] DATA_SECTION(D_L03_001B11F0) = {
#include "data_inc/l03/D_L03_001B11F0.inc"
};

DialogStep D_L03_001B1260[] DATA_SECTION(D_L03_001B1260) = {
#include "data_inc/l03/D_L03_001B1260.inc"
};
DATA_ALIGNMENT(D_L03_001B1260, u32);

DialogStep D_L03_001B12F0[] DATA_SECTION(D_L03_001B12F0) = {
#include "data_inc/l03/D_L03_001B12F0.inc"
};
DATA_ALIGNMENT(D_L03_001B12F0, u32);

DialogStep D_L03_001B1380[] DATA_SECTION(D_L03_001B1380) = {
#include "data_inc/l03/D_L03_001B1380.inc"
};
DATA_ALIGNMENT(D_L03_001B1380, u32);

DialogStep D_L03_001B13D8[] DATA_SECTION(D_L03_001B13D8) = {
#include "data_inc/l03/D_L03_001B13D8.inc"
};
DATA_ALIGNMENT(D_L03_001B13D8, u32);

DialogStep D_L03_001B1430[] DATA_SECTION(D_L03_001B1430) = {
#include "data_inc/l03/D_L03_001B1430.inc"
};
DATA_ALIGNMENT(D_L03_001B1430, u32);

DialogStep D_L03_001B1488[] DATA_SECTION(D_L03_001B1488) = {
#include "data_inc/l03/D_L03_001B1488.inc"
};
DATA_ALIGNMENT(D_L03_001B1488, u32);

DialogStep D_L03_001B14E0 DATA_SECTION(D_L03_001B14E0) = {
#include "data_inc/l03/D_L03_001B14E0.inc"
};
DATA_ALIGNMENT(D_L03_001B14E0, u32);

DialogStep D_L03_001B1500[] DATA_SECTION(D_L03_001B1500) = {
#include "data_inc/l03/D_L03_001B1500.inc"
};
DATA_ALIGNMENT(D_L03_001B1500, u32);

DialogStep D_L03_001B1590[] DATA_SECTION(D_L03_001B1590) = {
#include "data_inc/l03/D_L03_001B1590.inc"
};
DATA_ALIGNMENT(D_L03_001B1590, u32);

DialogStep D_L03_001B1620[] DATA_SECTION(D_L03_001B1620) = {
#include "data_inc/l03/D_L03_001B1620.inc"
};

DialogStep D_L03_001B1658 DATA_SECTION(D_L03_001B1658) = {
#include "data_inc/l03/D_L03_001B1658.inc"
};
DATA_ALIGNMENT(D_L03_001B1658, u32);

DialogStep D_L03_001B1678[] DATA_SECTION(D_L03_001B1678) = {
#include "data_inc/l03/D_L03_001B1678.inc"
};
DATA_ALIGNMENT(D_L03_001B1678, u32);

DialogStep D_L03_001B1708[] DATA_SECTION(D_L03_001B1708) = {
#include "data_inc/l03/D_L03_001B1708.inc"
};
DATA_ALIGNMENT(D_L03_001B1708, u32);

DialogStep D_L03_001B1760[] DATA_SECTION(D_L03_001B1760) = {
#include "data_inc/l03/D_L03_001B1760.inc"
};
DATA_ALIGNMENT(D_L03_001B1760, u32);

DialogStep D_L03_001B17B8[] DATA_SECTION(D_L03_001B17B8) = {
#include "data_inc/l03/D_L03_001B17B8.inc"
};
DATA_ALIGNMENT(D_L03_001B17B8, u32);

DialogStep D_L03_001B1810[] DATA_SECTION(D_L03_001B1810) = {
#include "data_inc/l03/D_L03_001B1810.inc"
};
DATA_ALIGNMENT(D_L03_001B1810, u32);

DialogStep D_L03_001B1868[] DATA_SECTION(D_L03_001B1868) = {
#include "data_inc/l03/D_L03_001B1868.inc"
};
DATA_ALIGNMENT(D_L03_001B1868, u32);

DialogStep D_L03_001B18C0[] DATA_SECTION(D_L03_001B18C0) = {
#include "data_inc/l03/D_L03_001B18C0.inc"
};
DATA_ALIGNMENT(D_L03_001B18C0, u32);

DialogStep D_L03_001B1918[] DATA_SECTION(D_L03_001B1918) = {
#include "data_inc/l03/D_L03_001B1918.inc"
};
DATA_ALIGNMENT(D_L03_001B1918, u32);

DialogStep D_L03_001B1970[] DATA_SECTION(D_L03_001B1970) = {
#include "data_inc/l03/D_L03_001B1970.inc"
};
DATA_ALIGNMENT(D_L03_001B1970, u32);

DialogStep D_L03_001B19C8[] DATA_SECTION(D_L03_001B19C8) = {
#include "data_inc/l03/D_L03_001B19C8.inc"
};
DATA_ALIGNMENT(D_L03_001B19C8, u32);

u32 D_L03_001B1A20[] DATA_SECTION(D_L03_001B1A20) = {
#include "data_inc/l03/D_L03_001B1A20.inc"
};

u32 D_L03_001B27F8[] DATA_SECTION(D_L03_001B27F8) = {
#include "data_inc/l03/D_L03_001B27F8.inc"
};

MenuTextItem D_L03_001B2878[] DATA_SECTION(D_L03_001B2878) = {
#include "data_inc/l03/D_L03_001B2878.inc"
};
DATA_ALIGNMENT(D_L03_001B2878, u32);

MenuListScreen D_L03_001B28A0 DATA_SECTION(D_L03_001B28A0) = {
#include "data_inc/l03/D_L03_001B28A0.inc"
};

char D_L03_001B28F0[24] DATA_SECTION(D_L03_001B28F0) =
#include "data_inc/l03/D_L03_001B28F0.inc"
    ;

MenuTextItem D_L03_001B2908[] DATA_SECTION(D_L03_001B2908) = {
#include "data_inc/l03/D_L03_001B2908.inc"
};

MenuListScreen D_L03_001B2938 DATA_SECTION(D_L03_001B2938) = {
#include "data_inc/l03/D_L03_001B2938.inc"
};

MenuPage D_L03_001B2988 DATA_SECTION(D_L03_001B2988) = {
#include "data_inc/l03/D_L03_001B2988.inc"
};

MenuTextItem D_L03_001B2A10[] DATA_SECTION(D_L03_001B2A10) = {
#include "data_inc/l03/D_L03_001B2A10.inc"
};

MenuTextItem D_L03_001B2A28[] DATA_SECTION(D_L03_001B2A28) = {
#include "data_inc/l03/D_L03_001B2A28.inc"
};

MenuTextItem D_L03_001B2A40[] DATA_SECTION(D_L03_001B2A40) = {
#include "data_inc/l03/D_L03_001B2A40.inc"
};

MenuTextItem D_L03_001B2A58[] DATA_SECTION(D_L03_001B2A58) = {
#include "data_inc/l03/D_L03_001B2A58.inc"
};

MenuTextItem D_L03_001B2A70[] DATA_SECTION(D_L03_001B2A70) = {
#include "data_inc/l03/D_L03_001B2A70.inc"
};

MenuTextItem D_L03_001B2A88[] DATA_SECTION(D_L03_001B2A88) = {
#include "data_inc/l03/D_L03_001B2A88.inc"
};

MenuTextItem D_L03_001B2AA0[] DATA_SECTION(D_L03_001B2AA0) = {
#include "data_inc/l03/D_L03_001B2AA0.inc"
};

MenuListScreen D_L03_001B2AB8 DATA_SECTION(D_L03_001B2AB8) = {
#include "data_inc/l03/D_L03_001B2AB8.inc"
};

MenuListScreen D_L03_001B2B08 DATA_SECTION(D_L03_001B2B08) = {
#include "data_inc/l03/D_L03_001B2B08.inc"
};

MenuListScreen D_L03_001B2B58 DATA_SECTION(D_L03_001B2B58) = {
#include "data_inc/l03/D_L03_001B2B58.inc"
};

MenuListScreen D_L03_001B2BA8 DATA_SECTION(D_L03_001B2BA8) = {
#include "data_inc/l03/D_L03_001B2BA8.inc"
};

MenuListScreen D_L03_001B2BF8 DATA_SECTION(D_L03_001B2BF8) = {
#include "data_inc/l03/D_L03_001B2BF8.inc"
};

MenuListScreen D_L03_001B2C48 DATA_SECTION(D_L03_001B2C48) = {
#include "data_inc/l03/D_L03_001B2C48.inc"
};

MenuListScreen D_L03_001B2C98 DATA_SECTION(D_L03_001B2C98) = {
#include "data_inc/l03/D_L03_001B2C98.inc"
};

MenuPage D_L03_001B2CE8 DATA_SECTION(D_L03_001B2CE8) = {
#include "data_inc/l03/D_L03_001B2CE8.inc"
};

MenuLabelScreen D_L03_001B2D70 DATA_SECTION(D_L03_001B2D70) = {
#include "data_inc/l03/D_L03_001B2D70.inc"
};

MenuLabelScreen D_L03_001B2DC8 DATA_SECTION(D_L03_001B2DC8) = {
#include "data_inc/l03/D_L03_001B2DC8.inc"
};

MenuLabelScreen D_L03_001B2E20 DATA_SECTION(D_L03_001B2E20) = {
#include "data_inc/l03/D_L03_001B2E20.inc"
};

MenuLabelScreen D_L03_001B2E78 DATA_SECTION(D_L03_001B2E78) = {
#include "data_inc/l03/D_L03_001B2E78.inc"
};

MenuLabelScreen D_L03_001B2ED0 DATA_SECTION(D_L03_001B2ED0) = {
#include "data_inc/l03/D_L03_001B2ED0.inc"
};

MenuLabelScreen D_L03_001B2F28 DATA_SECTION(D_L03_001B2F28) = {
#include "data_inc/l03/D_L03_001B2F28.inc"
};

u32 D_L03_001B2F80[] DATA_SECTION(D_L03_001B2F80) = {
#include "data_inc/l03/D_L03_001B2F80.inc"
};

u32 D_L03_001B2FE8[] DATA_SECTION(D_L03_001B2FE8) = {
#include "data_inc/l03/D_L03_001B2FE8.inc"
};

u32 D_L03_001B3050[] DATA_SECTION(D_L03_001B3050) = {
#include "data_inc/l03/D_L03_001B3050.inc"
};

u32 D_L03_001B30B8[] DATA_SECTION(D_L03_001B30B8) = {
#include "data_inc/l03/D_L03_001B30B8.inc"
};

MenuGridCell D_L03_001B3120[] DATA_SECTION(D_L03_001B3120) = {
#include "data_inc/l03/D_L03_001B3120.inc"
};
DATA_ALIGNMENT(D_L03_001B3120, u32);

MenuGridCell D_L03_001B3160[] DATA_SECTION(D_L03_001B3160) = {
#include "data_inc/l03/D_L03_001B3160.inc"
};
DATA_ALIGNMENT(D_L03_001B3160, u16);

MenuGridCell D_L03_001B3180[] DATA_SECTION(D_L03_001B3180) = {
#include "data_inc/l03/D_L03_001B3180.inc"
};
DATA_ALIGNMENT(D_L03_001B3180, u16);

MenuGridCell D_L03_001B31A0[] DATA_SECTION(D_L03_001B31A0) = {
#include "data_inc/l03/D_L03_001B31A0.inc"
};
DATA_ALIGNMENT(D_L03_001B31A0, u32);

MenuPage D_L03_001B31B8 DATA_SECTION(D_L03_001B31B8) = {
#include "data_inc/l03/D_L03_001B31B8.inc"
};

MenuLabelScreen D_L03_001B3240 DATA_SECTION(D_L03_001B3240) = {
#include "data_inc/l03/D_L03_001B3240.inc"
};

u32 D_L03_001B3298[] DATA_SECTION(D_L03_001B3298) = {
#include "data_inc/l03/D_L03_001B3298.inc"
};

u32 D_L03_001B3358[] DATA_SECTION(D_L03_001B3358) = {
#include "data_inc/l03/D_L03_001B3358.inc"
};

u32 D_L03_001B3480[] DATA_SECTION(D_L03_001B3480) = {
#include "data_inc/l03/D_L03_001B3480.inc"
};

u32 D_L03_001B3540[] DATA_SECTION(D_L03_001B3540) = {
#include "data_inc/l03/D_L03_001B3540.inc"
};

MenuTextItem D_L03_001B35A8[] DATA_SECTION(D_L03_001B35A8) = {
#include "data_inc/l03/D_L03_001B35A8.inc"
};
DATA_ALIGNMENT(D_L03_001B35A8, u32);

MenuListScreen D_L03_001B35D0 DATA_SECTION(D_L03_001B35D0) = {
#include "data_inc/l03/D_L03_001B35D0.inc"
};

MenuGridCell D_L03_001B3620[] DATA_SECTION(D_L03_001B3620) = {
#include "data_inc/l03/D_L03_001B3620.inc"
};
DATA_ALIGNMENT(D_L03_001B3620, u16);

MenuPage D_L03_001B36B8 DATA_SECTION(D_L03_001B36B8) = {
#include "data_inc/l03/D_L03_001B36B8.inc"
};

MenuLabelScreen D_L03_001B3740 DATA_SECTION(D_L03_001B3740) = {
#include "data_inc/l03/D_L03_001B3740.inc"
};

u32 D_L03_001B3798[] DATA_SECTION(D_L03_001B3798) = {
#include "data_inc/l03/D_L03_001B3798.inc"
};

u32 D_L03_001B3800[] DATA_SECTION(D_L03_001B3800) = {
#include "data_inc/l03/D_L03_001B3800.inc"
};

u32 D_L03_001B3868[] DATA_SECTION(D_L03_001B3868) = {
#include "data_inc/l03/D_L03_001B3868.inc"
};

MenuPage D_L03_001B3918 DATA_SECTION(D_L03_001B3918) = {
#include "data_inc/l03/D_L03_001B3918.inc"
};

MenuLabelScreen D_L03_001B39A0 DATA_SECTION(D_L03_001B39A0) = {
#include "data_inc/l03/D_L03_001B39A0.inc"
};

MenuLabelScreen D_L03_001B39F8 DATA_SECTION(D_L03_001B39F8) = {
#include "data_inc/l03/D_L03_001B39F8.inc"
};

u32 D_L03_001B3A50[] DATA_SECTION(D_L03_001B3A50) = {
#include "data_inc/l03/D_L03_001B3A50.inc"
};

u32 D_L03_001B3AB8[] DATA_SECTION(D_L03_001B3AB8) = {
#include "data_inc/l03/D_L03_001B3AB8.inc"
};

u32 D_L03_001B3B20[] DATA_SECTION(D_L03_001B3B20) = {
#include "data_inc/l03/D_L03_001B3B20.inc"
};

MenuStreamScreen D_L03_001B3C00 DATA_SECTION(D_L03_001B3C00) = {
#include "data_inc/l03/D_L03_001B3C00.inc"
};

MenuLabelScreen D_L03_001B3C68 DATA_SECTION(D_L03_001B3C68) = {
#include "data_inc/l03/D_L03_001B3C68.inc"
};

u32 D_L03_001B3CC0[] DATA_SECTION(D_L03_001B3CC0) = {
#include "data_inc/l03/D_L03_001B3CC0.inc"
};

MenuLabelScreen D_L03_001B3D40 DATA_SECTION(D_L03_001B3D40) = {
#include "data_inc/l03/D_L03_001B3D40.inc"
};

MenuPage D_L03_001B3D98 DATA_SECTION(D_L03_001B3D98) = {
#include "data_inc/l03/D_L03_001B3D98.inc"
};

MenuStreamScreen D_L03_001B3E20 DATA_SECTION(D_L03_001B3E20) = {
#include "data_inc/l03/D_L03_001B3E20.inc"
};

MenuLabelScreen D_L03_001B3E88 DATA_SECTION(D_L03_001B3E88) = {
#include "data_inc/l03/D_L03_001B3E88.inc"
};

MenuTextItem D_L03_001B3EE0[] DATA_SECTION(D_L03_001B3EE0) = {
#include "data_inc/l03/D_L03_001B3EE0.inc"
};

u32 D_L03_001B3F28[] DATA_SECTION(D_L03_001B3F28) = {
#include "data_inc/l03/D_L03_001B3F28.inc"
};

MenuLabelScreen D_L03_001B3F40 DATA_SECTION(D_L03_001B3F40) = {
#include "data_inc/l03/D_L03_001B3F40.inc"
};

MenuListScreen D_L03_001B3F98 DATA_SECTION(D_L03_001B3F98) = {
#include "data_inc/l03/D_L03_001B3F98.inc"
};

MenuTextItem D_L03_001B3FE8[] DATA_SECTION(D_L03_001B3FE8) = {
#include "data_inc/l03/D_L03_001B3FE8.inc"
};
DATA_ALIGNMENT(D_L03_001B3FE8, u32);

MenuListScreen D_L03_001B4010 DATA_SECTION(D_L03_001B4010) = {
#include "data_inc/l03/D_L03_001B4010.inc"
};

MenuPage D_L03_001B4060 DATA_SECTION(D_L03_001B4060) = {
#include "data_inc/l03/D_L03_001B4060.inc"
};

MenuLabelScreen D_L03_001B40E8 DATA_SECTION(D_L03_001B40E8) = {
#include "data_inc/l03/D_L03_001B40E8.inc"
};

MenuTextItem D_L03_001B4140[] DATA_SECTION(D_L03_001B4140) = {
#include "data_inc/l03/D_L03_001B4140.inc"
};
DATA_ALIGNMENT(D_L03_001B4140, u32);

MenuListScreen D_L03_001B4858 DATA_SECTION(D_L03_001B4858) = {
#include "data_inc/l03/D_L03_001B4858.inc"
};

MenuLabelScreen D_L03_001B48A8 DATA_SECTION(D_L03_001B48A8) = {
#include "data_inc/l03/D_L03_001B48A8.inc"
};

MenuPage D_L03_001B4900 DATA_SECTION(D_L03_001B4900) = {
#include "data_inc/l03/D_L03_001B4900.inc"
};

MenuLabelScreen D_L03_001B4988 DATA_SECTION(D_L03_001B4988) = {
#include "data_inc/l03/D_L03_001B4988.inc"
};

u32 D_L03_001B49E0[] DATA_SECTION(D_L03_001B49E0) = {
#include "data_inc/l03/D_L03_001B49E0.inc"
};

MenuPage D_L03_001B4A48 DATA_SECTION(D_L03_001B4A48) = {
#include "data_inc/l03/D_L03_001B4A48.inc"
};

MenuLabelScreen D_L03_001B4AD0 DATA_SECTION(D_L03_001B4AD0) = {
#include "data_inc/l03/D_L03_001B4AD0.inc"
};

u32 D_L03_001B4B28[] DATA_SECTION(D_L03_001B4B28) = {
#include "data_inc/l03/D_L03_001B4B28.inc"
};

MenuListScreen D_L03_001B4C40 DATA_SECTION(D_L03_001B4C40) = {
#include "data_inc/l03/D_L03_001B4C40.inc"
};

MenuStreamScreen D_L03_001B4C90 DATA_SECTION(D_L03_001B4C90) = {
#include "data_inc/l03/D_L03_001B4C90.inc"
};

MenuLabelScreen D_L03_001B4CF8 DATA_SECTION(D_L03_001B4CF8) = {
#include "data_inc/l03/D_L03_001B4CF8.inc"
};

MenuPage D_L03_001B4D50 DATA_SECTION(D_L03_001B4D50) = {
#include "data_inc/l03/D_L03_001B4D50.inc"
};

MenuLabelScreen D_L03_001B4DD8 DATA_SECTION(D_L03_001B4DD8) = {
#include "data_inc/l03/D_L03_001B4DD8.inc"
};

MenuStreamScreen D_L03_001B4E30 DATA_SECTION(D_L03_001B4E30) = {
#include "data_inc/l03/D_L03_001B4E30.inc"
};

MenuTextItem D_L03_001B4E98[] DATA_SECTION(D_L03_001B4E98) = {
#include "data_inc/l03/D_L03_001B4E98.inc"
};

MenuListScreen D_L03_001B4EF8 DATA_SECTION(D_L03_001B4EF8) = {
#include "data_inc/l03/D_L03_001B4EF8.inc"
};

u32 D_L03_001B4F48[] DATA_SECTION(D_L03_001B4F48) = {
#include "data_inc/l03/D_L03_001B4F48.inc"
};

MenuLabelScreen D_L03_001B4F68 DATA_SECTION(D_L03_001B4F68) = {
#include "data_inc/l03/D_L03_001B4F68.inc"
};

MenuPage D_L03_001B4FC0 DATA_SECTION(D_L03_001B4FC0) = {
#include "data_inc/l03/D_L03_001B4FC0.inc"
};

MenuLabelScreen D_L03_001B5048 DATA_SECTION(D_L03_001B5048) = {
#include "data_inc/l03/D_L03_001B5048.inc"
};

u32 D_L03_001B50A0[] DATA_SECTION(D_L03_001B50A0) = {
#include "data_inc/l03/D_L03_001B50A0.inc"
};

u32 D_L03_001B50E0[] DATA_SECTION(D_L03_001B50E0) = {
#include "data_inc/l03/D_L03_001B50E0.inc"
};

MenuPage D_L03_001B5120 DATA_SECTION(D_L03_001B5120) = {
#include "data_inc/l03/D_L03_001B5120.inc"
};

MenuLabelScreen D_L03_001B51A8 DATA_SECTION(D_L03_001B51A8) = {
#include "data_inc/l03/D_L03_001B51A8.inc"
};

u32 D_L03_001B5200[] DATA_SECTION(D_L03_001B5200) = {
#include "data_inc/l03/D_L03_001B5200.inc"
};

MenuStreamScreen D_L03_001B5268 DATA_SECTION(D_L03_001B5268) = {
#include "data_inc/l03/D_L03_001B5268.inc"
};

MenuLabelScreen D_L03_001B52D0 DATA_SECTION(D_L03_001B52D0) = {
#include "data_inc/l03/D_L03_001B52D0.inc"
};

u32 D_L03_001B5328[] DATA_SECTION(D_L03_001B5328) = {
#include "data_inc/l03/D_L03_001B5328.inc"
};

u32 D_L03_001B53E8[] DATA_SECTION(D_L03_001B53E8) = {
#include "data_inc/l03/D_L03_001B53E8.inc"
};

MenuPage D_L03_001B54A8 DATA_SECTION(D_L03_001B54A8) = {
#include "data_inc/l03/D_L03_001B54A8.inc"
};

MenuLabelScreen D_L03_001B5530 DATA_SECTION(D_L03_001B5530) = {
#include "data_inc/l03/D_L03_001B5530.inc"
};

u32 D_L03_001B5588[] DATA_SECTION(D_L03_001B5588) = {
#include "data_inc/l03/D_L03_001B5588.inc"
};

MenuStreamScreen D_L03_001B55F0 DATA_SECTION(D_L03_001B55F0) = {
#include "data_inc/l03/D_L03_001B55F0.inc"
};

MenuLabelScreen D_L03_001B5658 DATA_SECTION(D_L03_001B5658) = {
#include "data_inc/l03/D_L03_001B5658.inc"
};

MenuLabelScreen D_L03_001B56B0 DATA_SECTION(D_L03_001B56B0) = {
#include "data_inc/l03/D_L03_001B56B0.inc"
};

MenuPage D_L03_001B5708 DATA_SECTION(D_L03_001B5708) = {
#include "data_inc/l03/D_L03_001B5708.inc"
};

MenuLabelScreen D_L03_001B5790 DATA_SECTION(D_L03_001B5790) = {
#include "data_inc/l03/D_L03_001B5790.inc"
};

MenuTextItem D_L03_001B57E8[] DATA_SECTION(D_L03_001B57E8) = {
#include "data_inc/l03/D_L03_001B57E8.inc"
};
DATA_ALIGNMENT(D_L03_001B57E8, u32);

u32 D_L03_001B5810[] DATA_SECTION(D_L03_001B5810) = {
#include "data_inc/l03/D_L03_001B5810.inc"
};

MenuLabelScreen D_L03_001B58D8 DATA_SECTION(D_L03_001B58D8) = {
#include "data_inc/l03/D_L03_001B58D8.inc"
};

u32 D_L03_001B5930[] DATA_SECTION(D_L03_001B5930) = {
#include "data_inc/l03/D_L03_001B5930.inc"
};

u32 D_L03_001B5958[] DATA_SECTION(D_L03_001B5958) = {
#include "data_inc/l03/D_L03_001B5958.inc"
};

MenuPage D_L03_001B5998 DATA_SECTION(D_L03_001B5998) = {
#include "data_inc/l03/D_L03_001B5998.inc"
};

MenuLabelScreen D_L03_001B5A20 DATA_SECTION(D_L03_001B5A20) = {
#include "data_inc/l03/D_L03_001B5A20.inc"
};

u32 D_L03_001B5A78[] DATA_SECTION(D_L03_001B5A78) = {
#include "data_inc/l03/D_L03_001B5A78.inc"
};

MenuPage D_L03_001B5AC8 DATA_SECTION(D_L03_001B5AC8) = {
#include "data_inc/l03/D_L03_001B5AC8.inc"
};

u32 D_L03_001B5B50[] DATA_SECTION(D_L03_001B5B50) = {
#include "data_inc/l03/D_L03_001B5B50.inc"
};

MenuLabelScreen D_L03_001B5BD8 DATA_SECTION(D_L03_001B5BD8) = {
#include "data_inc/l03/D_L03_001B5BD8.inc"
};

MenuLabelScreen D_L03_001B5C30 DATA_SECTION(D_L03_001B5C30) = {
#include "data_inc/l03/D_L03_001B5C30.inc"
};

u32 D_L03_001B5C88[] DATA_SECTION(D_L03_001B5C88) = {
#include "data_inc/l03/D_L03_001B5C88.inc"
};

u32 D_L03_001B5CE0[] DATA_SECTION(D_L03_001B5CE0) = {
#include "data_inc/l03/D_L03_001B5CE0.inc"
};

u32 D_L03_001B5D30[] DATA_SECTION(D_L03_001B5D30) = {
#include "data_inc/l03/D_L03_001B5D30.inc"
};

MenuTextItem D_L03_001B5D80[] DATA_SECTION(D_L03_001B5D80) = {
#include "data_inc/l03/D_L03_001B5D80.inc"
};
DATA_ALIGNMENT(D_L03_001B5D80, u32);

MenuListScreen D_L03_001B5DA8 DATA_SECTION(D_L03_001B5DA8) = {
#include "data_inc/l03/D_L03_001B5DA8.inc"
};

MenuStreamScreen D_L03_001B5DF8 DATA_SECTION(D_L03_001B5DF8) = {
#include "data_inc/l03/D_L03_001B5DF8.inc"
};

MenuPage D_L03_001B5E60 DATA_SECTION(D_L03_001B5E60) = {
#include "data_inc/l03/D_L03_001B5E60.inc"
};

MenuLabelScreen D_L03_001B5EE8 DATA_SECTION(D_L03_001B5EE8) = {
#include "data_inc/l03/D_L03_001B5EE8.inc"
};

u32 D_L03_001B5F40[] DATA_SECTION(D_L03_001B5F40) = {
#include "data_inc/l03/D_L03_001B5F40.inc"
};

u32 D_L03_001B5FA0[] DATA_SECTION(D_L03_001B5FA0) = {
#include "data_inc/l03/D_L03_001B5FA0.inc"
};

MenuPage D_L03_001B5FE0 DATA_SECTION(D_L03_001B5FE0) = {
#include "data_inc/l03/D_L03_001B5FE0.inc"
};

u32 D_L03_001B6068[] DATA_SECTION(D_L03_001B6068) = {
#include "data_inc/l03/D_L03_001B6068.inc"
};

MenuPage D_L03_001B60B8 DATA_SECTION(D_L03_001B60B8) = {
#include "data_inc/l03/D_L03_001B60B8.inc"
};

MenuLabelScreen D_L03_001B6140 DATA_SECTION(D_L03_001B6140) = {
#include "data_inc/l03/D_L03_001B6140.inc"
};

MenuStreamScreen D_L03_001B6198 DATA_SECTION(D_L03_001B6198) = {
#include "data_inc/l03/D_L03_001B6198.inc"
};

u32 D_L03_001B6200[] DATA_SECTION(D_L03_001B6200) = {
#include "data_inc/l03/D_L03_001B6200.inc"
};

u32 D_L03_001B6260[] DATA_SECTION(D_L03_001B6260) = {
#include "data_inc/l03/D_L03_001B6260.inc"
};

u32 D_L03_001B62C8[] DATA_SECTION(D_L03_001B62C8) = {
#include "data_inc/l03/D_L03_001B62C8.inc"
};

u32 D_L03_001B6388[] DATA_SECTION(D_L03_001B6388) = {
#include "data_inc/l03/D_L03_001B6388.inc"
};

MenuLabelScreen D_L03_001B63B0 DATA_SECTION(D_L03_001B63B0) = {
#include "data_inc/l03/D_L03_001B63B0.inc"
};

u32 D_L03_001B6408[] DATA_SECTION(D_L03_001B6408) = {
#include "data_inc/l03/D_L03_001B6408.inc"
};

MenuLabelScreen D_L03_001B6430 DATA_SECTION(D_L03_001B6430) = {
#include "data_inc/l03/D_L03_001B6430.inc"
};

MenuPage D_L03_001B6488 DATA_SECTION(D_L03_001B6488) = {
#include "data_inc/l03/D_L03_001B6488.inc"
};

MenuStreamScreen D_L03_001B6510 DATA_SECTION(D_L03_001B6510) = {
#include "data_inc/l03/D_L03_001B6510.inc"
};

u32 D_L03_001B6578[] DATA_SECTION(D_L03_001B6578) = {
#include "data_inc/l03/D_L03_001B6578.inc"
};

u32 D_L03_001B66B8[] DATA_SECTION(D_L03_001B66B8) = {
#include "data_inc/l03/D_L03_001B66B8.inc"
};

u32 D_L03_001B6760[] DATA_SECTION(D_L03_001B6760) = {
#include "data_inc/l03/D_L03_001B6760.inc"
};

u32 D_L03_001B6790[] DATA_SECTION(D_L03_001B6790) = {
#include "data_inc/l03/D_L03_001B6790.inc"
};

MenuListScreen D_L03_001B6880 DATA_SECTION(D_L03_001B6880) = {
#include "data_inc/l03/D_L03_001B6880.inc"
};

u32 D_L03_001B68D0[] DATA_SECTION(D_L03_001B68D0) = {
#include "data_inc/l03/D_L03_001B68D0.inc"
};

u32 D_L03_001B6950[] DATA_SECTION(D_L03_001B6950) = {
#include "data_inc/l03/D_L03_001B6950.inc"
};

u32 D_L03_001B69B8[] DATA_SECTION(D_L03_001B69B8) = {
#include "data_inc/l03/D_L03_001B69B8.inc"
};

u32 D_L03_001B6B00[] DATA_SECTION(D_L03_001B6B00) = {
#include "data_inc/l03/D_L03_001B6B00.inc"
};

u32 D_L03_001B6B50[] DATA_SECTION(D_L03_001B6B50) = {
#include "data_inc/l03/D_L03_001B6B50.inc"
};

MenuTextItem D_L03_001B6BA8[] DATA_SECTION(D_L03_001B6BA8) = {
#include "data_inc/l03/D_L03_001B6BA8.inc"
};
DATA_ALIGNMENT(D_L03_001B6BA8, u32);

MenuListScreen D_L03_001B6BD0 DATA_SECTION(D_L03_001B6BD0) = {
#include "data_inc/l03/D_L03_001B6BD0.inc"
};

MenuPage D_L03_001B6C20 DATA_SECTION(D_L03_001B6C20) = {
#include "data_inc/l03/D_L03_001B6C20.inc"
};

MenuLabelScreen D_L03_001B6CA8 DATA_SECTION(D_L03_001B6CA8) = {
#include "data_inc/l03/D_L03_001B6CA8.inc"
};

MenuTextItem D_L03_001B6D00[] DATA_SECTION(D_L03_001B6D00) = {
#include "data_inc/l03/D_L03_001B6D00.inc"
};

int D_L03_001B6D78[] DATA_SECTION(D_L03_001B6D78) = {
#include "data_inc/l03/D_L03_001B6D78.inc"
};

MenuLabelScreen D_L03_001B6DA0 DATA_SECTION(D_L03_001B6DA0) = {
#include "data_inc/l03/D_L03_001B6DA0.inc"
};

MenuListScreen D_L03_001B6DF8 DATA_SECTION(D_L03_001B6DF8) = {
#include "data_inc/l03/D_L03_001B6DF8.inc"
};

u32 D_L03_001B6E48[] DATA_SECTION(D_L03_001B6E48) = {
#include "data_inc/l03/D_L03_001B6E48.inc"
};

MenuLabelScreen D_L03_001B6FC0 DATA_SECTION(D_L03_001B6FC0) = {
#include "data_inc/l03/D_L03_001B6FC0.inc"
};

u32 D_L03_001B7018[] DATA_SECTION(D_L03_001B7018) = {
#include "data_inc/l03/D_L03_001B7018.inc"
};

MenuStreamScreen D_L03_001B7070 DATA_SECTION(D_L03_001B7070) = {
#include "data_inc/l03/D_L03_001B7070.inc"
};

MenuStreamScreen D_L03_001B70D8 DATA_SECTION(D_L03_001B70D8) = {
#include "data_inc/l03/D_L03_001B70D8.inc"
};

MenuPage D_L03_001B7140 DATA_SECTION(D_L03_001B7140) = {
#include "data_inc/l03/D_L03_001B7140.inc"
};

MenuLabelScreen D_L03_001B71C8 DATA_SECTION(D_L03_001B71C8) = {
#include "data_inc/l03/D_L03_001B71C8.inc"
};

u32 D_L03_001B7220[] DATA_SECTION(D_L03_001B7220) = {
#include "data_inc/l03/D_L03_001B7220.inc"
};

MenuStreamScreen D_L03_001B7278 DATA_SECTION(D_L03_001B7278) = {
#include "data_inc/l03/D_L03_001B7278.inc"
};

MenuTextItem D_L03_001B72E0[] DATA_SECTION(D_L03_001B72E0) = {
#include "data_inc/l03/D_L03_001B72E0.inc"
};
DATA_ALIGNMENT(D_L03_001B72E0, u32);

u32 D_L03_001B7458[] DATA_SECTION(D_L03_001B7458) = {
#include "data_inc/l03/D_L03_001B7458.inc"
};

MenuLabelScreen D_L03_001B7548 DATA_SECTION(D_L03_001B7548) = {
#include "data_inc/l03/D_L03_001B7548.inc"
};

MenuListScreen D_L03_001B75A0 DATA_SECTION(D_L03_001B75A0) = {
#include "data_inc/l03/D_L03_001B75A0.inc"
};

MenuPage D_L03_001B75F0 DATA_SECTION(D_L03_001B75F0) = {
#include "data_inc/l03/D_L03_001B75F0.inc"
};

u32 D_L03_001B7678[] DATA_SECTION(D_L03_001B7678) = {
#include "data_inc/l03/D_L03_001B7678.inc"
};

MenuTextItem D_L03_001B7738[] DATA_SECTION(D_L03_001B7738) = {
#include "data_inc/l03/D_L03_001B7738.inc"
};
DATA_ALIGNMENT(D_L03_001B7738, u32);

u32 D_L03_001B7760[] DATA_SECTION(D_L03_001B7760) = {
#include "data_inc/l03/D_L03_001B7760.inc"
};

u32 D_L03_001B7860[] DATA_SECTION(D_L03_001B7860) = {
#include "data_inc/l03/D_L03_001B7860.inc"
};

u32 D_L03_001B78B8[] DATA_SECTION(D_L03_001B78B8) = {
#include "data_inc/l03/D_L03_001B78B8.inc"
};

u32 D_L03_001B7940[] DATA_SECTION(D_L03_001B7940) = {
#include "data_inc/l03/D_L03_001B7940.inc"
};

u32 D_L03_001B7998[] DATA_SECTION(D_L03_001B7998) = {
#include "data_inc/l03/D_L03_001B7998.inc"
};

int D_L03_001B79EC DATA_SECTION(D_L03_001B79EC) = {0};

MenuStreamScreen D_L03_001B79F0 DATA_SECTION(D_L03_001B79F0) = {
#include "data_inc/l03/D_L03_001B79F0.inc"
};

u32 D_L03_001B7A58[] DATA_SECTION(D_L03_001B7A58) = {
#include "data_inc/l03/D_L03_001B7A58.inc"
};

MenuStreamScreen D_L03_001B7AE0 DATA_SECTION(D_L03_001B7AE0) = {
#include "data_inc/l03/D_L03_001B7AE0.inc"
};

MenuLabelScreen D_L03_001B7B48 DATA_SECTION(D_L03_001B7B48) = {
#include "data_inc/l03/D_L03_001B7B48.inc"
};

MenuTextItem D_L03_001B7BA0[] DATA_SECTION(D_L03_001B7BA0) = {
#include "data_inc/l03/D_L03_001B7BA0.inc"
};

MenuListScreen D_L03_001B7BD0 DATA_SECTION(D_L03_001B7BD0) = {
#include "data_inc/l03/D_L03_001B7BD0.inc"
};

u32 D_L03_001B7C20[] DATA_SECTION(D_L03_001B7C20) = {
#include "data_inc/l03/D_L03_001B7C20.inc"
};

MenuLabelScreen D_L03_001B7C98 DATA_SECTION(D_L03_001B7C98) = {
#include "data_inc/l03/D_L03_001B7C98.inc"
};

MenuPage D_L03_001B7CF0 DATA_SECTION(D_L03_001B7CF0) = {
#include "data_inc/l03/D_L03_001B7CF0.inc"
};

MenuLabelScreen D_L03_001B7D78 DATA_SECTION(D_L03_001B7D78) = {
#include "data_inc/l03/D_L03_001B7D78.inc"
};

MenuTextItem D_L03_001B7DD0[] DATA_SECTION(D_L03_001B7DD0) = {
#include "data_inc/l03/D_L03_001B7DD0.inc"
};

MenuListScreen D_L03_001B7E00 DATA_SECTION(D_L03_001B7E00) = {
#include "data_inc/l03/D_L03_001B7E00.inc"
};

MenuStreamScreen D_L03_001B7E50 DATA_SECTION(D_L03_001B7E50) = {
#include "data_inc/l03/D_L03_001B7E50.inc"
};

MenuTextItem D_L03_001B7EB8[] DATA_SECTION(D_L03_001B7EB8) = {
#include "data_inc/l03/D_L03_001B7EB8.inc"
};
DATA_ALIGNMENT(D_L03_001B7EB8, u32);

MenuListScreen D_L03_001B7EE0 DATA_SECTION(D_L03_001B7EE0) = {
#include "data_inc/l03/D_L03_001B7EE0.inc"
};

MenuPage D_L03_001B7F30 DATA_SECTION(D_L03_001B7F30) = {
#include "data_inc/l03/D_L03_001B7F30.inc"
};

MenuLabelScreen D_L03_001B7FB8 DATA_SECTION(D_L03_001B7FB8) = {
#include "data_inc/l03/D_L03_001B7FB8.inc"
};

MenuOption D_L03_001B8010[13] DATA_SECTION(D_L03_001B8010) = {0};
DATA_ALIGNMENT(D_L03_001B8010, u32);

u32 D_L03_001B8118[] DATA_SECTION(D_L03_001B8118) = {
#include "data_inc/l03/D_L03_001B8118.inc"
};

MenuTextItem D_L03_001B8158[] DATA_SECTION(D_L03_001B8158) = {
#include "data_inc/l03/D_L03_001B8158.inc"
};
DATA_ALIGNMENT(D_L03_001B8158, u32);

MenuListScreen D_L03_001B8180 DATA_SECTION(D_L03_001B8180) = {
#include "data_inc/l03/D_L03_001B8180.inc"
};

MenuPage D_L03_001B81D0 DATA_SECTION(D_L03_001B81D0) = {
#include "data_inc/l03/D_L03_001B81D0.inc"
};

MenuLabelScreen D_L03_001B8258 DATA_SECTION(D_L03_001B8258) = {
#include "data_inc/l03/D_L03_001B8258.inc"
};

MenuTextItem D_L03_001B82B0[] DATA_SECTION(D_L03_001B82B0) = {
#include "data_inc/l03/D_L03_001B82B0.inc"
};
DATA_ALIGNMENT(D_L03_001B82B0, u32);

MenuListScreen D_L03_001B82D8 DATA_SECTION(D_L03_001B82D8) = {
#include "data_inc/l03/D_L03_001B82D8.inc"
};

MenuTextItem D_L03_001B8328[] DATA_SECTION(D_L03_001B8328) = {
#include "data_inc/l03/D_L03_001B8328.inc"
};

MenuListScreen D_L03_001B8490 DATA_SECTION(D_L03_001B8490) = {
#include "data_inc/l03/D_L03_001B8490.inc"
};

MenuPage D_L03_001B84E0 DATA_SECTION(D_L03_001B84E0) = {
#include "data_inc/l03/D_L03_001B84E0.inc"
};

MenuLabelScreen D_L03_001B8568 DATA_SECTION(D_L03_001B8568) = {
#include "data_inc/l03/D_L03_001B8568.inc"
};

MenuTextItem D_L03_001B85C0[] DATA_SECTION(D_L03_001B85C0) = {
#include "data_inc/l03/D_L03_001B85C0.inc"
};

MenuTextItem D_L03_001B85F0[] DATA_SECTION(D_L03_001B85F0) = {
#include "data_inc/l03/D_L03_001B85F0.inc"
};
DATA_ALIGNMENT(D_L03_001B85F0, u32);

MenuTextItem D_L03_001B8648[] DATA_SECTION(D_L03_001B8648) = {
#include "data_inc/l03/D_L03_001B8648.inc"
};
DATA_ALIGNMENT(D_L03_001B8648, u32);

MenuTextItem D_L03_001B8688[] DATA_SECTION(D_L03_001B8688) = {
#include "data_inc/l03/D_L03_001B8688.inc"
};

MenuTextItem D_L03_001B86E8[] DATA_SECTION(D_L03_001B86E8) = {
#include "data_inc/l03/D_L03_001B86E8.inc"
};
DATA_ALIGNMENT(D_L03_001B86E8, u32);

MenuTextItem D_L03_001B8710[] DATA_SECTION(D_L03_001B8710) = {
#include "data_inc/l03/D_L03_001B8710.inc"
};

MenuTextItem D_L03_001B8758[] DATA_SECTION(D_L03_001B8758) = {
#include "data_inc/l03/D_L03_001B8758.inc"
};
DATA_ALIGNMENT(D_L03_001B8758, u32);

MenuTextItem D_L03_001B8780[] DATA_SECTION(D_L03_001B8780) = {
#include "data_inc/l03/D_L03_001B8780.inc"
};
DATA_ALIGNMENT(D_L03_001B8780, u32);

MenuTextItem D_L03_001B87C0[] DATA_SECTION(D_L03_001B87C0) = {
#include "data_inc/l03/D_L03_001B87C0.inc"
};

MenuTextItem D_L03_001B8820[] DATA_SECTION(D_L03_001B8820) = {
#include "data_inc/l03/D_L03_001B8820.inc"
};
DATA_ALIGNMENT(D_L03_001B8820, u32);

MenuTextItem D_L03_001B8848[] DATA_SECTION(D_L03_001B8848) = {
#include "data_inc/l03/D_L03_001B8848.inc"
};
DATA_ALIGNMENT(D_L03_001B8848, u32);

MenuTextItem D_L03_001B88A0[] DATA_SECTION(D_L03_001B88A0) = {
#include "data_inc/l03/D_L03_001B88A0.inc"
};
DATA_ALIGNMENT(D_L03_001B88A0, u32);

MenuTextItem D_L03_001B88E0[] DATA_SECTION(D_L03_001B88E0) = {
#include "data_inc/l03/D_L03_001B88E0.inc"
};
DATA_ALIGNMENT(D_L03_001B88E0, u32);

MenuTextItem D_L03_001B8920[] DATA_SECTION(D_L03_001B8920) = {
#include "data_inc/l03/D_L03_001B8920.inc"
};

MenuTextItem D_L03_001B8968[] DATA_SECTION(D_L03_001B8968) = {
#include "data_inc/l03/D_L03_001B8968.inc"
};

MenuTextItem D_L03_001B89B0[] DATA_SECTION(D_L03_001B89B0) = {
#include "data_inc/l03/D_L03_001B89B0.inc"
};

u32 D_L03_001B89E0[] DATA_SECTION(D_L03_001B89E0) = {
#include "data_inc/l03/D_L03_001B89E0.inc"
};

MenuListScreen D_L03_001B8A78 DATA_SECTION(D_L03_001B8A78) = {
#include "data_inc/l03/D_L03_001B8A78.inc"
};

MenuPage D_L03_001B8AC8 DATA_SECTION(D_L03_001B8AC8) = {
#include "data_inc/l03/D_L03_001B8AC8.inc"
};

MenuTextItem D_L03_001B8B50[] DATA_SECTION(D_L03_001B8B50) = {
#include "data_inc/l03/D_L03_001B8B50.inc"
};

MenuTextItem D_L03_001B8B68[] DATA_SECTION(D_L03_001B8B68) = {
#include "data_inc/l03/D_L03_001B8B68.inc"
};

MenuTextItem D_L03_001B8B80[] DATA_SECTION(D_L03_001B8B80) = {
#include "data_inc/l03/D_L03_001B8B80.inc"
};

MenuListScreen D_L03_001B8B98 DATA_SECTION(D_L03_001B8B98) = {
#include "data_inc/l03/D_L03_001B8B98.inc"
};

MenuListScreen D_L03_001B8BE8 DATA_SECTION(D_L03_001B8BE8) = {
#include "data_inc/l03/D_L03_001B8BE8.inc"
};

MenuListScreen D_L03_001B8C38 DATA_SECTION(D_L03_001B8C38) = {
#include "data_inc/l03/D_L03_001B8C38.inc"
};

u32 D_L03_001B8C88[] DATA_SECTION(D_L03_001B8C88) = {
#include "data_inc/l03/D_L03_001B8C88.inc"
};

MenuListScreen D_L03_001B8D68 DATA_SECTION(D_L03_001B8D68) = {
#include "data_inc/l03/D_L03_001B8D68.inc"
};

MenuPage D_L03_001B8DB8 DATA_SECTION(D_L03_001B8DB8) = {
#include "data_inc/l03/D_L03_001B8DB8.inc"
};

MenuPage D_L03_001B8E40 DATA_SECTION(D_L03_001B8E40) = {
#include "data_inc/l03/D_L03_001B8E40.inc"
};

MenuLabelScreen D_L03_001B8EC8 DATA_SECTION(D_L03_001B8EC8) = {
#include "data_inc/l03/D_L03_001B8EC8.inc"
};

MenuTextItem D_L03_001B8F20[] DATA_SECTION(D_L03_001B8F20) = {
#include "data_inc/l03/D_L03_001B8F20.inc"
};

MenuListScreen D_L03_001B8F68 DATA_SECTION(D_L03_001B8F68) = {
#include "data_inc/l03/D_L03_001B8F68.inc"
};

MenuPage D_L03_001B8FB8 DATA_SECTION(D_L03_001B8FB8) = {
#include "data_inc/l03/D_L03_001B8FB8.inc"
};

MenuLabelScreen D_L03_001B9040 DATA_SECTION(D_L03_001B9040) = {
#include "data_inc/l03/D_L03_001B9040.inc"
};

u32 D_L03_001B9098[] DATA_SECTION(D_L03_001B9098) = {
#include "data_inc/l03/D_L03_001B9098.inc"
};

u32 D_L03_001B90C0[] DATA_SECTION(D_L03_001B90C0) = {
#include "data_inc/l03/D_L03_001B90C0.inc"
};

u32 D_L03_001B9100[] DATA_SECTION(D_L03_001B9100) = {
#include "data_inc/l03/D_L03_001B9100.inc"
};

MenuPage D_L03_001B9188 DATA_SECTION(D_L03_001B9188) = {
#include "data_inc/l03/D_L03_001B9188.inc"
};

MenuLabelScreen D_L03_001B9210 DATA_SECTION(D_L03_001B9210) = {
#include "data_inc/l03/D_L03_001B9210.inc"
};

u32 D_L03_001B9268[] DATA_SECTION(D_L03_001B9268) = {
#include "data_inc/l03/D_L03_001B9268.inc"
};

u32 D_L03_001B92B8[] DATA_SECTION(D_L03_001B92B8) = {
#include "data_inc/l03/D_L03_001B92B8.inc"
};

u32 D_L03_001B92E8[] DATA_SECTION(D_L03_001B92E8) = {
#include "data_inc/l03/D_L03_001B92E8.inc"
};

MenuPage D_L03_001B93C0 DATA_SECTION(D_L03_001B93C0) = {
#include "data_inc/l03/D_L03_001B93C0.inc"
};

u32 D_L03_001B9448[] DATA_SECTION(D_L03_001B9448) = {
#include "data_inc/l03/D_L03_001B9448.inc"
};

MenuGridCell D_L03_001BA5F0[15] DATA_SECTION(D_L03_001BA5F0) = {0};
DATA_ALIGNMENT(D_L03_001BA5F0, u16);

int D_L03_001BA688[16] DATA_SECTION(D_L03_001BA688) = {0};

MenuGridCell D_L03_001BA6C8[14] DATA_SECTION(D_L03_001BA6C8) = {0};
DATA_ALIGNMENT(D_L03_001BA6C8, u32);

int D_L03_001BA758[14] DATA_SECTION(D_L03_001BA758) = {0};

int D_L03_001BA790[14] DATA_SECTION(D_L03_001BA790) = {0};

u32 D_L03_001BA7C8[70] DATA_SECTION(D_L03_001BA7C8) = {0};

int kerwan_moby_killed[64] DATA_SECTION(D_L03_001BA8E0) = {0};

u32 kerwan_current_level_state[20] DATA_SECTION(D_L03_001BA9E0) = {0};

u32 kerwan_current_moby_states[772] DATA_SECTION(D_L03_001BAA30) = {0};

u32 kerwan_checkpoint_level_state[] DATA_SECTION(D_L03_001BB640) = {
#include "data_inc/l03/D_L03_001BB640.inc"
};

float D_L03_001BE1F0[] DATA_SECTION(D_L03_001BE1F0) = {
#include "data_inc/l03/D_L03_001BE1F0.inc"
};

u32 D_L03_001BE850[] DATA_SECTION(D_L03_001BE850) = {
#include "data_inc/l03/D_L03_001BE850.inc"
};

float D_L03_001BECF0[] DATA_SECTION(D_L03_001BECF0) = {
#include "data_inc/l03/D_L03_001BECF0.inc"
};

float D_L03_001BF350[] DATA_SECTION(D_L03_001BF350) = {
#include "data_inc/l03/D_L03_001BF350.inc"
};

u32 D_L03_001BF5C0[] DATA_SECTION(D_L03_001BF5C0) = {
#include "data_inc/l03/D_L03_001BF5C0.inc"
};

float D_L03_001BF740[] DATA_SECTION(D_L03_001BF740) = {
#include "data_inc/l03/D_L03_001BF740.inc"
};

float D_L03_001BF9B0[] DATA_SECTION(D_L03_001BF9B0) = {
#include "data_inc/l03/D_L03_001BF9B0.inc"
};

u32 D_L03_001BFCC0[] DATA_SECTION(D_L03_001BFCC0) = {
#include "data_inc/l03/D_L03_001BFCC0.inc"
};

float D_L03_001BFFC0[] DATA_SECTION(D_L03_001BFFC0) = {
#include "data_inc/l03/D_L03_001BFFC0.inc"
};

u8 D_L03_001C0000[] DATA_SECTION(D_L03_001C0000) = {
#include "data_inc/l03/D_L03_001C0000.inc"
};

u8 D_L03_001C0003[] DATA_SECTION(D_L03_001C0003) = {
#include "data_inc/l03/D_L03_001C0003.inc"
};

u8 D_L03_001C0005[] DATA_SECTION(D_L03_001C0005) = {
#include "data_inc/l03/D_L03_001C0005.inc"
};

u8 D_L03_001C0017[] DATA_SECTION(D_L03_001C0017) = {
#include "data_inc/l03/D_L03_001C0017.inc"
};

u8 D_L03_001C001C[] DATA_SECTION(D_L03_001C001C) = {
#include "data_inc/l03/D_L03_001C001C.inc"
};

u8 D_L03_001C001F[] DATA_SECTION(D_L03_001C001F) = {
#include "data_inc/l03/D_L03_001C001F.inc"
};

u8 D_L03_001C0025[] DATA_SECTION(D_L03_001C0025) = {
#include "data_inc/l03/D_L03_001C0025.inc"
};

float D_L03_001C02D0[] DATA_SECTION(D_L03_001C02D0) = {
#include "data_inc/l03/D_L03_001C02D0.inc"
};

u32 D_L03_001C0570[] DATA_SECTION(D_L03_001C0570) = {
#include "data_inc/l03/D_L03_001C0570.inc"
};

u32 D_L03_001C0750[] DATA_SECTION(D_L03_001C0750) = {
#include "data_inc/l03/D_L03_001C0750.inc"
};

char D_L03_001C224C[4] DATA_SECTION(D_L03_001C224C) =
#include "data_inc/l03/D_L03_001C224C.inc"
    ;

u32 D_L03_001C2250[] DATA_SECTION(D_L03_001C2250) = {
#include "data_inc/l03/D_L03_001C2250.inc"
};

u32 D_L03_001C2B10[] DATA_SECTION(D_L03_001C2B10) = {
#include "data_inc/l03/D_L03_001C2B10.inc"
};

u32 D_L03_001C2BA0[] DATA_SECTION(D_L03_001C2BA0) = {
#include "data_inc/l03/D_L03_001C2BA0.inc"
};

u32 D_L03_001C3130[] DATA_SECTION(D_L03_001C3130) = {
#include "data_inc/l03/D_L03_001C3130.inc"
};

u32 D_L03_001C3330[] DATA_SECTION(D_L03_001C3330) = {
#include "data_inc/l03/D_L03_001C3330.inc"
};

u32 kerwan_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L03_001C4030) = {
#include "data_inc/l03/D_L03_001C4030.inc"
};

u32 textured_grid_scratchpad_index_table[] DATA_SECTION(D_L03_001CB180) = {
#include "data_inc/l03/D_L03_001CB180.inc"
};

float D_L03_001CBCE0[] DATA_SECTION(D_L03_001CBCE0) = {
#include "data_inc/l03/D_L03_001CBCE0.inc"
};

u32 D_L03_001CC0C0[] DATA_SECTION(D_L03_001CC0C0) = {
#include "data_inc/l03/D_L03_001CC0C0.inc"
};

float D_L03_001CC2A0[] DATA_SECTION(D_L03_001CC2A0) = {
#include "data_inc/l03/D_L03_001CC2A0.inc"
};

float D_L03_001CC490[] DATA_SECTION(D_L03_001CC490) = {
#include "data_inc/l03/D_L03_001CC490.inc"
};

u32 D_L03_001CC8B0[] DATA_SECTION(D_L03_001CC8B0) = {
#include "data_inc/l03/D_L03_001CC8B0.inc"
};

float D_L03_001CCAB0[] DATA_SECTION(D_L03_001CCAB0) = {
#include "data_inc/l03/D_L03_001CCAB0.inc"
};

float D_L03_001CCCC0[] DATA_SECTION(D_L03_001CCCC0) = {
#include "data_inc/l03/D_L03_001CCCC0.inc"
};

u32 D_L03_001CD0E0[] DATA_SECTION(D_L03_001CD0E0) = {
#include "data_inc/l03/D_L03_001CD0E0.inc"
};

float D_L03_001CD2E0[] DATA_SECTION(D_L03_001CD2E0) = {
#include "data_inc/l03/D_L03_001CD2E0.inc"
};

float D_L03_001CD4F0[] DATA_SECTION(D_L03_001CD4F0) = {
#include "data_inc/l03/D_L03_001CD4F0.inc"
};

u32 D_L03_001CD7C0[] DATA_SECTION(D_L03_001CD7C0) = {
#include "data_inc/l03/D_L03_001CD7C0.inc"
};

u32 D_L03_001CD980[] DATA_SECTION(D_L03_001CD980) = {
#include "data_inc/l03/D_L03_001CD980.inc"
};

u8 D_L03_001D0000 DATA_SECTION(D_L03_001D0000) = 0;

u8 D_L03_001D0001[20] DATA_SECTION(D_L03_001D0001) = {0};

u8 D_L03_001D0015[6] DATA_SECTION(D_L03_001D0015) = {0};

u8 D_L03_001D001B[2] DATA_SECTION(D_L03_001D001B) = {0};

u8 D_L03_001D001D[6] DATA_SECTION(D_L03_001D001D) = {0};

u8 D_L03_001D0023 DATA_SECTION(D_L03_001D0023) = 0;

u16 D_L03_001D0024[5] DATA_SECTION(D_L03_001D0024) = {0};

u16 D_L03_001D002E[] DATA_SECTION(D_L03_001D002E) = {
#include "data_inc/l03/D_L03_001D002E.inc"
};

u32 D_L03_001D8840[] DATA_SECTION(D_L03_001D8840) = {
#include "data_inc/l03/D_L03_001D8840.inc"
};

u32 D_L03_001DC440[] DATA_SECTION(D_L03_001DC440) = {
#include "data_inc/l03/D_L03_001DC440.inc"
};

u32 kerwan_textured_grid[] DATA_SECTION(D_L03_001DC460) = {
#include "data_inc/l03/D_L03_001DC460.inc"
};

u32 D_L03_001DC4C0[3792] DATA_SECTION(D_L03_001DC4C0) = {0};

u16 D_L03_001E0000 DATA_SECTION(D_L03_001E0000) = 0;

u8 D_L03_001E0002[27] DATA_SECTION(D_L03_001E0002) = {0};

u8 D_L03_001E001D DATA_SECTION(D_L03_001E001D) = 0;

u8 D_L03_001E001E[3] DATA_SECTION(D_L03_001E001E) = {0};

u8 D_L03_001E0021[3] DATA_SECTION(D_L03_001E0021) = {0};

u8 D_L03_001E0024[3] DATA_SECTION(D_L03_001E0024) = {0};

u8 D_L03_001E0027[5] DATA_SECTION(D_L03_001E0027) = {0};

u32 D_L03_001E002C DATA_SECTION(D_L03_001E002C) = 0;

u32 D_L03_001E0030[] DATA_SECTION(D_L03_001E0030) = {
#include "data_inc/l03/D_L03_001E0030.inc"
};

u32 D_L03_001E0F9C DATA_SECTION(D_L03_001E0F9C) = 0;

u32 D_L03_001E11AC DATA_SECTION(D_L03_001E11AC) = 0;

u32 D_L03_001E11F4[] DATA_SECTION(D_L03_001E11F4) = {
#include "data_inc/l03/D_L03_001E11F4.inc"
};

u32 D_L03_001E147C[] DATA_SECTION(D_L03_001E147C) = {
#include "data_inc/l03/D_L03_001E147C.inc"
};

char D_L03_001E1AE0[24] DATA_SECTION(D_L03_001E1AE0) =
#include "data_inc/l03/D_L03_001E1AE0.inc"
    ;

char D_L03_001E1AF8[24] DATA_SECTION(D_L03_001E1AF8) =
#include "data_inc/l03/D_L03_001E1AF8.inc"
    ;

char D_L03_001E1B10[24] DATA_SECTION(D_L03_001E1B10) =
#include "data_inc/l03/D_L03_001E1B10.inc"
    ;

char D_L03_001E1B28[24] DATA_SECTION(D_L03_001E1B28) =
#include "data_inc/l03/D_L03_001E1B28.inc"
    ;

char D_L03_001E1B40[24] DATA_SECTION(D_L03_001E1B40) =
#include "data_inc/l03/D_L03_001E1B40.inc"
    ;

char D_L03_001E1B58[24] DATA_SECTION(D_L03_001E1B58) =
#include "data_inc/l03/D_L03_001E1B58.inc"
    ;

char D_L03_001E1B70[24] DATA_SECTION(D_L03_001E1B70) =
#include "data_inc/l03/D_L03_001E1B70.inc"
    ;

char D_L03_001E1B88[24] DATA_SECTION(D_L03_001E1B88) =
#include "data_inc/l03/D_L03_001E1B88.inc"
    ;

char D_L03_001E1BA0[24] DATA_SECTION(D_L03_001E1BA0) =
#include "data_inc/l03/D_L03_001E1BA0.inc"
    ;

char D_L03_001E1BB8[32] DATA_SECTION(D_L03_001E1BB8) =
#include "data_inc/l03/D_L03_001E1BB8.inc"
    ;

u32 D_L03_001E1BD8[] DATA_SECTION(D_L03_001E1BD8) = {
#include "data_inc/l03/D_L03_001E1BD8.inc"
};

char l03_train_engine_no_cars_warning_format[56] DATA_SECTION(D_L03_001E2700) =
#include "data_inc/l03/D_L03_001E2700.inc"
    ;

char train_missing_master_warning_format[] DATA_SECTION(D_L03_001E2738) =
#include "data_inc/l03/D_L03_001E2738.inc"
    ;

char train_end_path_missing_stop_node_warning[136] DATA_SECTION(D_L03_001E2768) =
#include "data_inc/l03/D_L03_001E2768.inc"
    ;

u32 D_L03_001E2810[] DATA_SECTION(D_L03_001E2810) = {
#include "data_inc/l03/D_L03_001E2810.inc"
};

u32 D_L03_001E28B4[] DATA_SECTION(D_L03_001E28B4) = {
#include "data_inc/l03/D_L03_001E28B4.inc"
};

u32 D_L03_001E2AB8[2] DATA_SECTION(D_L03_001E2AB8) = {0};

u32 D_L03_001E2BA8[2] DATA_SECTION(D_L03_001E2BA8) = {0};

u32 D_L03_001E2CC4[3] DATA_SECTION(D_L03_001E2CC4) = {0};

u32 spline_moby_missing_path_warning_format[] DATA_SECTION(D_L03_001E2D18) = {
#include "data_inc/l03/D_L03_001E2D18.inc"
};

char spawner_spawn_failure_format[64] DATA_SECTION(D_L03_001E3290) =
#include "data_inc/l03/D_L03_001E3290.inc"
    ;

u32 D_L03_001E32F8[2] DATA_SECTION(D_L03_001E32F8) = {0};

u32 D_L03_001E331C DATA_SECTION(D_L03_001E331C) = 0;

u32 D_L03_001E3338[] DATA_SECTION(D_L03_001E3338) = {
#include "data_inc/l03/D_L03_001E3338.inc"
};

u32 D_L03_001E3488[2] DATA_SECTION(D_L03_001E3488) = {0};

u32 D_L03_001E3504[3] DATA_SECTION(D_L03_001E3504) = {0};

u32 D_L03_001E3528[2] DATA_SECTION(D_L03_001E3528) = {0};

u32 D_L03_001E3548[] DATA_SECTION(D_L03_001E3548) = {
#include "data_inc/l03/D_L03_001E3548.inc"
};

u32 kerwan_mine_flash[] DATA_SECTION(D_L03_001E35A0) = {
#include "data_inc/l03/D_L03_001E35A0.inc"
};

u32 D_L03_001E3608[2] DATA_SECTION(D_L03_001E3608) = {0};

u32 D_L03_001E3628[] DATA_SECTION(D_L03_001E3628) = {
#include "data_inc/l03/D_L03_001E3628.inc"
};

u32 D_L03_001E3734[] DATA_SECTION(D_L03_001E3734) = {
#include "data_inc/l03/D_L03_001E3734.inc"
};

char path_mover_spawner_bad_path_format[56] DATA_SECTION(D_L03_001E38E0) =
#include "data_inc/l03/D_L03_001E38E0.inc"
    ;

char kerwan_qwark_no_hero_cuboid_msg[56] DATA_SECTION(D_L03_001E3918) =
#include "data_inc/l03/D_L03_001E3918.inc"
    ;

char kerwan_qwark_no_cutscene_moby_msg[48] DATA_SECTION(D_L03_001E3950) =
#include "data_inc/l03/D_L03_001E3950.inc"
    ;

u32 kerwan_qwark_no_segment_switch_msg[] DATA_SECTION(D_L03_001E3980) = {
#include "data_inc/l03/D_L03_001E3980.inc"
};
