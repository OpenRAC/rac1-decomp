/* Level 09 (Gaspar), its data records
   lit: 0x0015F000 to 0x00161FD0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/menu.h"

u32 D_L09_0015F000[] DATA_SECTION(D_L09_0015F000) = {
#include "data_inc/l09/D_L09_0015F000.inc"
};

char D_L09_0015F3C8[] DATA_SECTION(D_L09_0015F3C8) =
#include "data_inc/l09/D_L09_0015F3C8.inc"
    ;

char D_L09_0015F3D0[] DATA_SECTION(D_L09_0015F3D0) =
#include "data_inc/l09/D_L09_0015F3D0.inc"
    ;

char D_L09_0015F3D8[] DATA_SECTION(D_L09_0015F3D8) =
#include "data_inc/l09/D_L09_0015F3D8.inc"
    ;

char D_L09_0015F3E0[] DATA_SECTION(D_L09_0015F3E0) =
#include "data_inc/l09/D_L09_0015F3E0.inc"
    ;

u32 D_L09_0015F3E8[] DATA_SECTION(D_L09_0015F3E8) = {
#include "data_inc/l09/D_L09_0015F3E8.inc"
};

u32 gaspar_effect_texture_data_base[14] DATA_SECTION(D_L09_0015F520) = {0};

int gaspar_visibomb_missile_cam_flag[] DATA_SECTION(D_L09_0015F558) = {
#include "data_inc/l09/D_L09_0015F558.inc"
};

float gaspar_zero_vec[] DATA_SECTION(D_L09_0015F660) = {
#include "data_inc/l09/D_L09_0015F660.inc"
};

s32 gaspar_game_mode[2] DATA_SECTION(D_L09_0015F6A8) = {0};

int gaspar_frame_count DATA_SECTION(D_L09_0015F6B0) = {0};

float gaspar_cpu_frame_load DATA_SECTION(D_L09_0015F6B4) = 0;

u32 gaspar_draw_frame_load[] DATA_SECTION(D_L09_0015F6B8) = {
#include "data_inc/l09/D_L09_0015F6B8.inc"
};

char D_L09_0015FD48[16] DATA_SECTION(D_L09_0015FD48) =
#include "data_inc/l09/D_L09_0015FD48.inc"
    ;

char D_L09_0015FD58[16] DATA_SECTION(D_L09_0015FD58) =
#include "data_inc/l09/D_L09_0015FD58.inc"
    ;

char D_L09_0015FD68[16] DATA_SECTION(D_L09_0015FD68) =
#include "data_inc/l09/D_L09_0015FD68.inc"
    ;

char D_L09_0015FD78[16] DATA_SECTION(D_L09_0015FD78) =
#include "data_inc/l09/D_L09_0015FD78.inc"
    ;

char D_L09_0015FD88[16] DATA_SECTION(D_L09_0015FD88) =
#include "data_inc/l09/D_L09_0015FD88.inc"
    ;

char D_L09_0015FD98[16] DATA_SECTION(D_L09_0015FD98) =
#include "data_inc/l09/D_L09_0015FD98.inc"
    ;

char D_L09_0015FDA8[16] DATA_SECTION(D_L09_0015FDA8) =
#include "data_inc/l09/D_L09_0015FDA8.inc"
    ;

char D_L09_0015FDB8[16] DATA_SECTION(D_L09_0015FDB8) =
#include "data_inc/l09/D_L09_0015FDB8.inc"
    ;

char D_L09_0015FDC8[16] DATA_SECTION(D_L09_0015FDC8) =
#include "data_inc/l09/D_L09_0015FDC8.inc"
    ;

char D_L09_0015FDD8[16] DATA_SECTION(D_L09_0015FDD8) =
#include "data_inc/l09/D_L09_0015FDD8.inc"
    ;

char D_L09_0015FDE8[16] DATA_SECTION(D_L09_0015FDE8) =
#include "data_inc/l09/D_L09_0015FDE8.inc"
    ;

char D_L09_0015FDF8[16] DATA_SECTION(D_L09_0015FDF8) =
#include "data_inc/l09/D_L09_0015FDF8.inc"
    ;

char D_L09_0015FE08[16] DATA_SECTION(D_L09_0015FE08) =
#include "data_inc/l09/D_L09_0015FE08.inc"
    ;

char D_L09_0015FE18[16] DATA_SECTION(D_L09_0015FE18) =
#include "data_inc/l09/D_L09_0015FE18.inc"
    ;

char D_L09_0015FE28[16] DATA_SECTION(D_L09_0015FE28) =
#include "data_inc/l09/D_L09_0015FE28.inc"
    ;

char D_L09_0015FE38[16] DATA_SECTION(D_L09_0015FE38) =
#include "data_inc/l09/D_L09_0015FE38.inc"
    ;

char D_L09_0015FE48[16] DATA_SECTION(D_L09_0015FE48) =
#include "data_inc/l09/D_L09_0015FE48.inc"
    ;

char D_L09_0015FE58[16] DATA_SECTION(D_L09_0015FE58) =
#include "data_inc/l09/D_L09_0015FE58.inc"
    ;

u32 D_L09_0015FE68[] DATA_SECTION(D_L09_0015FE68) = {
#include "data_inc/l09/D_L09_0015FE68.inc"
};

char D_L09_0015FED0[] DATA_SECTION(D_L09_0015FED0) =
#include "data_inc/l09/D_L09_0015FED0.inc"
    ;

char D_L09_0015FED8[16] DATA_SECTION(D_L09_0015FED8) =
#include "data_inc/l09/D_L09_0015FED8.inc"
    ;

char D_L09_0015FEE8[16] DATA_SECTION(D_L09_0015FEE8) =
#include "data_inc/l09/D_L09_0015FEE8.inc"
    ;

char D_L09_0015FEF8[16] DATA_SECTION(D_L09_0015FEF8) =
#include "data_inc/l09/D_L09_0015FEF8.inc"
    ;

char D_L09_0015FF08[16] DATA_SECTION(D_L09_0015FF08) =
#include "data_inc/l09/D_L09_0015FF08.inc"
    ;

char D_L09_0015FF18[16] DATA_SECTION(D_L09_0015FF18) =
#include "data_inc/l09/D_L09_0015FF18.inc"
    ;

char D_L09_0015FF28[16] DATA_SECTION(D_L09_0015FF28) =
#include "data_inc/l09/D_L09_0015FF28.inc"
    ;

char D_L09_0015FF38[16] DATA_SECTION(D_L09_0015FF38) =
#include "data_inc/l09/D_L09_0015FF38.inc"
    ;

char D_L09_0015FF48[16] DATA_SECTION(D_L09_0015FF48) =
#include "data_inc/l09/D_L09_0015FF48.inc"
    ;

char D_L09_0015FF58[16] DATA_SECTION(D_L09_0015FF58) =
#include "data_inc/l09/D_L09_0015FF58.inc"
    ;

char D_L09_0015FF68[16] DATA_SECTION(D_L09_0015FF68) =
#include "data_inc/l09/D_L09_0015FF68.inc"
    ;

char D_L09_0015FF78[16] DATA_SECTION(D_L09_0015FF78) =
#include "data_inc/l09/D_L09_0015FF78.inc"
    ;

char D_L09_0015FF88[16] DATA_SECTION(D_L09_0015FF88) =
#include "data_inc/l09/D_L09_0015FF88.inc"
    ;

u32 D_L09_0015FF98[] DATA_SECTION(D_L09_0015FF98) = {
#include "data_inc/l09/D_L09_0015FF98.inc"
};

u8 D_L09_00160000[] DATA_SECTION(D_L09_00160000) = {
#include "data_inc/l09/D_L09_00160000.inc"
};

u8 D_L09_00160005[] DATA_SECTION(D_L09_00160005) = {
#include "data_inc/l09/D_L09_00160005.inc"
};

u16 D_L09_00160012[] DATA_SECTION(D_L09_00160012) = {
#include "data_inc/l09/D_L09_00160012.inc"
};

u16 D_L09_00160016 DATA_SECTION(D_L09_00160016) =
#include "data_inc/l09/D_L09_00160016.inc"
    ;

u8 D_L09_00160018[] DATA_SECTION(D_L09_00160018) = {
#include "data_inc/l09/D_L09_00160018.inc"
};

char D_L09_00160031[15] DATA_SECTION(D_L09_00160031) =
#include "data_inc/l09/D_L09_00160031.inc"
    ;

u32 D_L09_00160040[6] DATA_SECTION(D_L09_00160040) = {0};

u32 gaspar_mobys[3] DATA_SECTION(D_L09_00160058) = {0};

u32 gaspar_updated_mobys[] DATA_SECTION(D_L09_00160064) = {
#include "data_inc/l09/D_L09_00160064.inc"
};

u32 gaspar_cuboids[] DATA_SECTION(D_L09_0016016C) = {
#include "data_inc/l09/D_L09_0016016C.inc"
};

char D_L09_001601B8[8] DATA_SECTION(D_L09_001601B8) =
#include "data_inc/l09/D_L09_001601B8.inc"
    ;

u32 D_L09_001601C0[] DATA_SECTION(D_L09_001601C0) = {
#include "data_inc/l09/D_L09_001601C0.inc"
};

int D_L09_00160328[2] DATA_SECTION(D_L09_00160328) = {0};

MenuTextItem D_L09_00160330 DATA_SECTION(D_L09_00160330) = {0};
DATA_ALIGNMENT(D_L09_00160330, u32);

u32 D_L09_00160340[] DATA_SECTION(D_L09_00160340) = {
#include "data_inc/l09/D_L09_00160340.inc"
};

u32 D_L09_0016048C[] DATA_SECTION(D_L09_0016048C) = {
#include "data_inc/l09/D_L09_0016048C.inc"
};

char D_L09_00160710[16] DATA_SECTION(D_L09_00160710) =
#include "data_inc/l09/D_L09_00160710.inc"
    ;

char D_L09_00160720[16] DATA_SECTION(D_L09_00160720) =
#include "data_inc/l09/D_L09_00160720.inc"
    ;

char D_L09_00160730[16] DATA_SECTION(D_L09_00160730) =
#include "data_inc/l09/D_L09_00160730.inc"
    ;

char D_L09_00160740[16] DATA_SECTION(D_L09_00160740) =
#include "data_inc/l09/D_L09_00160740.inc"
    ;

char D_L09_00160750[] DATA_SECTION(D_L09_00160750) =
#include "data_inc/l09/D_L09_00160750.inc"
    ;

char D_L09_00160760[16] DATA_SECTION(D_L09_00160760) =
#include "data_inc/l09/D_L09_00160760.inc"
    ;

char D_L09_00160770[16] DATA_SECTION(D_L09_00160770) =
#include "data_inc/l09/D_L09_00160770.inc"
    ;

char D_L09_00160780[16] DATA_SECTION(D_L09_00160780) =
#include "data_inc/l09/D_L09_00160780.inc"
    ;

char D_L09_00160790[16] DATA_SECTION(D_L09_00160790) =
#include "data_inc/l09/D_L09_00160790.inc"
    ;

u32 D_L09_001607A0[] DATA_SECTION(D_L09_001607A0) = {
#include "data_inc/l09/D_L09_001607A0.inc"
};

char D_L09_00160C88[8] DATA_SECTION(D_L09_00160C88) =
#include "data_inc/l09/D_L09_00160C88.inc"
    ;

u32 D_L09_00160C90[] DATA_SECTION(D_L09_00160C90) = {
#include "data_inc/l09/D_L09_00160C90.inc"
};

char D_L09_00160CA0[8] DATA_SECTION(D_L09_00160CA0) =
#include "data_inc/l09/D_L09_00160CA0.inc"
    ;

char D_L09_00160CA8[8] DATA_SECTION(D_L09_00160CA8) =
#include "data_inc/l09/D_L09_00160CA8.inc"
    ;

char D_L09_00160CB0[] DATA_SECTION(D_L09_00160CB0) =
#include "data_inc/l09/D_L09_00160CB0.inc"
    ;

u32 D_L09_00160CB8[] DATA_SECTION(D_L09_00160CB8) = {
#include "data_inc/l09/D_L09_00160CB8.inc"
};

char D_L09_00160CD0[8] DATA_SECTION(D_L09_00160CD0) =
#include "data_inc/l09/D_L09_00160CD0.inc"
    ;

char D_L09_00160CD8[8] DATA_SECTION(D_L09_00160CD8) =
#include "data_inc/l09/D_L09_00160CD8.inc"
    ;

char D_L09_00160CE0[8] DATA_SECTION(D_L09_00160CE0) =
#include "data_inc/l09/D_L09_00160CE0.inc"
    ;

char D_L09_00160CE8[8] DATA_SECTION(D_L09_00160CE8) =
#include "data_inc/l09/D_L09_00160CE8.inc"
    ;

char D_L09_00160CF0[8] DATA_SECTION(D_L09_00160CF0) =
#include "data_inc/l09/D_L09_00160CF0.inc"
    ;

char D_L09_00160CF8[8] DATA_SECTION(D_L09_00160CF8) =
#include "data_inc/l09/D_L09_00160CF8.inc"
    ;

char D_L09_00160D00[] DATA_SECTION(D_L09_00160D00) =
#include "data_inc/l09/D_L09_00160D00.inc"
    ;

u32 D_L09_00160D08[] DATA_SECTION(D_L09_00160D08) = {
#include "data_inc/l09/D_L09_00160D08.inc"
};

u32 D_L09_00160D20[] DATA_SECTION(D_L09_00160D20) = {
#include "data_inc/l09/D_L09_00160D20.inc"
};

char D_L09_00160D30[8] DATA_SECTION(D_L09_00160D30) =
#include "data_inc/l09/D_L09_00160D30.inc"
    ;

u32 D_L09_00160D38[] DATA_SECTION(D_L09_00160D38) = {
#include "data_inc/l09/D_L09_00160D38.inc"
};

char D_L09_00160D50[8] DATA_SECTION(D_L09_00160D50) =
#include "data_inc/l09/D_L09_00160D50.inc"
    ;

u32 D_L09_00160D58[] DATA_SECTION(D_L09_00160D58) = {
#include "data_inc/l09/D_L09_00160D58.inc"
};

u32 D_L09_00160D68[] DATA_SECTION(D_L09_00160D68) = {
#include "data_inc/l09/D_L09_00160D68.inc"
};

char D_L09_00160D78[8] DATA_SECTION(D_L09_00160D78) =
#include "data_inc/l09/D_L09_00160D78.inc"
    ;

u32 D_L09_00160D80[] DATA_SECTION(D_L09_00160D80) = {
#include "data_inc/l09/D_L09_00160D80.inc"
};

u32 D_L09_00160D98[2] DATA_SECTION(D_L09_00160D98) = {0};

char D_L09_00160DA0[8] DATA_SECTION(D_L09_00160DA0) =
#include "data_inc/l09/D_L09_00160DA0.inc"
    ;

u32 D_L09_00160DA8[] DATA_SECTION(D_L09_00160DA8) = {
#include "data_inc/l09/D_L09_00160DA8.inc"
};

char D_L09_00160DC0[16] DATA_SECTION(D_L09_00160DC0) =
#include "data_inc/l09/D_L09_00160DC0.inc"
    ;

char D_L09_00160DD0[16] DATA_SECTION(D_L09_00160DD0) =
#include "data_inc/l09/D_L09_00160DD0.inc"
    ;

char D_L09_00160DE0[16] DATA_SECTION(D_L09_00160DE0) =
#include "data_inc/l09/D_L09_00160DE0.inc"
    ;

char D_L09_00160DF0[16] DATA_SECTION(D_L09_00160DF0) =
#include "data_inc/l09/D_L09_00160DF0.inc"
    ;

char D_L09_00160E00[16] DATA_SECTION(D_L09_00160E00) =
#include "data_inc/l09/D_L09_00160E00.inc"
    ;

char D_L09_00160E10[16] DATA_SECTION(D_L09_00160E10) =
#include "data_inc/l09/D_L09_00160E10.inc"
    ;

char D_L09_00160E20[16] DATA_SECTION(D_L09_00160E20) =
#include "data_inc/l09/D_L09_00160E20.inc"
    ;

char D_L09_00160E30[16] DATA_SECTION(D_L09_00160E30) =
#include "data_inc/l09/D_L09_00160E30.inc"
    ;

char D_L09_00160E40[16] DATA_SECTION(D_L09_00160E40) =
#include "data_inc/l09/D_L09_00160E40.inc"
    ;

char D_L09_00160E50[16] DATA_SECTION(D_L09_00160E50) =
#include "data_inc/l09/D_L09_00160E50.inc"
    ;

char D_L09_00160E60[16] DATA_SECTION(D_L09_00160E60) =
#include "data_inc/l09/D_L09_00160E60.inc"
    ;

char D_L09_00160E70[16] DATA_SECTION(D_L09_00160E70) =
#include "data_inc/l09/D_L09_00160E70.inc"
    ;

char D_L09_00160E80[16] DATA_SECTION(D_L09_00160E80) =
#include "data_inc/l09/D_L09_00160E80.inc"
    ;

char D_L09_00160E90[16] DATA_SECTION(D_L09_00160E90) =
#include "data_inc/l09/D_L09_00160E90.inc"
    ;

char D_L09_00160EA0[16] DATA_SECTION(D_L09_00160EA0) =
#include "data_inc/l09/D_L09_00160EA0.inc"
    ;

char D_L09_00160EB0[16] DATA_SECTION(D_L09_00160EB0) =
#include "data_inc/l09/D_L09_00160EB0.inc"
    ;

char D_L09_00160EC0[8] DATA_SECTION(D_L09_00160EC0) =
#include "data_inc/l09/D_L09_00160EC0.inc"
    ;

char D_L09_00160EC8[] DATA_SECTION(D_L09_00160EC8) =
#include "data_inc/l09/D_L09_00160EC8.inc"
    ;

char D_L09_00160ED8[] DATA_SECTION(D_L09_00160ED8) =
#include "data_inc/l09/D_L09_00160ED8.inc"
    ;

char D_L09_00160EE0[16] DATA_SECTION(D_L09_00160EE0) =
#include "data_inc/l09/D_L09_00160EE0.inc"
    ;

char D_L09_00160EF0[8] DATA_SECTION(D_L09_00160EF0) =
#include "data_inc/l09/D_L09_00160EF0.inc"
    ;

char D_L09_00160EF8[8] DATA_SECTION(D_L09_00160EF8) =
#include "data_inc/l09/D_L09_00160EF8.inc"
    ;

char D_L09_00160F00[8] DATA_SECTION(D_L09_00160F00) =
#include "data_inc/l09/D_L09_00160F00.inc"
    ;

u32 D_L09_00160F08[] DATA_SECTION(D_L09_00160F08) = {
#include "data_inc/l09/D_L09_00160F08.inc"
};

char D_L09_00160F20[8] DATA_SECTION(D_L09_00160F20) =
#include "data_inc/l09/D_L09_00160F20.inc"
    ;

u32 D_L09_00160F28[] DATA_SECTION(D_L09_00160F28) = {
#include "data_inc/l09/D_L09_00160F28.inc"
};

u32 l09_packet[] DATA_SECTION(D_L09_00161240) = {
#include "data_inc/l09/D_L09_00161240.inc"
};

u32 D_L09_001612F0[] DATA_SECTION(D_L09_001612F0) = {
#include "data_inc/l09/D_L09_001612F0.inc"
};

unsigned long gaspar_textured_grid_tex0 DATA_SECTION(D_L09_00161370) = {0};

float gaspar_textured_grid_saved_fog_near_distance DATA_SECTION(D_L09_00161378) = 0;

float gaspar_textured_grid_saved_fog_far_distance DATA_SECTION(D_L09_0016137C) = 0;

float gaspar_textured_grid_saved_fog_near_intensity DATA_SECTION(D_L09_00161380) = 0;

u32 gaspar_textured_grid_saved_fog_far_intensity[] DATA_SECTION(D_L09_00161384) = {
#include "data_inc/l09/D_L09_00161384.inc"
};

char airship_part_splash_count[4] DATA_SECTION(D_L09_001613F0) =
#include "data_inc/l09/D_L09_001613F0.inc"
    ;

u32 airship_part_splash_start_color DATA_SECTION(D_L09_001613F4) =
#include "data_inc/l09/D_L09_001613F4.inc"
    ;

float airship_part_splash_end_color DATA_SECTION(D_L09_001613F8) =
#include "data_inc/l09/D_L09_001613F8.inc"
    ;

float airship_part_splash_start_rise DATA_SECTION(D_L09_001613FC) =
#include "data_inc/l09/D_L09_001613FC.inc"
    ;

float airship_part_splash_end_rise DATA_SECTION(D_L09_00161400) =
#include "data_inc/l09/D_L09_00161400.inc"
    ;

float airship_part_splash_start_spread DATA_SECTION(D_L09_00161404) =
#include "data_inc/l09/D_L09_00161404.inc"
    ;

float airship_part_splash_end_spread DATA_SECTION(D_L09_00161408) =
#include "data_inc/l09/D_L09_00161408.inc"
    ;

u32 airship_part_splash_in_ticks DATA_SECTION(D_L09_0016140C) =
#include "data_inc/l09/D_L09_0016140C.inc"
    ;

u32 airship_part_splash_mid_ticks DATA_SECTION(D_L09_00161410) =
#include "data_inc/l09/D_L09_00161410.inc"
    ;

u32 airship_part_splash_out_ticks DATA_SECTION(D_L09_00161414) =
#include "data_inc/l09/D_L09_00161414.inc"
    ;

float airship_part_splash_start_size DATA_SECTION(D_L09_00161418) =
#include "data_inc/l09/D_L09_00161418.inc"
    ;

float airship_part_splash_end_size DATA_SECTION(D_L09_0016141C) =
#include "data_inc/l09/D_L09_0016141C.inc"
    ;

float airship_part_initial_downward_acceleration_range_start_gp DATA_SECTION(D_L09_00161420) =
#include "data_inc/l09/D_L09_00161420.inc"
    ;

float airship_part_initial_downward_acceleration_range_end_gp DATA_SECTION(D_L09_00161424) =
#include "data_inc/l09/D_L09_00161424.inc"
    ;

float airship_part_downward_acceleration_override_range_start_gp DATA_SECTION(D_L09_00161428) =
#include "data_inc/l09/D_L09_00161428.inc"
    ;

float airship_part_downward_acceleration_override_range_end_gp DATA_SECTION(D_L09_0016142C) =
#include "data_inc/l09/D_L09_0016142C.inc"
    ;

float airship_part_breakup_offset_velocity_scale_gp DATA_SECTION(D_L09_00161430) =
#include "data_inc/l09/D_L09_00161430.inc"
    ;

float airship_part_breakup_away_from_hero_speed_gp DATA_SECTION(D_L09_00161434) =
#include "data_inc/l09/D_L09_00161434.inc"
    ;

float airship_part_tumble_x_max DATA_SECTION(D_L09_00161438) =
#include "data_inc/l09/D_L09_00161438.inc"
    ;

float airship_part_tumble_y_max DATA_SECTION(D_L09_0016143C) =
#include "data_inc/l09/D_L09_0016143C.inc"
    ;

float airship_part_breakup_away_from_hero_speed_override_gp DATA_SECTION(D_L09_00161440) =
#include "data_inc/l09/D_L09_00161440.inc"
    ;

float airship_hull_wait_spin_rate DATA_SECTION(D_L09_00161444) =
#include "data_inc/l09/D_L09_00161444.inc"
    ;

char airship_part_breakup_delay_range_start_gp[4] DATA_SECTION(D_L09_00161448) =
#include "data_inc/l09/D_L09_00161448.inc"
    ;

char airship_part_breakup_delay_range_end_gp[4] DATA_SECTION(D_L09_0016144C) =
#include "data_inc/l09/D_L09_0016144C.inc"
    ;

int airship_parts_alive_count[2] DATA_SECTION(D_L09_00161450) = {0};

u32 airship_part_smoke_colors[] DATA_SECTION(D_L09_00161458) = {
#include "data_inc/l09/D_L09_00161458.inc"
};

float seeker_knockback_gravity_scale[] DATA_SECTION(D_L09_00161480) = {
#include "data_inc/l09/D_L09_00161480.inc"
};

float seeker_hurt_knockback_xy_scale DATA_SECTION(D_L09_00161488) =
#include "data_inc/l09/D_L09_00161488.inc"
    ;

float seeker_fatal_knockback_z_scale DATA_SECTION(D_L09_0016148C) =
#include "data_inc/l09/D_L09_0016148C.inc"
    ;

float seeker_fatal_knockback_xy_scale DATA_SECTION(D_L09_00161490) =
#include "data_inc/l09/D_L09_00161490.inc"
    ;

u32 seeker_scale[] DATA_SECTION(D_L09_00161494) = {
#include "data_inc/l09/D_L09_00161494.inc"
};

float chomper_hit_rise DATA_SECTION(D_L09_00161948) =
#include "data_inc/l09/D_L09_00161948.inc"
    ;

float chomper_hit_speed[] DATA_SECTION(D_L09_0016194C) = {
#include "data_inc/l09/D_L09_0016194C.inc"
};

u32 gaspar_chomper_suck_anims[] DATA_SECTION(D_L09_00161958) = {
#include "data_inc/l09/D_L09_00161958.inc"
};

float platform_hero_offset_tilt_gain_gp DATA_SECTION(D_L09_00161A74) =
#include "data_inc/l09/D_L09_00161A74.inc"
    ;

float platform_sink_speed_gp DATA_SECTION(D_L09_00161A78) =
#include "data_inc/l09/D_L09_00161A78.inc"
    ;

float platform_height_return_gain_gp[] DATA_SECTION(D_L09_00161A7C) = {
#include "data_inc/l09/D_L09_00161A7C.inc"
};

float platform_active_tilt_error_gain_gp DATA_SECTION(D_L09_00161A84) =
#include "data_inc/l09/D_L09_00161A84.inc"
    ;

float platform_active_tilt_velocity_damping_gp DATA_SECTION(D_L09_00161A88) =
#include "data_inc/l09/D_L09_00161A88.inc"
    ;

float platform_active_tilt_velocity_limit_gp DATA_SECTION(D_L09_00161A8C) =
#include "data_inc/l09/D_L09_00161A8C.inc"
    ;

float platform_return_tilt_error_gain_gp DATA_SECTION(D_L09_00161A90) =
#include "data_inc/l09/D_L09_00161A90.inc"
    ;

float platform_return_tilt_velocity_damping_gp DATA_SECTION(D_L09_00161A94) =
#include "data_inc/l09/D_L09_00161A94.inc"
    ;

u32 platform_return_tilt_velocity_limit_gp[] DATA_SECTION(D_L09_00161A98) = {
#include "data_inc/l09/D_L09_00161A98.inc"
};

float turret_camera_offset_length_gp DATA_SECTION(D_L09_00161D30) =
#include "data_inc/l09/D_L09_00161D30.inc"
    ;

char turret_camera_z_offset_gp[12] DATA_SECTION(D_L09_00161D34) =
#include "data_inc/l09/D_L09_00161D34.inc"
    ;

short turret_lamp_local_offset_gp[] DATA_SECTION(D_L09_00161D40) = {
#include "data_inc/l09/D_L09_00161D40.inc"
};

float floating_ship_piece_hero_offset_tilt_gain_gp DATA_SECTION(D_L09_00161E44) =
#include "data_inc/l09/D_L09_00161E44.inc"
    ;

float floating_ship_piece_sink_speed_gp DATA_SECTION(D_L09_00161E48) =
#include "data_inc/l09/D_L09_00161E48.inc"
    ;

float floating_ship_piece_height_return_rate_gp[] DATA_SECTION(D_L09_00161E4C) = {
#include "data_inc/l09/D_L09_00161E4C.inc"
};

float floating_ship_piece_loaded_tilt_stiffness_gp DATA_SECTION(D_L09_00161E54) =
#include "data_inc/l09/D_L09_00161E54.inc"
    ;

float floating_ship_piece_loaded_tilt_damping_gp DATA_SECTION(D_L09_00161E58) =
#include "data_inc/l09/D_L09_00161E58.inc"
    ;

float floating_ship_piece_loaded_tilt_max_speed_gp DATA_SECTION(D_L09_00161E5C) =
#include "data_inc/l09/D_L09_00161E5C.inc"
    ;

float floating_ship_piece_return_tilt_stiffness_gp DATA_SECTION(D_L09_00161E60) =
#include "data_inc/l09/D_L09_00161E60.inc"
    ;

float floating_ship_piece_return_tilt_damping_gp DATA_SECTION(D_L09_00161E64) =
#include "data_inc/l09/D_L09_00161E64.inc"
    ;

float floating_ship_piece_return_tilt_max_speed_gp[] DATA_SECTION(D_L09_00161E68) = {
#include "data_inc/l09/D_L09_00161E68.inc"
};

u32 gaspar_shuttle_climb_scale[] DATA_SECTION(D_L09_00161E78) = {
#include "data_inc/l09/D_L09_00161E78.inc"
};
