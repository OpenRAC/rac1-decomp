/* Level 08 (Batalia), its data records
   data: 0x00166880 to 0x001FCB90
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
#include "structs/small_records.h"
#include "structs/vector.h"

float D_L08_00166880[] DATA_SECTION(D_L08_00166880) = {
#include "data_inc/l08/D_L08_00166880.inc"
};

u32 l08_camera[80] DATA_SECTION(D_L08_00167500) = {0};

float batalia_camera_pos[6] DATA_SECTION(D_L08_00167640) = {0};

float batalia_camera_yaw[10] DATA_SECTION(D_L08_00167658) = {0};

u32 batalia_current_camera[116] DATA_SECTION(D_L08_00167680) = {0};

u32 D_L08_00167850[] DATA_SECTION(D_L08_00167850) = {
#include "data_inc/l08/D_L08_00167850.inc"
};

u32 D_L08_0016A8C0[] DATA_SECTION(D_L08_0016A8C0) = {
#include "data_inc/l08/D_L08_0016A8C0.inc"
};

int batalia_render_setup_packet_default[] DATA_SECTION(D_L08_0016D000) = {
#include "data_inc/l08/D_L08_0016D000.inc"
};

u32 batalia_cutscene_state[12] DATA_SECTION(D_L08_0016D0E0) = {0};

u32 batalia_cutscene_scene[108] DATA_SECTION(D_L08_0016D110) = {0};

u32 batalia_view_params[] DATA_SECTION(D_L08_0016D2C0) = {
#include "data_inc/l08/D_L08_0016D2C0.inc"
};

u8 D_L08_00170000 DATA_SECTION(D_L08_00170000) = 0;

u8 D_L08_00170001[2] DATA_SECTION(D_L08_00170001) = {0};

u8 D_L08_00170003[4] DATA_SECTION(D_L08_00170003) = {0};

u8 D_L08_00170007[8] DATA_SECTION(D_L08_00170007) = {0};

u8 D_L08_0017000F[3] DATA_SECTION(D_L08_0017000F) = {0};

u8 D_L08_00170012[3] DATA_SECTION(D_L08_00170012) = {0};

u8 D_L08_00170015[2] DATA_SECTION(D_L08_00170015) = {0};

u8 D_L08_00170017[2] DATA_SECTION(D_L08_00170017) = {0};

u8 D_L08_00170019[9] DATA_SECTION(D_L08_00170019) = {0};

u8 D_L08_00170022[31] DATA_SECTION(D_L08_00170022) = {0};

u8 D_L08_00170041[] DATA_SECTION(D_L08_00170041) = {
#include "data_inc/l08/D_L08_00170041.inc"
};

u32 batalia_coll_hit[6] DATA_SECTION(D_L08_001746C0) = {0};

int batalia_coll_hit_moby[2] DATA_SECTION(D_L08_001746D8) = {0};

u32 batalia_coll_hit_point[4] DATA_SECTION(D_L08_001746E0) = {0};

float batalia_coll_resolved_pos[4] DATA_SECTION(D_L08_001746F0) = {0};

Vec4 batalia_coll_hit_normal[1032] DATA_SECTION(D_L08_00174700) = {0};

int *batalia_coll_sphere_moby_hits[128] DATA_SECTION(D_L08_00178780) = {0};

u32 batalia_moby_hits[] DATA_SECTION(D_L08_00178980) = {
#include "data_inc/l08/D_L08_00178980.inc"
};

HelpState batalia_help_popup_state[] DATA_SECTION(D_L08_00179C90) = {
#include "data_inc/l08/D_L08_00179C90.inc"
};

HeroIdleFidget batalia_idle_fidgets[] DATA_SECTION(D_L08_0017A110) = {
#include "data_inc/l08/D_L08_0017A110.inc"
};

u32 batalia_item_defs[] DATA_SECTION(D_L08_0017A340) = {
#include "data_inc/l08/D_L08_0017A340.inc"
};

u32 batalia_hero_joint_eases[24] DATA_SECTION(D_L08_0017AF00) = {0};

u32 batalia_hero_lean_angles[] DATA_SECTION(D_L08_0017AF60) = {
#include "data_inc/l08/D_L08_0017AF60.inc"
};

HeroAttack batalia_attack_records[] DATA_SECTION(D_L08_0017C4A8) = {
#include "data_inc/l08/D_L08_0017C4A8.inc"
};
DATA_ALIGNMENT(D_L08_0017C4A8, u32);

HeroSpeedStep batalia_hero_speed_steps[] DATA_SECTION(D_L08_0017C638) = {
#include "data_inc/l08/D_L08_0017C638.inc"
};

u32 batalia_hero_run_jump_anim_ids[] DATA_SECTION(D_L08_0017C658) = {
#include "data_inc/l08/D_L08_0017C658.inc"
};

float batalia_hero_anim_blend_curves[] DATA_SECTION(D_L08_0017C670) = {
#include "data_inc/l08/D_L08_0017C670.inc"
};

HeroVelocityKey batalia_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L08_0017C7A0) = {
#include "data_inc/l08/D_L08_0017C7A0.inc"
};
DATA_ALIGNMENT(D_L08_0017C7A0, u32);

HeroVelocityKey batalia_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L08_0017C7E0) = {
#include "data_inc/l08/D_L08_0017C7E0.inc"
};

u32 batalia_hero_swim_speed_by_frame[] DATA_SECTION(D_L08_0017C840) = {
#include "data_inc/l08/D_L08_0017C840.inc"
};

u32 batalia_big_head_manipulator[] DATA_SECTION(D_L08_0017CCC0) = {
#include "data_inc/l08/D_L08_0017CCC0.inc"
};

HudRingSlot D_L08_0017E340[] DATA_SECTION(D_L08_0017E340) = {
#include "data_inc/l08/D_L08_0017E340.inc"
};

u32 D_L08_0017E420[] DATA_SECTION(D_L08_0017E420) = {
#include "data_inc/l08/D_L08_0017E420.inc"
};

u8 D_L08_00180000[5] DATA_SECTION(D_L08_00180000) = {0};

u8 D_L08_00180005[3] DATA_SECTION(D_L08_00180005) = {0};

u16 D_L08_00180008[3] DATA_SECTION(D_L08_00180008) = {0};

u8 D_L08_0018000E[5] DATA_SECTION(D_L08_0018000E) = {0};

u8 D_L08_00180013[5] DATA_SECTION(D_L08_00180013) = {0};

u16 D_L08_00180018 DATA_SECTION(D_L08_00180018) = 0;

u16 D_L08_0018001A[4] DATA_SECTION(D_L08_0018001A) = {0};

u16 D_L08_00180022[11] DATA_SECTION(D_L08_00180022) = {0};

u32 D_L08_00180038[706] DATA_SECTION(D_L08_00180038) = {0};

u32 batalia_point_lights[] DATA_SECTION(D_L08_00180B40) = {
#include "data_inc/l08/D_L08_00180B40.inc"
};

Mission D_L08_001854C0[] DATA_SECTION(D_L08_001854C0) = {
#include "data_inc/l08/D_L08_001854C0.inc"
};

MapIcon D_L08_00185510[] DATA_SECTION(D_L08_00185510) = {
#include "data_inc/l08/D_L08_00185510.inc"
};

Mission D_L08_00185560[] DATA_SECTION(D_L08_00185560) = {
#include "data_inc/l08/D_L08_00185560.inc"
};

MapIcon D_L08_00185628[] DATA_SECTION(D_L08_00185628) = {
#include "data_inc/l08/D_L08_00185628.inc"
};

Mission D_L08_001856F0[] DATA_SECTION(D_L08_001856F0) = {
#include "data_inc/l08/D_L08_001856F0.inc"
};

MapIcon D_L08_001857E0[] DATA_SECTION(D_L08_001857E0) = {
#include "data_inc/l08/D_L08_001857E0.inc"
};

Mission D_L08_001858F8[] DATA_SECTION(D_L08_001858F8) = {
#include "data_inc/l08/D_L08_001858F8.inc"
};

MapIcon D_L08_00185A60[] DATA_SECTION(D_L08_00185A60) = {
#include "data_inc/l08/D_L08_00185A60.inc"
};

Mission D_L08_00185C68[] DATA_SECTION(D_L08_00185C68) = {
#include "data_inc/l08/D_L08_00185C68.inc"
};

MapIcon D_L08_00185CE0[] DATA_SECTION(D_L08_00185CE0) = {
#include "data_inc/l08/D_L08_00185CE0.inc"
};

Mission D_L08_00185D80[] DATA_SECTION(D_L08_00185D80) = {
#include "data_inc/l08/D_L08_00185D80.inc"
};

MapIcon D_L08_00185E70[] DATA_SECTION(D_L08_00185E70) = {
#include "data_inc/l08/D_L08_00185E70.inc"
};

Mission D_L08_00185F88[] DATA_SECTION(D_L08_00185F88) = {
#include "data_inc/l08/D_L08_00185F88.inc"
};

MapIcon D_L08_001860C8[] DATA_SECTION(D_L08_001860C8) = {
#include "data_inc/l08/D_L08_001860C8.inc"
};

Mission D_L08_001861E0[] DATA_SECTION(D_L08_001861E0) = {
#include "data_inc/l08/D_L08_001861E0.inc"
};

MapIcon D_L08_00186280[] DATA_SECTION(D_L08_00186280) = {
#include "data_inc/l08/D_L08_00186280.inc"
};

Mission D_L08_00186320[] DATA_SECTION(D_L08_00186320) = {
#include "data_inc/l08/D_L08_00186320.inc"
};

MapIcon D_L08_00186460[] DATA_SECTION(D_L08_00186460) = {
#include "data_inc/l08/D_L08_00186460.inc"
};

Mission D_L08_001865C8[] DATA_SECTION(D_L08_001865C8) = {
#include "data_inc/l08/D_L08_001865C8.inc"
};

MapIcon D_L08_00186618[] DATA_SECTION(D_L08_00186618) = {
#include "data_inc/l08/D_L08_00186618.inc"
};

Mission D_L08_00186690[] DATA_SECTION(D_L08_00186690) = {
#include "data_inc/l08/D_L08_00186690.inc"
};

MapIcon D_L08_00186820[] DATA_SECTION(D_L08_00186820) = {
#include "data_inc/l08/D_L08_00186820.inc"
};

Mission D_L08_00186960[] DATA_SECTION(D_L08_00186960) = {
#include "data_inc/l08/D_L08_00186960.inc"
};

MapIcon D_L08_00186AC8[] DATA_SECTION(D_L08_00186AC8) = {
#include "data_inc/l08/D_L08_00186AC8.inc"
};

Mission D_L08_00186C58[] DATA_SECTION(D_L08_00186C58) = {
#include "data_inc/l08/D_L08_00186C58.inc"
};

MapIcon D_L08_00186D48[] DATA_SECTION(D_L08_00186D48) = {
#include "data_inc/l08/D_L08_00186D48.inc"
};

Mission D_L08_00186E38[] DATA_SECTION(D_L08_00186E38) = {
#include "data_inc/l08/D_L08_00186E38.inc"
};

MapIcon D_L08_00186EB0[] DATA_SECTION(D_L08_00186EB0) = {
#include "data_inc/l08/D_L08_00186EB0.inc"
};

Mission D_L08_00186F50[] DATA_SECTION(D_L08_00186F50) = {
#include "data_inc/l08/D_L08_00186F50.inc"
};

MapIcon D_L08_00187090[] DATA_SECTION(D_L08_00187090) = {
#include "data_inc/l08/D_L08_00187090.inc"
};

Mission D_L08_001871A8[] DATA_SECTION(D_L08_001871A8) = {
#include "data_inc/l08/D_L08_001871A8.inc"
};

MapIcon D_L08_001872C0[] DATA_SECTION(D_L08_001872C0) = {
#include "data_inc/l08/D_L08_001872C0.inc"
};

Mission D_L08_001873B0[] DATA_SECTION(D_L08_001873B0) = {
#include "data_inc/l08/D_L08_001873B0.inc"
};

MapIcon D_L08_001874C8[] DATA_SECTION(D_L08_001874C8) = {
#include "data_inc/l08/D_L08_001874C8.inc"
};

Mission D_L08_00187590[] DATA_SECTION(D_L08_00187590) = {
#include "data_inc/l08/D_L08_00187590.inc"
};

MapIcon D_L08_00187608[] DATA_SECTION(D_L08_00187608) = {
#include "data_inc/l08/D_L08_00187608.inc"
};

Mission D_L08_001876A8[] DATA_SECTION(D_L08_001876A8) = {
#include "data_inc/l08/D_L08_001876A8.inc"
};

u32 D_L08_001876F8[] DATA_SECTION(D_L08_001876F8) = {
#include "data_inc/l08/D_L08_001876F8.inc"
};

u16 D_L08_00190000 DATA_SECTION(D_L08_00190000) = 0;

u8 D_L08_00190002[3] DATA_SECTION(D_L08_00190002) = {0};

u8 D_L08_00190005 DATA_SECTION(D_L08_00190005) = 0;

u8 D_L08_00190006[7] DATA_SECTION(D_L08_00190006) = {0};

u8 D_L08_0019000D[7] DATA_SECTION(D_L08_0019000D) = {0};

u8 D_L08_00190014[3] DATA_SECTION(D_L08_00190014) = {0};

u8 D_L08_00190017[2] DATA_SECTION(D_L08_00190017) = {0};

u8 D_L08_00190019[8] DATA_SECTION(D_L08_00190019) = {0};

u8 D_L08_00190021[15] DATA_SECTION(D_L08_00190021) = {0};

u8 D_L08_00190030[9] DATA_SECTION(D_L08_00190030) = {0};

u8 D_L08_00190039[65479] DATA_SECTION(D_L08_00190039) = {0};

u16 D_L08_001A0000[3] DATA_SECTION(D_L08_001A0000) = {0};

u8 D_L08_001A0006[3] DATA_SECTION(D_L08_001A0006) = {0};

u8 D_L08_001A0009[8] DATA_SECTION(D_L08_001A0009) = {0};

u8 D_L08_001A0011[9] DATA_SECTION(D_L08_001A0011) = {0};

u16 D_L08_001A001A DATA_SECTION(D_L08_001A001A) = 0;

u32 D_L08_001A001C[2] DATA_SECTION(D_L08_001A001C) = {0};

u8 D_L08_001A0024 DATA_SECTION(D_L08_001A0024) = 0;

u8 D_L08_001A0025[10] DATA_SECTION(D_L08_001A0025) = {0};

u8 D_L08_001A002F[49937] DATA_SECTION(D_L08_001A002F) = {0};

u32 batalia_moby_groups[3888] DATA_SECTION(D_L08_001AC340) = {0};

u16 D_L08_001B0000 DATA_SECTION(D_L08_001B0000) = 0;

u8 D_L08_001B0002[5] DATA_SECTION(D_L08_001B0002) = {0};

u8 D_L08_001B0007[4] DATA_SECTION(D_L08_001B0007) = {0};

u8 D_L08_001B000B[14] DATA_SECTION(D_L08_001B000B) = {0};

u8 D_L08_001B0019[2] DATA_SECTION(D_L08_001B0019) = {0};

u8 D_L08_001B001B[5] DATA_SECTION(D_L08_001B001B) = {0};

u16 D_L08_001B0020[3] DATA_SECTION(D_L08_001B0020) = {0};

u16 D_L08_001B0026[] DATA_SECTION(D_L08_001B0026) = {
#include "data_inc/l08/D_L08_001B0026.inc"
};

u32 D_L08_001B0CB0[] DATA_SECTION(D_L08_001B0CB0) = {
#include "data_inc/l08/D_L08_001B0CB0.inc"
};

int batalia_paths[240] DATA_SECTION(D_L08_001B0FB0) = {0};

DialogStep D_L08_001B1370[] DATA_SECTION(D_L08_001B1370) = {
#include "data_inc/l08/D_L08_001B1370.inc"
};
DATA_ALIGNMENT(D_L08_001B1370, u32);

DialogStep D_L08_001B1400[] DATA_SECTION(D_L08_001B1400) = {
#include "data_inc/l08/D_L08_001B1400.inc"
};
DATA_ALIGNMENT(D_L08_001B1400, u32);

DialogStep D_L08_001B1490[] DATA_SECTION(D_L08_001B1490) = {
#include "data_inc/l08/D_L08_001B1490.inc"
};
DATA_ALIGNMENT(D_L08_001B1490, u32);

DialogStep D_L08_001B14E8[] DATA_SECTION(D_L08_001B14E8) = {
#include "data_inc/l08/D_L08_001B14E8.inc"
};
DATA_ALIGNMENT(D_L08_001B14E8, u32);

DialogStep D_L08_001B1540[] DATA_SECTION(D_L08_001B1540) = {
#include "data_inc/l08/D_L08_001B1540.inc"
};
DATA_ALIGNMENT(D_L08_001B1540, u32);

DialogStep D_L08_001B1598[] DATA_SECTION(D_L08_001B1598) = {
#include "data_inc/l08/D_L08_001B1598.inc"
};
DATA_ALIGNMENT(D_L08_001B1598, u32);

DialogStep D_L08_001B15F0[] DATA_SECTION(D_L08_001B15F0) = {
#include "data_inc/l08/D_L08_001B15F0.inc"
};

DialogStep D_L08_001B1660[] DATA_SECTION(D_L08_001B1660) = {
#include "data_inc/l08/D_L08_001B1660.inc"
};

DialogStep D_L08_001B16D0[] DATA_SECTION(D_L08_001B16D0) = {
#include "data_inc/l08/D_L08_001B16D0.inc"
};
DATA_ALIGNMENT(D_L08_001B16D0, u32);

DialogStep D_L08_001B1760[] DATA_SECTION(D_L08_001B1760) = {
#include "data_inc/l08/D_L08_001B1760.inc"
};

DialogStep D_L08_001B1808[] DATA_SECTION(D_L08_001B1808) = {
#include "data_inc/l08/D_L08_001B1808.inc"
};
DATA_ALIGNMENT(D_L08_001B1808, u32);

DialogStep D_L08_001B1898[] DATA_SECTION(D_L08_001B1898) = {
#include "data_inc/l08/D_L08_001B1898.inc"
};
DATA_ALIGNMENT(D_L08_001B1898, u32);

DialogStep D_L08_001B18F0[] DATA_SECTION(D_L08_001B18F0) = {
#include "data_inc/l08/D_L08_001B18F0.inc"
};

DialogStep D_L08_001B1960[] DATA_SECTION(D_L08_001B1960) = {
#include "data_inc/l08/D_L08_001B1960.inc"
};
DATA_ALIGNMENT(D_L08_001B1960, u32);

DialogStep D_L08_001B19F0[] DATA_SECTION(D_L08_001B19F0) = {
#include "data_inc/l08/D_L08_001B19F0.inc"
};
DATA_ALIGNMENT(D_L08_001B19F0, u32);

DialogStep D_L08_001B1A80[] DATA_SECTION(D_L08_001B1A80) = {
#include "data_inc/l08/D_L08_001B1A80.inc"
};
DATA_ALIGNMENT(D_L08_001B1A80, u32);

DialogStep D_L08_001B1AD8[] DATA_SECTION(D_L08_001B1AD8) = {
#include "data_inc/l08/D_L08_001B1AD8.inc"
};
DATA_ALIGNMENT(D_L08_001B1AD8, u32);

DialogStep D_L08_001B1B30[] DATA_SECTION(D_L08_001B1B30) = {
#include "data_inc/l08/D_L08_001B1B30.inc"
};
DATA_ALIGNMENT(D_L08_001B1B30, u32);

DialogStep D_L08_001B1B88[] DATA_SECTION(D_L08_001B1B88) = {
#include "data_inc/l08/D_L08_001B1B88.inc"
};
DATA_ALIGNMENT(D_L08_001B1B88, u32);

DialogStep D_L08_001B1BE0 DATA_SECTION(D_L08_001B1BE0) = {
#include "data_inc/l08/D_L08_001B1BE0.inc"
};
DATA_ALIGNMENT(D_L08_001B1BE0, u32);

DialogStep D_L08_001B1C00[] DATA_SECTION(D_L08_001B1C00) = {
#include "data_inc/l08/D_L08_001B1C00.inc"
};
DATA_ALIGNMENT(D_L08_001B1C00, u32);

DialogStep D_L08_001B1C90[] DATA_SECTION(D_L08_001B1C90) = {
#include "data_inc/l08/D_L08_001B1C90.inc"
};
DATA_ALIGNMENT(D_L08_001B1C90, u32);

DialogStep D_L08_001B1D20[] DATA_SECTION(D_L08_001B1D20) = {
#include "data_inc/l08/D_L08_001B1D20.inc"
};

DialogStep D_L08_001B1D58 DATA_SECTION(D_L08_001B1D58) = {
#include "data_inc/l08/D_L08_001B1D58.inc"
};
DATA_ALIGNMENT(D_L08_001B1D58, u32);

DialogStep D_L08_001B1D78[] DATA_SECTION(D_L08_001B1D78) = {
#include "data_inc/l08/D_L08_001B1D78.inc"
};
DATA_ALIGNMENT(D_L08_001B1D78, u32);

DialogStep D_L08_001B1E08[] DATA_SECTION(D_L08_001B1E08) = {
#include "data_inc/l08/D_L08_001B1E08.inc"
};
DATA_ALIGNMENT(D_L08_001B1E08, u32);

DialogStep D_L08_001B1E60[] DATA_SECTION(D_L08_001B1E60) = {
#include "data_inc/l08/D_L08_001B1E60.inc"
};
DATA_ALIGNMENT(D_L08_001B1E60, u32);

DialogStep D_L08_001B1EB8[] DATA_SECTION(D_L08_001B1EB8) = {
#include "data_inc/l08/D_L08_001B1EB8.inc"
};
DATA_ALIGNMENT(D_L08_001B1EB8, u32);

DialogStep D_L08_001B1F10[] DATA_SECTION(D_L08_001B1F10) = {
#include "data_inc/l08/D_L08_001B1F10.inc"
};
DATA_ALIGNMENT(D_L08_001B1F10, u32);

DialogStep D_L08_001B1F68[] DATA_SECTION(D_L08_001B1F68) = {
#include "data_inc/l08/D_L08_001B1F68.inc"
};
DATA_ALIGNMENT(D_L08_001B1F68, u32);

DialogStep D_L08_001B1FC0[] DATA_SECTION(D_L08_001B1FC0) = {
#include "data_inc/l08/D_L08_001B1FC0.inc"
};
DATA_ALIGNMENT(D_L08_001B1FC0, u32);

DialogStep D_L08_001B2018[] DATA_SECTION(D_L08_001B2018) = {
#include "data_inc/l08/D_L08_001B2018.inc"
};
DATA_ALIGNMENT(D_L08_001B2018, u32);

DialogStep D_L08_001B2070[] DATA_SECTION(D_L08_001B2070) = {
#include "data_inc/l08/D_L08_001B2070.inc"
};
DATA_ALIGNMENT(D_L08_001B2070, u32);

DialogStep D_L08_001B20C8[] DATA_SECTION(D_L08_001B20C8) = {
#include "data_inc/l08/D_L08_001B20C8.inc"
};
DATA_ALIGNMENT(D_L08_001B20C8, u32);

u32 D_L08_001B2120[] DATA_SECTION(D_L08_001B2120) = {
#include "data_inc/l08/D_L08_001B2120.inc"
};

u32 batalia_part_type_textures[39] DATA_SECTION(D_L08_001B2B80) = {0};

u32 batalia_part_type39_textures[4] DATA_SECTION(D_L08_001B2C1C) = {0};

u32 batalia_part_type43_textures[30] DATA_SECTION(D_L08_001B2C2C) = {0};

u32 batalia_part_type73_textures[4] DATA_SECTION(D_L08_001B2CA4) = {0};

u32 batalia_part_type77_textures[] DATA_SECTION(D_L08_001B2CB4) = {
#include "data_inc/l08/D_L08_001B2CB4.inc"
};

u32 D_L08_001B2EF8[] DATA_SECTION(D_L08_001B2EF8) = {
#include "data_inc/l08/D_L08_001B2EF8.inc"
};

MenuTextItem D_L08_001B2F78[] DATA_SECTION(D_L08_001B2F78) = {
#include "data_inc/l08/D_L08_001B2F78.inc"
};
DATA_ALIGNMENT(D_L08_001B2F78, u32);

MenuListScreen D_L08_001B2FA0 DATA_SECTION(D_L08_001B2FA0) = {
#include "data_inc/l08/D_L08_001B2FA0.inc"
};

char D_L08_001B2FF0[24] DATA_SECTION(D_L08_001B2FF0) =
#include "data_inc/l08/D_L08_001B2FF0.inc"
    ;

MenuTextItem D_L08_001B3008[] DATA_SECTION(D_L08_001B3008) = {
#include "data_inc/l08/D_L08_001B3008.inc"
};

MenuListScreen D_L08_001B3038 DATA_SECTION(D_L08_001B3038) = {
#include "data_inc/l08/D_L08_001B3038.inc"
};

MenuPage D_L08_001B3088 DATA_SECTION(D_L08_001B3088) = {
#include "data_inc/l08/D_L08_001B3088.inc"
};

MenuTextItem D_L08_001B3110[] DATA_SECTION(D_L08_001B3110) = {
#include "data_inc/l08/D_L08_001B3110.inc"
};

MenuTextItem D_L08_001B3128[] DATA_SECTION(D_L08_001B3128) = {
#include "data_inc/l08/D_L08_001B3128.inc"
};

MenuTextItem D_L08_001B3140[] DATA_SECTION(D_L08_001B3140) = {
#include "data_inc/l08/D_L08_001B3140.inc"
};

MenuTextItem D_L08_001B3158[] DATA_SECTION(D_L08_001B3158) = {
#include "data_inc/l08/D_L08_001B3158.inc"
};

MenuTextItem D_L08_001B3170[] DATA_SECTION(D_L08_001B3170) = {
#include "data_inc/l08/D_L08_001B3170.inc"
};

MenuTextItem D_L08_001B3188[] DATA_SECTION(D_L08_001B3188) = {
#include "data_inc/l08/D_L08_001B3188.inc"
};

MenuTextItem D_L08_001B31A0[] DATA_SECTION(D_L08_001B31A0) = {
#include "data_inc/l08/D_L08_001B31A0.inc"
};

MenuListScreen D_L08_001B31B8 DATA_SECTION(D_L08_001B31B8) = {
#include "data_inc/l08/D_L08_001B31B8.inc"
};

MenuListScreen D_L08_001B3208 DATA_SECTION(D_L08_001B3208) = {
#include "data_inc/l08/D_L08_001B3208.inc"
};

MenuListScreen D_L08_001B3258 DATA_SECTION(D_L08_001B3258) = {
#include "data_inc/l08/D_L08_001B3258.inc"
};

MenuListScreen D_L08_001B32A8 DATA_SECTION(D_L08_001B32A8) = {
#include "data_inc/l08/D_L08_001B32A8.inc"
};

MenuListScreen D_L08_001B32F8 DATA_SECTION(D_L08_001B32F8) = {
#include "data_inc/l08/D_L08_001B32F8.inc"
};

MenuListScreen D_L08_001B3348 DATA_SECTION(D_L08_001B3348) = {
#include "data_inc/l08/D_L08_001B3348.inc"
};

MenuListScreen D_L08_001B3398 DATA_SECTION(D_L08_001B3398) = {
#include "data_inc/l08/D_L08_001B3398.inc"
};

MenuPage D_L08_001B33E8 DATA_SECTION(D_L08_001B33E8) = {
#include "data_inc/l08/D_L08_001B33E8.inc"
};

MenuLabelScreen D_L08_001B3470 DATA_SECTION(D_L08_001B3470) = {
#include "data_inc/l08/D_L08_001B3470.inc"
};

MenuLabelScreen D_L08_001B34C8 DATA_SECTION(D_L08_001B34C8) = {
#include "data_inc/l08/D_L08_001B34C8.inc"
};

MenuLabelScreen D_L08_001B3520 DATA_SECTION(D_L08_001B3520) = {
#include "data_inc/l08/D_L08_001B3520.inc"
};

MenuLabelScreen D_L08_001B3578 DATA_SECTION(D_L08_001B3578) = {
#include "data_inc/l08/D_L08_001B3578.inc"
};

MenuLabelScreen D_L08_001B35D0 DATA_SECTION(D_L08_001B35D0) = {
#include "data_inc/l08/D_L08_001B35D0.inc"
};

MenuLabelScreen D_L08_001B3628 DATA_SECTION(D_L08_001B3628) = {
#include "data_inc/l08/D_L08_001B3628.inc"
};

u32 D_L08_001B3680[] DATA_SECTION(D_L08_001B3680) = {
#include "data_inc/l08/D_L08_001B3680.inc"
};

u32 D_L08_001B36E8[] DATA_SECTION(D_L08_001B36E8) = {
#include "data_inc/l08/D_L08_001B36E8.inc"
};

u32 D_L08_001B3750[] DATA_SECTION(D_L08_001B3750) = {
#include "data_inc/l08/D_L08_001B3750.inc"
};

u32 D_L08_001B37B8[] DATA_SECTION(D_L08_001B37B8) = {
#include "data_inc/l08/D_L08_001B37B8.inc"
};

MenuGridCell D_L08_001B3820[] DATA_SECTION(D_L08_001B3820) = {
#include "data_inc/l08/D_L08_001B3820.inc"
};
DATA_ALIGNMENT(D_L08_001B3820, u32);

MenuGridCell D_L08_001B3860[] DATA_SECTION(D_L08_001B3860) = {
#include "data_inc/l08/D_L08_001B3860.inc"
};
DATA_ALIGNMENT(D_L08_001B3860, u16);

MenuGridCell D_L08_001B3880[] DATA_SECTION(D_L08_001B3880) = {
#include "data_inc/l08/D_L08_001B3880.inc"
};
DATA_ALIGNMENT(D_L08_001B3880, u16);

MenuGridCell D_L08_001B38A0[] DATA_SECTION(D_L08_001B38A0) = {
#include "data_inc/l08/D_L08_001B38A0.inc"
};
DATA_ALIGNMENT(D_L08_001B38A0, u32);

MenuPage D_L08_001B38B8 DATA_SECTION(D_L08_001B38B8) = {
#include "data_inc/l08/D_L08_001B38B8.inc"
};

MenuLabelScreen D_L08_001B3940 DATA_SECTION(D_L08_001B3940) = {
#include "data_inc/l08/D_L08_001B3940.inc"
};

u32 D_L08_001B3998[] DATA_SECTION(D_L08_001B3998) = {
#include "data_inc/l08/D_L08_001B3998.inc"
};

u32 D_L08_001B3A58[] DATA_SECTION(D_L08_001B3A58) = {
#include "data_inc/l08/D_L08_001B3A58.inc"
};

u32 D_L08_001B3B80[] DATA_SECTION(D_L08_001B3B80) = {
#include "data_inc/l08/D_L08_001B3B80.inc"
};

u32 D_L08_001B3C40[] DATA_SECTION(D_L08_001B3C40) = {
#include "data_inc/l08/D_L08_001B3C40.inc"
};

MenuTextItem D_L08_001B3CA8[] DATA_SECTION(D_L08_001B3CA8) = {
#include "data_inc/l08/D_L08_001B3CA8.inc"
};
DATA_ALIGNMENT(D_L08_001B3CA8, u32);

MenuListScreen D_L08_001B3CD0 DATA_SECTION(D_L08_001B3CD0) = {
#include "data_inc/l08/D_L08_001B3CD0.inc"
};

MenuGridCell D_L08_001B3D20[] DATA_SECTION(D_L08_001B3D20) = {
#include "data_inc/l08/D_L08_001B3D20.inc"
};
DATA_ALIGNMENT(D_L08_001B3D20, u16);

MenuPage D_L08_001B3DB8 DATA_SECTION(D_L08_001B3DB8) = {
#include "data_inc/l08/D_L08_001B3DB8.inc"
};

MenuLabelScreen D_L08_001B3E40 DATA_SECTION(D_L08_001B3E40) = {
#include "data_inc/l08/D_L08_001B3E40.inc"
};

u32 D_L08_001B3E98[] DATA_SECTION(D_L08_001B3E98) = {
#include "data_inc/l08/D_L08_001B3E98.inc"
};

u32 D_L08_001B3F00[] DATA_SECTION(D_L08_001B3F00) = {
#include "data_inc/l08/D_L08_001B3F00.inc"
};

u32 D_L08_001B3F68[] DATA_SECTION(D_L08_001B3F68) = {
#include "data_inc/l08/D_L08_001B3F68.inc"
};

MenuPage D_L08_001B4018 DATA_SECTION(D_L08_001B4018) = {
#include "data_inc/l08/D_L08_001B4018.inc"
};

MenuLabelScreen D_L08_001B40A0 DATA_SECTION(D_L08_001B40A0) = {
#include "data_inc/l08/D_L08_001B40A0.inc"
};

MenuLabelScreen D_L08_001B40F8 DATA_SECTION(D_L08_001B40F8) = {
#include "data_inc/l08/D_L08_001B40F8.inc"
};

u32 D_L08_001B4150[] DATA_SECTION(D_L08_001B4150) = {
#include "data_inc/l08/D_L08_001B4150.inc"
};

u32 D_L08_001B41B8[] DATA_SECTION(D_L08_001B41B8) = {
#include "data_inc/l08/D_L08_001B41B8.inc"
};

u32 D_L08_001B4220[] DATA_SECTION(D_L08_001B4220) = {
#include "data_inc/l08/D_L08_001B4220.inc"
};

MenuStreamScreen D_L08_001B4300 DATA_SECTION(D_L08_001B4300) = {
#include "data_inc/l08/D_L08_001B4300.inc"
};

MenuLabelScreen D_L08_001B4368 DATA_SECTION(D_L08_001B4368) = {
#include "data_inc/l08/D_L08_001B4368.inc"
};

u32 D_L08_001B43C0[] DATA_SECTION(D_L08_001B43C0) = {
#include "data_inc/l08/D_L08_001B43C0.inc"
};

MenuLabelScreen D_L08_001B4440 DATA_SECTION(D_L08_001B4440) = {
#include "data_inc/l08/D_L08_001B4440.inc"
};

MenuPage D_L08_001B4498 DATA_SECTION(D_L08_001B4498) = {
#include "data_inc/l08/D_L08_001B4498.inc"
};

MenuStreamScreen D_L08_001B4520 DATA_SECTION(D_L08_001B4520) = {
#include "data_inc/l08/D_L08_001B4520.inc"
};

MenuLabelScreen D_L08_001B4588 DATA_SECTION(D_L08_001B4588) = {
#include "data_inc/l08/D_L08_001B4588.inc"
};

MenuTextItem D_L08_001B45E0[] DATA_SECTION(D_L08_001B45E0) = {
#include "data_inc/l08/D_L08_001B45E0.inc"
};

u32 D_L08_001B4628[] DATA_SECTION(D_L08_001B4628) = {
#include "data_inc/l08/D_L08_001B4628.inc"
};

MenuLabelScreen D_L08_001B4640 DATA_SECTION(D_L08_001B4640) = {
#include "data_inc/l08/D_L08_001B4640.inc"
};

MenuListScreen D_L08_001B4698 DATA_SECTION(D_L08_001B4698) = {
#include "data_inc/l08/D_L08_001B4698.inc"
};

MenuTextItem D_L08_001B46E8[] DATA_SECTION(D_L08_001B46E8) = {
#include "data_inc/l08/D_L08_001B46E8.inc"
};
DATA_ALIGNMENT(D_L08_001B46E8, u32);

MenuListScreen D_L08_001B4710 DATA_SECTION(D_L08_001B4710) = {
#include "data_inc/l08/D_L08_001B4710.inc"
};

MenuPage D_L08_001B4760 DATA_SECTION(D_L08_001B4760) = {
#include "data_inc/l08/D_L08_001B4760.inc"
};

MenuLabelScreen D_L08_001B47E8 DATA_SECTION(D_L08_001B47E8) = {
#include "data_inc/l08/D_L08_001B47E8.inc"
};

MenuTextItem D_L08_001B4840[] DATA_SECTION(D_L08_001B4840) = {
#include "data_inc/l08/D_L08_001B4840.inc"
};
DATA_ALIGNMENT(D_L08_001B4840, u32);

MenuListScreen D_L08_001B4F58 DATA_SECTION(D_L08_001B4F58) = {
#include "data_inc/l08/D_L08_001B4F58.inc"
};

MenuLabelScreen D_L08_001B4FA8 DATA_SECTION(D_L08_001B4FA8) = {
#include "data_inc/l08/D_L08_001B4FA8.inc"
};

MenuPage D_L08_001B5000 DATA_SECTION(D_L08_001B5000) = {
#include "data_inc/l08/D_L08_001B5000.inc"
};

MenuLabelScreen D_L08_001B5088 DATA_SECTION(D_L08_001B5088) = {
#include "data_inc/l08/D_L08_001B5088.inc"
};

u32 D_L08_001B50E0[] DATA_SECTION(D_L08_001B50E0) = {
#include "data_inc/l08/D_L08_001B50E0.inc"
};

MenuPage D_L08_001B5148 DATA_SECTION(D_L08_001B5148) = {
#include "data_inc/l08/D_L08_001B5148.inc"
};

MenuLabelScreen D_L08_001B51D0 DATA_SECTION(D_L08_001B51D0) = {
#include "data_inc/l08/D_L08_001B51D0.inc"
};

u32 D_L08_001B5228[] DATA_SECTION(D_L08_001B5228) = {
#include "data_inc/l08/D_L08_001B5228.inc"
};

MenuListScreen D_L08_001B5340 DATA_SECTION(D_L08_001B5340) = {
#include "data_inc/l08/D_L08_001B5340.inc"
};

MenuStreamScreen D_L08_001B5390 DATA_SECTION(D_L08_001B5390) = {
#include "data_inc/l08/D_L08_001B5390.inc"
};

MenuLabelScreen D_L08_001B53F8 DATA_SECTION(D_L08_001B53F8) = {
#include "data_inc/l08/D_L08_001B53F8.inc"
};

MenuPage D_L08_001B5450 DATA_SECTION(D_L08_001B5450) = {
#include "data_inc/l08/D_L08_001B5450.inc"
};

MenuLabelScreen D_L08_001B54D8 DATA_SECTION(D_L08_001B54D8) = {
#include "data_inc/l08/D_L08_001B54D8.inc"
};

MenuStreamScreen D_L08_001B5530 DATA_SECTION(D_L08_001B5530) = {
#include "data_inc/l08/D_L08_001B5530.inc"
};

MenuTextItem D_L08_001B5598[] DATA_SECTION(D_L08_001B5598) = {
#include "data_inc/l08/D_L08_001B5598.inc"
};

MenuListScreen D_L08_001B55F8 DATA_SECTION(D_L08_001B55F8) = {
#include "data_inc/l08/D_L08_001B55F8.inc"
};

u32 D_L08_001B5648[] DATA_SECTION(D_L08_001B5648) = {
#include "data_inc/l08/D_L08_001B5648.inc"
};

MenuLabelScreen D_L08_001B5668 DATA_SECTION(D_L08_001B5668) = {
#include "data_inc/l08/D_L08_001B5668.inc"
};

MenuPage D_L08_001B56C0 DATA_SECTION(D_L08_001B56C0) = {
#include "data_inc/l08/D_L08_001B56C0.inc"
};

MenuLabelScreen D_L08_001B5748 DATA_SECTION(D_L08_001B5748) = {
#include "data_inc/l08/D_L08_001B5748.inc"
};

u32 D_L08_001B57A0[] DATA_SECTION(D_L08_001B57A0) = {
#include "data_inc/l08/D_L08_001B57A0.inc"
};

u32 D_L08_001B57E0[] DATA_SECTION(D_L08_001B57E0) = {
#include "data_inc/l08/D_L08_001B57E0.inc"
};

MenuPage D_L08_001B5820 DATA_SECTION(D_L08_001B5820) = {
#include "data_inc/l08/D_L08_001B5820.inc"
};

MenuLabelScreen D_L08_001B58A8 DATA_SECTION(D_L08_001B58A8) = {
#include "data_inc/l08/D_L08_001B58A8.inc"
};

u32 D_L08_001B5900[] DATA_SECTION(D_L08_001B5900) = {
#include "data_inc/l08/D_L08_001B5900.inc"
};

MenuStreamScreen D_L08_001B5968 DATA_SECTION(D_L08_001B5968) = {
#include "data_inc/l08/D_L08_001B5968.inc"
};

MenuLabelScreen D_L08_001B59D0 DATA_SECTION(D_L08_001B59D0) = {
#include "data_inc/l08/D_L08_001B59D0.inc"
};

u32 D_L08_001B5A28[] DATA_SECTION(D_L08_001B5A28) = {
#include "data_inc/l08/D_L08_001B5A28.inc"
};

u32 D_L08_001B5AE8[] DATA_SECTION(D_L08_001B5AE8) = {
#include "data_inc/l08/D_L08_001B5AE8.inc"
};

MenuPage D_L08_001B5BA8 DATA_SECTION(D_L08_001B5BA8) = {
#include "data_inc/l08/D_L08_001B5BA8.inc"
};

MenuLabelScreen D_L08_001B5C30 DATA_SECTION(D_L08_001B5C30) = {
#include "data_inc/l08/D_L08_001B5C30.inc"
};

u32 D_L08_001B5C88[] DATA_SECTION(D_L08_001B5C88) = {
#include "data_inc/l08/D_L08_001B5C88.inc"
};

MenuStreamScreen D_L08_001B5CF0 DATA_SECTION(D_L08_001B5CF0) = {
#include "data_inc/l08/D_L08_001B5CF0.inc"
};

MenuLabelScreen D_L08_001B5D58 DATA_SECTION(D_L08_001B5D58) = {
#include "data_inc/l08/D_L08_001B5D58.inc"
};

MenuLabelScreen D_L08_001B5DB0 DATA_SECTION(D_L08_001B5DB0) = {
#include "data_inc/l08/D_L08_001B5DB0.inc"
};

MenuPage D_L08_001B5E08 DATA_SECTION(D_L08_001B5E08) = {
#include "data_inc/l08/D_L08_001B5E08.inc"
};

MenuLabelScreen D_L08_001B5E90 DATA_SECTION(D_L08_001B5E90) = {
#include "data_inc/l08/D_L08_001B5E90.inc"
};

MenuTextItem D_L08_001B5EE8[] DATA_SECTION(D_L08_001B5EE8) = {
#include "data_inc/l08/D_L08_001B5EE8.inc"
};
DATA_ALIGNMENT(D_L08_001B5EE8, u32);

u32 D_L08_001B5F10[] DATA_SECTION(D_L08_001B5F10) = {
#include "data_inc/l08/D_L08_001B5F10.inc"
};

MenuLabelScreen D_L08_001B5FD8 DATA_SECTION(D_L08_001B5FD8) = {
#include "data_inc/l08/D_L08_001B5FD8.inc"
};

u32 D_L08_001B6030[] DATA_SECTION(D_L08_001B6030) = {
#include "data_inc/l08/D_L08_001B6030.inc"
};

u32 D_L08_001B6058[] DATA_SECTION(D_L08_001B6058) = {
#include "data_inc/l08/D_L08_001B6058.inc"
};

MenuPage D_L08_001B6098 DATA_SECTION(D_L08_001B6098) = {
#include "data_inc/l08/D_L08_001B6098.inc"
};

MenuLabelScreen D_L08_001B6120 DATA_SECTION(D_L08_001B6120) = {
#include "data_inc/l08/D_L08_001B6120.inc"
};

u32 D_L08_001B6178[] DATA_SECTION(D_L08_001B6178) = {
#include "data_inc/l08/D_L08_001B6178.inc"
};

MenuPage D_L08_001B61C8 DATA_SECTION(D_L08_001B61C8) = {
#include "data_inc/l08/D_L08_001B61C8.inc"
};

u32 D_L08_001B6250[] DATA_SECTION(D_L08_001B6250) = {
#include "data_inc/l08/D_L08_001B6250.inc"
};

MenuLabelScreen D_L08_001B62D8 DATA_SECTION(D_L08_001B62D8) = {
#include "data_inc/l08/D_L08_001B62D8.inc"
};

MenuLabelScreen D_L08_001B6330 DATA_SECTION(D_L08_001B6330) = {
#include "data_inc/l08/D_L08_001B6330.inc"
};

u32 D_L08_001B6388[] DATA_SECTION(D_L08_001B6388) = {
#include "data_inc/l08/D_L08_001B6388.inc"
};

u32 D_L08_001B63E0[] DATA_SECTION(D_L08_001B63E0) = {
#include "data_inc/l08/D_L08_001B63E0.inc"
};

u32 D_L08_001B6430[] DATA_SECTION(D_L08_001B6430) = {
#include "data_inc/l08/D_L08_001B6430.inc"
};

MenuTextItem D_L08_001B6480[] DATA_SECTION(D_L08_001B6480) = {
#include "data_inc/l08/D_L08_001B6480.inc"
};
DATA_ALIGNMENT(D_L08_001B6480, u32);

MenuListScreen D_L08_001B64A8 DATA_SECTION(D_L08_001B64A8) = {
#include "data_inc/l08/D_L08_001B64A8.inc"
};

MenuStreamScreen D_L08_001B64F8 DATA_SECTION(D_L08_001B64F8) = {
#include "data_inc/l08/D_L08_001B64F8.inc"
};

MenuPage D_L08_001B6560 DATA_SECTION(D_L08_001B6560) = {
#include "data_inc/l08/D_L08_001B6560.inc"
};

MenuLabelScreen D_L08_001B65E8 DATA_SECTION(D_L08_001B65E8) = {
#include "data_inc/l08/D_L08_001B65E8.inc"
};

u32 D_L08_001B6640[] DATA_SECTION(D_L08_001B6640) = {
#include "data_inc/l08/D_L08_001B6640.inc"
};

u32 D_L08_001B66A0[] DATA_SECTION(D_L08_001B66A0) = {
#include "data_inc/l08/D_L08_001B66A0.inc"
};

MenuPage D_L08_001B66E0 DATA_SECTION(D_L08_001B66E0) = {
#include "data_inc/l08/D_L08_001B66E0.inc"
};

u32 D_L08_001B6768[] DATA_SECTION(D_L08_001B6768) = {
#include "data_inc/l08/D_L08_001B6768.inc"
};

MenuPage D_L08_001B67B8 DATA_SECTION(D_L08_001B67B8) = {
#include "data_inc/l08/D_L08_001B67B8.inc"
};

MenuLabelScreen D_L08_001B6840 DATA_SECTION(D_L08_001B6840) = {
#include "data_inc/l08/D_L08_001B6840.inc"
};

MenuStreamScreen D_L08_001B6898 DATA_SECTION(D_L08_001B6898) = {
#include "data_inc/l08/D_L08_001B6898.inc"
};

u32 D_L08_001B6900[] DATA_SECTION(D_L08_001B6900) = {
#include "data_inc/l08/D_L08_001B6900.inc"
};

u32 D_L08_001B6960[] DATA_SECTION(D_L08_001B6960) = {
#include "data_inc/l08/D_L08_001B6960.inc"
};

u32 D_L08_001B69C8[] DATA_SECTION(D_L08_001B69C8) = {
#include "data_inc/l08/D_L08_001B69C8.inc"
};

u32 D_L08_001B6A88[] DATA_SECTION(D_L08_001B6A88) = {
#include "data_inc/l08/D_L08_001B6A88.inc"
};

MenuLabelScreen D_L08_001B6AB0 DATA_SECTION(D_L08_001B6AB0) = {
#include "data_inc/l08/D_L08_001B6AB0.inc"
};

u32 D_L08_001B6B08[] DATA_SECTION(D_L08_001B6B08) = {
#include "data_inc/l08/D_L08_001B6B08.inc"
};

MenuLabelScreen D_L08_001B6B30 DATA_SECTION(D_L08_001B6B30) = {
#include "data_inc/l08/D_L08_001B6B30.inc"
};

MenuPage D_L08_001B6B88 DATA_SECTION(D_L08_001B6B88) = {
#include "data_inc/l08/D_L08_001B6B88.inc"
};

MenuStreamScreen D_L08_001B6C10 DATA_SECTION(D_L08_001B6C10) = {
#include "data_inc/l08/D_L08_001B6C10.inc"
};

u32 D_L08_001B6C78[] DATA_SECTION(D_L08_001B6C78) = {
#include "data_inc/l08/D_L08_001B6C78.inc"
};

u32 D_L08_001B6DB8[] DATA_SECTION(D_L08_001B6DB8) = {
#include "data_inc/l08/D_L08_001B6DB8.inc"
};

u32 D_L08_001B6E60[] DATA_SECTION(D_L08_001B6E60) = {
#include "data_inc/l08/D_L08_001B6E60.inc"
};

u32 D_L08_001B6E90[] DATA_SECTION(D_L08_001B6E90) = {
#include "data_inc/l08/D_L08_001B6E90.inc"
};

MenuListScreen D_L08_001B6F80 DATA_SECTION(D_L08_001B6F80) = {
#include "data_inc/l08/D_L08_001B6F80.inc"
};

u32 D_L08_001B6FD0[] DATA_SECTION(D_L08_001B6FD0) = {
#include "data_inc/l08/D_L08_001B6FD0.inc"
};

u32 D_L08_001B7050[] DATA_SECTION(D_L08_001B7050) = {
#include "data_inc/l08/D_L08_001B7050.inc"
};

u32 D_L08_001B70B8[] DATA_SECTION(D_L08_001B70B8) = {
#include "data_inc/l08/D_L08_001B70B8.inc"
};

u32 D_L08_001B7200[] DATA_SECTION(D_L08_001B7200) = {
#include "data_inc/l08/D_L08_001B7200.inc"
};

u32 D_L08_001B7250[] DATA_SECTION(D_L08_001B7250) = {
#include "data_inc/l08/D_L08_001B7250.inc"
};

MenuTextItem D_L08_001B72A8[] DATA_SECTION(D_L08_001B72A8) = {
#include "data_inc/l08/D_L08_001B72A8.inc"
};
DATA_ALIGNMENT(D_L08_001B72A8, u32);

MenuListScreen D_L08_001B72D0 DATA_SECTION(D_L08_001B72D0) = {
#include "data_inc/l08/D_L08_001B72D0.inc"
};

MenuPage D_L08_001B7320 DATA_SECTION(D_L08_001B7320) = {
#include "data_inc/l08/D_L08_001B7320.inc"
};

MenuLabelScreen D_L08_001B73A8 DATA_SECTION(D_L08_001B73A8) = {
#include "data_inc/l08/D_L08_001B73A8.inc"
};

MenuTextItem D_L08_001B7400[] DATA_SECTION(D_L08_001B7400) = {
#include "data_inc/l08/D_L08_001B7400.inc"
};

int D_L08_001B7478[] DATA_SECTION(D_L08_001B7478) = {
#include "data_inc/l08/D_L08_001B7478.inc"
};

MenuLabelScreen D_L08_001B74A0 DATA_SECTION(D_L08_001B74A0) = {
#include "data_inc/l08/D_L08_001B74A0.inc"
};

MenuListScreen D_L08_001B74F8 DATA_SECTION(D_L08_001B74F8) = {
#include "data_inc/l08/D_L08_001B74F8.inc"
};

u32 D_L08_001B7548[] DATA_SECTION(D_L08_001B7548) = {
#include "data_inc/l08/D_L08_001B7548.inc"
};

MenuLabelScreen D_L08_001B76C0 DATA_SECTION(D_L08_001B76C0) = {
#include "data_inc/l08/D_L08_001B76C0.inc"
};

u32 D_L08_001B7718[] DATA_SECTION(D_L08_001B7718) = {
#include "data_inc/l08/D_L08_001B7718.inc"
};

MenuStreamScreen D_L08_001B7770 DATA_SECTION(D_L08_001B7770) = {
#include "data_inc/l08/D_L08_001B7770.inc"
};

MenuStreamScreen D_L08_001B77D8 DATA_SECTION(D_L08_001B77D8) = {
#include "data_inc/l08/D_L08_001B77D8.inc"
};

MenuPage D_L08_001B7840 DATA_SECTION(D_L08_001B7840) = {
#include "data_inc/l08/D_L08_001B7840.inc"
};

MenuLabelScreen D_L08_001B78C8 DATA_SECTION(D_L08_001B78C8) = {
#include "data_inc/l08/D_L08_001B78C8.inc"
};

u32 D_L08_001B7920[] DATA_SECTION(D_L08_001B7920) = {
#include "data_inc/l08/D_L08_001B7920.inc"
};

MenuStreamScreen D_L08_001B7978 DATA_SECTION(D_L08_001B7978) = {
#include "data_inc/l08/D_L08_001B7978.inc"
};

MenuTextItem D_L08_001B79E0[] DATA_SECTION(D_L08_001B79E0) = {
#include "data_inc/l08/D_L08_001B79E0.inc"
};
DATA_ALIGNMENT(D_L08_001B79E0, u32);

u32 D_L08_001B7B58[] DATA_SECTION(D_L08_001B7B58) = {
#include "data_inc/l08/D_L08_001B7B58.inc"
};

MenuLabelScreen D_L08_001B7C48 DATA_SECTION(D_L08_001B7C48) = {
#include "data_inc/l08/D_L08_001B7C48.inc"
};

MenuListScreen D_L08_001B7CA0 DATA_SECTION(D_L08_001B7CA0) = {
#include "data_inc/l08/D_L08_001B7CA0.inc"
};

MenuPage D_L08_001B7CF0 DATA_SECTION(D_L08_001B7CF0) = {
#include "data_inc/l08/D_L08_001B7CF0.inc"
};

u32 D_L08_001B7D78[] DATA_SECTION(D_L08_001B7D78) = {
#include "data_inc/l08/D_L08_001B7D78.inc"
};

MenuTextItem D_L08_001B7E38[] DATA_SECTION(D_L08_001B7E38) = {
#include "data_inc/l08/D_L08_001B7E38.inc"
};
DATA_ALIGNMENT(D_L08_001B7E38, u32);

u32 D_L08_001B7E60[] DATA_SECTION(D_L08_001B7E60) = {
#include "data_inc/l08/D_L08_001B7E60.inc"
};

u32 D_L08_001B7F60[] DATA_SECTION(D_L08_001B7F60) = {
#include "data_inc/l08/D_L08_001B7F60.inc"
};

u32 D_L08_001B7FB8[] DATA_SECTION(D_L08_001B7FB8) = {
#include "data_inc/l08/D_L08_001B7FB8.inc"
};

u32 D_L08_001B8040[] DATA_SECTION(D_L08_001B8040) = {
#include "data_inc/l08/D_L08_001B8040.inc"
};

u32 D_L08_001B8098[] DATA_SECTION(D_L08_001B8098) = {
#include "data_inc/l08/D_L08_001B8098.inc"
};

int D_L08_001B80EC DATA_SECTION(D_L08_001B80EC) = {0};

MenuStreamScreen D_L08_001B80F0 DATA_SECTION(D_L08_001B80F0) = {
#include "data_inc/l08/D_L08_001B80F0.inc"
};

u32 D_L08_001B8158[] DATA_SECTION(D_L08_001B8158) = {
#include "data_inc/l08/D_L08_001B8158.inc"
};

MenuStreamScreen D_L08_001B81E0 DATA_SECTION(D_L08_001B81E0) = {
#include "data_inc/l08/D_L08_001B81E0.inc"
};

MenuLabelScreen D_L08_001B8248 DATA_SECTION(D_L08_001B8248) = {
#include "data_inc/l08/D_L08_001B8248.inc"
};

MenuTextItem D_L08_001B82A0[] DATA_SECTION(D_L08_001B82A0) = {
#include "data_inc/l08/D_L08_001B82A0.inc"
};

MenuListScreen D_L08_001B82D0 DATA_SECTION(D_L08_001B82D0) = {
#include "data_inc/l08/D_L08_001B82D0.inc"
};

u32 D_L08_001B8320[] DATA_SECTION(D_L08_001B8320) = {
#include "data_inc/l08/D_L08_001B8320.inc"
};

MenuLabelScreen D_L08_001B8398 DATA_SECTION(D_L08_001B8398) = {
#include "data_inc/l08/D_L08_001B8398.inc"
};

MenuPage D_L08_001B83F0 DATA_SECTION(D_L08_001B83F0) = {
#include "data_inc/l08/D_L08_001B83F0.inc"
};

MenuLabelScreen D_L08_001B8478 DATA_SECTION(D_L08_001B8478) = {
#include "data_inc/l08/D_L08_001B8478.inc"
};

MenuTextItem D_L08_001B84D0[] DATA_SECTION(D_L08_001B84D0) = {
#include "data_inc/l08/D_L08_001B84D0.inc"
};

MenuListScreen D_L08_001B8500 DATA_SECTION(D_L08_001B8500) = {
#include "data_inc/l08/D_L08_001B8500.inc"
};

MenuStreamScreen D_L08_001B8550 DATA_SECTION(D_L08_001B8550) = {
#include "data_inc/l08/D_L08_001B8550.inc"
};

MenuTextItem D_L08_001B85B8[] DATA_SECTION(D_L08_001B85B8) = {
#include "data_inc/l08/D_L08_001B85B8.inc"
};
DATA_ALIGNMENT(D_L08_001B85B8, u32);

MenuListScreen D_L08_001B85E0 DATA_SECTION(D_L08_001B85E0) = {
#include "data_inc/l08/D_L08_001B85E0.inc"
};

MenuPage D_L08_001B8630 DATA_SECTION(D_L08_001B8630) = {
#include "data_inc/l08/D_L08_001B8630.inc"
};

MenuLabelScreen D_L08_001B86B8 DATA_SECTION(D_L08_001B86B8) = {
#include "data_inc/l08/D_L08_001B86B8.inc"
};

MenuOption D_L08_001B8710[13] DATA_SECTION(D_L08_001B8710) = {0};
DATA_ALIGNMENT(D_L08_001B8710, u32);

u32 D_L08_001B8818[] DATA_SECTION(D_L08_001B8818) = {
#include "data_inc/l08/D_L08_001B8818.inc"
};

MenuTextItem D_L08_001B8858[] DATA_SECTION(D_L08_001B8858) = {
#include "data_inc/l08/D_L08_001B8858.inc"
};
DATA_ALIGNMENT(D_L08_001B8858, u32);

MenuListScreen D_L08_001B8880 DATA_SECTION(D_L08_001B8880) = {
#include "data_inc/l08/D_L08_001B8880.inc"
};

MenuPage D_L08_001B88D0 DATA_SECTION(D_L08_001B88D0) = {
#include "data_inc/l08/D_L08_001B88D0.inc"
};

MenuLabelScreen D_L08_001B8958 DATA_SECTION(D_L08_001B8958) = {
#include "data_inc/l08/D_L08_001B8958.inc"
};

MenuTextItem D_L08_001B89B0[] DATA_SECTION(D_L08_001B89B0) = {
#include "data_inc/l08/D_L08_001B89B0.inc"
};
DATA_ALIGNMENT(D_L08_001B89B0, u32);

MenuListScreen D_L08_001B89D8 DATA_SECTION(D_L08_001B89D8) = {
#include "data_inc/l08/D_L08_001B89D8.inc"
};

MenuTextItem D_L08_001B8A28[] DATA_SECTION(D_L08_001B8A28) = {
#include "data_inc/l08/D_L08_001B8A28.inc"
};

MenuListScreen D_L08_001B8B90 DATA_SECTION(D_L08_001B8B90) = {
#include "data_inc/l08/D_L08_001B8B90.inc"
};

MenuPage D_L08_001B8BE0 DATA_SECTION(D_L08_001B8BE0) = {
#include "data_inc/l08/D_L08_001B8BE0.inc"
};

MenuLabelScreen D_L08_001B8C68 DATA_SECTION(D_L08_001B8C68) = {
#include "data_inc/l08/D_L08_001B8C68.inc"
};

MenuTextItem D_L08_001B8CC0[] DATA_SECTION(D_L08_001B8CC0) = {
#include "data_inc/l08/D_L08_001B8CC0.inc"
};

MenuTextItem D_L08_001B8CF0[] DATA_SECTION(D_L08_001B8CF0) = {
#include "data_inc/l08/D_L08_001B8CF0.inc"
};
DATA_ALIGNMENT(D_L08_001B8CF0, u32);

MenuTextItem D_L08_001B8D48[] DATA_SECTION(D_L08_001B8D48) = {
#include "data_inc/l08/D_L08_001B8D48.inc"
};
DATA_ALIGNMENT(D_L08_001B8D48, u32);

MenuTextItem D_L08_001B8D88[] DATA_SECTION(D_L08_001B8D88) = {
#include "data_inc/l08/D_L08_001B8D88.inc"
};

MenuTextItem D_L08_001B8DE8[] DATA_SECTION(D_L08_001B8DE8) = {
#include "data_inc/l08/D_L08_001B8DE8.inc"
};
DATA_ALIGNMENT(D_L08_001B8DE8, u32);

MenuTextItem D_L08_001B8E10[] DATA_SECTION(D_L08_001B8E10) = {
#include "data_inc/l08/D_L08_001B8E10.inc"
};

MenuTextItem D_L08_001B8E58[] DATA_SECTION(D_L08_001B8E58) = {
#include "data_inc/l08/D_L08_001B8E58.inc"
};
DATA_ALIGNMENT(D_L08_001B8E58, u32);

MenuTextItem D_L08_001B8E80[] DATA_SECTION(D_L08_001B8E80) = {
#include "data_inc/l08/D_L08_001B8E80.inc"
};
DATA_ALIGNMENT(D_L08_001B8E80, u32);

MenuTextItem D_L08_001B8EC0[] DATA_SECTION(D_L08_001B8EC0) = {
#include "data_inc/l08/D_L08_001B8EC0.inc"
};

MenuTextItem D_L08_001B8F20[] DATA_SECTION(D_L08_001B8F20) = {
#include "data_inc/l08/D_L08_001B8F20.inc"
};
DATA_ALIGNMENT(D_L08_001B8F20, u32);

MenuTextItem D_L08_001B8F48[] DATA_SECTION(D_L08_001B8F48) = {
#include "data_inc/l08/D_L08_001B8F48.inc"
};
DATA_ALIGNMENT(D_L08_001B8F48, u32);

MenuTextItem D_L08_001B8FA0[] DATA_SECTION(D_L08_001B8FA0) = {
#include "data_inc/l08/D_L08_001B8FA0.inc"
};
DATA_ALIGNMENT(D_L08_001B8FA0, u32);

MenuTextItem D_L08_001B8FE0[] DATA_SECTION(D_L08_001B8FE0) = {
#include "data_inc/l08/D_L08_001B8FE0.inc"
};
DATA_ALIGNMENT(D_L08_001B8FE0, u32);

MenuTextItem D_L08_001B9020[] DATA_SECTION(D_L08_001B9020) = {
#include "data_inc/l08/D_L08_001B9020.inc"
};

MenuTextItem D_L08_001B9068[] DATA_SECTION(D_L08_001B9068) = {
#include "data_inc/l08/D_L08_001B9068.inc"
};

MenuTextItem D_L08_001B90B0[] DATA_SECTION(D_L08_001B90B0) = {
#include "data_inc/l08/D_L08_001B90B0.inc"
};

u32 D_L08_001B90E0[] DATA_SECTION(D_L08_001B90E0) = {
#include "data_inc/l08/D_L08_001B90E0.inc"
};

MenuListScreen D_L08_001B9178 DATA_SECTION(D_L08_001B9178) = {
#include "data_inc/l08/D_L08_001B9178.inc"
};

MenuPage D_L08_001B91C8 DATA_SECTION(D_L08_001B91C8) = {
#include "data_inc/l08/D_L08_001B91C8.inc"
};

MenuTextItem D_L08_001B9250[] DATA_SECTION(D_L08_001B9250) = {
#include "data_inc/l08/D_L08_001B9250.inc"
};

MenuTextItem D_L08_001B9268[] DATA_SECTION(D_L08_001B9268) = {
#include "data_inc/l08/D_L08_001B9268.inc"
};

MenuTextItem D_L08_001B9280[] DATA_SECTION(D_L08_001B9280) = {
#include "data_inc/l08/D_L08_001B9280.inc"
};

MenuListScreen D_L08_001B9298 DATA_SECTION(D_L08_001B9298) = {
#include "data_inc/l08/D_L08_001B9298.inc"
};

MenuListScreen D_L08_001B92E8 DATA_SECTION(D_L08_001B92E8) = {
#include "data_inc/l08/D_L08_001B92E8.inc"
};

MenuListScreen D_L08_001B9338 DATA_SECTION(D_L08_001B9338) = {
#include "data_inc/l08/D_L08_001B9338.inc"
};

u32 D_L08_001B9388[] DATA_SECTION(D_L08_001B9388) = {
#include "data_inc/l08/D_L08_001B9388.inc"
};

MenuListScreen D_L08_001B9468 DATA_SECTION(D_L08_001B9468) = {
#include "data_inc/l08/D_L08_001B9468.inc"
};

MenuPage D_L08_001B94B8 DATA_SECTION(D_L08_001B94B8) = {
#include "data_inc/l08/D_L08_001B94B8.inc"
};

MenuPage D_L08_001B9540 DATA_SECTION(D_L08_001B9540) = {
#include "data_inc/l08/D_L08_001B9540.inc"
};

MenuLabelScreen D_L08_001B95C8 DATA_SECTION(D_L08_001B95C8) = {
#include "data_inc/l08/D_L08_001B95C8.inc"
};

MenuTextItem D_L08_001B9620[] DATA_SECTION(D_L08_001B9620) = {
#include "data_inc/l08/D_L08_001B9620.inc"
};

MenuListScreen D_L08_001B9668 DATA_SECTION(D_L08_001B9668) = {
#include "data_inc/l08/D_L08_001B9668.inc"
};

MenuPage D_L08_001B96B8 DATA_SECTION(D_L08_001B96B8) = {
#include "data_inc/l08/D_L08_001B96B8.inc"
};

MenuLabelScreen D_L08_001B9740 DATA_SECTION(D_L08_001B9740) = {
#include "data_inc/l08/D_L08_001B9740.inc"
};

u32 D_L08_001B9798[] DATA_SECTION(D_L08_001B9798) = {
#include "data_inc/l08/D_L08_001B9798.inc"
};

u32 D_L08_001B97C0[] DATA_SECTION(D_L08_001B97C0) = {
#include "data_inc/l08/D_L08_001B97C0.inc"
};

u32 D_L08_001B9800[] DATA_SECTION(D_L08_001B9800) = {
#include "data_inc/l08/D_L08_001B9800.inc"
};

MenuPage D_L08_001B9888 DATA_SECTION(D_L08_001B9888) = {
#include "data_inc/l08/D_L08_001B9888.inc"
};

MenuLabelScreen D_L08_001B9910 DATA_SECTION(D_L08_001B9910) = {
#include "data_inc/l08/D_L08_001B9910.inc"
};

u32 D_L08_001B9968[] DATA_SECTION(D_L08_001B9968) = {
#include "data_inc/l08/D_L08_001B9968.inc"
};

u32 D_L08_001B99B8[] DATA_SECTION(D_L08_001B99B8) = {
#include "data_inc/l08/D_L08_001B99B8.inc"
};

u32 D_L08_001B99E8[] DATA_SECTION(D_L08_001B99E8) = {
#include "data_inc/l08/D_L08_001B99E8.inc"
};

MenuPage D_L08_001B9AC0 DATA_SECTION(D_L08_001B9AC0) = {
#include "data_inc/l08/D_L08_001B9AC0.inc"
};

u32 D_L08_001B9B48[] DATA_SECTION(D_L08_001B9B48) = {
#include "data_inc/l08/D_L08_001B9B48.inc"
};

MenuGridCell D_L08_001BACF0[15] DATA_SECTION(D_L08_001BACF0) = {0};
DATA_ALIGNMENT(D_L08_001BACF0, u16);

int D_L08_001BAD88[16] DATA_SECTION(D_L08_001BAD88) = {0};

MenuGridCell D_L08_001BADC8[14] DATA_SECTION(D_L08_001BADC8) = {0};
DATA_ALIGNMENT(D_L08_001BADC8, u32);

int D_L08_001BAE58[14] DATA_SECTION(D_L08_001BAE58) = {0};

int D_L08_001BAE90[14] DATA_SECTION(D_L08_001BAE90) = {0};

u32 D_L08_001BAEC8[134] DATA_SECTION(D_L08_001BAEC8) = {0};

u32 batalia_current_level_state[792] DATA_SECTION(D_L08_001BB0E0) = {0};

u32 batalia_checkpoint_level_state[] DATA_SECTION(D_L08_001BBD40) = {
#include "data_inc/l08/D_L08_001BBD40.inc"
};

float D_L08_001BE8F0[] DATA_SECTION(D_L08_001BE8F0) = {
#include "data_inc/l08/D_L08_001BE8F0.inc"
};

u32 D_L08_001BEF50[] DATA_SECTION(D_L08_001BEF50) = {
#include "data_inc/l08/D_L08_001BEF50.inc"
};

float D_L08_001BF3F0[] DATA_SECTION(D_L08_001BF3F0) = {
#include "data_inc/l08/D_L08_001BF3F0.inc"
};

float D_L08_001BFA50[] DATA_SECTION(D_L08_001BFA50) = {
#include "data_inc/l08/D_L08_001BFA50.inc"
};

u32 D_L08_001BFCC0[] DATA_SECTION(D_L08_001BFCC0) = {
#include "data_inc/l08/D_L08_001BFCC0.inc"
};

float D_L08_001BFE40[] DATA_SECTION(D_L08_001BFE40) = {
#include "data_inc/l08/D_L08_001BFE40.inc"
};

u8 D_L08_001C0000[] DATA_SECTION(D_L08_001C0000) = {
#include "data_inc/l08/D_L08_001C0000.inc"
};

u8 D_L08_001C0003[] DATA_SECTION(D_L08_001C0003) = {
#include "data_inc/l08/D_L08_001C0003.inc"
};

u8 D_L08_001C0005[] DATA_SECTION(D_L08_001C0005) = {
#include "data_inc/l08/D_L08_001C0005.inc"
};

u8 D_L08_001C0017[] DATA_SECTION(D_L08_001C0017) = {
#include "data_inc/l08/D_L08_001C0017.inc"
};

u8 D_L08_001C001C[] DATA_SECTION(D_L08_001C001C) = {
#include "data_inc/l08/D_L08_001C001C.inc"
};

u8 D_L08_001C001F[] DATA_SECTION(D_L08_001C001F) = {
#include "data_inc/l08/D_L08_001C001F.inc"
};

u8 D_L08_001C0025[] DATA_SECTION(D_L08_001C0025) = {
#include "data_inc/l08/D_L08_001C0025.inc"
};

float D_L08_001C00B0[] DATA_SECTION(D_L08_001C00B0) = {
#include "data_inc/l08/D_L08_001C00B0.inc"
};

u32 D_L08_001C03C0[] DATA_SECTION(D_L08_001C03C0) = {
#include "data_inc/l08/D_L08_001C03C0.inc"
};

u32 D_L08_001C06C0[] DATA_SECTION(D_L08_001C06C0) = {
#include "data_inc/l08/D_L08_001C06C0.inc"
};

float D_L08_001C09D0[] DATA_SECTION(D_L08_001C09D0) = {
#include "data_inc/l08/D_L08_001C09D0.inc"
};

u32 D_L08_001C0C70[] DATA_SECTION(D_L08_001C0C70) = {
#include "data_inc/l08/D_L08_001C0C70.inc"
};

u32 D_L08_001C0E50[] DATA_SECTION(D_L08_001C0E50) = {
#include "data_inc/l08/D_L08_001C0E50.inc"
};

char D_L08_001C294C[4] DATA_SECTION(D_L08_001C294C) =
#include "data_inc/l08/D_L08_001C294C.inc"
    ;

u32 D_L08_001C2950[] DATA_SECTION(D_L08_001C2950) = {
#include "data_inc/l08/D_L08_001C2950.inc"
};

u32 D_L08_001C3210[] DATA_SECTION(D_L08_001C3210) = {
#include "data_inc/l08/D_L08_001C3210.inc"
};

u32 D_L08_001C32A0[] DATA_SECTION(D_L08_001C32A0) = {
#include "data_inc/l08/D_L08_001C32A0.inc"
};

u32 D_L08_001C3830[] DATA_SECTION(D_L08_001C3830) = {
#include "data_inc/l08/D_L08_001C3830.inc"
};

u32 D_L08_001C3A30[] DATA_SECTION(D_L08_001C3A30) = {
#include "data_inc/l08/D_L08_001C3A30.inc"
};

u32 batalia_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L08_001C4730) = {
#include "data_inc/l08/D_L08_001C4730.inc"
};

float D_L08_001CC3E0[] DATA_SECTION(D_L08_001CC3E0) = {
#include "data_inc/l08/D_L08_001CC3E0.inc"
};

u32 D_L08_001CC7C0[] DATA_SECTION(D_L08_001CC7C0) = {
#include "data_inc/l08/D_L08_001CC7C0.inc"
};

float D_L08_001CC9A0[] DATA_SECTION(D_L08_001CC9A0) = {
#include "data_inc/l08/D_L08_001CC9A0.inc"
};

float D_L08_001CCB90[] DATA_SECTION(D_L08_001CCB90) = {
#include "data_inc/l08/D_L08_001CCB90.inc"
};

u32 D_L08_001CCFB0[] DATA_SECTION(D_L08_001CCFB0) = {
#include "data_inc/l08/D_L08_001CCFB0.inc"
};

float D_L08_001CD1B0[] DATA_SECTION(D_L08_001CD1B0) = {
#include "data_inc/l08/D_L08_001CD1B0.inc"
};

float D_L08_001CD3C0[] DATA_SECTION(D_L08_001CD3C0) = {
#include "data_inc/l08/D_L08_001CD3C0.inc"
};

u32 D_L08_001CD7E0[] DATA_SECTION(D_L08_001CD7E0) = {
#include "data_inc/l08/D_L08_001CD7E0.inc"
};

float D_L08_001CD9E0[] DATA_SECTION(D_L08_001CD9E0) = {
#include "data_inc/l08/D_L08_001CD9E0.inc"
};

float D_L08_001CDBF0[] DATA_SECTION(D_L08_001CDBF0) = {
#include "data_inc/l08/D_L08_001CDBF0.inc"
};

u32 D_L08_001CDEC0[] DATA_SECTION(D_L08_001CDEC0) = {
#include "data_inc/l08/D_L08_001CDEC0.inc"
};

u32 D_L08_001CE080[] DATA_SECTION(D_L08_001CE080) = {
#include "data_inc/l08/D_L08_001CE080.inc"
};

u8 D_L08_001D0000 DATA_SECTION(D_L08_001D0000) = 0;

u8 D_L08_001D0001[20] DATA_SECTION(D_L08_001D0001) = {0};

u8 D_L08_001D0015[6] DATA_SECTION(D_L08_001D0015) = {0};

u8 D_L08_001D001B[2] DATA_SECTION(D_L08_001D001B) = {0};

u8 D_L08_001D001D[6] DATA_SECTION(D_L08_001D001D) = {0};

u8 D_L08_001D0023 DATA_SECTION(D_L08_001D0023) = 0;

u16 D_L08_001D0024[5] DATA_SECTION(D_L08_001D0024) = {0};

u16 D_L08_001D002E[] DATA_SECTION(D_L08_001D002E) = {
#include "data_inc/l08/D_L08_001D002E.inc"
};

float batalia_glow_quad_corners[] DATA_SECTION(D_L08_001D2050) = {
#include "data_inc/l08/D_L08_001D2050.inc"
};

u32 D_L08_001D3700[] DATA_SECTION(D_L08_001D3700) = {
#include "data_inc/l08/D_L08_001D3700.inc"
};

u32 D_L08_001D7300[] DATA_SECTION(D_L08_001D7300) = {
#include "data_inc/l08/D_L08_001D7300.inc"
};

u32 batalia_water_grid[] DATA_SECTION(D_L08_001D7320) = {
#include "data_inc/l08/D_L08_001D7320.inc"
};

float D_L08_001D7380[] DATA_SECTION(D_L08_001D7380) = {
#include "data_inc/l08/D_L08_001D7380.inc"
};

u32 shuttle_stop_local_points[] DATA_SECTION(D_L08_001DB540) = {
#include "data_inc/l08/D_L08_001DB540.inc"
};

float batalia_uv_scroll_speeds[] DATA_SECTION(D_L08_001DB7C0) = {
#include "data_inc/l08/D_L08_001DB7C0.inc"
};

int pair_offset_batch_vertex_counts[] DATA_SECTION(D_L08_001DB7D8) = {
#include "data_inc/l08/D_L08_001DB7D8.inc"
};

float D_L08_001DB880[] DATA_SECTION(D_L08_001DB880) = {
#include "data_inc/l08/D_L08_001DB880.inc"
};

float D_L08_001DBA70[] DATA_SECTION(D_L08_001DBA70) = {
#include "data_inc/l08/D_L08_001DBA70.inc"
};

float D_L08_001DBB48[] DATA_SECTION(D_L08_001DBB48) = {
#include "data_inc/l08/D_L08_001DBB48.inc"
};

float D_L08_001DBD68[] DATA_SECTION(D_L08_001DBD68) = {
#include "data_inc/l08/D_L08_001DBD68.inc"
};

float D_L08_001DBF48[] DATA_SECTION(D_L08_001DBF48) = {
#include "data_inc/l08/D_L08_001DBF48.inc"
};

float D_L08_001DC110[] DATA_SECTION(D_L08_001DC110) = {
#include "data_inc/l08/D_L08_001DC110.inc"
};

float D_L08_001DC2D0[] DATA_SECTION(D_L08_001DC2D0) = {
#include "data_inc/l08/D_L08_001DC2D0.inc"
};

float D_L08_001DC478[] DATA_SECTION(D_L08_001DC478) = {
#include "data_inc/l08/D_L08_001DC478.inc"
};

float D_L08_001DC620[] DATA_SECTION(D_L08_001DC620) = {
#include "data_inc/l08/D_L08_001DC620.inc"
};

float D_L08_001DC770[] DATA_SECTION(D_L08_001DC770) = {
#include "data_inc/l08/D_L08_001DC770.inc"
};

float D_L08_001DC800[] DATA_SECTION(D_L08_001DC800) = {
#include "data_inc/l08/D_L08_001DC800.inc"
};

float D_L08_001DC970[] DATA_SECTION(D_L08_001DC970) = {
#include "data_inc/l08/D_L08_001DC970.inc"
};

float D_L08_001DCAB0[] DATA_SECTION(D_L08_001DCAB0) = {
#include "data_inc/l08/D_L08_001DCAB0.inc"
};

float D_L08_001DCBE0[] DATA_SECTION(D_L08_001DCBE0) = {
#include "data_inc/l08/D_L08_001DCBE0.inc"
};

float D_L08_001DCD10[] DATA_SECTION(D_L08_001DCD10) = {
#include "data_inc/l08/D_L08_001DCD10.inc"
};

float D_L08_001DCE30[] DATA_SECTION(D_L08_001DCE30) = {
#include "data_inc/l08/D_L08_001DCE30.inc"
};

u32 D_L08_001DCF48[] DATA_SECTION(D_L08_001DCF48) = {
#include "data_inc/l08/D_L08_001DCF48.inc"
};

u32 D_L08_001DD138[] DATA_SECTION(D_L08_001DD138) = {
#include "data_inc/l08/D_L08_001DD138.inc"
};

float D_L08_001DD210[] DATA_SECTION(D_L08_001DD210) = {
#include "data_inc/l08/D_L08_001DD210.inc"
};

float D_L08_001DD430[] DATA_SECTION(D_L08_001DD430) = {
#include "data_inc/l08/D_L08_001DD430.inc"
};

float D_L08_001DD610[] DATA_SECTION(D_L08_001DD610) = {
#include "data_inc/l08/D_L08_001DD610.inc"
};

float D_L08_001DD7D8[] DATA_SECTION(D_L08_001DD7D8) = {
#include "data_inc/l08/D_L08_001DD7D8.inc"
};

u32 D_L08_001DD998[] DATA_SECTION(D_L08_001DD998) = {
#include "data_inc/l08/D_L08_001DD998.inc"
};

float D_L08_001DDB40[] DATA_SECTION(D_L08_001DDB40) = {
#include "data_inc/l08/D_L08_001DDB40.inc"
};

u32 D_L08_001DDCE8[] DATA_SECTION(D_L08_001DDCE8) = {
#include "data_inc/l08/D_L08_001DDCE8.inc"
};

u32 D_L08_001DDD90[] DATA_SECTION(D_L08_001DDD90) = {
#include "data_inc/l08/D_L08_001DDD90.inc"
};

u32 D_L08_001DDDD8[] DATA_SECTION(D_L08_001DDDD8) = {
#include "data_inc/l08/D_L08_001DDDD8.inc"
};

u32 D_L08_001DDE90[] DATA_SECTION(D_L08_001DDE90) = {
#include "data_inc/l08/D_L08_001DDE90.inc"
};

u32 D_L08_001DDF30[] DATA_SECTION(D_L08_001DDF30) = {
#include "data_inc/l08/D_L08_001DDF30.inc"
};

u32 D_L08_001DDFC8[] DATA_SECTION(D_L08_001DDFC8) = {
#include "data_inc/l08/D_L08_001DDFC8.inc"
};

u32 D_L08_001DE060[] DATA_SECTION(D_L08_001DE060) = {
#include "data_inc/l08/D_L08_001DE060.inc"
};

u32 D_L08_001DE0F0[] DATA_SECTION(D_L08_001DE0F0) = {
#include "data_inc/l08/D_L08_001DE0F0.inc"
};

int pair_offset_batch_position_tables[] DATA_SECTION(D_L08_001DE180) = {
#include "data_inc/l08/D_L08_001DE180.inc"
};

int pair_offset_batch_uv_source_streams[] DATA_SECTION(D_L08_001DE1A0) = {
#include "data_inc/l08/D_L08_001DE1A0.inc"
};

int pair_offset_batch_colour_tables[] DATA_SECTION(D_L08_001DE1E0) = {
#include "data_inc/l08/D_L08_001DE1E0.inc"
};

int eleven_entry_batch_vertex_counts[] DATA_SECTION(D_L08_001DE200) = {
#include "data_inc/l08/D_L08_001DE200.inc"
};

float D_L08_001DE2E0[] DATA_SECTION(D_L08_001DE2E0) = {
#include "data_inc/l08/D_L08_001DE2E0.inc"
};

float D_L08_001DE718[] DATA_SECTION(D_L08_001DE718) = {
#include "data_inc/l08/D_L08_001DE718.inc"
};

float D_L08_001DE778[] DATA_SECTION(D_L08_001DE778) = {
#include "data_inc/l08/D_L08_001DE778.inc"
};

float D_L08_001DE7D0[] DATA_SECTION(D_L08_001DE7D0) = {
#include "data_inc/l08/D_L08_001DE7D0.inc"
};

float D_L08_001DEAB8[] DATA_SECTION(D_L08_001DEAB8) = {
#include "data_inc/l08/D_L08_001DEAB8.inc"
};

float D_L08_001DEF30[] DATA_SECTION(D_L08_001DEF30) = {
#include "data_inc/l08/D_L08_001DEF30.inc"
};

float D_L08_001DF360[] DATA_SECTION(D_L08_001DF360) = {
#include "data_inc/l08/D_L08_001DF360.inc"
};

float D_L08_001DF400[] DATA_SECTION(D_L08_001DF400) = {
#include "data_inc/l08/D_L08_001DF400.inc"
};

float D_L08_001DF878[] DATA_SECTION(D_L08_001DF878) = {
#include "data_inc/l08/D_L08_001DF878.inc"
};

float D_L08_001DFA08[] DATA_SECTION(D_L08_001DFA08) = {
#include "data_inc/l08/D_L08_001DFA08.inc"
};

float D_L08_001DFA60[] DATA_SECTION(D_L08_001DFA60) = {
#include "data_inc/l08/D_L08_001DFA60.inc"
};

float D_L08_001DFAA0[] DATA_SECTION(D_L08_001DFAA0) = {
#include "data_inc/l08/D_L08_001DFAA0.inc"
};

float D_L08_001DFD70[] DATA_SECTION(D_L08_001DFD70) = {
#include "data_inc/l08/D_L08_001DFD70.inc"
};

float D_L08_001DFDB0[] DATA_SECTION(D_L08_001DFDB0) = {
#include "data_inc/l08/D_L08_001DFDB0.inc"
};

float D_L08_001DFDF0[] DATA_SECTION(D_L08_001DFDF0) = {
#include "data_inc/l08/D_L08_001DFDF0.inc"
};

float D_L08_001DFFE0[] DATA_SECTION(D_L08_001DFFE0) = {
#include "data_inc/l08/D_L08_001DFFE0.inc"
};

u16 D_L08_001E0000 DATA_SECTION(D_L08_001E0000) =
#include "data_inc/l08/D_L08_001E0000.inc"
    ;

u8 D_L08_001E0002[] DATA_SECTION(D_L08_001E0002) = {
#include "data_inc/l08/D_L08_001E0002.inc"
};

u8 D_L08_001E001D DATA_SECTION(D_L08_001E001D) =
#include "data_inc/l08/D_L08_001E001D.inc"
    ;

u8 D_L08_001E001E[] DATA_SECTION(D_L08_001E001E) = {
#include "data_inc/l08/D_L08_001E001E.inc"
};

u8 D_L08_001E0021[] DATA_SECTION(D_L08_001E0021) = {
#include "data_inc/l08/D_L08_001E0021.inc"
};

u8 D_L08_001E0024[] DATA_SECTION(D_L08_001E0024) = {
#include "data_inc/l08/D_L08_001E0024.inc"
};

u8 D_L08_001E0027[] DATA_SECTION(D_L08_001E0027) = {
#include "data_inc/l08/D_L08_001E0027.inc"
};

float D_L08_001E002C DATA_SECTION(D_L08_001E002C) =
#include "data_inc/l08/D_L08_001E002C.inc"
    ;

float D_L08_001E0030[] DATA_SECTION(D_L08_001E0030) = {
#include "data_inc/l08/D_L08_001E0030.inc"
};

float D_L08_001E02E0[] DATA_SECTION(D_L08_001E02E0) = {
#include "data_inc/l08/D_L08_001E02E0.inc"
};

float D_L08_001E05B0[] DATA_SECTION(D_L08_001E05B0) = {
#include "data_inc/l08/D_L08_001E05B0.inc"
};

float D_L08_001E0620[] DATA_SECTION(D_L08_001E0620) = {
#include "data_inc/l08/D_L08_001E0620.inc"
};

float D_L08_001E0920[] DATA_SECTION(D_L08_001E0920) = {
#include "data_inc/l08/D_L08_001E0920.inc"
};

float D_L08_001E0A30[] DATA_SECTION(D_L08_001E0A30) = {
#include "data_inc/l08/D_L08_001E0A30.inc"
};

float D_L08_001E0A70[] DATA_SECTION(D_L08_001E0A70) = {
#include "data_inc/l08/D_L08_001E0A70.inc"
};

float D_L08_001E0A98[] DATA_SECTION(D_L08_001E0A98) = {
#include "data_inc/l08/D_L08_001E0A98.inc"
};

float D_L08_001E0ED0[] DATA_SECTION(D_L08_001E0ED0) = {
#include "data_inc/l08/D_L08_001E0ED0.inc"
};

float D_L08_001E0F30[] DATA_SECTION(D_L08_001E0F30) = {
#include "data_inc/l08/D_L08_001E0F30.inc"
};

float D_L08_001E0F88[] DATA_SECTION(D_L08_001E0F88) = {
#include "data_inc/l08/D_L08_001E0F88.inc"
};

float D_L08_001E1270[] DATA_SECTION(D_L08_001E1270) = {
#include "data_inc/l08/D_L08_001E1270.inc"
};

float D_L08_001E16E8[] DATA_SECTION(D_L08_001E16E8) = {
#include "data_inc/l08/D_L08_001E16E8.inc"
};

float D_L08_001E1B18[] DATA_SECTION(D_L08_001E1B18) = {
#include "data_inc/l08/D_L08_001E1B18.inc"
};

float D_L08_001E1BB8[] DATA_SECTION(D_L08_001E1BB8) = {
#include "data_inc/l08/D_L08_001E1BB8.inc"
};

float D_L08_001E2030[] DATA_SECTION(D_L08_001E2030) = {
#include "data_inc/l08/D_L08_001E2030.inc"
};

float D_L08_001E21C0[] DATA_SECTION(D_L08_001E21C0) = {
#include "data_inc/l08/D_L08_001E21C0.inc"
};

float D_L08_001E2218[] DATA_SECTION(D_L08_001E2218) = {
#include "data_inc/l08/D_L08_001E2218.inc"
};

u32 D_L08_001E2258[] DATA_SECTION(D_L08_001E2258) = {
#include "data_inc/l08/D_L08_001E2258.inc"
};

u32 D_L08_001E23C0[] DATA_SECTION(D_L08_001E23C0) = {
#include "data_inc/l08/D_L08_001E23C0.inc"
};

u32 D_L08_001E23E0[] DATA_SECTION(D_L08_001E23E0) = {
#include "data_inc/l08/D_L08_001E23E0.inc"
};

u32 D_L08_001E2400[] DATA_SECTION(D_L08_001E2400) = {
#include "data_inc/l08/D_L08_001E2400.inc"
};

u32 D_L08_001E24F8[] DATA_SECTION(D_L08_001E24F8) = {
#include "data_inc/l08/D_L08_001E24F8.inc"
};

u32 D_L08_001E2678[] DATA_SECTION(D_L08_001E2678) = {
#include "data_inc/l08/D_L08_001E2678.inc"
};

u32 D_L08_001E27E0[] DATA_SECTION(D_L08_001E27E0) = {
#include "data_inc/l08/D_L08_001E27E0.inc"
};

u32 D_L08_001E2818[] DATA_SECTION(D_L08_001E2818) = {
#include "data_inc/l08/D_L08_001E2818.inc"
};

u32 D_L08_001E2998[] DATA_SECTION(D_L08_001E2998) = {
#include "data_inc/l08/D_L08_001E2998.inc"
};

u32 D_L08_001E2A20[] DATA_SECTION(D_L08_001E2A20) = {
#include "data_inc/l08/D_L08_001E2A20.inc"
};

u32 D_L08_001E2A40[] DATA_SECTION(D_L08_001E2A40) = {
#include "data_inc/l08/D_L08_001E2A40.inc"
};

int eleven_entry_scrolled_vertex_position_tables[] DATA_SECTION(D_L08_001E2A58) = {
#include "data_inc/l08/D_L08_001E2A58.inc"
};

int eleven_entry_scrolled_base_uv_tables[] DATA_SECTION(D_L08_001E2A88) = {
#include "data_inc/l08/D_L08_001E2A88.inc"
};

int eleven_entry_batch_colour_tables[] DATA_SECTION(D_L08_001E2AE8) = {
#include "data_inc/l08/D_L08_001E2AE8.inc"
};

int scrolled_mesh_batch_vertex_counts[] DATA_SECTION(D_L08_001E2B18) = {
#include "data_inc/l08/D_L08_001E2B18.inc"
};

float D_L08_001E2C20[] DATA_SECTION(D_L08_001E2C20) = {
#include "data_inc/l08/D_L08_001E2C20.inc"
};

float D_L08_001E2CC0[] DATA_SECTION(D_L08_001E2CC0) = {
#include "data_inc/l08/D_L08_001E2CC0.inc"
};

float D_L08_001E2D60[] DATA_SECTION(D_L08_001E2D60) = {
#include "data_inc/l08/D_L08_001E2D60.inc"
};

float D_L08_001E2E60[] DATA_SECTION(D_L08_001E2E60) = {
#include "data_inc/l08/D_L08_001E2E60.inc"
};

float D_L08_001E2EB8[] DATA_SECTION(D_L08_001E2EB8) = {
#include "data_inc/l08/D_L08_001E2EB8.inc"
};

float D_L08_001E3248[] DATA_SECTION(D_L08_001E3248) = {
#include "data_inc/l08/D_L08_001E3248.inc"
};

float D_L08_001E3458[] DATA_SECTION(D_L08_001E3458) = {
#include "data_inc/l08/D_L08_001E3458.inc"
};

float D_L08_001E3578[] DATA_SECTION(D_L08_001E3578) = {
#include "data_inc/l08/D_L08_001E3578.inc"
};

float D_L08_001E3738[] DATA_SECTION(D_L08_001E3738) = {
#include "data_inc/l08/D_L08_001E3738.inc"
};

float D_L08_001E3928[] DATA_SECTION(D_L08_001E3928) = {
#include "data_inc/l08/D_L08_001E3928.inc"
};

float D_L08_001E4018[] DATA_SECTION(D_L08_001E4018) = {
#include "data_inc/l08/D_L08_001E4018.inc"
};

float D_L08_001E4078[] DATA_SECTION(D_L08_001E4078) = {
#include "data_inc/l08/D_L08_001E4078.inc"
};

float D_L08_001E43D0[] DATA_SECTION(D_L08_001E43D0) = {
#include "data_inc/l08/D_L08_001E43D0.inc"
};

float D_L08_001E49C0[] DATA_SECTION(D_L08_001E49C0) = {
#include "data_inc/l08/D_L08_001E49C0.inc"
};

float D_L08_001E4A30[] DATA_SECTION(D_L08_001E4A30) = {
#include "data_inc/l08/D_L08_001E4A30.inc"
};

float D_L08_001E4AA0[] DATA_SECTION(D_L08_001E4AA0) = {
#include "data_inc/l08/D_L08_001E4AA0.inc"
};

float D_L08_001E4B50[] DATA_SECTION(D_L08_001E4B50) = {
#include "data_inc/l08/D_L08_001E4B50.inc"
};

float D_L08_001E4B90[] DATA_SECTION(D_L08_001E4B90) = {
#include "data_inc/l08/D_L08_001E4B90.inc"
};

float D_L08_001E4DF0[] DATA_SECTION(D_L08_001E4DF0) = {
#include "data_inc/l08/D_L08_001E4DF0.inc"
};

float D_L08_001E4F50[] DATA_SECTION(D_L08_001E4F50) = {
#include "data_inc/l08/D_L08_001E4F50.inc"
};

float D_L08_001E5010[] DATA_SECTION(D_L08_001E5010) = {
#include "data_inc/l08/D_L08_001E5010.inc"
};

float D_L08_001E5140[] DATA_SECTION(D_L08_001E5140) = {
#include "data_inc/l08/D_L08_001E5140.inc"
};

float D_L08_001E5290[] DATA_SECTION(D_L08_001E5290) = {
#include "data_inc/l08/D_L08_001E5290.inc"
};

float D_L08_001E5730[] DATA_SECTION(D_L08_001E5730) = {
#include "data_inc/l08/D_L08_001E5730.inc"
};

float D_L08_001E5770[] DATA_SECTION(D_L08_001E5770) = {
#include "data_inc/l08/D_L08_001E5770.inc"
};

float D_L08_001E59B0[] DATA_SECTION(D_L08_001E59B0) = {
#include "data_inc/l08/D_L08_001E59B0.inc"
};

float D_L08_001E5DA0[] DATA_SECTION(D_L08_001E5DA0) = {
#include "data_inc/l08/D_L08_001E5DA0.inc"
};

float D_L08_001E5E40[] DATA_SECTION(D_L08_001E5E40) = {
#include "data_inc/l08/D_L08_001E5E40.inc"
};

float D_L08_001E5EE0[] DATA_SECTION(D_L08_001E5EE0) = {
#include "data_inc/l08/D_L08_001E5EE0.inc"
};

float D_L08_001E5FE0[] DATA_SECTION(D_L08_001E5FE0) = {
#include "data_inc/l08/D_L08_001E5FE0.inc"
};

float D_L08_001E6038[] DATA_SECTION(D_L08_001E6038) = {
#include "data_inc/l08/D_L08_001E6038.inc"
};

float D_L08_001E63C8[] DATA_SECTION(D_L08_001E63C8) = {
#include "data_inc/l08/D_L08_001E63C8.inc"
};

float D_L08_001E65D8[] DATA_SECTION(D_L08_001E65D8) = {
#include "data_inc/l08/D_L08_001E65D8.inc"
};

float D_L08_001E66F8[] DATA_SECTION(D_L08_001E66F8) = {
#include "data_inc/l08/D_L08_001E66F8.inc"
};

float D_L08_001E68B8[] DATA_SECTION(D_L08_001E68B8) = {
#include "data_inc/l08/D_L08_001E68B8.inc"
};

u32 D_L08_001E6AA8[] DATA_SECTION(D_L08_001E6AA8) = {
#include "data_inc/l08/D_L08_001E6AA8.inc"
};

u32 D_L08_001E7198[] DATA_SECTION(D_L08_001E7198) = {
#include "data_inc/l08/D_L08_001E7198.inc"
};

float D_L08_001E71F8[] DATA_SECTION(D_L08_001E71F8) = {
#include "data_inc/l08/D_L08_001E71F8.inc"
};

u32 D_L08_001E7550[] DATA_SECTION(D_L08_001E7550) = {
#include "data_inc/l08/D_L08_001E7550.inc"
};

u32 D_L08_001E7B38[] DATA_SECTION(D_L08_001E7B38) = {
#include "data_inc/l08/D_L08_001E7B38.inc"
};

u32 D_L08_001E7B70[] DATA_SECTION(D_L08_001E7B70) = {
#include "data_inc/l08/D_L08_001E7B70.inc"
};

u32 D_L08_001E7BA8[] DATA_SECTION(D_L08_001E7BA8) = {
#include "data_inc/l08/D_L08_001E7BA8.inc"
};

u32 D_L08_001E7C00[] DATA_SECTION(D_L08_001E7C00) = {
#include "data_inc/l08/D_L08_001E7C00.inc"
};

u32 D_L08_001E7C20[] DATA_SECTION(D_L08_001E7C20) = {
#include "data_inc/l08/D_L08_001E7C20.inc"
};

u32 D_L08_001E7D50[] DATA_SECTION(D_L08_001E7D50) = {
#include "data_inc/l08/D_L08_001E7D50.inc"
};

u32 D_L08_001E7E00[] DATA_SECTION(D_L08_001E7E00) = {
#include "data_inc/l08/D_L08_001E7E00.inc"
};

u32 D_L08_001E7E60[] DATA_SECTION(D_L08_001E7E60) = {
#include "data_inc/l08/D_L08_001E7E60.inc"
};

u32 D_L08_001E7EF8[] DATA_SECTION(D_L08_001E7EF8) = {
#include "data_inc/l08/D_L08_001E7EF8.inc"
};

u32 D_L08_001E7FA0[] DATA_SECTION(D_L08_001E7FA0) = {
#include "data_inc/l08/D_L08_001E7FA0.inc"
};

u32 D_L08_001E81F0[] DATA_SECTION(D_L08_001E81F0) = {
#include "data_inc/l08/D_L08_001E81F0.inc"
};

u32 D_L08_001E8210[] DATA_SECTION(D_L08_001E8210) = {
#include "data_inc/l08/D_L08_001E8210.inc"
};

u32 D_L08_001E8330[] DATA_SECTION(D_L08_001E8330) = {
#include "data_inc/l08/D_L08_001E8330.inc"
};

int scrolled_mesh_position_streams[] DATA_SECTION(D_L08_001E8528) = {
#include "data_inc/l08/D_L08_001E8528.inc"
};

int scrolled_mesh_uv_source_streams[] DATA_SECTION(D_L08_001E8560) = {
#include "data_inc/l08/D_L08_001E8560.inc"
};

int scrolled_mesh_batch_colour_tables[] DATA_SECTION(D_L08_001E85D0) = {
#include "data_inc/l08/D_L08_001E85D0.inc"
};

IntPair batalia_uv_scroll DATA_SECTION(D_L08_001E8608) = {0};

int batalia_moving_surface_sine_output_pair[4] DATA_SECTION(D_L08_001E8610) = {0};

u32 batalia_scrolled_uvs[] DATA_SECTION(D_L08_001E8620) = {
#include "data_inc/l08/D_L08_001E8620.inc"
};

float D_L08_001EFA90[] DATA_SECTION(D_L08_001EFA90) = {
#include "data_inc/l08/D_L08_001EFA90.inc"
};

float D_L08_001EFC38[] DATA_SECTION(D_L08_001EFC38) = {
#include "data_inc/l08/D_L08_001EFC38.inc"
};

float D_L08_001EFDE0[] DATA_SECTION(D_L08_001EFDE0) = {
#include "data_inc/l08/D_L08_001EFDE0.inc"
};

u16 D_L08_001EFF00[] DATA_SECTION(D_L08_001EFF00) = {
#include "data_inc/l08/D_L08_001EFF00.inc"
};

u16 D_L08_001EFFF6[] DATA_SECTION(D_L08_001EFFF6) = {
#include "data_inc/l08/D_L08_001EFFF6.inc"
};

float D_L08_001F0000[] DATA_SECTION(D_L08_001F0000) = {
#include "data_inc/l08/D_L08_001F0000.inc"
};

u8 D_L08_001F0018[] DATA_SECTION(D_L08_001F0018) = {
#include "data_inc/l08/D_L08_001F0018.inc"
};

u8 D_L08_001F001D[] DATA_SECTION(D_L08_001F001D) = {
#include "data_inc/l08/D_L08_001F001D.inc"
};

char D_L08_001F001F[3] DATA_SECTION(D_L08_001F001F) =
#include "data_inc/l08/D_L08_001F001F.inc"
    ;

u16 D_L08_001F0022[] DATA_SECTION(D_L08_001F0022) = {
#include "data_inc/l08/D_L08_001F0022.inc"
};

u8 D_L08_001F0028[] DATA_SECTION(D_L08_001F0028) = {
#include "data_inc/l08/D_L08_001F0028.inc"
};

u8 D_L08_001F002D[] DATA_SECTION(D_L08_001F002D) = {
#include "data_inc/l08/D_L08_001F002D.inc"
};

u8 D_L08_001F0031[] DATA_SECTION(D_L08_001F0031) = {
#include "data_inc/l08/D_L08_001F0031.inc"
};

u32 D_L08_001F01C0[] DATA_SECTION(D_L08_001F01C0) = {
#include "data_inc/l08/D_L08_001F01C0.inc"
};

u32 D_L08_001F0368[] DATA_SECTION(D_L08_001F0368) = {
#include "data_inc/l08/D_L08_001F0368.inc"
};

u32 D_L08_001F03F8[] DATA_SECTION(D_L08_001F03F8) = {
#include "data_inc/l08/D_L08_001F03F8.inc"
};

int batalia_six_batch_vertex_counts[] DATA_SECTION(D_L08_001F0488) = {
#include "data_inc/l08/D_L08_001F0488.inc"
};

float D_L08_001F0500[] DATA_SECTION(D_L08_001F0500) = {
#include "data_inc/l08/D_L08_001F0500.inc"
};

float D_L08_001F0930[] DATA_SECTION(D_L08_001F0930) = {
#include "data_inc/l08/D_L08_001F0930.inc"
};

float D_L08_001F0D60[] DATA_SECTION(D_L08_001F0D60) = {
#include "data_inc/l08/D_L08_001F0D60.inc"
};

float D_L08_001F1348[] DATA_SECTION(D_L08_001F1348) = {
#include "data_inc/l08/D_L08_001F1348.inc"
};

float D_L08_001F13C0[] DATA_SECTION(D_L08_001F13C0) = {
#include "data_inc/l08/D_L08_001F13C0.inc"
};

float D_L08_001F1A08[] DATA_SECTION(D_L08_001F1A08) = {
#include "data_inc/l08/D_L08_001F1A08.inc"
};

float D_L08_001F1D90[] DATA_SECTION(D_L08_001F1D90) = {
#include "data_inc/l08/D_L08_001F1D90.inc"
};

float D_L08_001F2060[] DATA_SECTION(D_L08_001F2060) = {
#include "data_inc/l08/D_L08_001F2060.inc"
};

float D_L08_001F2330[] DATA_SECTION(D_L08_001F2330) = {
#include "data_inc/l08/D_L08_001F2330.inc"
};

float D_L08_001F2720[] DATA_SECTION(D_L08_001F2720) = {
#include "data_inc/l08/D_L08_001F2720.inc"
};

float D_L08_001F2770[] DATA_SECTION(D_L08_001F2770) = {
#include "data_inc/l08/D_L08_001F2770.inc"
};

float D_L08_001F2BA0[] DATA_SECTION(D_L08_001F2BA0) = {
#include "data_inc/l08/D_L08_001F2BA0.inc"
};

float D_L08_001F2DF8[] DATA_SECTION(D_L08_001F2DF8) = {
#include "data_inc/l08/D_L08_001F2DF8.inc"
};

float D_L08_001F3228[] DATA_SECTION(D_L08_001F3228) = {
#include "data_inc/l08/D_L08_001F3228.inc"
};

float D_L08_001F3658[] DATA_SECTION(D_L08_001F3658) = {
#include "data_inc/l08/D_L08_001F3658.inc"
};

float D_L08_001F3C40[] DATA_SECTION(D_L08_001F3C40) = {
#include "data_inc/l08/D_L08_001F3C40.inc"
};

u32 D_L08_001F3CB8[] DATA_SECTION(D_L08_001F3CB8) = {
#include "data_inc/l08/D_L08_001F3CB8.inc"
};

float D_L08_001F4300[] DATA_SECTION(D_L08_001F4300) = {
#include "data_inc/l08/D_L08_001F4300.inc"
};

u32 D_L08_001F4688[] DATA_SECTION(D_L08_001F4688) = {
#include "data_inc/l08/D_L08_001F4688.inc"
};

u32 D_L08_001F47F0[] DATA_SECTION(D_L08_001F47F0) = {
#include "data_inc/l08/D_L08_001F47F0.inc"
};

u32 D_L08_001F4958[] DATA_SECTION(D_L08_001F4958) = {
#include "data_inc/l08/D_L08_001F4958.inc"
};

u32 D_L08_001F4B50[] DATA_SECTION(D_L08_001F4B50) = {
#include "data_inc/l08/D_L08_001F4B50.inc"
};

u32 D_L08_001F4B78[] DATA_SECTION(D_L08_001F4B78) = {
#include "data_inc/l08/D_L08_001F4B78.inc"
};

u32 D_L08_001F4D90[] DATA_SECTION(D_L08_001F4D90) = {
#include "data_inc/l08/D_L08_001F4D90.inc"
};

int batalia_six_batch_position_tables[] DATA_SECTION(D_L08_001F4EC0) = {
#include "data_inc/l08/D_L08_001F4EC0.inc"
};

int batalia_six_batch_uv_tables[] DATA_SECTION(D_L08_001F4ED8) = {
#include "data_inc/l08/D_L08_001F4ED8.inc"
};

int batalia_six_batch_colour_tables[] DATA_SECTION(D_L08_001F4F08) = {
#include "data_inc/l08/D_L08_001F4F08.inc"
};

int batalia_eight_batch_vertex_counts[] DATA_SECTION(D_L08_001F4F20) = {
#include "data_inc/l08/D_L08_001F4F20.inc"
};

float D_L08_001F4FC0[] DATA_SECTION(D_L08_001F4FC0) = {
#include "data_inc/l08/D_L08_001F4FC0.inc"
};

float D_L08_001F5428[] DATA_SECTION(D_L08_001F5428) = {
#include "data_inc/l08/D_L08_001F5428.inc"
};

float D_L08_001F5758[] DATA_SECTION(D_L08_001F5758) = {
#include "data_inc/l08/D_L08_001F5758.inc"
};

float D_L08_001F5900[] DATA_SECTION(D_L08_001F5900) = {
#include "data_inc/l08/D_L08_001F5900.inc"
};

float D_L08_001F5978[] DATA_SECTION(D_L08_001F5978) = {
#include "data_inc/l08/D_L08_001F5978.inc"
};

float D_L08_001F5DC0[] DATA_SECTION(D_L08_001F5DC0) = {
#include "data_inc/l08/D_L08_001F5DC0.inc"
};

float D_L08_001F60D0[] DATA_SECTION(D_L08_001F60D0) = {
#include "data_inc/l08/D_L08_001F60D0.inc"
};

float D_L08_001F61D8[] DATA_SECTION(D_L08_001F61D8) = {
#include "data_inc/l08/D_L08_001F61D8.inc"
};

float D_L08_001F6250[] DATA_SECTION(D_L08_001F6250) = {
#include "data_inc/l08/D_L08_001F6250.inc"
};

float D_L08_001F6540[] DATA_SECTION(D_L08_001F6540) = {
#include "data_inc/l08/D_L08_001F6540.inc"
};

float D_L08_001F6760[] DATA_SECTION(D_L08_001F6760) = {
#include "data_inc/l08/D_L08_001F6760.inc"
};

float D_L08_001F6880[] DATA_SECTION(D_L08_001F6880) = {
#include "data_inc/l08/D_L08_001F6880.inc"
};

float D_L08_001F68D0[] DATA_SECTION(D_L08_001F68D0) = {
#include "data_inc/l08/D_L08_001F68D0.inc"
};

float D_L08_001F6BB0[] DATA_SECTION(D_L08_001F6BB0) = {
#include "data_inc/l08/D_L08_001F6BB0.inc"
};

float D_L08_001F6DC0[] DATA_SECTION(D_L08_001F6DC0) = {
#include "data_inc/l08/D_L08_001F6DC0.inc"
};

float D_L08_001F6E70[] DATA_SECTION(D_L08_001F6E70) = {
#include "data_inc/l08/D_L08_001F6E70.inc"
};

u32 D_L08_001F6EC0[] DATA_SECTION(D_L08_001F6EC0) = {
#include "data_inc/l08/D_L08_001F6EC0.inc"
};

u32 D_L08_001F7328[] DATA_SECTION(D_L08_001F7328) = {
#include "data_inc/l08/D_L08_001F7328.inc"
};

float D_L08_001F7658[] DATA_SECTION(D_L08_001F7658) = {
#include "data_inc/l08/D_L08_001F7658.inc"
};

float D_L08_001F7800[] DATA_SECTION(D_L08_001F7800) = {
#include "data_inc/l08/D_L08_001F7800.inc"
};

float D_L08_001F7878[] DATA_SECTION(D_L08_001F7878) = {
#include "data_inc/l08/D_L08_001F7878.inc"
};

float D_L08_001F7CC0[] DATA_SECTION(D_L08_001F7CC0) = {
#include "data_inc/l08/D_L08_001F7CC0.inc"
};

float D_L08_001F7FD0[] DATA_SECTION(D_L08_001F7FD0) = {
#include "data_inc/l08/D_L08_001F7FD0.inc"
};

float D_L08_001F80D8[] DATA_SECTION(D_L08_001F80D8) = {
#include "data_inc/l08/D_L08_001F80D8.inc"
};

u32 D_L08_001F8150[] DATA_SECTION(D_L08_001F8150) = {
#include "data_inc/l08/D_L08_001F8150.inc"
};

u32 D_L08_001F82C8[] DATA_SECTION(D_L08_001F82C8) = {
#include "data_inc/l08/D_L08_001F82C8.inc"
};

u32 D_L08_001F83D8[] DATA_SECTION(D_L08_001F83D8) = {
#include "data_inc/l08/D_L08_001F83D8.inc"
};

u32 D_L08_001F8468[] DATA_SECTION(D_L08_001F8468) = {
#include "data_inc/l08/D_L08_001F8468.inc"
};

u32 D_L08_001F8490[] DATA_SECTION(D_L08_001F8490) = {
#include "data_inc/l08/D_L08_001F8490.inc"
};

u32 D_L08_001F8600[] DATA_SECTION(D_L08_001F8600) = {
#include "data_inc/l08/D_L08_001F8600.inc"
};

u32 D_L08_001F8708[] DATA_SECTION(D_L08_001F8708) = {
#include "data_inc/l08/D_L08_001F8708.inc"
};

u32 D_L08_001F8760[] DATA_SECTION(D_L08_001F8760) = {
#include "data_inc/l08/D_L08_001F8760.inc"
};

int batalia_eight_batch_position_tables[] DATA_SECTION(D_L08_001F8788) = {
#include "data_inc/l08/D_L08_001F8788.inc"
};

int batalia_eight_batch_uv_tables[] DATA_SECTION(D_L08_001F87A8) = {
#include "data_inc/l08/D_L08_001F87A8.inc"
};

int batalia_eight_batch_colour_tables[] DATA_SECTION(D_L08_001F87E8) = {
#include "data_inc/l08/D_L08_001F87E8.inc"
};

IntPair batalia_textured_mesh8_scroll_offset DATA_SECTION(D_L08_001F8808) = {0};

u32 batalia_effect_sine_offsets[4] DATA_SECTION(D_L08_001F8810) = {0};

u32 batalia_textured_scrolled_uvs[] DATA_SECTION(D_L08_001F8820) = {
#include "data_inc/l08/D_L08_001F8820.inc"
};

u32 D_L08_001FA25C DATA_SECTION(D_L08_001FA25C) = 0;

u32 D_L08_001FA46C DATA_SECTION(D_L08_001FA46C) = 0;

u32 D_L08_001FA4B4[] DATA_SECTION(D_L08_001FA4B4) = {
#include "data_inc/l08/D_L08_001FA4B4.inc"
};

u32 D_L08_001FA73C[] DATA_SECTION(D_L08_001FA73C) = {
#include "data_inc/l08/D_L08_001FA73C.inc"
};

char D_L08_001FADA0[24] DATA_SECTION(D_L08_001FADA0) =
#include "data_inc/l08/D_L08_001FADA0.inc"
    ;

char D_L08_001FADB8[24] DATA_SECTION(D_L08_001FADB8) =
#include "data_inc/l08/D_L08_001FADB8.inc"
    ;

char D_L08_001FADD0[24] DATA_SECTION(D_L08_001FADD0) =
#include "data_inc/l08/D_L08_001FADD0.inc"
    ;

char D_L08_001FADE8[24] DATA_SECTION(D_L08_001FADE8) =
#include "data_inc/l08/D_L08_001FADE8.inc"
    ;

char D_L08_001FAE00[24] DATA_SECTION(D_L08_001FAE00) =
#include "data_inc/l08/D_L08_001FAE00.inc"
    ;

char D_L08_001FAE18[24] DATA_SECTION(D_L08_001FAE18) =
#include "data_inc/l08/D_L08_001FAE18.inc"
    ;

char D_L08_001FAE30[24] DATA_SECTION(D_L08_001FAE30) =
#include "data_inc/l08/D_L08_001FAE30.inc"
    ;

char D_L08_001FAE48[24] DATA_SECTION(D_L08_001FAE48) =
#include "data_inc/l08/D_L08_001FAE48.inc"
    ;

char D_L08_001FAE60[24] DATA_SECTION(D_L08_001FAE60) =
#include "data_inc/l08/D_L08_001FAE60.inc"
    ;

char D_L08_001FAE78[32] DATA_SECTION(D_L08_001FAE78) =
#include "data_inc/l08/D_L08_001FAE78.inc"
    ;

u32 D_L08_001FAE98[] DATA_SECTION(D_L08_001FAE98) = {
#include "data_inc/l08/D_L08_001FAE98.inc"
};

u32 D_L08_001FBB94[] DATA_SECTION(D_L08_001FBB94) = {
#include "data_inc/l08/D_L08_001FBB94.inc"
};

u32 D_L08_001FBFFC[] DATA_SECTION(D_L08_001FBFFC) = {
#include "data_inc/l08/D_L08_001FBFFC.inc"
};

u32 D_L08_001FC22C DATA_SECTION(D_L08_001FC22C) = 0;

u32 D_L08_001FC248[] DATA_SECTION(D_L08_001FC248) = {
#include "data_inc/l08/D_L08_001FC248.inc"
};

u32 D_L08_001FC294[3] DATA_SECTION(D_L08_001FC294) = {0};

u32 D_L08_001FC2C4[3] DATA_SECTION(D_L08_001FC2C4) = {0};

u32 D_L08_001FC2E8[] DATA_SECTION(D_L08_001FC2E8) = {
#include "data_inc/l08/D_L08_001FC2E8.inc"
};

char flickering_mesh_texture_width_zero_message[] DATA_SECTION(D_L08_001FC510) =
#include "data_inc/l08/D_L08_001FC510.inc"
    ;

char flickering_mesh_texture_height_tile_limit_warning[80] DATA_SECTION(D_L08_001FC540) =
#include "data_inc/l08/D_L08_001FC540.inc"
    ;

char flickering_mesh_texture_height_zero_message[] DATA_SECTION(D_L08_001FC590) =
#include "data_inc/l08/D_L08_001FC590.inc"
    ;

u32 flickering_mesh_texture_width_tile_limit_warning[] DATA_SECTION(D_L08_001FC5C0) = {
#include "data_inc/l08/D_L08_001FC5C0.inc"
};

char paratrooper_invalid_wake_path_format[48] DATA_SECTION(D_L08_001FC8F0) =
#include "data_inc/l08/D_L08_001FC8F0.inc"
    ;

char paratrooper_invalid_jump_path_format[48] DATA_SECTION(D_L08_001FC920) =
#include "data_inc/l08/D_L08_001FC920.inc"
    ;

u32 D_L08_001FC9D4[] DATA_SECTION(D_L08_001FC9D4) = {
#include "data_inc/l08/D_L08_001FC9D4.inc"
};
