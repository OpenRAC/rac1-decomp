/* Level 06 (Blarg Station (Nebula G34)), its data records
   data: 0x00166880 to 0x00201EB0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/hero_attack.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/moby.h"
#include "structs/small_records.h"
#include "structs/vector.h"
#include "structs/world_quad.h"

float D_L06_00166880[] DATA_SECTION(D_L06_00166880) = {
#include "data_inc/l06/D_L06_00166880.inc"
};

u32 l06_camera[80] DATA_SECTION(D_L06_00167500) = {0};

u32 blarg_camera_pos[6] DATA_SECTION(D_L06_00167640) = {0};

float blarg_camera_yaw[10] DATA_SECTION(D_L06_00167658) = {0};

u32 blarg_current_camera[116] DATA_SECTION(D_L06_00167680) = {0};

u32 D_L06_00167850[96] DATA_SECTION(D_L06_00167850) = {0};

u32 blarg_cameras[2512] DATA_SECTION(D_L06_001679D0) = {0};

int blarg_camera_present_flags[] DATA_SECTION(D_L06_0016A110) = {
#include "data_inc/l06/D_L06_0016A110.inc"
};

u32 D_L06_0016A8C0[] DATA_SECTION(D_L06_0016A8C0) = {
#include "data_inc/l06/D_L06_0016A8C0.inc"
};

int blarg_render_setup_packet_default[] DATA_SECTION(D_L06_0016D000) = {
#include "data_inc/l06/D_L06_0016D000.inc"
};

u32 blarg_cutscene_state[] DATA_SECTION(D_L06_0016D0E0) = {
#include "data_inc/l06/D_L06_0016D0E0.inc"
};

u8 D_L06_00170000 DATA_SECTION(D_L06_00170000) = 0;

u8 D_L06_00170001[2] DATA_SECTION(D_L06_00170001) = {0};

u8 D_L06_00170003[4] DATA_SECTION(D_L06_00170003) = {0};

u8 D_L06_00170007[8] DATA_SECTION(D_L06_00170007) = {0};

u8 D_L06_0017000F[3] DATA_SECTION(D_L06_0017000F) = {0};

u8 D_L06_00170012[3] DATA_SECTION(D_L06_00170012) = {0};

u8 D_L06_00170015 DATA_SECTION(D_L06_00170015) = 0;

u8 D_L06_00170016 DATA_SECTION(D_L06_00170016) = 0;

u8 D_L06_00170017[2] DATA_SECTION(D_L06_00170017) = {0};

u8 D_L06_00170019[9] DATA_SECTION(D_L06_00170019) = {0};

u8 D_L06_00170022[31] DATA_SECTION(D_L06_00170022) = {0};

u8 D_L06_00170041[] DATA_SECTION(D_L06_00170041) = {
#include "data_inc/l06/D_L06_00170041.inc"
};

u32 blarg_coll_hit[6] DATA_SECTION(D_L06_001746C0) = {0};

Moby *blarg_coll_hit_moby DATA_SECTION(D_L06_001746D8) = 0;

u32 blarg_coll_hit_type DATA_SECTION(D_L06_001746DC) = 0;

u32 blarg_coll_hit_point[2] DATA_SECTION(D_L06_001746E0) = {0};

float blarg_coll_hit_point_z[2] DATA_SECTION(D_L06_001746E8) = {0};

u32 blarg_coll_resolved_pos[4] DATA_SECTION(D_L06_001746F0) = {0};

u32 blarg_coll_hit_normal[4128] DATA_SECTION(D_L06_00174700) = {0};

int *blarg_coll_sphere_moby_hits[128] DATA_SECTION(D_L06_00178780) = {0};

u32 blarg_moby_hits[] DATA_SECTION(D_L06_00178980) = {
#include "data_inc/l06/D_L06_00178980.inc"
};

HelpState blarg_help_popup_state[] DATA_SECTION(D_L06_00179C90) = {
#include "data_inc/l06/D_L06_00179C90.inc"
};

u32 blarg_idle_fidgets[] DATA_SECTION(D_L06_0017A110) = {
#include "data_inc/l06/D_L06_0017A110.inc"
};

u32 blarg_idle_fidget_wait_timers[] DATA_SECTION(D_L06_0017A170) = {
#include "data_inc/l06/D_L06_0017A170.inc"
};

u32 blarg_item_defs[] DATA_SECTION(D_L06_0017A340) = {
#include "data_inc/l06/D_L06_0017A340.inc"
};

u32 blarg_hero_joint_eases[24] DATA_SECTION(D_L06_0017AF00) = {0};

u32 blarg_hero_lean_angles[] DATA_SECTION(D_L06_0017AF60) = {
#include "data_inc/l06/D_L06_0017AF60.inc"
};

u32 blarg_clank_joint_ease_head_scale[] DATA_SECTION(D_L06_0017C0DC) = {
#include "data_inc/l06/D_L06_0017C0DC.inc"
};

u32 blarg_hologuise_joint_ease_head_scale[] DATA_SECTION(D_L06_0017C44C) = {
#include "data_inc/l06/D_L06_0017C44C.inc"
};

HeroAttack blarg_attack_records[] DATA_SECTION(D_L06_0017C4A8) = {
#include "data_inc/l06/D_L06_0017C4A8.inc"
};
DATA_ALIGNMENT(D_L06_0017C4A8, u32);

float blarg_hero_speed_steps[] DATA_SECTION(D_L06_0017C638) = {
#include "data_inc/l06/D_L06_0017C638.inc"
};

float blarg_hero_speed_steps_3[] DATA_SECTION(D_L06_0017C644) = {
#include "data_inc/l06/D_L06_0017C644.inc"
};

float blarg_hero_speed_steps_6[] DATA_SECTION(D_L06_0017C650) = {
#include "data_inc/l06/D_L06_0017C650.inc"
};

u32 blarg_hero_run_jump_anim_ids[] DATA_SECTION(D_L06_0017C658) = {
#include "data_inc/l06/D_L06_0017C658.inc"
};

float blarg_hero_anim_blend_curves[] DATA_SECTION(D_L06_0017C670) = {
#include "data_inc/l06/D_L06_0017C670.inc"
};

u32 blarg_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L06_0017C7A0) = {
#include "data_inc/l06/D_L06_0017C7A0.inc"
};

HudRingSlot D_L06_0017E340[] DATA_SECTION(D_L06_0017E340) = {
#include "data_inc/l06/D_L06_0017E340.inc"
};

u32 D_L06_0017E420[] DATA_SECTION(D_L06_0017E420) = {
#include "data_inc/l06/D_L06_0017E420.inc"
};

u32 blarg_hud_state[] DATA_SECTION(D_L06_0017ED58) = {
#include "data_inc/l06/D_L06_0017ED58.inc"
};

u8 D_L06_00180000[5] DATA_SECTION(D_L06_00180000) = {0};

u8 D_L06_00180005[3] DATA_SECTION(D_L06_00180005) = {0};

u16 D_L06_00180008[3] DATA_SECTION(D_L06_00180008) = {0};

u16 D_L06_0018000E[2] DATA_SECTION(D_L06_0018000E) = {0};

u8 D_L06_00180012 DATA_SECTION(D_L06_00180012) = 0;

u8 D_L06_00180013[3] DATA_SECTION(D_L06_00180013) = {0};

u16 D_L06_00180016 DATA_SECTION(D_L06_00180016) = 0;

u16 D_L06_00180018 DATA_SECTION(D_L06_00180018) = 0;

u16 D_L06_0018001A[4] DATA_SECTION(D_L06_0018001A) = {0};

u16 D_L06_00180022[11] DATA_SECTION(D_L06_00180022) = {0};

u32 D_L06_00180038[] DATA_SECTION(D_L06_00180038) = {
#include "data_inc/l06/D_L06_00180038.inc"
};

Mission D_L06_001854C0[] DATA_SECTION(D_L06_001854C0) = {
#include "data_inc/l06/D_L06_001854C0.inc"
};

MapIcon D_L06_00185510[] DATA_SECTION(D_L06_00185510) = {
#include "data_inc/l06/D_L06_00185510.inc"
};

Mission D_L06_00185560[] DATA_SECTION(D_L06_00185560) = {
#include "data_inc/l06/D_L06_00185560.inc"
};

MapIcon D_L06_00185628[] DATA_SECTION(D_L06_00185628) = {
#include "data_inc/l06/D_L06_00185628.inc"
};

Mission D_L06_001856F0[] DATA_SECTION(D_L06_001856F0) = {
#include "data_inc/l06/D_L06_001856F0.inc"
};

MapIcon D_L06_001857E0[] DATA_SECTION(D_L06_001857E0) = {
#include "data_inc/l06/D_L06_001857E0.inc"
};

Mission D_L06_001858F8[] DATA_SECTION(D_L06_001858F8) = {
#include "data_inc/l06/D_L06_001858F8.inc"
};

MapIcon D_L06_00185A60[] DATA_SECTION(D_L06_00185A60) = {
#include "data_inc/l06/D_L06_00185A60.inc"
};

Mission D_L06_00185C68[] DATA_SECTION(D_L06_00185C68) = {
#include "data_inc/l06/D_L06_00185C68.inc"
};

MapIcon D_L06_00185CE0[] DATA_SECTION(D_L06_00185CE0) = {
#include "data_inc/l06/D_L06_00185CE0.inc"
};

Mission D_L06_00185D80[] DATA_SECTION(D_L06_00185D80) = {
#include "data_inc/l06/D_L06_00185D80.inc"
};

MapIcon D_L06_00185E70[] DATA_SECTION(D_L06_00185E70) = {
#include "data_inc/l06/D_L06_00185E70.inc"
};

Mission D_L06_00185F88[] DATA_SECTION(D_L06_00185F88) = {
#include "data_inc/l06/D_L06_00185F88.inc"
};

MapIcon D_L06_001860C8[] DATA_SECTION(D_L06_001860C8) = {
#include "data_inc/l06/D_L06_001860C8.inc"
};

Mission D_L06_001861E0[] DATA_SECTION(D_L06_001861E0) = {
#include "data_inc/l06/D_L06_001861E0.inc"
};

MapIcon D_L06_00186280[] DATA_SECTION(D_L06_00186280) = {
#include "data_inc/l06/D_L06_00186280.inc"
};

Mission D_L06_00186320[] DATA_SECTION(D_L06_00186320) = {
#include "data_inc/l06/D_L06_00186320.inc"
};

MapIcon D_L06_00186460[] DATA_SECTION(D_L06_00186460) = {
#include "data_inc/l06/D_L06_00186460.inc"
};

Mission D_L06_001865C8[] DATA_SECTION(D_L06_001865C8) = {
#include "data_inc/l06/D_L06_001865C8.inc"
};

MapIcon D_L06_00186618[] DATA_SECTION(D_L06_00186618) = {
#include "data_inc/l06/D_L06_00186618.inc"
};

Mission D_L06_00186690[] DATA_SECTION(D_L06_00186690) = {
#include "data_inc/l06/D_L06_00186690.inc"
};

MapIcon D_L06_00186820[] DATA_SECTION(D_L06_00186820) = {
#include "data_inc/l06/D_L06_00186820.inc"
};

Mission D_L06_00186960[] DATA_SECTION(D_L06_00186960) = {
#include "data_inc/l06/D_L06_00186960.inc"
};

MapIcon D_L06_00186AC8[] DATA_SECTION(D_L06_00186AC8) = {
#include "data_inc/l06/D_L06_00186AC8.inc"
};

Mission D_L06_00186C58[] DATA_SECTION(D_L06_00186C58) = {
#include "data_inc/l06/D_L06_00186C58.inc"
};

MapIcon D_L06_00186D48[] DATA_SECTION(D_L06_00186D48) = {
#include "data_inc/l06/D_L06_00186D48.inc"
};

Mission D_L06_00186E38[] DATA_SECTION(D_L06_00186E38) = {
#include "data_inc/l06/D_L06_00186E38.inc"
};

MapIcon D_L06_00186EB0[] DATA_SECTION(D_L06_00186EB0) = {
#include "data_inc/l06/D_L06_00186EB0.inc"
};

Mission D_L06_00186F50[] DATA_SECTION(D_L06_00186F50) = {
#include "data_inc/l06/D_L06_00186F50.inc"
};

MapIcon D_L06_00187090[] DATA_SECTION(D_L06_00187090) = {
#include "data_inc/l06/D_L06_00187090.inc"
};

Mission D_L06_001871A8[] DATA_SECTION(D_L06_001871A8) = {
#include "data_inc/l06/D_L06_001871A8.inc"
};

MapIcon D_L06_001872C0[] DATA_SECTION(D_L06_001872C0) = {
#include "data_inc/l06/D_L06_001872C0.inc"
};

Mission D_L06_001873B0[] DATA_SECTION(D_L06_001873B0) = {
#include "data_inc/l06/D_L06_001873B0.inc"
};

MapIcon D_L06_001874C8[] DATA_SECTION(D_L06_001874C8) = {
#include "data_inc/l06/D_L06_001874C8.inc"
};

Mission D_L06_00187590[] DATA_SECTION(D_L06_00187590) = {
#include "data_inc/l06/D_L06_00187590.inc"
};

MapIcon D_L06_00187608[] DATA_SECTION(D_L06_00187608) = {
#include "data_inc/l06/D_L06_00187608.inc"
};

Mission D_L06_001876A8[] DATA_SECTION(D_L06_001876A8) = {
#include "data_inc/l06/D_L06_001876A8.inc"
};

u32 D_L06_001876F8[] DATA_SECTION(D_L06_001876F8) = {
#include "data_inc/l06/D_L06_001876F8.inc"
};

u16 D_L06_00190000 DATA_SECTION(D_L06_00190000) = 0;

u8 D_L06_00190002[3] DATA_SECTION(D_L06_00190002) = {0};

u8 D_L06_00190005 DATA_SECTION(D_L06_00190005) = 0;

u8 D_L06_00190006[7] DATA_SECTION(D_L06_00190006) = {0};

u8 D_L06_0019000D[6] DATA_SECTION(D_L06_0019000D) = {0};

u8 D_L06_00190013 DATA_SECTION(D_L06_00190013) = 0;

u8 D_L06_00190014[3] DATA_SECTION(D_L06_00190014) = {0};

u8 D_L06_00190017 DATA_SECTION(D_L06_00190017) = 0;

u8 D_L06_00190018 DATA_SECTION(D_L06_00190018) = 0;

u8 D_L06_00190019[8] DATA_SECTION(D_L06_00190019) = {0};

u8 D_L06_00190021[15] DATA_SECTION(D_L06_00190021) = {0};

u8 D_L06_00190030[9] DATA_SECTION(D_L06_00190030) = {0};

u8 D_L06_00190039[65479] DATA_SECTION(D_L06_00190039) = {0};

u16 D_L06_001A0000[3] DATA_SECTION(D_L06_001A0000) = {0};

u8 D_L06_001A0006[3] DATA_SECTION(D_L06_001A0006) = {0};

u8 D_L06_001A0009[8] DATA_SECTION(D_L06_001A0009) = {0};

u8 D_L06_001A0011 DATA_SECTION(D_L06_001A0011) = 0;

u16 D_L06_001A0012 DATA_SECTION(D_L06_001A0012) = 0;

u32 D_L06_001A0014 DATA_SECTION(D_L06_001A0014) = 0;

u16 D_L06_001A0018 DATA_SECTION(D_L06_001A0018) = 0;

u16 D_L06_001A001A DATA_SECTION(D_L06_001A001A) = 0;

u32 D_L06_001A001C[2] DATA_SECTION(D_L06_001A001C) = {0};

u8 D_L06_001A0024 DATA_SECTION(D_L06_001A0024) = 0;

u8 D_L06_001A0025[10] DATA_SECTION(D_L06_001A0025) = {0};

u8 D_L06_001A002F[49937] DATA_SECTION(D_L06_001A002F) = {0};

short *blarg_moby_groups[112] DATA_SECTION(D_L06_001AC340) = {0};

u32 blarg_active_mobies[3776] DATA_SECTION(D_L06_001AC500) = {0};

u16 D_L06_001B0000 DATA_SECTION(D_L06_001B0000) = 0;

u8 D_L06_001B0002[5] DATA_SECTION(D_L06_001B0002) = {0};

u8 D_L06_001B0007[4] DATA_SECTION(D_L06_001B0007) = {0};

u8 D_L06_001B000B[9] DATA_SECTION(D_L06_001B000B) = {0};

u8 D_L06_001B0014[5] DATA_SECTION(D_L06_001B0014) = {0};

u8 D_L06_001B0019 DATA_SECTION(D_L06_001B0019) = 0;

u8 D_L06_001B001A DATA_SECTION(D_L06_001B001A) = 0;

u8 D_L06_001B001B[2] DATA_SECTION(D_L06_001B001B) = {0};

u8 D_L06_001B001D[3] DATA_SECTION(D_L06_001B001D) = {0};

u16 D_L06_001B0020[3] DATA_SECTION(D_L06_001B0020) = {0};

u16 D_L06_001B0026[] DATA_SECTION(D_L06_001B0026) = {
#include "data_inc/l06/D_L06_001B0026.inc"
};

u32 blarg_paths[240] DATA_SECTION(D_L06_001B0FB0) = {0};

DialogStep D_L06_001B1370[] DATA_SECTION(D_L06_001B1370) = {
#include "data_inc/l06/D_L06_001B1370.inc"
};
DATA_ALIGNMENT(D_L06_001B1370, u32);

DialogStep D_L06_001B1400[] DATA_SECTION(D_L06_001B1400) = {
#include "data_inc/l06/D_L06_001B1400.inc"
};
DATA_ALIGNMENT(D_L06_001B1400, u32);

DialogStep D_L06_001B1490[] DATA_SECTION(D_L06_001B1490) = {
#include "data_inc/l06/D_L06_001B1490.inc"
};
DATA_ALIGNMENT(D_L06_001B1490, u32);

DialogStep D_L06_001B14E8[] DATA_SECTION(D_L06_001B14E8) = {
#include "data_inc/l06/D_L06_001B14E8.inc"
};
DATA_ALIGNMENT(D_L06_001B14E8, u32);

DialogStep D_L06_001B1540[] DATA_SECTION(D_L06_001B1540) = {
#include "data_inc/l06/D_L06_001B1540.inc"
};
DATA_ALIGNMENT(D_L06_001B1540, u32);

DialogStep D_L06_001B1598[] DATA_SECTION(D_L06_001B1598) = {
#include "data_inc/l06/D_L06_001B1598.inc"
};
DATA_ALIGNMENT(D_L06_001B1598, u32);

DialogStep D_L06_001B15F0[] DATA_SECTION(D_L06_001B15F0) = {
#include "data_inc/l06/D_L06_001B15F0.inc"
};

DialogStep D_L06_001B1660[] DATA_SECTION(D_L06_001B1660) = {
#include "data_inc/l06/D_L06_001B1660.inc"
};

DialogStep D_L06_001B16D0[] DATA_SECTION(D_L06_001B16D0) = {
#include "data_inc/l06/D_L06_001B16D0.inc"
};
DATA_ALIGNMENT(D_L06_001B16D0, u32);

DialogStep D_L06_001B1760[] DATA_SECTION(D_L06_001B1760) = {
#include "data_inc/l06/D_L06_001B1760.inc"
};

DialogStep D_L06_001B1808[] DATA_SECTION(D_L06_001B1808) = {
#include "data_inc/l06/D_L06_001B1808.inc"
};
DATA_ALIGNMENT(D_L06_001B1808, u32);

DialogStep D_L06_001B1898[] DATA_SECTION(D_L06_001B1898) = {
#include "data_inc/l06/D_L06_001B1898.inc"
};
DATA_ALIGNMENT(D_L06_001B1898, u32);

DialogStep D_L06_001B18F0[] DATA_SECTION(D_L06_001B18F0) = {
#include "data_inc/l06/D_L06_001B18F0.inc"
};

DialogStep D_L06_001B1960[] DATA_SECTION(D_L06_001B1960) = {
#include "data_inc/l06/D_L06_001B1960.inc"
};
DATA_ALIGNMENT(D_L06_001B1960, u32);

DialogStep D_L06_001B19F0[] DATA_SECTION(D_L06_001B19F0) = {
#include "data_inc/l06/D_L06_001B19F0.inc"
};
DATA_ALIGNMENT(D_L06_001B19F0, u32);

DialogStep D_L06_001B1A80[] DATA_SECTION(D_L06_001B1A80) = {
#include "data_inc/l06/D_L06_001B1A80.inc"
};
DATA_ALIGNMENT(D_L06_001B1A80, u32);

DialogStep D_L06_001B1AD8[] DATA_SECTION(D_L06_001B1AD8) = {
#include "data_inc/l06/D_L06_001B1AD8.inc"
};
DATA_ALIGNMENT(D_L06_001B1AD8, u32);

DialogStep D_L06_001B1B30[] DATA_SECTION(D_L06_001B1B30) = {
#include "data_inc/l06/D_L06_001B1B30.inc"
};
DATA_ALIGNMENT(D_L06_001B1B30, u32);

DialogStep D_L06_001B1B88[] DATA_SECTION(D_L06_001B1B88) = {
#include "data_inc/l06/D_L06_001B1B88.inc"
};
DATA_ALIGNMENT(D_L06_001B1B88, u32);

DialogStep D_L06_001B1BE0 DATA_SECTION(D_L06_001B1BE0) = {
#include "data_inc/l06/D_L06_001B1BE0.inc"
};
DATA_ALIGNMENT(D_L06_001B1BE0, u32);

DialogStep D_L06_001B1C00[] DATA_SECTION(D_L06_001B1C00) = {
#include "data_inc/l06/D_L06_001B1C00.inc"
};
DATA_ALIGNMENT(D_L06_001B1C00, u32);

DialogStep D_L06_001B1C90[] DATA_SECTION(D_L06_001B1C90) = {
#include "data_inc/l06/D_L06_001B1C90.inc"
};
DATA_ALIGNMENT(D_L06_001B1C90, u32);

DialogStep D_L06_001B1D20[] DATA_SECTION(D_L06_001B1D20) = {
#include "data_inc/l06/D_L06_001B1D20.inc"
};

DialogStep D_L06_001B1D58 DATA_SECTION(D_L06_001B1D58) = {
#include "data_inc/l06/D_L06_001B1D58.inc"
};
DATA_ALIGNMENT(D_L06_001B1D58, u32);

DialogStep D_L06_001B1D78[] DATA_SECTION(D_L06_001B1D78) = {
#include "data_inc/l06/D_L06_001B1D78.inc"
};
DATA_ALIGNMENT(D_L06_001B1D78, u32);

DialogStep D_L06_001B1E08[] DATA_SECTION(D_L06_001B1E08) = {
#include "data_inc/l06/D_L06_001B1E08.inc"
};
DATA_ALIGNMENT(D_L06_001B1E08, u32);

DialogStep D_L06_001B1E60[] DATA_SECTION(D_L06_001B1E60) = {
#include "data_inc/l06/D_L06_001B1E60.inc"
};
DATA_ALIGNMENT(D_L06_001B1E60, u32);

DialogStep D_L06_001B1EB8[] DATA_SECTION(D_L06_001B1EB8) = {
#include "data_inc/l06/D_L06_001B1EB8.inc"
};
DATA_ALIGNMENT(D_L06_001B1EB8, u32);

DialogStep D_L06_001B1F10[] DATA_SECTION(D_L06_001B1F10) = {
#include "data_inc/l06/D_L06_001B1F10.inc"
};
DATA_ALIGNMENT(D_L06_001B1F10, u32);

DialogStep D_L06_001B1F68[] DATA_SECTION(D_L06_001B1F68) = {
#include "data_inc/l06/D_L06_001B1F68.inc"
};
DATA_ALIGNMENT(D_L06_001B1F68, u32);

DialogStep D_L06_001B1FC0[] DATA_SECTION(D_L06_001B1FC0) = {
#include "data_inc/l06/D_L06_001B1FC0.inc"
};
DATA_ALIGNMENT(D_L06_001B1FC0, u32);

DialogStep D_L06_001B2018[] DATA_SECTION(D_L06_001B2018) = {
#include "data_inc/l06/D_L06_001B2018.inc"
};
DATA_ALIGNMENT(D_L06_001B2018, u32);

DialogStep D_L06_001B2070[] DATA_SECTION(D_L06_001B2070) = {
#include "data_inc/l06/D_L06_001B2070.inc"
};
DATA_ALIGNMENT(D_L06_001B2070, u32);

DialogStep D_L06_001B20C8[] DATA_SECTION(D_L06_001B20C8) = {
#include "data_inc/l06/D_L06_001B20C8.inc"
};
DATA_ALIGNMENT(D_L06_001B20C8, u32);

u32 D_L06_001B2120[] DATA_SECTION(D_L06_001B2120) = {
#include "data_inc/l06/D_L06_001B2120.inc"
};

u32 D_L06_001B2EF8[] DATA_SECTION(D_L06_001B2EF8) = {
#include "data_inc/l06/D_L06_001B2EF8.inc"
};

MenuTextItem D_L06_001B2F78[] DATA_SECTION(D_L06_001B2F78) = {
#include "data_inc/l06/D_L06_001B2F78.inc"
};
DATA_ALIGNMENT(D_L06_001B2F78, u32);

MenuListScreen D_L06_001B2FA0 DATA_SECTION(D_L06_001B2FA0) = {
#include "data_inc/l06/D_L06_001B2FA0.inc"
};

char D_L06_001B2FF0[24] DATA_SECTION(D_L06_001B2FF0) =
#include "data_inc/l06/D_L06_001B2FF0.inc"
    ;

MenuTextItem D_L06_001B3008[] DATA_SECTION(D_L06_001B3008) = {
#include "data_inc/l06/D_L06_001B3008.inc"
};

MenuListScreen D_L06_001B3038 DATA_SECTION(D_L06_001B3038) = {
#include "data_inc/l06/D_L06_001B3038.inc"
};

MenuPage D_L06_001B3088 DATA_SECTION(D_L06_001B3088) = {
#include "data_inc/l06/D_L06_001B3088.inc"
};

MenuTextItem D_L06_001B3110[] DATA_SECTION(D_L06_001B3110) = {
#include "data_inc/l06/D_L06_001B3110.inc"
};

MenuTextItem D_L06_001B3128[] DATA_SECTION(D_L06_001B3128) = {
#include "data_inc/l06/D_L06_001B3128.inc"
};

MenuTextItem D_L06_001B3140[] DATA_SECTION(D_L06_001B3140) = {
#include "data_inc/l06/D_L06_001B3140.inc"
};

MenuTextItem D_L06_001B3158[] DATA_SECTION(D_L06_001B3158) = {
#include "data_inc/l06/D_L06_001B3158.inc"
};

MenuTextItem D_L06_001B3170[] DATA_SECTION(D_L06_001B3170) = {
#include "data_inc/l06/D_L06_001B3170.inc"
};

MenuTextItem D_L06_001B3188[] DATA_SECTION(D_L06_001B3188) = {
#include "data_inc/l06/D_L06_001B3188.inc"
};

MenuTextItem D_L06_001B31A0[] DATA_SECTION(D_L06_001B31A0) = {
#include "data_inc/l06/D_L06_001B31A0.inc"
};

MenuListScreen D_L06_001B31B8 DATA_SECTION(D_L06_001B31B8) = {
#include "data_inc/l06/D_L06_001B31B8.inc"
};

MenuListScreen D_L06_001B3208 DATA_SECTION(D_L06_001B3208) = {
#include "data_inc/l06/D_L06_001B3208.inc"
};

MenuListScreen D_L06_001B3258 DATA_SECTION(D_L06_001B3258) = {
#include "data_inc/l06/D_L06_001B3258.inc"
};

MenuListScreen D_L06_001B32A8 DATA_SECTION(D_L06_001B32A8) = {
#include "data_inc/l06/D_L06_001B32A8.inc"
};

MenuListScreen D_L06_001B32F8 DATA_SECTION(D_L06_001B32F8) = {
#include "data_inc/l06/D_L06_001B32F8.inc"
};

MenuListScreen D_L06_001B3348 DATA_SECTION(D_L06_001B3348) = {
#include "data_inc/l06/D_L06_001B3348.inc"
};

MenuListScreen D_L06_001B3398 DATA_SECTION(D_L06_001B3398) = {
#include "data_inc/l06/D_L06_001B3398.inc"
};

MenuPage D_L06_001B33E8 DATA_SECTION(D_L06_001B33E8) = {
#include "data_inc/l06/D_L06_001B33E8.inc"
};

MenuLabelScreen D_L06_001B3470 DATA_SECTION(D_L06_001B3470) = {
#include "data_inc/l06/D_L06_001B3470.inc"
};

MenuLabelScreen D_L06_001B34C8 DATA_SECTION(D_L06_001B34C8) = {
#include "data_inc/l06/D_L06_001B34C8.inc"
};

MenuLabelScreen D_L06_001B3520 DATA_SECTION(D_L06_001B3520) = {
#include "data_inc/l06/D_L06_001B3520.inc"
};

MenuLabelScreen D_L06_001B3578 DATA_SECTION(D_L06_001B3578) = {
#include "data_inc/l06/D_L06_001B3578.inc"
};

MenuLabelScreen D_L06_001B35D0 DATA_SECTION(D_L06_001B35D0) = {
#include "data_inc/l06/D_L06_001B35D0.inc"
};

MenuLabelScreen D_L06_001B3628 DATA_SECTION(D_L06_001B3628) = {
#include "data_inc/l06/D_L06_001B3628.inc"
};

u32 D_L06_001B3680[] DATA_SECTION(D_L06_001B3680) = {
#include "data_inc/l06/D_L06_001B3680.inc"
};

u32 D_L06_001B36E8[] DATA_SECTION(D_L06_001B36E8) = {
#include "data_inc/l06/D_L06_001B36E8.inc"
};

u32 D_L06_001B3750[] DATA_SECTION(D_L06_001B3750) = {
#include "data_inc/l06/D_L06_001B3750.inc"
};

u32 D_L06_001B37B8[] DATA_SECTION(D_L06_001B37B8) = {
#include "data_inc/l06/D_L06_001B37B8.inc"
};

MenuGridCell D_L06_001B3820[] DATA_SECTION(D_L06_001B3820) = {
#include "data_inc/l06/D_L06_001B3820.inc"
};
DATA_ALIGNMENT(D_L06_001B3820, u32);

MenuGridCell D_L06_001B3860[] DATA_SECTION(D_L06_001B3860) = {
#include "data_inc/l06/D_L06_001B3860.inc"
};
DATA_ALIGNMENT(D_L06_001B3860, u16);

MenuGridCell D_L06_001B3880[] DATA_SECTION(D_L06_001B3880) = {
#include "data_inc/l06/D_L06_001B3880.inc"
};
DATA_ALIGNMENT(D_L06_001B3880, u16);

MenuGridCell D_L06_001B38A0[] DATA_SECTION(D_L06_001B38A0) = {
#include "data_inc/l06/D_L06_001B38A0.inc"
};
DATA_ALIGNMENT(D_L06_001B38A0, u32);

MenuPage D_L06_001B38B8 DATA_SECTION(D_L06_001B38B8) = {
#include "data_inc/l06/D_L06_001B38B8.inc"
};

MenuLabelScreen D_L06_001B3940 DATA_SECTION(D_L06_001B3940) = {
#include "data_inc/l06/D_L06_001B3940.inc"
};

u32 D_L06_001B3998[] DATA_SECTION(D_L06_001B3998) = {
#include "data_inc/l06/D_L06_001B3998.inc"
};

u32 D_L06_001B3A58[] DATA_SECTION(D_L06_001B3A58) = {
#include "data_inc/l06/D_L06_001B3A58.inc"
};

u32 D_L06_001B3B80[] DATA_SECTION(D_L06_001B3B80) = {
#include "data_inc/l06/D_L06_001B3B80.inc"
};

u32 D_L06_001B3C40[] DATA_SECTION(D_L06_001B3C40) = {
#include "data_inc/l06/D_L06_001B3C40.inc"
};

MenuTextItem D_L06_001B3CA8[] DATA_SECTION(D_L06_001B3CA8) = {
#include "data_inc/l06/D_L06_001B3CA8.inc"
};
DATA_ALIGNMENT(D_L06_001B3CA8, u32);

MenuListScreen D_L06_001B3CD0 DATA_SECTION(D_L06_001B3CD0) = {
#include "data_inc/l06/D_L06_001B3CD0.inc"
};

MenuGridCell D_L06_001B3D20[] DATA_SECTION(D_L06_001B3D20) = {
#include "data_inc/l06/D_L06_001B3D20.inc"
};
DATA_ALIGNMENT(D_L06_001B3D20, u16);

MenuPage D_L06_001B3DB8 DATA_SECTION(D_L06_001B3DB8) = {
#include "data_inc/l06/D_L06_001B3DB8.inc"
};

MenuLabelScreen D_L06_001B3E40 DATA_SECTION(D_L06_001B3E40) = {
#include "data_inc/l06/D_L06_001B3E40.inc"
};

u32 D_L06_001B3E98[] DATA_SECTION(D_L06_001B3E98) = {
#include "data_inc/l06/D_L06_001B3E98.inc"
};

u32 D_L06_001B3F00[] DATA_SECTION(D_L06_001B3F00) = {
#include "data_inc/l06/D_L06_001B3F00.inc"
};

u32 D_L06_001B3F68[] DATA_SECTION(D_L06_001B3F68) = {
#include "data_inc/l06/D_L06_001B3F68.inc"
};

MenuPage D_L06_001B4018 DATA_SECTION(D_L06_001B4018) = {
#include "data_inc/l06/D_L06_001B4018.inc"
};

MenuLabelScreen D_L06_001B40A0 DATA_SECTION(D_L06_001B40A0) = {
#include "data_inc/l06/D_L06_001B40A0.inc"
};

MenuLabelScreen D_L06_001B40F8 DATA_SECTION(D_L06_001B40F8) = {
#include "data_inc/l06/D_L06_001B40F8.inc"
};

u32 D_L06_001B4150[] DATA_SECTION(D_L06_001B4150) = {
#include "data_inc/l06/D_L06_001B4150.inc"
};

u32 D_L06_001B41B8[] DATA_SECTION(D_L06_001B41B8) = {
#include "data_inc/l06/D_L06_001B41B8.inc"
};

u32 D_L06_001B4220[] DATA_SECTION(D_L06_001B4220) = {
#include "data_inc/l06/D_L06_001B4220.inc"
};

MenuStreamScreen D_L06_001B4300 DATA_SECTION(D_L06_001B4300) = {
#include "data_inc/l06/D_L06_001B4300.inc"
};

MenuLabelScreen D_L06_001B4368 DATA_SECTION(D_L06_001B4368) = {
#include "data_inc/l06/D_L06_001B4368.inc"
};

u32 D_L06_001B43C0[] DATA_SECTION(D_L06_001B43C0) = {
#include "data_inc/l06/D_L06_001B43C0.inc"
};

MenuLabelScreen D_L06_001B4440 DATA_SECTION(D_L06_001B4440) = {
#include "data_inc/l06/D_L06_001B4440.inc"
};

MenuPage D_L06_001B4498 DATA_SECTION(D_L06_001B4498) = {
#include "data_inc/l06/D_L06_001B4498.inc"
};

MenuStreamScreen D_L06_001B4520 DATA_SECTION(D_L06_001B4520) = {
#include "data_inc/l06/D_L06_001B4520.inc"
};

MenuLabelScreen D_L06_001B4588 DATA_SECTION(D_L06_001B4588) = {
#include "data_inc/l06/D_L06_001B4588.inc"
};

MenuTextItem D_L06_001B45E0[] DATA_SECTION(D_L06_001B45E0) = {
#include "data_inc/l06/D_L06_001B45E0.inc"
};

u32 D_L06_001B4628[] DATA_SECTION(D_L06_001B4628) = {
#include "data_inc/l06/D_L06_001B4628.inc"
};

MenuLabelScreen D_L06_001B4640 DATA_SECTION(D_L06_001B4640) = {
#include "data_inc/l06/D_L06_001B4640.inc"
};

MenuListScreen D_L06_001B4698 DATA_SECTION(D_L06_001B4698) = {
#include "data_inc/l06/D_L06_001B4698.inc"
};

MenuTextItem D_L06_001B46E8[] DATA_SECTION(D_L06_001B46E8) = {
#include "data_inc/l06/D_L06_001B46E8.inc"
};
DATA_ALIGNMENT(D_L06_001B46E8, u32);

MenuListScreen D_L06_001B4710 DATA_SECTION(D_L06_001B4710) = {
#include "data_inc/l06/D_L06_001B4710.inc"
};

MenuPage D_L06_001B4760 DATA_SECTION(D_L06_001B4760) = {
#include "data_inc/l06/D_L06_001B4760.inc"
};

MenuLabelScreen D_L06_001B47E8 DATA_SECTION(D_L06_001B47E8) = {
#include "data_inc/l06/D_L06_001B47E8.inc"
};

MenuTextItem D_L06_001B4840[] DATA_SECTION(D_L06_001B4840) = {
#include "data_inc/l06/D_L06_001B4840.inc"
};
DATA_ALIGNMENT(D_L06_001B4840, u32);

MenuListScreen D_L06_001B4F58 DATA_SECTION(D_L06_001B4F58) = {
#include "data_inc/l06/D_L06_001B4F58.inc"
};

MenuLabelScreen D_L06_001B4FA8 DATA_SECTION(D_L06_001B4FA8) = {
#include "data_inc/l06/D_L06_001B4FA8.inc"
};

MenuPage D_L06_001B5000 DATA_SECTION(D_L06_001B5000) = {
#include "data_inc/l06/D_L06_001B5000.inc"
};

MenuLabelScreen D_L06_001B5088 DATA_SECTION(D_L06_001B5088) = {
#include "data_inc/l06/D_L06_001B5088.inc"
};

u32 D_L06_001B50E0[] DATA_SECTION(D_L06_001B50E0) = {
#include "data_inc/l06/D_L06_001B50E0.inc"
};

MenuPage D_L06_001B5148 DATA_SECTION(D_L06_001B5148) = {
#include "data_inc/l06/D_L06_001B5148.inc"
};

MenuLabelScreen D_L06_001B51D0 DATA_SECTION(D_L06_001B51D0) = {
#include "data_inc/l06/D_L06_001B51D0.inc"
};

u32 D_L06_001B5228[] DATA_SECTION(D_L06_001B5228) = {
#include "data_inc/l06/D_L06_001B5228.inc"
};

MenuListScreen D_L06_001B5340 DATA_SECTION(D_L06_001B5340) = {
#include "data_inc/l06/D_L06_001B5340.inc"
};

MenuStreamScreen D_L06_001B5390 DATA_SECTION(D_L06_001B5390) = {
#include "data_inc/l06/D_L06_001B5390.inc"
};

MenuLabelScreen D_L06_001B53F8 DATA_SECTION(D_L06_001B53F8) = {
#include "data_inc/l06/D_L06_001B53F8.inc"
};

MenuPage D_L06_001B5450 DATA_SECTION(D_L06_001B5450) = {
#include "data_inc/l06/D_L06_001B5450.inc"
};

MenuLabelScreen D_L06_001B54D8 DATA_SECTION(D_L06_001B54D8) = {
#include "data_inc/l06/D_L06_001B54D8.inc"
};

MenuStreamScreen D_L06_001B5530 DATA_SECTION(D_L06_001B5530) = {
#include "data_inc/l06/D_L06_001B5530.inc"
};

MenuTextItem D_L06_001B5598[] DATA_SECTION(D_L06_001B5598) = {
#include "data_inc/l06/D_L06_001B5598.inc"
};

MenuListScreen D_L06_001B55F8 DATA_SECTION(D_L06_001B55F8) = {
#include "data_inc/l06/D_L06_001B55F8.inc"
};

u32 D_L06_001B5648[] DATA_SECTION(D_L06_001B5648) = {
#include "data_inc/l06/D_L06_001B5648.inc"
};

MenuLabelScreen D_L06_001B5668 DATA_SECTION(D_L06_001B5668) = {
#include "data_inc/l06/D_L06_001B5668.inc"
};

MenuPage D_L06_001B56C0 DATA_SECTION(D_L06_001B56C0) = {
#include "data_inc/l06/D_L06_001B56C0.inc"
};

MenuLabelScreen D_L06_001B5748 DATA_SECTION(D_L06_001B5748) = {
#include "data_inc/l06/D_L06_001B5748.inc"
};

u32 D_L06_001B57A0[] DATA_SECTION(D_L06_001B57A0) = {
#include "data_inc/l06/D_L06_001B57A0.inc"
};

u32 D_L06_001B57E0[] DATA_SECTION(D_L06_001B57E0) = {
#include "data_inc/l06/D_L06_001B57E0.inc"
};

MenuPage D_L06_001B5820 DATA_SECTION(D_L06_001B5820) = {
#include "data_inc/l06/D_L06_001B5820.inc"
};

MenuLabelScreen D_L06_001B58A8 DATA_SECTION(D_L06_001B58A8) = {
#include "data_inc/l06/D_L06_001B58A8.inc"
};

u32 D_L06_001B5900[] DATA_SECTION(D_L06_001B5900) = {
#include "data_inc/l06/D_L06_001B5900.inc"
};

MenuStreamScreen D_L06_001B5968 DATA_SECTION(D_L06_001B5968) = {
#include "data_inc/l06/D_L06_001B5968.inc"
};

MenuLabelScreen D_L06_001B59D0 DATA_SECTION(D_L06_001B59D0) = {
#include "data_inc/l06/D_L06_001B59D0.inc"
};

u32 D_L06_001B5A28[] DATA_SECTION(D_L06_001B5A28) = {
#include "data_inc/l06/D_L06_001B5A28.inc"
};

u32 D_L06_001B5AE8[] DATA_SECTION(D_L06_001B5AE8) = {
#include "data_inc/l06/D_L06_001B5AE8.inc"
};

MenuPage D_L06_001B5BA8 DATA_SECTION(D_L06_001B5BA8) = {
#include "data_inc/l06/D_L06_001B5BA8.inc"
};

MenuLabelScreen D_L06_001B5C30 DATA_SECTION(D_L06_001B5C30) = {
#include "data_inc/l06/D_L06_001B5C30.inc"
};

u32 D_L06_001B5C88[] DATA_SECTION(D_L06_001B5C88) = {
#include "data_inc/l06/D_L06_001B5C88.inc"
};

MenuStreamScreen D_L06_001B5CF0 DATA_SECTION(D_L06_001B5CF0) = {
#include "data_inc/l06/D_L06_001B5CF0.inc"
};

MenuLabelScreen D_L06_001B5D58 DATA_SECTION(D_L06_001B5D58) = {
#include "data_inc/l06/D_L06_001B5D58.inc"
};

MenuLabelScreen D_L06_001B5DB0 DATA_SECTION(D_L06_001B5DB0) = {
#include "data_inc/l06/D_L06_001B5DB0.inc"
};

MenuPage D_L06_001B5E08 DATA_SECTION(D_L06_001B5E08) = {
#include "data_inc/l06/D_L06_001B5E08.inc"
};

MenuLabelScreen D_L06_001B5E90 DATA_SECTION(D_L06_001B5E90) = {
#include "data_inc/l06/D_L06_001B5E90.inc"
};

MenuTextItem D_L06_001B5EE8[] DATA_SECTION(D_L06_001B5EE8) = {
#include "data_inc/l06/D_L06_001B5EE8.inc"
};
DATA_ALIGNMENT(D_L06_001B5EE8, u32);

u32 D_L06_001B5F10[] DATA_SECTION(D_L06_001B5F10) = {
#include "data_inc/l06/D_L06_001B5F10.inc"
};

MenuLabelScreen D_L06_001B5FD8 DATA_SECTION(D_L06_001B5FD8) = {
#include "data_inc/l06/D_L06_001B5FD8.inc"
};

u32 D_L06_001B6030[] DATA_SECTION(D_L06_001B6030) = {
#include "data_inc/l06/D_L06_001B6030.inc"
};

u32 D_L06_001B6058[] DATA_SECTION(D_L06_001B6058) = {
#include "data_inc/l06/D_L06_001B6058.inc"
};

MenuPage D_L06_001B6098 DATA_SECTION(D_L06_001B6098) = {
#include "data_inc/l06/D_L06_001B6098.inc"
};

MenuLabelScreen D_L06_001B6120 DATA_SECTION(D_L06_001B6120) = {
#include "data_inc/l06/D_L06_001B6120.inc"
};

u32 D_L06_001B6178[] DATA_SECTION(D_L06_001B6178) = {
#include "data_inc/l06/D_L06_001B6178.inc"
};

MenuPage D_L06_001B61C8 DATA_SECTION(D_L06_001B61C8) = {
#include "data_inc/l06/D_L06_001B61C8.inc"
};

u32 D_L06_001B6250[] DATA_SECTION(D_L06_001B6250) = {
#include "data_inc/l06/D_L06_001B6250.inc"
};

MenuLabelScreen D_L06_001B62D8 DATA_SECTION(D_L06_001B62D8) = {
#include "data_inc/l06/D_L06_001B62D8.inc"
};

MenuLabelScreen D_L06_001B6330 DATA_SECTION(D_L06_001B6330) = {
#include "data_inc/l06/D_L06_001B6330.inc"
};

u32 D_L06_001B6388[] DATA_SECTION(D_L06_001B6388) = {
#include "data_inc/l06/D_L06_001B6388.inc"
};

u32 D_L06_001B63E0[] DATA_SECTION(D_L06_001B63E0) = {
#include "data_inc/l06/D_L06_001B63E0.inc"
};

u32 D_L06_001B6430[] DATA_SECTION(D_L06_001B6430) = {
#include "data_inc/l06/D_L06_001B6430.inc"
};

MenuTextItem D_L06_001B6480[] DATA_SECTION(D_L06_001B6480) = {
#include "data_inc/l06/D_L06_001B6480.inc"
};
DATA_ALIGNMENT(D_L06_001B6480, u32);

MenuListScreen D_L06_001B64A8 DATA_SECTION(D_L06_001B64A8) = {
#include "data_inc/l06/D_L06_001B64A8.inc"
};

MenuStreamScreen D_L06_001B64F8 DATA_SECTION(D_L06_001B64F8) = {
#include "data_inc/l06/D_L06_001B64F8.inc"
};

MenuPage D_L06_001B6560 DATA_SECTION(D_L06_001B6560) = {
#include "data_inc/l06/D_L06_001B6560.inc"
};

MenuLabelScreen D_L06_001B65E8 DATA_SECTION(D_L06_001B65E8) = {
#include "data_inc/l06/D_L06_001B65E8.inc"
};

u32 D_L06_001B6640[] DATA_SECTION(D_L06_001B6640) = {
#include "data_inc/l06/D_L06_001B6640.inc"
};

u32 D_L06_001B66A0[] DATA_SECTION(D_L06_001B66A0) = {
#include "data_inc/l06/D_L06_001B66A0.inc"
};

MenuPage D_L06_001B66E0 DATA_SECTION(D_L06_001B66E0) = {
#include "data_inc/l06/D_L06_001B66E0.inc"
};

u32 D_L06_001B6768[] DATA_SECTION(D_L06_001B6768) = {
#include "data_inc/l06/D_L06_001B6768.inc"
};

MenuPage D_L06_001B67B8 DATA_SECTION(D_L06_001B67B8) = {
#include "data_inc/l06/D_L06_001B67B8.inc"
};

MenuLabelScreen D_L06_001B6840 DATA_SECTION(D_L06_001B6840) = {
#include "data_inc/l06/D_L06_001B6840.inc"
};

MenuStreamScreen D_L06_001B6898 DATA_SECTION(D_L06_001B6898) = {
#include "data_inc/l06/D_L06_001B6898.inc"
};

u32 D_L06_001B6900[] DATA_SECTION(D_L06_001B6900) = {
#include "data_inc/l06/D_L06_001B6900.inc"
};

u32 D_L06_001B6960[] DATA_SECTION(D_L06_001B6960) = {
#include "data_inc/l06/D_L06_001B6960.inc"
};

u32 D_L06_001B69C8[] DATA_SECTION(D_L06_001B69C8) = {
#include "data_inc/l06/D_L06_001B69C8.inc"
};

u32 D_L06_001B6A88[] DATA_SECTION(D_L06_001B6A88) = {
#include "data_inc/l06/D_L06_001B6A88.inc"
};

MenuLabelScreen D_L06_001B6AB0 DATA_SECTION(D_L06_001B6AB0) = {
#include "data_inc/l06/D_L06_001B6AB0.inc"
};

u32 D_L06_001B6B08[] DATA_SECTION(D_L06_001B6B08) = {
#include "data_inc/l06/D_L06_001B6B08.inc"
};

MenuLabelScreen D_L06_001B6B30 DATA_SECTION(D_L06_001B6B30) = {
#include "data_inc/l06/D_L06_001B6B30.inc"
};

MenuPage D_L06_001B6B88 DATA_SECTION(D_L06_001B6B88) = {
#include "data_inc/l06/D_L06_001B6B88.inc"
};

MenuStreamScreen D_L06_001B6C10 DATA_SECTION(D_L06_001B6C10) = {
#include "data_inc/l06/D_L06_001B6C10.inc"
};

u32 D_L06_001B6C78[] DATA_SECTION(D_L06_001B6C78) = {
#include "data_inc/l06/D_L06_001B6C78.inc"
};

u32 D_L06_001B6DB8[] DATA_SECTION(D_L06_001B6DB8) = {
#include "data_inc/l06/D_L06_001B6DB8.inc"
};

u32 D_L06_001B6E60[] DATA_SECTION(D_L06_001B6E60) = {
#include "data_inc/l06/D_L06_001B6E60.inc"
};

u32 D_L06_001B6E90[] DATA_SECTION(D_L06_001B6E90) = {
#include "data_inc/l06/D_L06_001B6E90.inc"
};

MenuListScreen D_L06_001B6F80 DATA_SECTION(D_L06_001B6F80) = {
#include "data_inc/l06/D_L06_001B6F80.inc"
};

u32 D_L06_001B6FD0[] DATA_SECTION(D_L06_001B6FD0) = {
#include "data_inc/l06/D_L06_001B6FD0.inc"
};

u32 D_L06_001B7050[] DATA_SECTION(D_L06_001B7050) = {
#include "data_inc/l06/D_L06_001B7050.inc"
};

u32 D_L06_001B70B8[] DATA_SECTION(D_L06_001B70B8) = {
#include "data_inc/l06/D_L06_001B70B8.inc"
};

u32 D_L06_001B7200[] DATA_SECTION(D_L06_001B7200) = {
#include "data_inc/l06/D_L06_001B7200.inc"
};

u32 D_L06_001B7250[] DATA_SECTION(D_L06_001B7250) = {
#include "data_inc/l06/D_L06_001B7250.inc"
};

MenuTextItem D_L06_001B72A8[] DATA_SECTION(D_L06_001B72A8) = {
#include "data_inc/l06/D_L06_001B72A8.inc"
};
DATA_ALIGNMENT(D_L06_001B72A8, u32);

MenuListScreen D_L06_001B72D0 DATA_SECTION(D_L06_001B72D0) = {
#include "data_inc/l06/D_L06_001B72D0.inc"
};

MenuPage D_L06_001B7320 DATA_SECTION(D_L06_001B7320) = {
#include "data_inc/l06/D_L06_001B7320.inc"
};

MenuLabelScreen D_L06_001B73A8 DATA_SECTION(D_L06_001B73A8) = {
#include "data_inc/l06/D_L06_001B73A8.inc"
};

MenuTextItem D_L06_001B7400[] DATA_SECTION(D_L06_001B7400) = {
#include "data_inc/l06/D_L06_001B7400.inc"
};

int D_L06_001B7478[] DATA_SECTION(D_L06_001B7478) = {
#include "data_inc/l06/D_L06_001B7478.inc"
};

MenuLabelScreen D_L06_001B74A0 DATA_SECTION(D_L06_001B74A0) = {
#include "data_inc/l06/D_L06_001B74A0.inc"
};

MenuListScreen D_L06_001B74F8 DATA_SECTION(D_L06_001B74F8) = {
#include "data_inc/l06/D_L06_001B74F8.inc"
};

u32 D_L06_001B7548[] DATA_SECTION(D_L06_001B7548) = {
#include "data_inc/l06/D_L06_001B7548.inc"
};

MenuLabelScreen D_L06_001B76C0 DATA_SECTION(D_L06_001B76C0) = {
#include "data_inc/l06/D_L06_001B76C0.inc"
};

u32 D_L06_001B7718[] DATA_SECTION(D_L06_001B7718) = {
#include "data_inc/l06/D_L06_001B7718.inc"
};

MenuStreamScreen D_L06_001B7770 DATA_SECTION(D_L06_001B7770) = {
#include "data_inc/l06/D_L06_001B7770.inc"
};

MenuStreamScreen D_L06_001B77D8 DATA_SECTION(D_L06_001B77D8) = {
#include "data_inc/l06/D_L06_001B77D8.inc"
};

MenuPage D_L06_001B7840 DATA_SECTION(D_L06_001B7840) = {
#include "data_inc/l06/D_L06_001B7840.inc"
};

MenuLabelScreen D_L06_001B78C8 DATA_SECTION(D_L06_001B78C8) = {
#include "data_inc/l06/D_L06_001B78C8.inc"
};

u32 D_L06_001B7920[] DATA_SECTION(D_L06_001B7920) = {
#include "data_inc/l06/D_L06_001B7920.inc"
};

MenuStreamScreen D_L06_001B7978 DATA_SECTION(D_L06_001B7978) = {
#include "data_inc/l06/D_L06_001B7978.inc"
};

MenuTextItem D_L06_001B79E0[] DATA_SECTION(D_L06_001B79E0) = {
#include "data_inc/l06/D_L06_001B79E0.inc"
};
DATA_ALIGNMENT(D_L06_001B79E0, u32);

u32 D_L06_001B7B58[] DATA_SECTION(D_L06_001B7B58) = {
#include "data_inc/l06/D_L06_001B7B58.inc"
};

MenuLabelScreen D_L06_001B7C48 DATA_SECTION(D_L06_001B7C48) = {
#include "data_inc/l06/D_L06_001B7C48.inc"
};

MenuListScreen D_L06_001B7CA0 DATA_SECTION(D_L06_001B7CA0) = {
#include "data_inc/l06/D_L06_001B7CA0.inc"
};

MenuPage D_L06_001B7CF0 DATA_SECTION(D_L06_001B7CF0) = {
#include "data_inc/l06/D_L06_001B7CF0.inc"
};

u32 D_L06_001B7D78[] DATA_SECTION(D_L06_001B7D78) = {
#include "data_inc/l06/D_L06_001B7D78.inc"
};

MenuTextItem D_L06_001B7E38[] DATA_SECTION(D_L06_001B7E38) = {
#include "data_inc/l06/D_L06_001B7E38.inc"
};
DATA_ALIGNMENT(D_L06_001B7E38, u32);

u32 D_L06_001B7E60[] DATA_SECTION(D_L06_001B7E60) = {
#include "data_inc/l06/D_L06_001B7E60.inc"
};

u32 D_L06_001B7F60[] DATA_SECTION(D_L06_001B7F60) = {
#include "data_inc/l06/D_L06_001B7F60.inc"
};

u32 D_L06_001B7FB8[] DATA_SECTION(D_L06_001B7FB8) = {
#include "data_inc/l06/D_L06_001B7FB8.inc"
};

u32 D_L06_001B8040[] DATA_SECTION(D_L06_001B8040) = {
#include "data_inc/l06/D_L06_001B8040.inc"
};

u32 D_L06_001B8098[] DATA_SECTION(D_L06_001B8098) = {
#include "data_inc/l06/D_L06_001B8098.inc"
};

int D_L06_001B80EC DATA_SECTION(D_L06_001B80EC) = {0};

MenuStreamScreen D_L06_001B80F0 DATA_SECTION(D_L06_001B80F0) = {
#include "data_inc/l06/D_L06_001B80F0.inc"
};

u32 D_L06_001B8158[] DATA_SECTION(D_L06_001B8158) = {
#include "data_inc/l06/D_L06_001B8158.inc"
};

MenuStreamScreen D_L06_001B81E0 DATA_SECTION(D_L06_001B81E0) = {
#include "data_inc/l06/D_L06_001B81E0.inc"
};

MenuLabelScreen D_L06_001B8248 DATA_SECTION(D_L06_001B8248) = {
#include "data_inc/l06/D_L06_001B8248.inc"
};

MenuTextItem D_L06_001B82A0[] DATA_SECTION(D_L06_001B82A0) = {
#include "data_inc/l06/D_L06_001B82A0.inc"
};

MenuListScreen D_L06_001B82D0 DATA_SECTION(D_L06_001B82D0) = {
#include "data_inc/l06/D_L06_001B82D0.inc"
};

u32 D_L06_001B8320[] DATA_SECTION(D_L06_001B8320) = {
#include "data_inc/l06/D_L06_001B8320.inc"
};

MenuLabelScreen D_L06_001B8398 DATA_SECTION(D_L06_001B8398) = {
#include "data_inc/l06/D_L06_001B8398.inc"
};

MenuPage D_L06_001B83F0 DATA_SECTION(D_L06_001B83F0) = {
#include "data_inc/l06/D_L06_001B83F0.inc"
};

MenuLabelScreen D_L06_001B8478 DATA_SECTION(D_L06_001B8478) = {
#include "data_inc/l06/D_L06_001B8478.inc"
};

MenuTextItem D_L06_001B84D0[] DATA_SECTION(D_L06_001B84D0) = {
#include "data_inc/l06/D_L06_001B84D0.inc"
};

MenuListScreen D_L06_001B8500 DATA_SECTION(D_L06_001B8500) = {
#include "data_inc/l06/D_L06_001B8500.inc"
};

MenuStreamScreen D_L06_001B8550 DATA_SECTION(D_L06_001B8550) = {
#include "data_inc/l06/D_L06_001B8550.inc"
};

MenuTextItem D_L06_001B85B8[] DATA_SECTION(D_L06_001B85B8) = {
#include "data_inc/l06/D_L06_001B85B8.inc"
};
DATA_ALIGNMENT(D_L06_001B85B8, u32);

MenuListScreen D_L06_001B85E0 DATA_SECTION(D_L06_001B85E0) = {
#include "data_inc/l06/D_L06_001B85E0.inc"
};

MenuPage D_L06_001B8630 DATA_SECTION(D_L06_001B8630) = {
#include "data_inc/l06/D_L06_001B8630.inc"
};

MenuLabelScreen D_L06_001B86B8 DATA_SECTION(D_L06_001B86B8) = {
#include "data_inc/l06/D_L06_001B86B8.inc"
};

MenuOption D_L06_001B8710[13] DATA_SECTION(D_L06_001B8710) = {0};
DATA_ALIGNMENT(D_L06_001B8710, u32);

u32 D_L06_001B8818[] DATA_SECTION(D_L06_001B8818) = {
#include "data_inc/l06/D_L06_001B8818.inc"
};

MenuTextItem D_L06_001B8858[] DATA_SECTION(D_L06_001B8858) = {
#include "data_inc/l06/D_L06_001B8858.inc"
};
DATA_ALIGNMENT(D_L06_001B8858, u32);

MenuListScreen D_L06_001B8880 DATA_SECTION(D_L06_001B8880) = {
#include "data_inc/l06/D_L06_001B8880.inc"
};

MenuPage D_L06_001B88D0 DATA_SECTION(D_L06_001B88D0) = {
#include "data_inc/l06/D_L06_001B88D0.inc"
};

MenuLabelScreen D_L06_001B8958 DATA_SECTION(D_L06_001B8958) = {
#include "data_inc/l06/D_L06_001B8958.inc"
};

MenuTextItem D_L06_001B89B0[] DATA_SECTION(D_L06_001B89B0) = {
#include "data_inc/l06/D_L06_001B89B0.inc"
};
DATA_ALIGNMENT(D_L06_001B89B0, u32);

MenuListScreen D_L06_001B89D8 DATA_SECTION(D_L06_001B89D8) = {
#include "data_inc/l06/D_L06_001B89D8.inc"
};

MenuTextItem D_L06_001B8A28[] DATA_SECTION(D_L06_001B8A28) = {
#include "data_inc/l06/D_L06_001B8A28.inc"
};

MenuListScreen D_L06_001B8B90 DATA_SECTION(D_L06_001B8B90) = {
#include "data_inc/l06/D_L06_001B8B90.inc"
};

MenuPage D_L06_001B8BE0 DATA_SECTION(D_L06_001B8BE0) = {
#include "data_inc/l06/D_L06_001B8BE0.inc"
};

MenuLabelScreen D_L06_001B8C68 DATA_SECTION(D_L06_001B8C68) = {
#include "data_inc/l06/D_L06_001B8C68.inc"
};

MenuTextItem D_L06_001B8CC0[] DATA_SECTION(D_L06_001B8CC0) = {
#include "data_inc/l06/D_L06_001B8CC0.inc"
};

MenuTextItem D_L06_001B8CF0[] DATA_SECTION(D_L06_001B8CF0) = {
#include "data_inc/l06/D_L06_001B8CF0.inc"
};
DATA_ALIGNMENT(D_L06_001B8CF0, u32);

MenuTextItem D_L06_001B8D48[] DATA_SECTION(D_L06_001B8D48) = {
#include "data_inc/l06/D_L06_001B8D48.inc"
};
DATA_ALIGNMENT(D_L06_001B8D48, u32);

MenuTextItem D_L06_001B8D88[] DATA_SECTION(D_L06_001B8D88) = {
#include "data_inc/l06/D_L06_001B8D88.inc"
};

MenuTextItem D_L06_001B8DE8[] DATA_SECTION(D_L06_001B8DE8) = {
#include "data_inc/l06/D_L06_001B8DE8.inc"
};
DATA_ALIGNMENT(D_L06_001B8DE8, u32);

MenuTextItem D_L06_001B8E10[] DATA_SECTION(D_L06_001B8E10) = {
#include "data_inc/l06/D_L06_001B8E10.inc"
};

MenuTextItem D_L06_001B8E58[] DATA_SECTION(D_L06_001B8E58) = {
#include "data_inc/l06/D_L06_001B8E58.inc"
};
DATA_ALIGNMENT(D_L06_001B8E58, u32);

MenuTextItem D_L06_001B8E80[] DATA_SECTION(D_L06_001B8E80) = {
#include "data_inc/l06/D_L06_001B8E80.inc"
};
DATA_ALIGNMENT(D_L06_001B8E80, u32);

MenuTextItem D_L06_001B8EC0[] DATA_SECTION(D_L06_001B8EC0) = {
#include "data_inc/l06/D_L06_001B8EC0.inc"
};

MenuTextItem D_L06_001B8F20[] DATA_SECTION(D_L06_001B8F20) = {
#include "data_inc/l06/D_L06_001B8F20.inc"
};
DATA_ALIGNMENT(D_L06_001B8F20, u32);

MenuTextItem D_L06_001B8F48[] DATA_SECTION(D_L06_001B8F48) = {
#include "data_inc/l06/D_L06_001B8F48.inc"
};
DATA_ALIGNMENT(D_L06_001B8F48, u32);

MenuTextItem D_L06_001B8FA0[] DATA_SECTION(D_L06_001B8FA0) = {
#include "data_inc/l06/D_L06_001B8FA0.inc"
};
DATA_ALIGNMENT(D_L06_001B8FA0, u32);

MenuTextItem D_L06_001B8FE0[] DATA_SECTION(D_L06_001B8FE0) = {
#include "data_inc/l06/D_L06_001B8FE0.inc"
};
DATA_ALIGNMENT(D_L06_001B8FE0, u32);

MenuTextItem D_L06_001B9020[] DATA_SECTION(D_L06_001B9020) = {
#include "data_inc/l06/D_L06_001B9020.inc"
};

MenuTextItem D_L06_001B9068[] DATA_SECTION(D_L06_001B9068) = {
#include "data_inc/l06/D_L06_001B9068.inc"
};

MenuTextItem D_L06_001B90B0[] DATA_SECTION(D_L06_001B90B0) = {
#include "data_inc/l06/D_L06_001B90B0.inc"
};

u32 D_L06_001B90E0[] DATA_SECTION(D_L06_001B90E0) = {
#include "data_inc/l06/D_L06_001B90E0.inc"
};

MenuListScreen D_L06_001B9178 DATA_SECTION(D_L06_001B9178) = {
#include "data_inc/l06/D_L06_001B9178.inc"
};

MenuPage D_L06_001B91C8 DATA_SECTION(D_L06_001B91C8) = {
#include "data_inc/l06/D_L06_001B91C8.inc"
};

MenuTextItem D_L06_001B9250[] DATA_SECTION(D_L06_001B9250) = {
#include "data_inc/l06/D_L06_001B9250.inc"
};

MenuTextItem D_L06_001B9268[] DATA_SECTION(D_L06_001B9268) = {
#include "data_inc/l06/D_L06_001B9268.inc"
};

MenuTextItem D_L06_001B9280[] DATA_SECTION(D_L06_001B9280) = {
#include "data_inc/l06/D_L06_001B9280.inc"
};

MenuListScreen D_L06_001B9298 DATA_SECTION(D_L06_001B9298) = {
#include "data_inc/l06/D_L06_001B9298.inc"
};

MenuListScreen D_L06_001B92E8 DATA_SECTION(D_L06_001B92E8) = {
#include "data_inc/l06/D_L06_001B92E8.inc"
};

MenuListScreen D_L06_001B9338 DATA_SECTION(D_L06_001B9338) = {
#include "data_inc/l06/D_L06_001B9338.inc"
};

u32 D_L06_001B9388[] DATA_SECTION(D_L06_001B9388) = {
#include "data_inc/l06/D_L06_001B9388.inc"
};

MenuListScreen D_L06_001B9468 DATA_SECTION(D_L06_001B9468) = {
#include "data_inc/l06/D_L06_001B9468.inc"
};

MenuPage D_L06_001B94B8 DATA_SECTION(D_L06_001B94B8) = {
#include "data_inc/l06/D_L06_001B94B8.inc"
};

MenuPage D_L06_001B9540 DATA_SECTION(D_L06_001B9540) = {
#include "data_inc/l06/D_L06_001B9540.inc"
};

MenuLabelScreen D_L06_001B95C8 DATA_SECTION(D_L06_001B95C8) = {
#include "data_inc/l06/D_L06_001B95C8.inc"
};

MenuTextItem D_L06_001B9620[] DATA_SECTION(D_L06_001B9620) = {
#include "data_inc/l06/D_L06_001B9620.inc"
};

MenuListScreen D_L06_001B9668 DATA_SECTION(D_L06_001B9668) = {
#include "data_inc/l06/D_L06_001B9668.inc"
};

MenuPage D_L06_001B96B8 DATA_SECTION(D_L06_001B96B8) = {
#include "data_inc/l06/D_L06_001B96B8.inc"
};

MenuLabelScreen D_L06_001B9740 DATA_SECTION(D_L06_001B9740) = {
#include "data_inc/l06/D_L06_001B9740.inc"
};

u32 D_L06_001B9798[] DATA_SECTION(D_L06_001B9798) = {
#include "data_inc/l06/D_L06_001B9798.inc"
};

u32 D_L06_001B97C0[] DATA_SECTION(D_L06_001B97C0) = {
#include "data_inc/l06/D_L06_001B97C0.inc"
};

u32 D_L06_001B9800[] DATA_SECTION(D_L06_001B9800) = {
#include "data_inc/l06/D_L06_001B9800.inc"
};

MenuPage D_L06_001B9888 DATA_SECTION(D_L06_001B9888) = {
#include "data_inc/l06/D_L06_001B9888.inc"
};

MenuLabelScreen D_L06_001B9910 DATA_SECTION(D_L06_001B9910) = {
#include "data_inc/l06/D_L06_001B9910.inc"
};

u32 D_L06_001B9968[] DATA_SECTION(D_L06_001B9968) = {
#include "data_inc/l06/D_L06_001B9968.inc"
};

u32 D_L06_001B99B8[] DATA_SECTION(D_L06_001B99B8) = {
#include "data_inc/l06/D_L06_001B99B8.inc"
};

u32 D_L06_001B99E8[] DATA_SECTION(D_L06_001B99E8) = {
#include "data_inc/l06/D_L06_001B99E8.inc"
};

MenuPage D_L06_001B9AC0 DATA_SECTION(D_L06_001B9AC0) = {
#include "data_inc/l06/D_L06_001B9AC0.inc"
};

u32 D_L06_001B9B48[] DATA_SECTION(D_L06_001B9B48) = {
#include "data_inc/l06/D_L06_001B9B48.inc"
};

MenuGridCell D_L06_001BACF0[15] DATA_SECTION(D_L06_001BACF0) = {0};
DATA_ALIGNMENT(D_L06_001BACF0, u16);

int D_L06_001BAD88[16] DATA_SECTION(D_L06_001BAD88) = {0};

MenuGridCell D_L06_001BADC8[14] DATA_SECTION(D_L06_001BADC8) = {0};
DATA_ALIGNMENT(D_L06_001BADC8, u32);

int D_L06_001BAE58[14] DATA_SECTION(D_L06_001BAE58) = {0};

int D_L06_001BAE90[14] DATA_SECTION(D_L06_001BAE90) = {0};

u32 D_L06_001BAEC8[70] DATA_SECTION(D_L06_001BAEC8) = {0};

int blarg_moby_killed[] DATA_SECTION(D_L06_001BAFE0) = {
#include "data_inc/l06/D_L06_001BAFE0.inc"
};

float D_L06_001BE8F0[] DATA_SECTION(D_L06_001BE8F0) = {
#include "data_inc/l06/D_L06_001BE8F0.inc"
};

u32 D_L06_001BEF50[] DATA_SECTION(D_L06_001BEF50) = {
#include "data_inc/l06/D_L06_001BEF50.inc"
};

float D_L06_001BF3F0[] DATA_SECTION(D_L06_001BF3F0) = {
#include "data_inc/l06/D_L06_001BF3F0.inc"
};

float D_L06_001BFA50[] DATA_SECTION(D_L06_001BFA50) = {
#include "data_inc/l06/D_L06_001BFA50.inc"
};

u32 D_L06_001BFCC0[] DATA_SECTION(D_L06_001BFCC0) = {
#include "data_inc/l06/D_L06_001BFCC0.inc"
};

float D_L06_001BFE40[] DATA_SECTION(D_L06_001BFE40) = {
#include "data_inc/l06/D_L06_001BFE40.inc"
};

u8 D_L06_001C0000[] DATA_SECTION(D_L06_001C0000) = {
#include "data_inc/l06/D_L06_001C0000.inc"
};

u8 D_L06_001C0003[] DATA_SECTION(D_L06_001C0003) = {
#include "data_inc/l06/D_L06_001C0003.inc"
};

u8 D_L06_001C0005[] DATA_SECTION(D_L06_001C0005) = {
#include "data_inc/l06/D_L06_001C0005.inc"
};

u8 D_L06_001C0015[] DATA_SECTION(D_L06_001C0015) = {
#include "data_inc/l06/D_L06_001C0015.inc"
};

u8 D_L06_001C0017[] DATA_SECTION(D_L06_001C0017) = {
#include "data_inc/l06/D_L06_001C0017.inc"
};

u16 D_L06_001C001A DATA_SECTION(D_L06_001C001A) =
#include "data_inc/l06/D_L06_001C001A.inc"
    ;

u8 D_L06_001C001C[] DATA_SECTION(D_L06_001C001C) = {
#include "data_inc/l06/D_L06_001C001C.inc"
};

u8 D_L06_001C001F[] DATA_SECTION(D_L06_001C001F) = {
#include "data_inc/l06/D_L06_001C001F.inc"
};

u8 D_L06_001C0025[] DATA_SECTION(D_L06_001C0025) = {
#include "data_inc/l06/D_L06_001C0025.inc"
};

float D_L06_001C00B0[] DATA_SECTION(D_L06_001C00B0) = {
#include "data_inc/l06/D_L06_001C00B0.inc"
};

u32 D_L06_001C03C0[] DATA_SECTION(D_L06_001C03C0) = {
#include "data_inc/l06/D_L06_001C03C0.inc"
};

u32 D_L06_001C06C0[] DATA_SECTION(D_L06_001C06C0) = {
#include "data_inc/l06/D_L06_001C06C0.inc"
};

float D_L06_001C09D0[] DATA_SECTION(D_L06_001C09D0) = {
#include "data_inc/l06/D_L06_001C09D0.inc"
};

u32 D_L06_001C0C70[] DATA_SECTION(D_L06_001C0C70) = {
#include "data_inc/l06/D_L06_001C0C70.inc"
};

u32 D_L06_001C0E50[] DATA_SECTION(D_L06_001C0E50) = {
#include "data_inc/l06/D_L06_001C0E50.inc"
};

char D_L06_001C294C[4] DATA_SECTION(D_L06_001C294C) =
#include "data_inc/l06/D_L06_001C294C.inc"
    ;

u32 D_L06_001C2950[] DATA_SECTION(D_L06_001C2950) = {
#include "data_inc/l06/D_L06_001C2950.inc"
};

u32 D_L06_001C3210[] DATA_SECTION(D_L06_001C3210) = {
#include "data_inc/l06/D_L06_001C3210.inc"
};

u32 D_L06_001C32A0[] DATA_SECTION(D_L06_001C32A0) = {
#include "data_inc/l06/D_L06_001C32A0.inc"
};

u32 D_L06_001C3830[] DATA_SECTION(D_L06_001C3830) = {
#include "data_inc/l06/D_L06_001C3830.inc"
};

u32 D_L06_001C3A30[] DATA_SECTION(D_L06_001C3A30) = {
#include "data_inc/l06/D_L06_001C3A30.inc"
};

u32 blarg_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L06_001C4730) = {
#include "data_inc/l06/D_L06_001C4730.inc"
};

u32 blarg_clank_ledge_shimmy_speeds[] DATA_SECTION(D_L06_001C4770) = {
#include "data_inc/l06/D_L06_001C4770.inc"
};

u32 D_L06_001C4AA0[] DATA_SECTION(D_L06_001C4AA0) = {
#include "data_inc/l06/D_L06_001C4AA0.inc"
};

float D_L06_001CC3E0[] DATA_SECTION(D_L06_001CC3E0) = {
#include "data_inc/l06/D_L06_001CC3E0.inc"
};

u32 D_L06_001CC7C0[] DATA_SECTION(D_L06_001CC7C0) = {
#include "data_inc/l06/D_L06_001CC7C0.inc"
};

float D_L06_001CC9A0[] DATA_SECTION(D_L06_001CC9A0) = {
#include "data_inc/l06/D_L06_001CC9A0.inc"
};

float D_L06_001CCB90[] DATA_SECTION(D_L06_001CCB90) = {
#include "data_inc/l06/D_L06_001CCB90.inc"
};

u32 D_L06_001CCFB0[] DATA_SECTION(D_L06_001CCFB0) = {
#include "data_inc/l06/D_L06_001CCFB0.inc"
};

float D_L06_001CD1B0[] DATA_SECTION(D_L06_001CD1B0) = {
#include "data_inc/l06/D_L06_001CD1B0.inc"
};

float D_L06_001CD3C0[] DATA_SECTION(D_L06_001CD3C0) = {
#include "data_inc/l06/D_L06_001CD3C0.inc"
};

u32 D_L06_001CD7E0[] DATA_SECTION(D_L06_001CD7E0) = {
#include "data_inc/l06/D_L06_001CD7E0.inc"
};

float D_L06_001CD9E0[] DATA_SECTION(D_L06_001CD9E0) = {
#include "data_inc/l06/D_L06_001CD9E0.inc"
};

float D_L06_001CDBF0[] DATA_SECTION(D_L06_001CDBF0) = {
#include "data_inc/l06/D_L06_001CDBF0.inc"
};

u32 D_L06_001CDEC0[] DATA_SECTION(D_L06_001CDEC0) = {
#include "data_inc/l06/D_L06_001CDEC0.inc"
};

u32 D_L06_001CE080[] DATA_SECTION(D_L06_001CE080) = {
#include "data_inc/l06/D_L06_001CE080.inc"
};

u8 D_L06_001D0000 DATA_SECTION(D_L06_001D0000) = 0;

u8 D_L06_001D0001[18] DATA_SECTION(D_L06_001D0001) = {0};

u8 D_L06_001D0013[2] DATA_SECTION(D_L06_001D0013) = {0};

u8 D_L06_001D0015[6] DATA_SECTION(D_L06_001D0015) = {0};

u8 D_L06_001D001B DATA_SECTION(D_L06_001D001B) = 0;

u8 D_L06_001D001C DATA_SECTION(D_L06_001D001C) = 0;

u8 D_L06_001D001D[6] DATA_SECTION(D_L06_001D001D) = {0};

u8 D_L06_001D0023 DATA_SECTION(D_L06_001D0023) = 0;

u16 D_L06_001D0024[5] DATA_SECTION(D_L06_001D0024) = {0};

u16 D_L06_001D002E[] DATA_SECTION(D_L06_001D002E) = {
#include "data_inc/l06/D_L06_001D002E.inc"
};

u32 gadgebot_container_local_vertices[] DATA_SECTION(D_L06_001D35E0) = {
#include "data_inc/l06/D_L06_001D35E0.inc"
};

short gadgebot_container_face_vertex_uv_indices[] DATA_SECTION(D_L06_001D3970) = {
#include "data_inc/l06/D_L06_001D3970.inc"
};

float gadgebot_container_static_uvs[] DATA_SECTION(D_L06_001D3C10) = {
#include "data_inc/l06/D_L06_001D3C10.inc"
};

float gadgebot_container_face_normals[] DATA_SECTION(D_L06_001D3DE0) = {
#include "data_inc/l06/D_L06_001D3DE0.inc"
};

u32 gadgebot_container_vertex_normals[] DATA_SECTION(D_L06_001D4080) = {
#include "data_inc/l06/D_L06_001D4080.inc"
};

float gadgebot_container_face_positions[] DATA_SECTION(D_L06_001D4410) = {
#include "data_inc/l06/D_L06_001D4410.inc"
};

float gadgebot_container_reflection_uvs[116] DATA_SECTION(D_L06_001D46B0) = {0};

u32 gadgebot_container_transformed_vertices[] DATA_SECTION(D_L06_001D4880) = {
#include "data_inc/l06/D_L06_001D4880.inc"
};

u32 cached_gadgebot_target_mobies[] DATA_SECTION(D_L06_001DB1B0) = {
#include "data_inc/l06/D_L06_001DB1B0.inc"
};

float l06_beam_barrier_segment_local_offsets[] DATA_SECTION(D_L06_001DB320) = {
#include "data_inc/l06/D_L06_001DB320.inc"
};

float l06_beam_barrier_segment_euler_rotations[] DATA_SECTION(D_L06_001DB3B0) = {
#include "data_inc/l06/D_L06_001DB3B0.inc"
};

Vec4 l06_beam_barrier_strand_local_points[120] DATA_SECTION(D_L06_001DB440) = {0};

Vec4 l06_beam_barrier_strand_point_drifts[120] DATA_SECTION(D_L06_001DBBC0) = {0};

float dual_mesh864_verts[] DATA_SECTION(D_L06_001DC340) = {
#include "data_inc/l06/D_L06_001DC340.inc"
};

short dual_mesh864_corner_indices[] DATA_SECTION(D_L06_001DFA40) = {
#include "data_inc/l06/D_L06_001DFA40.inc"
};

char D_L06_001E0000[] DATA_SECTION(D_L06_001E0000) =
#include "data_inc/l06/D_L06_001E0000.inc"
    ;

u16 D_L06_001E0002[] DATA_SECTION(D_L06_001E0002) = {
#include "data_inc/l06/D_L06_001E0002.inc"
};

u16 D_L06_001E0016[] DATA_SECTION(D_L06_001E0016) = {
#include "data_inc/l06/D_L06_001E0016.inc"
};

u8 D_L06_001E001C DATA_SECTION(D_L06_001E001C) =
#include "data_inc/l06/D_L06_001E001C.inc"
    ;

u8 D_L06_001E001D DATA_SECTION(D_L06_001E001D) = 0;

u8 D_L06_001E001E[] DATA_SECTION(D_L06_001E001E) = {
#include "data_inc/l06/D_L06_001E001E.inc"
};

u8 D_L06_001E0021[] DATA_SECTION(D_L06_001E0021) = {
#include "data_inc/l06/D_L06_001E0021.inc"
};

u8 D_L06_001E0024 DATA_SECTION(D_L06_001E0024) =
#include "data_inc/l06/D_L06_001E0024.inc"
    ;

u8 D_L06_001E0025[] DATA_SECTION(D_L06_001E0025) = {
#include "data_inc/l06/D_L06_001E0025.inc"
};

u8 D_L06_001E0027[] DATA_SECTION(D_L06_001E0027) = {
#include "data_inc/l06/D_L06_001E0027.inc"
};

u32 D_L06_001E002C DATA_SECTION(D_L06_001E002C) =
#include "data_inc/l06/D_L06_001E002C.inc"
    ;

u32 D_L06_001E0030[] DATA_SECTION(D_L06_001E0030) = {
#include "data_inc/l06/D_L06_001E0030.inc"
};

float dual_mesh864_uvs[] DATA_SECTION(D_L06_001E3040) = {
#include "data_inc/l06/D_L06_001E3040.inc"
};

float dual_mesh864_normals[] DATA_SECTION(D_L06_001E4D80) = {
#include "data_inc/l06/D_L06_001E4D80.inc"
};

float dual_mesh864_centers[] DATA_SECTION(D_L06_001EBA80) = {
#include "data_inc/l06/D_L06_001EBA80.inc"
};

float dual_mesh58_verts[] DATA_SECTION(D_L06_001EF080) = {
#include "data_inc/l06/D_L06_001EF080.inc"
};

short dual_mesh58_corner_indices[] DATA_SECTION(D_L06_001EF660) = {
#include "data_inc/l06/D_L06_001EF660.inc"
};

float dual_mesh58_uvs[] DATA_SECTION(D_L06_001EFA00) = {
#include "data_inc/l06/D_L06_001EFA00.inc"
};

u16 dual_mesh58_normals[] DATA_SECTION(D_L06_001EFF30) = {
#include "data_inc/l06/D_L06_001EFF30.inc"
};

u16 D_L06_001EFFF6[] DATA_SECTION(D_L06_001EFFF6) = {
#include "data_inc/l06/D_L06_001EFFF6.inc"
};

u8 D_L06_001F0000[] DATA_SECTION(D_L06_001F0000) = {
#include "data_inc/l06/D_L06_001F0000.inc"
};

u8 D_L06_001F0017 DATA_SECTION(D_L06_001F0017) =
#include "data_inc/l06/D_L06_001F0017.inc"
    ;

char D_L06_001F0018[] DATA_SECTION(D_L06_001F0018) =
#include "data_inc/l06/D_L06_001F0018.inc"
    ;

u8 D_L06_001F001D DATA_SECTION(D_L06_001F001D) = 0;

u8 D_L06_001F001E DATA_SECTION(D_L06_001F001E) =
#include "data_inc/l06/D_L06_001F001E.inc"
    ;

u8 D_L06_001F001F[] DATA_SECTION(D_L06_001F001F) = {
#include "data_inc/l06/D_L06_001F001F.inc"
};

u16 D_L06_001F0022[] DATA_SECTION(D_L06_001F0022) = {
#include "data_inc/l06/D_L06_001F0022.inc"
};

u8 D_L06_001F0028[] DATA_SECTION(D_L06_001F0028) = {
#include "data_inc/l06/D_L06_001F0028.inc"
};

u8 D_L06_001F002D[] DATA_SECTION(D_L06_001F002D) = {
#include "data_inc/l06/D_L06_001F002D.inc"
};

u8 D_L06_001F0031[] DATA_SECTION(D_L06_001F0031) = {
#include "data_inc/l06/D_L06_001F0031.inc"
};

float dual_mesh58_centers[] DATA_SECTION(D_L06_001F08B0) = {
#include "data_inc/l06/D_L06_001F08B0.inc"
};

float dual_mesh50_verts[] DATA_SECTION(D_L06_001F0C50) = {
#include "data_inc/l06/D_L06_001F0C50.inc"
};

short dual_mesh50_corner_indices[] DATA_SECTION(D_L06_001F1570) = {
#include "data_inc/l06/D_L06_001F1570.inc"
};

float dual_mesh50_uvs[] DATA_SECTION(D_L06_001F1890) = {
#include "data_inc/l06/D_L06_001F1890.inc"
};

u32 dual_mesh50_normals[] DATA_SECTION(D_L06_001F1D20) = {
#include "data_inc/l06/D_L06_001F1D20.inc"
};

u32 dual_mesh50_centers[] DATA_SECTION(D_L06_001F2960) = {
#include "data_inc/l06/D_L06_001F2960.inc"
};

float beam_quad_corner_uvs[] DATA_SECTION(D_L06_001F31E0) = {
#include "data_inc/l06/D_L06_001F31E0.inc"
};

float blarg_tube_mesh64_verts[] DATA_SECTION(D_L06_001F3200) = {
#include "data_inc/l06/D_L06_001F3200.inc"
};

u32 blarg_tube_mesh64_corner_indices[] DATA_SECTION(D_L06_001F3800) = {
#include "data_inc/l06/D_L06_001F3800.inc"
};

float blarg_tube_mesh64_uvs DATA_SECTION(D_L06_001F3C00) =
#include "data_inc/l06/D_L06_001F3C00.inc"
    ;

u32 D_L06_001F3C04[] DATA_SECTION(D_L06_001F3C04) = {
#include "data_inc/l06/D_L06_001F3C04.inc"
};

float blarg_tube_mesh96_verts[] DATA_SECTION(D_L06_001F7B00) = {
#include "data_inc/l06/D_L06_001F7B00.inc"
};

short blarg_tube_mesh96_corner_indices[] DATA_SECTION(D_L06_001F8200) = {
#include "data_inc/l06/D_L06_001F8200.inc"
};

float blarg_tube_mesh96_uvs[] DATA_SECTION(D_L06_001F8800) = {
#include "data_inc/l06/D_L06_001F8800.inc"
};

float blarg_tube_mesh96_normals[] DATA_SECTION(D_L06_001FA640) = {
#include "data_inc/l06/D_L06_001FA640.inc"
};

QuadCorner blarg_tube_mesh96_centers[] DATA_SECTION(D_L06_001FB340) = {
#include "data_inc/l06/D_L06_001FB340.inc"
};

float electric_fence_copy_rotations[] DATA_SECTION(D_L06_001FEBE0) = {
#include "data_inc/l06/D_L06_001FEBE0.inc"
};

float door_lock_glow_corner_vertices[] DATA_SECTION(D_L06_001FEC20) = {
#include "data_inc/l06/D_L06_001FEC20.inc"
};

float door_lock_glow_corner_uvs[] DATA_SECTION(D_L06_001FECB0) = {
#include "data_inc/l06/D_L06_001FECB0.inc"
};

int door_lock_glow_corner_colors[] DATA_SECTION(D_L06_001FECF8) = {
#include "data_inc/l06/D_L06_001FECF8.inc"
};

int door_lock_glow_quad_corner_indices[] DATA_SECTION(D_L06_001FED20) = {
#include "data_inc/l06/D_L06_001FED20.inc"
};

u32 D_L06_001FF7F8[2] DATA_SECTION(D_L06_001FF7F8) = {0};

u32 D_L06_001FFA08[] DATA_SECTION(D_L06_001FFA08) = {
#include "data_inc/l06/D_L06_001FFA08.inc"
};

u32 D_L06_001FFC8C[] DATA_SECTION(D_L06_001FFC8C) = {
#include "data_inc/l06/D_L06_001FFC8C.inc"
};

u8 D_L06_00200000 DATA_SECTION(D_L06_00200000) =
#include "data_inc/l06/D_L06_00200000.inc"
    ;

u8 D_L06_00200001[] DATA_SECTION(D_L06_00200001) = {
#include "data_inc/l06/D_L06_00200001.inc"
};

char D_L06_00200003[13] DATA_SECTION(D_L06_00200003) =
#include "data_inc/l06/D_L06_00200003.inc"
    ;

u8 D_L06_00200010[] DATA_SECTION(D_L06_00200010) = {
#include "data_inc/l06/D_L06_00200010.inc"
};

u8 D_L06_00200013[] DATA_SECTION(D_L06_00200013) = {
#include "data_inc/l06/D_L06_00200013.inc"
};

u8 D_L06_00200016[] DATA_SECTION(D_L06_00200016) = {
#include "data_inc/l06/D_L06_00200016.inc"
};

u8 D_L06_0020001B[] DATA_SECTION(D_L06_0020001B) = {
#include "data_inc/l06/D_L06_0020001B.inc"
};

u8 D_L06_0020001D DATA_SECTION(D_L06_0020001D) =
#include "data_inc/l06/D_L06_0020001D.inc"
    ;

u8 D_L06_0020001E DATA_SECTION(D_L06_0020001E) =
#include "data_inc/l06/D_L06_0020001E.inc"
    ;

u8 D_L06_0020001F DATA_SECTION(D_L06_0020001F) =
#include "data_inc/l06/D_L06_0020001F.inc"
    ;

u8 D_L06_00200020 DATA_SECTION(D_L06_00200020) =
#include "data_inc/l06/D_L06_00200020.inc"
    ;

u8 D_L06_00200021[] DATA_SECTION(D_L06_00200021) = {
#include "data_inc/l06/D_L06_00200021.inc"
};

char D_L06_00200023[] DATA_SECTION(D_L06_00200023) =
#include "data_inc/l06/D_L06_00200023.inc"
    ;

u8 D_L06_00200029[] DATA_SECTION(D_L06_00200029) = {
#include "data_inc/l06/D_L06_00200029.inc"
};

u32 D_L06_00200100[] DATA_SECTION(D_L06_00200100) = {
#include "data_inc/l06/D_L06_00200100.inc"
};

char D_L06_002002F0[24] DATA_SECTION(D_L06_002002F0) =
#include "data_inc/l06/D_L06_002002F0.inc"
    ;

char D_L06_00200308[24] DATA_SECTION(D_L06_00200308) =
#include "data_inc/l06/D_L06_00200308.inc"
    ;

char D_L06_00200320[24] DATA_SECTION(D_L06_00200320) =
#include "data_inc/l06/D_L06_00200320.inc"
    ;

char D_L06_00200338[24] DATA_SECTION(D_L06_00200338) =
#include "data_inc/l06/D_L06_00200338.inc"
    ;

char D_L06_00200350[24] DATA_SECTION(D_L06_00200350) =
#include "data_inc/l06/D_L06_00200350.inc"
    ;

char D_L06_00200368[24] DATA_SECTION(D_L06_00200368) =
#include "data_inc/l06/D_L06_00200368.inc"
    ;

char D_L06_00200380[24] DATA_SECTION(D_L06_00200380) =
#include "data_inc/l06/D_L06_00200380.inc"
    ;

char D_L06_00200398[24] DATA_SECTION(D_L06_00200398) =
#include "data_inc/l06/D_L06_00200398.inc"
    ;

char D_L06_002003B0[24] DATA_SECTION(D_L06_002003B0) =
#include "data_inc/l06/D_L06_002003B0.inc"
    ;

char D_L06_002003C8[32] DATA_SECTION(D_L06_002003C8) =
#include "data_inc/l06/D_L06_002003C8.inc"
    ;

u32 D_L06_002003E8[] DATA_SECTION(D_L06_002003E8) = {
#include "data_inc/l06/D_L06_002003E8.inc"
};

u32 D_L06_00201764[3] DATA_SECTION(D_L06_00201764) = {0};

u32 D_L06_002017D4[] DATA_SECTION(D_L06_002017D4) = {
#include "data_inc/l06/D_L06_002017D4.inc"
};

u32 D_L06_002019A8[] DATA_SECTION(D_L06_002019A8) = {
#include "data_inc/l06/D_L06_002019A8.inc"
};

u32 D_L06_002019F8[2] DATA_SECTION(D_L06_002019F8) = {0};

u32 D_L06_00201A1C DATA_SECTION(D_L06_00201A1C) = 0;

u32 D_L06_00201A68[2] DATA_SECTION(D_L06_00201A68) = {0};

u32 D_L06_00201B28[2] DATA_SECTION(D_L06_00201B28) = {0};

u32 D_L06_00201B54[3] DATA_SECTION(D_L06_00201B54) = {0};

u32 D_L06_00201BA4[3] DATA_SECTION(D_L06_00201BA4) = {0};

u32 D_L06_00201BF4[3] DATA_SECTION(D_L06_00201BF4) = {0};

char fred_dialogue_name[32] DATA_SECTION(D_L06_00201C00) =
#include "data_inc/l06/D_L06_00201C00.inc"
    ;

u32 D_L06_00201C38[2] DATA_SECTION(D_L06_00201C38) = {0};

u32 D_L06_00201C58[2] DATA_SECTION(D_L06_00201C58) = {0};

u32 D_L06_00201C88[2] DATA_SECTION(D_L06_00201C88) = {0};

u32 D_L06_00201CA4[3] DATA_SECTION(D_L06_00201CA4) = {0};

u32 D_L06_00201CC4 DATA_SECTION(D_L06_00201CC4) = 0;

u32 shuttle_explosion_spark_colors_start[] DATA_SECTION(D_L06_00201CC8) = {
#include "data_inc/l06/D_L06_00201CC8.inc"
};

u32 shuttle_explosion_spark_colors_end[] DATA_SECTION(D_L06_00201CE0) = {
#include "data_inc/l06/D_L06_00201CE0.inc"
};

u32 D_L06_00201D1C DATA_SECTION(D_L06_00201D1C) = 0;

IntVec6 red_button_burst_colors_start DATA_SECTION(D_L06_00201D20) = {
#include "data_inc/l06/D_L06_00201D20.inc"
};

u32 red_button_burst_colors_end[] DATA_SECTION(D_L06_00201D38) = {
#include "data_inc/l06/D_L06_00201D38.inc"
};
