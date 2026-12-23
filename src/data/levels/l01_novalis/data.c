/* Level 01 (Novalis), its data records
   data: 0x00166500 to 0x0020BDC0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/moby.h"

float D_L01_00166500[] DATA_SECTION(D_L01_00166500) = {
#include "data_inc/l01/D_L01_00166500.inc"
};

u32 l01_camera[80] DATA_SECTION(D_L01_00167180) = {0};

u32 novalis_camera_pos[6] DATA_SECTION(D_L01_001672C0) = {0};

float novalis_camera_yaw[10] DATA_SECTION(D_L01_001672D8) = {0};

int novalis_current_camera DATA_SECTION(D_L01_00167300) = {0};

u32 novalis_previous_camera[11] DATA_SECTION(D_L01_00167304) = {0};

float novalis_camera_view_up_axis[104] DATA_SECTION(D_L01_00167330) = {0};

u32 D_L01_001674D0[] DATA_SECTION(D_L01_001674D0) = {
#include "data_inc/l01/D_L01_001674D0.inc"
};

u32 D_L01_0016A540[] DATA_SECTION(D_L01_0016A540) = {
#include "data_inc/l01/D_L01_0016A540.inc"
};

int novalis_render_setup_packet_default[] DATA_SECTION(D_L01_0016CC80) = {
#include "data_inc/l01/D_L01_0016CC80.inc"
};

u32 novalis_cutscene_state[120] DATA_SECTION(D_L01_0016CD60) = {0};

u32 novalis_view_params[] DATA_SECTION(D_L01_0016CF40) = {
#include "data_inc/l01/D_L01_0016CF40.inc"
};

u8 D_L01_00170000 DATA_SECTION(D_L01_00170000) = 0;

u8 D_L01_00170001[2] DATA_SECTION(D_L01_00170001) = {0};

u8 D_L01_00170003[4] DATA_SECTION(D_L01_00170003) = {0};

u8 D_L01_00170007[8] DATA_SECTION(D_L01_00170007) = {0};

u8 D_L01_0017000F[3] DATA_SECTION(D_L01_0017000F) = {0};

u8 D_L01_00170012[3] DATA_SECTION(D_L01_00170012) = {0};

u8 D_L01_00170015[2] DATA_SECTION(D_L01_00170015) = {0};

u8 D_L01_00170017[2] DATA_SECTION(D_L01_00170017) = {0};

u8 D_L01_00170019[9] DATA_SECTION(D_L01_00170019) = {0};

u8 D_L01_00170022[31] DATA_SECTION(D_L01_00170022) = {0};

u8 D_L01_00170041[] DATA_SECTION(D_L01_00170041) = {
#include "data_inc/l01/D_L01_00170041.inc"
};

int novalis_resource_buffers[16] DATA_SECTION(D_L01_00174300) = {0};

u32 novalis_coll_hit[6] DATA_SECTION(D_L01_00174340) = {0};

Moby *novalis_coll_hit_moby DATA_SECTION(D_L01_00174358) = 0;

u32 novalis_coll_hit_type DATA_SECTION(D_L01_0017435C) = 0;

u32 novalis_coll_hit_point[2] DATA_SECTION(D_L01_00174360) = {0};

float novalis_coll_hit_point_z[2] DATA_SECTION(D_L01_00174368) = {0};

u32 novalis_coll_resolved_pos[4] DATA_SECTION(D_L01_00174370) = {0};

u32 D_L01_00174380[4128] DATA_SECTION(D_L01_00174380) = {0};

Moby *novalis_coll_sphere_moby_hits[128] DATA_SECTION(D_L01_00178400) = {0};

u32 novalis_moby_hits[] DATA_SECTION(D_L01_00178600) = {
#include "data_inc/l01/D_L01_00178600.inc"
};

HelpState novalis_help_popup_state[] DATA_SECTION(D_L01_00179910) = {
#include "data_inc/l01/D_L01_00179910.inc"
};

u32 novalis_idle_fidgets[] DATA_SECTION(D_L01_00179D90) = {
#include "data_inc/l01/D_L01_00179D90.inc"
};

u32 novalis_idle_fidget_wait_timers[] DATA_SECTION(D_L01_00179DF0) = {
#include "data_inc/l01/D_L01_00179DF0.inc"
};

u32 novalis_item_defs[] DATA_SECTION(D_L01_00179FC0) = {
#include "data_inc/l01/D_L01_00179FC0.inc"
};

u32 novalis_hero_joint_eases[] DATA_SECTION(D_L01_0017AB80) = {
#include "data_inc/l01/D_L01_0017AB80.inc"
};

u32 novalis_hologuise_joint_ease_head_scale[] DATA_SECTION(D_L01_0017C0CC) = {
#include "data_inc/l01/D_L01_0017C0CC.inc"
};

HeroAttack novalis_attack_records[] DATA_SECTION(D_L01_0017C128) = {
#include "data_inc/l01/D_L01_0017C128.inc"
};
DATA_ALIGNMENT(D_L01_0017C128, u32);

float novalis_hero_speed_steps[] DATA_SECTION(D_L01_0017C2B8) = {
#include "data_inc/l01/D_L01_0017C2B8.inc"
};

float novalis_hero_speed_steps_6[] DATA_SECTION(D_L01_0017C2D0) = {
#include "data_inc/l01/D_L01_0017C2D0.inc"
};

u32 novalis_hero_run_jump_anim_ids[] DATA_SECTION(D_L01_0017C2D8) = {
#include "data_inc/l01/D_L01_0017C2D8.inc"
};

float novalis_hero_anim_blend_curves[] DATA_SECTION(D_L01_0017C2F0) = {
#include "data_inc/l01/D_L01_0017C2F0.inc"
};

HeroVelocityKey novalis_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L01_0017C420) = {
#include "data_inc/l01/D_L01_0017C420.inc"
};
DATA_ALIGNMENT(D_L01_0017C420, u32);

HeroVelocityKey novalis_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L01_0017C460) = {
#include "data_inc/l01/D_L01_0017C460.inc"
};

u32 novalis_hero_swim_speed_by_frame[] DATA_SECTION(D_L01_0017C4C0) = {
#include "data_inc/l01/D_L01_0017C4C0.inc"
};

u32 novalis_hero_scale_manipulator[64] DATA_SECTION(D_L01_0017C840) = {0};

u32 novalis_big_head_manipulator[] DATA_SECTION(D_L01_0017C940) = {
#include "data_inc/l01/D_L01_0017C940.inc"
};

HudRingSlot D_L01_0017DFC0[] DATA_SECTION(D_L01_0017DFC0) = {
#include "data_inc/l01/D_L01_0017DFC0.inc"
};

u32 D_L01_0017E0A0[] DATA_SECTION(D_L01_0017E0A0) = {
#include "data_inc/l01/D_L01_0017E0A0.inc"
};

u8 D_L01_00180000[5] DATA_SECTION(D_L01_00180000) = {0};

u8 D_L01_00180005[3] DATA_SECTION(D_L01_00180005) = {0};

u32 D_L01_00180008 DATA_SECTION(D_L01_00180008) = 0;

u16 D_L01_0018000C DATA_SECTION(D_L01_0018000C) = 0;

u8 D_L01_0018000E[5] DATA_SECTION(D_L01_0018000E) = {0};

u8 D_L01_00180013[5] DATA_SECTION(D_L01_00180013) = {0};

u16 D_L01_00180018 DATA_SECTION(D_L01_00180018) = 0;

u16 D_L01_0018001A[4] DATA_SECTION(D_L01_0018001A) = {0};

u16 D_L01_00180022[11] DATA_SECTION(D_L01_00180022) = {0};

u32 D_L01_00180038 DATA_SECTION(D_L01_00180038) = 0;

u8 D_L01_0018003C DATA_SECTION(D_L01_0018003C) = 0;

u8 D_L01_0018003D[899] DATA_SECTION(D_L01_0018003D) = {0};

float novalis_directional_lights[256] DATA_SECTION(D_L01_001803C0) = {0};

u32 novalis_point_lights[] DATA_SECTION(D_L01_001807C0) = {
#include "data_inc/l01/D_L01_001807C0.inc"
};

Mission D_L01_00185140[] DATA_SECTION(D_L01_00185140) = {
#include "data_inc/l01/D_L01_00185140.inc"
};

MapIcon D_L01_00185190[] DATA_SECTION(D_L01_00185190) = {
#include "data_inc/l01/D_L01_00185190.inc"
};

Mission D_L01_001851E0[] DATA_SECTION(D_L01_001851E0) = {
#include "data_inc/l01/D_L01_001851E0.inc"
};

MapIcon D_L01_001852A8[] DATA_SECTION(D_L01_001852A8) = {
#include "data_inc/l01/D_L01_001852A8.inc"
};

Mission D_L01_00185370[] DATA_SECTION(D_L01_00185370) = {
#include "data_inc/l01/D_L01_00185370.inc"
};

MapIcon D_L01_00185460[] DATA_SECTION(D_L01_00185460) = {
#include "data_inc/l01/D_L01_00185460.inc"
};

Mission D_L01_00185578[] DATA_SECTION(D_L01_00185578) = {
#include "data_inc/l01/D_L01_00185578.inc"
};

MapIcon D_L01_001856E0[] DATA_SECTION(D_L01_001856E0) = {
#include "data_inc/l01/D_L01_001856E0.inc"
};

Mission D_L01_001858E8[] DATA_SECTION(D_L01_001858E8) = {
#include "data_inc/l01/D_L01_001858E8.inc"
};

MapIcon D_L01_00185960[] DATA_SECTION(D_L01_00185960) = {
#include "data_inc/l01/D_L01_00185960.inc"
};

Mission D_L01_00185A00[] DATA_SECTION(D_L01_00185A00) = {
#include "data_inc/l01/D_L01_00185A00.inc"
};

MapIcon D_L01_00185AF0[] DATA_SECTION(D_L01_00185AF0) = {
#include "data_inc/l01/D_L01_00185AF0.inc"
};

Mission D_L01_00185C08[] DATA_SECTION(D_L01_00185C08) = {
#include "data_inc/l01/D_L01_00185C08.inc"
};

MapIcon D_L01_00185D48[] DATA_SECTION(D_L01_00185D48) = {
#include "data_inc/l01/D_L01_00185D48.inc"
};

Mission D_L01_00185E60[] DATA_SECTION(D_L01_00185E60) = {
#include "data_inc/l01/D_L01_00185E60.inc"
};

MapIcon D_L01_00185F00[] DATA_SECTION(D_L01_00185F00) = {
#include "data_inc/l01/D_L01_00185F00.inc"
};

Mission D_L01_00185FA0[] DATA_SECTION(D_L01_00185FA0) = {
#include "data_inc/l01/D_L01_00185FA0.inc"
};

MapIcon D_L01_001860E0[] DATA_SECTION(D_L01_001860E0) = {
#include "data_inc/l01/D_L01_001860E0.inc"
};

Mission D_L01_00186248[] DATA_SECTION(D_L01_00186248) = {
#include "data_inc/l01/D_L01_00186248.inc"
};

MapIcon D_L01_00186298[] DATA_SECTION(D_L01_00186298) = {
#include "data_inc/l01/D_L01_00186298.inc"
};

Mission D_L01_00186310[] DATA_SECTION(D_L01_00186310) = {
#include "data_inc/l01/D_L01_00186310.inc"
};

MapIcon D_L01_001864A0[] DATA_SECTION(D_L01_001864A0) = {
#include "data_inc/l01/D_L01_001864A0.inc"
};

Mission D_L01_001865E0[] DATA_SECTION(D_L01_001865E0) = {
#include "data_inc/l01/D_L01_001865E0.inc"
};

MapIcon D_L01_00186748[] DATA_SECTION(D_L01_00186748) = {
#include "data_inc/l01/D_L01_00186748.inc"
};

Mission D_L01_001868D8[] DATA_SECTION(D_L01_001868D8) = {
#include "data_inc/l01/D_L01_001868D8.inc"
};

MapIcon D_L01_001869C8[] DATA_SECTION(D_L01_001869C8) = {
#include "data_inc/l01/D_L01_001869C8.inc"
};

Mission D_L01_00186AB8[] DATA_SECTION(D_L01_00186AB8) = {
#include "data_inc/l01/D_L01_00186AB8.inc"
};

MapIcon D_L01_00186B30[] DATA_SECTION(D_L01_00186B30) = {
#include "data_inc/l01/D_L01_00186B30.inc"
};

Mission D_L01_00186BD0[] DATA_SECTION(D_L01_00186BD0) = {
#include "data_inc/l01/D_L01_00186BD0.inc"
};

MapIcon D_L01_00186D10[] DATA_SECTION(D_L01_00186D10) = {
#include "data_inc/l01/D_L01_00186D10.inc"
};

Mission D_L01_00186E28[] DATA_SECTION(D_L01_00186E28) = {
#include "data_inc/l01/D_L01_00186E28.inc"
};

MapIcon D_L01_00186F40[] DATA_SECTION(D_L01_00186F40) = {
#include "data_inc/l01/D_L01_00186F40.inc"
};

Mission D_L01_00187030[] DATA_SECTION(D_L01_00187030) = {
#include "data_inc/l01/D_L01_00187030.inc"
};

MapIcon D_L01_00187148[] DATA_SECTION(D_L01_00187148) = {
#include "data_inc/l01/D_L01_00187148.inc"
};

Mission D_L01_00187210[] DATA_SECTION(D_L01_00187210) = {
#include "data_inc/l01/D_L01_00187210.inc"
};

MapIcon D_L01_00187288[] DATA_SECTION(D_L01_00187288) = {
#include "data_inc/l01/D_L01_00187288.inc"
};

Mission D_L01_00187328[] DATA_SECTION(D_L01_00187328) = {
#include "data_inc/l01/D_L01_00187328.inc"
};

u32 D_L01_00187378[] DATA_SECTION(D_L01_00187378) = {
#include "data_inc/l01/D_L01_00187378.inc"
};

u16 D_L01_00190000 DATA_SECTION(D_L01_00190000) = 0;

u8 D_L01_00190002[3] DATA_SECTION(D_L01_00190002) = {0};

u8 D_L01_00190005 DATA_SECTION(D_L01_00190005) = 0;

u16 D_L01_00190006[2] DATA_SECTION(D_L01_00190006) = {0};

u8 D_L01_0019000A[3] DATA_SECTION(D_L01_0019000A) = {0};

u8 D_L01_0019000D[7] DATA_SECTION(D_L01_0019000D) = {0};

u8 D_L01_00190014[3] DATA_SECTION(D_L01_00190014) = {0};

u8 D_L01_00190017[2] DATA_SECTION(D_L01_00190017) = {0};

u8 D_L01_00190019[8] DATA_SECTION(D_L01_00190019) = {0};

u8 D_L01_00190021[15] DATA_SECTION(D_L01_00190021) = {0};

u8 D_L01_00190030[9] DATA_SECTION(D_L01_00190030) = {0};

u8 D_L01_00190039[65479] DATA_SECTION(D_L01_00190039) = {0};

u16 D_L01_001A0000[3] DATA_SECTION(D_L01_001A0000) = {0};

u8 D_L01_001A0006[3] DATA_SECTION(D_L01_001A0006) = {0};

u8 D_L01_001A0009[8] DATA_SECTION(D_L01_001A0009) = {0};

u8 D_L01_001A0011[9] DATA_SECTION(D_L01_001A0011) = {0};

u16 D_L01_001A001A DATA_SECTION(D_L01_001A001A) = 0;

u32 D_L01_001A001C[2] DATA_SECTION(D_L01_001A001C) = {0};

u8 D_L01_001A0024 DATA_SECTION(D_L01_001A0024) = 0;

u8 D_L01_001A0025[10] DATA_SECTION(D_L01_001A0025) = {0};

u8 D_L01_001A002F[17] DATA_SECTION(D_L01_001A002F) = {0};

u8 D_L01_001A0040 DATA_SECTION(D_L01_001A0040) = 0;

u8 D_L01_001A0041[49023] DATA_SECTION(D_L01_001A0041) = {0};

u32 novalis_moby_groups[112] DATA_SECTION(D_L01_001ABFC0) = {0};

u32 novalis_active_mobies[4000] DATA_SECTION(D_L01_001AC180) = {0};

u16 D_L01_001B0000 DATA_SECTION(D_L01_001B0000) = 0;

u8 D_L01_001B0002[5] DATA_SECTION(D_L01_001B0002) = {0};

u8 D_L01_001B0007[4] DATA_SECTION(D_L01_001B0007) = {0};

u8 D_L01_001B000B[14] DATA_SECTION(D_L01_001B000B) = {0};

u8 D_L01_001B0019[2] DATA_SECTION(D_L01_001B0019) = {0};

u8 D_L01_001B001B[5] DATA_SECTION(D_L01_001B001B) = {0};

u16 D_L01_001B0020[3] DATA_SECTION(D_L01_001B0020) = {0};

u16 D_L01_001B0026[] DATA_SECTION(D_L01_001B0026) = {
#include "data_inc/l01/D_L01_001B0026.inc"
};

u32 D_L01_001B0930[] DATA_SECTION(D_L01_001B0930) = {
#include "data_inc/l01/D_L01_001B0930.inc"
};

u32 novalis_paths[240] DATA_SECTION(D_L01_001B0C30) = {0};

DialogStep D_L01_001B0FF0[] DATA_SECTION(D_L01_001B0FF0) = {
#include "data_inc/l01/D_L01_001B0FF0.inc"
};
DATA_ALIGNMENT(D_L01_001B0FF0, u32);

DialogStep D_L01_001B1080[] DATA_SECTION(D_L01_001B1080) = {
#include "data_inc/l01/D_L01_001B1080.inc"
};
DATA_ALIGNMENT(D_L01_001B1080, u32);

DialogStep D_L01_001B1110[] DATA_SECTION(D_L01_001B1110) = {
#include "data_inc/l01/D_L01_001B1110.inc"
};
DATA_ALIGNMENT(D_L01_001B1110, u32);

DialogStep D_L01_001B1168[] DATA_SECTION(D_L01_001B1168) = {
#include "data_inc/l01/D_L01_001B1168.inc"
};
DATA_ALIGNMENT(D_L01_001B1168, u32);

DialogStep D_L01_001B11C0[] DATA_SECTION(D_L01_001B11C0) = {
#include "data_inc/l01/D_L01_001B11C0.inc"
};
DATA_ALIGNMENT(D_L01_001B11C0, u32);

DialogStep D_L01_001B1218[] DATA_SECTION(D_L01_001B1218) = {
#include "data_inc/l01/D_L01_001B1218.inc"
};
DATA_ALIGNMENT(D_L01_001B1218, u32);

DialogStep D_L01_001B1270[] DATA_SECTION(D_L01_001B1270) = {
#include "data_inc/l01/D_L01_001B1270.inc"
};

DialogStep D_L01_001B12E0[] DATA_SECTION(D_L01_001B12E0) = {
#include "data_inc/l01/D_L01_001B12E0.inc"
};

DialogStep D_L01_001B1350[] DATA_SECTION(D_L01_001B1350) = {
#include "data_inc/l01/D_L01_001B1350.inc"
};
DATA_ALIGNMENT(D_L01_001B1350, u32);

DialogStep D_L01_001B13E0[] DATA_SECTION(D_L01_001B13E0) = {
#include "data_inc/l01/D_L01_001B13E0.inc"
};

DialogStep D_L01_001B1488[] DATA_SECTION(D_L01_001B1488) = {
#include "data_inc/l01/D_L01_001B1488.inc"
};
DATA_ALIGNMENT(D_L01_001B1488, u32);

DialogStep D_L01_001B1518[] DATA_SECTION(D_L01_001B1518) = {
#include "data_inc/l01/D_L01_001B1518.inc"
};
DATA_ALIGNMENT(D_L01_001B1518, u32);

DialogStep D_L01_001B1570[] DATA_SECTION(D_L01_001B1570) = {
#include "data_inc/l01/D_L01_001B1570.inc"
};

DialogStep D_L01_001B15E0[] DATA_SECTION(D_L01_001B15E0) = {
#include "data_inc/l01/D_L01_001B15E0.inc"
};
DATA_ALIGNMENT(D_L01_001B15E0, u32);

DialogStep D_L01_001B1670[] DATA_SECTION(D_L01_001B1670) = {
#include "data_inc/l01/D_L01_001B1670.inc"
};
DATA_ALIGNMENT(D_L01_001B1670, u32);

DialogStep D_L01_001B1700[] DATA_SECTION(D_L01_001B1700) = {
#include "data_inc/l01/D_L01_001B1700.inc"
};
DATA_ALIGNMENT(D_L01_001B1700, u32);

DialogStep D_L01_001B1758[] DATA_SECTION(D_L01_001B1758) = {
#include "data_inc/l01/D_L01_001B1758.inc"
};
DATA_ALIGNMENT(D_L01_001B1758, u32);

DialogStep D_L01_001B17B0[] DATA_SECTION(D_L01_001B17B0) = {
#include "data_inc/l01/D_L01_001B17B0.inc"
};
DATA_ALIGNMENT(D_L01_001B17B0, u32);

DialogStep D_L01_001B1808[] DATA_SECTION(D_L01_001B1808) = {
#include "data_inc/l01/D_L01_001B1808.inc"
};
DATA_ALIGNMENT(D_L01_001B1808, u32);

DialogStep D_L01_001B1860 DATA_SECTION(D_L01_001B1860) = {
#include "data_inc/l01/D_L01_001B1860.inc"
};
DATA_ALIGNMENT(D_L01_001B1860, u32);

DialogStep D_L01_001B1880[] DATA_SECTION(D_L01_001B1880) = {
#include "data_inc/l01/D_L01_001B1880.inc"
};
DATA_ALIGNMENT(D_L01_001B1880, u32);

DialogStep D_L01_001B1910[] DATA_SECTION(D_L01_001B1910) = {
#include "data_inc/l01/D_L01_001B1910.inc"
};
DATA_ALIGNMENT(D_L01_001B1910, u32);

DialogStep D_L01_001B19A0[] DATA_SECTION(D_L01_001B19A0) = {
#include "data_inc/l01/D_L01_001B19A0.inc"
};

DialogStep D_L01_001B19D8 DATA_SECTION(D_L01_001B19D8) = {
#include "data_inc/l01/D_L01_001B19D8.inc"
};
DATA_ALIGNMENT(D_L01_001B19D8, u32);

DialogStep D_L01_001B19F8[] DATA_SECTION(D_L01_001B19F8) = {
#include "data_inc/l01/D_L01_001B19F8.inc"
};
DATA_ALIGNMENT(D_L01_001B19F8, u32);

DialogStep D_L01_001B1A88[] DATA_SECTION(D_L01_001B1A88) = {
#include "data_inc/l01/D_L01_001B1A88.inc"
};
DATA_ALIGNMENT(D_L01_001B1A88, u32);

DialogStep D_L01_001B1AE0[] DATA_SECTION(D_L01_001B1AE0) = {
#include "data_inc/l01/D_L01_001B1AE0.inc"
};
DATA_ALIGNMENT(D_L01_001B1AE0, u32);

DialogStep D_L01_001B1B38[] DATA_SECTION(D_L01_001B1B38) = {
#include "data_inc/l01/D_L01_001B1B38.inc"
};
DATA_ALIGNMENT(D_L01_001B1B38, u32);

DialogStep D_L01_001B1B90[] DATA_SECTION(D_L01_001B1B90) = {
#include "data_inc/l01/D_L01_001B1B90.inc"
};
DATA_ALIGNMENT(D_L01_001B1B90, u32);

DialogStep D_L01_001B1BE8[] DATA_SECTION(D_L01_001B1BE8) = {
#include "data_inc/l01/D_L01_001B1BE8.inc"
};
DATA_ALIGNMENT(D_L01_001B1BE8, u32);

DialogStep D_L01_001B1C40[] DATA_SECTION(D_L01_001B1C40) = {
#include "data_inc/l01/D_L01_001B1C40.inc"
};
DATA_ALIGNMENT(D_L01_001B1C40, u32);

DialogStep D_L01_001B1C98[] DATA_SECTION(D_L01_001B1C98) = {
#include "data_inc/l01/D_L01_001B1C98.inc"
};
DATA_ALIGNMENT(D_L01_001B1C98, u32);

DialogStep D_L01_001B1CF0[] DATA_SECTION(D_L01_001B1CF0) = {
#include "data_inc/l01/D_L01_001B1CF0.inc"
};
DATA_ALIGNMENT(D_L01_001B1CF0, u32);

DialogStep D_L01_001B1D48[] DATA_SECTION(D_L01_001B1D48) = {
#include "data_inc/l01/D_L01_001B1D48.inc"
};
DATA_ALIGNMENT(D_L01_001B1D48, u32);

u32 D_L01_001B1DA0[] DATA_SECTION(D_L01_001B1DA0) = {
#include "data_inc/l01/D_L01_001B1DA0.inc"
};

u32 novalis_part_type_textures[3] DATA_SECTION(D_L01_001B2800) = {0};

u32 novalis_part_type10_textures[11] DATA_SECTION(D_L01_001B280C) = {0};

u32 novalis_part_type14_textures[27] DATA_SECTION(D_L01_001B2838) = {0};

u32 novalis_part_type41_textures[11] DATA_SECTION(D_L01_001B28A4) = {0};

u32 novalis_part_type52_textures[4] DATA_SECTION(D_L01_001B28D0) = {0};

char *novalis_part_type56_textures DATA_SECTION(D_L01_001B28E0) = 0;

u32 novalis_part_type57_textures[17] DATA_SECTION(D_L01_001B28E4) = {0};

u32 novalis_part_type74_textures[] DATA_SECTION(D_L01_001B2928) = {
#include "data_inc/l01/D_L01_001B2928.inc"
};

u32 D_L01_001B2B78[] DATA_SECTION(D_L01_001B2B78) = {
#include "data_inc/l01/D_L01_001B2B78.inc"
};

MenuTextItem D_L01_001B2BF8[] DATA_SECTION(D_L01_001B2BF8) = {
#include "data_inc/l01/D_L01_001B2BF8.inc"
};
DATA_ALIGNMENT(D_L01_001B2BF8, u32);

MenuListScreen D_L01_001B2C20 DATA_SECTION(D_L01_001B2C20) = {
#include "data_inc/l01/D_L01_001B2C20.inc"
};

char D_L01_001B2C70[24] DATA_SECTION(D_L01_001B2C70) =
#include "data_inc/l01/D_L01_001B2C70.inc"
    ;

MenuTextItem D_L01_001B2C88[] DATA_SECTION(D_L01_001B2C88) = {
#include "data_inc/l01/D_L01_001B2C88.inc"
};

MenuListScreen D_L01_001B2CB8 DATA_SECTION(D_L01_001B2CB8) = {
#include "data_inc/l01/D_L01_001B2CB8.inc"
};

MenuPage D_L01_001B2D08 DATA_SECTION(D_L01_001B2D08) = {
#include "data_inc/l01/D_L01_001B2D08.inc"
};

MenuTextItem D_L01_001B2D90[] DATA_SECTION(D_L01_001B2D90) = {
#include "data_inc/l01/D_L01_001B2D90.inc"
};

MenuTextItem D_L01_001B2DA8[] DATA_SECTION(D_L01_001B2DA8) = {
#include "data_inc/l01/D_L01_001B2DA8.inc"
};

MenuTextItem D_L01_001B2DC0[] DATA_SECTION(D_L01_001B2DC0) = {
#include "data_inc/l01/D_L01_001B2DC0.inc"
};

MenuTextItem D_L01_001B2DD8[] DATA_SECTION(D_L01_001B2DD8) = {
#include "data_inc/l01/D_L01_001B2DD8.inc"
};

MenuTextItem D_L01_001B2DF0[] DATA_SECTION(D_L01_001B2DF0) = {
#include "data_inc/l01/D_L01_001B2DF0.inc"
};

MenuTextItem D_L01_001B2E08[] DATA_SECTION(D_L01_001B2E08) = {
#include "data_inc/l01/D_L01_001B2E08.inc"
};

MenuTextItem D_L01_001B2E20[] DATA_SECTION(D_L01_001B2E20) = {
#include "data_inc/l01/D_L01_001B2E20.inc"
};

MenuListScreen D_L01_001B2E38 DATA_SECTION(D_L01_001B2E38) = {
#include "data_inc/l01/D_L01_001B2E38.inc"
};

MenuListScreen D_L01_001B2E88 DATA_SECTION(D_L01_001B2E88) = {
#include "data_inc/l01/D_L01_001B2E88.inc"
};

MenuListScreen D_L01_001B2ED8 DATA_SECTION(D_L01_001B2ED8) = {
#include "data_inc/l01/D_L01_001B2ED8.inc"
};

MenuListScreen D_L01_001B2F28 DATA_SECTION(D_L01_001B2F28) = {
#include "data_inc/l01/D_L01_001B2F28.inc"
};

MenuListScreen D_L01_001B2F78 DATA_SECTION(D_L01_001B2F78) = {
#include "data_inc/l01/D_L01_001B2F78.inc"
};

MenuListScreen D_L01_001B2FC8 DATA_SECTION(D_L01_001B2FC8) = {
#include "data_inc/l01/D_L01_001B2FC8.inc"
};

MenuListScreen D_L01_001B3018 DATA_SECTION(D_L01_001B3018) = {
#include "data_inc/l01/D_L01_001B3018.inc"
};

MenuPage D_L01_001B3068 DATA_SECTION(D_L01_001B3068) = {
#include "data_inc/l01/D_L01_001B3068.inc"
};

MenuLabelScreen D_L01_001B30F0 DATA_SECTION(D_L01_001B30F0) = {
#include "data_inc/l01/D_L01_001B30F0.inc"
};

MenuLabelScreen D_L01_001B3148 DATA_SECTION(D_L01_001B3148) = {
#include "data_inc/l01/D_L01_001B3148.inc"
};

MenuLabelScreen D_L01_001B31A0 DATA_SECTION(D_L01_001B31A0) = {
#include "data_inc/l01/D_L01_001B31A0.inc"
};

MenuLabelScreen D_L01_001B31F8 DATA_SECTION(D_L01_001B31F8) = {
#include "data_inc/l01/D_L01_001B31F8.inc"
};

MenuLabelScreen D_L01_001B3250 DATA_SECTION(D_L01_001B3250) = {
#include "data_inc/l01/D_L01_001B3250.inc"
};

MenuLabelScreen D_L01_001B32A8 DATA_SECTION(D_L01_001B32A8) = {
#include "data_inc/l01/D_L01_001B32A8.inc"
};

u32 D_L01_001B3300[] DATA_SECTION(D_L01_001B3300) = {
#include "data_inc/l01/D_L01_001B3300.inc"
};

u32 D_L01_001B3368[] DATA_SECTION(D_L01_001B3368) = {
#include "data_inc/l01/D_L01_001B3368.inc"
};

u32 D_L01_001B33D0[] DATA_SECTION(D_L01_001B33D0) = {
#include "data_inc/l01/D_L01_001B33D0.inc"
};

u32 D_L01_001B3438[] DATA_SECTION(D_L01_001B3438) = {
#include "data_inc/l01/D_L01_001B3438.inc"
};

MenuGridCell D_L01_001B34A0[] DATA_SECTION(D_L01_001B34A0) = {
#include "data_inc/l01/D_L01_001B34A0.inc"
};
DATA_ALIGNMENT(D_L01_001B34A0, u32);

MenuGridCell D_L01_001B34E0[] DATA_SECTION(D_L01_001B34E0) = {
#include "data_inc/l01/D_L01_001B34E0.inc"
};
DATA_ALIGNMENT(D_L01_001B34E0, u16);

MenuGridCell D_L01_001B3500[] DATA_SECTION(D_L01_001B3500) = {
#include "data_inc/l01/D_L01_001B3500.inc"
};
DATA_ALIGNMENT(D_L01_001B3500, u16);

MenuGridCell D_L01_001B3520[] DATA_SECTION(D_L01_001B3520) = {
#include "data_inc/l01/D_L01_001B3520.inc"
};
DATA_ALIGNMENT(D_L01_001B3520, u32);

MenuPage D_L01_001B3538 DATA_SECTION(D_L01_001B3538) = {
#include "data_inc/l01/D_L01_001B3538.inc"
};

MenuLabelScreen D_L01_001B35C0 DATA_SECTION(D_L01_001B35C0) = {
#include "data_inc/l01/D_L01_001B35C0.inc"
};

u32 D_L01_001B3618[] DATA_SECTION(D_L01_001B3618) = {
#include "data_inc/l01/D_L01_001B3618.inc"
};

u32 D_L01_001B36D8[] DATA_SECTION(D_L01_001B36D8) = {
#include "data_inc/l01/D_L01_001B36D8.inc"
};

u32 D_L01_001B3800[] DATA_SECTION(D_L01_001B3800) = {
#include "data_inc/l01/D_L01_001B3800.inc"
};

u32 D_L01_001B38C0[] DATA_SECTION(D_L01_001B38C0) = {
#include "data_inc/l01/D_L01_001B38C0.inc"
};

MenuTextItem D_L01_001B3928[] DATA_SECTION(D_L01_001B3928) = {
#include "data_inc/l01/D_L01_001B3928.inc"
};
DATA_ALIGNMENT(D_L01_001B3928, u32);

MenuListScreen D_L01_001B3950 DATA_SECTION(D_L01_001B3950) = {
#include "data_inc/l01/D_L01_001B3950.inc"
};

MenuGridCell D_L01_001B39A0[] DATA_SECTION(D_L01_001B39A0) = {
#include "data_inc/l01/D_L01_001B39A0.inc"
};
DATA_ALIGNMENT(D_L01_001B39A0, u16);

MenuPage D_L01_001B3A38 DATA_SECTION(D_L01_001B3A38) = {
#include "data_inc/l01/D_L01_001B3A38.inc"
};

MenuLabelScreen D_L01_001B3AC0 DATA_SECTION(D_L01_001B3AC0) = {
#include "data_inc/l01/D_L01_001B3AC0.inc"
};

u32 D_L01_001B3B18[] DATA_SECTION(D_L01_001B3B18) = {
#include "data_inc/l01/D_L01_001B3B18.inc"
};

u32 D_L01_001B3B80[] DATA_SECTION(D_L01_001B3B80) = {
#include "data_inc/l01/D_L01_001B3B80.inc"
};

u32 D_L01_001B3BE8[] DATA_SECTION(D_L01_001B3BE8) = {
#include "data_inc/l01/D_L01_001B3BE8.inc"
};

MenuPage D_L01_001B3C98 DATA_SECTION(D_L01_001B3C98) = {
#include "data_inc/l01/D_L01_001B3C98.inc"
};

MenuLabelScreen D_L01_001B3D20 DATA_SECTION(D_L01_001B3D20) = {
#include "data_inc/l01/D_L01_001B3D20.inc"
};

MenuLabelScreen D_L01_001B3D78 DATA_SECTION(D_L01_001B3D78) = {
#include "data_inc/l01/D_L01_001B3D78.inc"
};

u32 D_L01_001B3DD0[] DATA_SECTION(D_L01_001B3DD0) = {
#include "data_inc/l01/D_L01_001B3DD0.inc"
};

u32 D_L01_001B3E38[] DATA_SECTION(D_L01_001B3E38) = {
#include "data_inc/l01/D_L01_001B3E38.inc"
};

u32 D_L01_001B3EA0[] DATA_SECTION(D_L01_001B3EA0) = {
#include "data_inc/l01/D_L01_001B3EA0.inc"
};

MenuStreamScreen D_L01_001B3F80 DATA_SECTION(D_L01_001B3F80) = {
#include "data_inc/l01/D_L01_001B3F80.inc"
};

MenuLabelScreen D_L01_001B3FE8 DATA_SECTION(D_L01_001B3FE8) = {
#include "data_inc/l01/D_L01_001B3FE8.inc"
};

u32 D_L01_001B4040[] DATA_SECTION(D_L01_001B4040) = {
#include "data_inc/l01/D_L01_001B4040.inc"
};

MenuLabelScreen D_L01_001B40C0 DATA_SECTION(D_L01_001B40C0) = {
#include "data_inc/l01/D_L01_001B40C0.inc"
};

MenuPage D_L01_001B4118 DATA_SECTION(D_L01_001B4118) = {
#include "data_inc/l01/D_L01_001B4118.inc"
};

MenuStreamScreen D_L01_001B41A0 DATA_SECTION(D_L01_001B41A0) = {
#include "data_inc/l01/D_L01_001B41A0.inc"
};

MenuLabelScreen D_L01_001B4208 DATA_SECTION(D_L01_001B4208) = {
#include "data_inc/l01/D_L01_001B4208.inc"
};

MenuTextItem D_L01_001B4260[] DATA_SECTION(D_L01_001B4260) = {
#include "data_inc/l01/D_L01_001B4260.inc"
};

u32 D_L01_001B42A8[] DATA_SECTION(D_L01_001B42A8) = {
#include "data_inc/l01/D_L01_001B42A8.inc"
};

MenuLabelScreen D_L01_001B42C0 DATA_SECTION(D_L01_001B42C0) = {
#include "data_inc/l01/D_L01_001B42C0.inc"
};

MenuListScreen D_L01_001B4318 DATA_SECTION(D_L01_001B4318) = {
#include "data_inc/l01/D_L01_001B4318.inc"
};

MenuTextItem D_L01_001B4368[] DATA_SECTION(D_L01_001B4368) = {
#include "data_inc/l01/D_L01_001B4368.inc"
};
DATA_ALIGNMENT(D_L01_001B4368, u32);

MenuListScreen D_L01_001B4390 DATA_SECTION(D_L01_001B4390) = {
#include "data_inc/l01/D_L01_001B4390.inc"
};

MenuPage D_L01_001B43E0 DATA_SECTION(D_L01_001B43E0) = {
#include "data_inc/l01/D_L01_001B43E0.inc"
};

MenuLabelScreen D_L01_001B4468 DATA_SECTION(D_L01_001B4468) = {
#include "data_inc/l01/D_L01_001B4468.inc"
};

MenuTextItem D_L01_001B44C0[] DATA_SECTION(D_L01_001B44C0) = {
#include "data_inc/l01/D_L01_001B44C0.inc"
};
DATA_ALIGNMENT(D_L01_001B44C0, u32);

MenuListScreen D_L01_001B4BD8 DATA_SECTION(D_L01_001B4BD8) = {
#include "data_inc/l01/D_L01_001B4BD8.inc"
};

MenuLabelScreen D_L01_001B4C28 DATA_SECTION(D_L01_001B4C28) = {
#include "data_inc/l01/D_L01_001B4C28.inc"
};

MenuPage D_L01_001B4C80 DATA_SECTION(D_L01_001B4C80) = {
#include "data_inc/l01/D_L01_001B4C80.inc"
};

MenuLabelScreen D_L01_001B4D08 DATA_SECTION(D_L01_001B4D08) = {
#include "data_inc/l01/D_L01_001B4D08.inc"
};

u32 D_L01_001B4D60[] DATA_SECTION(D_L01_001B4D60) = {
#include "data_inc/l01/D_L01_001B4D60.inc"
};

MenuPage D_L01_001B4DC8 DATA_SECTION(D_L01_001B4DC8) = {
#include "data_inc/l01/D_L01_001B4DC8.inc"
};

MenuLabelScreen D_L01_001B4E50 DATA_SECTION(D_L01_001B4E50) = {
#include "data_inc/l01/D_L01_001B4E50.inc"
};

u32 D_L01_001B4EA8[] DATA_SECTION(D_L01_001B4EA8) = {
#include "data_inc/l01/D_L01_001B4EA8.inc"
};

MenuListScreen D_L01_001B4FC0 DATA_SECTION(D_L01_001B4FC0) = {
#include "data_inc/l01/D_L01_001B4FC0.inc"
};

MenuStreamScreen D_L01_001B5010 DATA_SECTION(D_L01_001B5010) = {
#include "data_inc/l01/D_L01_001B5010.inc"
};

MenuLabelScreen D_L01_001B5078 DATA_SECTION(D_L01_001B5078) = {
#include "data_inc/l01/D_L01_001B5078.inc"
};

MenuPage D_L01_001B50D0 DATA_SECTION(D_L01_001B50D0) = {
#include "data_inc/l01/D_L01_001B50D0.inc"
};

MenuLabelScreen D_L01_001B5158 DATA_SECTION(D_L01_001B5158) = {
#include "data_inc/l01/D_L01_001B5158.inc"
};

MenuStreamScreen D_L01_001B51B0 DATA_SECTION(D_L01_001B51B0) = {
#include "data_inc/l01/D_L01_001B51B0.inc"
};

MenuTextItem D_L01_001B5218[] DATA_SECTION(D_L01_001B5218) = {
#include "data_inc/l01/D_L01_001B5218.inc"
};

MenuListScreen D_L01_001B5278 DATA_SECTION(D_L01_001B5278) = {
#include "data_inc/l01/D_L01_001B5278.inc"
};

u32 D_L01_001B52C8[] DATA_SECTION(D_L01_001B52C8) = {
#include "data_inc/l01/D_L01_001B52C8.inc"
};

MenuLabelScreen D_L01_001B52E8 DATA_SECTION(D_L01_001B52E8) = {
#include "data_inc/l01/D_L01_001B52E8.inc"
};

MenuPage D_L01_001B5340 DATA_SECTION(D_L01_001B5340) = {
#include "data_inc/l01/D_L01_001B5340.inc"
};

MenuLabelScreen D_L01_001B53C8 DATA_SECTION(D_L01_001B53C8) = {
#include "data_inc/l01/D_L01_001B53C8.inc"
};

u32 D_L01_001B5420[] DATA_SECTION(D_L01_001B5420) = {
#include "data_inc/l01/D_L01_001B5420.inc"
};

u32 D_L01_001B5460[] DATA_SECTION(D_L01_001B5460) = {
#include "data_inc/l01/D_L01_001B5460.inc"
};

MenuPage D_L01_001B54A0 DATA_SECTION(D_L01_001B54A0) = {
#include "data_inc/l01/D_L01_001B54A0.inc"
};

MenuLabelScreen D_L01_001B5528 DATA_SECTION(D_L01_001B5528) = {
#include "data_inc/l01/D_L01_001B5528.inc"
};

u32 D_L01_001B5580[] DATA_SECTION(D_L01_001B5580) = {
#include "data_inc/l01/D_L01_001B5580.inc"
};

MenuStreamScreen D_L01_001B55E8 DATA_SECTION(D_L01_001B55E8) = {
#include "data_inc/l01/D_L01_001B55E8.inc"
};

MenuLabelScreen D_L01_001B5650 DATA_SECTION(D_L01_001B5650) = {
#include "data_inc/l01/D_L01_001B5650.inc"
};

u32 D_L01_001B56A8[] DATA_SECTION(D_L01_001B56A8) = {
#include "data_inc/l01/D_L01_001B56A8.inc"
};

u32 D_L01_001B5768[] DATA_SECTION(D_L01_001B5768) = {
#include "data_inc/l01/D_L01_001B5768.inc"
};

MenuPage D_L01_001B5828 DATA_SECTION(D_L01_001B5828) = {
#include "data_inc/l01/D_L01_001B5828.inc"
};

MenuLabelScreen D_L01_001B58B0 DATA_SECTION(D_L01_001B58B0) = {
#include "data_inc/l01/D_L01_001B58B0.inc"
};

u32 D_L01_001B5908[] DATA_SECTION(D_L01_001B5908) = {
#include "data_inc/l01/D_L01_001B5908.inc"
};

MenuStreamScreen D_L01_001B5970 DATA_SECTION(D_L01_001B5970) = {
#include "data_inc/l01/D_L01_001B5970.inc"
};

MenuLabelScreen D_L01_001B59D8 DATA_SECTION(D_L01_001B59D8) = {
#include "data_inc/l01/D_L01_001B59D8.inc"
};

MenuLabelScreen D_L01_001B5A30 DATA_SECTION(D_L01_001B5A30) = {
#include "data_inc/l01/D_L01_001B5A30.inc"
};

MenuPage D_L01_001B5A88 DATA_SECTION(D_L01_001B5A88) = {
#include "data_inc/l01/D_L01_001B5A88.inc"
};

MenuLabelScreen D_L01_001B5B10 DATA_SECTION(D_L01_001B5B10) = {
#include "data_inc/l01/D_L01_001B5B10.inc"
};

MenuTextItem D_L01_001B5B68[] DATA_SECTION(D_L01_001B5B68) = {
#include "data_inc/l01/D_L01_001B5B68.inc"
};
DATA_ALIGNMENT(D_L01_001B5B68, u32);

u32 D_L01_001B5B90[] DATA_SECTION(D_L01_001B5B90) = {
#include "data_inc/l01/D_L01_001B5B90.inc"
};

MenuLabelScreen D_L01_001B5C58 DATA_SECTION(D_L01_001B5C58) = {
#include "data_inc/l01/D_L01_001B5C58.inc"
};

u32 D_L01_001B5CB0[] DATA_SECTION(D_L01_001B5CB0) = {
#include "data_inc/l01/D_L01_001B5CB0.inc"
};

u32 D_L01_001B5CD8[] DATA_SECTION(D_L01_001B5CD8) = {
#include "data_inc/l01/D_L01_001B5CD8.inc"
};

MenuPage D_L01_001B5D18 DATA_SECTION(D_L01_001B5D18) = {
#include "data_inc/l01/D_L01_001B5D18.inc"
};

MenuLabelScreen D_L01_001B5DA0 DATA_SECTION(D_L01_001B5DA0) = {
#include "data_inc/l01/D_L01_001B5DA0.inc"
};

u32 D_L01_001B5DF8[] DATA_SECTION(D_L01_001B5DF8) = {
#include "data_inc/l01/D_L01_001B5DF8.inc"
};

MenuPage D_L01_001B5E48 DATA_SECTION(D_L01_001B5E48) = {
#include "data_inc/l01/D_L01_001B5E48.inc"
};

u32 D_L01_001B5ED0[] DATA_SECTION(D_L01_001B5ED0) = {
#include "data_inc/l01/D_L01_001B5ED0.inc"
};

MenuLabelScreen D_L01_001B5F58 DATA_SECTION(D_L01_001B5F58) = {
#include "data_inc/l01/D_L01_001B5F58.inc"
};

MenuLabelScreen D_L01_001B5FB0 DATA_SECTION(D_L01_001B5FB0) = {
#include "data_inc/l01/D_L01_001B5FB0.inc"
};

u32 D_L01_001B6008[] DATA_SECTION(D_L01_001B6008) = {
#include "data_inc/l01/D_L01_001B6008.inc"
};

u32 D_L01_001B6060[] DATA_SECTION(D_L01_001B6060) = {
#include "data_inc/l01/D_L01_001B6060.inc"
};

u32 D_L01_001B60B0[] DATA_SECTION(D_L01_001B60B0) = {
#include "data_inc/l01/D_L01_001B60B0.inc"
};

MenuTextItem D_L01_001B6100[] DATA_SECTION(D_L01_001B6100) = {
#include "data_inc/l01/D_L01_001B6100.inc"
};
DATA_ALIGNMENT(D_L01_001B6100, u32);

MenuListScreen D_L01_001B6128 DATA_SECTION(D_L01_001B6128) = {
#include "data_inc/l01/D_L01_001B6128.inc"
};

MenuStreamScreen D_L01_001B6178 DATA_SECTION(D_L01_001B6178) = {
#include "data_inc/l01/D_L01_001B6178.inc"
};

MenuPage D_L01_001B61E0 DATA_SECTION(D_L01_001B61E0) = {
#include "data_inc/l01/D_L01_001B61E0.inc"
};

MenuLabelScreen D_L01_001B6268 DATA_SECTION(D_L01_001B6268) = {
#include "data_inc/l01/D_L01_001B6268.inc"
};

u32 D_L01_001B62C0[] DATA_SECTION(D_L01_001B62C0) = {
#include "data_inc/l01/D_L01_001B62C0.inc"
};

u32 D_L01_001B6320[] DATA_SECTION(D_L01_001B6320) = {
#include "data_inc/l01/D_L01_001B6320.inc"
};

MenuPage D_L01_001B6360 DATA_SECTION(D_L01_001B6360) = {
#include "data_inc/l01/D_L01_001B6360.inc"
};

u32 D_L01_001B63E8[] DATA_SECTION(D_L01_001B63E8) = {
#include "data_inc/l01/D_L01_001B63E8.inc"
};

MenuPage D_L01_001B6438 DATA_SECTION(D_L01_001B6438) = {
#include "data_inc/l01/D_L01_001B6438.inc"
};

MenuLabelScreen D_L01_001B64C0 DATA_SECTION(D_L01_001B64C0) = {
#include "data_inc/l01/D_L01_001B64C0.inc"
};

MenuStreamScreen D_L01_001B6518 DATA_SECTION(D_L01_001B6518) = {
#include "data_inc/l01/D_L01_001B6518.inc"
};

u32 D_L01_001B6580[] DATA_SECTION(D_L01_001B6580) = {
#include "data_inc/l01/D_L01_001B6580.inc"
};

u32 D_L01_001B65E0[] DATA_SECTION(D_L01_001B65E0) = {
#include "data_inc/l01/D_L01_001B65E0.inc"
};

u32 D_L01_001B6648[] DATA_SECTION(D_L01_001B6648) = {
#include "data_inc/l01/D_L01_001B6648.inc"
};

u32 D_L01_001B6708[] DATA_SECTION(D_L01_001B6708) = {
#include "data_inc/l01/D_L01_001B6708.inc"
};

MenuLabelScreen D_L01_001B6730 DATA_SECTION(D_L01_001B6730) = {
#include "data_inc/l01/D_L01_001B6730.inc"
};

u32 D_L01_001B6788[] DATA_SECTION(D_L01_001B6788) = {
#include "data_inc/l01/D_L01_001B6788.inc"
};

MenuLabelScreen D_L01_001B67B0 DATA_SECTION(D_L01_001B67B0) = {
#include "data_inc/l01/D_L01_001B67B0.inc"
};

MenuPage D_L01_001B6808 DATA_SECTION(D_L01_001B6808) = {
#include "data_inc/l01/D_L01_001B6808.inc"
};

MenuStreamScreen D_L01_001B6890 DATA_SECTION(D_L01_001B6890) = {
#include "data_inc/l01/D_L01_001B6890.inc"
};

u32 D_L01_001B68F8[] DATA_SECTION(D_L01_001B68F8) = {
#include "data_inc/l01/D_L01_001B68F8.inc"
};

u32 D_L01_001B6A38[] DATA_SECTION(D_L01_001B6A38) = {
#include "data_inc/l01/D_L01_001B6A38.inc"
};

u32 D_L01_001B6AE0[] DATA_SECTION(D_L01_001B6AE0) = {
#include "data_inc/l01/D_L01_001B6AE0.inc"
};

u32 D_L01_001B6B10[] DATA_SECTION(D_L01_001B6B10) = {
#include "data_inc/l01/D_L01_001B6B10.inc"
};

MenuListScreen D_L01_001B6C00 DATA_SECTION(D_L01_001B6C00) = {
#include "data_inc/l01/D_L01_001B6C00.inc"
};

u32 D_L01_001B6C50[] DATA_SECTION(D_L01_001B6C50) = {
#include "data_inc/l01/D_L01_001B6C50.inc"
};

u32 D_L01_001B6CD0[] DATA_SECTION(D_L01_001B6CD0) = {
#include "data_inc/l01/D_L01_001B6CD0.inc"
};

u32 D_L01_001B6D38[] DATA_SECTION(D_L01_001B6D38) = {
#include "data_inc/l01/D_L01_001B6D38.inc"
};

u32 D_L01_001B6E80[] DATA_SECTION(D_L01_001B6E80) = {
#include "data_inc/l01/D_L01_001B6E80.inc"
};

u32 D_L01_001B6ED0[] DATA_SECTION(D_L01_001B6ED0) = {
#include "data_inc/l01/D_L01_001B6ED0.inc"
};

MenuTextItem D_L01_001B6F28[] DATA_SECTION(D_L01_001B6F28) = {
#include "data_inc/l01/D_L01_001B6F28.inc"
};
DATA_ALIGNMENT(D_L01_001B6F28, u32);

MenuListScreen D_L01_001B6F50 DATA_SECTION(D_L01_001B6F50) = {
#include "data_inc/l01/D_L01_001B6F50.inc"
};

MenuPage D_L01_001B6FA0 DATA_SECTION(D_L01_001B6FA0) = {
#include "data_inc/l01/D_L01_001B6FA0.inc"
};

MenuLabelScreen D_L01_001B7028 DATA_SECTION(D_L01_001B7028) = {
#include "data_inc/l01/D_L01_001B7028.inc"
};

MenuTextItem D_L01_001B7080[] DATA_SECTION(D_L01_001B7080) = {
#include "data_inc/l01/D_L01_001B7080.inc"
};

int D_L01_001B70F8[] DATA_SECTION(D_L01_001B70F8) = {
#include "data_inc/l01/D_L01_001B70F8.inc"
};

MenuLabelScreen D_L01_001B7120 DATA_SECTION(D_L01_001B7120) = {
#include "data_inc/l01/D_L01_001B7120.inc"
};

MenuListScreen D_L01_001B7178 DATA_SECTION(D_L01_001B7178) = {
#include "data_inc/l01/D_L01_001B7178.inc"
};

u32 D_L01_001B71C8[] DATA_SECTION(D_L01_001B71C8) = {
#include "data_inc/l01/D_L01_001B71C8.inc"
};

MenuLabelScreen D_L01_001B7340 DATA_SECTION(D_L01_001B7340) = {
#include "data_inc/l01/D_L01_001B7340.inc"
};

u32 D_L01_001B7398[] DATA_SECTION(D_L01_001B7398) = {
#include "data_inc/l01/D_L01_001B7398.inc"
};

MenuStreamScreen D_L01_001B73F0 DATA_SECTION(D_L01_001B73F0) = {
#include "data_inc/l01/D_L01_001B73F0.inc"
};

MenuStreamScreen D_L01_001B7458 DATA_SECTION(D_L01_001B7458) = {
#include "data_inc/l01/D_L01_001B7458.inc"
};

MenuPage D_L01_001B74C0 DATA_SECTION(D_L01_001B74C0) = {
#include "data_inc/l01/D_L01_001B74C0.inc"
};

MenuLabelScreen D_L01_001B7548 DATA_SECTION(D_L01_001B7548) = {
#include "data_inc/l01/D_L01_001B7548.inc"
};

u32 D_L01_001B75A0[] DATA_SECTION(D_L01_001B75A0) = {
#include "data_inc/l01/D_L01_001B75A0.inc"
};

MenuStreamScreen D_L01_001B75F8 DATA_SECTION(D_L01_001B75F8) = {
#include "data_inc/l01/D_L01_001B75F8.inc"
};

MenuTextItem D_L01_001B7660[] DATA_SECTION(D_L01_001B7660) = {
#include "data_inc/l01/D_L01_001B7660.inc"
};
DATA_ALIGNMENT(D_L01_001B7660, u32);

u32 D_L01_001B77D8[] DATA_SECTION(D_L01_001B77D8) = {
#include "data_inc/l01/D_L01_001B77D8.inc"
};

MenuLabelScreen D_L01_001B78C8 DATA_SECTION(D_L01_001B78C8) = {
#include "data_inc/l01/D_L01_001B78C8.inc"
};

MenuListScreen D_L01_001B7920 DATA_SECTION(D_L01_001B7920) = {
#include "data_inc/l01/D_L01_001B7920.inc"
};

MenuPage D_L01_001B7970 DATA_SECTION(D_L01_001B7970) = {
#include "data_inc/l01/D_L01_001B7970.inc"
};

u32 D_L01_001B79F8[] DATA_SECTION(D_L01_001B79F8) = {
#include "data_inc/l01/D_L01_001B79F8.inc"
};

MenuTextItem D_L01_001B7AB8[] DATA_SECTION(D_L01_001B7AB8) = {
#include "data_inc/l01/D_L01_001B7AB8.inc"
};
DATA_ALIGNMENT(D_L01_001B7AB8, u32);

u32 D_L01_001B7AE0[] DATA_SECTION(D_L01_001B7AE0) = {
#include "data_inc/l01/D_L01_001B7AE0.inc"
};

u32 D_L01_001B7BE0[] DATA_SECTION(D_L01_001B7BE0) = {
#include "data_inc/l01/D_L01_001B7BE0.inc"
};

u32 D_L01_001B7C38[] DATA_SECTION(D_L01_001B7C38) = {
#include "data_inc/l01/D_L01_001B7C38.inc"
};

u32 D_L01_001B7CC0[] DATA_SECTION(D_L01_001B7CC0) = {
#include "data_inc/l01/D_L01_001B7CC0.inc"
};

u32 D_L01_001B7D18[] DATA_SECTION(D_L01_001B7D18) = {
#include "data_inc/l01/D_L01_001B7D18.inc"
};

int D_L01_001B7D6C DATA_SECTION(D_L01_001B7D6C) = {0};

MenuStreamScreen D_L01_001B7D70 DATA_SECTION(D_L01_001B7D70) = {
#include "data_inc/l01/D_L01_001B7D70.inc"
};

u32 D_L01_001B7DD8[] DATA_SECTION(D_L01_001B7DD8) = {
#include "data_inc/l01/D_L01_001B7DD8.inc"
};

MenuStreamScreen D_L01_001B7E60 DATA_SECTION(D_L01_001B7E60) = {
#include "data_inc/l01/D_L01_001B7E60.inc"
};

MenuLabelScreen D_L01_001B7EC8 DATA_SECTION(D_L01_001B7EC8) = {
#include "data_inc/l01/D_L01_001B7EC8.inc"
};

MenuTextItem D_L01_001B7F20[] DATA_SECTION(D_L01_001B7F20) = {
#include "data_inc/l01/D_L01_001B7F20.inc"
};

MenuListScreen D_L01_001B7F50 DATA_SECTION(D_L01_001B7F50) = {
#include "data_inc/l01/D_L01_001B7F50.inc"
};

u32 D_L01_001B7FA0[] DATA_SECTION(D_L01_001B7FA0) = {
#include "data_inc/l01/D_L01_001B7FA0.inc"
};

MenuLabelScreen D_L01_001B8018 DATA_SECTION(D_L01_001B8018) = {
#include "data_inc/l01/D_L01_001B8018.inc"
};

MenuPage D_L01_001B8070 DATA_SECTION(D_L01_001B8070) = {
#include "data_inc/l01/D_L01_001B8070.inc"
};

MenuLabelScreen D_L01_001B80F8 DATA_SECTION(D_L01_001B80F8) = {
#include "data_inc/l01/D_L01_001B80F8.inc"
};

MenuTextItem D_L01_001B8150[] DATA_SECTION(D_L01_001B8150) = {
#include "data_inc/l01/D_L01_001B8150.inc"
};

MenuListScreen D_L01_001B8180 DATA_SECTION(D_L01_001B8180) = {
#include "data_inc/l01/D_L01_001B8180.inc"
};

MenuStreamScreen D_L01_001B81D0 DATA_SECTION(D_L01_001B81D0) = {
#include "data_inc/l01/D_L01_001B81D0.inc"
};

MenuTextItem D_L01_001B8238[] DATA_SECTION(D_L01_001B8238) = {
#include "data_inc/l01/D_L01_001B8238.inc"
};
DATA_ALIGNMENT(D_L01_001B8238, u32);

MenuListScreen D_L01_001B8260 DATA_SECTION(D_L01_001B8260) = {
#include "data_inc/l01/D_L01_001B8260.inc"
};

MenuPage D_L01_001B82B0 DATA_SECTION(D_L01_001B82B0) = {
#include "data_inc/l01/D_L01_001B82B0.inc"
};

MenuLabelScreen D_L01_001B8338 DATA_SECTION(D_L01_001B8338) = {
#include "data_inc/l01/D_L01_001B8338.inc"
};

MenuOption D_L01_001B8390[13] DATA_SECTION(D_L01_001B8390) = {0};
DATA_ALIGNMENT(D_L01_001B8390, u32);

u32 D_L01_001B8498[] DATA_SECTION(D_L01_001B8498) = {
#include "data_inc/l01/D_L01_001B8498.inc"
};

MenuTextItem D_L01_001B84D8[] DATA_SECTION(D_L01_001B84D8) = {
#include "data_inc/l01/D_L01_001B84D8.inc"
};
DATA_ALIGNMENT(D_L01_001B84D8, u32);

MenuListScreen D_L01_001B8500 DATA_SECTION(D_L01_001B8500) = {
#include "data_inc/l01/D_L01_001B8500.inc"
};

MenuPage D_L01_001B8550 DATA_SECTION(D_L01_001B8550) = {
#include "data_inc/l01/D_L01_001B8550.inc"
};

MenuLabelScreen D_L01_001B85D8 DATA_SECTION(D_L01_001B85D8) = {
#include "data_inc/l01/D_L01_001B85D8.inc"
};

MenuTextItem D_L01_001B8630[] DATA_SECTION(D_L01_001B8630) = {
#include "data_inc/l01/D_L01_001B8630.inc"
};
DATA_ALIGNMENT(D_L01_001B8630, u32);

MenuListScreen D_L01_001B8658 DATA_SECTION(D_L01_001B8658) = {
#include "data_inc/l01/D_L01_001B8658.inc"
};

MenuTextItem D_L01_001B86A8[] DATA_SECTION(D_L01_001B86A8) = {
#include "data_inc/l01/D_L01_001B86A8.inc"
};

MenuListScreen D_L01_001B8810 DATA_SECTION(D_L01_001B8810) = {
#include "data_inc/l01/D_L01_001B8810.inc"
};

MenuPage D_L01_001B8860 DATA_SECTION(D_L01_001B8860) = {
#include "data_inc/l01/D_L01_001B8860.inc"
};

MenuLabelScreen D_L01_001B88E8 DATA_SECTION(D_L01_001B88E8) = {
#include "data_inc/l01/D_L01_001B88E8.inc"
};

MenuTextItem D_L01_001B8940[] DATA_SECTION(D_L01_001B8940) = {
#include "data_inc/l01/D_L01_001B8940.inc"
};

MenuTextItem D_L01_001B8970[] DATA_SECTION(D_L01_001B8970) = {
#include "data_inc/l01/D_L01_001B8970.inc"
};
DATA_ALIGNMENT(D_L01_001B8970, u32);

MenuTextItem D_L01_001B89C8[] DATA_SECTION(D_L01_001B89C8) = {
#include "data_inc/l01/D_L01_001B89C8.inc"
};
DATA_ALIGNMENT(D_L01_001B89C8, u32);

MenuTextItem D_L01_001B8A08[] DATA_SECTION(D_L01_001B8A08) = {
#include "data_inc/l01/D_L01_001B8A08.inc"
};

MenuTextItem D_L01_001B8A68[] DATA_SECTION(D_L01_001B8A68) = {
#include "data_inc/l01/D_L01_001B8A68.inc"
};
DATA_ALIGNMENT(D_L01_001B8A68, u32);

MenuTextItem D_L01_001B8A90[] DATA_SECTION(D_L01_001B8A90) = {
#include "data_inc/l01/D_L01_001B8A90.inc"
};

MenuTextItem D_L01_001B8AD8[] DATA_SECTION(D_L01_001B8AD8) = {
#include "data_inc/l01/D_L01_001B8AD8.inc"
};
DATA_ALIGNMENT(D_L01_001B8AD8, u32);

MenuTextItem D_L01_001B8B00[] DATA_SECTION(D_L01_001B8B00) = {
#include "data_inc/l01/D_L01_001B8B00.inc"
};
DATA_ALIGNMENT(D_L01_001B8B00, u32);

MenuTextItem D_L01_001B8B40[] DATA_SECTION(D_L01_001B8B40) = {
#include "data_inc/l01/D_L01_001B8B40.inc"
};

MenuTextItem D_L01_001B8BA0[] DATA_SECTION(D_L01_001B8BA0) = {
#include "data_inc/l01/D_L01_001B8BA0.inc"
};
DATA_ALIGNMENT(D_L01_001B8BA0, u32);

MenuTextItem D_L01_001B8BC8[] DATA_SECTION(D_L01_001B8BC8) = {
#include "data_inc/l01/D_L01_001B8BC8.inc"
};
DATA_ALIGNMENT(D_L01_001B8BC8, u32);

MenuTextItem D_L01_001B8C20[] DATA_SECTION(D_L01_001B8C20) = {
#include "data_inc/l01/D_L01_001B8C20.inc"
};
DATA_ALIGNMENT(D_L01_001B8C20, u32);

MenuTextItem D_L01_001B8C60[] DATA_SECTION(D_L01_001B8C60) = {
#include "data_inc/l01/D_L01_001B8C60.inc"
};
DATA_ALIGNMENT(D_L01_001B8C60, u32);

MenuTextItem D_L01_001B8CA0[] DATA_SECTION(D_L01_001B8CA0) = {
#include "data_inc/l01/D_L01_001B8CA0.inc"
};

MenuTextItem D_L01_001B8CE8[] DATA_SECTION(D_L01_001B8CE8) = {
#include "data_inc/l01/D_L01_001B8CE8.inc"
};

MenuTextItem D_L01_001B8D30[] DATA_SECTION(D_L01_001B8D30) = {
#include "data_inc/l01/D_L01_001B8D30.inc"
};

u32 D_L01_001B8D60[] DATA_SECTION(D_L01_001B8D60) = {
#include "data_inc/l01/D_L01_001B8D60.inc"
};

MenuListScreen D_L01_001B8DF8 DATA_SECTION(D_L01_001B8DF8) = {
#include "data_inc/l01/D_L01_001B8DF8.inc"
};

MenuPage D_L01_001B8E48 DATA_SECTION(D_L01_001B8E48) = {
#include "data_inc/l01/D_L01_001B8E48.inc"
};

MenuTextItem D_L01_001B8ED0[] DATA_SECTION(D_L01_001B8ED0) = {
#include "data_inc/l01/D_L01_001B8ED0.inc"
};

MenuTextItem D_L01_001B8EE8[] DATA_SECTION(D_L01_001B8EE8) = {
#include "data_inc/l01/D_L01_001B8EE8.inc"
};

MenuTextItem D_L01_001B8F00[] DATA_SECTION(D_L01_001B8F00) = {
#include "data_inc/l01/D_L01_001B8F00.inc"
};

MenuListScreen D_L01_001B8F18 DATA_SECTION(D_L01_001B8F18) = {
#include "data_inc/l01/D_L01_001B8F18.inc"
};

MenuListScreen D_L01_001B8F68 DATA_SECTION(D_L01_001B8F68) = {
#include "data_inc/l01/D_L01_001B8F68.inc"
};

MenuListScreen D_L01_001B8FB8 DATA_SECTION(D_L01_001B8FB8) = {
#include "data_inc/l01/D_L01_001B8FB8.inc"
};

u32 D_L01_001B9008[] DATA_SECTION(D_L01_001B9008) = {
#include "data_inc/l01/D_L01_001B9008.inc"
};

MenuListScreen D_L01_001B90E8 DATA_SECTION(D_L01_001B90E8) = {
#include "data_inc/l01/D_L01_001B90E8.inc"
};

MenuPage D_L01_001B9138 DATA_SECTION(D_L01_001B9138) = {
#include "data_inc/l01/D_L01_001B9138.inc"
};

MenuPage D_L01_001B91C0 DATA_SECTION(D_L01_001B91C0) = {
#include "data_inc/l01/D_L01_001B91C0.inc"
};

MenuLabelScreen D_L01_001B9248 DATA_SECTION(D_L01_001B9248) = {
#include "data_inc/l01/D_L01_001B9248.inc"
};

MenuTextItem D_L01_001B92A0[] DATA_SECTION(D_L01_001B92A0) = {
#include "data_inc/l01/D_L01_001B92A0.inc"
};

MenuListScreen D_L01_001B92E8 DATA_SECTION(D_L01_001B92E8) = {
#include "data_inc/l01/D_L01_001B92E8.inc"
};

MenuPage D_L01_001B9338 DATA_SECTION(D_L01_001B9338) = {
#include "data_inc/l01/D_L01_001B9338.inc"
};

MenuLabelScreen D_L01_001B93C0 DATA_SECTION(D_L01_001B93C0) = {
#include "data_inc/l01/D_L01_001B93C0.inc"
};

u32 D_L01_001B9418[] DATA_SECTION(D_L01_001B9418) = {
#include "data_inc/l01/D_L01_001B9418.inc"
};

u32 D_L01_001B9440[] DATA_SECTION(D_L01_001B9440) = {
#include "data_inc/l01/D_L01_001B9440.inc"
};

u32 D_L01_001B9480[] DATA_SECTION(D_L01_001B9480) = {
#include "data_inc/l01/D_L01_001B9480.inc"
};

MenuPage D_L01_001B9508 DATA_SECTION(D_L01_001B9508) = {
#include "data_inc/l01/D_L01_001B9508.inc"
};

MenuLabelScreen D_L01_001B9590 DATA_SECTION(D_L01_001B9590) = {
#include "data_inc/l01/D_L01_001B9590.inc"
};

u32 D_L01_001B95E8[] DATA_SECTION(D_L01_001B95E8) = {
#include "data_inc/l01/D_L01_001B95E8.inc"
};

u32 D_L01_001B9638[] DATA_SECTION(D_L01_001B9638) = {
#include "data_inc/l01/D_L01_001B9638.inc"
};

u32 D_L01_001B9668[] DATA_SECTION(D_L01_001B9668) = {
#include "data_inc/l01/D_L01_001B9668.inc"
};

MenuPage D_L01_001B9740 DATA_SECTION(D_L01_001B9740) = {
#include "data_inc/l01/D_L01_001B9740.inc"
};

u32 D_L01_001B97C8[] DATA_SECTION(D_L01_001B97C8) = {
#include "data_inc/l01/D_L01_001B97C8.inc"
};

MenuGridCell D_L01_001BA970[15] DATA_SECTION(D_L01_001BA970) = {0};
DATA_ALIGNMENT(D_L01_001BA970, u16);

int D_L01_001BAA08[16] DATA_SECTION(D_L01_001BAA08) = {0};

MenuGridCell D_L01_001BAA48[14] DATA_SECTION(D_L01_001BAA48) = {0};
DATA_ALIGNMENT(D_L01_001BAA48, u32);

int D_L01_001BAAD8[14] DATA_SECTION(D_L01_001BAAD8) = {0};

int D_L01_001BAB10[14] DATA_SECTION(D_L01_001BAB10) = {0};

u32 D_L01_001BAB48[70] DATA_SECTION(D_L01_001BAB48) = {0};

int novalis_moby_killed[64] DATA_SECTION(D_L01_001BAC60) = {0};

u32 novalis_current_level_state[20] DATA_SECTION(D_L01_001BAD60) = {0};

u32 novalis_current_moby_states[772] DATA_SECTION(D_L01_001BADB0) = {0};

u32 novalis_checkpoint_level_state[277] DATA_SECTION(D_L01_001BB9C0) = {0};

u32 novalis_checkpoint_level_state_killed[] DATA_SECTION(D_L01_001BBE14) = {
#include "data_inc/l01/D_L01_001BBE14.inc"
};

float D_L01_001BE570[] DATA_SECTION(D_L01_001BE570) = {
#include "data_inc/l01/D_L01_001BE570.inc"
};

u32 D_L01_001BEBD0[] DATA_SECTION(D_L01_001BEBD0) = {
#include "data_inc/l01/D_L01_001BEBD0.inc"
};

float D_L01_001BF070[] DATA_SECTION(D_L01_001BF070) = {
#include "data_inc/l01/D_L01_001BF070.inc"
};

float D_L01_001BF6D0[] DATA_SECTION(D_L01_001BF6D0) = {
#include "data_inc/l01/D_L01_001BF6D0.inc"
};

u32 D_L01_001BF940[] DATA_SECTION(D_L01_001BF940) = {
#include "data_inc/l01/D_L01_001BF940.inc"
};

float D_L01_001BFAC0[] DATA_SECTION(D_L01_001BFAC0) = {
#include "data_inc/l01/D_L01_001BFAC0.inc"
};

float D_L01_001BFD30[] DATA_SECTION(D_L01_001BFD30) = {
#include "data_inc/l01/D_L01_001BFD30.inc"
};

u8 D_L01_001C0000[] DATA_SECTION(D_L01_001C0000) = {
#include "data_inc/l01/D_L01_001C0000.inc"
};

u8 D_L01_001C0003[] DATA_SECTION(D_L01_001C0003) = {
#include "data_inc/l01/D_L01_001C0003.inc"
};

u8 D_L01_001C0005[] DATA_SECTION(D_L01_001C0005) = {
#include "data_inc/l01/D_L01_001C0005.inc"
};

u8 D_L01_001C000E[] DATA_SECTION(D_L01_001C000E) = {
#include "data_inc/l01/D_L01_001C000E.inc"
};

u8 D_L01_001C0017[] DATA_SECTION(D_L01_001C0017) = {
#include "data_inc/l01/D_L01_001C0017.inc"
};

u8 D_L01_001C001C[] DATA_SECTION(D_L01_001C001C) = {
#include "data_inc/l01/D_L01_001C001C.inc"
};

u8 D_L01_001C001F[] DATA_SECTION(D_L01_001C001F) = {
#include "data_inc/l01/D_L01_001C001F.inc"
};

u8 D_L01_001C0025[] DATA_SECTION(D_L01_001C0025) = {
#include "data_inc/l01/D_L01_001C0025.inc"
};

u32 D_L01_001C0040 DATA_SECTION(D_L01_001C0040) = 0;

u32 D_L01_001C0044[] DATA_SECTION(D_L01_001C0044) = {
#include "data_inc/l01/D_L01_001C0044.inc"
};

u32 D_L01_001C0340[] DATA_SECTION(D_L01_001C0340) = {
#include "data_inc/l01/D_L01_001C0340.inc"
};

float D_L01_001C0650[] DATA_SECTION(D_L01_001C0650) = {
#include "data_inc/l01/D_L01_001C0650.inc"
};

u32 D_L01_001C08F0[] DATA_SECTION(D_L01_001C08F0) = {
#include "data_inc/l01/D_L01_001C08F0.inc"
};

u32 D_L01_001C0AD0[] DATA_SECTION(D_L01_001C0AD0) = {
#include "data_inc/l01/D_L01_001C0AD0.inc"
};

char D_L01_001C25CC[4] DATA_SECTION(D_L01_001C25CC) =
#include "data_inc/l01/D_L01_001C25CC.inc"
    ;

u32 D_L01_001C25D0[] DATA_SECTION(D_L01_001C25D0) = {
#include "data_inc/l01/D_L01_001C25D0.inc"
};

u32 D_L01_001C2E90[] DATA_SECTION(D_L01_001C2E90) = {
#include "data_inc/l01/D_L01_001C2E90.inc"
};

u32 D_L01_001C2F20[] DATA_SECTION(D_L01_001C2F20) = {
#include "data_inc/l01/D_L01_001C2F20.inc"
};

u32 D_L01_001C34B0[] DATA_SECTION(D_L01_001C34B0) = {
#include "data_inc/l01/D_L01_001C34B0.inc"
};

u32 D_L01_001C36B0[] DATA_SECTION(D_L01_001C36B0) = {
#include "data_inc/l01/D_L01_001C36B0.inc"
};

u32 novalis_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L01_001C43B0) = {
#include "data_inc/l01/D_L01_001C43B0.inc"
};

u32 D_L01_001C4720[] DATA_SECTION(D_L01_001C4720) = {
#include "data_inc/l01/D_L01_001C4720.inc"
};

u32 l01_gold_weapon_case_item_prices[] DATA_SECTION(D_L01_001C47B0) = {
#include "data_inc/l01/D_L01_001C47B0.inc"
};

int item_scenes[] DATA_SECTION(D_L01_001CA720) = {
#include "data_inc/l01/D_L01_001CA720.inc"
};

u32 vendor_screen_state_storage[] DATA_SECTION(D_L01_001CABC0) = {
#include "data_inc/l01/D_L01_001CABC0.inc"
};

u32 water_setup_dma_block[] DATA_SECTION(D_L01_001CAF00) = {
#include "data_inc/l01/D_L01_001CAF00.inc"
};

float pool_layout[] DATA_SECTION(D_L01_001CAF80) = {
#include "data_inc/l01/D_L01_001CAF80.inc"
};

u32 D_L01_001CAFC0[] DATA_SECTION(D_L01_001CAFC0) = {
#include "data_inc/l01/D_L01_001CAFC0.inc"
};

u32 D_L01_001CB020[] DATA_SECTION(D_L01_001CB020) = {
#include "data_inc/l01/D_L01_001CB020.inc"
};

u32 D_L01_001CB080[] DATA_SECTION(D_L01_001CB080) = {
#include "data_inc/l01/D_L01_001CB080.inc"
};

float pool_uv_pairs[] DATA_SECTION(D_L01_001CB0E0) = {
#include "data_inc/l01/D_L01_001CB0E0.inc"
};

float pool_base_uv_pairs[] DATA_SECTION(D_L01_001CB260) = {
#include "data_inc/l01/D_L01_001CB260.inc"
};

u32 D_L01_001CB3E0[] DATA_SECTION(D_L01_001CB3E0) = {
#include "data_inc/l01/D_L01_001CB3E0.inc"
};

u8 ripple_uv_layer_flags[] DATA_SECTION(D_L01_001CB430) = {
#include "data_inc/l01/D_L01_001CB430.inc"
};

u8 D_L01_001CFFFF DATA_SECTION(D_L01_001CFFFF) = 0;

u8 D_L01_001D0000 DATA_SECTION(D_L01_001D0000) = 0;

u8 D_L01_001D0001[7] DATA_SECTION(D_L01_001D0001) = {0};

u8 D_L01_001D0008[13] DATA_SECTION(D_L01_001D0008) = {0};

u8 D_L01_001D0015[6] DATA_SECTION(D_L01_001D0015) = {0};

u8 D_L01_001D001B[2] DATA_SECTION(D_L01_001D001B) = {0};

u8 D_L01_001D001D[6] DATA_SECTION(D_L01_001D001D) = {0};

u8 D_L01_001D0023 DATA_SECTION(D_L01_001D0023) = 0;

u16 D_L01_001D0024[5] DATA_SECTION(D_L01_001D0024) = {0};

u16 D_L01_001D002E[] DATA_SECTION(D_L01_001D002E) = {
#include "data_inc/l01/D_L01_001D002E.inc"
};

float D_L01_001D7BE0[] DATA_SECTION(D_L01_001D7BE0) = {
#include "data_inc/l01/D_L01_001D7BE0.inc"
};

u32 D_L01_001D7FC0[] DATA_SECTION(D_L01_001D7FC0) = {
#include "data_inc/l01/D_L01_001D7FC0.inc"
};

float D_L01_001D81A0[] DATA_SECTION(D_L01_001D81A0) = {
#include "data_inc/l01/D_L01_001D81A0.inc"
};

float D_L01_001D8390[] DATA_SECTION(D_L01_001D8390) = {
#include "data_inc/l01/D_L01_001D8390.inc"
};

u32 D_L01_001D87B0[] DATA_SECTION(D_L01_001D87B0) = {
#include "data_inc/l01/D_L01_001D87B0.inc"
};

float D_L01_001D89B0[] DATA_SECTION(D_L01_001D89B0) = {
#include "data_inc/l01/D_L01_001D89B0.inc"
};

float D_L01_001D8BC0[] DATA_SECTION(D_L01_001D8BC0) = {
#include "data_inc/l01/D_L01_001D8BC0.inc"
};

u32 D_L01_001D8FE0[] DATA_SECTION(D_L01_001D8FE0) = {
#include "data_inc/l01/D_L01_001D8FE0.inc"
};

float D_L01_001D91E0[] DATA_SECTION(D_L01_001D91E0) = {
#include "data_inc/l01/D_L01_001D91E0.inc"
};

float D_L01_001D93F0[] DATA_SECTION(D_L01_001D93F0) = {
#include "data_inc/l01/D_L01_001D93F0.inc"
};

u32 D_L01_001D96C0[] DATA_SECTION(D_L01_001D96C0) = {
#include "data_inc/l01/D_L01_001D96C0.inc"
};

u32 D_L01_001D9880[] DATA_SECTION(D_L01_001D9880) = {
#include "data_inc/l01/D_L01_001D9880.inc"
};

u32 D_L01_001DEB4C[165] DATA_SECTION(D_L01_001DEB4C) = {0};

s32 gold_weapon_case_item_ids_by_slot[] DATA_SECTION(D_L01_001DEDE0) = {
#include "data_inc/l01/D_L01_001DEDE0.inc"
};

u32 sand_mouse_move_ctl[2] DATA_SECTION(D_L01_001DEE08) = {0};

float sand_mouse_move_ctl_max_step_down[3] DATA_SECTION(D_L01_001DEE10) = {0};

float sand_mouse_move_ctl_turn_vel[15] DATA_SECTION(D_L01_001DEE1C) = {0};

u32 sandmouse_grab_moby[] DATA_SECTION(D_L01_001DEE58) = {
#include "data_inc/l01/D_L01_001DEE58.inc"
};

u16 D_L01_001E0000 DATA_SECTION(D_L01_001E0000) =
#include "data_inc/l01/D_L01_001E0000.inc"
    ;

u8 D_L01_001E0002[] DATA_SECTION(D_L01_001E0002) = {
#include "data_inc/l01/D_L01_001E0002.inc"
};

u8 D_L01_001E001D DATA_SECTION(D_L01_001E001D) = 0;

u8 D_L01_001E001E[] DATA_SECTION(D_L01_001E001E) = {
#include "data_inc/l01/D_L01_001E001E.inc"
};

u8 D_L01_001E0021[] DATA_SECTION(D_L01_001E0021) = {
#include "data_inc/l01/D_L01_001E0021.inc"
};

u8 D_L01_001E0024[] DATA_SECTION(D_L01_001E0024) = {
#include "data_inc/l01/D_L01_001E0024.inc"
};

u8 D_L01_001E0027[] DATA_SECTION(D_L01_001E0027) = {
#include "data_inc/l01/D_L01_001E0027.inc"
};

float D_L01_001E002C DATA_SECTION(D_L01_001E002C) =
#include "data_inc/l01/D_L01_001E002C.inc"
    ;

u32 D_L01_001E0030[] DATA_SECTION(D_L01_001E0030) = {
#include "data_inc/l01/D_L01_001E0030.inc"
};

float D_L01_001E1920[] DATA_SECTION(D_L01_001E1920) = {
#include "data_inc/l01/D_L01_001E1920.inc"
};

float D_L01_001E1B80[] DATA_SECTION(D_L01_001E1B80) = {
#include "data_inc/l01/D_L01_001E1B80.inc"
};

float D_L01_001E1CB0[] DATA_SECTION(D_L01_001E1CB0) = {
#include "data_inc/l01/D_L01_001E1CB0.inc"
};

float D_L01_001E1E90[] DATA_SECTION(D_L01_001E1E90) = {
#include "data_inc/l01/D_L01_001E1E90.inc"
};

float D_L01_001E1F80[] DATA_SECTION(D_L01_001E1F80) = {
#include "data_inc/l01/D_L01_001E1F80.inc"
};

float D_L01_001E21E0[] DATA_SECTION(D_L01_001E21E0) = {
#include "data_inc/l01/D_L01_001E21E0.inc"
};

float D_L01_001E2310[] DATA_SECTION(D_L01_001E2310) = {
#include "data_inc/l01/D_L01_001E2310.inc"
};

float D_L01_001E24F0[] DATA_SECTION(D_L01_001E24F0) = {
#include "data_inc/l01/D_L01_001E24F0.inc"
};

float D_L01_001E25E0[] DATA_SECTION(D_L01_001E25E0) = {
#include "data_inc/l01/D_L01_001E25E0.inc"
};

float D_L01_001E2840[] DATA_SECTION(D_L01_001E2840) = {
#include "data_inc/l01/D_L01_001E2840.inc"
};

float D_L01_001E2970[] DATA_SECTION(D_L01_001E2970) = {
#include "data_inc/l01/D_L01_001E2970.inc"
};

float D_L01_001E2B50[] DATA_SECTION(D_L01_001E2B50) = {
#include "data_inc/l01/D_L01_001E2B50.inc"
};

float D_L01_001E2C40[] DATA_SECTION(D_L01_001E2C40) = {
#include "data_inc/l01/D_L01_001E2C40.inc"
};

float D_L01_001E2EA0[] DATA_SECTION(D_L01_001E2EA0) = {
#include "data_inc/l01/D_L01_001E2EA0.inc"
};

float D_L01_001E2FD0[] DATA_SECTION(D_L01_001E2FD0) = {
#include "data_inc/l01/D_L01_001E2FD0.inc"
};

float D_L01_001E31B0[] DATA_SECTION(D_L01_001E31B0) = {
#include "data_inc/l01/D_L01_001E31B0.inc"
};

u32 l01_scrolling_overlay_layers[] DATA_SECTION(D_L01_001E32A0) = {
#include "data_inc/l01/D_L01_001E32A0.inc"
};

float D_L01_001E35A0[] DATA_SECTION(D_L01_001E35A0) = {
#include "data_inc/l01/D_L01_001E35A0.inc"
};

float D_L01_001E35E0[] DATA_SECTION(D_L01_001E35E0) = {
#include "data_inc/l01/D_L01_001E35E0.inc"
};

float D_L01_001E3600[] DATA_SECTION(D_L01_001E3600) = {
#include "data_inc/l01/D_L01_001E3600.inc"
};

float D_L01_001E3640[] DATA_SECTION(D_L01_001E3640) = {
#include "data_inc/l01/D_L01_001E3640.inc"
};

u32 bounded_scroll_layers[] DATA_SECTION(D_L01_001E3660) = {
#include "data_inc/l01/D_L01_001E3660.inc"
};

u32 novalis_explosion_light[] DATA_SECTION(D_L01_001E3720) = {
#include "data_inc/l01/D_L01_001E3720.inc"
};

u16 pool_tiles[] DATA_SECTION(D_L01_001E3780) = {
#include "data_inc/l01/D_L01_001E3780.inc"
};

u16 D_L01_001E379E[] DATA_SECTION(D_L01_001E379E) = {
#include "data_inc/l01/D_L01_001E379E.inc"
};

u8 D_L01_001EFFF6[9] DATA_SECTION(D_L01_001EFFF6) = {0};

u8 D_L01_001EFFFF DATA_SECTION(D_L01_001EFFFF) = 0;

u32 D_L01_001F0000[6] DATA_SECTION(D_L01_001F0000) = {0};

u8 D_L01_001F0018[5] DATA_SECTION(D_L01_001F0018) = {0};

u8 D_L01_001F001D[2] DATA_SECTION(D_L01_001F001D) = {0};

u8 D_L01_001F001F[3] DATA_SECTION(D_L01_001F001F) = {0};

u16 D_L01_001F0022[3] DATA_SECTION(D_L01_001F0022) = {0};

u8 D_L01_001F0028[5] DATA_SECTION(D_L01_001F0028) = {0};

u8 D_L01_001F002D[4] DATA_SECTION(D_L01_001F002D) = {0};

u8 D_L01_001F0031[] DATA_SECTION(D_L01_001F0031) = {
#include "data_inc/l01/D_L01_001F0031.inc"
};

u32 pool_tile_blocks[] DATA_SECTION(D_L01_001FA850) = {
#include "data_inc/l01/D_L01_001FA850.inc"
};

s32 pool_first[] DATA_SECTION(D_L01_001FA8A8) = {
#include "data_inc/l01/D_L01_001FA8A8.inc"
};

s32 pool_count[] DATA_SECTION(D_L01_001FA8C8) = {
#include "data_inc/l01/D_L01_001FA8C8.inc"
};

s32 pool_odds[] DATA_SECTION(D_L01_001FA8E8) = {
#include "data_inc/l01/D_L01_001FA8E8.inc"
};

float pool_drips[] DATA_SECTION(D_L01_001FA910) = {
#include "data_inc/l01/D_L01_001FA910.inc"
};

u32 pool_bubble_order[] DATA_SECTION(D_L01_001FA960) = {
#include "data_inc/l01/D_L01_001FA960.inc"
};

u32 novalis_pool_tile_places[] DATA_SECTION(D_L01_001FA980) = {
#include "data_inc/l01/D_L01_001FA980.inc"
};

float D_L01_001FAE00[] DATA_SECTION(D_L01_001FAE00) = {
#include "data_inc/l01/D_L01_001FAE00.inc"
};

float D_L01_001FB100[] DATA_SECTION(D_L01_001FB100) = {
#include "data_inc/l01/D_L01_001FB100.inc"
};

float D_L01_001FB280[] DATA_SECTION(D_L01_001FB280) = {
#include "data_inc/l01/D_L01_001FB280.inc"
};

float D_L01_001FB580[] DATA_SECTION(D_L01_001FB580) = {
#include "data_inc/l01/D_L01_001FB580.inc"
};

float D_L01_001FB700[] DATA_SECTION(D_L01_001FB700) = {
#include "data_inc/l01/D_L01_001FB700.inc"
};

float D_L01_001FBA00[] DATA_SECTION(D_L01_001FBA00) = {
#include "data_inc/l01/D_L01_001FBA00.inc"
};

float D_L01_001FBB80[] DATA_SECTION(D_L01_001FBB80) = {
#include "data_inc/l01/D_L01_001FBB80.inc"
};

float D_L01_001FBE00[] DATA_SECTION(D_L01_001FBE00) = {
#include "data_inc/l01/D_L01_001FBE00.inc"
};

u8 rippling_scroll_layers[] DATA_SECTION(D_L01_001FBF40) = {
#include "data_inc/l01/D_L01_001FBF40.inc"
};

u8 D_L01_001FFFFF DATA_SECTION(D_L01_001FFFFF) = 0;

u8 D_L01_00200000 DATA_SECTION(D_L01_00200000) = 0;

u8 D_L01_00200001[2] DATA_SECTION(D_L01_00200001) = {0};

u8 D_L01_00200003[12] DATA_SECTION(D_L01_00200003) = {0};

u8 D_L01_0020000F DATA_SECTION(D_L01_0020000F) = 0;

u8 D_L01_00200010[3] DATA_SECTION(D_L01_00200010) = {0};

u8 D_L01_00200013[3] DATA_SECTION(D_L01_00200013) = {0};

u8 D_L01_00200016[5] DATA_SECTION(D_L01_00200016) = {0};

u8 D_L01_0020001B[2] DATA_SECTION(D_L01_0020001B) = {0};

u8 D_L01_0020001D DATA_SECTION(D_L01_0020001D) = 0;

u16 D_L01_0020001E DATA_SECTION(D_L01_0020001E) = 0;

u8 D_L01_00200020 DATA_SECTION(D_L01_00200020) = 0;

u8 D_L01_00200021[8] DATA_SECTION(D_L01_00200021) = {0};

u8 D_L01_00200029[31] DATA_SECTION(D_L01_00200029) = {0};

u8 D_L01_00200048[7] DATA_SECTION(D_L01_00200048) = {0};

u8 D_L01_0020004F[177] DATA_SECTION(D_L01_0020004F) = {0};

u32 D_L01_00200100[1520] DATA_SECTION(D_L01_00200100) = {0};

int shared_teleporter_help_message_ids[] DATA_SECTION(D_L01_002018C0) = {
#include "data_inc/l01/D_L01_002018C0.inc"
};

int level_17_teleporter_help_message_ids[] DATA_SECTION(D_L01_002018D8) = {
#include "data_inc/l01/D_L01_002018D8.inc"
};

u32 novalis_teleporter_ring_quad_uvs[] DATA_SECTION(D_L01_002018F0) = {
#include "data_inc/l01/D_L01_002018F0.inc"
};

float D_L01_00201920[] DATA_SECTION(D_L01_00201920) = {
#include "data_inc/l01/D_L01_00201920.inc"
};

u8 D_L01_00201F00[] DATA_SECTION(D_L01_00201F00) = {
#include "data_inc/l01/D_L01_00201F00.inc"
};

u8 D_L01_0020207F DATA_SECTION(D_L01_0020207F) = 0;

float D_L01_00202080[] DATA_SECTION(D_L01_00202080) = {
#include "data_inc/l01/D_L01_00202080.inc"
};

float D_L01_002021F0[] DATA_SECTION(D_L01_002021F0) = {
#include "data_inc/l01/D_L01_002021F0.inc"
};

float D_L01_00202650[] DATA_SECTION(D_L01_00202650) = {
#include "data_inc/l01/D_L01_00202650.inc"
};

float D_L01_00202880[] DATA_SECTION(D_L01_00202880) = {
#include "data_inc/l01/D_L01_00202880.inc"
};

float D_L01_00202DA0[] DATA_SECTION(D_L01_00202DA0) = {
#include "data_inc/l01/D_L01_00202DA0.inc"
};

u32 l01_sine_modulated_scroll_layers[] DATA_SECTION(D_L01_00203040) = {
#include "data_inc/l01/D_L01_00203040.inc"
};

int level01_environment_mesh_vertex_counts[] DATA_SECTION(D_L01_00203160) = {
#include "data_inc/l01/D_L01_00203160.inc"
};

float D_L01_002031D0[] DATA_SECTION(D_L01_002031D0) = {
#include "data_inc/l01/D_L01_002031D0.inc"
};

float D_L01_002038C0[] DATA_SECTION(D_L01_002038C0) = {
#include "data_inc/l01/D_L01_002038C0.inc"
};

float D_L01_00203B10[] DATA_SECTION(D_L01_00203B10) = {
#include "data_inc/l01/D_L01_00203B10.inc"
};

float D_L01_00204200[] DATA_SECTION(D_L01_00204200) = {
#include "data_inc/l01/D_L01_00204200.inc"
};

float D_L01_002048F0[] DATA_SECTION(D_L01_002048F0) = {
#include "data_inc/l01/D_L01_002048F0.inc"
};

float D_L01_00204D20[] DATA_SECTION(D_L01_00204D20) = {
#include "data_inc/l01/D_L01_00204D20.inc"
};

float D_L01_002051C0[] DATA_SECTION(D_L01_002051C0) = {
#include "data_inc/l01/D_L01_002051C0.inc"
};

float D_L01_00205350[] DATA_SECTION(D_L01_00205350) = {
#include "data_inc/l01/D_L01_00205350.inc"
};

float D_L01_002057F0[] DATA_SECTION(D_L01_002057F0) = {
#include "data_inc/l01/D_L01_002057F0.inc"
};

float D_L01_002058B0[] DATA_SECTION(D_L01_002058B0) = {
#include "data_inc/l01/D_L01_002058B0.inc"
};

float D_L01_00205C90[] DATA_SECTION(D_L01_00205C90) = {
#include "data_inc/l01/D_L01_00205C90.inc"
};

float D_L01_00205F58[] DATA_SECTION(D_L01_00205F58) = {
#include "data_inc/l01/D_L01_00205F58.inc"
};

float D_L01_00206648[] DATA_SECTION(D_L01_00206648) = {
#include "data_inc/l01/D_L01_00206648.inc"
};

float D_L01_00206898[] DATA_SECTION(D_L01_00206898) = {
#include "data_inc/l01/D_L01_00206898.inc"
};

float D_L01_00206F88[] DATA_SECTION(D_L01_00206F88) = {
#include "data_inc/l01/D_L01_00206F88.inc"
};

float D_L01_00207678[] DATA_SECTION(D_L01_00207678) = {
#include "data_inc/l01/D_L01_00207678.inc"
};

u32 D_L01_00207AA8[] DATA_SECTION(D_L01_00207AA8) = {
#include "data_inc/l01/D_L01_00207AA8.inc"
};

u32 D_L01_00207CF8[] DATA_SECTION(D_L01_00207CF8) = {
#include "data_inc/l01/D_L01_00207CF8.inc"
};

u32 D_L01_00207DC0[] DATA_SECTION(D_L01_00207DC0) = {
#include "data_inc/l01/D_L01_00207DC0.inc"
};

u32 D_L01_00208010[] DATA_SECTION(D_L01_00208010) = {
#include "data_inc/l01/D_L01_00208010.inc"
};

u32 D_L01_00208080[] DATA_SECTION(D_L01_00208080) = {
#include "data_inc/l01/D_L01_00208080.inc"
};

u32 D_L01_00208260[] DATA_SECTION(D_L01_00208260) = {
#include "data_inc/l01/D_L01_00208260.inc"
};

char *level01_environment_mesh_position_addresses[] DATA_SECTION(D_L01_002083C8) = {
#include "data_inc/l01/D_L01_002083C8.inc"
};

int novalis_env_mesh_unused_args[] DATA_SECTION(D_L01_002083E0) = {
#include "data_inc/l01/D_L01_002083E0.inc"
};

char *level01_environment_mesh_normal_addresses[] DATA_SECTION(D_L01_002083F8) = {
#include "data_inc/l01/D_L01_002083F8.inc"
};

int level01_environment_mesh_vertex_attribute_addresses[] DATA_SECTION(D_L01_00208410) = {
#include "data_inc/l01/D_L01_00208410.inc"
};

u32 level01_environment_mesh_uv_scratch[] DATA_SECTION(D_L01_00208430) = {
#include "data_inc/l01/D_L01_00208430.inc"
};

u32 D_L01_0020937C DATA_SECTION(D_L01_0020937C) = 0;

u32 D_L01_0020958C DATA_SECTION(D_L01_0020958C) = 0;

u32 D_L01_002095D4[3] DATA_SECTION(D_L01_002095D4) = {0};

u32 D_L01_00209644[3] DATA_SECTION(D_L01_00209644) = {0};

u32 D_L01_0020985C[] DATA_SECTION(D_L01_0020985C) = {
#include "data_inc/l01/D_L01_0020985C.inc"
};

char D_L01_00209EC0[24] DATA_SECTION(D_L01_00209EC0) =
#include "data_inc/l01/D_L01_00209EC0.inc"
    ;

char D_L01_00209ED8[24] DATA_SECTION(D_L01_00209ED8) =
#include "data_inc/l01/D_L01_00209ED8.inc"
    ;

char D_L01_00209EF0[24] DATA_SECTION(D_L01_00209EF0) =
#include "data_inc/l01/D_L01_00209EF0.inc"
    ;

char D_L01_00209F08[24] DATA_SECTION(D_L01_00209F08) =
#include "data_inc/l01/D_L01_00209F08.inc"
    ;

char D_L01_00209F20[24] DATA_SECTION(D_L01_00209F20) =
#include "data_inc/l01/D_L01_00209F20.inc"
    ;

char D_L01_00209F38[24] DATA_SECTION(D_L01_00209F38) =
#include "data_inc/l01/D_L01_00209F38.inc"
    ;

char D_L01_00209F50[24] DATA_SECTION(D_L01_00209F50) =
#include "data_inc/l01/D_L01_00209F50.inc"
    ;

char D_L01_00209F68[24] DATA_SECTION(D_L01_00209F68) =
#include "data_inc/l01/D_L01_00209F68.inc"
    ;

char D_L01_00209F80[24] DATA_SECTION(D_L01_00209F80) =
#include "data_inc/l01/D_L01_00209F80.inc"
    ;

char D_L01_00209F98[32] DATA_SECTION(D_L01_00209F98) =
#include "data_inc/l01/D_L01_00209F98.inc"
    ;

u32 D_L01_00209FB8[] DATA_SECTION(D_L01_00209FB8) = {
#include "data_inc/l01/D_L01_00209FB8.inc"
};

u32 D_L01_0020B108[2] DATA_SECTION(D_L01_0020B108) = {0};

u32 D_L01_0020B124[] DATA_SECTION(D_L01_0020B124) = {
#include "data_inc/l01/D_L01_0020B124.inc"
};

char sand_mouse_already_completed_message[32] DATA_SECTION(D_L01_0020B170) =
#include "data_inc/l01/D_L01_0020B170.inc"
    ;

char sand_mouse_missing_start_house_message[32] DATA_SECTION(D_L01_0020B190) =
#include "data_inc/l01/D_L01_0020B190.inc"
    ;

u32 D_L01_0020B208[] DATA_SECTION(D_L01_0020B208) = {
#include "data_inc/l01/D_L01_0020B208.inc"
};

u32 novalis_birdbot_engine_inner_colors[] DATA_SECTION(D_L01_0020B240) = {
#include "data_inc/l01/D_L01_0020B240.inc"
};

u32 novalis_birdbot_engine_outer_colors[] DATA_SECTION(D_L01_0020B258) = {
#include "data_inc/l01/D_L01_0020B258.inc"
};

char birdbot_missing_path_format[80] DATA_SECTION(D_L01_0020B270) =
#include "data_inc/l01/D_L01_0020B270.inc"
    ;

u32 D_L01_0020B32C[] DATA_SECTION(D_L01_0020B32C) = {
#include "data_inc/l01/D_L01_0020B32C.inc"
};

u32 D_L01_0020B464[3] DATA_SECTION(D_L01_0020B464) = {0};

u32 D_L01_0020B614[3] DATA_SECTION(D_L01_0020B614) = {0};

u32 D_L01_0020B644[3] DATA_SECTION(D_L01_0020B644) = {0};

float l01_carrier_rider_local_offsets[] DATA_SECTION(D_L01_0020B650) = {
#include "data_inc/l01/D_L01_0020B650.inc"
};

char smooth_path_missing_warning[] DATA_SECTION(D_L01_0020B6D0) =
#include "data_inc/l01/D_L01_0020B6D0.inc"
    ;

u32 l01_explosive_projectile_initial_color_palette[] DATA_SECTION(D_L01_0020B760) = {
#include "data_inc/l01/D_L01_0020B760.inc"
};

u32 l01_explosive_projectile_secondary_color_palette[] DATA_SECTION(D_L01_0020B778) = {
#include "data_inc/l01/D_L01_0020B778.inc"
};

char novalis_bomber_jet_no_path_msg[] DATA_SECTION(D_L01_0020B790) =
#include "data_inc/l01/D_L01_0020B790.inc"
    ;

u32 D_L01_0020B7D4[3] DATA_SECTION(D_L01_0020B7D4) = {0};

u32 novalis_explosion_inner_colors[] DATA_SECTION(D_L01_0020B7E0) = {
#include "data_inc/l01/D_L01_0020B7E0.inc"
};

u32 novalis_explosion_outer_colors[] DATA_SECTION(D_L01_0020B7F8) = {
#include "data_inc/l01/D_L01_0020B7F8.inc"
};

u32 D_L01_0020B83C DATA_SECTION(D_L01_0020B83C) = 0;

u32 cutscene_camera_init_position_error_format[] DATA_SECTION(D_L01_0020B840) = {
#include "data_inc/l01/D_L01_0020B840.inc"
};

u32 D_L01_0020B8E4[3] DATA_SECTION(D_L01_0020B8E4) = {0};

char plumber_name_novalis[32] DATA_SECTION(D_L01_0020B8F0) =
#include "data_inc/l01/D_L01_0020B8F0.inc"
    ;

u32 D_L01_0020B92C[] DATA_SECTION(D_L01_0020B92C) = {
#include "data_inc/l01/D_L01_0020B92C.inc"
};

u32 D_L01_0020BBC4[3] DATA_SECTION(D_L01_0020BBC4) = {0};

u32 D_L01_0020BC18[] DATA_SECTION(D_L01_0020BC18) = {
#include "data_inc/l01/D_L01_0020BC18.inc"
};

float burning_piece_glow_corners[] DATA_SECTION(D_L01_0020BCC0) = {
#include "data_inc/l01/D_L01_0020BCC0.inc"
};

char sandmouse_collected_msg[32] DATA_SECTION(D_L01_0020BD00) =
#include "data_inc/l01/D_L01_0020BD00.inc"
    ;

char sandmouse_no_link_msg[32] DATA_SECTION(D_L01_0020BD20) =
#include "data_inc/l01/D_L01_0020BD20.inc"
    ;

u32 D_L01_0020BD64[] DATA_SECTION(D_L01_0020BD64) = {
#include "data_inc/l01/D_L01_0020BD64.inc"
};
