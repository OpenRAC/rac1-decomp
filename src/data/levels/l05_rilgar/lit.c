/* Level 05 (Rilgar), its data records
   lit: 0x0015F000 to 0x00162284
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/menu.h"
#include "structs/water_pool.h"

u32 D_L05_0015F000[] DATA_SECTION(D_L05_0015F000) = {
#include "data_inc/l05/D_L05_0015F000.inc"
};

u32 rilgar_camera_descriptors[] DATA_SECTION(D_L05_0015F050) = {
#include "data_inc/l05/D_L05_0015F050.inc"
};

char D_L05_0015F3C8[] DATA_SECTION(D_L05_0015F3C8) =
#include "data_inc/l05/D_L05_0015F3C8.inc"
    ;

char D_L05_0015F3D0[] DATA_SECTION(D_L05_0015F3D0) =
#include "data_inc/l05/D_L05_0015F3D0.inc"
    ;

char D_L05_0015F3D8[] DATA_SECTION(D_L05_0015F3D8) =
#include "data_inc/l05/D_L05_0015F3D8.inc"
    ;

char D_L05_0015F3E0[] DATA_SECTION(D_L05_0015F3E0) =
#include "data_inc/l05/D_L05_0015F3E0.inc"
    ;

u32 D_L05_0015F3E8[] DATA_SECTION(D_L05_0015F3E8) = {
#include "data_inc/l05/D_L05_0015F3E8.inc"
};

float rilgar_fade_level[18] DATA_SECTION(D_L05_0015F4FC) = {0};

u8 rilgar_fog_color_red DATA_SECTION(D_L05_0015F544) = 0;

u8 rilgar_fog_color_green DATA_SECTION(D_L05_0015F545) = 0;

u16 rilgar_fog_color_blue DATA_SECTION(D_L05_0015F546) = 0;

float rilgar_fog_near_distance DATA_SECTION(D_L05_0015F548) = 0;

float rilgar_fog_far_distance DATA_SECTION(D_L05_0015F54C) = 0;

float rilgar_fog_near_intensity DATA_SECTION(D_L05_0015F550) = 0;

u32 rilgar_fog_far_intensity[] DATA_SECTION(D_L05_0015F554) = {
#include "data_inc/l05/D_L05_0015F554.inc"
};

u32 rilgar_zero_vec[5] DATA_SECTION(D_L05_0015F660) = {0};

float rilgar_help_message_owner[] DATA_SECTION(D_L05_0015F674) = {
#include "data_inc/l05/D_L05_0015F674.inc"
};

int rilgar_game_mode[2] DATA_SECTION(D_L05_0015F6A8) = {0};

u32 rilgar_frame_count[26] DATA_SECTION(D_L05_0015F6B0) = {0};

u32 rilgar_death_height[] DATA_SECTION(D_L05_0015F718) = {
#include "data_inc/l05/D_L05_0015F718.inc"
};

int rilgar_hero_hover_start_tap_timer DATA_SECTION(D_L05_0015F754) = {0};

int rilgar_hero_hover_end_tap_timer DATA_SECTION(D_L05_0015F758) = {0};

float rilgar_screen_fade_step DATA_SECTION(D_L05_0015F75C) =
#include "data_inc/l05/D_L05_0015F75C.inc"
    ;

int rilgar_screen_fade_active DATA_SECTION(D_L05_0015F760) = {0};

int rilgar_screen_fade_phase DATA_SECTION(D_L05_0015F764) = {0};

int rilgar_look_stat_timer DATA_SECTION(D_L05_0015F768) = {0};

u32 rilgar_look_stat_count[] DATA_SECTION(D_L05_0015F76C) = {
#include "data_inc/l05/D_L05_0015F76C.inc"
};

short hoverboard_trick_min_frames[] DATA_SECTION(D_L05_0015F778) = {
#include "data_inc/l05/D_L05_0015F778.inc"
};

int hoverboard_race_finished[] DATA_SECTION(D_L05_0015F788) = {
#include "data_inc/l05/D_L05_0015F788.inc"
};

short rilgar_hero_run_step_start_frames[] DATA_SECTION(D_L05_0015F7C8) = {
#include "data_inc/l05/D_L05_0015F7C8.inc"
};

u32 rilgar_hero_run_step_start_frames_1[] DATA_SECTION(D_L05_0015F7CC) = {
#include "data_inc/l05/D_L05_0015F7CC.inc"
};

short rilgar_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L05_0015F7D8) = {
#include "data_inc/l05/D_L05_0015F7D8.inc"
};

u32 rilgar_fmt_race_score_width[] DATA_SECTION(D_L05_0015F868) = {
#include "data_inc/l05/D_L05_0015F868.inc"
};

u32 rilgar_fmt_number[] DATA_SECTION(D_L05_0015F940) = {
#include "data_inc/l05/D_L05_0015F940.inc"
};

u32 trick_combo_flash_ticks[] DATA_SECTION(D_L05_0015F95C) = {
#include "data_inc/l05/D_L05_0015F95C.inc"
};

int trick_combo_flash_color_from DATA_SECTION(D_L05_0015F974) = {
#include "data_inc/l05/D_L05_0015F974.inc"
};

int trick_combo_flash_color_to[] DATA_SECTION(D_L05_0015F978) = {
#include "data_inc/l05/D_L05_0015F978.inc"
};

char trick_combo_text_color[4] DATA_SECTION(D_L05_0015F980) =
#include "data_inc/l05/D_L05_0015F980.inc"
    ;

int trick_combo_banner_x DATA_SECTION(D_L05_0015F984) = {
#include "data_inc/l05/D_L05_0015F984.inc"
};

char trick_combo_banner_y[4] DATA_SECTION(D_L05_0015F988) =
#include "data_inc/l05/D_L05_0015F988.inc"
    ;

int trick_combo_banner_color_from DATA_SECTION(D_L05_0015F98C) = {
#include "data_inc/l05/D_L05_0015F98C.inc"
};

int trick_combo_banner_color_to DATA_SECTION(D_L05_0015F990) = {
#include "data_inc/l05/D_L05_0015F990.inc"
};

int trick_combo_spin_text_x DATA_SECTION(D_L05_0015F994) = {
#include "data_inc/l05/D_L05_0015F994.inc"
};

int trick_combo_spin_text_y DATA_SECTION(D_L05_0015F998) = {
#include "data_inc/l05/D_L05_0015F998.inc"
};

int trick_combo_count_text_x DATA_SECTION(D_L05_0015F99C) = {
#include "data_inc/l05/D_L05_0015F99C.inc"
};

char trick_combo_count_text_y[4] DATA_SECTION(D_L05_0015F9A0) =
#include "data_inc/l05/D_L05_0015F9A0.inc"
    ;

char trick_combo_result_x[4] DATA_SECTION(D_L05_0015F9A4) =
#include "data_inc/l05/D_L05_0015F9A4.inc"
    ;

char trick_combo_result_y[8] DATA_SECTION(D_L05_0015F9A8) =
#include "data_inc/l05/D_L05_0015F9A8.inc"
    ;

char rilgar_fmt_count_and_word[8] DATA_SECTION(D_L05_0015F9B0) =
#include "data_inc/l05/D_L05_0015F9B0.inc"
    ;

char rilgar_fmt_string[8] DATA_SECTION(D_L05_0015F9B8) =
#include "data_inc/l05/D_L05_0015F9B8.inc"
    ;

u32 rilgar_fmt_single_trick_line[] DATA_SECTION(D_L05_0015F9C0) = {
#include "data_inc/l05/D_L05_0015F9C0.inc"
};

int rilgar_hud_release_count DATA_SECTION(D_L05_0015FA50) = {0};

int rilgar_hud_hold_active DATA_SECTION(D_L05_0015FA54) = {0};

int trick_hud_item DATA_SECTION(D_L05_0015FA58) = {
#include "data_inc/l05/D_L05_0015FA58.inc"
};

u32 rilgar_progress_frame_x DATA_SECTION(D_L05_0015FA5C) = 0;

short rilgar_progress_frame_bottom[] DATA_SECTION(D_L05_0015FA60) = {
#include "data_inc/l05/D_L05_0015FA60.inc"
};

u32 rilgar_progress_frame_width DATA_SECTION(D_L05_0015FA64) =
#include "data_inc/l05/D_L05_0015FA64.inc"
    ;

char rilgar_progress_frame_height[4] DATA_SECTION(D_L05_0015FA68) =
#include "data_inc/l05/D_L05_0015FA68.inc"
    ;

char rilgar_progress_frame_alpha[4] DATA_SECTION(D_L05_0015FA6C) =
#include "data_inc/l05/D_L05_0015FA6C.inc"
    ;

short rilgar_progress_label_color[] DATA_SECTION(D_L05_0015FA70) = {
#include "data_inc/l05/D_L05_0015FA70.inc"
};

u32 rilgar_progress_value_color DATA_SECTION(D_L05_0015FA74) =
#include "data_inc/l05/D_L05_0015FA74.inc"
    ;

short rilgar_progress_label_x[] DATA_SECTION(D_L05_0015FA78) = {
#include "data_inc/l05/D_L05_0015FA78.inc"
};

u32 rilgar_progress_text_bottom[] DATA_SECTION(D_L05_0015FA7C) = {
#include "data_inc/l05/D_L05_0015FA7C.inc"
};

short rilgar_progress_rank_right_x[] DATA_SECTION(D_L05_0015FA88) = {
#include "data_inc/l05/D_L05_0015FA88.inc"
};

char race_place_with_rockets_x[4] DATA_SECTION(D_L05_0015FA98) =
#include "data_inc/l05/D_L05_0015FA98.inc"
    ;

char race_place_with_rockets_y[4] DATA_SECTION(D_L05_0015FA9C) =
#include "data_inc/l05/D_L05_0015FA9C.inc"
    ;

short rilgar_counter_frame_width[] DATA_SECTION(D_L05_0015FAA0) = {
#include "data_inc/l05/D_L05_0015FAA0.inc"
};

char rilgar_fmt_label[8] DATA_SECTION(D_L05_0015FAB0) =
#include "data_inc/l05/D_L05_0015FAB0.inc"
    ;

char rilgar_fmt_progress_number[8] DATA_SECTION(D_L05_0015FAB8) =
#include "data_inc/l05/D_L05_0015FAB8.inc"
    ;

u32 rilgar_fmt_rank_label[] DATA_SECTION(D_L05_0015FAC0) = {
#include "data_inc/l05/D_L05_0015FAC0.inc"
};

int rilgar_race_timer_frame_x DATA_SECTION(D_L05_0015FACC) = {
#include "data_inc/l05/D_L05_0015FACC.inc"
};

char rilgar_race_timer_frame_bottom[4] DATA_SECTION(D_L05_0015FAD0) =
#include "data_inc/l05/D_L05_0015FAD0.inc"
    ;

char rilgar_race_timer_frame_width[4] DATA_SECTION(D_L05_0015FAD4) =
#include "data_inc/l05/D_L05_0015FAD4.inc"
    ;

char rilgar_race_timer_frame_height[4] DATA_SECTION(D_L05_0015FAD8) =
#include "data_inc/l05/D_L05_0015FAD8.inc"
    ;

char rilgar_race_timer_frame_alpha[4] DATA_SECTION(D_L05_0015FADC) =
#include "data_inc/l05/D_L05_0015FADC.inc"
    ;

int rilgar_race_timer_label_color DATA_SECTION(D_L05_0015FAE0) = {
#include "data_inc/l05/D_L05_0015FAE0.inc"
};

int rilgar_race_timer_value_color DATA_SECTION(D_L05_0015FAE4) = {
#include "data_inc/l05/D_L05_0015FAE4.inc"
};

int rilgar_race_timer_center_x DATA_SECTION(D_L05_0015FAE8) = {
#include "data_inc/l05/D_L05_0015FAE8.inc"
};

u32 rilgar_race_timer_score_bottom[] DATA_SECTION(D_L05_0015FAEC) = {
#include "data_inc/l05/D_L05_0015FAEC.inc"
};

u32 rilgar_race_timer_time_bottom[] DATA_SECTION(D_L05_0015FAFC) = {
#include "data_inc/l05/D_L05_0015FAFC.inc"
};

char rilgar_fmt_race_score_value[8] DATA_SECTION(D_L05_0015FB08) =
#include "data_inc/l05/D_L05_0015FB08.inc"
    ;

char rilgar_fmt_race_time_width[16] DATA_SECTION(D_L05_0015FB10) =
#include "data_inc/l05/D_L05_0015FB10.inc"
    ;

char rilgar_fmt_race_time_label[8] DATA_SECTION(D_L05_0015FB20) =
#include "data_inc/l05/D_L05_0015FB20.inc"
    ;

char rilgar_fmt_race_time_value[100] DATA_SECTION(D_L05_0015FB28) =
#include "data_inc/l05/D_L05_0015FB28.inc"
    ;

int trick_combo_spins DATA_SECTION(D_L05_0015FB8C) = {0};

int trick_combo_trick_count[2] DATA_SECTION(D_L05_0015FB90) = {0};

int trick_combo_trick_flags DATA_SECTION(D_L05_0015FB98) = {0};

int trick_combo_trick_flag1 DATA_SECTION(D_L05_0015FB9C) = {0};

int trick_combo_trick_flag2 DATA_SECTION(D_L05_0015FBA0) = {0};

int trick_combo_trick_flag3 DATA_SECTION(D_L05_0015FBA4) = {0};

int trick_combo_recent DATA_SECTION(D_L05_0015FBA8) = {0};

int trick_combo_recent1 DATA_SECTION(D_L05_0015FBAC) = {0};

int trick_combo_recent2 DATA_SECTION(D_L05_0015FBB0) = {0};

s32 trick_combo_recent3 DATA_SECTION(D_L05_0015FBB4) = {0};

int trick_combo_score[] DATA_SECTION(D_L05_0015FBB8) = {
#include "data_inc/l05/D_L05_0015FBB8.inc"
};

u32 rilgar_mission_state_at_load[] DATA_SECTION(D_L05_0015FD48) = {
#include "data_inc/l05/D_L05_0015FD48.inc"
};

char D_L05_0015FD88[16] DATA_SECTION(D_L05_0015FD88) =
#include "data_inc/l05/D_L05_0015FD88.inc"
    ;

char D_L05_0015FD98[16] DATA_SECTION(D_L05_0015FD98) =
#include "data_inc/l05/D_L05_0015FD98.inc"
    ;

char D_L05_0015FDA8[16] DATA_SECTION(D_L05_0015FDA8) =
#include "data_inc/l05/D_L05_0015FDA8.inc"
    ;

char D_L05_0015FDB8[16] DATA_SECTION(D_L05_0015FDB8) =
#include "data_inc/l05/D_L05_0015FDB8.inc"
    ;

char D_L05_0015FDC8[16] DATA_SECTION(D_L05_0015FDC8) =
#include "data_inc/l05/D_L05_0015FDC8.inc"
    ;

char D_L05_0015FDD8[16] DATA_SECTION(D_L05_0015FDD8) =
#include "data_inc/l05/D_L05_0015FDD8.inc"
    ;

char D_L05_0015FDE8[16] DATA_SECTION(D_L05_0015FDE8) =
#include "data_inc/l05/D_L05_0015FDE8.inc"
    ;

char D_L05_0015FDF8[16] DATA_SECTION(D_L05_0015FDF8) =
#include "data_inc/l05/D_L05_0015FDF8.inc"
    ;

char D_L05_0015FE08[16] DATA_SECTION(D_L05_0015FE08) =
#include "data_inc/l05/D_L05_0015FE08.inc"
    ;

char D_L05_0015FE18[16] DATA_SECTION(D_L05_0015FE18) =
#include "data_inc/l05/D_L05_0015FE18.inc"
    ;

char D_L05_0015FE28[16] DATA_SECTION(D_L05_0015FE28) =
#include "data_inc/l05/D_L05_0015FE28.inc"
    ;

char D_L05_0015FE38[16] DATA_SECTION(D_L05_0015FE38) =
#include "data_inc/l05/D_L05_0015FE38.inc"
    ;

char D_L05_0015FE48[16] DATA_SECTION(D_L05_0015FE48) =
#include "data_inc/l05/D_L05_0015FE48.inc"
    ;

char D_L05_0015FE58[16] DATA_SECTION(D_L05_0015FE58) =
#include "data_inc/l05/D_L05_0015FE58.inc"
    ;

char D_L05_0015FE68[16] DATA_SECTION(D_L05_0015FE68) =
#include "data_inc/l05/D_L05_0015FE68.inc"
    ;

char D_L05_0015FE78[16] DATA_SECTION(D_L05_0015FE78) =
#include "data_inc/l05/D_L05_0015FE78.inc"
    ;

char D_L05_0015FE88[16] DATA_SECTION(D_L05_0015FE88) =
#include "data_inc/l05/D_L05_0015FE88.inc"
    ;

char D_L05_0015FE98[16] DATA_SECTION(D_L05_0015FE98) =
#include "data_inc/l05/D_L05_0015FE98.inc"
    ;

u32 D_L05_0015FEA8[] DATA_SECTION(D_L05_0015FEA8) = {
#include "data_inc/l05/D_L05_0015FEA8.inc"
};

char D_L05_0015FF10[] DATA_SECTION(D_L05_0015FF10) =
#include "data_inc/l05/D_L05_0015FF10.inc"
    ;

char D_L05_0015FF18[16] DATA_SECTION(D_L05_0015FF18) =
#include "data_inc/l05/D_L05_0015FF18.inc"
    ;

char D_L05_0015FF28[16] DATA_SECTION(D_L05_0015FF28) =
#include "data_inc/l05/D_L05_0015FF28.inc"
    ;

char D_L05_0015FF38[16] DATA_SECTION(D_L05_0015FF38) =
#include "data_inc/l05/D_L05_0015FF38.inc"
    ;

char D_L05_0015FF48[16] DATA_SECTION(D_L05_0015FF48) =
#include "data_inc/l05/D_L05_0015FF48.inc"
    ;

char D_L05_0015FF58[16] DATA_SECTION(D_L05_0015FF58) =
#include "data_inc/l05/D_L05_0015FF58.inc"
    ;

char D_L05_0015FF68[16] DATA_SECTION(D_L05_0015FF68) =
#include "data_inc/l05/D_L05_0015FF68.inc"
    ;

char D_L05_0015FF78[16] DATA_SECTION(D_L05_0015FF78) =
#include "data_inc/l05/D_L05_0015FF78.inc"
    ;

char D_L05_0015FF88[16] DATA_SECTION(D_L05_0015FF88) =
#include "data_inc/l05/D_L05_0015FF88.inc"
    ;

char D_L05_0015FF98[16] DATA_SECTION(D_L05_0015FF98) =
#include "data_inc/l05/D_L05_0015FF98.inc"
    ;

char D_L05_0015FFA8[16] DATA_SECTION(D_L05_0015FFA8) =
#include "data_inc/l05/D_L05_0015FFA8.inc"
    ;

char D_L05_0015FFB8[16] DATA_SECTION(D_L05_0015FFB8) =
#include "data_inc/l05/D_L05_0015FFB8.inc"
    ;

char D_L05_0015FFC8[16] DATA_SECTION(D_L05_0015FFC8) =
#include "data_inc/l05/D_L05_0015FFC8.inc"
    ;

u32 D_L05_0015FFD8[] DATA_SECTION(D_L05_0015FFD8) = {
#include "data_inc/l05/D_L05_0015FFD8.inc"
};

u8 D_L05_00160000[] DATA_SECTION(D_L05_00160000) = {
#include "data_inc/l05/D_L05_00160000.inc"
};

u8 D_L05_00160005[] DATA_SECTION(D_L05_00160005) = {
#include "data_inc/l05/D_L05_00160005.inc"
};

char D_L05_00160012[4] DATA_SECTION(D_L05_00160012) =
#include "data_inc/l05/D_L05_00160012.inc"
    ;

u16 D_L05_00160016 DATA_SECTION(D_L05_00160016) = 0;

u8 D_L05_00160018[] DATA_SECTION(D_L05_00160018) = {
#include "data_inc/l05/D_L05_00160018.inc"
};

u8 D_L05_00160031[] DATA_SECTION(D_L05_00160031) = {
#include "data_inc/l05/D_L05_00160031.inc"
};

u32 D_L05_00160040[] DATA_SECTION(D_L05_00160040) = {
#include "data_inc/l05/D_L05_00160040.inc"
};

u32 rilgar_mobys[21] DATA_SECTION(D_L05_00160098) = {0};

u32 D_L05_001600EC[] DATA_SECTION(D_L05_001600EC) = {
#include "data_inc/l05/D_L05_001600EC.inc"
};

u32 rilgar_cuboids[] DATA_SECTION(D_L05_001601AC) = {
#include "data_inc/l05/D_L05_001601AC.inc"
};

char D_L05_001601F8[8] DATA_SECTION(D_L05_001601F8) =
#include "data_inc/l05/D_L05_001601F8.inc"
    ;

u32 D_L05_00160200[] DATA_SECTION(D_L05_00160200) = {
#include "data_inc/l05/D_L05_00160200.inc"
};

int D_L05_00160368[2] DATA_SECTION(D_L05_00160368) = {0};

MenuTextItem D_L05_00160370 DATA_SECTION(D_L05_00160370) = {0};
DATA_ALIGNMENT(D_L05_00160370, u32);

u32 D_L05_00160380[] DATA_SECTION(D_L05_00160380) = {
#include "data_inc/l05/D_L05_00160380.inc"
};

u32 D_L05_001604CC[] DATA_SECTION(D_L05_001604CC) = {
#include "data_inc/l05/D_L05_001604CC.inc"
};

char D_L05_00160750[16] DATA_SECTION(D_L05_00160750) =
#include "data_inc/l05/D_L05_00160750.inc"
    ;

char D_L05_00160760[16] DATA_SECTION(D_L05_00160760) =
#include "data_inc/l05/D_L05_00160760.inc"
    ;

char D_L05_00160770[16] DATA_SECTION(D_L05_00160770) =
#include "data_inc/l05/D_L05_00160770.inc"
    ;

char D_L05_00160780[16] DATA_SECTION(D_L05_00160780) =
#include "data_inc/l05/D_L05_00160780.inc"
    ;

char D_L05_00160790[] DATA_SECTION(D_L05_00160790) =
#include "data_inc/l05/D_L05_00160790.inc"
    ;

char D_L05_001607A0[16] DATA_SECTION(D_L05_001607A0) =
#include "data_inc/l05/D_L05_001607A0.inc"
    ;

char D_L05_001607B0[16] DATA_SECTION(D_L05_001607B0) =
#include "data_inc/l05/D_L05_001607B0.inc"
    ;

char D_L05_001607C0[16] DATA_SECTION(D_L05_001607C0) =
#include "data_inc/l05/D_L05_001607C0.inc"
    ;

char D_L05_001607D0[16] DATA_SECTION(D_L05_001607D0) =
#include "data_inc/l05/D_L05_001607D0.inc"
    ;

u32 D_L05_001607E0[] DATA_SECTION(D_L05_001607E0) = {
#include "data_inc/l05/D_L05_001607E0.inc"
};

char D_L05_00160CC8[8] DATA_SECTION(D_L05_00160CC8) =
#include "data_inc/l05/D_L05_00160CC8.inc"
    ;

u32 D_L05_00160CD0[] DATA_SECTION(D_L05_00160CD0) = {
#include "data_inc/l05/D_L05_00160CD0.inc"
};

char D_L05_00160CE0[8] DATA_SECTION(D_L05_00160CE0) =
#include "data_inc/l05/D_L05_00160CE0.inc"
    ;

char D_L05_00160CE8[8] DATA_SECTION(D_L05_00160CE8) =
#include "data_inc/l05/D_L05_00160CE8.inc"
    ;

char D_L05_00160CF0[] DATA_SECTION(D_L05_00160CF0) =
#include "data_inc/l05/D_L05_00160CF0.inc"
    ;

u32 D_L05_00160CF8[] DATA_SECTION(D_L05_00160CF8) = {
#include "data_inc/l05/D_L05_00160CF8.inc"
};

char D_L05_00160D10[8] DATA_SECTION(D_L05_00160D10) =
#include "data_inc/l05/D_L05_00160D10.inc"
    ;

char D_L05_00160D18[8] DATA_SECTION(D_L05_00160D18) =
#include "data_inc/l05/D_L05_00160D18.inc"
    ;

char D_L05_00160D20[8] DATA_SECTION(D_L05_00160D20) =
#include "data_inc/l05/D_L05_00160D20.inc"
    ;

char D_L05_00160D28[8] DATA_SECTION(D_L05_00160D28) =
#include "data_inc/l05/D_L05_00160D28.inc"
    ;

char D_L05_00160D30[8] DATA_SECTION(D_L05_00160D30) =
#include "data_inc/l05/D_L05_00160D30.inc"
    ;

char D_L05_00160D38[8] DATA_SECTION(D_L05_00160D38) =
#include "data_inc/l05/D_L05_00160D38.inc"
    ;

char D_L05_00160D40[] DATA_SECTION(D_L05_00160D40) =
#include "data_inc/l05/D_L05_00160D40.inc"
    ;

u32 D_L05_00160D48[] DATA_SECTION(D_L05_00160D48) = {
#include "data_inc/l05/D_L05_00160D48.inc"
};

u32 D_L05_00160D60[] DATA_SECTION(D_L05_00160D60) = {
#include "data_inc/l05/D_L05_00160D60.inc"
};

char D_L05_00160D70[8] DATA_SECTION(D_L05_00160D70) =
#include "data_inc/l05/D_L05_00160D70.inc"
    ;

u32 D_L05_00160D78[] DATA_SECTION(D_L05_00160D78) = {
#include "data_inc/l05/D_L05_00160D78.inc"
};

char D_L05_00160D90[8] DATA_SECTION(D_L05_00160D90) =
#include "data_inc/l05/D_L05_00160D90.inc"
    ;

u32 D_L05_00160D98[] DATA_SECTION(D_L05_00160D98) = {
#include "data_inc/l05/D_L05_00160D98.inc"
};

u32 D_L05_00160DA8[] DATA_SECTION(D_L05_00160DA8) = {
#include "data_inc/l05/D_L05_00160DA8.inc"
};

char D_L05_00160DB8[8] DATA_SECTION(D_L05_00160DB8) =
#include "data_inc/l05/D_L05_00160DB8.inc"
    ;

u32 D_L05_00160DC0[] DATA_SECTION(D_L05_00160DC0) = {
#include "data_inc/l05/D_L05_00160DC0.inc"
};

u32 D_L05_00160DD8[2] DATA_SECTION(D_L05_00160DD8) = {0};

char D_L05_00160DE0[8] DATA_SECTION(D_L05_00160DE0) =
#include "data_inc/l05/D_L05_00160DE0.inc"
    ;

u32 D_L05_00160DE8[] DATA_SECTION(D_L05_00160DE8) = {
#include "data_inc/l05/D_L05_00160DE8.inc"
};

char D_L05_00160E00[16] DATA_SECTION(D_L05_00160E00) =
#include "data_inc/l05/D_L05_00160E00.inc"
    ;

char D_L05_00160E10[16] DATA_SECTION(D_L05_00160E10) =
#include "data_inc/l05/D_L05_00160E10.inc"
    ;

char D_L05_00160E20[16] DATA_SECTION(D_L05_00160E20) =
#include "data_inc/l05/D_L05_00160E20.inc"
    ;

char D_L05_00160E30[16] DATA_SECTION(D_L05_00160E30) =
#include "data_inc/l05/D_L05_00160E30.inc"
    ;

char D_L05_00160E40[16] DATA_SECTION(D_L05_00160E40) =
#include "data_inc/l05/D_L05_00160E40.inc"
    ;

char D_L05_00160E50[16] DATA_SECTION(D_L05_00160E50) =
#include "data_inc/l05/D_L05_00160E50.inc"
    ;

char D_L05_00160E60[16] DATA_SECTION(D_L05_00160E60) =
#include "data_inc/l05/D_L05_00160E60.inc"
    ;

char D_L05_00160E70[16] DATA_SECTION(D_L05_00160E70) =
#include "data_inc/l05/D_L05_00160E70.inc"
    ;

char D_L05_00160E80[16] DATA_SECTION(D_L05_00160E80) =
#include "data_inc/l05/D_L05_00160E80.inc"
    ;

char D_L05_00160E90[16] DATA_SECTION(D_L05_00160E90) =
#include "data_inc/l05/D_L05_00160E90.inc"
    ;

char D_L05_00160EA0[16] DATA_SECTION(D_L05_00160EA0) =
#include "data_inc/l05/D_L05_00160EA0.inc"
    ;

char D_L05_00160EB0[16] DATA_SECTION(D_L05_00160EB0) =
#include "data_inc/l05/D_L05_00160EB0.inc"
    ;

char D_L05_00160EC0[16] DATA_SECTION(D_L05_00160EC0) =
#include "data_inc/l05/D_L05_00160EC0.inc"
    ;

char D_L05_00160ED0[16] DATA_SECTION(D_L05_00160ED0) =
#include "data_inc/l05/D_L05_00160ED0.inc"
    ;

char D_L05_00160EE0[16] DATA_SECTION(D_L05_00160EE0) =
#include "data_inc/l05/D_L05_00160EE0.inc"
    ;

char D_L05_00160EF0[16] DATA_SECTION(D_L05_00160EF0) =
#include "data_inc/l05/D_L05_00160EF0.inc"
    ;

char D_L05_00160F00[8] DATA_SECTION(D_L05_00160F00) =
#include "data_inc/l05/D_L05_00160F00.inc"
    ;

char D_L05_00160F08[] DATA_SECTION(D_L05_00160F08) =
#include "data_inc/l05/D_L05_00160F08.inc"
    ;

char D_L05_00160F18[] DATA_SECTION(D_L05_00160F18) =
#include "data_inc/l05/D_L05_00160F18.inc"
    ;

char D_L05_00160F20[16] DATA_SECTION(D_L05_00160F20) =
#include "data_inc/l05/D_L05_00160F20.inc"
    ;

char D_L05_00160F30[8] DATA_SECTION(D_L05_00160F30) =
#include "data_inc/l05/D_L05_00160F30.inc"
    ;

char D_L05_00160F38[8] DATA_SECTION(D_L05_00160F38) =
#include "data_inc/l05/D_L05_00160F38.inc"
    ;

char D_L05_00160F40[8] DATA_SECTION(D_L05_00160F40) =
#include "data_inc/l05/D_L05_00160F40.inc"
    ;

u32 D_L05_00160F48[] DATA_SECTION(D_L05_00160F48) = {
#include "data_inc/l05/D_L05_00160F48.inc"
};

char D_L05_00160F60[8] DATA_SECTION(D_L05_00160F60) =
#include "data_inc/l05/D_L05_00160F60.inc"
    ;

u32 D_L05_00160F68[] DATA_SECTION(D_L05_00160F68) = {
#include "data_inc/l05/D_L05_00160F68.inc"
};

u8 rilgar_underwater_screen_tint_r DATA_SECTION(D_L05_001612C0) =
#include "data_inc/l05/D_L05_001612C0.inc"
    ;

u8 rilgar_underwater_screen_tint_g DATA_SECTION(D_L05_001612C1) =
#include "data_inc/l05/D_L05_001612C1.inc"
    ;

u8 rilgar_underwater_screen_tint_b DATA_SECTION(D_L05_001612C2) =
#include "data_inc/l05/D_L05_001612C2.inc"
    ;

u8 rilgar_underwater_screen_tint_a DATA_SECTION(D_L05_001612C3) =
#include "data_inc/l05/D_L05_001612C3.inc"
    ;

u8 rilgar_water_fog_red DATA_SECTION(D_L05_001612C4) =
#include "data_inc/l05/D_L05_001612C4.inc"
    ;

u8 rilgar_water_fog_green DATA_SECTION(D_L05_001612C5) =
#include "data_inc/l05/D_L05_001612C5.inc"
    ;

u16 rilgar_water_fog_blue DATA_SECTION(D_L05_001612C6) =
#include "data_inc/l05/D_L05_001612C6.inc"
    ;

int rilgar_water_fog_near_dist DATA_SECTION(D_L05_001612C8) = {0};

float rilgar_water_fog_far_dist DATA_SECTION(D_L05_001612CC) =
#include "data_inc/l05/D_L05_001612CC.inc"
    ;

float rilgar_water_fog_near_intensity DATA_SECTION(D_L05_001612D0) =
#include "data_inc/l05/D_L05_001612D0.inc"
    ;

u32 rilgar_water_fog_far_intensity[] DATA_SECTION(D_L05_001612D4) = {
#include "data_inc/l05/D_L05_001612D4.inc"
};

PoolTile *rilgar_pool_draw_tiles DATA_SECTION(D_L05_00161390) = 0;

void *rilgar_pool_draw_places DATA_SECTION(D_L05_00161394) = 0;

int rilgar_pool_draw_count DATA_SECTION(D_L05_00161398) = {0};

int hero_in_shark_water DATA_SECTION(D_L05_0016139C) = {0};

float shark_water_place[2] DATA_SECTION(D_L05_001613A0) = {0};

float rilgar_water_surface_z DATA_SECTION(D_L05_001613A8) = 0;

u32 hero_clip_volume_output_w[] DATA_SECTION(D_L05_001613AC) = {
#include "data_inc/l05/D_L05_001613AC.inc"
};

u32 l05_sharkigator_position_offset_distance[] DATA_SECTION(D_L05_00161450) = {
#include "data_inc/l05/D_L05_00161450.inc"
};

float rilgar_scenery_ship_speed DATA_SECTION(D_L05_00161490) =
#include "data_inc/l05/D_L05_00161490.inc"
    ;

float scenery_ship_initialization_scale_multiplier_gp DATA_SECTION(D_L05_00161494) =
#include "data_inc/l05/D_L05_00161494.inc"
    ;

int l05_scenery_ship_glow_pulse_start_color DATA_SECTION(D_L05_00161498) = {
#include "data_inc/l05/D_L05_00161498.inc"
};

int l05_scenery_ship_glow_pulse_end_color DATA_SECTION(D_L05_0016149C) = {
#include "data_inc/l05/D_L05_0016149C.inc"
};

float l05_scenery_ship_trail_segment_limit DATA_SECTION(D_L05_001614A0) =
#include "data_inc/l05/D_L05_001614A0.inc"
    ;

int l05_scenery_ship_glow_update_enabled DATA_SECTION(D_L05_001614A4) = {
#include "data_inc/l05/D_L05_001614A4.inc"
};

float rilgar_scenery_ship_wreck_push DATA_SECTION(D_L05_001614A8) =
#include "data_inc/l05/D_L05_001614A8.inc"
    ;

float rilgar_scenery_ship_wreck_lift DATA_SECTION(D_L05_001614AC) =
#include "data_inc/l05/D_L05_001614AC.inc"
    ;

int l05_scenery_ship_trail_callback_disabled DATA_SECTION(D_L05_001614B0) = {0};

int l05_scenery_ship_trail_ribbon_draw_disabled DATA_SECTION(D_L05_001614B4) = {0};

short l05_scenery_ship_trail_blend_a_selector[2] DATA_SECTION(D_L05_001614B8) = {0};

u32 l05_scenery_ship_trail_blend_b_selector DATA_SECTION(D_L05_001614BC) =
#include "data_inc/l05/D_L05_001614BC.inc"
    ;

short l05_scenery_ship_trail_blend_c_selector[2] DATA_SECTION(D_L05_001614C0) = {0};

u32 l05_scenery_ship_trail_blend_d_selector DATA_SECTION(D_L05_001614C4) =
#include "data_inc/l05/D_L05_001614C4.inc"
    ;

float l05_scenery_ship_trail_fade_start_color DATA_SECTION(D_L05_001614C8) =
#include "data_inc/l05/D_L05_001614C8.inc"
    ;

u32 l05_scenery_ship_trail_fade_end_color[] DATA_SECTION(D_L05_001614CC) = {
#include "data_inc/l05/D_L05_001614CC.inc"
};

int faucet_base_color_gp DATA_SECTION(D_L05_00161980) = {
#include "data_inc/l05/D_L05_00161980.inc"
};

int faucet_usable_pulse_start_color_gp DATA_SECTION(D_L05_00161984) = {
#include "data_inc/l05/D_L05_00161984.inc"
};

int faucet_usable_pulse_end_color_gp DATA_SECTION(D_L05_00161988) = {
#include "data_inc/l05/D_L05_00161988.inc"
};

int faucet_unusable_pulse_start_color_gp DATA_SECTION(D_L05_0016198C) = {
#include "data_inc/l05/D_L05_0016198C.inc"
};

int faucet_unusable_pulse_end_color_gp[] DATA_SECTION(D_L05_00161990) = {
#include "data_inc/l05/D_L05_00161990.inc"
};

int l05_hoverboard_effect_initial_color DATA_SECTION(D_L05_001619CC) = {
#include "data_inc/l05/D_L05_001619CC.inc"
};

int l05_hoverboard_effect_color_endpoint[] DATA_SECTION(D_L05_001619D0) = {
#include "data_inc/l05/D_L05_001619D0.inc"
};

int hoverboard_exhaust_spark_size[] DATA_SECTION(D_L05_001619E8) = {
#include "data_inc/l05/D_L05_001619E8.inc"
};

int l05_extermibot_glow_color_start DATA_SECTION(D_L05_00161B34) = {
#include "data_inc/l05/D_L05_00161B34.inc"
};

int l05_extermibot_glow_color_end[] DATA_SECTION(D_L05_00161B38) = {
#include "data_inc/l05/D_L05_00161B38.inc"
};

int extermibot_timer0_stamp DATA_SECTION(D_L05_00161B44) = {0};

float extermibot_hit_knock_speed DATA_SECTION(D_L05_00161B48) =
#include "data_inc/l05/D_L05_00161B48.inc"
    ;

float extermibot_hit_knock_rise_speed DATA_SECTION(D_L05_00161B4C) =
#include "data_inc/l05/D_L05_00161B4C.inc"
    ;

float extermibot_death_knock_speed DATA_SECTION(D_L05_00161B50) =
#include "data_inc/l05/D_L05_00161B50.inc"
    ;

float extermibot_death_knock_rise_speed DATA_SECTION(D_L05_00161B54) =
#include "data_inc/l05/D_L05_00161B54.inc"
    ;

float extermibot_scale DATA_SECTION(D_L05_00161B58) =
#include "data_inc/l05/D_L05_00161B58.inc"
    ;

int extermibot_spray_color_start DATA_SECTION(D_L05_00161B5C) = {
#include "data_inc/l05/D_L05_00161B5C.inc"
};

int extermibot_spray_color_end DATA_SECTION(D_L05_00161B60) = {
#include "data_inc/l05/D_L05_00161B60.inc"
};

int extermibot_spray2_color_start DATA_SECTION(D_L05_00161B64) = {
#include "data_inc/l05/D_L05_00161B64.inc"
};

int extermibot_spray2_color_end DATA_SECTION(D_L05_00161B68) = {
#include "data_inc/l05/D_L05_00161B68.inc"
};

float extermibot_spray_in_ticks_min DATA_SECTION(D_L05_00161B6C) =
#include "data_inc/l05/D_L05_00161B6C.inc"
    ;

float extermibot_spray_mid_ticks_min DATA_SECTION(D_L05_00161B70) =
#include "data_inc/l05/D_L05_00161B70.inc"
    ;

float extermibot_spray_out_ticks_min DATA_SECTION(D_L05_00161B74) =
#include "data_inc/l05/D_L05_00161B74.inc"
    ;

float extermibot_spray_speed DATA_SECTION(D_L05_00161B78) =
#include "data_inc/l05/D_L05_00161B78.inc"
    ;

float extermibot_spray_end_speed_z DATA_SECTION(D_L05_00161B7C) =
#include "data_inc/l05/D_L05_00161B7C.inc"
    ;

float extermibot_spray_size_start DATA_SECTION(D_L05_00161B80) =
#include "data_inc/l05/D_L05_00161B80.inc"
    ;

float extermibot_spray_size_end DATA_SECTION(D_L05_00161B84) =
#include "data_inc/l05/D_L05_00161B84.inc"
    ;

char extermibot_aim_ticks[8] DATA_SECTION(D_L05_00161B88) =
#include "data_inc/l05/D_L05_00161B88.inc"
    ;

float extermibot_knockback_gravity_gp DATA_SECTION(D_L05_00161B90) =
#include "data_inc/l05/D_L05_00161B90.inc"
    ;

float extermibot_death_knockback_gravity_gp[] DATA_SECTION(D_L05_00161B94) = {
#include "data_inc/l05/D_L05_00161B94.inc"
};

float extermitank_tread_speed_ref DATA_SECTION(D_L05_00161BB0) =
#include "data_inc/l05/D_L05_00161BB0.inc"
    ;

float extermitank_tread_turn_scale DATA_SECTION(D_L05_00161BB4) =
#include "data_inc/l05/D_L05_00161BB4.inc"
    ;

float extermitank_move_speed[] DATA_SECTION(D_L05_00161BB8) = {
#include "data_inc/l05/D_L05_00161BB8.inc"
};

int extermitank_spray_color_start DATA_SECTION(D_L05_00161BCC) = {
#include "data_inc/l05/D_L05_00161BCC.inc"
};

int extermitank_spray_color_end DATA_SECTION(D_L05_00161BD0) = {
#include "data_inc/l05/D_L05_00161BD0.inc"
};

float extermitank_spray_in_ticks_min DATA_SECTION(D_L05_00161BD4) =
#include "data_inc/l05/D_L05_00161BD4.inc"
    ;

float extermitank_spray_mid_ticks_min DATA_SECTION(D_L05_00161BD8) =
#include "data_inc/l05/D_L05_00161BD8.inc"
    ;

float extermitank_spray_out_ticks_min DATA_SECTION(D_L05_00161BDC) =
#include "data_inc/l05/D_L05_00161BDC.inc"
    ;

float extermitank_spray_speed DATA_SECTION(D_L05_00161BE0) =
#include "data_inc/l05/D_L05_00161BE0.inc"
    ;

float extermitank_spray_speed_z DATA_SECTION(D_L05_00161BE4) =
#include "data_inc/l05/D_L05_00161BE4.inc"
    ;

float extermitank_spray_end_speed DATA_SECTION(D_L05_00161BE8) =
#include "data_inc/l05/D_L05_00161BE8.inc"
    ;

float extermitank_spray_end_speed_z DATA_SECTION(D_L05_00161BEC) =
#include "data_inc/l05/D_L05_00161BEC.inc"
    ;

float extermitank_spray_size_start DATA_SECTION(D_L05_00161BF0) =
#include "data_inc/l05/D_L05_00161BF0.inc"
    ;

float extermitank_spray_size_end DATA_SECTION(D_L05_00161BF4) =
#include "data_inc/l05/D_L05_00161BF4.inc"
    ;

float extermitank_spray_end_spread_deg DATA_SECTION(D_L05_00161BF8) =
#include "data_inc/l05/D_L05_00161BF8.inc"
    ;

int extermitank_spray2_color_start DATA_SECTION(D_L05_00161BFC) = {
#include "data_inc/l05/D_L05_00161BFC.inc"
};

int extermitank_spray2_color_end DATA_SECTION(D_L05_00161C00) = {
#include "data_inc/l05/D_L05_00161C00.inc"
};

float extermitank_spray2_in_ticks_min DATA_SECTION(D_L05_00161C04) =
#include "data_inc/l05/D_L05_00161C04.inc"
    ;

float extermitank_spray2_mid_ticks_min DATA_SECTION(D_L05_00161C08) =
#include "data_inc/l05/D_L05_00161C08.inc"
    ;

float extermitank_spray2_out_ticks_min DATA_SECTION(D_L05_00161C0C) =
#include "data_inc/l05/D_L05_00161C0C.inc"
    ;

float extermitank_spray2_speed DATA_SECTION(D_L05_00161C10) =
#include "data_inc/l05/D_L05_00161C10.inc"
    ;

float extermitank_spray2_speed_z DATA_SECTION(D_L05_00161C14) =
#include "data_inc/l05/D_L05_00161C14.inc"
    ;

float extermitank_spray2_end_speed DATA_SECTION(D_L05_00161C18) =
#include "data_inc/l05/D_L05_00161C18.inc"
    ;

float extermitank_spray2_end_speed_z DATA_SECTION(D_L05_00161C1C) =
#include "data_inc/l05/D_L05_00161C1C.inc"
    ;

float extermitank_spray2_size_start DATA_SECTION(D_L05_00161C20) =
#include "data_inc/l05/D_L05_00161C20.inc"
    ;

float extermitank_spray2_size_end DATA_SECTION(D_L05_00161C24) =
#include "data_inc/l05/D_L05_00161C24.inc"
    ;

float extermitank_spray2_end_spread_deg DATA_SECTION(D_L05_00161C28) =
#include "data_inc/l05/D_L05_00161C28.inc"
    ;

float extermitank_spray2_spread_deg[] DATA_SECTION(D_L05_00161C2C) = {
#include "data_inc/l05/D_L05_00161C2C.inc"
};

int extermitank_removal_ticks DATA_SECTION(D_L05_00161C34) = {
#include "data_inc/l05/D_L05_00161C34.inc"
};

float extermitank_look_range DATA_SECTION(D_L05_00161C38) =
#include "data_inc/l05/D_L05_00161C38.inc"
    ;

u32 extermitank_look_height[] DATA_SECTION(D_L05_00161C3C) = {
#include "data_inc/l05/D_L05_00161C3C.inc"
};

float rilgar_floating_platform_pitch_rate DATA_SECTION(D_L05_00161D94) =
#include "data_inc/l05/D_L05_00161D94.inc"
    ;

float rilgar_floating_platform_roll_rate DATA_SECTION(D_L05_00161D98) =
#include "data_inc/l05/D_L05_00161D98.inc"
    ;

float rilgar_floating_platform_pitch_amp DATA_SECTION(D_L05_00161D9C) =
#include "data_inc/l05/D_L05_00161D9C.inc"
    ;

float rilgar_floating_platform_roll_amp DATA_SECTION(D_L05_00161DA0) =
#include "data_inc/l05/D_L05_00161DA0.inc"
    ;

char rilgar_floating_platform_sound_wait_min[4] DATA_SECTION(D_L05_00161DA4) =
#include "data_inc/l05/D_L05_00161DA4.inc"
    ;

int rilgar_floating_platform_sound_wait_max[] DATA_SECTION(D_L05_00161DA8) = {
#include "data_inc/l05/D_L05_00161DA8.inc"
};

int searchlight_beam_blend_a_selector_gp DATA_SECTION(D_L05_00161DB4) = {0};

int searchlight_beam_blend_b_selector_gp DATA_SECTION(D_L05_00161DB8) = {
#include "data_inc/l05/D_L05_00161DB8.inc"
};

int searchlight_beam_blend_c_selector_gp DATA_SECTION(D_L05_00161DBC) = {0};

int searchlight_beam_blend_d_selector_gp DATA_SECTION(D_L05_00161DC0) = {
#include "data_inc/l05/D_L05_00161DC0.inc"
};

float searchlight_beam_start_color_gp DATA_SECTION(D_L05_00161DC4) =
#include "data_inc/l05/D_L05_00161DC4.inc"
    ;

int searchlight_beam_end_color_gp DATA_SECTION(D_L05_00161DC8) = {
#include "data_inc/l05/D_L05_00161DC8.inc"
};

int searchlight_beam_texture_index_gp DATA_SECTION(D_L05_00161DCC) = {
#include "data_inc/l05/D_L05_00161DCC.inc"
};

int rilgar_water_override_patch DATA_SECTION(D_L05_00161DD0) = {
#include "data_inc/l05/D_L05_00161DD0.inc"
};

char rilgar_water_override_blocks[8] DATA_SECTION(D_L05_00161DD4) =
#include "data_inc/l05/D_L05_00161DD4.inc"
    ;

int rilgar_flood_slowdown_count DATA_SECTION(D_L05_00161DDC) = {0};

int rilgar_flood_stage DATA_SECTION(D_L05_00161DE0) = {0};

float rilgar_flood_skip_height DATA_SECTION(D_L05_00161DE4) =
#include "data_inc/l05/D_L05_00161DE4.inc"
    ;

float rilgar_flood_water_z DATA_SECTION(D_L05_00161DE8) = 0;

int rilgar_flood_checkpoint_reached DATA_SECTION(D_L05_00161DEC) = {0};

float rilgar_pool_water_accel DATA_SECTION(D_L05_00161DF0) =
#include "data_inc/l05/D_L05_00161DF0.inc"
    ;

float rilgar_pool_water_max_speed DATA_SECTION(D_L05_00161DF4) =
#include "data_inc/l05/D_L05_00161DF4.inc"
    ;

int electric_gate_beam_callback_frame_gp DATA_SECTION(D_L05_00161DF8) = {0};

int l05_electric_gate_outer_color_blend_start DATA_SECTION(D_L05_00161DFC) = {
#include "data_inc/l05/D_L05_00161DFC.inc"
};

int l05_electric_gate_outer_color_blend_end DATA_SECTION(D_L05_00161E00) = {
#include "data_inc/l05/D_L05_00161E00.inc"
};

int l05_electric_gate_inner_color_blend_start DATA_SECTION(D_L05_00161E04) = {
#include "data_inc/l05/D_L05_00161E04.inc"
};

int l05_electric_gate_inner_color_blend_end[] DATA_SECTION(D_L05_00161E08) = {
#include "data_inc/l05/D_L05_00161E08.inc"
};

int l05_electric_gate_blend_minuend_selector DATA_SECTION(D_L05_00161E30) = {0};

int l05_electric_gate_blend_subtrahend_selector DATA_SECTION(D_L05_00161E34) = {
#include "data_inc/l05/D_L05_00161E34.inc"
};

int l05_electric_gate_blend_alpha_factor_selector DATA_SECTION(D_L05_00161E38) = {0};

u32 l05_electric_gate_blend_addend_selector[] DATA_SECTION(D_L05_00161E3C) = {
#include "data_inc/l05/D_L05_00161E3C.inc"
};

int l05_electric_gate_beam_effect_texture_index[] DATA_SECTION(D_L05_00161E58) = {
#include "data_inc/l05/D_L05_00161E58.inc"
};

float l05_drain_cover_gravity DATA_SECTION(D_L05_00161E6C) =
#include "data_inc/l05/D_L05_00161E6C.inc"
    ;

float l05_drain_cover_hover_acceleration DATA_SECTION(D_L05_00161E70) =
#include "data_inc/l05/D_L05_00161E70.inc"
    ;

float drain_cover_particle_height_span_per_particle_gp DATA_SECTION(D_L05_00161E74) =
#include "data_inc/l05/D_L05_00161E74.inc"
    ;

int drain_cover_spray_life DATA_SECTION(D_L05_00161E78) = {
#include "data_inc/l05/D_L05_00161E78.inc"
};

float drain_cover_spray_size_min_gp DATA_SECTION(D_L05_00161E7C) =
#include "data_inc/l05/D_L05_00161E7C.inc"
    ;

float drain_cover_spray_size_max_gp DATA_SECTION(D_L05_00161E80) =
#include "data_inc/l05/D_L05_00161E80.inc"
    ;

int drain_cover_spray_spin_range_gp DATA_SECTION(D_L05_00161E84) = {
#include "data_inc/l05/D_L05_00161E84.inc"
};

float drain_cover_particle_vertical_speed_gp DATA_SECTION(D_L05_00161E88) =
#include "data_inc/l05/D_L05_00161E88.inc"
    ;

float drain_cover_particle_color_gp DATA_SECTION(D_L05_00161E8C) =
#include "data_inc/l05/D_L05_00161E8C.inc"
    ;

float drain_cover_particle_spawn_radius_upper_bound_gp DATA_SECTION(D_L05_00161E90) =
#include "data_inc/l05/D_L05_00161E90.inc"
    ;

float drain_cover_air_wobble DATA_SECTION(D_L05_00161E94) =
#include "data_inc/l05/D_L05_00161E94.inc"
    ;

float drain_cover_wobble_amount DATA_SECTION(D_L05_00161E98) =
#include "data_inc/l05/D_L05_00161E98.inc"
    ;

float drain_cover_tilt_accel DATA_SECTION(D_L05_00161E9C) =
#include "data_inc/l05/D_L05_00161E9C.inc"
    ;

float drain_cover_tilt_decel DATA_SECTION(D_L05_00161EA0) =
#include "data_inc/l05/D_L05_00161EA0.inc"
    ;

float drain_cover_tilt_max_speed DATA_SECTION(D_L05_00161EA4) =
#include "data_inc/l05/D_L05_00161EA4.inc"
    ;

float l05_drain_cover_pre_rise_particle_height_span DATA_SECTION(D_L05_00161EA8) =
#include "data_inc/l05/D_L05_00161EA8.inc"
    ;

float l05_drain_cover_pre_rise_particle_radial_speed_lower_bound DATA_SECTION(D_L05_00161EAC) =
#include "data_inc/l05/D_L05_00161EAC.inc"
    ;

float l05_drain_cover_pre_rise_particle_radial_speed_upper_bound DATA_SECTION(D_L05_00161EB0) =
#include "data_inc/l05/D_L05_00161EB0.inc"
    ;

float drain_cover_burst_start_color DATA_SECTION(D_L05_00161EB4) =
#include "data_inc/l05/D_L05_00161EB4.inc"
    ;

int drain_cover_burst_end_color DATA_SECTION(D_L05_00161EB8) = {
#include "data_inc/l05/D_L05_00161EB8.inc"
};

float l05_drain_cover_pre_rise_particle_vertical_speed_upper_bound DATA_SECTION(D_L05_00161EBC) =
#include "data_inc/l05/D_L05_00161EBC.inc"
    ;

u32 drain_cover_hit_radius[] DATA_SECTION(D_L05_00161EC0) = {
#include "data_inc/l05/D_L05_00161EC0.inc"
};

float rising_bridge_rise_accel DATA_SECTION(D_L05_00161F40) =
#include "data_inc/l05/D_L05_00161F40.inc"
    ;

float rising_bridge_rise_decel DATA_SECTION(D_L05_00161F44) =
#include "data_inc/l05/D_L05_00161F44.inc"
    ;

float rising_bridge_rise_max_speed DATA_SECTION(D_L05_00161F48) =
#include "data_inc/l05/D_L05_00161F48.inc"
    ;

float rising_bridge_swing_accel DATA_SECTION(D_L05_00161F4C) =
#include "data_inc/l05/D_L05_00161F4C.inc"
    ;

float rising_bridge_swing_decel DATA_SECTION(D_L05_00161F50) =
#include "data_inc/l05/D_L05_00161F50.inc"
    ;

float rising_bridge_swing_max_speed DATA_SECTION(D_L05_00161F54) =
#include "data_inc/l05/D_L05_00161F54.inc"
    ;

u32 spray_big_particle_color DATA_SECTION(D_L05_00161F58) =
#include "data_inc/l05/D_L05_00161F58.inc"
    ;

u32 spray_small_particle_color DATA_SECTION(D_L05_00161F5C) =
#include "data_inc/l05/D_L05_00161F5C.inc"
    ;

float spray_big_particle_base_scale_gp DATA_SECTION(D_L05_00161F60) =
#include "data_inc/l05/D_L05_00161F60.inc"
    ;

float spray_small_particle_base_scale_gp DATA_SECTION(D_L05_00161F64) =
#include "data_inc/l05/D_L05_00161F64.inc"
    ;

float spray_particle_speed_upper_bound_gp DATA_SECTION(D_L05_00161F68) =
#include "data_inc/l05/D_L05_00161F68.inc"
    ;

float spray_big_particle_speed_lower_bound_gp DATA_SECTION(D_L05_00161F6C) =
#include "data_inc/l05/D_L05_00161F6C.inc"
    ;

float spray_small_particle_speed_lower_bound_gp DATA_SECTION(D_L05_00161F70) =
#include "data_inc/l05/D_L05_00161F70.inc"
    ;

float spray_particle_lateral_spread_and_height_offset_gp DATA_SECTION(D_L05_00161F74) =
#include "data_inc/l05/D_L05_00161F74.inc"
    ;

float spray_particle_count_limit_per_update_gp DATA_SECTION(D_L05_00161F78) =
#include "data_inc/l05/D_L05_00161F78.inc"
    ;

float spray_big_particle_selection_threshold_percent_gp DATA_SECTION(D_L05_00161F7C) =
#include "data_inc/l05/D_L05_00161F7C.inc"
    ;

float lift_camera_height_offset_gp DATA_SECTION(D_L05_00161F80) =
#include "data_inc/l05/D_L05_00161F80.inc"
    ;

float lift_camera_pitch_degrees_gp DATA_SECTION(D_L05_00161F84) =
#include "data_inc/l05/D_L05_00161F84.inc"
    ;

float lift_camera_distance_along_facing_gp[] DATA_SECTION(D_L05_00161F88) = {
#include "data_inc/l05/D_L05_00161F88.inc"
};

int g_breast_growth_count[2] DATA_SECTION(D_L05_00161F90) = {0};

char race_girl_dialogue_name[16] DATA_SECTION(D_L05_00161F98) =
#include "data_inc/l05/D_L05_00161F98.inc"
    ;

float big_head_manipulator_scale_gp[] DATA_SECTION(D_L05_00161FA8) = {
#include "data_inc/l05/D_L05_00161FA8.inc"
};

char qwarks_bouncer_dialogue_name[] DATA_SECTION(D_L05_00161FB0) =
#include "data_inc/l05/D_L05_00161FB0.inc"
    ;

char shady_salesman_dialogue_name[] DATA_SECTION(D_L05_00161FB8) =
#include "data_inc/l05/D_L05_00161FB8.inc"
    ;

u32 television_scale_multiplier_gp[] DATA_SECTION(D_L05_00161FC8) = {
#include "data_inc/l05/D_L05_00161FC8.inc"
};

float breakable_lamp_tip_distance_gp DATA_SECTION(D_L05_00162088) =
#include "data_inc/l05/D_L05_00162088.inc"
    ;

float street_lamp_glow_to_camera DATA_SECTION(D_L05_0016208C) =
#include "data_inc/l05/D_L05_0016208C.inc"
    ;

float breakable_lamp_axis_launch_speed DATA_SECTION(D_L05_00162090) =
#include "data_inc/l05/D_L05_00162090.inc"
    ;

u32 breakable_lamp_upward_launch_speed[] DATA_SECTION(D_L05_00162094) = {
#include "data_inc/l05/D_L05_00162094.inc"
};

float rilgar_orbit_camera_side_gain[] DATA_SECTION(D_L05_00162268) = {
#include "data_inc/l05/D_L05_00162268.inc"
};
