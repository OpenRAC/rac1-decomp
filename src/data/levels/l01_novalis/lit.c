/* Level 01 (Novalis), its data records
   lit: 0x0015F000 to 0x001622F8
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L01_0015F000[] DATA_SECTION(D_L01_0015F000) = {
#include "data_inc/l01/D_L01_0015F000.inc"
};

u32 novalis_camera_descriptors[] DATA_SECTION(D_L01_0015F050) = {
#include "data_inc/l01/D_L01_0015F050.inc"
};

char D_L01_0015F3C8[] DATA_SECTION(D_L01_0015F3C8) =
#include "data_inc/l01/D_L01_0015F3C8.inc"
    ;

char D_L01_0015F3D0[] DATA_SECTION(D_L01_0015F3D0) =
#include "data_inc/l01/D_L01_0015F3D0.inc"
    ;

char D_L01_0015F3D8[] DATA_SECTION(D_L01_0015F3D8) =
#include "data_inc/l01/D_L01_0015F3D8.inc"
    ;

char D_L01_0015F3E0[] DATA_SECTION(D_L01_0015F3E0) =
#include "data_inc/l01/D_L01_0015F3E0.inc"
    ;

char D_L01_0015F3E8[36] DATA_SECTION(D_L01_0015F3E8) =
#include "data_inc/l01/D_L01_0015F3E8.inc"
    ;

u32 visibomb_outside_zone_overlay_enabled_gp[] DATA_SECTION(D_L01_0015F40C) = {
#include "data_inc/l01/D_L01_0015F40C.inc"
};

u32 novalis_fade_level DATA_SECTION(D_L01_0015F4FC) = 0;

u32 novalis_white_fade_level DATA_SECTION(D_L01_0015F500) = 0;

u32 cutscene_active[] DATA_SECTION(D_L01_0015F504) = {
#include "data_inc/l01/D_L01_0015F504.inc"
};

u32 novalis_zero_vec[5] DATA_SECTION(D_L01_0015F660) = {0};

float novalis_help_message_selector[] DATA_SECTION(D_L01_0015F674) = {
#include "data_inc/l01/D_L01_0015F674.inc"
};

u32 novalis_game_mode[2] DATA_SECTION(D_L01_0015F6A8) = {0};

u32 novalis_frame_count DATA_SECTION(D_L01_0015F6B0) = 0;

u32 novalis_cpu_frame_load[2] DATA_SECTION(D_L01_0015F6B4) = {0};

u32 novalis_skip_frame[2] DATA_SECTION(D_L01_0015F6BC) = {0};

u32 novalis_font_vu_state[4] DATA_SECTION(D_L01_0015F6C4) = {0};

u32 novalis_level_sound_slots[14] DATA_SECTION(D_L01_0015F6D4) = {0};

u32 D_L01_0015F70C[3] DATA_SECTION(D_L01_0015F70C) = {0};

u32 novalis_hero_fall_state_height[2] DATA_SECTION(D_L01_0015F718) = {0};

u32 novalis_banner_display_ticks[] DATA_SECTION(D_L01_0015F720) = {
#include "data_inc/l01/D_L01_0015F720.inc"
};

u32 r1_double_tap_timer DATA_SECTION(D_L01_0015F754) = 0;

float novalis_hero_double_tap_timer[] DATA_SECTION(D_L01_0015F758) = {
#include "data_inc/l01/D_L01_0015F758.inc"
};

u32 novalis_look_stat_timer DATA_SECTION(D_L01_0015F768) = 0;

u32 novalis_look_stat_count[] DATA_SECTION(D_L01_0015F76C) = {
#include "data_inc/l01/D_L01_0015F76C.inc"
};

u32 novalis_hero_step_anim_modes DATA_SECTION(D_L01_0015F7B8) =
#include "data_inc/l01/D_L01_0015F7B8.inc"
    ;

u32 novalis_hero_run_step1_start_frame[] DATA_SECTION(D_L01_0015F7BC) = {
#include "data_inc/l01/D_L01_0015F7BC.inc"
};

u32 novalis_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L01_0015F7C8) = {
#include "data_inc/l01/D_L01_0015F7C8.inc"
};

u32 novalis_rails[] DATA_SECTION(D_L01_0015F7EC) = {
#include "data_inc/l01/D_L01_0015F7EC.inc"
};

u32 novalis_mission_group_state[] DATA_SECTION(D_L01_0015FD08) = {
#include "data_inc/l01/D_L01_0015FD08.inc"
};

char D_L01_0015FD48[16] DATA_SECTION(D_L01_0015FD48) =
#include "data_inc/l01/D_L01_0015FD48.inc"
    ;

char D_L01_0015FD58[16] DATA_SECTION(D_L01_0015FD58) =
#include "data_inc/l01/D_L01_0015FD58.inc"
    ;

char D_L01_0015FD68[16] DATA_SECTION(D_L01_0015FD68) =
#include "data_inc/l01/D_L01_0015FD68.inc"
    ;

char D_L01_0015FD78[16] DATA_SECTION(D_L01_0015FD78) =
#include "data_inc/l01/D_L01_0015FD78.inc"
    ;

char D_L01_0015FD88[16] DATA_SECTION(D_L01_0015FD88) =
#include "data_inc/l01/D_L01_0015FD88.inc"
    ;

char D_L01_0015FD98[16] DATA_SECTION(D_L01_0015FD98) =
#include "data_inc/l01/D_L01_0015FD98.inc"
    ;

char D_L01_0015FDA8[16] DATA_SECTION(D_L01_0015FDA8) =
#include "data_inc/l01/D_L01_0015FDA8.inc"
    ;

char D_L01_0015FDB8[16] DATA_SECTION(D_L01_0015FDB8) =
#include "data_inc/l01/D_L01_0015FDB8.inc"
    ;

char D_L01_0015FDC8[16] DATA_SECTION(D_L01_0015FDC8) =
#include "data_inc/l01/D_L01_0015FDC8.inc"
    ;

char D_L01_0015FDD8[16] DATA_SECTION(D_L01_0015FDD8) =
#include "data_inc/l01/D_L01_0015FDD8.inc"
    ;

char D_L01_0015FDE8[16] DATA_SECTION(D_L01_0015FDE8) =
#include "data_inc/l01/D_L01_0015FDE8.inc"
    ;

char D_L01_0015FDF8[16] DATA_SECTION(D_L01_0015FDF8) =
#include "data_inc/l01/D_L01_0015FDF8.inc"
    ;

char D_L01_0015FE08[16] DATA_SECTION(D_L01_0015FE08) =
#include "data_inc/l01/D_L01_0015FE08.inc"
    ;

char D_L01_0015FE18[16] DATA_SECTION(D_L01_0015FE18) =
#include "data_inc/l01/D_L01_0015FE18.inc"
    ;

char D_L01_0015FE28[16] DATA_SECTION(D_L01_0015FE28) =
#include "data_inc/l01/D_L01_0015FE28.inc"
    ;

char D_L01_0015FE38[16] DATA_SECTION(D_L01_0015FE38) =
#include "data_inc/l01/D_L01_0015FE38.inc"
    ;

char D_L01_0015FE48[16] DATA_SECTION(D_L01_0015FE48) =
#include "data_inc/l01/D_L01_0015FE48.inc"
    ;

char D_L01_0015FE58[16] DATA_SECTION(D_L01_0015FE58) =
#include "data_inc/l01/D_L01_0015FE58.inc"
    ;

u32 D_L01_0015FE68[] DATA_SECTION(D_L01_0015FE68) = {
#include "data_inc/l01/D_L01_0015FE68.inc"
};

char D_L01_0015FED0[] DATA_SECTION(D_L01_0015FED0) =
#include "data_inc/l01/D_L01_0015FED0.inc"
    ;

char D_L01_0015FED8[16] DATA_SECTION(D_L01_0015FED8) =
#include "data_inc/l01/D_L01_0015FED8.inc"
    ;

char D_L01_0015FEE8[16] DATA_SECTION(D_L01_0015FEE8) =
#include "data_inc/l01/D_L01_0015FEE8.inc"
    ;

char D_L01_0015FEF8[16] DATA_SECTION(D_L01_0015FEF8) =
#include "data_inc/l01/D_L01_0015FEF8.inc"
    ;

char D_L01_0015FF08[16] DATA_SECTION(D_L01_0015FF08) =
#include "data_inc/l01/D_L01_0015FF08.inc"
    ;

char D_L01_0015FF18[16] DATA_SECTION(D_L01_0015FF18) =
#include "data_inc/l01/D_L01_0015FF18.inc"
    ;

char D_L01_0015FF28[16] DATA_SECTION(D_L01_0015FF28) =
#include "data_inc/l01/D_L01_0015FF28.inc"
    ;

char D_L01_0015FF38[16] DATA_SECTION(D_L01_0015FF38) =
#include "data_inc/l01/D_L01_0015FF38.inc"
    ;

char D_L01_0015FF48[16] DATA_SECTION(D_L01_0015FF48) =
#include "data_inc/l01/D_L01_0015FF48.inc"
    ;

char D_L01_0015FF58[16] DATA_SECTION(D_L01_0015FF58) =
#include "data_inc/l01/D_L01_0015FF58.inc"
    ;

char D_L01_0015FF68[16] DATA_SECTION(D_L01_0015FF68) =
#include "data_inc/l01/D_L01_0015FF68.inc"
    ;

char D_L01_0015FF78[16] DATA_SECTION(D_L01_0015FF78) =
#include "data_inc/l01/D_L01_0015FF78.inc"
    ;

char D_L01_0015FF88[16] DATA_SECTION(D_L01_0015FF88) =
#include "data_inc/l01/D_L01_0015FF88.inc"
    ;

u32 D_L01_0015FF98[] DATA_SECTION(D_L01_0015FF98) = {
#include "data_inc/l01/D_L01_0015FF98.inc"
};

u8 D_L01_00160000[] DATA_SECTION(D_L01_00160000) = {
#include "data_inc/l01/D_L01_00160000.inc"
};

u8 D_L01_00160005[] DATA_SECTION(D_L01_00160005) = {
#include "data_inc/l01/D_L01_00160005.inc"
};

u16 D_L01_0016000A[] DATA_SECTION(D_L01_0016000A) = {
#include "data_inc/l01/D_L01_0016000A.inc"
};

u16 D_L01_00160012[] DATA_SECTION(D_L01_00160012) = {
#include "data_inc/l01/D_L01_00160012.inc"
};

u16 D_L01_00160016 DATA_SECTION(D_L01_00160016) =
#include "data_inc/l01/D_L01_00160016.inc"
    ;

u8 D_L01_00160018[] DATA_SECTION(D_L01_00160018) = {
#include "data_inc/l01/D_L01_00160018.inc"
};

u8 D_L01_00160031[] DATA_SECTION(D_L01_00160031) = {
#include "data_inc/l01/D_L01_00160031.inc"
};

u8 D_L01_00160038 DATA_SECTION(D_L01_00160038) =
#include "data_inc/l01/D_L01_00160038.inc"
    ;

u8 D_L01_00160039[7] DATA_SECTION(D_L01_00160039) = {0};

u32 D_L01_00160040[6] DATA_SECTION(D_L01_00160040) = {0};

u32 novalis_mobys[3] DATA_SECTION(D_L01_00160058) = {0};

u32 novalis_moby_list[34] DATA_SECTION(D_L01_00160064) = {0};

u32 D_L01_001600EC[] DATA_SECTION(D_L01_001600EC) = {
#include "data_inc/l01/D_L01_001600EC.inc"
};

u32 camera_points[] DATA_SECTION(D_L01_0016016C) = {
#include "data_inc/l01/D_L01_0016016C.inc"
};

char D_L01_001601B8[8] DATA_SECTION(D_L01_001601B8) =
#include "data_inc/l01/D_L01_001601B8.inc"
    ;

u32 D_L01_001601C0[] DATA_SECTION(D_L01_001601C0) = {
#include "data_inc/l01/D_L01_001601C0.inc"
};

u32 D_L01_00160328[2] DATA_SECTION(D_L01_00160328) = {0};

u32 D_L01_00160330[4] DATA_SECTION(D_L01_00160330) = {0};

u32 D_L01_00160340[] DATA_SECTION(D_L01_00160340) = {
#include "data_inc/l01/D_L01_00160340.inc"
};

u32 D_L01_0016048C[] DATA_SECTION(D_L01_0016048C) = {
#include "data_inc/l01/D_L01_0016048C.inc"
};

char D_L01_00160710[16] DATA_SECTION(D_L01_00160710) =
#include "data_inc/l01/D_L01_00160710.inc"
    ;

char D_L01_00160720[16] DATA_SECTION(D_L01_00160720) =
#include "data_inc/l01/D_L01_00160720.inc"
    ;

char D_L01_00160730[16] DATA_SECTION(D_L01_00160730) =
#include "data_inc/l01/D_L01_00160730.inc"
    ;

char D_L01_00160740[16] DATA_SECTION(D_L01_00160740) =
#include "data_inc/l01/D_L01_00160740.inc"
    ;

char D_L01_00160750[] DATA_SECTION(D_L01_00160750) =
#include "data_inc/l01/D_L01_00160750.inc"
    ;

char D_L01_00160760[16] DATA_SECTION(D_L01_00160760) =
#include "data_inc/l01/D_L01_00160760.inc"
    ;

char D_L01_00160770[16] DATA_SECTION(D_L01_00160770) =
#include "data_inc/l01/D_L01_00160770.inc"
    ;

char D_L01_00160780[16] DATA_SECTION(D_L01_00160780) =
#include "data_inc/l01/D_L01_00160780.inc"
    ;

char D_L01_00160790[16] DATA_SECTION(D_L01_00160790) =
#include "data_inc/l01/D_L01_00160790.inc"
    ;

u32 D_L01_001607A0[] DATA_SECTION(D_L01_001607A0) = {
#include "data_inc/l01/D_L01_001607A0.inc"
};

u32 smooth_path_update[] DATA_SECTION(D_L01_001607F0) = {
#include "data_inc/l01/D_L01_001607F0.inc"
};

char D_L01_00160C88[8] DATA_SECTION(D_L01_00160C88) =
#include "data_inc/l01/D_L01_00160C88.inc"
    ;

u32 D_L01_00160C90[] DATA_SECTION(D_L01_00160C90) = {
#include "data_inc/l01/D_L01_00160C90.inc"
};

char D_L01_00160CA0[8] DATA_SECTION(D_L01_00160CA0) =
#include "data_inc/l01/D_L01_00160CA0.inc"
    ;

char D_L01_00160CA8[8] DATA_SECTION(D_L01_00160CA8) =
#include "data_inc/l01/D_L01_00160CA8.inc"
    ;

char D_L01_00160CB0[] DATA_SECTION(D_L01_00160CB0) =
#include "data_inc/l01/D_L01_00160CB0.inc"
    ;

u32 D_L01_00160CB8[] DATA_SECTION(D_L01_00160CB8) = {
#include "data_inc/l01/D_L01_00160CB8.inc"
};

char D_L01_00160CD0[8] DATA_SECTION(D_L01_00160CD0) =
#include "data_inc/l01/D_L01_00160CD0.inc"
    ;

char D_L01_00160CD8[8] DATA_SECTION(D_L01_00160CD8) =
#include "data_inc/l01/D_L01_00160CD8.inc"
    ;

char D_L01_00160CE0[8] DATA_SECTION(D_L01_00160CE0) =
#include "data_inc/l01/D_L01_00160CE0.inc"
    ;

char D_L01_00160CE8[8] DATA_SECTION(D_L01_00160CE8) =
#include "data_inc/l01/D_L01_00160CE8.inc"
    ;

char D_L01_00160CF0[8] DATA_SECTION(D_L01_00160CF0) =
#include "data_inc/l01/D_L01_00160CF0.inc"
    ;

char D_L01_00160CF8[8] DATA_SECTION(D_L01_00160CF8) =
#include "data_inc/l01/D_L01_00160CF8.inc"
    ;

char D_L01_00160D00[] DATA_SECTION(D_L01_00160D00) =
#include "data_inc/l01/D_L01_00160D00.inc"
    ;

u32 D_L01_00160D08[] DATA_SECTION(D_L01_00160D08) = {
#include "data_inc/l01/D_L01_00160D08.inc"
};

u32 D_L01_00160D20[] DATA_SECTION(D_L01_00160D20) = {
#include "data_inc/l01/D_L01_00160D20.inc"
};

char D_L01_00160D30[8] DATA_SECTION(D_L01_00160D30) =
#include "data_inc/l01/D_L01_00160D30.inc"
    ;

u32 D_L01_00160D38[] DATA_SECTION(D_L01_00160D38) = {
#include "data_inc/l01/D_L01_00160D38.inc"
};

char D_L01_00160D50[8] DATA_SECTION(D_L01_00160D50) =
#include "data_inc/l01/D_L01_00160D50.inc"
    ;

u32 D_L01_00160D58[] DATA_SECTION(D_L01_00160D58) = {
#include "data_inc/l01/D_L01_00160D58.inc"
};

u32 D_L01_00160D68[] DATA_SECTION(D_L01_00160D68) = {
#include "data_inc/l01/D_L01_00160D68.inc"
};

char D_L01_00160D78[8] DATA_SECTION(D_L01_00160D78) =
#include "data_inc/l01/D_L01_00160D78.inc"
    ;

u32 D_L01_00160D80[] DATA_SECTION(D_L01_00160D80) = {
#include "data_inc/l01/D_L01_00160D80.inc"
};

u32 D_L01_00160D98[2] DATA_SECTION(D_L01_00160D98) = {0};

char D_L01_00160DA0[8] DATA_SECTION(D_L01_00160DA0) =
#include "data_inc/l01/D_L01_00160DA0.inc"
    ;

u32 D_L01_00160DA8[] DATA_SECTION(D_L01_00160DA8) = {
#include "data_inc/l01/D_L01_00160DA8.inc"
};

char D_L01_00160DC0[16] DATA_SECTION(D_L01_00160DC0) =
#include "data_inc/l01/D_L01_00160DC0.inc"
    ;

char D_L01_00160DD0[16] DATA_SECTION(D_L01_00160DD0) =
#include "data_inc/l01/D_L01_00160DD0.inc"
    ;

char D_L01_00160DE0[16] DATA_SECTION(D_L01_00160DE0) =
#include "data_inc/l01/D_L01_00160DE0.inc"
    ;

char D_L01_00160DF0[16] DATA_SECTION(D_L01_00160DF0) =
#include "data_inc/l01/D_L01_00160DF0.inc"
    ;

char D_L01_00160E00[16] DATA_SECTION(D_L01_00160E00) =
#include "data_inc/l01/D_L01_00160E00.inc"
    ;

char D_L01_00160E10[16] DATA_SECTION(D_L01_00160E10) =
#include "data_inc/l01/D_L01_00160E10.inc"
    ;

char D_L01_00160E20[16] DATA_SECTION(D_L01_00160E20) =
#include "data_inc/l01/D_L01_00160E20.inc"
    ;

char D_L01_00160E30[16] DATA_SECTION(D_L01_00160E30) =
#include "data_inc/l01/D_L01_00160E30.inc"
    ;

char D_L01_00160E40[16] DATA_SECTION(D_L01_00160E40) =
#include "data_inc/l01/D_L01_00160E40.inc"
    ;

char D_L01_00160E50[16] DATA_SECTION(D_L01_00160E50) =
#include "data_inc/l01/D_L01_00160E50.inc"
    ;

char D_L01_00160E60[16] DATA_SECTION(D_L01_00160E60) =
#include "data_inc/l01/D_L01_00160E60.inc"
    ;

char D_L01_00160E70[16] DATA_SECTION(D_L01_00160E70) =
#include "data_inc/l01/D_L01_00160E70.inc"
    ;

char D_L01_00160E80[16] DATA_SECTION(D_L01_00160E80) =
#include "data_inc/l01/D_L01_00160E80.inc"
    ;

char D_L01_00160E90[16] DATA_SECTION(D_L01_00160E90) =
#include "data_inc/l01/D_L01_00160E90.inc"
    ;

char D_L01_00160EA0[16] DATA_SECTION(D_L01_00160EA0) =
#include "data_inc/l01/D_L01_00160EA0.inc"
    ;

char D_L01_00160EB0[16] DATA_SECTION(D_L01_00160EB0) =
#include "data_inc/l01/D_L01_00160EB0.inc"
    ;

char D_L01_00160EC0[8] DATA_SECTION(D_L01_00160EC0) =
#include "data_inc/l01/D_L01_00160EC0.inc"
    ;

char D_L01_00160EC8[] DATA_SECTION(D_L01_00160EC8) =
#include "data_inc/l01/D_L01_00160EC8.inc"
    ;

char D_L01_00160ED8[] DATA_SECTION(D_L01_00160ED8) =
#include "data_inc/l01/D_L01_00160ED8.inc"
    ;

char D_L01_00160EE0[16] DATA_SECTION(D_L01_00160EE0) =
#include "data_inc/l01/D_L01_00160EE0.inc"
    ;

char D_L01_00160EF0[8] DATA_SECTION(D_L01_00160EF0) =
#include "data_inc/l01/D_L01_00160EF0.inc"
    ;

char D_L01_00160EF8[8] DATA_SECTION(D_L01_00160EF8) =
#include "data_inc/l01/D_L01_00160EF8.inc"
    ;

char D_L01_00160F00[8] DATA_SECTION(D_L01_00160F00) =
#include "data_inc/l01/D_L01_00160F00.inc"
    ;

u32 D_L01_00160F08[] DATA_SECTION(D_L01_00160F08) = {
#include "data_inc/l01/D_L01_00160F08.inc"
};

char D_L01_00160F20[8] DATA_SECTION(D_L01_00160F20) =
#include "data_inc/l01/D_L01_00160F20.inc"
    ;

u32 D_L01_00160F28[] DATA_SECTION(D_L01_00160F28) = {
#include "data_inc/l01/D_L01_00160F28.inc"
};

u32 D_L01_00160F40[] DATA_SECTION(D_L01_00160F40) = {
#include "data_inc/l01/D_L01_00160F40.inc"
};

u32 D_L01_00160F60[] DATA_SECTION(D_L01_00160F60) = {
#include "data_inc/l01/D_L01_00160F60.inc"
};

u32 D_L01_00160F80[] DATA_SECTION(D_L01_00160F80) = {
#include "data_inc/l01/D_L01_00160F80.inc"
};

u32 vendor_camera_local_position_offset[] DATA_SECTION(D_L01_00161180) = {
#include "data_inc/l01/D_L01_00161180.inc"
};

u32 l01_packet[3] DATA_SECTION(D_L01_00161240) = {0};

u32 relocated_address_base[] DATA_SECTION(D_L01_0016124C) = {
#include "data_inc/l01/D_L01_0016124C.inc"
};

u8 novalis_water_tint_r DATA_SECTION(D_L01_00161280) =
#include "data_inc/l01/D_L01_00161280.inc"
    ;

u8 novalis_water_tint_g DATA_SECTION(D_L01_00161281) =
#include "data_inc/l01/D_L01_00161281.inc"
    ;

u8 novalis_water_tint_b DATA_SECTION(D_L01_00161282) =
#include "data_inc/l01/D_L01_00161282.inc"
    ;

u8 water_tint DATA_SECTION(D_L01_00161283) =
#include "data_inc/l01/D_L01_00161283.inc"
    ;

u8 novalis_water_tint2_r DATA_SECTION(D_L01_00161284) =
#include "data_inc/l01/D_L01_00161284.inc"
    ;

u8 novalis_water_tint2_g DATA_SECTION(D_L01_00161285) =
#include "data_inc/l01/D_L01_00161285.inc"
    ;

u16 novalis_water_tint2_b DATA_SECTION(D_L01_00161286) =
#include "data_inc/l01/D_L01_00161286.inc"
    ;

u32 novalis_water_ripple_params_0 DATA_SECTION(D_L01_00161288) = 0;

float novalis_water_ripple_params_1 DATA_SECTION(D_L01_0016128C) =
#include "data_inc/l01/D_L01_0016128C.inc"
    ;

float novalis_water_ripple_params_2 DATA_SECTION(D_L01_00161290) =
#include "data_inc/l01/D_L01_00161290.inc"
    ;

float novalis_water_ripple_params_3 DATA_SECTION(D_L01_00161294) =
#include "data_inc/l01/D_L01_00161294.inc"
    ;

u32 pool_wave_source_slot_index DATA_SECTION(D_L01_00161298) = 0;

u32 pool_wave_next_source_slot_index DATA_SECTION(D_L01_0016129C) =
#include "data_inc/l01/D_L01_0016129C.inc"
    ;

u32 ripple_draw_buffer DATA_SECTION(D_L01_001612A0) =
#include "data_inc/l01/D_L01_001612A0.inc"
    ;

float pool_wave_step_accumulator DATA_SECTION(D_L01_001612A4) =
#include "data_inc/l01/D_L01_001612A4.inc"
    ;

u32 cached_water_texture_id_gp DATA_SECTION(D_L01_001612A8) =
#include "data_inc/l01/D_L01_001612A8.inc"
    ;

u32 cached_water_second_texture_id_gp DATA_SECTION(D_L01_001612AC) =
#include "data_inc/l01/D_L01_001612AC.inc"
    ;

u32 water_last_alpha2 DATA_SECTION(D_L01_001612B0) =
#include "data_inc/l01/D_L01_001612B0.inc"
    ;

char cached_water_alpha_1_fix_gp[12] DATA_SECTION(D_L01_001612B4) =
#include "data_inc/l01/D_L01_001612B4.inc"
    ;

u32 D_L01_001612C0[] DATA_SECTION(D_L01_001612C0) = {
#include "data_inc/l01/D_L01_001612C0.inc"
};

u32 D_L01_001612E0[] DATA_SECTION(D_L01_001612E0) = {
#include "data_inc/l01/D_L01_001612E0.inc"
};

u32 D_L01_00161300[] DATA_SECTION(D_L01_00161300) = {
#include "data_inc/l01/D_L01_00161300.inc"
};

u32 pool_draw_tiles DATA_SECTION(D_L01_00161350) = 0;

u32 pool_draw_tex DATA_SECTION(D_L01_00161354) = 0;

u32 pool_draw_count[] DATA_SECTION(D_L01_00161358) = {
#include "data_inc/l01/D_L01_00161358.inc"
};

u32 moby_motion_particle_random_sign_base_gp[] DATA_SECTION(D_L01_00161524) = {
#include "data_inc/l01/D_L01_00161524.inc"
};

u32 moby_motion_collision_radius_gp[] DATA_SECTION(D_L01_0016152C) = {
#include "data_inc/l01/D_L01_0016152C.inc"
};

u32 bolt_crank_radial_correction_step_gp[] DATA_SECTION(D_L01_00161930) = {
#include "data_inc/l01/D_L01_00161930.inc"
};

u32 sand_mouse_projectile_spawn_interval_frames_gp DATA_SECTION(D_L01_00161990) =
#include "data_inc/l01/D_L01_00161990.inc"
    ;

float sand_mouse_spawn_target_range_gp DATA_SECTION(D_L01_00161994) =
#include "data_inc/l01/D_L01_00161994.inc"
    ;

float sand_mouse_spawn_target_yaw_limit_degrees_gp DATA_SECTION(D_L01_00161998) =
#include "data_inc/l01/D_L01_00161998.inc"
    ;

float sand_mouse_spawn_target_pitch_limit_degrees_gp DATA_SECTION(D_L01_0016199C) =
#include "data_inc/l01/D_L01_0016199C.inc"
    ;

float sand_mouse_spawn_offset_toward_target_distance_gp DATA_SECTION(D_L01_001619A0) =
#include "data_inc/l01/D_L01_001619A0.inc"
    ;

float sand_mouse_spawn_and_fallback_aim_height_offset_gp DATA_SECTION(D_L01_001619A4) =
#include "data_inc/l01/D_L01_001619A4.inc"
    ;

u32 sand_mouse_follow_duration_frames_gp DATA_SECTION(D_L01_001619A8) =
#include "data_inc/l01/D_L01_001619A8.inc"
    ;

char sand_mouse_follow_projectile_count_limit_gp[4] DATA_SECTION(D_L01_001619AC) =
#include "data_inc/l01/D_L01_001619AC.inc"
    ;

float hover_ground_animation_height_threshold_gp DATA_SECTION(D_L01_001619B0) =
#include "data_inc/l01/D_L01_001619B0.inc"
    ;

u32 sand_mouse_fade_duration_frames_gp DATA_SECTION(D_L01_001619B4) =
#include "data_inc/l01/D_L01_001619B4.inc"
    ;

u32 sand_mouse_fade_particle_random_integer_min_gp DATA_SECTION(D_L01_001619B8) =
#include "data_inc/l01/D_L01_001619B8.inc"
    ;

char sand_mouse_fade_particle_random_integer_max_gp[4] DATA_SECTION(D_L01_001619BC) =
#include "data_inc/l01/D_L01_001619BC.inc"
    ;

float sand_mouse_fade_particle_position_jitter_gp DATA_SECTION(D_L01_001619C0) =
#include "data_inc/l01/D_L01_001619C0.inc"
    ;

float sand_mouse_fade_particle_random_float_range_start_gp DATA_SECTION(D_L01_001619C4) =
#include "data_inc/l01/D_L01_001619C4.inc"
    ;

float sand_mouse_fade_particle_random_float_range_end_gp DATA_SECTION(D_L01_001619C8) =
#include "data_inc/l01/D_L01_001619C8.inc"
    ;

char sand_mouse_fade_particle_color_alpha_gp[4] DATA_SECTION(D_L01_001619CC) =
#include "data_inc/l01/D_L01_001619CC.inc"
    ;

float sand_mouse_fade_particle_time_squared_coefficient_gp DATA_SECTION(D_L01_001619D0) =
#include "data_inc/l01/D_L01_001619D0.inc"
    ;

float hover_target_yaw_spring_strength_degrees_gp DATA_SECTION(D_L01_001619D4) =
#include "data_inc/l01/D_L01_001619D4.inc"
    ;

float hover_target_yaw_damping_degrees_gp DATA_SECTION(D_L01_001619D8) =
#include "data_inc/l01/D_L01_001619D8.inc"
    ;

float hover_target_yaw_turn_rate_limit_degrees_gp DATA_SECTION(D_L01_001619DC) =
#include "data_inc/l01/D_L01_001619DC.inc"
    ;

float birdbot_projectile_speed_gp DATA_SECTION(D_L01_001619E0) =
#include "data_inc/l01/D_L01_001619E0.inc"
    ;

float birdbot_path_speed_scale_gp[] DATA_SECTION(D_L01_001619E4) = {
#include "data_inc/l01/D_L01_001619E4.inc"
};

u32 birdbot_path_entry_animation_speed_gp[] DATA_SECTION(D_L01_001619EC) = {
#include "data_inc/l01/D_L01_001619EC.inc"
};

u32 amoeboid_color_cycle_start_gp DATA_SECTION(D_L01_00161A28) =
#include "data_inc/l01/D_L01_00161A28.inc"
    ;

u32 amoeboid_color_cycle_end_gp DATA_SECTION(D_L01_00161A2C) =
#include "data_inc/l01/D_L01_00161A2C.inc"
    ;

float l01_smaller_amoeboid_knockback_xy_scale DATA_SECTION(D_L01_00161A30) =
#include "data_inc/l01/D_L01_00161A30.inc"
    ;

u32 l01_smaller_amoeboid_knockback_z_scale[] DATA_SECTION(D_L01_00161A34) = {
#include "data_inc/l01/D_L01_00161A34.inc"
};

float large_amoeboid_path_lunge_distance_threshold_gp DATA_SECTION(D_L01_00161A3C) =
#include "data_inc/l01/D_L01_00161A3C.inc"
    ;

u32 amoeboid_first_movement_particle_header_and_data_value_gp DATA_SECTION(D_L01_00161A40) =
#include "data_inc/l01/D_L01_00161A40.inc"
    ;

char amoeboid_first_movement_particle_data_value_gp[4] DATA_SECTION(D_L01_00161A44) =
#include "data_inc/l01/D_L01_00161A44.inc"
    ;

float amoeboid_first_movement_particle_base_scale_max_gp DATA_SECTION(D_L01_00161A48) =
#include "data_inc/l01/D_L01_00161A48.inc"
    ;

float amoeboid_first_movement_particle_secondary_sample_max_gp DATA_SECTION(D_L01_00161A4C) =
#include "data_inc/l01/D_L01_00161A4C.inc"
    ;

char amoeboid_first_movement_particle_lifetime_min_gp[4] DATA_SECTION(D_L01_00161A50) =
#include "data_inc/l01/D_L01_00161A50.inc"
    ;

char amoeboid_first_movement_particle_lifetime_max_gp[4] DATA_SECTION(D_L01_00161A54) =
#include "data_inc/l01/D_L01_00161A54.inc"
    ;

u32 amoeboid_second_movement_particle_header_and_data_value_gp DATA_SECTION(D_L01_00161A58) =
#include "data_inc/l01/D_L01_00161A58.inc"
    ;

char amoeboid_second_movement_particle_data_value_gp[4] DATA_SECTION(D_L01_00161A5C) =
#include "data_inc/l01/D_L01_00161A5C.inc"
    ;

float amoeboid_second_movement_particle_base_scale_max_gp DATA_SECTION(D_L01_00161A60) =
#include "data_inc/l01/D_L01_00161A60.inc"
    ;

float amoeboid_second_movement_particle_secondary_sample_max_gp DATA_SECTION(D_L01_00161A64) =
#include "data_inc/l01/D_L01_00161A64.inc"
    ;

char amoeboid_second_movement_particle_lifetime_min_gp[4] DATA_SECTION(D_L01_00161A68) =
#include "data_inc/l01/D_L01_00161A68.inc"
    ;

char amoeboid_second_movement_particle_lifetime_max_gp[4] DATA_SECTION(D_L01_00161A6C) =
#include "data_inc/l01/D_L01_00161A6C.inc"
    ;

u32 amoeboid_first_movement_particle_spawn_gate_modulus_plus_one_gp DATA_SECTION(D_L01_00161A70) =
#include "data_inc/l01/D_L01_00161A70.inc"
    ;

u32 amoeboid_second_movement_particle_spawn_gate_modulus_plus_one_gp DATA_SECTION(D_L01_00161A74) =
#include "data_inc/l01/D_L01_00161A74.inc"
    ;

float amoeboid_movement_particle_max_spawn_radius_gp DATA_SECTION(D_L01_00161A78) =
#include "data_inc/l01/D_L01_00161A78.inc"
    ;

u32 amoeboid_burst_group_count_gp DATA_SECTION(D_L01_00161A7C) =
#include "data_inc/l01/D_L01_00161A7C.inc"
    ;

char amoeboid_burst_sparks_per_group_gp[4] DATA_SECTION(D_L01_00161A80) =
#include "data_inc/l01/D_L01_00161A80.inc"
    ;

float amoeboid_burst_group_position_jitter_bound_gp DATA_SECTION(D_L01_00161A84) =
#include "data_inc/l01/D_L01_00161A84.inc"
    ;

float amoeboid_burst_spark_position_jitter_bound_gp DATA_SECTION(D_L01_00161A88) =
#include "data_inc/l01/D_L01_00161A88.inc"
    ;

float amoeboid_burst_spark_velocity_jitter_bound_gp DATA_SECTION(D_L01_00161A8C) =
#include "data_inc/l01/D_L01_00161A8C.inc"
    ;

float amoeboid_burst_radial_speed_min_gp DATA_SECTION(D_L01_00161A90) =
#include "data_inc/l01/D_L01_00161A90.inc"
    ;

float amoeboid_burst_radial_speed_max_gp DATA_SECTION(D_L01_00161A94) =
#include "data_inc/l01/D_L01_00161A94.inc"
    ;

float amoeboid_burst_vertical_speed_min_gp DATA_SECTION(D_L01_00161A98) =
#include "data_inc/l01/D_L01_00161A98.inc"
    ;

float amoeboid_burst_vertical_speed_max_gp DATA_SECTION(D_L01_00161A9C) =
#include "data_inc/l01/D_L01_00161A9C.inc"
    ;

float amoeboid_burst_downward_velocity_adjustment_factor_gp DATA_SECTION(D_L01_00161AA0) =
#include "data_inc/l01/D_L01_00161AA0.inc"
    ;

float amoeboid_spark_start_w DATA_SECTION(D_L01_00161AA4) =
#include "data_inc/l01/D_L01_00161AA4.inc"
    ;

float amoeboid_spark_end_w DATA_SECTION(D_L01_00161AA8) =
#include "data_inc/l01/D_L01_00161AA8.inc"
    ;

u32 amoeboid_burst_spark_spawn_color_randomization_start_gp DATA_SECTION(D_L01_00161AAC) =
#include "data_inc/l01/D_L01_00161AAC.inc"
    ;

char amoeboid_burst_spark_secondary_color_randomization_start_gp[4] DATA_SECTION(D_L01_00161AB0) =
#include "data_inc/l01/D_L01_00161AB0.inc"
    ;

u32 amoeboid_burst_spark_spawn_color_randomization_end_gp DATA_SECTION(D_L01_00161AB4) =
#include "data_inc/l01/D_L01_00161AB4.inc"
    ;

char amoeboid_burst_spark_secondary_color_randomization_end_gp[4] DATA_SECTION(D_L01_00161AB8) =
#include "data_inc/l01/D_L01_00161AB8.inc"
    ;

char amoeboid_burst_spark_header_frame_count_gp[4] DATA_SECTION(D_L01_00161ABC) =
#include "data_inc/l01/D_L01_00161ABC.inc"
    ;

u32 amoeboid_burst_downward_velocity_adjustment_frames_gp DATA_SECTION(D_L01_00161AC0) =
#include "data_inc/l01/D_L01_00161AC0.inc"
    ;

char amoeboid_burst_spark_duration_base_gp[4] DATA_SECTION(D_L01_00161AC4) =
#include "data_inc/l01/D_L01_00161AC4.inc"
    ;

u32 amoeboid_burst_input_motion_scale_max_gp[2] DATA_SECTION(D_L01_00161AC8) = {0};

u32 amoeboid_pvar130_data[] DATA_SECTION(D_L01_00161AD0) = {
#include "data_inc/l01/D_L01_00161AD0.inc"
};

u32 small_amoeboid_pvar130_data[] DATA_SECTION(D_L01_00161AE0) = {
#include "data_inc/l01/D_L01_00161AE0.inc"
};

float peckbot_nonfatal_knockback_vertical_speed_gp DATA_SECTION(D_L01_00161AF0) =
#include "data_inc/l01/D_L01_00161AF0.inc"
    ;

float peckbot_nonfatal_knockback_horizontal_speed_gp DATA_SECTION(D_L01_00161AF4) =
#include "data_inc/l01/D_L01_00161AF4.inc"
    ;

float peckbot_home_knockback_speed_gp DATA_SECTION(D_L01_00161AF8) =
#include "data_inc/l01/D_L01_00161AF8.inc"
    ;

float peckbot_home_knockback_acceleration_gp DATA_SECTION(D_L01_00161AFC) =
#include "data_inc/l01/D_L01_00161AFC.inc"
    ;

u32 novalis_peckbot_spawn_d0_record[] DATA_SECTION(D_L01_00161B00) = {
#include "data_inc/l01/D_L01_00161B00.inc"
};

u32 novalis_peckbot_explosion_slots[] DATA_SECTION(D_L01_00161B10) = {
#include "data_inc/l01/D_L01_00161B10.inc"
};

u32 area_moby_init_index DATA_SECTION(D_L01_00161B80) = 0;

float novalis_tethered_mine_min_scale DATA_SECTION(D_L01_00161B84) =
#include "data_inc/l01/D_L01_00161B84.inc"
    ;

float novalis_tethered_mine_far_distance DATA_SECTION(D_L01_00161B88) =
#include "data_inc/l01/D_L01_00161B88.inc"
    ;

float novalis_tethered_mine_near_distance DATA_SECTION(D_L01_00161B8C) =
#include "data_inc/l01/D_L01_00161B8C.inc"
    ;

u32 smooth_paths_stopped[] DATA_SECTION(D_L01_00161B90) = {
#include "data_inc/l01/D_L01_00161B90.inc"
};

float D_L01_00161BB0[] DATA_SECTION(D_L01_00161BB0) = {
#include "data_inc/l01/D_L01_00161BB0.inc"
};

float D_L01_00161BC0[] DATA_SECTION(D_L01_00161BC0) = {
#include "data_inc/l01/D_L01_00161BC0.inc"
};

float D_L01_00161BD0[] DATA_SECTION(D_L01_00161BD0) = {
#include "data_inc/l01/D_L01_00161BD0.inc"
};

float D_L01_00161BE0[] DATA_SECTION(D_L01_00161BE0) = {
#include "data_inc/l01/D_L01_00161BE0.inc"
};

float D_L01_00161BF0[] DATA_SECTION(D_L01_00161BF0) = {
#include "data_inc/l01/D_L01_00161BF0.inc"
};

float D_L01_00161C00[] DATA_SECTION(D_L01_00161C00) = {
#include "data_inc/l01/D_L01_00161C00.inc"
};

float D_L01_00161C10[] DATA_SECTION(D_L01_00161C10) = {
#include "data_inc/l01/D_L01_00161C10.inc"
};

float D_L01_00161C20[] DATA_SECTION(D_L01_00161C20) = {
#include "data_inc/l01/D_L01_00161C20.inc"
};

u32 bounded_scroll_layers_bounds_computed[4] DATA_SECTION(D_L01_00161C30) = {0};

u32 D_L01_00161C40[4] DATA_SECTION(D_L01_00161C40) = {0};

u32 D_L01_00161C50[4] DATA_SECTION(D_L01_00161C50) = {0};

float novalis_bomber_jet_min_scale DATA_SECTION(D_L01_00161C60) =
#include "data_inc/l01/D_L01_00161C60.inc"
    ;

float novalis_bomber_jet_far_distance DATA_SECTION(D_L01_00161C64) =
#include "data_inc/l01/D_L01_00161C64.inc"
    ;

float novalis_bomber_jet_near_distance[] DATA_SECTION(D_L01_00161C68) = {
#include "data_inc/l01/D_L01_00161C68.inc"
};

u32 novalis_bomber_jet_quad_template[] DATA_SECTION(D_L01_00161C70) = {
#include "data_inc/l01/D_L01_00161C70.inc"
};

float water_lily_spring_velocity_adjustment_scale DATA_SECTION(D_L01_00161C80) =
#include "data_inc/l01/D_L01_00161C80.inc"
    ;

float water_lily_spring_damping DATA_SECTION(D_L01_00161C84) =
#include "data_inc/l01/D_L01_00161C84.inc"
    ;

float water_lily_hero_separation_radius DATA_SECTION(D_L01_00161C88) =
#include "data_inc/l01/D_L01_00161C88.inc"
    ;

float water_lily_max_horizontal_speed DATA_SECTION(D_L01_00161C8C) =
#include "data_inc/l01/D_L01_00161C8C.inc"
    ;

u32 water_lily_collision_radius[] DATA_SECTION(D_L01_00161C90) = {
#include "data_inc/l01/D_L01_00161C90.inc"
};

u32 novalis_rising_emitter_debris_colors[] DATA_SECTION(D_L01_00161C98) = {
#include "data_inc/l01/D_L01_00161C98.inc"
};

u32 l01_rising_particle_variant_indices[] DATA_SECTION(D_L01_00161CA8) = {
#include "data_inc/l01/D_L01_00161CA8.inc"
};

u32 novalis_falling_rock_cam_angle DATA_SECTION(D_L01_00161CB8) = 0;

float novalis_falling_rock_cam_distance DATA_SECTION(D_L01_00161CBC) =
#include "data_inc/l01/D_L01_00161CBC.inc"
    ;

float novalis_falling_rock_cam_height DATA_SECTION(D_L01_00161CC0) =
#include "data_inc/l01/D_L01_00161CC0.inc"
    ;

float novalis_falling_rock_cam_eye_offset DATA_SECTION(D_L01_00161CC4) =
#include "data_inc/l01/D_L01_00161CC4.inc"
    ;

char novalis_falling_rock_cam_blend_speed[8] DATA_SECTION(D_L01_00161CC8) =
#include "data_inc/l01/D_L01_00161CC8.inc"
    ;

u32 novalis_falling_rock_debris_colors[] DATA_SECTION(D_L01_00161CD0) = {
#include "data_inc/l01/D_L01_00161CD0.inc"
};

u32 l01_rock_formation_debris_oclass_choices[] DATA_SECTION(D_L01_00161CE0) = {
#include "data_inc/l01/D_L01_00161CE0.inc"
};

u32 l01_bridge_piece_debris_oclass_choices[] DATA_SECTION(D_L01_00161CF0) = {
#include "data_inc/l01/D_L01_00161CF0.inc"
};

u32 l01_cave_wall_debris_oclass_choices[] DATA_SECTION(D_L01_00161D00) = {
#include "data_inc/l01/D_L01_00161D00.inc"
};

u32 pool_drip_timer[] DATA_SECTION(D_L01_00161D14) = {
#include "data_inc/l01/D_L01_00161D14.inc"
};

u32 rippling_scroll_layers_vertices_rippled[4] DATA_SECTION(D_L01_00161D70) = {0};

float D_L01_00161D80[] DATA_SECTION(D_L01_00161D80) = {
#include "data_inc/l01/D_L01_00161D80.inc"
};

float D_L01_00161D90[] DATA_SECTION(D_L01_00161D90) = {
#include "data_inc/l01/D_L01_00161D90.inc"
};

float D_L01_00161DA0[] DATA_SECTION(D_L01_00161DA0) = {
#include "data_inc/l01/D_L01_00161DA0.inc"
};

float D_L01_00161DB0[] DATA_SECTION(D_L01_00161DB0) = {
#include "data_inc/l01/D_L01_00161DB0.inc"
};

float cutscene_big_head_scale_gp[] DATA_SECTION(D_L01_00161DC0) = {
#include "data_inc/l01/D_L01_00161DC0.inc"
};

char plumber_level_eight_dialogue_data[16] DATA_SECTION(D_L01_00161DC8) =
#include "data_inc/l01/D_L01_00161DC8.inc"
    ;

u32 plumber_default_dialogue_name[] DATA_SECTION(D_L01_00161DD8) = {
#include "data_inc/l01/D_L01_00161DD8.inc"
};

u32 l01_beehive_spawn_attempt_limit[] DATA_SECTION(D_L01_00161F20) = {
#include "data_inc/l01/D_L01_00161F20.inc"
};

float gold_bolt_scale_factor DATA_SECTION(D_L01_00161FA0) =
#include "data_inc/l01/D_L01_00161FA0.inc"
    ;

float l01_gold_bolt_bobbing_height_offset_gp DATA_SECTION(D_L01_00161FA4) =
#include "data_inc/l01/D_L01_00161FA4.inc"
    ;

float l01_gold_bolt_bobbing_amplitude_gp[] DATA_SECTION(D_L01_00161FA8) = {
#include "data_inc/l01/D_L01_00161FA8.inc"
};

float gold_bolt_spin_x_deg DATA_SECTION(D_L01_00161FB0) =
#include "data_inc/l01/D_L01_00161FB0.inc"
    ;

float gold_bolt_spin_y_deg DATA_SECTION(D_L01_00161FB4) =
#include "data_inc/l01/D_L01_00161FB4.inc"
    ;

float gold_bolt_spin_z_deg DATA_SECTION(D_L01_00161FB8) =
#include "data_inc/l01/D_L01_00161FB8.inc"
    ;

float l01_gold_bolt_bobbing_phase_degrees_per_second_gp[] DATA_SECTION(D_L01_00161FBC) = {
#include "data_inc/l01/D_L01_00161FBC.inc"
};

float gold_bolt_glow_ring_tween_start_color_gp DATA_SECTION(D_L01_00161FCC) =
#include "data_inc/l01/D_L01_00161FCC.inc"
    ;

u32 gold_bolt_glow_ring_tween_end_color_gp[] DATA_SECTION(D_L01_00161FD0) = {
#include "data_inc/l01/D_L01_00161FD0.inc"
};

u32 gold_bolt_glow_ring_particle_use_flags_44_gp DATA_SECTION(D_L01_00161FD8) =
#include "data_inc/l01/D_L01_00161FD8.inc"
    ;

char gold_bolt_glow_ring_particle_texture_index_gp[4] DATA_SECTION(D_L01_00161FDC) =
#include "data_inc/l01/D_L01_00161FDC.inc"
    ;

char gold_bolt_sparkle_chance[4] DATA_SECTION(D_L01_00161FE0) =
#include "data_inc/l01/D_L01_00161FE0.inc"
    ;

float gold_bolt_particle_initial_speed_min_gp DATA_SECTION(D_L01_00161FE4) =
#include "data_inc/l01/D_L01_00161FE4.inc"
    ;

float gold_bolt_particle_initial_speed_max_gp DATA_SECTION(D_L01_00161FE8) =
#include "data_inc/l01/D_L01_00161FE8.inc"
    ;

u32 gold_bolt_particle_velocity_jitter_speed_min_gp DATA_SECTION(D_L01_00161FEC) = 0;

float gold_bolt_particle_velocity_jitter_speed_max_gp DATA_SECTION(D_L01_00161FF0) =
#include "data_inc/l01/D_L01_00161FF0.inc"
    ;

char gold_bolt_particle_lifetime_gp[4] DATA_SECTION(D_L01_00161FF4) =
#include "data_inc/l01/D_L01_00161FF4.inc"
    ;

u32 gold_bolt_particle_initial_color_gp DATA_SECTION(D_L01_00161FF8) =
#include "data_inc/l01/D_L01_00161FF8.inc"
    ;

float gold_bolt_particle_loop_color_gp DATA_SECTION(D_L01_00161FFC) =
#include "data_inc/l01/D_L01_00161FFC.inc"
    ;

float gold_bolt_particle_initial_scale_gp DATA_SECTION(D_L01_00162000) =
#include "data_inc/l01/D_L01_00162000.inc"
    ;

float gold_bolt_particle_loop_scale_gp DATA_SECTION(D_L01_00162004) =
#include "data_inc/l01/D_L01_00162004.inc"
    ;

float teleporter_child_position_z_offset_gp[] DATA_SECTION(D_L01_00162008) = {
#include "data_inc/l01/D_L01_00162008.inc"
};

float teleporter_child_displacement_angle_degrees_gp[] DATA_SECTION(D_L01_00162010) = {
#include "data_inc/l01/D_L01_00162010.inc"
};

float teleporter_child_motion_acceleration_gp DATA_SECTION(D_L01_00162018) =
#include "data_inc/l01/D_L01_00162018.inc"
    ;

float teleporter_child_motion_deceleration_gp DATA_SECTION(D_L01_0016201C) =
#include "data_inc/l01/D_L01_0016201C.inc"
    ;

u32 teleporter_child_motion_max_speed_gp[] DATA_SECTION(D_L01_00162020) = {
#include "data_inc/l01/D_L01_00162020.inc"
};

u32 level_8_teleporter_help_message_ids[] DATA_SECTION(D_L01_00162028) = {
#include "data_inc/l01/D_L01_00162028.inc"
};

u32 level_12_teleporter_help_message_ids[] DATA_SECTION(D_L01_00162030) = {
#include "data_inc/l01/D_L01_00162030.inc"
};

u32 level_16_teleporter_help_message_ids[] DATA_SECTION(D_L01_00162038) = {
#include "data_inc/l01/D_L01_00162038.inc"
};

u32 level_18_teleporter_help_message_ids[] DATA_SECTION(D_L01_00162040) = {
#include "data_inc/l01/D_L01_00162040.inc"
};

u32 moby_radius_ring_blend_minuend_selector_gp DATA_SECTION(D_L01_00162048) = 0;

u32 teleporter_ring_alpha_b DATA_SECTION(D_L01_0016204C) =
#include "data_inc/l01/D_L01_0016204C.inc"
    ;

u32 moby_radius_ring_blend_alpha_factor_selector_gp DATA_SECTION(D_L01_00162050) = 0;

u32 moby_radius_ring_blend_addend_selector_gp DATA_SECTION(D_L01_00162054) =
#include "data_inc/l01/D_L01_00162054.inc"
    ;

u32 moby_radius_ring_texture_index_gp DATA_SECTION(D_L01_00162058) =
#include "data_inc/l01/D_L01_00162058.inc"
    ;

u32 moby_radius_ring_vertex_color_gp DATA_SECTION(D_L01_0016205C) =
#include "data_inc/l01/D_L01_0016205C.inc"
    ;

u32 moby_radius_ring_center_z_gp[] DATA_SECTION(D_L01_00162060) = {
#include "data_inc/l01/D_L01_00162060.inc"
};

float D_L01_001620A0[] DATA_SECTION(D_L01_001620A0) = {
#include "data_inc/l01/D_L01_001620A0.inc"
};

float D_L01_001620B0[] DATA_SECTION(D_L01_001620B0) = {
#include "data_inc/l01/D_L01_001620B0.inc"
};

u32 D_L01_001620C0[] DATA_SECTION(D_L01_001620C0) = {
#include "data_inc/l01/D_L01_001620C0.inc"
};

float explosive_moby_gravity DATA_SECTION(D_L01_001620E8) =
#include "data_inc/l01/D_L01_001620E8.inc"
    ;

float explosive_moby_drag DATA_SECTION(D_L01_001620EC) =
#include "data_inc/l01/D_L01_001620EC.inc"
    ;

u32 explosive_moby_drag_min_speed DATA_SECTION(D_L01_001620F0) = 0;

float moby_quad_c0_offset_scale_gp[] DATA_SECTION(D_L01_001620F4) = {
#include "data_inc/l01/D_L01_001620F4.inc"
};

float moby_quad_e0_offset_scale_gp DATA_SECTION(D_L01_001620FC) =
#include "data_inc/l01/D_L01_001620FC.inc"
    ;

u32 fx_prev_pos[4] DATA_SECTION(D_L01_00162100) = {0};

u32 sandmouse_fire_interval DATA_SECTION(D_L01_00162110) =
#include "data_inc/l01/D_L01_00162110.inc"
    ;

float sandmouse_projectile_target_range_gp DATA_SECTION(D_L01_00162114) =
#include "data_inc/l01/D_L01_00162114.inc"
    ;

float sandmouse_projectile_target_yaw_limit_degrees_gp DATA_SECTION(D_L01_00162118) =
#include "data_inc/l01/D_L01_00162118.inc"
    ;

float sandmouse_projectile_target_pitch_limit_degrees_gp DATA_SECTION(D_L01_0016211C) =
#include "data_inc/l01/D_L01_0016211C.inc"
    ;

float sandmouse_projectile_spawn_offset_distance_gp DATA_SECTION(D_L01_00162120) =
#include "data_inc/l01/D_L01_00162120.inc"
    ;

float sandmouse_projectile_fallback_aim_height_gp DATA_SECTION(D_L01_00162124) =
#include "data_inc/l01/D_L01_00162124.inc"
    ;

u32 sandmouse_follow_duration_frames_gp DATA_SECTION(D_L01_00162128) =
#include "data_inc/l01/D_L01_00162128.inc"
    ;

u32 sandmouse_projectile_count_limit_gp[] DATA_SECTION(D_L01_0016212C) = {
#include "data_inc/l01/D_L01_0016212C.inc"
};

u32 sandmouse_fade_duration_frames_gp DATA_SECTION(D_L01_00162134) =
#include "data_inc/l01/D_L01_00162134.inc"
    ;

u32 sandmouse_fade_particle_min_lifetime_gp DATA_SECTION(D_L01_00162138) =
#include "data_inc/l01/D_L01_00162138.inc"
    ;

char sandmouse_fade_particle_max_lifetime_gp[4] DATA_SECTION(D_L01_0016213C) =
#include "data_inc/l01/D_L01_0016213C.inc"
    ;

float sandmouse_fade_particle_position_offset_distance_gp DATA_SECTION(D_L01_00162140) =
#include "data_inc/l01/D_L01_00162140.inc"
    ;

float sandmouse_fade_particle_min_size_gp DATA_SECTION(D_L01_00162144) =
#include "data_inc/l01/D_L01_00162144.inc"
    ;

float sandmouse_fade_particle_max_size_gp DATA_SECTION(D_L01_00162148) =
#include "data_inc/l01/D_L01_00162148.inc"
    ;

char sandmouse_fade_particle_color_high_byte_gp[4] DATA_SECTION(D_L01_0016214C) =
#include "data_inc/l01/D_L01_0016214C.inc"
    ;

float sandmouse_dust_accel DATA_SECTION(D_L01_00162150) =
#include "data_inc/l01/D_L01_00162150.inc"
    ;

float sandmouse_target_yaw_spring_strength_degrees_gp DATA_SECTION(D_L01_00162154) =
#include "data_inc/l01/D_L01_00162154.inc"
    ;

float sandmouse_target_yaw_damping_degrees_gp DATA_SECTION(D_L01_00162158) =
#include "data_inc/l01/D_L01_00162158.inc"
    ;

float sandmouse_target_yaw_turn_limit_degrees_gp DATA_SECTION(D_L01_0016215C) =
#include "data_inc/l01/D_L01_0016215C.inc"
    ;

float sandmouse_roll_per_turn DATA_SECTION(D_L01_00162160) =
#include "data_inc/l01/D_L01_00162160.inc"
    ;

float sandmouse_hover_velocity_to_rotation_y_scale_gp DATA_SECTION(D_L01_00162164) =
#include "data_inc/l01/D_L01_00162164.inc"
    ;

float sandmouse_hover_rotation_x_blend_factor_gp DATA_SECTION(D_L01_00162168) =
#include "data_inc/l01/D_L01_00162168.inc"
    ;

float sandmouse_hover_rotation_y_blend_factor_gp DATA_SECTION(D_L01_0016216C) =
#include "data_inc/l01/D_L01_0016216C.inc"
    ;

u32 sandmouse_first_particle_config[] DATA_SECTION(D_L01_00162170) = {
#include "data_inc/l01/D_L01_00162170.inc"
};

u32 sandmouse_second_particle_config[] DATA_SECTION(D_L01_00162180) = {
#include "data_inc/l01/D_L01_00162180.inc"
};

u32 sandmouse_third_particle_config[] DATA_SECTION(D_L01_00162190) = {
#include "data_inc/l01/D_L01_00162190.inc"
};

u32 level01_environment_map_uv_scroll_offsets DATA_SECTION(D_L01_001621A0) = 0;

u32 novalis_env_map_scroll_v[] DATA_SECTION(D_L01_001621A4) = {
#include "data_inc/l01/D_L01_001621A4.inc"
};
