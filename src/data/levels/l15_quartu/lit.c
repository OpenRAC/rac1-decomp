/* Level 15 (Quartu), its data records
   lit: 0x0015F000 to 0x00162460
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/menu.h"
#include "structs/screen_tint.h"
#include "structs/small_records.h"

u32 D_L15_0015F000[] DATA_SECTION(D_L15_0015F000) = {
#include "data_inc/l15/D_L15_0015F000.inc"
};

u32 quartu_camera_descriptors[] DATA_SECTION(D_L15_0015F050) = {
#include "data_inc/l15/D_L15_0015F050.inc"
};

char D_L15_0015F3C8[] DATA_SECTION(D_L15_0015F3C8) =
#include "data_inc/l15/D_L15_0015F3C8.inc"
    ;

char D_L15_0015F3D0[] DATA_SECTION(D_L15_0015F3D0) =
#include "data_inc/l15/D_L15_0015F3D0.inc"
    ;

char D_L15_0015F3D8[] DATA_SECTION(D_L15_0015F3D8) =
#include "data_inc/l15/D_L15_0015F3D8.inc"
    ;

char D_L15_0015F3E0[] DATA_SECTION(D_L15_0015F3E0) =
#include "data_inc/l15/D_L15_0015F3E0.inc"
    ;

char D_L15_0015F3E8[36] DATA_SECTION(D_L15_0015F3E8) =
#include "data_inc/l15/D_L15_0015F3E8.inc"
    ;

u32 quartu_visibomb_render_override_active[] DATA_SECTION(D_L15_0015F40C) = {
#include "data_inc/l15/D_L15_0015F40C.inc"
};

ScreenTint quartu_secondary_screen_overlay DATA_SECTION(D_L15_0015F420) = {0};

u32 quartu_screen_overlay DATA_SECTION(D_L15_0015F430) = 0;

u8 D_L15_0015F434[3] DATA_SECTION(D_L15_0015F434) = {0};

u8 D_L15_0015F437 DATA_SECTION(D_L15_0015F437) = 0;

u32 D_L15_0015F438[] DATA_SECTION(D_L15_0015F438) = {
#include "data_inc/l15/D_L15_0015F438.inc"
};

int quartu_rendered_frame_count DATA_SECTION(D_L15_0015F4F8) = {0};

float quartu_fade_level[18] DATA_SECTION(D_L15_0015F4FC) = {0};

u8 quartu_fog_color_red DATA_SECTION(D_L15_0015F544) = 0;

u8 quartu_fog_color_green DATA_SECTION(D_L15_0015F545) = 0;

u16 quartu_fog_color_blue DATA_SECTION(D_L15_0015F546) = 0;

float quartu_fog_near_distance DATA_SECTION(D_L15_0015F548) = 0;

float quartu_fog_far_distance DATA_SECTION(D_L15_0015F54C) = 0;

float quartu_fog_near_intensity DATA_SECTION(D_L15_0015F550) = 0;

u32 quartu_fog_far_intensity[] DATA_SECTION(D_L15_0015F554) = {
#include "data_inc/l15/D_L15_0015F554.inc"
};

float quartu_zero_vec[5] DATA_SECTION(D_L15_0015F660) = {0};

float quartu_help_message_owner[] DATA_SECTION(D_L15_0015F674) = {
#include "data_inc/l15/D_L15_0015F674.inc"
};

u32 quartu_mine_77_killed_hero[9] DATA_SECTION(D_L15_0015F684) = {0};

u32 quartu_game_mode[2] DATA_SECTION(D_L15_0015F6A8) = {0};

int quartu_frame_count DATA_SECTION(D_L15_0015F6B0) = {0};

float quartu_cpu_frame_load[25] DATA_SECTION(D_L15_0015F6B4) = {0};

float quartu_death_height[2] DATA_SECTION(D_L15_0015F718) = {0};

int quartu_banner_frames_left[] DATA_SECTION(D_L15_0015F720) = {
#include "data_inc/l15/D_L15_0015F720.inc"
};

float quartu_hero_hover_end_tap_timer[] DATA_SECTION(D_L15_0015F758) = {
#include "data_inc/l15/D_L15_0015F758.inc"
};

int quartu_look_stat_timer DATA_SECTION(D_L15_0015F768) = {0};

u32 quartu_look_stat_count[] DATA_SECTION(D_L15_0015F76C) = {
#include "data_inc/l15/D_L15_0015F76C.inc"
};

short quartu_hero_run_step_start_frames[] DATA_SECTION(D_L15_0015F7B8) = {
#include "data_inc/l15/D_L15_0015F7B8.inc"
};

u32 quartu_hero_run_step_start_frames_1[] DATA_SECTION(D_L15_0015F7BC) = {
#include "data_inc/l15/D_L15_0015F7BC.inc"
};

short quartu_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L15_0015F7C8) = {
#include "data_inc/l15/D_L15_0015F7C8.inc"
};

u32 quartu_mission_state_at_load[] DATA_SECTION(D_L15_0015FD08) = {
#include "data_inc/l15/D_L15_0015FD08.inc"
};

char D_L15_0015FD48[16] DATA_SECTION(D_L15_0015FD48) =
#include "data_inc/l15/D_L15_0015FD48.inc"
    ;

char D_L15_0015FD58[16] DATA_SECTION(D_L15_0015FD58) =
#include "data_inc/l15/D_L15_0015FD58.inc"
    ;

char D_L15_0015FD68[16] DATA_SECTION(D_L15_0015FD68) =
#include "data_inc/l15/D_L15_0015FD68.inc"
    ;

char D_L15_0015FD78[16] DATA_SECTION(D_L15_0015FD78) =
#include "data_inc/l15/D_L15_0015FD78.inc"
    ;

char D_L15_0015FD88[16] DATA_SECTION(D_L15_0015FD88) =
#include "data_inc/l15/D_L15_0015FD88.inc"
    ;

char D_L15_0015FD98[16] DATA_SECTION(D_L15_0015FD98) =
#include "data_inc/l15/D_L15_0015FD98.inc"
    ;

char D_L15_0015FDA8[16] DATA_SECTION(D_L15_0015FDA8) =
#include "data_inc/l15/D_L15_0015FDA8.inc"
    ;

char D_L15_0015FDB8[16] DATA_SECTION(D_L15_0015FDB8) =
#include "data_inc/l15/D_L15_0015FDB8.inc"
    ;

char D_L15_0015FDC8[16] DATA_SECTION(D_L15_0015FDC8) =
#include "data_inc/l15/D_L15_0015FDC8.inc"
    ;

char D_L15_0015FDD8[16] DATA_SECTION(D_L15_0015FDD8) =
#include "data_inc/l15/D_L15_0015FDD8.inc"
    ;

char D_L15_0015FDE8[16] DATA_SECTION(D_L15_0015FDE8) =
#include "data_inc/l15/D_L15_0015FDE8.inc"
    ;

char D_L15_0015FDF8[16] DATA_SECTION(D_L15_0015FDF8) =
#include "data_inc/l15/D_L15_0015FDF8.inc"
    ;

char D_L15_0015FE08[16] DATA_SECTION(D_L15_0015FE08) =
#include "data_inc/l15/D_L15_0015FE08.inc"
    ;

char D_L15_0015FE18[16] DATA_SECTION(D_L15_0015FE18) =
#include "data_inc/l15/D_L15_0015FE18.inc"
    ;

char D_L15_0015FE28[16] DATA_SECTION(D_L15_0015FE28) =
#include "data_inc/l15/D_L15_0015FE28.inc"
    ;

char D_L15_0015FE38[16] DATA_SECTION(D_L15_0015FE38) =
#include "data_inc/l15/D_L15_0015FE38.inc"
    ;

char D_L15_0015FE48[16] DATA_SECTION(D_L15_0015FE48) =
#include "data_inc/l15/D_L15_0015FE48.inc"
    ;

char D_L15_0015FE58[16] DATA_SECTION(D_L15_0015FE58) =
#include "data_inc/l15/D_L15_0015FE58.inc"
    ;

u32 D_L15_0015FE68[] DATA_SECTION(D_L15_0015FE68) = {
#include "data_inc/l15/D_L15_0015FE68.inc"
};

char D_L15_0015FED0[] DATA_SECTION(D_L15_0015FED0) =
#include "data_inc/l15/D_L15_0015FED0.inc"
    ;

char D_L15_0015FED8[16] DATA_SECTION(D_L15_0015FED8) =
#include "data_inc/l15/D_L15_0015FED8.inc"
    ;

char D_L15_0015FEE8[16] DATA_SECTION(D_L15_0015FEE8) =
#include "data_inc/l15/D_L15_0015FEE8.inc"
    ;

char D_L15_0015FEF8[16] DATA_SECTION(D_L15_0015FEF8) =
#include "data_inc/l15/D_L15_0015FEF8.inc"
    ;

char D_L15_0015FF08[16] DATA_SECTION(D_L15_0015FF08) =
#include "data_inc/l15/D_L15_0015FF08.inc"
    ;

char D_L15_0015FF18[16] DATA_SECTION(D_L15_0015FF18) =
#include "data_inc/l15/D_L15_0015FF18.inc"
    ;

char D_L15_0015FF28[16] DATA_SECTION(D_L15_0015FF28) =
#include "data_inc/l15/D_L15_0015FF28.inc"
    ;

char D_L15_0015FF38[16] DATA_SECTION(D_L15_0015FF38) =
#include "data_inc/l15/D_L15_0015FF38.inc"
    ;

char D_L15_0015FF48[16] DATA_SECTION(D_L15_0015FF48) =
#include "data_inc/l15/D_L15_0015FF48.inc"
    ;

char D_L15_0015FF58[16] DATA_SECTION(D_L15_0015FF58) =
#include "data_inc/l15/D_L15_0015FF58.inc"
    ;

char D_L15_0015FF68[16] DATA_SECTION(D_L15_0015FF68) =
#include "data_inc/l15/D_L15_0015FF68.inc"
    ;

char D_L15_0015FF78[16] DATA_SECTION(D_L15_0015FF78) =
#include "data_inc/l15/D_L15_0015FF78.inc"
    ;

char D_L15_0015FF88[16] DATA_SECTION(D_L15_0015FF88) =
#include "data_inc/l15/D_L15_0015FF88.inc"
    ;

u32 D_L15_0015FF98[] DATA_SECTION(D_L15_0015FF98) = {
#include "data_inc/l15/D_L15_0015FF98.inc"
};

u8 D_L15_00160000[] DATA_SECTION(D_L15_00160000) = {
#include "data_inc/l15/D_L15_00160000.inc"
};

u8 D_L15_00160005[] DATA_SECTION(D_L15_00160005) = {
#include "data_inc/l15/D_L15_00160005.inc"
};

u16 D_L15_00160012[] DATA_SECTION(D_L15_00160012) = {
#include "data_inc/l15/D_L15_00160012.inc"
};

u16 D_L15_00160016 DATA_SECTION(D_L15_00160016) =
#include "data_inc/l15/D_L15_00160016.inc"
    ;

u8 D_L15_00160018[] DATA_SECTION(D_L15_00160018) = {
#include "data_inc/l15/D_L15_00160018.inc"
};

char D_L15_00160031[15] DATA_SECTION(D_L15_00160031) =
#include "data_inc/l15/D_L15_00160031.inc"
    ;

u32 D_L15_00160040[6] DATA_SECTION(D_L15_00160040) = {0};

int quartu_mobys[3] DATA_SECTION(D_L15_00160058) = {0};

u32 quartu_updated_mobys[] DATA_SECTION(D_L15_00160064) = {
#include "data_inc/l15/D_L15_00160064.inc"
};

u32 quartu_cuboids[] DATA_SECTION(D_L15_0016016C) = {
#include "data_inc/l15/D_L15_0016016C.inc"
};

char D_L15_001601B8[8] DATA_SECTION(D_L15_001601B8) =
#include "data_inc/l15/D_L15_001601B8.inc"
    ;

u32 D_L15_001601C0[] DATA_SECTION(D_L15_001601C0) = {
#include "data_inc/l15/D_L15_001601C0.inc"
};

u32 quartu_owner_target_particle_life[] DATA_SECTION(D_L15_0016027C) = {
#include "data_inc/l15/D_L15_0016027C.inc"
};

int D_L15_00160328[2] DATA_SECTION(D_L15_00160328) = {0};

MenuTextItem D_L15_00160330 DATA_SECTION(D_L15_00160330) = {0};
DATA_ALIGNMENT(D_L15_00160330, u32);

u32 D_L15_00160340[] DATA_SECTION(D_L15_00160340) = {
#include "data_inc/l15/D_L15_00160340.inc"
};

u32 D_L15_0016048C[] DATA_SECTION(D_L15_0016048C) = {
#include "data_inc/l15/D_L15_0016048C.inc"
};

char D_L15_00160710[16] DATA_SECTION(D_L15_00160710) =
#include "data_inc/l15/D_L15_00160710.inc"
    ;

char D_L15_00160720[16] DATA_SECTION(D_L15_00160720) =
#include "data_inc/l15/D_L15_00160720.inc"
    ;

char D_L15_00160730[16] DATA_SECTION(D_L15_00160730) =
#include "data_inc/l15/D_L15_00160730.inc"
    ;

char D_L15_00160740[16] DATA_SECTION(D_L15_00160740) =
#include "data_inc/l15/D_L15_00160740.inc"
    ;

char D_L15_00160750[] DATA_SECTION(D_L15_00160750) =
#include "data_inc/l15/D_L15_00160750.inc"
    ;

char D_L15_00160760[16] DATA_SECTION(D_L15_00160760) =
#include "data_inc/l15/D_L15_00160760.inc"
    ;

char D_L15_00160770[16] DATA_SECTION(D_L15_00160770) =
#include "data_inc/l15/D_L15_00160770.inc"
    ;

char D_L15_00160780[16] DATA_SECTION(D_L15_00160780) =
#include "data_inc/l15/D_L15_00160780.inc"
    ;

char D_L15_00160790[16] DATA_SECTION(D_L15_00160790) =
#include "data_inc/l15/D_L15_00160790.inc"
    ;

u32 D_L15_001607A0[] DATA_SECTION(D_L15_001607A0) = {
#include "data_inc/l15/D_L15_001607A0.inc"
};

char D_L15_00160C88[8] DATA_SECTION(D_L15_00160C88) =
#include "data_inc/l15/D_L15_00160C88.inc"
    ;

u32 D_L15_00160C90[] DATA_SECTION(D_L15_00160C90) = {
#include "data_inc/l15/D_L15_00160C90.inc"
};

char D_L15_00160CA0[8] DATA_SECTION(D_L15_00160CA0) =
#include "data_inc/l15/D_L15_00160CA0.inc"
    ;

char D_L15_00160CA8[8] DATA_SECTION(D_L15_00160CA8) =
#include "data_inc/l15/D_L15_00160CA8.inc"
    ;

char D_L15_00160CB0[] DATA_SECTION(D_L15_00160CB0) =
#include "data_inc/l15/D_L15_00160CB0.inc"
    ;

u32 D_L15_00160CB8[] DATA_SECTION(D_L15_00160CB8) = {
#include "data_inc/l15/D_L15_00160CB8.inc"
};

char D_L15_00160CD0[8] DATA_SECTION(D_L15_00160CD0) =
#include "data_inc/l15/D_L15_00160CD0.inc"
    ;

char D_L15_00160CD8[8] DATA_SECTION(D_L15_00160CD8) =
#include "data_inc/l15/D_L15_00160CD8.inc"
    ;

char D_L15_00160CE0[8] DATA_SECTION(D_L15_00160CE0) =
#include "data_inc/l15/D_L15_00160CE0.inc"
    ;

char D_L15_00160CE8[8] DATA_SECTION(D_L15_00160CE8) =
#include "data_inc/l15/D_L15_00160CE8.inc"
    ;

char D_L15_00160CF0[8] DATA_SECTION(D_L15_00160CF0) =
#include "data_inc/l15/D_L15_00160CF0.inc"
    ;

char D_L15_00160CF8[8] DATA_SECTION(D_L15_00160CF8) =
#include "data_inc/l15/D_L15_00160CF8.inc"
    ;

char D_L15_00160D00[] DATA_SECTION(D_L15_00160D00) =
#include "data_inc/l15/D_L15_00160D00.inc"
    ;

u32 D_L15_00160D08[] DATA_SECTION(D_L15_00160D08) = {
#include "data_inc/l15/D_L15_00160D08.inc"
};

u32 D_L15_00160D20[] DATA_SECTION(D_L15_00160D20) = {
#include "data_inc/l15/D_L15_00160D20.inc"
};

char D_L15_00160D30[8] DATA_SECTION(D_L15_00160D30) =
#include "data_inc/l15/D_L15_00160D30.inc"
    ;

u32 D_L15_00160D38[] DATA_SECTION(D_L15_00160D38) = {
#include "data_inc/l15/D_L15_00160D38.inc"
};

char D_L15_00160D50[8] DATA_SECTION(D_L15_00160D50) =
#include "data_inc/l15/D_L15_00160D50.inc"
    ;

u32 D_L15_00160D58[] DATA_SECTION(D_L15_00160D58) = {
#include "data_inc/l15/D_L15_00160D58.inc"
};

u32 D_L15_00160D68[] DATA_SECTION(D_L15_00160D68) = {
#include "data_inc/l15/D_L15_00160D68.inc"
};

char D_L15_00160D78[8] DATA_SECTION(D_L15_00160D78) =
#include "data_inc/l15/D_L15_00160D78.inc"
    ;

u32 D_L15_00160D80[] DATA_SECTION(D_L15_00160D80) = {
#include "data_inc/l15/D_L15_00160D80.inc"
};

u32 D_L15_00160D98[2] DATA_SECTION(D_L15_00160D98) = {0};

char D_L15_00160DA0[8] DATA_SECTION(D_L15_00160DA0) =
#include "data_inc/l15/D_L15_00160DA0.inc"
    ;

u32 D_L15_00160DA8[] DATA_SECTION(D_L15_00160DA8) = {
#include "data_inc/l15/D_L15_00160DA8.inc"
};

char D_L15_00160DC0[16] DATA_SECTION(D_L15_00160DC0) =
#include "data_inc/l15/D_L15_00160DC0.inc"
    ;

char D_L15_00160DD0[16] DATA_SECTION(D_L15_00160DD0) =
#include "data_inc/l15/D_L15_00160DD0.inc"
    ;

char D_L15_00160DE0[16] DATA_SECTION(D_L15_00160DE0) =
#include "data_inc/l15/D_L15_00160DE0.inc"
    ;

char D_L15_00160DF0[16] DATA_SECTION(D_L15_00160DF0) =
#include "data_inc/l15/D_L15_00160DF0.inc"
    ;

char D_L15_00160E00[16] DATA_SECTION(D_L15_00160E00) =
#include "data_inc/l15/D_L15_00160E00.inc"
    ;

char D_L15_00160E10[16] DATA_SECTION(D_L15_00160E10) =
#include "data_inc/l15/D_L15_00160E10.inc"
    ;

char D_L15_00160E20[16] DATA_SECTION(D_L15_00160E20) =
#include "data_inc/l15/D_L15_00160E20.inc"
    ;

char D_L15_00160E30[16] DATA_SECTION(D_L15_00160E30) =
#include "data_inc/l15/D_L15_00160E30.inc"
    ;

char D_L15_00160E40[16] DATA_SECTION(D_L15_00160E40) =
#include "data_inc/l15/D_L15_00160E40.inc"
    ;

char D_L15_00160E50[16] DATA_SECTION(D_L15_00160E50) =
#include "data_inc/l15/D_L15_00160E50.inc"
    ;

char D_L15_00160E60[16] DATA_SECTION(D_L15_00160E60) =
#include "data_inc/l15/D_L15_00160E60.inc"
    ;

char D_L15_00160E70[16] DATA_SECTION(D_L15_00160E70) =
#include "data_inc/l15/D_L15_00160E70.inc"
    ;

char D_L15_00160E80[16] DATA_SECTION(D_L15_00160E80) =
#include "data_inc/l15/D_L15_00160E80.inc"
    ;

char D_L15_00160E90[16] DATA_SECTION(D_L15_00160E90) =
#include "data_inc/l15/D_L15_00160E90.inc"
    ;

char D_L15_00160EA0[16] DATA_SECTION(D_L15_00160EA0) =
#include "data_inc/l15/D_L15_00160EA0.inc"
    ;

char D_L15_00160EB0[16] DATA_SECTION(D_L15_00160EB0) =
#include "data_inc/l15/D_L15_00160EB0.inc"
    ;

char D_L15_00160EC0[8] DATA_SECTION(D_L15_00160EC0) =
#include "data_inc/l15/D_L15_00160EC0.inc"
    ;

char D_L15_00160EC8[] DATA_SECTION(D_L15_00160EC8) =
#include "data_inc/l15/D_L15_00160EC8.inc"
    ;

char D_L15_00160ED8[] DATA_SECTION(D_L15_00160ED8) =
#include "data_inc/l15/D_L15_00160ED8.inc"
    ;

char D_L15_00160EE0[16] DATA_SECTION(D_L15_00160EE0) =
#include "data_inc/l15/D_L15_00160EE0.inc"
    ;

char D_L15_00160EF0[8] DATA_SECTION(D_L15_00160EF0) =
#include "data_inc/l15/D_L15_00160EF0.inc"
    ;

char D_L15_00160EF8[8] DATA_SECTION(D_L15_00160EF8) =
#include "data_inc/l15/D_L15_00160EF8.inc"
    ;

char D_L15_00160F00[8] DATA_SECTION(D_L15_00160F00) =
#include "data_inc/l15/D_L15_00160F00.inc"
    ;

u32 D_L15_00160F08[] DATA_SECTION(D_L15_00160F08) = {
#include "data_inc/l15/D_L15_00160F08.inc"
};

char D_L15_00160F20[8] DATA_SECTION(D_L15_00160F20) =
#include "data_inc/l15/D_L15_00160F20.inc"
    ;

u32 D_L15_00160F28[] DATA_SECTION(D_L15_00160F28) = {
#include "data_inc/l15/D_L15_00160F28.inc"
};

u32 quartu_pool_draw_tiles[2] DATA_SECTION(D_L15_00161350) = {0};

int quartu_pool_draw_count[] DATA_SECTION(D_L15_00161358) = {
#include "data_inc/l15/D_L15_00161358.inc"
};

int sentrybot_alert_frame DATA_SECTION(D_L15_00161470) = {0};

float sentrybot_scale DATA_SECTION(D_L15_00161474) =
#include "data_inc/l15/D_L15_00161474.inc"
    ;

float sentrybot_knock_gravity DATA_SECTION(D_L15_00161478) =
#include "data_inc/l15/D_L15_00161478.inc"
    ;

float sentrybot_death_gravity DATA_SECTION(D_L15_0016147C) =
#include "data_inc/l15/D_L15_0016147C.inc"
    ;

float sentrybot_knock_rise_speed DATA_SECTION(D_L15_00161480) =
#include "data_inc/l15/D_L15_00161480.inc"
    ;

float sentrybot_knock_speed DATA_SECTION(D_L15_00161484) =
#include "data_inc/l15/D_L15_00161484.inc"
    ;

float sentrybot_knock_drag DATA_SECTION(D_L15_00161488) = 0;

float sentrybot_death_rise_speed DATA_SECTION(D_L15_0016148C) =
#include "data_inc/l15/D_L15_0016148C.inc"
    ;

float sentrybot_death_speed DATA_SECTION(D_L15_00161490) =
#include "data_inc/l15/D_L15_00161490.inc"
    ;

float sentrybot_death_drag DATA_SECTION(D_L15_00161494) =
#include "data_inc/l15/D_L15_00161494.inc"
    ;

float sentrybot_shot_speed DATA_SECTION(D_L15_00161498) =
#include "data_inc/l15/D_L15_00161498.inc"
    ;

int sentrybots_off DATA_SECTION(D_L15_0016149C) = {0};

short rocket_trail_start_color[] DATA_SECTION(D_L15_001614A0) = {
#include "data_inc/l15/D_L15_001614A0.inc"
};

float rocket_trail_end_color DATA_SECTION(D_L15_001614A4) =
#include "data_inc/l15/D_L15_001614A4.inc"
    ;

float rocket_trail_start_size DATA_SECTION(D_L15_001614A8) =
#include "data_inc/l15/D_L15_001614A8.inc"
    ;

float rocket_trail_end_size DATA_SECTION(D_L15_001614AC) =
#include "data_inc/l15/D_L15_001614AC.inc"
    ;

float rocket_trail_in_ticks_min DATA_SECTION(D_L15_001614B0) =
#include "data_inc/l15/D_L15_001614B0.inc"
    ;

float rocket_trail_in_ticks_max DATA_SECTION(D_L15_001614B4) =
#include "data_inc/l15/D_L15_001614B4.inc"
    ;

float rocket_trail_mid_ticks_min DATA_SECTION(D_L15_001614B8) =
#include "data_inc/l15/D_L15_001614B8.inc"
    ;

float rocket_trail_mid_ticks_max DATA_SECTION(D_L15_001614BC) =
#include "data_inc/l15/D_L15_001614BC.inc"
    ;

float rocket_trail_out_ticks_min DATA_SECTION(D_L15_001614C0) =
#include "data_inc/l15/D_L15_001614C0.inc"
    ;

float rocket_trail_out_ticks_max DATA_SECTION(D_L15_001614C4) =
#include "data_inc/l15/D_L15_001614C4.inc"
    ;

float rocket_trail_start_spread_speed DATA_SECTION(D_L15_001614C8) =
#include "data_inc/l15/D_L15_001614C8.inc"
    ;

float rocket_trail_end_spread_speed DATA_SECTION(D_L15_001614CC) =
#include "data_inc/l15/D_L15_001614CC.inc"
    ;

short rocket_trail_start_velocity_scale[2] DATA_SECTION(D_L15_001614D0) = {0};

float rocket_trail_end_velocity_scale[] DATA_SECTION(D_L15_001614D4) = {
#include "data_inc/l15/D_L15_001614D4.inc"
};

u32 rocket_trail_texture DATA_SECTION(D_L15_001614DC) =
#include "data_inc/l15/D_L15_001614DC.inc"
    ;

float rocket_glow_size DATA_SECTION(D_L15_001614E0) =
#include "data_inc/l15/D_L15_001614E0.inc"
    ;

int rocket_glow_time DATA_SECTION(D_L15_001614E4) = {
#include "data_inc/l15/D_L15_001614E4.inc"
};

char rocket_glow_alpha[4] DATA_SECTION(D_L15_001614E8) =
#include "data_inc/l15/D_L15_001614E8.inc"
    ;

u32 rocket_glow_red DATA_SECTION(D_L15_001614EC) =
#include "data_inc/l15/D_L15_001614EC.inc"
    ;

char rocket_glow_green[4] DATA_SECTION(D_L15_001614F0) =
#include "data_inc/l15/D_L15_001614F0.inc"
    ;

u32 rocket_glow_blue[] DATA_SECTION(D_L15_001614F4) = {
#include "data_inc/l15/D_L15_001614F4.inc"
};

float charged_blast_moby[] DATA_SECTION(D_L15_0016150C) = {
#include "data_inc/l15/D_L15_0016150C.inc"
};

float seeking_mine_speed DATA_SECTION(D_L15_00161534) =
#include "data_inc/l15/D_L15_00161534.inc"
    ;

int seeking_mine_spark_color DATA_SECTION(D_L15_00161538) = {
#include "data_inc/l15/D_L15_00161538.inc"
};

float seeking_mine_spark_size DATA_SECTION(D_L15_0016153C) =
#include "data_inc/l15/D_L15_0016153C.inc"
    ;

int seeking_mine_spark_time DATA_SECTION(D_L15_00161540) = {
#include "data_inc/l15/D_L15_00161540.inc"
};

u32 seeking_mine_spark_height[] DATA_SECTION(D_L15_00161544) = {
#include "data_inc/l15/D_L15_00161544.inc"
};

short force_field_blend_a[] DATA_SECTION(D_L15_00161558) = {
#include "data_inc/l15/D_L15_00161558.inc"
};

short force_field_blend_b[] DATA_SECTION(D_L15_00161560) = {
#include "data_inc/l15/D_L15_00161560.inc"
};

short force_field_blend_c[] DATA_SECTION(D_L15_00161568) = {
#include "data_inc/l15/D_L15_00161568.inc"
};

short force_field_blend_d[] DATA_SECTION(D_L15_00161570) = {
#include "data_inc/l15/D_L15_00161570.inc"
};

float vertical_gate_travel DATA_SECTION(D_L15_00161578) =
#include "data_inc/l15/D_L15_00161578.inc"
    ;

float swinging_door_open_angle DATA_SECTION(D_L15_0016157C) =
#include "data_inc/l15/D_L15_0016157C.inc"
    ;

u32 swinging_door_open_time[] DATA_SECTION(D_L15_00161580) = {
#include "data_inc/l15/D_L15_00161580.inc"
};

char spiderbot_spark_count[4] DATA_SECTION(D_L15_001615D8) =
#include "data_inc/l15/D_L15_001615D8.inc"
    ;

float spiderbot_spark_size DATA_SECTION(D_L15_001615DC) =
#include "data_inc/l15/D_L15_001615DC.inc"
    ;

float spiderbot_spark_time[] DATA_SECTION(D_L15_001615E0) = {
#include "data_inc/l15/D_L15_001615E0.inc"
};

u32 quartu_prop_piece_classes[] DATA_SECTION(D_L15_001615E8) = {
#include "data_inc/l15/D_L15_001615E8.inc"
};

u32 quartu_prop_debris_kinds[] DATA_SECTION(D_L15_001615F8) = {
#include "data_inc/l15/D_L15_001615F8.inc"
};

u32 quartu_square_prop_piece_classes[] DATA_SECTION(D_L15_00161638) = {
#include "data_inc/l15/D_L15_00161638.inc"
};

u32 quartu_square_prop_debris_kinds[] DATA_SECTION(D_L15_00161648) = {
#include "data_inc/l15/D_L15_00161648.inc"
};

float construction_arm_puff_color[] DATA_SECTION(D_L15_00161A6C) = {
#include "data_inc/l15/D_L15_00161A6C.inc"
};

char construction_arm_puff_life_min[4] DATA_SECTION(D_L15_00161A74) =
#include "data_inc/l15/D_L15_00161A74.inc"
    ;

char construction_arm_puff_life_max[4] DATA_SECTION(D_L15_00161A78) =
#include "data_inc/l15/D_L15_00161A78.inc"
    ;

float construction_arm_puff_speed DATA_SECTION(D_L15_00161A7C) =
#include "data_inc/l15/D_L15_00161A7C.inc"
    ;

float construction_arm_wait_min DATA_SECTION(D_L15_00161A80) =
#include "data_inc/l15/D_L15_00161A80.inc"
    ;

float construction_arm_wait_max[] DATA_SECTION(D_L15_00161A84) = {
#include "data_inc/l15/D_L15_00161A84.inc"
};

float helicopter_bob_period DATA_SECTION(D_L15_00161A8C) =
#include "data_inc/l15/D_L15_00161A8C.inc"
    ;

u32 helicopter_bob_amplitude[] DATA_SECTION(D_L15_00161A90) = {
#include "data_inc/l15/D_L15_00161A90.inc"
};

int sentrybot_alarm_effect_frame DATA_SECTION(D_L15_00161B3C) = {0};

int quartu_alarm_raised DATA_SECTION(D_L15_00161B40) = {0};

u32 quartu_alarm_intensity DATA_SECTION(D_L15_00161B44) = 0;

int quartu_alarm_on DATA_SECTION(D_L15_00161B48) = {0};

int sentrybot_alarm_voice DATA_SECTION(D_L15_00161B4C) = {
#include "data_inc/l15/D_L15_00161B4C.inc"
};

short sentrybot_alarm_voice_owner[2] DATA_SECTION(D_L15_00161B50) = {0};

char alarm_flash_color[3] DATA_SECTION(D_L15_00161B54) =
#include "data_inc/l15/D_L15_00161B54.inc"
    ;

u8 quartu_alarm_flash_color_alpha DATA_SECTION(D_L15_00161B57) =
#include "data_inc/l15/D_L15_00161B57.inc"
    ;

float alarm_flash_depth DATA_SECTION(D_L15_00161B58) =
#include "data_inc/l15/D_L15_00161B58.inc"
    ;

u32 alarm_flash_period[] DATA_SECTION(D_L15_00161B5C) = {
#include "data_inc/l15/D_L15_00161B5C.inc"
};

float ultramech_knockback_gravity_gp DATA_SECTION(D_L15_00161B88) =
#include "data_inc/l15/D_L15_00161B88.inc"
    ;

float ultramech_knockback_vertical_speed_gp DATA_SECTION(D_L15_00161B8C) =
#include "data_inc/l15/D_L15_00161B8C.inc"
    ;

float ultramech_knockback_horizontal_speed_gp[] DATA_SECTION(D_L15_00161B90) = {
#include "data_inc/l15/D_L15_00161B90.inc"
};

float ultramech_path_horizontal_speed_gp DATA_SECTION(D_L15_00161B9C) =
#include "data_inc/l15/D_L15_00161B9C.inc"
    ;

float ultramech_path_gravity_gp DATA_SECTION(D_L15_00161BA0) =
#include "data_inc/l15/D_L15_00161BA0.inc"
    ;

char l15_ultramech_projectile_duration_frames[4] DATA_SECTION(D_L15_00161BA4) =
#include "data_inc/l15/D_L15_00161BA4.inc"
    ;

float ultramech_projectile_speed_gp DATA_SECTION(D_L15_00161BA8) =
#include "data_inc/l15/D_L15_00161BA8.inc"
    ;

float ultramech_approach_target_range_gp DATA_SECTION(D_L15_00161BAC) =
#include "data_inc/l15/D_L15_00161BAC.inc"
    ;

float ultramech_melee_range_gp DATA_SECTION(D_L15_00161BB0) =
#include "data_inc/l15/D_L15_00161BB0.inc"
    ;

float ultramech_hit_check_scale DATA_SECTION(D_L15_00161BB4) =
#include "data_inc/l15/D_L15_00161BB4.inc"
    ;

float ultramech_scale DATA_SECTION(D_L15_00161BB8) =
#include "data_inc/l15/D_L15_00161BB8.inc"
    ;

float ultramech_firing_animation_speed_gp DATA_SECTION(D_L15_00161BBC) =
#include "data_inc/l15/D_L15_00161BBC.inc"
    ;

float ultramech_pieces_forward_speed DATA_SECTION(D_L15_00161BC0) =
#include "data_inc/l15/D_L15_00161BC0.inc"
    ;

u32 ultramech_pieces_rise_speed[] DATA_SECTION(D_L15_00161BC4) = {
#include "data_inc/l15/D_L15_00161BC4.inc"
};

float electric_water_on_duration_seconds DATA_SECTION(D_L15_00161C48) =
#include "data_inc/l15/D_L15_00161C48.inc"
    ;

float electric_water_off_duration_seconds DATA_SECTION(D_L15_00161C4C) = 0;

float electric_water_no_bolts_gp DATA_SECTION(D_L15_00161C50) = 0;

char electric_water_countdown_text_x[4] DATA_SECTION(D_L15_00161C54) =
#include "data_inc/l15/D_L15_00161C54.inc"
    ;

int electric_water_countdown_text_y DATA_SECTION(D_L15_00161C58) = {
#include "data_inc/l15/D_L15_00161C58.inc"
};

int electric_water_countdown_text_color_start DATA_SECTION(D_L15_00161C5C) = {
#include "data_inc/l15/D_L15_00161C5C.inc"
};

int electric_water_countdown_text_color_end DATA_SECTION(D_L15_00161C60) = {
#include "data_inc/l15/D_L15_00161C60.inc"
};

int electric_water_countdown_frame_top_offset DATA_SECTION(D_L15_00161C64) = {
#include "data_inc/l15/D_L15_00161C64.inc"
};

int electric_water_countdown_frame_bottom_offset DATA_SECTION(D_L15_00161C68) = {
#include "data_inc/l15/D_L15_00161C68.inc"
};

int electric_water_countdown_frame_left_x_offset DATA_SECTION(D_L15_00161C6C) = {
#include "data_inc/l15/D_L15_00161C6C.inc"
};

char electric_water_countdown_frame_right_x_offset[4] DATA_SECTION(D_L15_00161C70) =
#include "data_inc/l15/D_L15_00161C70.inc"
    ;

char electric_water_countdown_frame_color[4] DATA_SECTION(D_L15_00161C74) =
#include "data_inc/l15/D_L15_00161C74.inc"
    ;

int water_bolt_is_new DATA_SECTION(D_L15_00161C78) = {
#include "data_inc/l15/D_L15_00161C78.inc"
};

float water_bolt_start_length[] DATA_SECTION(D_L15_00161C7C) = {
#include "data_inc/l15/D_L15_00161C7C.inc"
};

float water_bolt_wave_phase_step DATA_SECTION(D_L15_00161C88) =
#include "data_inc/l15/D_L15_00161C88.inc"
    ;

float water_bolt_wave_height_start DATA_SECTION(D_L15_00161C8C) =
#include "data_inc/l15/D_L15_00161C8C.inc"
    ;

float water_bolt_wave_height_end DATA_SECTION(D_L15_00161C90) =
#include "data_inc/l15/D_L15_00161C90.inc"
    ;

float water_bolt_wave_phase DATA_SECTION(D_L15_00161C94) = 0;

float water_bolt_wave_phase_speed DATA_SECTION(D_L15_00161C98) =
#include "data_inc/l15/D_L15_00161C98.inc"
    ;

float water_bolt_twist_phase DATA_SECTION(D_L15_00161C9C) = 0;

float water_bolt_twist_phase_speed DATA_SECTION(D_L15_00161CA0) =
#include "data_inc/l15/D_L15_00161CA0.inc"
    ;

float water_bolt_twist_phase_step DATA_SECTION(D_L15_00161CA4) =
#include "data_inc/l15/D_L15_00161CA4.inc"
    ;

float water_bolt_twist_height DATA_SECTION(D_L15_00161CA8) =
#include "data_inc/l15/D_L15_00161CA8.inc"
    ;

float water_bolt_twist_width DATA_SECTION(D_L15_00161CAC) =
#include "data_inc/l15/D_L15_00161CAC.inc"
    ;

float water_bolt_swell_phase DATA_SECTION(D_L15_00161CB0) = 0;

float water_bolt_swell_phase_speed DATA_SECTION(D_L15_00161CB4) =
#include "data_inc/l15/D_L15_00161CB4.inc"
    ;

float water_bolt_swell_phase_step DATA_SECTION(D_L15_00161CB8) =
#include "data_inc/l15/D_L15_00161CB8.inc"
    ;

u32 water_bolt_outer_alpha[] DATA_SECTION(D_L15_00161CBC) = {
#include "data_inc/l15/D_L15_00161CBC.inc"
};

u32 water_bolt_inner_alpha[] DATA_SECTION(D_L15_00161CC4) = {
#include "data_inc/l15/D_L15_00161CC4.inc"
};

float water_bolt_wave_jitter_min DATA_SECTION(D_L15_00161CCC) = 0;

float water_bolt_wave_jitter_max DATA_SECTION(D_L15_00161CD0) =
#include "data_inc/l15/D_L15_00161CD0.inc"
    ;

float water_bolt_scroll DATA_SECTION(D_L15_00161CD4) = 0;

u32 water_bolt_scroll_speed[] DATA_SECTION(D_L15_00161CD8) = {
#include "data_inc/l15/D_L15_00161CD8.inc"
};

int water_bolt_color DATA_SECTION(D_L15_00161CE0) = {
#include "data_inc/l15/D_L15_00161CE0.inc"
};

float water_bolt_outer_half_width DATA_SECTION(D_L15_00161CE4) =
#include "data_inc/l15/D_L15_00161CE4.inc"
    ;

float water_bolt_inner_half_width DATA_SECTION(D_L15_00161CE8) =
#include "data_inc/l15/D_L15_00161CE8.inc"
    ;

int water_bolt_twist_outer_alpha DATA_SECTION(D_L15_00161CEC) = {
#include "data_inc/l15/D_L15_00161CEC.inc"
};

char water_bolt_twist_inner_alpha[4] DATA_SECTION(D_L15_00161CF0) =
#include "data_inc/l15/D_L15_00161CF0.inc"
    ;

float water_bolt_twist_outer_half_width DATA_SECTION(D_L15_00161CF4) =
#include "data_inc/l15/D_L15_00161CF4.inc"
    ;

u32 water_bolt_twist_inner_half_width[] DATA_SECTION(D_L15_00161CF8) = {
#include "data_inc/l15/D_L15_00161CF8.inc"
};

char water_bolt_start_ticks[4] DATA_SECTION(D_L15_00161D0C) =
#include "data_inc/l15/D_L15_00161D0C.inc"
    ;

float water_bolt_spark_speed[] DATA_SECTION(D_L15_00161D10) = {
#include "data_inc/l15/D_L15_00161D10.inc"
};

float water_bolt_wander_blend DATA_SECTION(D_L15_00161D18) =
#include "data_inc/l15/D_L15_00161D18.inc"
    ;

float water_bolt_inner_overlap DATA_SECTION(D_L15_00161D1C) =
#include "data_inc/l15/D_L15_00161D1C.inc"
    ;

u32 water_bolt_twist_inner_overlap[] DATA_SECTION(D_L15_00161D20) = {
#include "data_inc/l15/D_L15_00161D20.inc"
};

u32 water_bolt_glow_color[] DATA_SECTION(D_L15_00161D2C) = {
#include "data_inc/l15/D_L15_00161D2C.inc"
};

float water_bolt_glow_outer_size DATA_SECTION(D_L15_00161D34) =
#include "data_inc/l15/D_L15_00161D34.inc"
    ;

char water_bolt_glow_inner_size[8] DATA_SECTION(D_L15_00161D38) =
#include "data_inc/l15/D_L15_00161D38.inc"
    ;

u16 water_bolt_branch_timers[3] DATA_SECTION(D_L15_00161D40) = {0};

u16 D_L15_00161D46 DATA_SECTION(D_L15_00161D46) = 0;

u16 water_bolt_branch_alpha_0 DATA_SECTION(D_L15_00161D48) = 0;

u16 water_bolt_branch_alpha_1 DATA_SECTION(D_L15_00161D4A) = 0;

u16 water_bolt_branch_alpha_2 DATA_SECTION(D_L15_00161D4C) = 0;

u16 water_bolt_branch_alpha_3 DATA_SECTION(D_L15_00161D4E) = 0;

u16 water_bolt_branch_periods DATA_SECTION(D_L15_00161D50) = 0;

u16 water_bolt_branch_period_1 DATA_SECTION(D_L15_00161D52) = 0;

u16 water_bolt_branch_period_2 DATA_SECTION(D_L15_00161D54) = 0;

u16 water_bolt_branch_period_3 DATA_SECTION(D_L15_00161D56) = 0;

u16 water_bolt_branch_peak_ticks DATA_SECTION(D_L15_00161D58) = 0;

u16 water_bolt_branch_peak_ticks_1 DATA_SECTION(D_L15_00161D5A) = 0;

u16 water_bolt_branch_peak_ticks_2 DATA_SECTION(D_L15_00161D5C) = 0;

u16 water_bolt_branch_peak_ticks_3 DATA_SECTION(D_L15_00161D5E) = 0;

int water_bolt_start_frames DATA_SECTION(D_L15_00161D60) = {0};

u32 water_bolt_zero_at_start[] DATA_SECTION(D_L15_00161D64) = {
#include "data_inc/l15/D_L15_00161D64.inc"
};

u32 quartu_door_part_turn_speed[] DATA_SECTION(D_L15_00161F40) = {
#include "data_inc/l15/D_L15_00161F40.inc"
};

u32 poison_vessel_fall_accel[] DATA_SECTION(D_L15_0016203C) = {
#include "data_inc/l15/D_L15_0016203C.inc"
};

float bolt_grabber_scale_multiplier_gp DATA_SECTION(D_L15_001620F8) =
#include "data_inc/l15/D_L15_001620F8.inc"
    ;

float poison_vessel_spawn_interval DATA_SECTION(D_L15_001620FC) =
#include "data_inc/l15/D_L15_001620FC.inc"
    ;

short ripple_mesh_buffers_vertex_counts[] DATA_SECTION(D_L15_00162100) = {
#include "data_inc/l15/D_L15_00162100.inc"
};

short ripple_mesh_buffers_world_vertex_tables[] DATA_SECTION(D_L15_00162110) = {
#include "data_inc/l15/D_L15_00162110.inc"
};

short ripple_mesh_buffers_scrolled_uv_tables[] DATA_SECTION(D_L15_00162120) = {
#include "data_inc/l15/D_L15_00162120.inc"
};

short ripple_mesh_buffers_colour_tables[] DATA_SECTION(D_L15_00162130) = {
#include "data_inc/l15/D_L15_00162130.inc"
};

int ripple_mesh_buffers_template_vertex_tables[] DATA_SECTION(D_L15_00162140) = {
#include "data_inc/l15/D_L15_00162140.inc"
};

short ripple_mesh_buffers_template_uv_tables[] DATA_SECTION(D_L15_00162150) = {
#include "data_inc/l15/D_L15_00162150.inc"
};

int ripple_mesh_buffers_alpha_1_fix DATA_SECTION(D_L15_0016216C) = {
#include "data_inc/l15/D_L15_0016216C.inc"
};

char ripple_mesh_buffers_effect_texture_id[4] DATA_SECTION(D_L15_00162170) =
#include "data_inc/l15/D_L15_00162170.inc"
    ;

char ripple_mesh_buffers_vertex_alpha[4] DATA_SECTION(D_L15_00162174) =
#include "data_inc/l15/D_L15_00162174.inc"
    ;

float ripple_mesh_buffers_radial_wavelength_gp DATA_SECTION(D_L15_00162178) =
#include "data_inc/l15/D_L15_00162178.inc"
    ;

float ripple_mesh_buffers_wave_seconds_gp DATA_SECTION(D_L15_0016217C) =
#include "data_inc/l15/D_L15_0016217C.inc"
    ;

float quartu_ripple_wave_height DATA_SECTION(D_L15_00162180) =
#include "data_inc/l15/D_L15_00162180.inc"
    ;

float quartu_ripple_uv_scroll_rate DATA_SECTION(D_L15_00162184) =
#include "data_inc/l15/D_L15_00162184.inc"
    ;

u32 ripple_mesh_buffers_uv_scroll_factors[] DATA_SECTION(D_L15_00162188) = {
#include "data_inc/l15/D_L15_00162188.inc"
};

int ripple_mesh_vertex_counts[] DATA_SECTION(D_L15_001621A0) = {
#include "data_inc/l15/D_L15_001621A0.inc"
};

int ripple_mesh_world_vertex_tables[] DATA_SECTION(D_L15_001621C0) = {
#include "data_inc/l15/D_L15_001621C0.inc"
};

int ripple_mesh_scrolled_uv_tables[] DATA_SECTION(D_L15_001621C8) = {
#include "data_inc/l15/D_L15_001621C8.inc"
};

int ripple_mesh_colour_tables DATA_SECTION(D_L15_001621D0) = {
#include "data_inc/l15/D_L15_001621D0.inc"
};

int ripple_mesh_alpha_1_fix DATA_SECTION(D_L15_001621D4) = {
#include "data_inc/l15/D_L15_001621D4.inc"
};

char ripple_mesh_effect_texture_id[4] DATA_SECTION(D_L15_001621D8) =
#include "data_inc/l15/D_L15_001621D8.inc"
    ;

char ripple_mesh_vertex_alpha[4] DATA_SECTION(D_L15_001621DC) =
#include "data_inc/l15/D_L15_001621DC.inc"
    ;

float ripple_mesh_wavelength DATA_SECTION(D_L15_001621E0) =
#include "data_inc/l15/D_L15_001621E0.inc"
    ;

float ripple_mesh_wave_seconds_gp DATA_SECTION(D_L15_001621E4) =
#include "data_inc/l15/D_L15_001621E4.inc"
    ;

float ripple_mesh_height DATA_SECTION(D_L15_001621E8) =
#include "data_inc/l15/D_L15_001621E8.inc"
    ;

float ripple_mesh_uv_scroll_rate DATA_SECTION(D_L15_001621EC) =
#include "data_inc/l15/D_L15_001621EC.inc"
    ;

UvScrollFactors ripple_mesh_uv_scroll_factors DATA_SECTION(D_L15_001621F0) = {
#include "data_inc/l15/D_L15_001621F0.inc"
};

int quartu_cutscene_msg_x DATA_SECTION(D_L15_00162200) = {
#include "data_inc/l15/D_L15_00162200.inc"
};

int quartu_cutscene_msg_y DATA_SECTION(D_L15_00162204) = {
#include "data_inc/l15/D_L15_00162204.inc"
};

float quartu_cutscene_msg_color DATA_SECTION(D_L15_00162208) =
#include "data_inc/l15/D_L15_00162208.inc"
    ;

float quartu_cutscene_msg_shadow_color DATA_SECTION(D_L15_0016220C) =
#include "data_inc/l15/D_L15_0016220C.inc"
    ;

char quartu_cutscene_msg_format[8] DATA_SECTION(D_L15_00162210) =
#include "data_inc/l15/D_L15_00162210.inc"
    ;

float quartu_bubble_rise_speed DATA_SECTION(D_L15_00162218) =
#include "data_inc/l15/D_L15_00162218.inc"
    ;

int l15_bubble_emission_random_range DATA_SECTION(D_L15_0016221C) = {
#include "data_inc/l15/D_L15_0016221C.inc"
};

u32 quartu_codebot_scale_factor[] DATA_SECTION(D_L15_00162220) = {
#include "data_inc/l15/D_L15_00162220.inc"
};

int scaled_ripple_vertex_counts[] DATA_SECTION(D_L15_00162230) = {
#include "data_inc/l15/D_L15_00162230.inc"
};

int scaled_ripple_world_vertex_tables[] DATA_SECTION(D_L15_00162250) = {
#include "data_inc/l15/D_L15_00162250.inc"
};

int scaled_ripple_scrolled_uv_tables[] DATA_SECTION(D_L15_00162258) = {
#include "data_inc/l15/D_L15_00162258.inc"
};

int scaled_ripple_colour_tables DATA_SECTION(D_L15_00162260) = {
#include "data_inc/l15/D_L15_00162260.inc"
};

int scaled_ripple_alpha_1_fix DATA_SECTION(D_L15_00162264) = {
#include "data_inc/l15/D_L15_00162264.inc"
};

char scaled_ripple_effect_texture_id[4] DATA_SECTION(D_L15_00162268) =
#include "data_inc/l15/D_L15_00162268.inc"
    ;

char scaled_ripple_vertex_alpha[4] DATA_SECTION(D_L15_0016226C) =
#include "data_inc/l15/D_L15_0016226C.inc"
    ;

float quartu_ripple_mesh_wavelength DATA_SECTION(D_L15_00162270) =
#include "data_inc/l15/D_L15_00162270.inc"
    ;

float scaled_ripple_wave_seconds_gp DATA_SECTION(D_L15_00162274) =
#include "data_inc/l15/D_L15_00162274.inc"
    ;

float quartu_ripple_mesh_wave_height DATA_SECTION(D_L15_00162278) =
#include "data_inc/l15/D_L15_00162278.inc"
    ;

float quartu_ripple_mesh_uv_scroll_rate DATA_SECTION(D_L15_0016227C) =
#include "data_inc/l15/D_L15_0016227C.inc"
    ;

float quartu_ripple_vertex_scale[] DATA_SECTION(D_L15_00162280) = {
#include "data_inc/l15/D_L15_00162280.inc"
};

float l15_scaled_ripple_uv_scroll_factors[] DATA_SECTION(D_L15_00162288) = {
#include "data_inc/l15/D_L15_00162288.inc"
};

int ripple_88_vertex_counts[] DATA_SECTION(D_L15_001622A0) = {
#include "data_inc/l15/D_L15_001622A0.inc"
};

int ripple_88_world_vertex_tables[] DATA_SECTION(D_L15_001622C0) = {
#include "data_inc/l15/D_L15_001622C0.inc"
};

int ripple_88_scrolled_uv_tables[] DATA_SECTION(D_L15_001622C8) = {
#include "data_inc/l15/D_L15_001622C8.inc"
};

int ripple_88_colour_tables DATA_SECTION(D_L15_001622D0) = {
#include "data_inc/l15/D_L15_001622D0.inc"
};

int ripple_88_alpha_1_fix DATA_SECTION(D_L15_001622D4) = {
#include "data_inc/l15/D_L15_001622D4.inc"
};

char ripple_88_effect_texture_id[4] DATA_SECTION(D_L15_001622D8) =
#include "data_inc/l15/D_L15_001622D8.inc"
    ;

char ripple_88_vertex_alpha[4] DATA_SECTION(D_L15_001622DC) =
#include "data_inc/l15/D_L15_001622DC.inc"
    ;

float quartu_ripple88_wavelength DATA_SECTION(D_L15_001622E0) =
#include "data_inc/l15/D_L15_001622E0.inc"
    ;

float ripple_88_wave_seconds_gp DATA_SECTION(D_L15_001622E4) =
#include "data_inc/l15/D_L15_001622E4.inc"
    ;

float quartu_ripple88_wave_height DATA_SECTION(D_L15_001622E8) =
#include "data_inc/l15/D_L15_001622E8.inc"
    ;

float quartu_ripple88_uv_scroll_rate DATA_SECTION(D_L15_001622EC) =
#include "data_inc/l15/D_L15_001622EC.inc"
    ;

float quartu_ripple88_vertex_scale[] DATA_SECTION(D_L15_001622F0) = {
#include "data_inc/l15/D_L15_001622F0.inc"
};

u32 l15_ripple_88_uv_scroll_factors[] DATA_SECTION(D_L15_001622F8) = {
#include "data_inc/l15/D_L15_001622F8.inc"
};
