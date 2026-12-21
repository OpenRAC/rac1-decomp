/* Level 02 (Aridia), its data records
   lit: 0x0015F000 to 0x00162430
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L02_0015F000[] DATA_SECTION(D_L02_0015F000) = {
#include "data_inc/l02/D_L02_0015F000.inc"
};

u32 camera_update_callback_count DATA_SECTION(D_L02_0015F04C) = 0;

u32 l02_moby_record_table[] DATA_SECTION(D_L02_0015F050) = {
#include "data_inc/l02/D_L02_0015F050.inc"
};

char D_L02_0015F3C8[] DATA_SECTION(D_L02_0015F3C8) =
#include "data_inc/l02/D_L02_0015F3C8.inc"
    ;

char D_L02_0015F3D0[] DATA_SECTION(D_L02_0015F3D0) =
#include "data_inc/l02/D_L02_0015F3D0.inc"
    ;

char D_L02_0015F3D8[] DATA_SECTION(D_L02_0015F3D8) =
#include "data_inc/l02/D_L02_0015F3D8.inc"
    ;

char D_L02_0015F3E0[] DATA_SECTION(D_L02_0015F3E0) =
#include "data_inc/l02/D_L02_0015F3E0.inc"
    ;

u32 D_L02_0015F3E8[] DATA_SECTION(D_L02_0015F3E8) = {
#include "data_inc/l02/D_L02_0015F3E8.inc"
};

u32 aridia_fade_level[9] DATA_SECTION(D_L02_0015F4FC) = {0};

u32 interpolated_frame_source_data[14] DATA_SECTION(D_L02_0015F520) = {0};

u32 textured_grid_fog_source_mode[] DATA_SECTION(D_L02_0015F558) = {
#include "data_inc/l02/D_L02_0015F558.inc"
};

u32 aridia_zero_vec[5] DATA_SECTION(D_L02_0015F660) = {0};

float item_selector_hud_inhibit[] DATA_SECTION(D_L02_0015F674) = {
#include "data_inc/l02/D_L02_0015F674.inc"
};

u32 aridia_cinematic_mode[2] DATA_SECTION(D_L02_0015F6A8) = {0};

u32 frame_counter_ref[14] DATA_SECTION(D_L02_0015F6B0) = {0};

u32 aridia_ocean_clip_culling_override[12] DATA_SECTION(D_L02_0015F6E8) = {0};

u32 aridia_hero_fall_state_height[2] DATA_SECTION(D_L02_0015F718) = {0};

u32 aridia_banner_display_ticks[] DATA_SECTION(D_L02_0015F720) = {
#include "data_inc/l02/D_L02_0015F720.inc"
};

u32 D_L02_0015F754 DATA_SECTION(D_L02_0015F754) = 0;

float aridia_hero_double_tap_timer[] DATA_SECTION(D_L02_0015F758) = {
#include "data_inc/l02/D_L02_0015F758.inc"
};

u32 aridia_usage_event_timer DATA_SECTION(D_L02_0015F768) = 0;

u32 l02_look_timer_expiration_count[] DATA_SECTION(D_L02_0015F76C) = {
#include "data_inc/l02/D_L02_0015F76C.inc"
};

u32 aridia_hero_run_step_start_frames DATA_SECTION(D_L02_0015F7B8) =
#include "data_inc/l02/D_L02_0015F7B8.inc"
    ;

u32 l02_hero_run_start_frame[] DATA_SECTION(D_L02_0015F7BC) = {
#include "data_inc/l02/D_L02_0015F7BC.inc"
};

u32 aridia_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L02_0015F7C8) = {
#include "data_inc/l02/D_L02_0015F7C8.inc"
};

u32 hud_counter_decimal_format[] DATA_SECTION(D_L02_0015F930) = {
#include "data_inc/l02/D_L02_0015F930.inc"
};

u32 aridia_hud_counter_open_steps DATA_SECTION(D_L02_0015F9F4) =
#include "data_inc/l02/D_L02_0015F9F4.inc"
    ;

u32 aridia_hud_counter_text_fade_steps[] DATA_SECTION(D_L02_0015F9F8) = {
#include "data_inc/l02/D_L02_0015F9F8.inc"
};

u32 l02_hud_counter_left_anchor_x DATA_SECTION(D_L02_0015FA1C) =
#include "data_inc/l02/D_L02_0015FA1C.inc"
    ;

u32 l02_hud_counter_right_anchor_x[] DATA_SECTION(D_L02_0015FA20) = {
#include "data_inc/l02/D_L02_0015FA20.inc"
};

u32 l02_hud_counter_text_fade_start_color DATA_SECTION(D_L02_0015FA28) =
#include "data_inc/l02/D_L02_0015FA28.inc"
    ;

u32 l02_hud_counter_text_fade_end_color DATA_SECTION(D_L02_0015FA2C) =
#include "data_inc/l02/D_L02_0015FA2C.inc"
    ;

char l02_hud_counter_narrow_bar_width[4] DATA_SECTION(D_L02_0015FA30) =
#include "data_inc/l02/D_L02_0015FA30.inc"
    ;

u32 l02_hud_counter_wide_bar_width[] DATA_SECTION(D_L02_0015FA34) = {
#include "data_inc/l02/D_L02_0015FA34.inc"
};

char D_L02_0015FD48[16] DATA_SECTION(D_L02_0015FD48) =
#include "data_inc/l02/D_L02_0015FD48.inc"
    ;

char D_L02_0015FD58[16] DATA_SECTION(D_L02_0015FD58) =
#include "data_inc/l02/D_L02_0015FD58.inc"
    ;

char D_L02_0015FD68[16] DATA_SECTION(D_L02_0015FD68) =
#include "data_inc/l02/D_L02_0015FD68.inc"
    ;

char D_L02_0015FD78[16] DATA_SECTION(D_L02_0015FD78) =
#include "data_inc/l02/D_L02_0015FD78.inc"
    ;

char D_L02_0015FD88[16] DATA_SECTION(D_L02_0015FD88) =
#include "data_inc/l02/D_L02_0015FD88.inc"
    ;

char D_L02_0015FD98[16] DATA_SECTION(D_L02_0015FD98) =
#include "data_inc/l02/D_L02_0015FD98.inc"
    ;

char D_L02_0015FDA8[16] DATA_SECTION(D_L02_0015FDA8) =
#include "data_inc/l02/D_L02_0015FDA8.inc"
    ;

char D_L02_0015FDB8[16] DATA_SECTION(D_L02_0015FDB8) =
#include "data_inc/l02/D_L02_0015FDB8.inc"
    ;

char D_L02_0015FDC8[16] DATA_SECTION(D_L02_0015FDC8) =
#include "data_inc/l02/D_L02_0015FDC8.inc"
    ;

char D_L02_0015FDD8[16] DATA_SECTION(D_L02_0015FDD8) =
#include "data_inc/l02/D_L02_0015FDD8.inc"
    ;

char D_L02_0015FDE8[16] DATA_SECTION(D_L02_0015FDE8) =
#include "data_inc/l02/D_L02_0015FDE8.inc"
    ;

char D_L02_0015FDF8[16] DATA_SECTION(D_L02_0015FDF8) =
#include "data_inc/l02/D_L02_0015FDF8.inc"
    ;

char D_L02_0015FE08[16] DATA_SECTION(D_L02_0015FE08) =
#include "data_inc/l02/D_L02_0015FE08.inc"
    ;

char D_L02_0015FE18[16] DATA_SECTION(D_L02_0015FE18) =
#include "data_inc/l02/D_L02_0015FE18.inc"
    ;

char D_L02_0015FE28[16] DATA_SECTION(D_L02_0015FE28) =
#include "data_inc/l02/D_L02_0015FE28.inc"
    ;

char D_L02_0015FE38[16] DATA_SECTION(D_L02_0015FE38) =
#include "data_inc/l02/D_L02_0015FE38.inc"
    ;

char D_L02_0015FE48[16] DATA_SECTION(D_L02_0015FE48) =
#include "data_inc/l02/D_L02_0015FE48.inc"
    ;

char D_L02_0015FE58[16] DATA_SECTION(D_L02_0015FE58) =
#include "data_inc/l02/D_L02_0015FE58.inc"
    ;

u32 D_L02_0015FE68[] DATA_SECTION(D_L02_0015FE68) = {
#include "data_inc/l02/D_L02_0015FE68.inc"
};

char D_L02_0015FED0[] DATA_SECTION(D_L02_0015FED0) =
#include "data_inc/l02/D_L02_0015FED0.inc"
    ;

char D_L02_0015FED8[16] DATA_SECTION(D_L02_0015FED8) =
#include "data_inc/l02/D_L02_0015FED8.inc"
    ;

char D_L02_0015FEE8[16] DATA_SECTION(D_L02_0015FEE8) =
#include "data_inc/l02/D_L02_0015FEE8.inc"
    ;

char D_L02_0015FEF8[16] DATA_SECTION(D_L02_0015FEF8) =
#include "data_inc/l02/D_L02_0015FEF8.inc"
    ;

char D_L02_0015FF08[16] DATA_SECTION(D_L02_0015FF08) =
#include "data_inc/l02/D_L02_0015FF08.inc"
    ;

char D_L02_0015FF18[16] DATA_SECTION(D_L02_0015FF18) =
#include "data_inc/l02/D_L02_0015FF18.inc"
    ;

char D_L02_0015FF28[16] DATA_SECTION(D_L02_0015FF28) =
#include "data_inc/l02/D_L02_0015FF28.inc"
    ;

char D_L02_0015FF38[16] DATA_SECTION(D_L02_0015FF38) =
#include "data_inc/l02/D_L02_0015FF38.inc"
    ;

char D_L02_0015FF48[16] DATA_SECTION(D_L02_0015FF48) =
#include "data_inc/l02/D_L02_0015FF48.inc"
    ;

char D_L02_0015FF58[16] DATA_SECTION(D_L02_0015FF58) =
#include "data_inc/l02/D_L02_0015FF58.inc"
    ;

char D_L02_0015FF68[16] DATA_SECTION(D_L02_0015FF68) =
#include "data_inc/l02/D_L02_0015FF68.inc"
    ;

char D_L02_0015FF78[16] DATA_SECTION(D_L02_0015FF78) =
#include "data_inc/l02/D_L02_0015FF78.inc"
    ;

char D_L02_0015FF88[16] DATA_SECTION(D_L02_0015FF88) =
#include "data_inc/l02/D_L02_0015FF88.inc"
    ;

u32 D_L02_0015FF98[] DATA_SECTION(D_L02_0015FF98) = {
#include "data_inc/l02/D_L02_0015FF98.inc"
};

u8 D_L02_00160000[] DATA_SECTION(D_L02_00160000) = {
#include "data_inc/l02/D_L02_00160000.inc"
};

u8 D_L02_00160005[] DATA_SECTION(D_L02_00160005) = {
#include "data_inc/l02/D_L02_00160005.inc"
};

u16 D_L02_00160012[] DATA_SECTION(D_L02_00160012) = {
#include "data_inc/l02/D_L02_00160012.inc"
};

u16 D_L02_00160016 DATA_SECTION(D_L02_00160016) =
#include "data_inc/l02/D_L02_00160016.inc"
    ;

u8 D_L02_00160018[] DATA_SECTION(D_L02_00160018) = {
#include "data_inc/l02/D_L02_00160018.inc"
};

char D_L02_00160031[15] DATA_SECTION(D_L02_00160031) =
#include "data_inc/l02/D_L02_00160031.inc"
    ;

u32 D_L02_00160040[6] DATA_SECTION(D_L02_00160040) = {0};

u32 aridia_mobys DATA_SECTION(D_L02_00160058) = 0;

u32 l02_trackdrive_left_moby_address_cutoff[] DATA_SECTION(D_L02_0016005C) = {
#include "data_inc/l02/D_L02_0016005C.inc"
};

float l02_flame_max_speed DATA_SECTION(D_L02_00160150) =
#include "data_inc/l02/D_L02_00160150.inc"
    ;

u32 l02_flame_core_count DATA_SECTION(D_L02_00160154) =
#include "data_inc/l02/D_L02_00160154.inc"
    ;

u32 l02_flame_count DATA_SECTION(D_L02_00160158) =
#include "data_inc/l02/D_L02_00160158.inc"
    ;

float l02_flame_far_spread DATA_SECTION(D_L02_0016015C) =
#include "data_inc/l02/D_L02_0016015C.inc"
    ;

float l02_flame_near_spread[] DATA_SECTION(D_L02_00160160) = {
#include "data_inc/l02/D_L02_00160160.inc"
};

u32 l02_cuboids[4] DATA_SECTION(D_L02_0016016C) = {0};

u32 level02_elevator_transform_table[] DATA_SECTION(D_L02_0016017C) = {
#include "data_inc/l02/D_L02_0016017C.inc"
};

char D_L02_001601B8[8] DATA_SECTION(D_L02_001601B8) =
#include "data_inc/l02/D_L02_001601B8.inc"
    ;

u32 D_L02_001601C0[] DATA_SECTION(D_L02_001601C0) = {
#include "data_inc/l02/D_L02_001601C0.inc"
};

u32 sand_shark_particle_emission_throttle_input[] DATA_SECTION(D_L02_001601F8) = {
#include "data_inc/l02/D_L02_001601F8.inc"
};

u32 D_L02_00160328[2] DATA_SECTION(D_L02_00160328) = {0};

u32 D_L02_00160330[4] DATA_SECTION(D_L02_00160330) = {0};

u32 D_L02_00160340[] DATA_SECTION(D_L02_00160340) = {
#include "data_inc/l02/D_L02_00160340.inc"
};

u32 D_L02_0016048C[] DATA_SECTION(D_L02_0016048C) = {
#include "data_inc/l02/D_L02_0016048C.inc"
};

char D_L02_00160710[16] DATA_SECTION(D_L02_00160710) =
#include "data_inc/l02/D_L02_00160710.inc"
    ;

char D_L02_00160720[16] DATA_SECTION(D_L02_00160720) =
#include "data_inc/l02/D_L02_00160720.inc"
    ;

char D_L02_00160730[16] DATA_SECTION(D_L02_00160730) =
#include "data_inc/l02/D_L02_00160730.inc"
    ;

char D_L02_00160740[16] DATA_SECTION(D_L02_00160740) =
#include "data_inc/l02/D_L02_00160740.inc"
    ;

char D_L02_00160750[] DATA_SECTION(D_L02_00160750) =
#include "data_inc/l02/D_L02_00160750.inc"
    ;

char D_L02_00160760[16] DATA_SECTION(D_L02_00160760) =
#include "data_inc/l02/D_L02_00160760.inc"
    ;

char D_L02_00160770[16] DATA_SECTION(D_L02_00160770) =
#include "data_inc/l02/D_L02_00160770.inc"
    ;

char D_L02_00160780[16] DATA_SECTION(D_L02_00160780) =
#include "data_inc/l02/D_L02_00160780.inc"
    ;

char D_L02_00160790[16] DATA_SECTION(D_L02_00160790) =
#include "data_inc/l02/D_L02_00160790.inc"
    ;

u32 D_L02_001607A0[] DATA_SECTION(D_L02_001607A0) = {
#include "data_inc/l02/D_L02_001607A0.inc"
};

u32 textured_quad_packet_header_template[] DATA_SECTION(D_L02_00160A20) = {
#include "data_inc/l02/D_L02_00160A20.inc"
};

char D_L02_00160C88[8] DATA_SECTION(D_L02_00160C88) =
#include "data_inc/l02/D_L02_00160C88.inc"
    ;

u32 D_L02_00160C90[] DATA_SECTION(D_L02_00160C90) = {
#include "data_inc/l02/D_L02_00160C90.inc"
};

char D_L02_00160CA0[8] DATA_SECTION(D_L02_00160CA0) =
#include "data_inc/l02/D_L02_00160CA0.inc"
    ;

char D_L02_00160CA8[8] DATA_SECTION(D_L02_00160CA8) =
#include "data_inc/l02/D_L02_00160CA8.inc"
    ;

char D_L02_00160CB0[] DATA_SECTION(D_L02_00160CB0) =
#include "data_inc/l02/D_L02_00160CB0.inc"
    ;

u32 D_L02_00160CB8[] DATA_SECTION(D_L02_00160CB8) = {
#include "data_inc/l02/D_L02_00160CB8.inc"
};

char D_L02_00160CD0[8] DATA_SECTION(D_L02_00160CD0) =
#include "data_inc/l02/D_L02_00160CD0.inc"
    ;

char D_L02_00160CD8[8] DATA_SECTION(D_L02_00160CD8) =
#include "data_inc/l02/D_L02_00160CD8.inc"
    ;

char D_L02_00160CE0[8] DATA_SECTION(D_L02_00160CE0) =
#include "data_inc/l02/D_L02_00160CE0.inc"
    ;

char D_L02_00160CE8[8] DATA_SECTION(D_L02_00160CE8) =
#include "data_inc/l02/D_L02_00160CE8.inc"
    ;

char D_L02_00160CF0[8] DATA_SECTION(D_L02_00160CF0) =
#include "data_inc/l02/D_L02_00160CF0.inc"
    ;

char D_L02_00160CF8[8] DATA_SECTION(D_L02_00160CF8) =
#include "data_inc/l02/D_L02_00160CF8.inc"
    ;

char D_L02_00160D00[] DATA_SECTION(D_L02_00160D00) =
#include "data_inc/l02/D_L02_00160D00.inc"
    ;

u32 D_L02_00160D08[] DATA_SECTION(D_L02_00160D08) = {
#include "data_inc/l02/D_L02_00160D08.inc"
};

u32 D_L02_00160D20[] DATA_SECTION(D_L02_00160D20) = {
#include "data_inc/l02/D_L02_00160D20.inc"
};

char D_L02_00160D30[8] DATA_SECTION(D_L02_00160D30) =
#include "data_inc/l02/D_L02_00160D30.inc"
    ;

u32 D_L02_00160D38[] DATA_SECTION(D_L02_00160D38) = {
#include "data_inc/l02/D_L02_00160D38.inc"
};

char D_L02_00160D50[8] DATA_SECTION(D_L02_00160D50) =
#include "data_inc/l02/D_L02_00160D50.inc"
    ;

u32 D_L02_00160D58[] DATA_SECTION(D_L02_00160D58) = {
#include "data_inc/l02/D_L02_00160D58.inc"
};

u32 D_L02_00160D68[] DATA_SECTION(D_L02_00160D68) = {
#include "data_inc/l02/D_L02_00160D68.inc"
};

char D_L02_00160D78[8] DATA_SECTION(D_L02_00160D78) =
#include "data_inc/l02/D_L02_00160D78.inc"
    ;

u32 D_L02_00160D80[] DATA_SECTION(D_L02_00160D80) = {
#include "data_inc/l02/D_L02_00160D80.inc"
};

u32 D_L02_00160D98[2] DATA_SECTION(D_L02_00160D98) = {0};

char D_L02_00160DA0[8] DATA_SECTION(D_L02_00160DA0) =
#include "data_inc/l02/D_L02_00160DA0.inc"
    ;

u32 D_L02_00160DA8[] DATA_SECTION(D_L02_00160DA8) = {
#include "data_inc/l02/D_L02_00160DA8.inc"
};

char D_L02_00160DC0[16] DATA_SECTION(D_L02_00160DC0) =
#include "data_inc/l02/D_L02_00160DC0.inc"
    ;

char D_L02_00160DD0[16] DATA_SECTION(D_L02_00160DD0) =
#include "data_inc/l02/D_L02_00160DD0.inc"
    ;

char D_L02_00160DE0[16] DATA_SECTION(D_L02_00160DE0) =
#include "data_inc/l02/D_L02_00160DE0.inc"
    ;

char D_L02_00160DF0[16] DATA_SECTION(D_L02_00160DF0) =
#include "data_inc/l02/D_L02_00160DF0.inc"
    ;

char D_L02_00160E00[16] DATA_SECTION(D_L02_00160E00) =
#include "data_inc/l02/D_L02_00160E00.inc"
    ;

char D_L02_00160E10[16] DATA_SECTION(D_L02_00160E10) =
#include "data_inc/l02/D_L02_00160E10.inc"
    ;

char D_L02_00160E20[16] DATA_SECTION(D_L02_00160E20) =
#include "data_inc/l02/D_L02_00160E20.inc"
    ;

char D_L02_00160E30[16] DATA_SECTION(D_L02_00160E30) =
#include "data_inc/l02/D_L02_00160E30.inc"
    ;

char D_L02_00160E40[16] DATA_SECTION(D_L02_00160E40) =
#include "data_inc/l02/D_L02_00160E40.inc"
    ;

char D_L02_00160E50[16] DATA_SECTION(D_L02_00160E50) =
#include "data_inc/l02/D_L02_00160E50.inc"
    ;

char D_L02_00160E60[16] DATA_SECTION(D_L02_00160E60) =
#include "data_inc/l02/D_L02_00160E60.inc"
    ;

char D_L02_00160E70[16] DATA_SECTION(D_L02_00160E70) =
#include "data_inc/l02/D_L02_00160E70.inc"
    ;

char D_L02_00160E80[16] DATA_SECTION(D_L02_00160E80) =
#include "data_inc/l02/D_L02_00160E80.inc"
    ;

char D_L02_00160E90[16] DATA_SECTION(D_L02_00160E90) =
#include "data_inc/l02/D_L02_00160E90.inc"
    ;

char D_L02_00160EA0[16] DATA_SECTION(D_L02_00160EA0) =
#include "data_inc/l02/D_L02_00160EA0.inc"
    ;

char D_L02_00160EB0[16] DATA_SECTION(D_L02_00160EB0) =
#include "data_inc/l02/D_L02_00160EB0.inc"
    ;

char D_L02_00160EC0[8] DATA_SECTION(D_L02_00160EC0) =
#include "data_inc/l02/D_L02_00160EC0.inc"
    ;

char D_L02_00160EC8[] DATA_SECTION(D_L02_00160EC8) =
#include "data_inc/l02/D_L02_00160EC8.inc"
    ;

char D_L02_00160ED8[] DATA_SECTION(D_L02_00160ED8) =
#include "data_inc/l02/D_L02_00160ED8.inc"
    ;

char D_L02_00160EE0[16] DATA_SECTION(D_L02_00160EE0) =
#include "data_inc/l02/D_L02_00160EE0.inc"
    ;

char D_L02_00160EF0[8] DATA_SECTION(D_L02_00160EF0) =
#include "data_inc/l02/D_L02_00160EF0.inc"
    ;

char D_L02_00160EF8[8] DATA_SECTION(D_L02_00160EF8) =
#include "data_inc/l02/D_L02_00160EF8.inc"
    ;

char D_L02_00160F00[8] DATA_SECTION(D_L02_00160F00) =
#include "data_inc/l02/D_L02_00160F00.inc"
    ;

u32 D_L02_00160F08[] DATA_SECTION(D_L02_00160F08) = {
#include "data_inc/l02/D_L02_00160F08.inc"
};

char D_L02_00160F20[8] DATA_SECTION(D_L02_00160F20) =
#include "data_inc/l02/D_L02_00160F20.inc"
    ;

u32 D_L02_00160F28[] DATA_SECTION(D_L02_00160F28) = {
#include "data_inc/l02/D_L02_00160F28.inc"
};

u32 D_L02_00160F80[] DATA_SECTION(D_L02_00160F80) = {
#include "data_inc/l02/D_L02_00160F80.inc"
};

u16 l02_packet[] DATA_SECTION(D_L02_00161240) = {
#include "data_inc/l02/D_L02_00161240.inc"
};

u16 D_L02_00161316[5] DATA_SECTION(D_L02_00161316) = {0};

u32 scaled_table_header_first_word DATA_SECTION(D_L02_00161320) =
#include "data_inc/l02/D_L02_00161320.inc"
    ;

u32 scaled_table_header_second_word DATA_SECTION(D_L02_00161324) =
#include "data_inc/l02/D_L02_00161324.inc"
    ;

u32 scaled_table_header_third_word DATA_SECTION(D_L02_00161328) = 0;

u32 scaled_table_header_final_word[] DATA_SECTION(D_L02_0016132C) = {
#include "data_inc/l02/D_L02_0016132C.inc"
};

u32 quad_texture_state[2] DATA_SECTION(D_L02_00161370) = {0};

u32 textured_grid_saved_fog_near_distance DATA_SECTION(D_L02_00161378) = 0;

u32 textured_grid_saved_fog_far_distance DATA_SECTION(D_L02_0016137C) = 0;

u32 textured_grid_saved_fog_near_intensity DATA_SECTION(D_L02_00161380) = 0;

u32 textured_grid_saved_fog_far_intensity[] DATA_SECTION(D_L02_00161384) = {
#include "data_inc/l02/D_L02_00161384.inc"
};

u16 D_L02_00161414 DATA_SECTION(D_L02_00161414) = 0;

u8 D_L02_00161416 DATA_SECTION(D_L02_00161416) = 0;

u8 D_L02_00161417[] DATA_SECTION(D_L02_00161417) = {
#include "data_inc/l02/D_L02_00161417.inc"
};

u8 D_L02_00161514 DATA_SECTION(D_L02_00161514) = 0;

u8 D_L02_00161515 DATA_SECTION(D_L02_00161515) = 0;

u8 D_L02_00161516 DATA_SECTION(D_L02_00161516) =
#include "data_inc/l02/D_L02_00161516.inc"
    ;

u8 D_L02_00161517[] DATA_SECTION(D_L02_00161517) = {
#include "data_inc/l02/D_L02_00161517.inc"
};

u8 D_L02_00161614 DATA_SECTION(D_L02_00161614) = 0;

u8 D_L02_00161615 DATA_SECTION(D_L02_00161615) = 0;

u8 D_L02_00161616 DATA_SECTION(D_L02_00161616) = 0;

u8 D_L02_00161617 DATA_SECTION(D_L02_00161617) = 0;

u8 D_L02_00161618 DATA_SECTION(D_L02_00161618) =
#include "data_inc/l02/D_L02_00161618.inc"
    ;

u8 D_L02_00161619[] DATA_SECTION(D_L02_00161619) = {
#include "data_inc/l02/D_L02_00161619.inc"
};

u8 D_L02_00161714 DATA_SECTION(D_L02_00161714) =
#include "data_inc/l02/D_L02_00161714.inc"
    ;

u8 D_L02_00161715[2] DATA_SECTION(D_L02_00161715) = {0};

u8 D_L02_00161717 DATA_SECTION(D_L02_00161717) = 0;

u8 D_L02_00161718 DATA_SECTION(D_L02_00161718) = 0;

u8 D_L02_00161719 DATA_SECTION(D_L02_00161719) = 0;

u8 D_L02_0016171A[] DATA_SECTION(D_L02_0016171A) = {
#include "data_inc/l02/D_L02_0016171A.inc"
};

u8 D_L02_00161815 DATA_SECTION(D_L02_00161815) = 0;

u8 D_L02_00161816 DATA_SECTION(D_L02_00161816) = 0;

u8 D_L02_00161817 DATA_SECTION(D_L02_00161817) =
#include "data_inc/l02/D_L02_00161817.inc"
    ;

u8 D_L02_00161818 DATA_SECTION(D_L02_00161818) =
#include "data_inc/l02/D_L02_00161818.inc"
    ;

u8 D_L02_00161819 DATA_SECTION(D_L02_00161819) =
#include "data_inc/l02/D_L02_00161819.inc"
    ;

u8 D_L02_0016181A[] DATA_SECTION(D_L02_0016181A) = {
#include "data_inc/l02/D_L02_0016181A.inc"
};

u8 D_L02_00161917 DATA_SECTION(D_L02_00161917) =
#include "data_inc/l02/D_L02_00161917.inc"
    ;

u8 D_L02_00161918 DATA_SECTION(D_L02_00161918) = 0;

u8 D_L02_00161919[] DATA_SECTION(D_L02_00161919) = {
#include "data_inc/l02/D_L02_00161919.inc"
};

char sand_shark_vars_b58_init[8] DATA_SECTION(D_L02_00161990) =
#include "data_inc/l02/D_L02_00161990.inc"
    ;

float sand_shark_death_knockback_vertical_speed_gp DATA_SECTION(D_L02_00161998) =
#include "data_inc/l02/D_L02_00161998.inc"
    ;

float sand_shark_death_knockback_horizontal_speed_gp[] DATA_SECTION(D_L02_0016199C) = {
#include "data_inc/l02/D_L02_0016199C.inc"
};

float sand_shark_death_knockback_gravity_gp DATA_SECTION(D_L02_001619A4) =
#include "data_inc/l02/D_L02_001619A4.inc"
    ;

float sand_shark_death_knockback_horizontal_speed_approach_rate_gp DATA_SECTION(D_L02_001619A8) =
#include "data_inc/l02/D_L02_001619A8.inc"
    ;

float sand_shark_sink_depth DATA_SECTION(D_L02_001619AC) =
#include "data_inc/l02/D_L02_001619AC.inc"
    ;

float sand_shark_burst_rise_min DATA_SECTION(D_L02_001619B0) =
#include "data_inc/l02/D_L02_001619B0.inc"
    ;

float sand_shark_burst_rise_max DATA_SECTION(D_L02_001619B4) =
#include "data_inc/l02/D_L02_001619B4.inc"
    ;

float sand_shark_burst_end_rise_min DATA_SECTION(D_L02_001619B8) =
#include "data_inc/l02/D_L02_001619B8.inc"
    ;

float sand_shark_burst_end_rise_max DATA_SECTION(D_L02_001619BC) =
#include "data_inc/l02/D_L02_001619BC.inc"
    ;

u32 sand_shark_burst_spread_min DATA_SECTION(D_L02_001619C0) = 0;

float sand_shark_burst_spread_max DATA_SECTION(D_L02_001619C4) =
#include "data_inc/l02/D_L02_001619C4.inc"
    ;

float sand_shark_burst_start_scale DATA_SECTION(D_L02_001619C8) =
#include "data_inc/l02/D_L02_001619C8.inc"
    ;

float sand_shark_burst_end_scale DATA_SECTION(D_L02_001619CC) =
#include "data_inc/l02/D_L02_001619CC.inc"
    ;

u32 sand_shark_burst_life_min DATA_SECTION(D_L02_001619D0) =
#include "data_inc/l02/D_L02_001619D0.inc"
    ;

char sand_shark_burst_life_max[4] DATA_SECTION(D_L02_001619D4) =
#include "data_inc/l02/D_L02_001619D4.inc"
    ;

u32 sand_shark_burst_stage2_min DATA_SECTION(D_L02_001619D8) =
#include "data_inc/l02/D_L02_001619D8.inc"
    ;

u32 sand_shark_burst_stage2_max DATA_SECTION(D_L02_001619DC) =
#include "data_inc/l02/D_L02_001619DC.inc"
    ;

char sand_shark_burst_stage3_min[4] DATA_SECTION(D_L02_001619E0) =
#include "data_inc/l02/D_L02_001619E0.inc"
    ;

char sand_shark_burst_stage3_max[4] DATA_SECTION(D_L02_001619E4) =
#include "data_inc/l02/D_L02_001619E4.inc"
    ;

u32 l02_sand_shark_radial_particle_initial_color DATA_SECTION(D_L02_001619E8) =
#include "data_inc/l02/D_L02_001619E8.inc"
    ;

u32 l02_sand_shark_radial_particle_secondary_color DATA_SECTION(D_L02_001619EC) =
#include "data_inc/l02/D_L02_001619EC.inc"
    ;

u32 l02_sand_shark_radial_particle_header_selector DATA_SECTION(D_L02_001619F0) =
#include "data_inc/l02/D_L02_001619F0.inc"
    ;

float sand_shark_trail_rise_min DATA_SECTION(D_L02_001619F4) =
#include "data_inc/l02/D_L02_001619F4.inc"
    ;

float sand_shark_trail_rise_max DATA_SECTION(D_L02_001619F8) =
#include "data_inc/l02/D_L02_001619F8.inc"
    ;

float sand_shark_trail_end_rise_min DATA_SECTION(D_L02_001619FC) =
#include "data_inc/l02/D_L02_001619FC.inc"
    ;

float sand_shark_trail_end_rise_max DATA_SECTION(D_L02_00161A00) =
#include "data_inc/l02/D_L02_00161A00.inc"
    ;

float sand_shark_trail_spread_min DATA_SECTION(D_L02_00161A04) =
#include "data_inc/l02/D_L02_00161A04.inc"
    ;

float sand_shark_trail_spread_max DATA_SECTION(D_L02_00161A08) =
#include "data_inc/l02/D_L02_00161A08.inc"
    ;

float sand_shark_trail_start_scale DATA_SECTION(D_L02_00161A0C) =
#include "data_inc/l02/D_L02_00161A0C.inc"
    ;

float sand_shark_trail_end_scale DATA_SECTION(D_L02_00161A10) =
#include "data_inc/l02/D_L02_00161A10.inc"
    ;

u32 sand_shark_trail_life_min DATA_SECTION(D_L02_00161A14) =
#include "data_inc/l02/D_L02_00161A14.inc"
    ;

u16 sand_shark_trail_life_max DATA_SECTION(D_L02_00161A18) =
#include "data_inc/l02/D_L02_00161A18.inc"
    ;

u16 D_L02_00161A1A DATA_SECTION(D_L02_00161A1A) = 0;

u32 sand_shark_trail_stage2_min DATA_SECTION(D_L02_00161A1C) =
#include "data_inc/l02/D_L02_00161A1C.inc"
    ;

char sand_shark_trail_stage2_max[4] DATA_SECTION(D_L02_00161A20) =
#include "data_inc/l02/D_L02_00161A20.inc"
    ;

u32 sand_shark_trail_stage3_min DATA_SECTION(D_L02_00161A24) =
#include "data_inc/l02/D_L02_00161A24.inc"
    ;

u32 sand_shark_trail_stage3_max DATA_SECTION(D_L02_00161A28) =
#include "data_inc/l02/D_L02_00161A28.inc"
    ;

float l02_sand_shark_single_particle_initial_color DATA_SECTION(D_L02_00161A2C) =
#include "data_inc/l02/D_L02_00161A2C.inc"
    ;

u32 l02_sand_shark_single_particle_secondary_color DATA_SECTION(D_L02_00161A30) =
#include "data_inc/l02/D_L02_00161A30.inc"
    ;

u32 l02_sand_shark_single_particle_header_selector DATA_SECTION(D_L02_00161A34) =
#include "data_inc/l02/D_L02_00161A34.inc"
    ;

u32 sand_shark_updates_disabled[2] DATA_SECTION(D_L02_00161A38) = {0};

u32 sand_shark_spawn_d0_record[] DATA_SECTION(D_L02_00161A40) = {
#include "data_inc/l02/D_L02_00161A40.inc"
};

float sand_shark_dust_point_origin[] DATA_SECTION(D_L02_00161A50) = {
#include "data_inc/l02/D_L02_00161A50.inc"
};

float sand_shark_dust_endpoint_size_scale_gp DATA_SECTION(D_L02_00161A60) =
#include "data_inc/l02/D_L02_00161A60.inc"
    ;

float sand_shark_dust_rise_speed[] DATA_SECTION(D_L02_00161A64) = {
#include "data_inc/l02/D_L02_00161A64.inc"
};

float sand_shark_dust_puff_size DATA_SECTION(D_L02_00161A6C) =
#include "data_inc/l02/D_L02_00161A6C.inc"
    ;

u32 sand_shark_dust_puff_ticks DATA_SECTION(D_L02_00161A70) = 0;

float sand_shark_puff_start_color DATA_SECTION(D_L02_00161A74) =
#include "data_inc/l02/D_L02_00161A74.inc"
    ;

char sand_shark_puff_end_color[] DATA_SECTION(D_L02_00161A78) =
#include "data_inc/l02/D_L02_00161A78.inc"
    ;

char l02_sand_shark_dust_segment_2_3_puff_count[4] DATA_SECTION(D_L02_00161A7C) =
#include "data_inc/l02/D_L02_00161A7C.inc"
    ;

char l02_sand_shark_dust_segment_0_1_puff_count[4] DATA_SECTION(D_L02_00161A80) =
#include "data_inc/l02/D_L02_00161A80.inc"
    ;

u32 l02_sand_shark_dust_segments_4_5_and_6_7_puff_count DATA_SECTION(D_L02_00161A84) =
#include "data_inc/l02/D_L02_00161A84.inc"
    ;

u32 l02_sand_shark_dust_segment_8_9_puff_count[] DATA_SECTION(D_L02_00161A88) = {
#include "data_inc/l02/D_L02_00161A88.inc"
};

float aridia_bot_death_knock_speed DATA_SECTION(D_L02_00161AF4) =
#include "data_inc/l02/D_L02_00161AF4.inc"
    ;

float aridia_bot_death_knock_lift DATA_SECTION(D_L02_00161AF8) =
#include "data_inc/l02/D_L02_00161AF8.inc"
    ;

float aridia_bot_flinch_knock_speed DATA_SECTION(D_L02_00161AFC) =
#include "data_inc/l02/D_L02_00161AFC.inc"
    ;

float aridia_bot_flinch_knock_lift DATA_SECTION(D_L02_00161B00) =
#include "data_inc/l02/D_L02_00161B00.inc"
    ;

float constructorbot_death_knockback_horizontal_speed_approach_rate_gp DATA_SECTION(D_L02_00161B04) =
#include "data_inc/l02/D_L02_00161B04.inc"
    ;

float constructorbot_hit_knockback_horizontal_speed_approach_rate_gp[] DATA_SECTION(D_L02_00161B08) = {
#include "data_inc/l02/D_L02_00161B08.inc"
};

float constructorbot_attack_shot_nominal_length_gp DATA_SECTION(D_L02_00161B10) =
#include "data_inc/l02/D_L02_00161B10.inc"
    ;

float constructorbot_gravity_gp DATA_SECTION(D_L02_00161B14) =
#include "data_inc/l02/D_L02_00161B14.inc"
    ;

u16 aridia_bot_spray_color DATA_SECTION(D_L02_00161B18) =
#include "data_inc/l02/D_L02_00161B18.inc"
    ;

u16 D_L02_00161B1A[] DATA_SECTION(D_L02_00161B1A) = {
#include "data_inc/l02/D_L02_00161B1A.inc"
};

char l02_constructorbot_wake_spray_frame_count_min[4] DATA_SECTION(D_L02_00161B20) =
#include "data_inc/l02/D_L02_00161B20.inc"
    ;

char l02_constructorbot_wake_spray_frame_count_max[4] DATA_SECTION(D_L02_00161B24) =
#include "data_inc/l02/D_L02_00161B24.inc"
    ;

float aridia_bot_spray_spread DATA_SECTION(D_L02_00161B28) =
#include "data_inc/l02/D_L02_00161B28.inc"
    ;

float constructorbot_knockback_horizontal_target_speed_gp DATA_SECTION(D_L02_00161B2C) =
#include "data_inc/l02/D_L02_00161B2C.inc"
    ;

u32 l02_tresspasser_pad_tool_equipped_glow_color DATA_SECTION(D_L02_00161B30) =
#include "data_inc/l02/D_L02_00161B30.inc"
    ;

u32 l02_tresspasser_pad_without_tool_glow_color DATA_SECTION(D_L02_00161B34) =
#include "data_inc/l02/D_L02_00161B34.inc"
    ;

u32 l02_tresspasser_pad_no_ground_contact_glow_color DATA_SECTION(D_L02_00161B38) =
#include "data_inc/l02/D_L02_00161B38.inc"
    ;

u32 trespasser_backdrop_uv_0 DATA_SECTION(D_L02_00161B3C) = 0;

u32 trespasser_backdrop_uv_1 DATA_SECTION(D_L02_00161B40) =
#include "data_inc/l02/D_L02_00161B40.inc"
    ;

u32 trespasser_backdrop_uv_2 DATA_SECTION(D_L02_00161B44) =
#include "data_inc/l02/D_L02_00161B44.inc"
    ;

u32 trespasser_backdrop_uv_3 DATA_SECTION(D_L02_00161B48) =
#include "data_inc/l02/D_L02_00161B48.inc"
    ;

u32 trespasser_arrow_hit_uv_0 DATA_SECTION(D_L02_00161B4C) =
#include "data_inc/l02/D_L02_00161B4C.inc"
    ;

u32 trespasser_arrow_hit_uv_1 DATA_SECTION(D_L02_00161B50) = 0;

u32 trespasser_arrow_hit_uv_2 DATA_SECTION(D_L02_00161B54) =
#include "data_inc/l02/D_L02_00161B54.inc"
    ;

u32 trespasser_arrow_hit_uv_3 DATA_SECTION(D_L02_00161B58) =
#include "data_inc/l02/D_L02_00161B58.inc"
    ;

u32 trespasser_arrow_active_uv_0 DATA_SECTION(D_L02_00161B5C) =
#include "data_inc/l02/D_L02_00161B5C.inc"
    ;

u32 trespasser_arrow_active_uv_1 DATA_SECTION(D_L02_00161B60) =
#include "data_inc/l02/D_L02_00161B60.inc"
    ;

u32 trespasser_arrow_active_uv_2 DATA_SECTION(D_L02_00161B64) =
#include "data_inc/l02/D_L02_00161B64.inc"
    ;

u32 trespasser_arrow_active_uv_3 DATA_SECTION(D_L02_00161B68) =
#include "data_inc/l02/D_L02_00161B68.inc"
    ;

u32 trespasser_arrow_idle_uv_0 DATA_SECTION(D_L02_00161B6C) =
#include "data_inc/l02/D_L02_00161B6C.inc"
    ;

u32 trespasser_arrow_idle_uv_1 DATA_SECTION(D_L02_00161B70) =
#include "data_inc/l02/D_L02_00161B70.inc"
    ;

u32 trespasser_arrow_idle_uv_2 DATA_SECTION(D_L02_00161B74) =
#include "data_inc/l02/D_L02_00161B74.inc"
    ;

u32 trespasser_arrow_idle_uv_3 DATA_SECTION(D_L02_00161B78) =
#include "data_inc/l02/D_L02_00161B78.inc"
    ;

u32 tresspasser_radial_strip_scrolling_first_vertex_uv_base_gp DATA_SECTION(D_L02_00161B7C) =
#include "data_inc/l02/D_L02_00161B7C.inc"
    ;

u32 tresspasser_radial_strip_scrolling_second_vertex_uv_base_gp DATA_SECTION(D_L02_00161B80) =
#include "data_inc/l02/D_L02_00161B80.inc"
    ;

u32 tresspasser_radial_strip_scrolling_third_vertex_uv_base_gp DATA_SECTION(D_L02_00161B84) =
#include "data_inc/l02/D_L02_00161B84.inc"
    ;

u32 tresspasser_radial_strip_scrolling_fourth_vertex_uv_base_gp DATA_SECTION(D_L02_00161B88) = 0;

u32 tresspasser_radial_strip_fixed_first_vertex_uv_gp DATA_SECTION(D_L02_00161B8C) =
#include "data_inc/l02/D_L02_00161B8C.inc"
    ;

u32 tresspasser_radial_strip_fixed_second_vertex_uv_gp DATA_SECTION(D_L02_00161B90) =
#include "data_inc/l02/D_L02_00161B90.inc"
    ;

u32 tresspasser_radial_strip_fixed_third_vertex_uv_gp DATA_SECTION(D_L02_00161B94) =
#include "data_inc/l02/D_L02_00161B94.inc"
    ;

u32 tresspasser_radial_strip_fixed_fourth_vertex_uv_gp DATA_SECTION(D_L02_00161B98) =
#include "data_inc/l02/D_L02_00161B98.inc"
    ;

u32 trespasser_arc_uv_0 DATA_SECTION(D_L02_00161B9C) =
#include "data_inc/l02/D_L02_00161B9C.inc"
    ;

u32 trespasser_arc_uv_1 DATA_SECTION(D_L02_00161BA0) =
#include "data_inc/l02/D_L02_00161BA0.inc"
    ;

u32 trespasser_arc_uv_2 DATA_SECTION(D_L02_00161BA4) =
#include "data_inc/l02/D_L02_00161BA4.inc"
    ;

u32 trespasser_arc_uv_3 DATA_SECTION(D_L02_00161BA8) =
#include "data_inc/l02/D_L02_00161BA8.inc"
    ;

u32 l02_tresspasser_puzzle_texture_index_offset[] DATA_SECTION(D_L02_00161BAC) = {
#include "data_inc/l02/D_L02_00161BAC.inc"
};

char tresspasser_third_ring_arc_second_boundary_radius_gp[4] DATA_SECTION(D_L02_00161BC0) =
#include "data_inc/l02/D_L02_00161BC0.inc"
    ;

char tresspasser_third_ring_arc_first_boundary_radius_gp[4] DATA_SECTION(D_L02_00161BC4) =
#include "data_inc/l02/D_L02_00161BC4.inc"
    ;

char tresspasser_third_ring_arrow_distance_gp[4] DATA_SECTION(D_L02_00161BC8) =
#include "data_inc/l02/D_L02_00161BC8.inc"
    ;

char tresspasser_second_ring_arc_second_boundary_radius_gp[4] DATA_SECTION(D_L02_00161BCC) =
#include "data_inc/l02/D_L02_00161BCC.inc"
    ;

char tresspasser_second_ring_arc_first_boundary_radius_gp[4] DATA_SECTION(D_L02_00161BD0) =
#include "data_inc/l02/D_L02_00161BD0.inc"
    ;

char tresspasser_second_ring_arrow_distance_gp[4] DATA_SECTION(D_L02_00161BD4) =
#include "data_inc/l02/D_L02_00161BD4.inc"
    ;

u32 tresspasser_first_ring_arc_second_boundary_radius_gp DATA_SECTION(D_L02_00161BD8) =
#include "data_inc/l02/D_L02_00161BD8.inc"
    ;

u32 tresspasser_first_ring_arc_first_boundary_radius_gp DATA_SECTION(D_L02_00161BDC) =
#include "data_inc/l02/D_L02_00161BDC.inc"
    ;

u32 tresspasser_first_ring_arrow_distance_gp DATA_SECTION(D_L02_00161BE0) =
#include "data_inc/l02/D_L02_00161BE0.inc"
    ;

char tresspasser_marker_arc_second_boundary_radius_gp[4] DATA_SECTION(D_L02_00161BE4) =
#include "data_inc/l02/D_L02_00161BE4.inc"
    ;

char tresspasser_marker_arc_first_boundary_radius_gp[4] DATA_SECTION(D_L02_00161BE8) =
#include "data_inc/l02/D_L02_00161BE8.inc"
    ;

char tresspasser_unintercepted_strip_endpoint_distance_gp[4] DATA_SECTION(D_L02_00161BEC) =
#include "data_inc/l02/D_L02_00161BEC.inc"
    ;

float trespasser_beam_scroll_speed DATA_SECTION(D_L02_00161BF0) =
#include "data_inc/l02/D_L02_00161BF0.inc"
    ;

u16 tresspasser_radial_strip_texture_index_gp[] DATA_SECTION(D_L02_00161BF4) = {
#include "data_inc/l02/D_L02_00161BF4.inc"
};

u16 D_L02_00161C1A DATA_SECTION(D_L02_00161C1A) =
#include "data_inc/l02/D_L02_00161C1A.inc"
    ;

float D_L02_00161C1C[] DATA_SECTION(D_L02_00161C1C) = {
#include "data_inc/l02/D_L02_00161C1C.inc"
};

u32 trespasser_backdrop_color[] DATA_SECTION(D_L02_00161C24) = {
#include "data_inc/l02/D_L02_00161C24.inc"
};

u32 trespasser_arrow_color DATA_SECTION(D_L02_00161C2C) =
#include "data_inc/l02/D_L02_00161C2C.inc"
    ;

u32 tresspasser_selected_ring_base_color_gp DATA_SECTION(D_L02_00161C30) =
#include "data_inc/l02/D_L02_00161C30.inc"
    ;

u32 tresspasser_unselected_ring_color_gp DATA_SECTION(D_L02_00161C34) = 0;

u32 tresspasser_arrow_unused_argument_gp DATA_SECTION(D_L02_00161C38) =
#include "data_inc/l02/D_L02_00161C38.inc"
    ;

u32 tresspasser_default_radial_strip_color_gp DATA_SECTION(D_L02_00161C3C) =
#include "data_inc/l02/D_L02_00161C3C.inc"
    ;

u32 tresspasser_reached_marker_strip_color_gp DATA_SECTION(D_L02_00161C40) =
#include "data_inc/l02/D_L02_00161C40.inc"
    ;

u32 tresspasser_reverse_radial_strip_color_gp[] DATA_SECTION(D_L02_00161C44) = {
#include "data_inc/l02/D_L02_00161C44.inc"
};

u32 tresspasser_unreached_marker_arc_flag_clear_color_gp DATA_SECTION(D_L02_00161C4C) =
#include "data_inc/l02/D_L02_00161C4C.inc"
    ;

u32 tresspasser_unreached_marker_arc_flag_set_color_gp DATA_SECTION(D_L02_00161C50) =
#include "data_inc/l02/D_L02_00161C50.inc"
    ;

u32 tresspasser_reached_marker_arc_color_gp[] DATA_SECTION(D_L02_00161C54) = {
#include "data_inc/l02/D_L02_00161C54.inc"
};

float aridia_elevator_stop_offset[] DATA_SECTION(D_L02_00161C60) = {
#include "data_inc/l02/D_L02_00161C60.inc"
};

float aridia_elevator_max_speed DATA_SECTION(D_L02_00161C6C) =
#include "data_inc/l02/D_L02_00161C6C.inc"
    ;

float aridia_elevator_accel[] DATA_SECTION(D_L02_00161C70) = {
#include "data_inc/l02/D_L02_00161C70.inc"
};

float aridia_elevator_ring_spacing DATA_SECTION(D_L02_00161C78) =
#include "data_inc/l02/D_L02_00161C78.inc"
    ;

float aridia_elevator_ring_radius DATA_SECTION(D_L02_00161C7C) =
#include "data_inc/l02/D_L02_00161C7C.inc"
    ;

float aridia_elevator_ring_half_height DATA_SECTION(D_L02_00161C80) =
#include "data_inc/l02/D_L02_00161C80.inc"
    ;

u32 level02_elevator_ring_blend_color_a_selector DATA_SECTION(D_L02_00161C84) = 0;

u32 level02_elevator_ring_blend_color_b_selector DATA_SECTION(D_L02_00161C88) =
#include "data_inc/l02/D_L02_00161C88.inc"
    ;

u32 level02_elevator_ring_blend_alpha_selector DATA_SECTION(D_L02_00161C8C) = 0;

u32 level02_elevator_ring_blend_color_d_selector DATA_SECTION(D_L02_00161C90) =
#include "data_inc/l02/D_L02_00161C90.inc"
    ;

char level02_elevator_ring_zero_speed_color[] DATA_SECTION(D_L02_00161C94) =
#include "data_inc/l02/D_L02_00161C94.inc"
    ;

float level02_elevator_ring_max_speed_color[] DATA_SECTION(D_L02_00161C98) = {
#include "data_inc/l02/D_L02_00161C98.inc"
};

float aridia_elevator_ring_quad_angle DATA_SECTION(D_L02_00161CA0) =
#include "data_inc/l02/D_L02_00161CA0.inc"
    ;

float escalator_max_speed DATA_SECTION(D_L02_00161CA4) =
#include "data_inc/l02/D_L02_00161CA4.inc"
    ;

char escalator_reverse_delay[4] DATA_SECTION(D_L02_00161CA8) =
#include "data_inc/l02/D_L02_00161CA8.inc"
    ;

float escalator_accel DATA_SECTION(D_L02_00161CAC) =
#include "data_inc/l02/D_L02_00161CAC.inc"
    ;

u32 transport_pod_configured_rail_a_height_offset_gp DATA_SECTION(D_L02_00161CB0) = 0;

u32 transport_pod_configured_rail_b_height_offset_gp[3] DATA_SECTION(D_L02_00161CB4) = {0};

float transport_pod_max_speed DATA_SECTION(D_L02_00161CC0) =
#include "data_inc/l02/D_L02_00161CC0.inc"
    ;

float transport_pod_accel DATA_SECTION(D_L02_00161CC4) =
#include "data_inc/l02/D_L02_00161CC4.inc"
    ;

float transport_pod_rail_vertical_deceleration_gp DATA_SECTION(D_L02_00161CC8) =
#include "data_inc/l02/D_L02_00161CC8.inc"
    ;

float transport_pod_rail_rotation_degrees_per_height_unit_gp DATA_SECTION(D_L02_00161CCC) =
#include "data_inc/l02/D_L02_00161CCC.inc"
    ;

u32 transport_pod_rail_cycle_enabled_gp DATA_SECTION(D_L02_00161CD0) = 0;

u32 transport_pod_path_markers_enabled_gp DATA_SECTION(D_L02_00161CD4) = 0;

float transport_pod_camera_param_1 DATA_SECTION(D_L02_00161CD8) =
#include "data_inc/l02/D_L02_00161CD8.inc"
    ;

float transport_pod_camera_param_2 DATA_SECTION(D_L02_00161CDC) =
#include "data_inc/l02/D_L02_00161CDC.inc"
    ;

u32 transport_pod_camera_param_3 DATA_SECTION(D_L02_00161CE0) = 0;

float transport_pod_camera_param_4 DATA_SECTION(D_L02_00161CE4) =
#include "data_inc/l02/D_L02_00161CE4.inc"
    ;

char transport_pod_camera_param_5[8] DATA_SECTION(D_L02_00161CE8) =
#include "data_inc/l02/D_L02_00161CE8.inc"
    ;

u32 transport_pod_camera_param_6[2] DATA_SECTION(D_L02_00161CF0) = {0};

float crane_animation_speed_gp DATA_SECTION(D_L02_00161CF8) =
#include "data_inc/l02/D_L02_00161CF8.inc"
    ;

float rocket_launcher_shot_speed DATA_SECTION(D_L02_00161CFC) =
#include "data_inc/l02/D_L02_00161CFC.inc"
    ;

float rocket_launcher_yaw_acceleration_gp DATA_SECTION(D_L02_00161D00) =
#include "data_inc/l02/D_L02_00161D00.inc"
    ;

float rocket_launcher_max_yaw_speed_gp DATA_SECTION(D_L02_00161D04) =
#include "data_inc/l02/D_L02_00161D04.inc"
    ;

u32 l02_rocket_launcher_glow_blend_start_color DATA_SECTION(D_L02_00161D08) =
#include "data_inc/l02/D_L02_00161D08.inc"
    ;

u32 l02_rocket_launcher_glow_blend_end_color DATA_SECTION(D_L02_00161D0C) =
#include "data_inc/l02/D_L02_00161D0C.inc"
    ;

float rocket_launcher_shot_sound_distance_threshold_rate_gp DATA_SECTION(D_L02_00161D10) =
#include "data_inc/l02/D_L02_00161D10.inc"
    ;

float rocket_launcher_shot_sound_initial_distance_gp DATA_SECTION(D_L02_00161D14) =
#include "data_inc/l02/D_L02_00161D14.inc"
    ;

u32 rocket_launcher_shot_sound_0_scalar_full_distance_gp DATA_SECTION(D_L02_00161D18) = 0;

float rocket_launcher_shot_sound_0_scalar_zero_distance_gp DATA_SECTION(D_L02_00161D1C) =
#include "data_inc/l02/D_L02_00161D1C.inc"
    ;

float rocket_launcher_shot_sound_1_scalar_zero_distance_gp DATA_SECTION(D_L02_00161D20) =
#include "data_inc/l02/D_L02_00161D20.inc"
    ;

u32 rocket_launcher_shot_sound_1_scalar_full_distance_gp[] DATA_SECTION(D_L02_00161D24) = {
#include "data_inc/l02/D_L02_00161D24.inc"
};

u32 l02_sandshark_egg_effect_initial_color DATA_SECTION(D_L02_00161D2C) =
#include "data_inc/l02/D_L02_00161D2C.inc"
    ;

u32 l02_sandshark_egg_effect_color_endpoint[] DATA_SECTION(D_L02_00161D30) = {
#include "data_inc/l02/D_L02_00161D30.inc"
};

float versatarget_sparkle_lifetime DATA_SECTION(D_L02_00161D40) =
#include "data_inc/l02/D_L02_00161D40.inc"
    ;

u32 versatarget_sparkle_color DATA_SECTION(D_L02_00161D44) =
#include "data_inc/l02/D_L02_00161D44.inc"
    ;

float versatarget_sparkle_size DATA_SECTION(D_L02_00161D48) =
#include "data_inc/l02/D_L02_00161D48.inc"
    ;

float versatarget_sparkle_offset[] DATA_SECTION(D_L02_00161D4C) = {
#include "data_inc/l02/D_L02_00161D4C.inc"
};

u32 rocks_dust_initial_color DATA_SECTION(D_L02_00161D54) =
#include "data_inc/l02/D_L02_00161D54.inc"
    ;

u32 rocks_dust_secondary_color[] DATA_SECTION(D_L02_00161D58) = {
#include "data_inc/l02/D_L02_00161D58.inc"
};

u32 l02_rocks_debris_colors[] DATA_SECTION(D_L02_00161D60) = {
#include "data_inc/l02/D_L02_00161D60.inc"
};

char skids_agent_prop_offset[16] DATA_SECTION(D_L02_00161D70) =
#include "data_inc/l02/D_L02_00161D70.inc"
    ;

char skids_agent_dialogue_name[] DATA_SECTION(D_L02_00161D80) =
#include "data_inc/l02/D_L02_00161D80.inc"
    ;

u16 skid_mcmarx_dialogue_name[] DATA_SECTION(D_L02_00161D90) = {
#include "data_inc/l02/D_L02_00161D90.inc"
};

u16 D_L02_00161E1E DATA_SECTION(D_L02_00161E1E) =
#include "data_inc/l02/D_L02_00161E1E.inc"
    ;

u32 D_L02_00161E20[] DATA_SECTION(D_L02_00161E20) = {
#include "data_inc/l02/D_L02_00161E20.inc"
};

u32 D_L02_00161F40[] DATA_SECTION(D_L02_00161F40) = {
#include "data_inc/l02/D_L02_00161F40.inc"
};

u32 D_L02_00161F48[] DATA_SECTION(D_L02_00161F48) = {
#include "data_inc/l02/D_L02_00161F48.inc"
};

char aridia_projectile_color_r[4] DATA_SECTION(D_L02_00161FDC) =
#include "data_inc/l02/D_L02_00161FDC.inc"
    ;

char aridia_projectile_color_g[4] DATA_SECTION(D_L02_00161FE0) =
#include "data_inc/l02/D_L02_00161FE0.inc"
    ;

u32 aridia_projectile_color_b DATA_SECTION(D_L02_00161FE4) =
#include "data_inc/l02/D_L02_00161FE4.inc"
    ;

float shard_debris_vel_z_approach_rate DATA_SECTION(D_L02_00161FE8) =
#include "data_inc/l02/D_L02_00161FE8.inc"
    ;

u32 l02_rocket_projectile_particle_color_argb DATA_SECTION(D_L02_00161FEC) =
#include "data_inc/l02/D_L02_00161FEC.inc"
    ;

u8 shard_debris_head_color[] DATA_SECTION(D_L02_00161FF0) = {
#include "data_inc/l02/D_L02_00161FF0.inc"
};

u8 D_L02_00161FF3 DATA_SECTION(D_L02_00161FF3) =
#include "data_inc/l02/D_L02_00161FF3.inc"
    ;

float background_ship_1_speed[] DATA_SECTION(D_L02_00161FF4) = {
#include "data_inc/l02/D_L02_00161FF4.inc"
};

float background_ship_1_light_spin_rate DATA_SECTION(D_L02_00162000) =
#include "data_inc/l02/D_L02_00162000.inc"
    ;

u32 background_ship_1_light_color_off DATA_SECTION(D_L02_00162004) =
#include "data_inc/l02/D_L02_00162004.inc"
    ;

u32 background_ship_1_light_color_on DATA_SECTION(D_L02_00162008) =
#include "data_inc/l02/D_L02_00162008.inc"
    ;

float background_ship_1_debris_speed DATA_SECTION(D_L02_0016200C) =
#include "data_inc/l02/D_L02_0016200C.inc"
    ;

float background_ship_1_debris_lift DATA_SECTION(D_L02_00162010) =
#include "data_inc/l02/D_L02_00162010.inc"
    ;

float background_ship_1_first_spark_position_delta_scale_gp DATA_SECTION(D_L02_00162014) =
#include "data_inc/l02/D_L02_00162014.inc"
    ;

float background_ship_1_second_spark_position_delta_scale_gp DATA_SECTION(D_L02_00162018) =
#include "data_inc/l02/D_L02_00162018.inc"
    ;

float background_ship_1_spark_random_offset_radius_scale_gp DATA_SECTION(D_L02_0016201C) =
#include "data_inc/l02/D_L02_0016201C.inc"
    ;

u32 background_ship_1_spark_frame_count_random_span_gp DATA_SECTION(D_L02_00162020) =
#include "data_inc/l02/D_L02_00162020.inc"
    ;

u32 background_ship_1_spark_second_frame_count_base_gp DATA_SECTION(D_L02_00162024) =
#include "data_inc/l02/D_L02_00162024.inc"
    ;

u32 background_ship_1_spark_third_frame_count_base_gp DATA_SECTION(D_L02_00162028) =
#include "data_inc/l02/D_L02_00162028.inc"
    ;

float background_ship_1_spark_frame_count_variation_fraction_gp DATA_SECTION(D_L02_0016202C) =
#include "data_inc/l02/D_L02_0016202C.inc"
    ;

float background_ship_1_first_spark_fourth_component_range_start_gp DATA_SECTION(D_L02_00162030) =
#include "data_inc/l02/D_L02_00162030.inc"
    ;

float background_ship_1_first_spark_fourth_component_range_end_gp DATA_SECTION(D_L02_00162034) =
#include "data_inc/l02/D_L02_00162034.inc"
    ;

float background_ship_1_second_spark_fourth_component_range_start_gp DATA_SECTION(D_L02_00162038) =
#include "data_inc/l02/D_L02_00162038.inc"
    ;

float background_ship_1_second_spark_fourth_component_range_end_gp DATA_SECTION(D_L02_0016203C) =
#include "data_inc/l02/D_L02_0016203C.inc"
    ;

u32 background_ship_1_first_spark_color_tween_start_gp DATA_SECTION(D_L02_00162040) =
#include "data_inc/l02/D_L02_00162040.inc"
    ;

u32 background_ship_1_first_spark_color_tween_end_gp DATA_SECTION(D_L02_00162044) =
#include "data_inc/l02/D_L02_00162044.inc"
    ;

u32 background_ship_1_second_spark_color_tween_start_gp DATA_SECTION(D_L02_00162048) =
#include "data_inc/l02/D_L02_00162048.inc"
    ;

u32 background_ship_1_spark_end_color_b DATA_SECTION(D_L02_0016204C) =
#include "data_inc/l02/D_L02_0016204C.inc"
    ;

float background_ship_2_speed DATA_SECTION(D_L02_00162050) =
#include "data_inc/l02/D_L02_00162050.inc"
    ;

float background_ship_2_light_spin_rate DATA_SECTION(D_L02_00162054) =
#include "data_inc/l02/D_L02_00162054.inc"
    ;

u32 background_ship_2_light_color_off DATA_SECTION(D_L02_00162058) =
#include "data_inc/l02/D_L02_00162058.inc"
    ;

u32 background_ship_2_light_color_on DATA_SECTION(D_L02_0016205C) =
#include "data_inc/l02/D_L02_0016205C.inc"
    ;

float background_ship_2_debris_speed DATA_SECTION(D_L02_00162060) =
#include "data_inc/l02/D_L02_00162060.inc"
    ;

float background_ship_2_debris_lift DATA_SECTION(D_L02_00162064) =
#include "data_inc/l02/D_L02_00162064.inc"
    ;

float background_ship_2_first_spark_position_delta_scale_gp DATA_SECTION(D_L02_00162068) =
#include "data_inc/l02/D_L02_00162068.inc"
    ;

float background_ship_2_second_spark_position_delta_scale_gp DATA_SECTION(D_L02_0016206C) =
#include "data_inc/l02/D_L02_0016206C.inc"
    ;

float background_ship_2_spark_random_offset_radius_scale_gp DATA_SECTION(D_L02_00162070) =
#include "data_inc/l02/D_L02_00162070.inc"
    ;

u32 background_ship_2_spark_frame_count_random_span_gp DATA_SECTION(D_L02_00162074) =
#include "data_inc/l02/D_L02_00162074.inc"
    ;

u32 background_ship_2_spark_second_frame_count_base_gp DATA_SECTION(D_L02_00162078) =
#include "data_inc/l02/D_L02_00162078.inc"
    ;

u32 background_ship_2_spark_third_frame_count_base_gp DATA_SECTION(D_L02_0016207C) =
#include "data_inc/l02/D_L02_0016207C.inc"
    ;

float background_ship_2_spark_frame_count_variation_fraction_gp DATA_SECTION(D_L02_00162080) =
#include "data_inc/l02/D_L02_00162080.inc"
    ;

float background_ship_2_first_spark_fourth_component_range_start_gp DATA_SECTION(D_L02_00162084) =
#include "data_inc/l02/D_L02_00162084.inc"
    ;

float background_ship_2_first_spark_fourth_component_range_end_gp DATA_SECTION(D_L02_00162088) =
#include "data_inc/l02/D_L02_00162088.inc"
    ;

float background_ship_2_second_spark_fourth_component_range_start_gp DATA_SECTION(D_L02_0016208C) =
#include "data_inc/l02/D_L02_0016208C.inc"
    ;

float background_ship_2_second_spark_fourth_component_range_end_gp DATA_SECTION(D_L02_00162090) =
#include "data_inc/l02/D_L02_00162090.inc"
    ;

u32 background_ship_2_first_spark_color_tween_start_gp DATA_SECTION(D_L02_00162094) =
#include "data_inc/l02/D_L02_00162094.inc"
    ;

u32 background_ship_2_first_spark_color_tween_end_gp DATA_SECTION(D_L02_00162098) =
#include "data_inc/l02/D_L02_00162098.inc"
    ;

u32 background_ship_2_second_spark_color_tween_start_gp DATA_SECTION(D_L02_0016209C) =
#include "data_inc/l02/D_L02_0016209C.inc"
    ;

u32 background_ship_2_second_spark_color_tween_end_gp DATA_SECTION(D_L02_001620A0) =
#include "data_inc/l02/D_L02_001620A0.inc"
    ;

float background_ship_2_level_10_first_spark_position_delta_scale_gp DATA_SECTION(D_L02_001620A4) =
#include "data_inc/l02/D_L02_001620A4.inc"
    ;

float background_ship_2_level_10_second_spark_position_delta_scale_gp DATA_SECTION(D_L02_001620A8) =
#include "data_inc/l02/D_L02_001620A8.inc"
    ;

float background_ship_2_level_10_spark_random_offset_radius_scale_gp DATA_SECTION(D_L02_001620AC) =
#include "data_inc/l02/D_L02_001620AC.inc"
    ;

u32 background_ship_2_level_10_first_spark_color_tween_start_gp DATA_SECTION(D_L02_001620B0) =
#include "data_inc/l02/D_L02_001620B0.inc"
    ;

u32 background_ship_2_level_10_first_spark_color_tween_end_gp DATA_SECTION(D_L02_001620B4) =
#include "data_inc/l02/D_L02_001620B4.inc"
    ;

u32 background_ship_2_level_10_second_spark_color_tween_start_gp DATA_SECTION(D_L02_001620B8) =
#include "data_inc/l02/D_L02_001620B8.inc"
    ;

u32 background_ship_1_second_spark_color_tween_end_gp[] DATA_SECTION(D_L02_001620BC) = {
#include "data_inc/l02/D_L02_001620BC.inc"
};

float alternating_smoke_puff_velocity_magnitude_scale_gp DATA_SECTION(D_L02_001620D8) =
#include "data_inc/l02/D_L02_001620D8.inc"
    ;

float alternating_smoke_puff_vertical_acceleration_scale_gp DATA_SECTION(D_L02_001620DC) =
#include "data_inc/l02/D_L02_001620DC.inc"
    ;

float alternating_smoke_puff_lateral_acceleration_magnitude_bound_gp DATA_SECTION(D_L02_001620E0) =
#include "data_inc/l02/D_L02_001620E0.inc"
    ;

u32 alternating_smoke_puff_motion_variation_fraction_gp[] DATA_SECTION(D_L02_001620E4) = {
#include "data_inc/l02/D_L02_001620E4.inc"
};

char alternating_smoke_puff_second_timing_base_gp[4] DATA_SECTION(D_L02_001620EC) =
#include "data_inc/l02/D_L02_001620EC.inc"
    ;

char alternating_smoke_puff_third_timing_base_gp[4] DATA_SECTION(D_L02_001620F0) =
#include "data_inc/l02/D_L02_001620F0.inc"
    ;

float alternating_smoke_puff_timing_variation_fraction_gp DATA_SECTION(D_L02_001620F4) =
#include "data_inc/l02/D_L02_001620F4.inc"
    ;

float alternating_smoke_puff_velocity_w_random_range_start_gp DATA_SECTION(D_L02_001620F8) =
#include "data_inc/l02/D_L02_001620F8.inc"
    ;

float alternating_smoke_puff_velocity_w_random_range_end_gp DATA_SECTION(D_L02_001620FC) =
#include "data_inc/l02/D_L02_001620FC.inc"
    ;

float alternating_smoke_puff_acceleration_w_random_range_start_gp DATA_SECTION(D_L02_00162100) =
#include "data_inc/l02/D_L02_00162100.inc"
    ;

float alternating_smoke_puff_acceleration_w_random_range_end_gp DATA_SECTION(D_L02_00162104) =
#include "data_inc/l02/D_L02_00162104.inc"
    ;

float l02_alternating_smoke_puff_first_color_tween_start DATA_SECTION(D_L02_00162108) =
#include "data_inc/l02/D_L02_00162108.inc"
    ;

float l02_alternating_smoke_puff_first_color_tween_end DATA_SECTION(D_L02_0016210C) =
#include "data_inc/l02/D_L02_0016210C.inc"
    ;

u32 l02_alternating_smoke_puff_second_color_tween_start DATA_SECTION(D_L02_00162110) =
#include "data_inc/l02/D_L02_00162110.inc"
    ;

u32 l02_alternating_smoke_puff_second_color_tween_end DATA_SECTION(D_L02_00162114) =
#include "data_inc/l02/D_L02_00162114.inc"
    ;

float view_gated_smoke_puff_velocity_magnitude_scale_gp DATA_SECTION(D_L02_00162118) =
#include "data_inc/l02/D_L02_00162118.inc"
    ;

float view_gated_smoke_puff_vertical_acceleration_scale_gp DATA_SECTION(D_L02_0016211C) =
#include "data_inc/l02/D_L02_0016211C.inc"
    ;

float view_gated_smoke_puff_lateral_acceleration_magnitude_bound_gp DATA_SECTION(D_L02_00162120) =
#include "data_inc/l02/D_L02_00162120.inc"
    ;

float view_gated_smoke_puff_motion_variation_fraction_gp DATA_SECTION(D_L02_00162124) =
#include "data_inc/l02/D_L02_00162124.inc"
    ;

u32 view_gated_smoke_puff_timing_random_span_gp DATA_SECTION(D_L02_00162128) =
#include "data_inc/l02/D_L02_00162128.inc"
    ;

char view_gated_smoke_puff_second_timing_base_gp[4] DATA_SECTION(D_L02_0016212C) =
#include "data_inc/l02/D_L02_0016212C.inc"
    ;

char view_gated_smoke_puff_third_timing_base_gp[4] DATA_SECTION(D_L02_00162130) =
#include "data_inc/l02/D_L02_00162130.inc"
    ;

float view_gated_smoke_puff_timing_variation_fraction_gp DATA_SECTION(D_L02_00162134) =
#include "data_inc/l02/D_L02_00162134.inc"
    ;

float view_gated_smoke_puff_velocity_w_random_range_start_gp DATA_SECTION(D_L02_00162138) =
#include "data_inc/l02/D_L02_00162138.inc"
    ;

float view_gated_smoke_puff_velocity_w_random_range_end_gp DATA_SECTION(D_L02_0016213C) =
#include "data_inc/l02/D_L02_0016213C.inc"
    ;

float view_gated_smoke_puff_acceleration_w_random_range_start_gp DATA_SECTION(D_L02_00162140) =
#include "data_inc/l02/D_L02_00162140.inc"
    ;

float view_gated_smoke_puff_acceleration_w_random_range_end_gp DATA_SECTION(D_L02_00162144) =
#include "data_inc/l02/D_L02_00162144.inc"
    ;

u32 l02_view_gated_smoke_puff_first_color_tween_start DATA_SECTION(D_L02_00162148) =
#include "data_inc/l02/D_L02_00162148.inc"
    ;

u32 l02_view_gated_smoke_puff_first_color_tween_end DATA_SECTION(D_L02_0016214C) =
#include "data_inc/l02/D_L02_0016214C.inc"
    ;

u32 l02_view_gated_smoke_puff_second_color_tween_start DATA_SECTION(D_L02_00162150) =
#include "data_inc/l02/D_L02_00162150.inc"
    ;

u32 l02_view_gated_smoke_puff_second_color_tween_end DATA_SECTION(D_L02_00162154) =
#include "data_inc/l02/D_L02_00162154.inc"
    ;

float view_gated_smoke_burst_velocity_magnitude_scale_gp DATA_SECTION(D_L02_00162158) =
#include "data_inc/l02/D_L02_00162158.inc"
    ;

float view_gated_smoke_burst_acceleration_magnitude_scale_gp DATA_SECTION(D_L02_0016215C) =
#include "data_inc/l02/D_L02_0016215C.inc"
    ;

float view_gated_smoke_burst_vertical_acceleration_decrement_scale_gp DATA_SECTION(D_L02_00162160) =
#include "data_inc/l02/D_L02_00162160.inc"
    ;

float view_gated_smoke_burst_motion_variation_fraction_gp DATA_SECTION(D_L02_00162164) =
#include "data_inc/l02/D_L02_00162164.inc"
    ;

float view_gated_smoke_burst_jitter_magnitude_max_gp DATA_SECTION(D_L02_00162168) =
#include "data_inc/l02/D_L02_00162168.inc"
    ;

u32 view_gated_smoke_burst_timing_random_span_gp DATA_SECTION(D_L02_0016216C) = 0;

char view_gated_smoke_burst_second_timing_base_gp[4] DATA_SECTION(D_L02_00162170) =
#include "data_inc/l02/D_L02_00162170.inc"
    ;

char view_gated_smoke_burst_third_timing_base_gp[4] DATA_SECTION(D_L02_00162174) =
#include "data_inc/l02/D_L02_00162174.inc"
    ;

float view_gated_smoke_burst_timing_variation_fraction_gp DATA_SECTION(D_L02_00162178) =
#include "data_inc/l02/D_L02_00162178.inc"
    ;

float view_gated_smoke_burst_velocity_w_random_range_start_gp DATA_SECTION(D_L02_0016217C) =
#include "data_inc/l02/D_L02_0016217C.inc"
    ;

float view_gated_smoke_burst_velocity_w_random_range_end_gp DATA_SECTION(D_L02_00162180) =
#include "data_inc/l02/D_L02_00162180.inc"
    ;

float view_gated_smoke_burst_acceleration_w_random_range_start_gp DATA_SECTION(D_L02_00162184) =
#include "data_inc/l02/D_L02_00162184.inc"
    ;

float view_gated_smoke_burst_acceleration_w_random_range_end_gp DATA_SECTION(D_L02_00162188) =
#include "data_inc/l02/D_L02_00162188.inc"
    ;

u32 l02_view_gated_smoke_burst_first_color_tween_start DATA_SECTION(D_L02_0016218C) =
#include "data_inc/l02/D_L02_0016218C.inc"
    ;

u32 l02_view_gated_smoke_burst_first_color_tween_end DATA_SECTION(D_L02_00162190) =
#include "data_inc/l02/D_L02_00162190.inc"
    ;

u32 l02_view_gated_smoke_burst_second_color_tween_start DATA_SECTION(D_L02_00162194) =
#include "data_inc/l02/D_L02_00162194.inc"
    ;

u32 l02_view_gated_smoke_burst_second_color_tween_end DATA_SECTION(D_L02_00162198) =
#include "data_inc/l02/D_L02_00162198.inc"
    ;

u32 smoke_vent_s1_burst_interval_min DATA_SECTION(D_L02_0016219C) =
#include "data_inc/l02/D_L02_0016219C.inc"
    ;

char smoke_vent_s1_burst_interval_max[4] DATA_SECTION(D_L02_001621A0) =
#include "data_inc/l02/D_L02_001621A0.inc"
    ;

u32 l02_view_gated_smoke_burst_spawn_options DATA_SECTION(D_L02_001621A4) =
#include "data_inc/l02/D_L02_001621A4.inc"
    ;

float alternating_smoke_burst_velocity_magnitude_scale_gp DATA_SECTION(D_L02_001621A8) =
#include "data_inc/l02/D_L02_001621A8.inc"
    ;

float alternating_smoke_burst_acceleration_magnitude_scale_gp DATA_SECTION(D_L02_001621AC) =
#include "data_inc/l02/D_L02_001621AC.inc"
    ;

float alternating_smoke_burst_vertical_acceleration_decrement_scale_gp DATA_SECTION(D_L02_001621B0) =
#include "data_inc/l02/D_L02_001621B0.inc"
    ;

float alternating_smoke_burst_motion_variation_fraction_gp DATA_SECTION(D_L02_001621B4) =
#include "data_inc/l02/D_L02_001621B4.inc"
    ;

float alternating_smoke_burst_jitter_magnitude_max_gp DATA_SECTION(D_L02_001621B8) =
#include "data_inc/l02/D_L02_001621B8.inc"
    ;

char alternating_smoke_burst_timing_random_span_gp[4] DATA_SECTION(D_L02_001621BC) =
#include "data_inc/l02/D_L02_001621BC.inc"
    ;

char alternating_smoke_burst_second_timing_base_gp[4] DATA_SECTION(D_L02_001621C0) =
#include "data_inc/l02/D_L02_001621C0.inc"
    ;

char alternating_smoke_burst_third_timing_base_gp[4] DATA_SECTION(D_L02_001621C4) =
#include "data_inc/l02/D_L02_001621C4.inc"
    ;

float alternating_smoke_burst_timing_variation_fraction_gp DATA_SECTION(D_L02_001621C8) =
#include "data_inc/l02/D_L02_001621C8.inc"
    ;

float alternating_smoke_burst_velocity_w_random_range_start_gp DATA_SECTION(D_L02_001621CC) =
#include "data_inc/l02/D_L02_001621CC.inc"
    ;

float alternating_smoke_burst_velocity_w_random_range_end_gp DATA_SECTION(D_L02_001621D0) =
#include "data_inc/l02/D_L02_001621D0.inc"
    ;

float alternating_smoke_burst_acceleration_w_random_range_start_gp DATA_SECTION(D_L02_001621D4) =
#include "data_inc/l02/D_L02_001621D4.inc"
    ;

float alternating_smoke_burst_acceleration_w_random_range_end_gp DATA_SECTION(D_L02_001621D8) =
#include "data_inc/l02/D_L02_001621D8.inc"
    ;

u32 l02_alternating_smoke_burst_first_color_tween_start DATA_SECTION(D_L02_001621DC) =
#include "data_inc/l02/D_L02_001621DC.inc"
    ;

u32 l02_alternating_smoke_burst_first_color_tween_end DATA_SECTION(D_L02_001621E0) =
#include "data_inc/l02/D_L02_001621E0.inc"
    ;

u32 l02_alternating_smoke_burst_second_color_tween_start DATA_SECTION(D_L02_001621E4) =
#include "data_inc/l02/D_L02_001621E4.inc"
    ;

u32 l02_alternating_smoke_burst_second_color_tween_end DATA_SECTION(D_L02_001621E8) =
#include "data_inc/l02/D_L02_001621E8.inc"
    ;

u32 smoke_vent_s2_burst_interval_min DATA_SECTION(D_L02_001621EC) =
#include "data_inc/l02/D_L02_001621EC.inc"
    ;

char smoke_vent_s2_burst_interval_max[4] DATA_SECTION(D_L02_001621F0) =
#include "data_inc/l02/D_L02_001621F0.inc"
    ;

u32 l02_alternating_smoke_burst_spawn_options[] DATA_SECTION(D_L02_001621F4) = {
#include "data_inc/l02/D_L02_001621F4.inc"
};

float camera_offset_effect_step[] DATA_SECTION(D_L02_0016241C) = {
#include "data_inc/l02/D_L02_0016241C.inc"
};
