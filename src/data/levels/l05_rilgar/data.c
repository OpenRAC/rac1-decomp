/* Level 05 (Rilgar), its data records
   data: 0x00166500 to 0x00218FD0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/camera.h"
#include "structs/dialog.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_views.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"

float D_L05_00166500[] DATA_SECTION(D_L05_00166500) = {
#include "data_inc/l05/D_L05_00166500.inc"
};

u32 l05_camera[16] DATA_SECTION(D_L05_00167180) = {0};

u32 D_L05_001671C0[64] DATA_SECTION(D_L05_001671C0) = {0};

u32 rilgar_camera_pos[2] DATA_SECTION(D_L05_001672C0) = {0};

u32 D_L05_001672C8[4] DATA_SECTION(D_L05_001672C8) = {0};

float rilgar_camera_yaw[10] DATA_SECTION(D_L05_001672D8) = {0};

Camera *rilgar_current_camera DATA_SECTION(D_L05_00167300) = 0;

u32 rilgar_previous_camera[115] DATA_SECTION(D_L05_00167304) = {0};

u32 D_L05_001674D0[] DATA_SECTION(D_L05_001674D0) = {
#include "data_inc/l05/D_L05_001674D0.inc"
};

u32 D_L05_0016A540[] DATA_SECTION(D_L05_0016A540) = {
#include "data_inc/l05/D_L05_0016A540.inc"
};

int rilgar_render_setup_packet_default[] DATA_SECTION(D_L05_0016CC80) = {
#include "data_inc/l05/D_L05_0016CC80.inc"
};

u32 rilgar_cutscene_state[] DATA_SECTION(D_L05_0016CD60) = {
#include "data_inc/l05/D_L05_0016CD60.inc"
};

u8 D_L05_00170000 DATA_SECTION(D_L05_00170000) = 0;

u8 D_L05_00170001[2] DATA_SECTION(D_L05_00170001) = {0};

u8 D_L05_00170003[4] DATA_SECTION(D_L05_00170003) = {0};

u8 D_L05_00170007[8] DATA_SECTION(D_L05_00170007) = {0};

u8 D_L05_0017000F[3] DATA_SECTION(D_L05_0017000F) = {0};

u8 D_L05_00170012[3] DATA_SECTION(D_L05_00170012) = {0};

u8 D_L05_00170015[2] DATA_SECTION(D_L05_00170015) = {0};

u8 D_L05_00170017[2] DATA_SECTION(D_L05_00170017) = {0};

u8 D_L05_00170019[9] DATA_SECTION(D_L05_00170019) = {0};

u8 D_L05_00170022[31] DATA_SECTION(D_L05_00170022) = {0};

u8 D_L05_00170041[1734] DATA_SECTION(D_L05_00170041) = {0};

u8 D_L05_00170707[] DATA_SECTION(D_L05_00170707) = {
#include "data_inc/l05/D_L05_00170707.inc"
};

u32 rilgar_coll_hit[6] DATA_SECTION(D_L05_00174340) = {0};

u32 rilgar_coll_hit_moby[2] DATA_SECTION(D_L05_00174358) = {0};

u32 rilgar_coll_hit_point[2] DATA_SECTION(D_L05_00174360) = {0};

float rilgar_coll_hit_point_z[2] DATA_SECTION(D_L05_00174368) = {0};

u32 rilgar_coll_resolved_pos[2] DATA_SECTION(D_L05_00174370) = {0};

float rilgar_coll_resolved_pos_z[4130] DATA_SECTION(D_L05_00174378) = {0};

u32 rilgar_coll_sphere_moby_hits[] DATA_SECTION(D_L05_00178400) = {
#include "data_inc/l05/D_L05_00178400.inc"
};

u32 l05_hoverboard_trick_animation_frame_bounds[] DATA_SECTION(D_L05_00179CC0) = {
#include "data_inc/l05/D_L05_00179CC0.inc"
};

float rilgar_hoverboard_trick_pivots[] DATA_SECTION(D_L05_00179CE0) = {
#include "data_inc/l05/D_L05_00179CE0.inc"
};

HeroIdleFidget rilgar_idle_fidgets[] DATA_SECTION(D_L05_00179DF0) = {
#include "data_inc/l05/D_L05_00179DF0.inc"
};

u32 rilgar_item_defs[] DATA_SECTION(D_L05_0017A020) = {
#include "data_inc/l05/D_L05_0017A020.inc"
};

u32 rilgar_hero_joint_eases[16] DATA_SECTION(D_L05_0017ABE0) = {0};

u32 rilgar_hero_bob_attach_euler[] DATA_SECTION(D_L05_0017AC20) = {
#include "data_inc/l05/D_L05_0017AC20.inc"
};

short hero_hoverboard_animation_link_table[] DATA_SECTION(D_L05_0017C168) = {
#include "data_inc/l05/D_L05_0017C168.inc"
};

HeroAttack rilgar_attack_records[] DATA_SECTION(D_L05_0017C188) = {
#include "data_inc/l05/D_L05_0017C188.inc"
};
DATA_ALIGNMENT(D_L05_0017C188, u32);

float rilgar_hero_speed_steps[] DATA_SECTION(D_L05_0017C318) = {
#include "data_inc/l05/D_L05_0017C318.inc"
};

float rilgar_hero_speed_steps_3[] DATA_SECTION(D_L05_0017C324) = {
#include "data_inc/l05/D_L05_0017C324.inc"
};

u32 rilgar_hero_run_jump_anim_ids[] DATA_SECTION(D_L05_0017C338) = {
#include "data_inc/l05/D_L05_0017C338.inc"
};

float rilgar_hero_anim_blend_curves[] DATA_SECTION(D_L05_0017C350) = {
#include "data_inc/l05/D_L05_0017C350.inc"
};

HeroVelocityKey rilgar_hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L05_0017C480) = {
#include "data_inc/l05/D_L05_0017C480.inc"
};
DATA_ALIGNMENT(D_L05_0017C480, u32);

HeroVelocityKey rilgar_hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L05_0017C4C0) = {
#include "data_inc/l05/D_L05_0017C4C0.inc"
};

u32 rilgar_hero_swim_speed_by_frame[] DATA_SECTION(D_L05_0017C520) = {
#include "data_inc/l05/D_L05_0017C520.inc"
};

u32 rilgar_big_head_manipulator[] DATA_SECTION(D_L05_0017C9A0) = {
#include "data_inc/l05/D_L05_0017C9A0.inc"
};

HudRingSlot D_L05_0017E040[] DATA_SECTION(D_L05_0017E040) = {
#include "data_inc/l05/D_L05_0017E040.inc"
};

u32 D_L05_0017E120[] DATA_SECTION(D_L05_0017E120) = {
#include "data_inc/l05/D_L05_0017E120.inc"
};

int trick_combo_score_table[] DATA_SECTION(D_L05_0017EA18) = {
#include "data_inc/l05/D_L05_0017EA18.inc"
};

u8 D_L05_00180000[5] DATA_SECTION(D_L05_00180000) = {0};

u8 D_L05_00180005[3] DATA_SECTION(D_L05_00180005) = {0};

u16 D_L05_00180008[3] DATA_SECTION(D_L05_00180008) = {0};

u8 D_L05_0018000E[5] DATA_SECTION(D_L05_0018000E) = {0};

u8 D_L05_00180013[5] DATA_SECTION(D_L05_00180013) = {0};

u16 D_L05_00180018 DATA_SECTION(D_L05_00180018) = 0;

u16 D_L05_0018001A[4] DATA_SECTION(D_L05_0018001A) = {0};

u16 D_L05_00180022[11] DATA_SECTION(D_L05_00180022) = {0};

u32 D_L05_00180038[258] DATA_SECTION(D_L05_00180038) = {0};

u8 rilgar_directional_lights[711] DATA_SECTION(D_L05_00180440) = {0};

u8 D_L05_00180707[] DATA_SECTION(D_L05_00180707) = {
#include "data_inc/l05/D_L05_00180707.inc"
};

Mission D_L05_001851C0[] DATA_SECTION(D_L05_001851C0) = {
#include "data_inc/l05/D_L05_001851C0.inc"
};

MapIcon D_L05_00185210[] DATA_SECTION(D_L05_00185210) = {
#include "data_inc/l05/D_L05_00185210.inc"
};

Mission D_L05_00185260[] DATA_SECTION(D_L05_00185260) = {
#include "data_inc/l05/D_L05_00185260.inc"
};

MapIcon D_L05_00185328[] DATA_SECTION(D_L05_00185328) = {
#include "data_inc/l05/D_L05_00185328.inc"
};

Mission D_L05_001853F0[] DATA_SECTION(D_L05_001853F0) = {
#include "data_inc/l05/D_L05_001853F0.inc"
};

MapIcon D_L05_001854E0[] DATA_SECTION(D_L05_001854E0) = {
#include "data_inc/l05/D_L05_001854E0.inc"
};

Mission D_L05_001855F8[] DATA_SECTION(D_L05_001855F8) = {
#include "data_inc/l05/D_L05_001855F8.inc"
};

MapIcon D_L05_00185760[] DATA_SECTION(D_L05_00185760) = {
#include "data_inc/l05/D_L05_00185760.inc"
};

Mission D_L05_00185968[] DATA_SECTION(D_L05_00185968) = {
#include "data_inc/l05/D_L05_00185968.inc"
};

MapIcon D_L05_001859E0[] DATA_SECTION(D_L05_001859E0) = {
#include "data_inc/l05/D_L05_001859E0.inc"
};

Mission D_L05_00185A80[] DATA_SECTION(D_L05_00185A80) = {
#include "data_inc/l05/D_L05_00185A80.inc"
};

MapIcon D_L05_00185B70[] DATA_SECTION(D_L05_00185B70) = {
#include "data_inc/l05/D_L05_00185B70.inc"
};

Mission D_L05_00185C88[] DATA_SECTION(D_L05_00185C88) = {
#include "data_inc/l05/D_L05_00185C88.inc"
};

MapIcon D_L05_00185DC8[] DATA_SECTION(D_L05_00185DC8) = {
#include "data_inc/l05/D_L05_00185DC8.inc"
};

Mission D_L05_00185EE0[] DATA_SECTION(D_L05_00185EE0) = {
#include "data_inc/l05/D_L05_00185EE0.inc"
};

MapIcon D_L05_00185F80[] DATA_SECTION(D_L05_00185F80) = {
#include "data_inc/l05/D_L05_00185F80.inc"
};

Mission D_L05_00186020[] DATA_SECTION(D_L05_00186020) = {
#include "data_inc/l05/D_L05_00186020.inc"
};

MapIcon D_L05_00186160[] DATA_SECTION(D_L05_00186160) = {
#include "data_inc/l05/D_L05_00186160.inc"
};

Mission D_L05_001862C8[] DATA_SECTION(D_L05_001862C8) = {
#include "data_inc/l05/D_L05_001862C8.inc"
};

MapIcon D_L05_00186318[] DATA_SECTION(D_L05_00186318) = {
#include "data_inc/l05/D_L05_00186318.inc"
};

Mission D_L05_00186390[] DATA_SECTION(D_L05_00186390) = {
#include "data_inc/l05/D_L05_00186390.inc"
};

MapIcon D_L05_00186520[] DATA_SECTION(D_L05_00186520) = {
#include "data_inc/l05/D_L05_00186520.inc"
};

Mission D_L05_00186660[] DATA_SECTION(D_L05_00186660) = {
#include "data_inc/l05/D_L05_00186660.inc"
};

MapIcon D_L05_001867C8[] DATA_SECTION(D_L05_001867C8) = {
#include "data_inc/l05/D_L05_001867C8.inc"
};

Mission D_L05_00186958[] DATA_SECTION(D_L05_00186958) = {
#include "data_inc/l05/D_L05_00186958.inc"
};

MapIcon D_L05_00186A48[] DATA_SECTION(D_L05_00186A48) = {
#include "data_inc/l05/D_L05_00186A48.inc"
};

Mission D_L05_00186B38[] DATA_SECTION(D_L05_00186B38) = {
#include "data_inc/l05/D_L05_00186B38.inc"
};

MapIcon D_L05_00186BB0[] DATA_SECTION(D_L05_00186BB0) = {
#include "data_inc/l05/D_L05_00186BB0.inc"
};

Mission D_L05_00186C50[] DATA_SECTION(D_L05_00186C50) = {
#include "data_inc/l05/D_L05_00186C50.inc"
};

MapIcon D_L05_00186D90[] DATA_SECTION(D_L05_00186D90) = {
#include "data_inc/l05/D_L05_00186D90.inc"
};

Mission D_L05_00186EA8[] DATA_SECTION(D_L05_00186EA8) = {
#include "data_inc/l05/D_L05_00186EA8.inc"
};

MapIcon D_L05_00186FC0[] DATA_SECTION(D_L05_00186FC0) = {
#include "data_inc/l05/D_L05_00186FC0.inc"
};

Mission D_L05_001870B0[] DATA_SECTION(D_L05_001870B0) = {
#include "data_inc/l05/D_L05_001870B0.inc"
};

MapIcon D_L05_001871C8[] DATA_SECTION(D_L05_001871C8) = {
#include "data_inc/l05/D_L05_001871C8.inc"
};

Mission D_L05_00187290[] DATA_SECTION(D_L05_00187290) = {
#include "data_inc/l05/D_L05_00187290.inc"
};

MapIcon D_L05_00187308[] DATA_SECTION(D_L05_00187308) = {
#include "data_inc/l05/D_L05_00187308.inc"
};

Mission D_L05_001873A8[] DATA_SECTION(D_L05_001873A8) = {
#include "data_inc/l05/D_L05_001873A8.inc"
};

u32 D_L05_001873F8[] DATA_SECTION(D_L05_001873F8) = {
#include "data_inc/l05/D_L05_001873F8.inc"
};

u16 D_L05_00190000 DATA_SECTION(D_L05_00190000) = 0;

u8 D_L05_00190002[3] DATA_SECTION(D_L05_00190002) = {0};

u8 D_L05_00190005 DATA_SECTION(D_L05_00190005) = 0;

u8 D_L05_00190006[7] DATA_SECTION(D_L05_00190006) = {0};

u8 D_L05_0019000D[7] DATA_SECTION(D_L05_0019000D) = {0};

u8 D_L05_00190014[3] DATA_SECTION(D_L05_00190014) = {0};

u8 D_L05_00190017[2] DATA_SECTION(D_L05_00190017) = {0};

u8 D_L05_00190019[8] DATA_SECTION(D_L05_00190019) = {0};

u8 D_L05_00190021[15] DATA_SECTION(D_L05_00190021) = {0};

u8 D_L05_00190030[9] DATA_SECTION(D_L05_00190030) = {0};

u8 D_L05_00190039[1999] DATA_SECTION(D_L05_00190039) = {0};

u32 D_L05_00190808[15870] DATA_SECTION(D_L05_00190808) = {0};

u16 D_L05_001A0000[3] DATA_SECTION(D_L05_001A0000) = {0};

u8 D_L05_001A0006[3] DATA_SECTION(D_L05_001A0006) = {0};

u8 D_L05_001A0009[8] DATA_SECTION(D_L05_001A0009) = {0};

u8 D_L05_001A0011[9] DATA_SECTION(D_L05_001A0011) = {0};

u16 D_L05_001A001A DATA_SECTION(D_L05_001A001A) = 0;

u32 D_L05_001A001C[2] DATA_SECTION(D_L05_001A001C) = {0};

u8 D_L05_001A0024 DATA_SECTION(D_L05_001A0024) = 0;

u8 D_L05_001A0025[10] DATA_SECTION(D_L05_001A0025) = {0};

u8 D_L05_001A002F[49169] DATA_SECTION(D_L05_001A002F) = {0};

u32 rilgar_moby_groups[4080] DATA_SECTION(D_L05_001AC040) = {0};

u16 D_L05_001B0000 DATA_SECTION(D_L05_001B0000) = 0;

u8 D_L05_001B0002[5] DATA_SECTION(D_L05_001B0002) = {0};

u8 D_L05_001B0007[4] DATA_SECTION(D_L05_001B0007) = {0};

u8 D_L05_001B000B[14] DATA_SECTION(D_L05_001B000B) = {0};

u8 D_L05_001B0019[2] DATA_SECTION(D_L05_001B0019) = {0};

u8 D_L05_001B001B[5] DATA_SECTION(D_L05_001B001B) = {0};

u16 D_L05_001B0020[3] DATA_SECTION(D_L05_001B0020) = {0};

u8 D_L05_001B0026[2275] DATA_SECTION(D_L05_001B0026) = {0};

u8 D_L05_001B0909[39] DATA_SECTION(D_L05_001B0909) = {0};

u32 D_L05_001B0930[] DATA_SECTION(D_L05_001B0930) = {
#include "data_inc/l05/D_L05_001B0930.inc"
};

u32 rilgar_paths[240] DATA_SECTION(D_L05_001B0CB0) = {0};

DialogStep D_L05_001B1070[] DATA_SECTION(D_L05_001B1070) = {
#include "data_inc/l05/D_L05_001B1070.inc"
};
DATA_ALIGNMENT(D_L05_001B1070, u32);

DialogStep D_L05_001B1100[] DATA_SECTION(D_L05_001B1100) = {
#include "data_inc/l05/D_L05_001B1100.inc"
};
DATA_ALIGNMENT(D_L05_001B1100, u32);

DialogStep D_L05_001B1190[] DATA_SECTION(D_L05_001B1190) = {
#include "data_inc/l05/D_L05_001B1190.inc"
};
DATA_ALIGNMENT(D_L05_001B1190, u32);

DialogStep D_L05_001B11E8[] DATA_SECTION(D_L05_001B11E8) = {
#include "data_inc/l05/D_L05_001B11E8.inc"
};
DATA_ALIGNMENT(D_L05_001B11E8, u32);

DialogStep D_L05_001B1240[] DATA_SECTION(D_L05_001B1240) = {
#include "data_inc/l05/D_L05_001B1240.inc"
};
DATA_ALIGNMENT(D_L05_001B1240, u32);

DialogStep D_L05_001B1298[] DATA_SECTION(D_L05_001B1298) = {
#include "data_inc/l05/D_L05_001B1298.inc"
};
DATA_ALIGNMENT(D_L05_001B1298, u32);

DialogStep D_L05_001B12F0[] DATA_SECTION(D_L05_001B12F0) = {
#include "data_inc/l05/D_L05_001B12F0.inc"
};

DialogStep D_L05_001B1360[] DATA_SECTION(D_L05_001B1360) = {
#include "data_inc/l05/D_L05_001B1360.inc"
};

DialogStep D_L05_001B13D0[] DATA_SECTION(D_L05_001B13D0) = {
#include "data_inc/l05/D_L05_001B13D0.inc"
};
DATA_ALIGNMENT(D_L05_001B13D0, u32);

DialogStep D_L05_001B1460[] DATA_SECTION(D_L05_001B1460) = {
#include "data_inc/l05/D_L05_001B1460.inc"
};

DialogStep D_L05_001B1508[] DATA_SECTION(D_L05_001B1508) = {
#include "data_inc/l05/D_L05_001B1508.inc"
};
DATA_ALIGNMENT(D_L05_001B1508, u32);

DialogStep D_L05_001B1598[] DATA_SECTION(D_L05_001B1598) = {
#include "data_inc/l05/D_L05_001B1598.inc"
};
DATA_ALIGNMENT(D_L05_001B1598, u32);

DialogStep D_L05_001B15F0[] DATA_SECTION(D_L05_001B15F0) = {
#include "data_inc/l05/D_L05_001B15F0.inc"
};

DialogStep D_L05_001B1660[] DATA_SECTION(D_L05_001B1660) = {
#include "data_inc/l05/D_L05_001B1660.inc"
};
DATA_ALIGNMENT(D_L05_001B1660, u32);

DialogStep D_L05_001B16F0[] DATA_SECTION(D_L05_001B16F0) = {
#include "data_inc/l05/D_L05_001B16F0.inc"
};
DATA_ALIGNMENT(D_L05_001B16F0, u32);

DialogStep D_L05_001B1780[] DATA_SECTION(D_L05_001B1780) = {
#include "data_inc/l05/D_L05_001B1780.inc"
};
DATA_ALIGNMENT(D_L05_001B1780, u32);

DialogStep D_L05_001B17D8[] DATA_SECTION(D_L05_001B17D8) = {
#include "data_inc/l05/D_L05_001B17D8.inc"
};
DATA_ALIGNMENT(D_L05_001B17D8, u32);

DialogStep D_L05_001B1830[] DATA_SECTION(D_L05_001B1830) = {
#include "data_inc/l05/D_L05_001B1830.inc"
};
DATA_ALIGNMENT(D_L05_001B1830, u32);

DialogStep D_L05_001B1888[] DATA_SECTION(D_L05_001B1888) = {
#include "data_inc/l05/D_L05_001B1888.inc"
};
DATA_ALIGNMENT(D_L05_001B1888, u32);

DialogStep D_L05_001B18E0 DATA_SECTION(D_L05_001B18E0) = {
#include "data_inc/l05/D_L05_001B18E0.inc"
};
DATA_ALIGNMENT(D_L05_001B18E0, u32);

DialogStep D_L05_001B1900[] DATA_SECTION(D_L05_001B1900) = {
#include "data_inc/l05/D_L05_001B1900.inc"
};
DATA_ALIGNMENT(D_L05_001B1900, u32);

DialogStep D_L05_001B1990[] DATA_SECTION(D_L05_001B1990) = {
#include "data_inc/l05/D_L05_001B1990.inc"
};
DATA_ALIGNMENT(D_L05_001B1990, u32);

DialogStep D_L05_001B1A20[] DATA_SECTION(D_L05_001B1A20) = {
#include "data_inc/l05/D_L05_001B1A20.inc"
};

DialogStep D_L05_001B1A58 DATA_SECTION(D_L05_001B1A58) = {
#include "data_inc/l05/D_L05_001B1A58.inc"
};
DATA_ALIGNMENT(D_L05_001B1A58, u32);

DialogStep D_L05_001B1A78[] DATA_SECTION(D_L05_001B1A78) = {
#include "data_inc/l05/D_L05_001B1A78.inc"
};
DATA_ALIGNMENT(D_L05_001B1A78, u32);

DialogStep D_L05_001B1B08[] DATA_SECTION(D_L05_001B1B08) = {
#include "data_inc/l05/D_L05_001B1B08.inc"
};
DATA_ALIGNMENT(D_L05_001B1B08, u32);

DialogStep D_L05_001B1B60[] DATA_SECTION(D_L05_001B1B60) = {
#include "data_inc/l05/D_L05_001B1B60.inc"
};
DATA_ALIGNMENT(D_L05_001B1B60, u32);

DialogStep D_L05_001B1BB8[] DATA_SECTION(D_L05_001B1BB8) = {
#include "data_inc/l05/D_L05_001B1BB8.inc"
};
DATA_ALIGNMENT(D_L05_001B1BB8, u32);

DialogStep D_L05_001B1C10[] DATA_SECTION(D_L05_001B1C10) = {
#include "data_inc/l05/D_L05_001B1C10.inc"
};
DATA_ALIGNMENT(D_L05_001B1C10, u32);

DialogStep D_L05_001B1C68[] DATA_SECTION(D_L05_001B1C68) = {
#include "data_inc/l05/D_L05_001B1C68.inc"
};
DATA_ALIGNMENT(D_L05_001B1C68, u32);

DialogStep D_L05_001B1CC0[] DATA_SECTION(D_L05_001B1CC0) = {
#include "data_inc/l05/D_L05_001B1CC0.inc"
};
DATA_ALIGNMENT(D_L05_001B1CC0, u32);

DialogStep D_L05_001B1D18[] DATA_SECTION(D_L05_001B1D18) = {
#include "data_inc/l05/D_L05_001B1D18.inc"
};
DATA_ALIGNMENT(D_L05_001B1D18, u32);

DialogStep D_L05_001B1D70[] DATA_SECTION(D_L05_001B1D70) = {
#include "data_inc/l05/D_L05_001B1D70.inc"
};
DATA_ALIGNMENT(D_L05_001B1D70, u32);

DialogStep D_L05_001B1DC8[] DATA_SECTION(D_L05_001B1DC8) = {
#include "data_inc/l05/D_L05_001B1DC8.inc"
};
DATA_ALIGNMENT(D_L05_001B1DC8, u32);

DialogStep D_L05_001B1E20[] DATA_SECTION(D_L05_001B1E20) = {
#include "data_inc/l05/D_L05_001B1E20.inc"
};
DATA_ALIGNMENT(D_L05_001B1E20, u32);

u32 rilgar_dialogue_step_lists[] DATA_SECTION(D_L05_001B1E78) = {
#include "data_inc/l05/D_L05_001B1E78.inc"
};

unsigned char *rilgar_velocity_particle_texture_ptr[2] DATA_SECTION(D_L05_001B2940) = {0};

u32 rilgar_random_particle_textures_ptr[] DATA_SECTION(D_L05_001B2948) = {
#include "data_inc/l05/D_L05_001B2948.inc"
};

u32 D_L05_001B2BF8[] DATA_SECTION(D_L05_001B2BF8) = {
#include "data_inc/l05/D_L05_001B2BF8.inc"
};

MenuTextItem D_L05_001B2C78[] DATA_SECTION(D_L05_001B2C78) = {
#include "data_inc/l05/D_L05_001B2C78.inc"
};
DATA_ALIGNMENT(D_L05_001B2C78, u32);

MenuListScreen D_L05_001B2CA0 DATA_SECTION(D_L05_001B2CA0) = {
#include "data_inc/l05/D_L05_001B2CA0.inc"
};

char D_L05_001B2CF0[24] DATA_SECTION(D_L05_001B2CF0) =
#include "data_inc/l05/D_L05_001B2CF0.inc"
    ;

MenuTextItem D_L05_001B2D08[] DATA_SECTION(D_L05_001B2D08) = {
#include "data_inc/l05/D_L05_001B2D08.inc"
};

MenuListScreen D_L05_001B2D38 DATA_SECTION(D_L05_001B2D38) = {
#include "data_inc/l05/D_L05_001B2D38.inc"
};

MenuPage D_L05_001B2D88 DATA_SECTION(D_L05_001B2D88) = {
#include "data_inc/l05/D_L05_001B2D88.inc"
};

MenuTextItem D_L05_001B2E10[] DATA_SECTION(D_L05_001B2E10) = {
#include "data_inc/l05/D_L05_001B2E10.inc"
};

MenuTextItem D_L05_001B2E28[] DATA_SECTION(D_L05_001B2E28) = {
#include "data_inc/l05/D_L05_001B2E28.inc"
};

MenuTextItem D_L05_001B2E40[] DATA_SECTION(D_L05_001B2E40) = {
#include "data_inc/l05/D_L05_001B2E40.inc"
};

MenuTextItem D_L05_001B2E58[] DATA_SECTION(D_L05_001B2E58) = {
#include "data_inc/l05/D_L05_001B2E58.inc"
};

MenuTextItem D_L05_001B2E70[] DATA_SECTION(D_L05_001B2E70) = {
#include "data_inc/l05/D_L05_001B2E70.inc"
};

MenuTextItem D_L05_001B2E88[] DATA_SECTION(D_L05_001B2E88) = {
#include "data_inc/l05/D_L05_001B2E88.inc"
};

MenuTextItem D_L05_001B2EA0[] DATA_SECTION(D_L05_001B2EA0) = {
#include "data_inc/l05/D_L05_001B2EA0.inc"
};

MenuListScreen D_L05_001B2EB8 DATA_SECTION(D_L05_001B2EB8) = {
#include "data_inc/l05/D_L05_001B2EB8.inc"
};

MenuListScreen D_L05_001B2F08 DATA_SECTION(D_L05_001B2F08) = {
#include "data_inc/l05/D_L05_001B2F08.inc"
};

MenuListScreen D_L05_001B2F58 DATA_SECTION(D_L05_001B2F58) = {
#include "data_inc/l05/D_L05_001B2F58.inc"
};

MenuListScreen D_L05_001B2FA8 DATA_SECTION(D_L05_001B2FA8) = {
#include "data_inc/l05/D_L05_001B2FA8.inc"
};

MenuListScreen D_L05_001B2FF8 DATA_SECTION(D_L05_001B2FF8) = {
#include "data_inc/l05/D_L05_001B2FF8.inc"
};

MenuListScreen D_L05_001B3048 DATA_SECTION(D_L05_001B3048) = {
#include "data_inc/l05/D_L05_001B3048.inc"
};

MenuListScreen D_L05_001B3098 DATA_SECTION(D_L05_001B3098) = {
#include "data_inc/l05/D_L05_001B3098.inc"
};

MenuPage D_L05_001B30E8 DATA_SECTION(D_L05_001B30E8) = {
#include "data_inc/l05/D_L05_001B30E8.inc"
};

MenuLabelScreen D_L05_001B3170 DATA_SECTION(D_L05_001B3170) = {
#include "data_inc/l05/D_L05_001B3170.inc"
};

MenuLabelScreen D_L05_001B31C8 DATA_SECTION(D_L05_001B31C8) = {
#include "data_inc/l05/D_L05_001B31C8.inc"
};

MenuLabelScreen D_L05_001B3220 DATA_SECTION(D_L05_001B3220) = {
#include "data_inc/l05/D_L05_001B3220.inc"
};

MenuLabelScreen D_L05_001B3278 DATA_SECTION(D_L05_001B3278) = {
#include "data_inc/l05/D_L05_001B3278.inc"
};

MenuLabelScreen D_L05_001B32D0 DATA_SECTION(D_L05_001B32D0) = {
#include "data_inc/l05/D_L05_001B32D0.inc"
};

MenuLabelScreen D_L05_001B3328 DATA_SECTION(D_L05_001B3328) = {
#include "data_inc/l05/D_L05_001B3328.inc"
};

u32 D_L05_001B3380[] DATA_SECTION(D_L05_001B3380) = {
#include "data_inc/l05/D_L05_001B3380.inc"
};

u32 D_L05_001B33E8[] DATA_SECTION(D_L05_001B33E8) = {
#include "data_inc/l05/D_L05_001B33E8.inc"
};

u32 D_L05_001B3450[] DATA_SECTION(D_L05_001B3450) = {
#include "data_inc/l05/D_L05_001B3450.inc"
};

u32 D_L05_001B34B8[] DATA_SECTION(D_L05_001B34B8) = {
#include "data_inc/l05/D_L05_001B34B8.inc"
};

MenuGridCell D_L05_001B3520[] DATA_SECTION(D_L05_001B3520) = {
#include "data_inc/l05/D_L05_001B3520.inc"
};
DATA_ALIGNMENT(D_L05_001B3520, u32);

MenuGridCell D_L05_001B3560[] DATA_SECTION(D_L05_001B3560) = {
#include "data_inc/l05/D_L05_001B3560.inc"
};
DATA_ALIGNMENT(D_L05_001B3560, u16);

MenuGridCell D_L05_001B3580[] DATA_SECTION(D_L05_001B3580) = {
#include "data_inc/l05/D_L05_001B3580.inc"
};
DATA_ALIGNMENT(D_L05_001B3580, u16);

MenuGridCell D_L05_001B35A0[] DATA_SECTION(D_L05_001B35A0) = {
#include "data_inc/l05/D_L05_001B35A0.inc"
};
DATA_ALIGNMENT(D_L05_001B35A0, u32);

MenuPage D_L05_001B35B8 DATA_SECTION(D_L05_001B35B8) = {
#include "data_inc/l05/D_L05_001B35B8.inc"
};

MenuLabelScreen D_L05_001B3640 DATA_SECTION(D_L05_001B3640) = {
#include "data_inc/l05/D_L05_001B3640.inc"
};

u32 D_L05_001B3698[] DATA_SECTION(D_L05_001B3698) = {
#include "data_inc/l05/D_L05_001B3698.inc"
};

u32 D_L05_001B3758[] DATA_SECTION(D_L05_001B3758) = {
#include "data_inc/l05/D_L05_001B3758.inc"
};

u32 D_L05_001B3880[] DATA_SECTION(D_L05_001B3880) = {
#include "data_inc/l05/D_L05_001B3880.inc"
};

u32 D_L05_001B3940[] DATA_SECTION(D_L05_001B3940) = {
#include "data_inc/l05/D_L05_001B3940.inc"
};

MenuTextItem D_L05_001B39A8[] DATA_SECTION(D_L05_001B39A8) = {
#include "data_inc/l05/D_L05_001B39A8.inc"
};
DATA_ALIGNMENT(D_L05_001B39A8, u32);

MenuListScreen D_L05_001B39D0 DATA_SECTION(D_L05_001B39D0) = {
#include "data_inc/l05/D_L05_001B39D0.inc"
};

MenuGridCell D_L05_001B3A20[] DATA_SECTION(D_L05_001B3A20) = {
#include "data_inc/l05/D_L05_001B3A20.inc"
};
DATA_ALIGNMENT(D_L05_001B3A20, u16);

MenuPage D_L05_001B3AB8 DATA_SECTION(D_L05_001B3AB8) = {
#include "data_inc/l05/D_L05_001B3AB8.inc"
};

MenuLabelScreen D_L05_001B3B40 DATA_SECTION(D_L05_001B3B40) = {
#include "data_inc/l05/D_L05_001B3B40.inc"
};

u32 D_L05_001B3B98[] DATA_SECTION(D_L05_001B3B98) = {
#include "data_inc/l05/D_L05_001B3B98.inc"
};

u32 D_L05_001B3C00[] DATA_SECTION(D_L05_001B3C00) = {
#include "data_inc/l05/D_L05_001B3C00.inc"
};

u32 D_L05_001B3C68[] DATA_SECTION(D_L05_001B3C68) = {
#include "data_inc/l05/D_L05_001B3C68.inc"
};

MenuPage D_L05_001B3D18 DATA_SECTION(D_L05_001B3D18) = {
#include "data_inc/l05/D_L05_001B3D18.inc"
};

MenuLabelScreen D_L05_001B3DA0 DATA_SECTION(D_L05_001B3DA0) = {
#include "data_inc/l05/D_L05_001B3DA0.inc"
};

MenuLabelScreen D_L05_001B3DF8 DATA_SECTION(D_L05_001B3DF8) = {
#include "data_inc/l05/D_L05_001B3DF8.inc"
};

u32 D_L05_001B3E50[] DATA_SECTION(D_L05_001B3E50) = {
#include "data_inc/l05/D_L05_001B3E50.inc"
};

u32 D_L05_001B3EB8[] DATA_SECTION(D_L05_001B3EB8) = {
#include "data_inc/l05/D_L05_001B3EB8.inc"
};

u32 D_L05_001B3F20[] DATA_SECTION(D_L05_001B3F20) = {
#include "data_inc/l05/D_L05_001B3F20.inc"
};

MenuStreamScreen D_L05_001B4000 DATA_SECTION(D_L05_001B4000) = {
#include "data_inc/l05/D_L05_001B4000.inc"
};

MenuLabelScreen D_L05_001B4068 DATA_SECTION(D_L05_001B4068) = {
#include "data_inc/l05/D_L05_001B4068.inc"
};

u32 D_L05_001B40C0[] DATA_SECTION(D_L05_001B40C0) = {
#include "data_inc/l05/D_L05_001B40C0.inc"
};

MenuLabelScreen D_L05_001B4140 DATA_SECTION(D_L05_001B4140) = {
#include "data_inc/l05/D_L05_001B4140.inc"
};

MenuPage D_L05_001B4198 DATA_SECTION(D_L05_001B4198) = {
#include "data_inc/l05/D_L05_001B4198.inc"
};

MenuStreamScreen D_L05_001B4220 DATA_SECTION(D_L05_001B4220) = {
#include "data_inc/l05/D_L05_001B4220.inc"
};

MenuLabelScreen D_L05_001B4288 DATA_SECTION(D_L05_001B4288) = {
#include "data_inc/l05/D_L05_001B4288.inc"
};

MenuTextItem D_L05_001B42E0[] DATA_SECTION(D_L05_001B42E0) = {
#include "data_inc/l05/D_L05_001B42E0.inc"
};

u32 D_L05_001B4328[] DATA_SECTION(D_L05_001B4328) = {
#include "data_inc/l05/D_L05_001B4328.inc"
};

MenuLabelScreen D_L05_001B4340 DATA_SECTION(D_L05_001B4340) = {
#include "data_inc/l05/D_L05_001B4340.inc"
};

MenuListScreen D_L05_001B4398 DATA_SECTION(D_L05_001B4398) = {
#include "data_inc/l05/D_L05_001B4398.inc"
};

MenuTextItem D_L05_001B43E8[] DATA_SECTION(D_L05_001B43E8) = {
#include "data_inc/l05/D_L05_001B43E8.inc"
};
DATA_ALIGNMENT(D_L05_001B43E8, u32);

MenuListScreen D_L05_001B4410 DATA_SECTION(D_L05_001B4410) = {
#include "data_inc/l05/D_L05_001B4410.inc"
};

MenuPage D_L05_001B4460 DATA_SECTION(D_L05_001B4460) = {
#include "data_inc/l05/D_L05_001B4460.inc"
};

MenuLabelScreen D_L05_001B44E8 DATA_SECTION(D_L05_001B44E8) = {
#include "data_inc/l05/D_L05_001B44E8.inc"
};

MenuTextItem D_L05_001B4540[] DATA_SECTION(D_L05_001B4540) = {
#include "data_inc/l05/D_L05_001B4540.inc"
};
DATA_ALIGNMENT(D_L05_001B4540, u32);

MenuListScreen D_L05_001B4C58 DATA_SECTION(D_L05_001B4C58) = {
#include "data_inc/l05/D_L05_001B4C58.inc"
};

MenuLabelScreen D_L05_001B4CA8 DATA_SECTION(D_L05_001B4CA8) = {
#include "data_inc/l05/D_L05_001B4CA8.inc"
};

MenuPage D_L05_001B4D00 DATA_SECTION(D_L05_001B4D00) = {
#include "data_inc/l05/D_L05_001B4D00.inc"
};

MenuLabelScreen D_L05_001B4D88 DATA_SECTION(D_L05_001B4D88) = {
#include "data_inc/l05/D_L05_001B4D88.inc"
};

u32 D_L05_001B4DE0[] DATA_SECTION(D_L05_001B4DE0) = {
#include "data_inc/l05/D_L05_001B4DE0.inc"
};

MenuPage D_L05_001B4E48 DATA_SECTION(D_L05_001B4E48) = {
#include "data_inc/l05/D_L05_001B4E48.inc"
};

MenuLabelScreen D_L05_001B4ED0 DATA_SECTION(D_L05_001B4ED0) = {
#include "data_inc/l05/D_L05_001B4ED0.inc"
};

u32 D_L05_001B4F28[] DATA_SECTION(D_L05_001B4F28) = {
#include "data_inc/l05/D_L05_001B4F28.inc"
};

MenuListScreen D_L05_001B5040 DATA_SECTION(D_L05_001B5040) = {
#include "data_inc/l05/D_L05_001B5040.inc"
};

MenuStreamScreen D_L05_001B5090 DATA_SECTION(D_L05_001B5090) = {
#include "data_inc/l05/D_L05_001B5090.inc"
};

MenuLabelScreen D_L05_001B50F8 DATA_SECTION(D_L05_001B50F8) = {
#include "data_inc/l05/D_L05_001B50F8.inc"
};

MenuPage D_L05_001B5150 DATA_SECTION(D_L05_001B5150) = {
#include "data_inc/l05/D_L05_001B5150.inc"
};

MenuLabelScreen D_L05_001B51D8 DATA_SECTION(D_L05_001B51D8) = {
#include "data_inc/l05/D_L05_001B51D8.inc"
};

MenuStreamScreen D_L05_001B5230 DATA_SECTION(D_L05_001B5230) = {
#include "data_inc/l05/D_L05_001B5230.inc"
};

MenuTextItem D_L05_001B5298[] DATA_SECTION(D_L05_001B5298) = {
#include "data_inc/l05/D_L05_001B5298.inc"
};

MenuListScreen D_L05_001B52F8 DATA_SECTION(D_L05_001B52F8) = {
#include "data_inc/l05/D_L05_001B52F8.inc"
};

u32 D_L05_001B5348[] DATA_SECTION(D_L05_001B5348) = {
#include "data_inc/l05/D_L05_001B5348.inc"
};

MenuLabelScreen D_L05_001B5368 DATA_SECTION(D_L05_001B5368) = {
#include "data_inc/l05/D_L05_001B5368.inc"
};

MenuPage D_L05_001B53C0 DATA_SECTION(D_L05_001B53C0) = {
#include "data_inc/l05/D_L05_001B53C0.inc"
};

MenuLabelScreen D_L05_001B5448 DATA_SECTION(D_L05_001B5448) = {
#include "data_inc/l05/D_L05_001B5448.inc"
};

u32 D_L05_001B54A0[] DATA_SECTION(D_L05_001B54A0) = {
#include "data_inc/l05/D_L05_001B54A0.inc"
};

u32 D_L05_001B54E0[] DATA_SECTION(D_L05_001B54E0) = {
#include "data_inc/l05/D_L05_001B54E0.inc"
};

MenuPage D_L05_001B5520 DATA_SECTION(D_L05_001B5520) = {
#include "data_inc/l05/D_L05_001B5520.inc"
};

MenuLabelScreen D_L05_001B55A8 DATA_SECTION(D_L05_001B55A8) = {
#include "data_inc/l05/D_L05_001B55A8.inc"
};

u32 D_L05_001B5600[] DATA_SECTION(D_L05_001B5600) = {
#include "data_inc/l05/D_L05_001B5600.inc"
};

MenuStreamScreen D_L05_001B5668 DATA_SECTION(D_L05_001B5668) = {
#include "data_inc/l05/D_L05_001B5668.inc"
};

MenuLabelScreen D_L05_001B56D0 DATA_SECTION(D_L05_001B56D0) = {
#include "data_inc/l05/D_L05_001B56D0.inc"
};

u32 D_L05_001B5728[] DATA_SECTION(D_L05_001B5728) = {
#include "data_inc/l05/D_L05_001B5728.inc"
};

u32 D_L05_001B57E8[] DATA_SECTION(D_L05_001B57E8) = {
#include "data_inc/l05/D_L05_001B57E8.inc"
};

MenuPage D_L05_001B58A8 DATA_SECTION(D_L05_001B58A8) = {
#include "data_inc/l05/D_L05_001B58A8.inc"
};

MenuLabelScreen D_L05_001B5930 DATA_SECTION(D_L05_001B5930) = {
#include "data_inc/l05/D_L05_001B5930.inc"
};

u32 D_L05_001B5988[] DATA_SECTION(D_L05_001B5988) = {
#include "data_inc/l05/D_L05_001B5988.inc"
};

MenuStreamScreen D_L05_001B59F0 DATA_SECTION(D_L05_001B59F0) = {
#include "data_inc/l05/D_L05_001B59F0.inc"
};

MenuLabelScreen D_L05_001B5A58 DATA_SECTION(D_L05_001B5A58) = {
#include "data_inc/l05/D_L05_001B5A58.inc"
};

MenuLabelScreen D_L05_001B5AB0 DATA_SECTION(D_L05_001B5AB0) = {
#include "data_inc/l05/D_L05_001B5AB0.inc"
};

MenuPage D_L05_001B5B08 DATA_SECTION(D_L05_001B5B08) = {
#include "data_inc/l05/D_L05_001B5B08.inc"
};

MenuLabelScreen D_L05_001B5B90 DATA_SECTION(D_L05_001B5B90) = {
#include "data_inc/l05/D_L05_001B5B90.inc"
};

MenuTextItem D_L05_001B5BE8[] DATA_SECTION(D_L05_001B5BE8) = {
#include "data_inc/l05/D_L05_001B5BE8.inc"
};
DATA_ALIGNMENT(D_L05_001B5BE8, u32);

u32 D_L05_001B5C10[] DATA_SECTION(D_L05_001B5C10) = {
#include "data_inc/l05/D_L05_001B5C10.inc"
};

MenuLabelScreen D_L05_001B5CD8 DATA_SECTION(D_L05_001B5CD8) = {
#include "data_inc/l05/D_L05_001B5CD8.inc"
};

u32 D_L05_001B5D30[] DATA_SECTION(D_L05_001B5D30) = {
#include "data_inc/l05/D_L05_001B5D30.inc"
};

u32 D_L05_001B5D58[] DATA_SECTION(D_L05_001B5D58) = {
#include "data_inc/l05/D_L05_001B5D58.inc"
};

MenuPage D_L05_001B5D98 DATA_SECTION(D_L05_001B5D98) = {
#include "data_inc/l05/D_L05_001B5D98.inc"
};

MenuLabelScreen D_L05_001B5E20 DATA_SECTION(D_L05_001B5E20) = {
#include "data_inc/l05/D_L05_001B5E20.inc"
};

u32 D_L05_001B5E78[] DATA_SECTION(D_L05_001B5E78) = {
#include "data_inc/l05/D_L05_001B5E78.inc"
};

MenuPage D_L05_001B5EC8 DATA_SECTION(D_L05_001B5EC8) = {
#include "data_inc/l05/D_L05_001B5EC8.inc"
};

u32 D_L05_001B5F50[] DATA_SECTION(D_L05_001B5F50) = {
#include "data_inc/l05/D_L05_001B5F50.inc"
};

MenuLabelScreen D_L05_001B5FD8 DATA_SECTION(D_L05_001B5FD8) = {
#include "data_inc/l05/D_L05_001B5FD8.inc"
};

MenuLabelScreen D_L05_001B6030 DATA_SECTION(D_L05_001B6030) = {
#include "data_inc/l05/D_L05_001B6030.inc"
};

u32 D_L05_001B6088[] DATA_SECTION(D_L05_001B6088) = {
#include "data_inc/l05/D_L05_001B6088.inc"
};

u32 D_L05_001B60E0[] DATA_SECTION(D_L05_001B60E0) = {
#include "data_inc/l05/D_L05_001B60E0.inc"
};

u32 D_L05_001B6130[] DATA_SECTION(D_L05_001B6130) = {
#include "data_inc/l05/D_L05_001B6130.inc"
};

MenuTextItem D_L05_001B6180[] DATA_SECTION(D_L05_001B6180) = {
#include "data_inc/l05/D_L05_001B6180.inc"
};
DATA_ALIGNMENT(D_L05_001B6180, u32);

MenuListScreen D_L05_001B61A8 DATA_SECTION(D_L05_001B61A8) = {
#include "data_inc/l05/D_L05_001B61A8.inc"
};

MenuStreamScreen D_L05_001B61F8 DATA_SECTION(D_L05_001B61F8) = {
#include "data_inc/l05/D_L05_001B61F8.inc"
};

MenuPage D_L05_001B6260 DATA_SECTION(D_L05_001B6260) = {
#include "data_inc/l05/D_L05_001B6260.inc"
};

MenuLabelScreen D_L05_001B62E8 DATA_SECTION(D_L05_001B62E8) = {
#include "data_inc/l05/D_L05_001B62E8.inc"
};

u32 D_L05_001B6340[] DATA_SECTION(D_L05_001B6340) = {
#include "data_inc/l05/D_L05_001B6340.inc"
};

u32 D_L05_001B63A0[] DATA_SECTION(D_L05_001B63A0) = {
#include "data_inc/l05/D_L05_001B63A0.inc"
};

MenuPage D_L05_001B63E0 DATA_SECTION(D_L05_001B63E0) = {
#include "data_inc/l05/D_L05_001B63E0.inc"
};

u32 D_L05_001B6468[] DATA_SECTION(D_L05_001B6468) = {
#include "data_inc/l05/D_L05_001B6468.inc"
};

MenuPage D_L05_001B64B8 DATA_SECTION(D_L05_001B64B8) = {
#include "data_inc/l05/D_L05_001B64B8.inc"
};

MenuLabelScreen D_L05_001B6540 DATA_SECTION(D_L05_001B6540) = {
#include "data_inc/l05/D_L05_001B6540.inc"
};

MenuStreamScreen D_L05_001B6598 DATA_SECTION(D_L05_001B6598) = {
#include "data_inc/l05/D_L05_001B6598.inc"
};

u32 D_L05_001B6600[] DATA_SECTION(D_L05_001B6600) = {
#include "data_inc/l05/D_L05_001B6600.inc"
};

u32 D_L05_001B6660[] DATA_SECTION(D_L05_001B6660) = {
#include "data_inc/l05/D_L05_001B6660.inc"
};

u32 D_L05_001B66C8[] DATA_SECTION(D_L05_001B66C8) = {
#include "data_inc/l05/D_L05_001B66C8.inc"
};

u32 D_L05_001B6788[] DATA_SECTION(D_L05_001B6788) = {
#include "data_inc/l05/D_L05_001B6788.inc"
};

MenuLabelScreen D_L05_001B67B0 DATA_SECTION(D_L05_001B67B0) = {
#include "data_inc/l05/D_L05_001B67B0.inc"
};

u32 D_L05_001B6808[] DATA_SECTION(D_L05_001B6808) = {
#include "data_inc/l05/D_L05_001B6808.inc"
};

MenuLabelScreen D_L05_001B6830 DATA_SECTION(D_L05_001B6830) = {
#include "data_inc/l05/D_L05_001B6830.inc"
};

MenuPage D_L05_001B6888 DATA_SECTION(D_L05_001B6888) = {
#include "data_inc/l05/D_L05_001B6888.inc"
};

MenuStreamScreen D_L05_001B6910 DATA_SECTION(D_L05_001B6910) = {
#include "data_inc/l05/D_L05_001B6910.inc"
};

u32 D_L05_001B6978[] DATA_SECTION(D_L05_001B6978) = {
#include "data_inc/l05/D_L05_001B6978.inc"
};

u32 D_L05_001B6AB8[] DATA_SECTION(D_L05_001B6AB8) = {
#include "data_inc/l05/D_L05_001B6AB8.inc"
};

u32 D_L05_001B6B60[] DATA_SECTION(D_L05_001B6B60) = {
#include "data_inc/l05/D_L05_001B6B60.inc"
};

u32 D_L05_001B6B90[] DATA_SECTION(D_L05_001B6B90) = {
#include "data_inc/l05/D_L05_001B6B90.inc"
};

MenuListScreen D_L05_001B6C80 DATA_SECTION(D_L05_001B6C80) = {
#include "data_inc/l05/D_L05_001B6C80.inc"
};

u32 D_L05_001B6CD0[] DATA_SECTION(D_L05_001B6CD0) = {
#include "data_inc/l05/D_L05_001B6CD0.inc"
};

u32 D_L05_001B6D50[] DATA_SECTION(D_L05_001B6D50) = {
#include "data_inc/l05/D_L05_001B6D50.inc"
};

u32 D_L05_001B6DB8[] DATA_SECTION(D_L05_001B6DB8) = {
#include "data_inc/l05/D_L05_001B6DB8.inc"
};

u32 D_L05_001B6F00[] DATA_SECTION(D_L05_001B6F00) = {
#include "data_inc/l05/D_L05_001B6F00.inc"
};

u32 D_L05_001B6F50[] DATA_SECTION(D_L05_001B6F50) = {
#include "data_inc/l05/D_L05_001B6F50.inc"
};

MenuTextItem D_L05_001B6FA8[] DATA_SECTION(D_L05_001B6FA8) = {
#include "data_inc/l05/D_L05_001B6FA8.inc"
};
DATA_ALIGNMENT(D_L05_001B6FA8, u32);

MenuListScreen D_L05_001B6FD0 DATA_SECTION(D_L05_001B6FD0) = {
#include "data_inc/l05/D_L05_001B6FD0.inc"
};

MenuPage D_L05_001B7020 DATA_SECTION(D_L05_001B7020) = {
#include "data_inc/l05/D_L05_001B7020.inc"
};

MenuLabelScreen D_L05_001B70A8 DATA_SECTION(D_L05_001B70A8) = {
#include "data_inc/l05/D_L05_001B70A8.inc"
};

MenuTextItem D_L05_001B7100[] DATA_SECTION(D_L05_001B7100) = {
#include "data_inc/l05/D_L05_001B7100.inc"
};

int D_L05_001B7178[] DATA_SECTION(D_L05_001B7178) = {
#include "data_inc/l05/D_L05_001B7178.inc"
};

MenuLabelScreen D_L05_001B71A0 DATA_SECTION(D_L05_001B71A0) = {
#include "data_inc/l05/D_L05_001B71A0.inc"
};

MenuListScreen D_L05_001B71F8 DATA_SECTION(D_L05_001B71F8) = {
#include "data_inc/l05/D_L05_001B71F8.inc"
};

u32 D_L05_001B7248[] DATA_SECTION(D_L05_001B7248) = {
#include "data_inc/l05/D_L05_001B7248.inc"
};

MenuLabelScreen D_L05_001B73C0 DATA_SECTION(D_L05_001B73C0) = {
#include "data_inc/l05/D_L05_001B73C0.inc"
};

u32 D_L05_001B7418[] DATA_SECTION(D_L05_001B7418) = {
#include "data_inc/l05/D_L05_001B7418.inc"
};

MenuStreamScreen D_L05_001B7470 DATA_SECTION(D_L05_001B7470) = {
#include "data_inc/l05/D_L05_001B7470.inc"
};

MenuStreamScreen D_L05_001B74D8 DATA_SECTION(D_L05_001B74D8) = {
#include "data_inc/l05/D_L05_001B74D8.inc"
};

MenuPage D_L05_001B7540 DATA_SECTION(D_L05_001B7540) = {
#include "data_inc/l05/D_L05_001B7540.inc"
};

MenuLabelScreen D_L05_001B75C8 DATA_SECTION(D_L05_001B75C8) = {
#include "data_inc/l05/D_L05_001B75C8.inc"
};

u32 D_L05_001B7620[] DATA_SECTION(D_L05_001B7620) = {
#include "data_inc/l05/D_L05_001B7620.inc"
};

MenuStreamScreen D_L05_001B7678 DATA_SECTION(D_L05_001B7678) = {
#include "data_inc/l05/D_L05_001B7678.inc"
};

MenuTextItem D_L05_001B76E0[] DATA_SECTION(D_L05_001B76E0) = {
#include "data_inc/l05/D_L05_001B76E0.inc"
};
DATA_ALIGNMENT(D_L05_001B76E0, u32);

u32 D_L05_001B7858[] DATA_SECTION(D_L05_001B7858) = {
#include "data_inc/l05/D_L05_001B7858.inc"
};

MenuLabelScreen D_L05_001B7948 DATA_SECTION(D_L05_001B7948) = {
#include "data_inc/l05/D_L05_001B7948.inc"
};

MenuListScreen D_L05_001B79A0 DATA_SECTION(D_L05_001B79A0) = {
#include "data_inc/l05/D_L05_001B79A0.inc"
};

MenuPage D_L05_001B79F0 DATA_SECTION(D_L05_001B79F0) = {
#include "data_inc/l05/D_L05_001B79F0.inc"
};

u32 D_L05_001B7A78[] DATA_SECTION(D_L05_001B7A78) = {
#include "data_inc/l05/D_L05_001B7A78.inc"
};

MenuTextItem D_L05_001B7B38[] DATA_SECTION(D_L05_001B7B38) = {
#include "data_inc/l05/D_L05_001B7B38.inc"
};
DATA_ALIGNMENT(D_L05_001B7B38, u32);

u32 D_L05_001B7B60[] DATA_SECTION(D_L05_001B7B60) = {
#include "data_inc/l05/D_L05_001B7B60.inc"
};

u32 D_L05_001B7C60[] DATA_SECTION(D_L05_001B7C60) = {
#include "data_inc/l05/D_L05_001B7C60.inc"
};

u32 D_L05_001B7CB8[] DATA_SECTION(D_L05_001B7CB8) = {
#include "data_inc/l05/D_L05_001B7CB8.inc"
};

u32 D_L05_001B7D40[] DATA_SECTION(D_L05_001B7D40) = {
#include "data_inc/l05/D_L05_001B7D40.inc"
};

u32 D_L05_001B7D98[] DATA_SECTION(D_L05_001B7D98) = {
#include "data_inc/l05/D_L05_001B7D98.inc"
};

int D_L05_001B7DEC DATA_SECTION(D_L05_001B7DEC) = {0};

MenuStreamScreen D_L05_001B7DF0 DATA_SECTION(D_L05_001B7DF0) = {
#include "data_inc/l05/D_L05_001B7DF0.inc"
};

u32 D_L05_001B7E58[] DATA_SECTION(D_L05_001B7E58) = {
#include "data_inc/l05/D_L05_001B7E58.inc"
};

MenuStreamScreen D_L05_001B7EE0 DATA_SECTION(D_L05_001B7EE0) = {
#include "data_inc/l05/D_L05_001B7EE0.inc"
};

MenuLabelScreen D_L05_001B7F48 DATA_SECTION(D_L05_001B7F48) = {
#include "data_inc/l05/D_L05_001B7F48.inc"
};

MenuTextItem D_L05_001B7FA0[] DATA_SECTION(D_L05_001B7FA0) = {
#include "data_inc/l05/D_L05_001B7FA0.inc"
};

MenuListScreen D_L05_001B7FD0 DATA_SECTION(D_L05_001B7FD0) = {
#include "data_inc/l05/D_L05_001B7FD0.inc"
};

u32 D_L05_001B8020[] DATA_SECTION(D_L05_001B8020) = {
#include "data_inc/l05/D_L05_001B8020.inc"
};

MenuLabelScreen D_L05_001B8098 DATA_SECTION(D_L05_001B8098) = {
#include "data_inc/l05/D_L05_001B8098.inc"
};

MenuPage D_L05_001B80F0 DATA_SECTION(D_L05_001B80F0) = {
#include "data_inc/l05/D_L05_001B80F0.inc"
};

MenuLabelScreen D_L05_001B8178 DATA_SECTION(D_L05_001B8178) = {
#include "data_inc/l05/D_L05_001B8178.inc"
};

MenuTextItem D_L05_001B81D0[] DATA_SECTION(D_L05_001B81D0) = {
#include "data_inc/l05/D_L05_001B81D0.inc"
};

MenuListScreen D_L05_001B8200 DATA_SECTION(D_L05_001B8200) = {
#include "data_inc/l05/D_L05_001B8200.inc"
};

MenuStreamScreen D_L05_001B8250 DATA_SECTION(D_L05_001B8250) = {
#include "data_inc/l05/D_L05_001B8250.inc"
};

MenuTextItem D_L05_001B82B8[] DATA_SECTION(D_L05_001B82B8) = {
#include "data_inc/l05/D_L05_001B82B8.inc"
};
DATA_ALIGNMENT(D_L05_001B82B8, u32);

MenuListScreen D_L05_001B82E0 DATA_SECTION(D_L05_001B82E0) = {
#include "data_inc/l05/D_L05_001B82E0.inc"
};

MenuPage D_L05_001B8330 DATA_SECTION(D_L05_001B8330) = {
#include "data_inc/l05/D_L05_001B8330.inc"
};

MenuLabelScreen D_L05_001B83B8 DATA_SECTION(D_L05_001B83B8) = {
#include "data_inc/l05/D_L05_001B83B8.inc"
};

MenuOption D_L05_001B8410[13] DATA_SECTION(D_L05_001B8410) = {0};
DATA_ALIGNMENT(D_L05_001B8410, u32);

u32 D_L05_001B8518[] DATA_SECTION(D_L05_001B8518) = {
#include "data_inc/l05/D_L05_001B8518.inc"
};

MenuTextItem D_L05_001B8558[] DATA_SECTION(D_L05_001B8558) = {
#include "data_inc/l05/D_L05_001B8558.inc"
};
DATA_ALIGNMENT(D_L05_001B8558, u32);

MenuListScreen D_L05_001B8580 DATA_SECTION(D_L05_001B8580) = {
#include "data_inc/l05/D_L05_001B8580.inc"
};

MenuPage D_L05_001B85D0 DATA_SECTION(D_L05_001B85D0) = {
#include "data_inc/l05/D_L05_001B85D0.inc"
};

MenuLabelScreen D_L05_001B8658 DATA_SECTION(D_L05_001B8658) = {
#include "data_inc/l05/D_L05_001B8658.inc"
};

MenuTextItem D_L05_001B86B0[] DATA_SECTION(D_L05_001B86B0) = {
#include "data_inc/l05/D_L05_001B86B0.inc"
};
DATA_ALIGNMENT(D_L05_001B86B0, u32);

MenuListScreen D_L05_001B86D8 DATA_SECTION(D_L05_001B86D8) = {
#include "data_inc/l05/D_L05_001B86D8.inc"
};

MenuTextItem D_L05_001B8728[] DATA_SECTION(D_L05_001B8728) = {
#include "data_inc/l05/D_L05_001B8728.inc"
};

MenuListScreen D_L05_001B8890 DATA_SECTION(D_L05_001B8890) = {
#include "data_inc/l05/D_L05_001B8890.inc"
};

MenuPage D_L05_001B88E0 DATA_SECTION(D_L05_001B88E0) = {
#include "data_inc/l05/D_L05_001B88E0.inc"
};

MenuLabelScreen D_L05_001B8968 DATA_SECTION(D_L05_001B8968) = {
#include "data_inc/l05/D_L05_001B8968.inc"
};

MenuTextItem D_L05_001B89C0[] DATA_SECTION(D_L05_001B89C0) = {
#include "data_inc/l05/D_L05_001B89C0.inc"
};

MenuTextItem D_L05_001B89F0[] DATA_SECTION(D_L05_001B89F0) = {
#include "data_inc/l05/D_L05_001B89F0.inc"
};
DATA_ALIGNMENT(D_L05_001B89F0, u32);

MenuTextItem D_L05_001B8A48[] DATA_SECTION(D_L05_001B8A48) = {
#include "data_inc/l05/D_L05_001B8A48.inc"
};
DATA_ALIGNMENT(D_L05_001B8A48, u32);

MenuTextItem D_L05_001B8A88[] DATA_SECTION(D_L05_001B8A88) = {
#include "data_inc/l05/D_L05_001B8A88.inc"
};

MenuTextItem D_L05_001B8AE8[] DATA_SECTION(D_L05_001B8AE8) = {
#include "data_inc/l05/D_L05_001B8AE8.inc"
};
DATA_ALIGNMENT(D_L05_001B8AE8, u32);

MenuTextItem D_L05_001B8B10[] DATA_SECTION(D_L05_001B8B10) = {
#include "data_inc/l05/D_L05_001B8B10.inc"
};

MenuTextItem D_L05_001B8B58[] DATA_SECTION(D_L05_001B8B58) = {
#include "data_inc/l05/D_L05_001B8B58.inc"
};
DATA_ALIGNMENT(D_L05_001B8B58, u32);

MenuTextItem D_L05_001B8B80[] DATA_SECTION(D_L05_001B8B80) = {
#include "data_inc/l05/D_L05_001B8B80.inc"
};
DATA_ALIGNMENT(D_L05_001B8B80, u32);

MenuTextItem D_L05_001B8BC0[] DATA_SECTION(D_L05_001B8BC0) = {
#include "data_inc/l05/D_L05_001B8BC0.inc"
};

MenuTextItem D_L05_001B8C20[] DATA_SECTION(D_L05_001B8C20) = {
#include "data_inc/l05/D_L05_001B8C20.inc"
};
DATA_ALIGNMENT(D_L05_001B8C20, u32);

MenuTextItem D_L05_001B8C48[] DATA_SECTION(D_L05_001B8C48) = {
#include "data_inc/l05/D_L05_001B8C48.inc"
};
DATA_ALIGNMENT(D_L05_001B8C48, u32);

MenuTextItem D_L05_001B8CA0[] DATA_SECTION(D_L05_001B8CA0) = {
#include "data_inc/l05/D_L05_001B8CA0.inc"
};
DATA_ALIGNMENT(D_L05_001B8CA0, u32);

MenuTextItem D_L05_001B8CE0[] DATA_SECTION(D_L05_001B8CE0) = {
#include "data_inc/l05/D_L05_001B8CE0.inc"
};
DATA_ALIGNMENT(D_L05_001B8CE0, u32);

MenuTextItem D_L05_001B8D20[] DATA_SECTION(D_L05_001B8D20) = {
#include "data_inc/l05/D_L05_001B8D20.inc"
};

MenuTextItem D_L05_001B8D68[] DATA_SECTION(D_L05_001B8D68) = {
#include "data_inc/l05/D_L05_001B8D68.inc"
};

MenuTextItem D_L05_001B8DB0[] DATA_SECTION(D_L05_001B8DB0) = {
#include "data_inc/l05/D_L05_001B8DB0.inc"
};

u32 D_L05_001B8DE0[] DATA_SECTION(D_L05_001B8DE0) = {
#include "data_inc/l05/D_L05_001B8DE0.inc"
};

MenuListScreen D_L05_001B8E78 DATA_SECTION(D_L05_001B8E78) = {
#include "data_inc/l05/D_L05_001B8E78.inc"
};

MenuPage D_L05_001B8EC8 DATA_SECTION(D_L05_001B8EC8) = {
#include "data_inc/l05/D_L05_001B8EC8.inc"
};

MenuTextItem D_L05_001B8F50[] DATA_SECTION(D_L05_001B8F50) = {
#include "data_inc/l05/D_L05_001B8F50.inc"
};

MenuTextItem D_L05_001B8F68[] DATA_SECTION(D_L05_001B8F68) = {
#include "data_inc/l05/D_L05_001B8F68.inc"
};

MenuTextItem D_L05_001B8F80[] DATA_SECTION(D_L05_001B8F80) = {
#include "data_inc/l05/D_L05_001B8F80.inc"
};

MenuListScreen D_L05_001B8F98 DATA_SECTION(D_L05_001B8F98) = {
#include "data_inc/l05/D_L05_001B8F98.inc"
};

MenuListScreen D_L05_001B8FE8 DATA_SECTION(D_L05_001B8FE8) = {
#include "data_inc/l05/D_L05_001B8FE8.inc"
};

MenuListScreen D_L05_001B9038 DATA_SECTION(D_L05_001B9038) = {
#include "data_inc/l05/D_L05_001B9038.inc"
};

u32 D_L05_001B9088[] DATA_SECTION(D_L05_001B9088) = {
#include "data_inc/l05/D_L05_001B9088.inc"
};

MenuListScreen D_L05_001B9168 DATA_SECTION(D_L05_001B9168) = {
#include "data_inc/l05/D_L05_001B9168.inc"
};

MenuPage D_L05_001B91B8 DATA_SECTION(D_L05_001B91B8) = {
#include "data_inc/l05/D_L05_001B91B8.inc"
};

MenuPage D_L05_001B9240 DATA_SECTION(D_L05_001B9240) = {
#include "data_inc/l05/D_L05_001B9240.inc"
};

MenuLabelScreen D_L05_001B92C8 DATA_SECTION(D_L05_001B92C8) = {
#include "data_inc/l05/D_L05_001B92C8.inc"
};

MenuTextItem D_L05_001B9320[] DATA_SECTION(D_L05_001B9320) = {
#include "data_inc/l05/D_L05_001B9320.inc"
};

MenuListScreen D_L05_001B9368 DATA_SECTION(D_L05_001B9368) = {
#include "data_inc/l05/D_L05_001B9368.inc"
};

MenuPage D_L05_001B93B8 DATA_SECTION(D_L05_001B93B8) = {
#include "data_inc/l05/D_L05_001B93B8.inc"
};

MenuLabelScreen D_L05_001B9440 DATA_SECTION(D_L05_001B9440) = {
#include "data_inc/l05/D_L05_001B9440.inc"
};

u32 D_L05_001B9498[] DATA_SECTION(D_L05_001B9498) = {
#include "data_inc/l05/D_L05_001B9498.inc"
};

u32 D_L05_001B94C0[] DATA_SECTION(D_L05_001B94C0) = {
#include "data_inc/l05/D_L05_001B94C0.inc"
};

u32 D_L05_001B9500[] DATA_SECTION(D_L05_001B9500) = {
#include "data_inc/l05/D_L05_001B9500.inc"
};

MenuPage D_L05_001B9588 DATA_SECTION(D_L05_001B9588) = {
#include "data_inc/l05/D_L05_001B9588.inc"
};

MenuLabelScreen D_L05_001B9610 DATA_SECTION(D_L05_001B9610) = {
#include "data_inc/l05/D_L05_001B9610.inc"
};

u32 D_L05_001B9668[] DATA_SECTION(D_L05_001B9668) = {
#include "data_inc/l05/D_L05_001B9668.inc"
};

u32 D_L05_001B96B8[] DATA_SECTION(D_L05_001B96B8) = {
#include "data_inc/l05/D_L05_001B96B8.inc"
};

u32 D_L05_001B96E8[] DATA_SECTION(D_L05_001B96E8) = {
#include "data_inc/l05/D_L05_001B96E8.inc"
};

MenuPage D_L05_001B97C0 DATA_SECTION(D_L05_001B97C0) = {
#include "data_inc/l05/D_L05_001B97C0.inc"
};

u32 D_L05_001B9848[] DATA_SECTION(D_L05_001B9848) = {
#include "data_inc/l05/D_L05_001B9848.inc"
};

MenuGridCell D_L05_001BA9F0[15] DATA_SECTION(D_L05_001BA9F0) = {0};
DATA_ALIGNMENT(D_L05_001BA9F0, u16);

int D_L05_001BAA88[16] DATA_SECTION(D_L05_001BAA88) = {0};

MenuGridCell D_L05_001BAAC8[14] DATA_SECTION(D_L05_001BAAC8) = {0};
DATA_ALIGNMENT(D_L05_001BAAC8, u32);

int D_L05_001BAB58[14] DATA_SECTION(D_L05_001BAB58) = {0};

int D_L05_001BAB90[14] DATA_SECTION(D_L05_001BAB90) = {0};

u32 D_L05_001BABC8[134] DATA_SECTION(D_L05_001BABC8) = {0};

u32 rilgar_current_level_state[20] DATA_SECTION(D_L05_001BADE0) = {0};

u32 rilgar_current_moby_states[772] DATA_SECTION(D_L05_001BAE30) = {0};

u32 rilgar_checkpoint_level_state[] DATA_SECTION(D_L05_001BBA40) = {
#include "data_inc/l05/D_L05_001BBA40.inc"
};

float D_L05_001BE5F0[] DATA_SECTION(D_L05_001BE5F0) = {
#include "data_inc/l05/D_L05_001BE5F0.inc"
};

u32 D_L05_001BEC50[] DATA_SECTION(D_L05_001BEC50) = {
#include "data_inc/l05/D_L05_001BEC50.inc"
};

float D_L05_001BF0F0[] DATA_SECTION(D_L05_001BF0F0) = {
#include "data_inc/l05/D_L05_001BF0F0.inc"
};

float D_L05_001BF750[] DATA_SECTION(D_L05_001BF750) = {
#include "data_inc/l05/D_L05_001BF750.inc"
};

u32 D_L05_001BF9C0[] DATA_SECTION(D_L05_001BF9C0) = {
#include "data_inc/l05/D_L05_001BF9C0.inc"
};

float D_L05_001BFB40[] DATA_SECTION(D_L05_001BFB40) = {
#include "data_inc/l05/D_L05_001BFB40.inc"
};

float D_L05_001BFDB0[] DATA_SECTION(D_L05_001BFDB0) = {
#include "data_inc/l05/D_L05_001BFDB0.inc"
};

u8 D_L05_001C0000[] DATA_SECTION(D_L05_001C0000) = {
#include "data_inc/l05/D_L05_001C0000.inc"
};

u8 D_L05_001C0003[] DATA_SECTION(D_L05_001C0003) = {
#include "data_inc/l05/D_L05_001C0003.inc"
};

u8 D_L05_001C0005[] DATA_SECTION(D_L05_001C0005) = {
#include "data_inc/l05/D_L05_001C0005.inc"
};

u8 D_L05_001C0017[] DATA_SECTION(D_L05_001C0017) = {
#include "data_inc/l05/D_L05_001C0017.inc"
};

u8 D_L05_001C001C[] DATA_SECTION(D_L05_001C001C) = {
#include "data_inc/l05/D_L05_001C001C.inc"
};

u8 D_L05_001C001F[] DATA_SECTION(D_L05_001C001F) = {
#include "data_inc/l05/D_L05_001C001F.inc"
};

u8 D_L05_001C0025[] DATA_SECTION(D_L05_001C0025) = {
#include "data_inc/l05/D_L05_001C0025.inc"
};

u32 D_L05_001C00C0[] DATA_SECTION(D_L05_001C00C0) = {
#include "data_inc/l05/D_L05_001C00C0.inc"
};

u32 D_L05_001C03C0[] DATA_SECTION(D_L05_001C03C0) = {
#include "data_inc/l05/D_L05_001C03C0.inc"
};

float D_L05_001C06D0[] DATA_SECTION(D_L05_001C06D0) = {
#include "data_inc/l05/D_L05_001C06D0.inc"
};

u32 D_L05_001C0970[] DATA_SECTION(D_L05_001C0970) = {
#include "data_inc/l05/D_L05_001C0970.inc"
};

u32 D_L05_001C0B50[] DATA_SECTION(D_L05_001C0B50) = {
#include "data_inc/l05/D_L05_001C0B50.inc"
};

char D_L05_001C264C[4] DATA_SECTION(D_L05_001C264C) =
#include "data_inc/l05/D_L05_001C264C.inc"
    ;

u32 D_L05_001C2650[] DATA_SECTION(D_L05_001C2650) = {
#include "data_inc/l05/D_L05_001C2650.inc"
};

u32 D_L05_001C2F10[] DATA_SECTION(D_L05_001C2F10) = {
#include "data_inc/l05/D_L05_001C2F10.inc"
};

u32 D_L05_001C2FA0[] DATA_SECTION(D_L05_001C2FA0) = {
#include "data_inc/l05/D_L05_001C2FA0.inc"
};

u32 D_L05_001C3530[] DATA_SECTION(D_L05_001C3530) = {
#include "data_inc/l05/D_L05_001C3530.inc"
};

u32 D_L05_001C3730[] DATA_SECTION(D_L05_001C3730) = {
#include "data_inc/l05/D_L05_001C3730.inc"
};

u32 rilgar_hero_ledge_shimmy_speeds[] DATA_SECTION(D_L05_001C4430) = {
#include "data_inc/l05/D_L05_001C4430.inc"
};

u32 rilgar_pool_layout[] DATA_SECTION(D_L05_001CB000) = {
#include "data_inc/l05/D_L05_001CB000.inc"
};

float D_L05_001CC0E0[] DATA_SECTION(D_L05_001CC0E0) = {
#include "data_inc/l05/D_L05_001CC0E0.inc"
};

u32 D_L05_001CC4C0[] DATA_SECTION(D_L05_001CC4C0) = {
#include "data_inc/l05/D_L05_001CC4C0.inc"
};

float D_L05_001CC6A0[] DATA_SECTION(D_L05_001CC6A0) = {
#include "data_inc/l05/D_L05_001CC6A0.inc"
};

float D_L05_001CC890[] DATA_SECTION(D_L05_001CC890) = {
#include "data_inc/l05/D_L05_001CC890.inc"
};

u32 D_L05_001CCCB0[] DATA_SECTION(D_L05_001CCCB0) = {
#include "data_inc/l05/D_L05_001CCCB0.inc"
};

float D_L05_001CCEB0[] DATA_SECTION(D_L05_001CCEB0) = {
#include "data_inc/l05/D_L05_001CCEB0.inc"
};

float D_L05_001CD0C0[] DATA_SECTION(D_L05_001CD0C0) = {
#include "data_inc/l05/D_L05_001CD0C0.inc"
};

u32 D_L05_001CD4E0[] DATA_SECTION(D_L05_001CD4E0) = {
#include "data_inc/l05/D_L05_001CD4E0.inc"
};

float D_L05_001CD6E0[] DATA_SECTION(D_L05_001CD6E0) = {
#include "data_inc/l05/D_L05_001CD6E0.inc"
};

float D_L05_001CD8F0[] DATA_SECTION(D_L05_001CD8F0) = {
#include "data_inc/l05/D_L05_001CD8F0.inc"
};

u32 D_L05_001CDBC0[] DATA_SECTION(D_L05_001CDBC0) = {
#include "data_inc/l05/D_L05_001CDBC0.inc"
};

u32 D_L05_001CDD80[] DATA_SECTION(D_L05_001CDD80) = {
#include "data_inc/l05/D_L05_001CDD80.inc"
};

u32 rilgar_ship_trail_uvs[] DATA_SECTION(D_L05_001CE070) = {
#include "data_inc/l05/D_L05_001CE070.inc"
};

u8 D_L05_001D0000 DATA_SECTION(D_L05_001D0000) =
#include "data_inc/l05/D_L05_001D0000.inc"
    ;

u8 D_L05_001D0001[] DATA_SECTION(D_L05_001D0001) = {
#include "data_inc/l05/D_L05_001D0001.inc"
};

u8 D_L05_001D0015[] DATA_SECTION(D_L05_001D0015) = {
#include "data_inc/l05/D_L05_001D0015.inc"
};

u8 D_L05_001D001B[2] DATA_SECTION(D_L05_001D001B) = {0};

u8 D_L05_001D001D[6] DATA_SECTION(D_L05_001D001D) = {0};

u8 D_L05_001D0023 DATA_SECTION(D_L05_001D0023) = 0;

u16 D_L05_001D0024[] DATA_SECTION(D_L05_001D0024) = {
#include "data_inc/l05/D_L05_001D0024.inc"
};

u16 D_L05_001D002E[] DATA_SECTION(D_L05_001D002E) = {
#include "data_inc/l05/D_L05_001D002E.inc"
};

u16 D_L05_001D0A0A[] DATA_SECTION(D_L05_001D0A0A) = {
#include "data_inc/l05/D_L05_001D0A0A.inc"
};

float searchlight_beam_texcoords[] DATA_SECTION(D_L05_001D6B00) = {
#include "data_inc/l05/D_L05_001D6B00.inc"
};

float searchlight_beam_wide_corners[] DATA_SECTION(D_L05_001D6B20) = {
#include "data_inc/l05/D_L05_001D6B20.inc"
};

u32 searchlight_beam_narrow_corners[] DATA_SECTION(D_L05_001D6B60) = {
#include "data_inc/l05/D_L05_001D6B60.inc"
};

u32 l05_water_grids[] DATA_SECTION(D_L05_001D6BC0) = {
#include "data_inc/l05/D_L05_001D6BC0.inc"
};

u16 D_L05_001E0000 DATA_SECTION(D_L05_001E0000) = 0;

u8 D_L05_001E0002[27] DATA_SECTION(D_L05_001E0002) = {0};

u8 D_L05_001E001D DATA_SECTION(D_L05_001E001D) = 0;

u8 D_L05_001E001E[3] DATA_SECTION(D_L05_001E001E) = {0};

u8 D_L05_001E0021[3] DATA_SECTION(D_L05_001E0021) = {0};

u8 D_L05_001E0024[3] DATA_SECTION(D_L05_001E0024) = {0};

u8 D_L05_001E0027[5] DATA_SECTION(D_L05_001E0027) = {0};

u32 D_L05_001E002C DATA_SECTION(D_L05_001E002C) = 0;

u8 D_L05_001E0030[] DATA_SECTION(D_L05_001E0030) = {
#include "data_inc/l05/D_L05_001E0030.inc"
};

u8 D_L05_001E0B0B[] DATA_SECTION(D_L05_001E0B0B) = {
#include "data_inc/l05/D_L05_001E0B0B.inc"
};

u16 D_L05_001EFFF6[5] DATA_SECTION(D_L05_001EFFF6) = {0};

u32 D_L05_001F0000[6] DATA_SECTION(D_L05_001F0000) = {0};

u8 D_L05_001F0018[5] DATA_SECTION(D_L05_001F0018) = {0};

u8 D_L05_001F001D[2] DATA_SECTION(D_L05_001F001D) = {0};

u8 D_L05_001F001F[3] DATA_SECTION(D_L05_001F001F) = {0};

u16 D_L05_001F0022[3] DATA_SECTION(D_L05_001F0022) = {0};

u8 D_L05_001F0028[5] DATA_SECTION(D_L05_001F0028) = {0};

u8 D_L05_001F002D[4] DATA_SECTION(D_L05_001F002D) = {0};

u8 D_L05_001F0031[3035] DATA_SECTION(D_L05_001F0031) = {0};

u32 D_L05_001F0C0C[] DATA_SECTION(D_L05_001F0C0C) = {
#include "data_inc/l05/D_L05_001F0C0C.inc"
};

u8 D_L05_00200000 DATA_SECTION(D_L05_00200000) = 0;

u8 D_L05_00200001[2] DATA_SECTION(D_L05_00200001) = {0};

u8 D_L05_00200003[13] DATA_SECTION(D_L05_00200003) = {0};

u8 D_L05_00200010[3] DATA_SECTION(D_L05_00200010) = {0};

u8 D_L05_00200013[3] DATA_SECTION(D_L05_00200013) = {0};

u8 D_L05_00200016[5] DATA_SECTION(D_L05_00200016) = {0};

u8 D_L05_0020001B[2] DATA_SECTION(D_L05_0020001B) = {0};

u8 D_L05_0020001D DATA_SECTION(D_L05_0020001D) = 0;

u16 D_L05_0020001E DATA_SECTION(D_L05_0020001E) = 0;

u8 D_L05_00200020 DATA_SECTION(D_L05_00200020) = 0;

u8 D_L05_00200021[8] DATA_SECTION(D_L05_00200021) = {0};

u8 D_L05_00200029[215] DATA_SECTION(D_L05_00200029) = {0};

u32 D_L05_00200100[] DATA_SECTION(D_L05_00200100) = {
#include "data_inc/l05/D_L05_00200100.inc"
};

u8 D_L05_00202020[95] DATA_SECTION(D_L05_00202020) = {0};

u8 D_L05_0020207F DATA_SECTION(D_L05_0020207F) = 0;

u32 D_L05_00202080[] DATA_SECTION(D_L05_00202080) = {
#include "data_inc/l05/D_L05_00202080.inc"
};

u32 D_L05_002058B0[] DATA_SECTION(D_L05_002058B0) = {
#include "data_inc/l05/D_L05_002058B0.inc"
};

u32 D_L05_00208080[] DATA_SECTION(D_L05_00208080) = {
#include "data_inc/l05/D_L05_00208080.inc"
};

unsigned short rilgar_water_tile_blocks[] DATA_SECTION(D_L05_0020B6C0) = {
#include "data_inc/l05/D_L05_0020B6C0.inc"
};

int rilgar_flood_stage_ticks[] DATA_SECTION(D_L05_0020B720) = {
#include "data_inc/l05/D_L05_0020B720.inc"
};

float rilgar_flood_stage_speeds[] DATA_SECTION(D_L05_0020B738) = {
#include "data_inc/l05/D_L05_0020B738.inc"
};

int rilgar_flood_stage_base_ticks[] DATA_SECTION(D_L05_0020B750) = {
#include "data_inc/l05/D_L05_0020B750.inc"
};

float rilgar_flood_stage_base_speeds[] DATA_SECTION(D_L05_0020B768) = {
#include "data_inc/l05/D_L05_0020B768.inc"
};

int rilgar_pool_tile_places[192] DATA_SECTION(D_L05_0020B780) = {0};

float electric_gate_quad_uvs[] DATA_SECTION(D_L05_0020BA80) = {
#include "data_inc/l05/D_L05_0020BA80.inc"
};

float l05_electric_gate_outer_beam_base_positions[] DATA_SECTION(D_L05_0020BAA0) = {
#include "data_inc/l05/D_L05_0020BAA0.inc"
};

u32 l05_electric_gate_inner_beam_base_positions[] DATA_SECTION(D_L05_0020BAE0) = {
#include "data_inc/l05/D_L05_0020BAE0.inc"
};

u32 D_L05_0020E240[] DATA_SECTION(D_L05_0020E240) = {
#include "data_inc/l05/D_L05_0020E240.inc"
};

u32 D_L05_0020FF20[] DATA_SECTION(D_L05_0020FF20) = {
#include "data_inc/l05/D_L05_0020FF20.inc"
};

u32 D_L05_0020FFB0[] DATA_SECTION(D_L05_0020FFB0) = {
#include "data_inc/l05/D_L05_0020FFB0.inc"
};

u32 D_L05_0020FFD0[] DATA_SECTION(D_L05_0020FFD0) = {
#include "data_inc/l05/D_L05_0020FFD0.inc"
};

u32 D_L05_0020FFF0[] DATA_SECTION(D_L05_0020FFF0) = {
#include "data_inc/l05/D_L05_0020FFF0.inc"
};

u16 D_L05_00210000[] DATA_SECTION(D_L05_00210000) = {
#include "data_inc/l05/D_L05_00210000.inc"
};

u8 D_L05_00210012[] DATA_SECTION(D_L05_00210012) = {
#include "data_inc/l05/D_L05_00210012.inc"
};

u8 D_L05_00210019[] DATA_SECTION(D_L05_00210019) = {
#include "data_inc/l05/D_L05_00210019.inc"
};

u16 D_L05_0021001C DATA_SECTION(D_L05_0021001C) =
#include "data_inc/l05/D_L05_0021001C.inc"
    ;

u8 D_L05_0021001E[] DATA_SECTION(D_L05_0021001E) = {
#include "data_inc/l05/D_L05_0021001E.inc"
};

u8 D_L05_00210021[] DATA_SECTION(D_L05_00210021) = {
#include "data_inc/l05/D_L05_00210021.inc"
};

u8 D_L05_00210023[] DATA_SECTION(D_L05_00210023) = {
#include "data_inc/l05/D_L05_00210023.inc"
};

u8 D_L05_00210D0D[] DATA_SECTION(D_L05_00210D0D) = {
#include "data_inc/l05/D_L05_00210D0D.inc"
};

u32 D_L05_00211E40[] DATA_SECTION(D_L05_00211E40) = {
#include "data_inc/l05/D_L05_00211E40.inc"
};

float rilgar_ocean_grid[] DATA_SECTION(D_L05_00211E60) = {
#include "data_inc/l05/D_L05_00211E60.inc"
};

u32 D_L05_00211E68[] DATA_SECTION(D_L05_00211E68) = {
#include "data_inc/l05/D_L05_00211E68.inc"
};

u32 D_L05_00211EC0[4112] DATA_SECTION(D_L05_00211EC0) = {0};

float rilgar_race_places[] DATA_SECTION(D_L05_00215F00) = {
#include "data_inc/l05/D_L05_00215F00.inc"
};

float D_L05_00215F20[] DATA_SECTION(D_L05_00215F20) = {
#include "data_inc/l05/D_L05_00215F20.inc"
};

float taxi_barrier_points[] DATA_SECTION(D_L05_00215F40) = {
#include "data_inc/l05/D_L05_00215F40.inc"
};

u32 street_lamp_glow_corners[] DATA_SECTION(D_L05_00215FB0) = {
#include "data_inc/l05/D_L05_00215FB0.inc"
};

u32 D_L05_002167EC[] DATA_SECTION(D_L05_002167EC) = {
#include "data_inc/l05/D_L05_002167EC.inc"
};

u32 D_L05_00216A8C DATA_SECTION(D_L05_00216A8C) = 0;

u32 D_L05_00216C9C DATA_SECTION(D_L05_00216C9C) = 0;

u32 D_L05_00216CE4[3] DATA_SECTION(D_L05_00216CE4) = {0};

u32 D_L05_00216D64 DATA_SECTION(D_L05_00216D64) = 0;

float l05_hoverboard_score_multipliers_by_trick_count[] DATA_SECTION(D_L05_00216D68) = {
#include "data_inc/l05/D_L05_00216D68.inc"
};

u32 D_L05_00216F8C[] DATA_SECTION(D_L05_00216F8C) = {
#include "data_inc/l05/D_L05_00216F8C.inc"
};

u32 rilgar_fmt_double_trick_line[] DATA_SECTION(D_L05_00216FC0) = {
#include "data_inc/l05/D_L05_00216FC0.inc"
};

char D_L05_002175F0[24] DATA_SECTION(D_L05_002175F0) =
#include "data_inc/l05/D_L05_002175F0.inc"
    ;

char D_L05_00217608[24] DATA_SECTION(D_L05_00217608) =
#include "data_inc/l05/D_L05_00217608.inc"
    ;

char D_L05_00217620[24] DATA_SECTION(D_L05_00217620) =
#include "data_inc/l05/D_L05_00217620.inc"
    ;

char D_L05_00217638[24] DATA_SECTION(D_L05_00217638) =
#include "data_inc/l05/D_L05_00217638.inc"
    ;

char D_L05_00217650[24] DATA_SECTION(D_L05_00217650) =
#include "data_inc/l05/D_L05_00217650.inc"
    ;

char D_L05_00217668[24] DATA_SECTION(D_L05_00217668) =
#include "data_inc/l05/D_L05_00217668.inc"
    ;

char D_L05_00217680[24] DATA_SECTION(D_L05_00217680) =
#include "data_inc/l05/D_L05_00217680.inc"
    ;

char D_L05_00217698[24] DATA_SECTION(D_L05_00217698) =
#include "data_inc/l05/D_L05_00217698.inc"
    ;

char D_L05_002176B0[24] DATA_SECTION(D_L05_002176B0) =
#include "data_inc/l05/D_L05_002176B0.inc"
    ;

char D_L05_002176C8[32] DATA_SECTION(D_L05_002176C8) =
#include "data_inc/l05/D_L05_002176C8.inc"
    ;

u32 D_L05_002176E8[] DATA_SECTION(D_L05_002176E8) = {
#include "data_inc/l05/D_L05_002176E8.inc"
};

u32 D_L05_00218AD4[3] DATA_SECTION(D_L05_00218AD4) = {0};

u32 D_L05_00218B04[3] DATA_SECTION(D_L05_00218B04) = {0};

u32 D_L05_00218B24[] DATA_SECTION(D_L05_00218B24) = {
#include "data_inc/l05/D_L05_00218B24.inc"
};

u32 D_L05_00218D4C[] DATA_SECTION(D_L05_00218D4C) = {
#include "data_inc/l05/D_L05_00218D4C.inc"
};

u32 D_L05_00218E0C DATA_SECTION(D_L05_00218E0C) = 0;

u32 D_L05_00218E24[3] DATA_SECTION(D_L05_00218E24) = {0};

u32 D_L05_00218E44[3] DATA_SECTION(D_L05_00218E44) = {0};

u32 D_L05_00218E64[] DATA_SECTION(D_L05_00218E64) = {
#include "data_inc/l05/D_L05_00218E64.inc"
};
