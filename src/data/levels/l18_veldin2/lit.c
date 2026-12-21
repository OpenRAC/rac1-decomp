/* Level 18 (Veldin (return)), its data records
   lit: 0x0015F000 to 0x00162828
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L18_0015F000[] DATA_SECTION(D_L18_0015F000) = {
#include "data_inc/l18/D_L18_0015F000.inc"
};

u32 l18_drek_boss_scalar_record_lookup_table[] DATA_SECTION(D_L18_0015F050) = {
#include "data_inc/l18/D_L18_0015F050.inc"
};

char D_L18_0015F3C8[] DATA_SECTION(D_L18_0015F3C8) =
#include "data_inc/l18/D_L18_0015F3C8.inc"
    ;

char D_L18_0015F3D0[] DATA_SECTION(D_L18_0015F3D0) =
#include "data_inc/l18/D_L18_0015F3D0.inc"
    ;

char D_L18_0015F3D8[] DATA_SECTION(D_L18_0015F3D8) =
#include "data_inc/l18/D_L18_0015F3D8.inc"
    ;

char D_L18_0015F3E0[] DATA_SECTION(D_L18_0015F3E0) =
#include "data_inc/l18/D_L18_0015F3E0.inc"
    ;

u32 D_L18_0015F3E8[] DATA_SECTION(D_L18_0015F3E8) = {
#include "data_inc/l18/D_L18_0015F3E8.inc"
};

u32 veldin2_screen_fade[2] DATA_SECTION(D_L18_0015F4FC) = {0};

u32 camera_transition_active[] DATA_SECTION(D_L18_0015F504) = {
#include "data_inc/l18/D_L18_0015F504.inc"
};

u32 veldin2_zero_vec[5] DATA_SECTION(D_L18_0015F660) = {0};

float hero_triangle_hud_activation_inhibit[] DATA_SECTION(D_L18_0015F674) = {
#include "data_inc/l18/D_L18_0015F674.inc"
};

u32 veldin2_cinematic_mode[2] DATA_SECTION(D_L18_0015F6A8) = {0};

u32 veldin2_frame_count[26] DATA_SECTION(D_L18_0015F6B0) = {0};

u32 veldin2_hero_fall_state_height[] DATA_SECTION(D_L18_0015F718) = {
#include "data_inc/l18/D_L18_0015F718.inc"
};

float veldin2_hero_double_tap_timer[] DATA_SECTION(D_L18_0015F758) = {
#include "data_inc/l18/D_L18_0015F758.inc"
};

u32 veldin2_look_stat_timer DATA_SECTION(D_L18_0015F768) = 0;

u32 l18_look_timer_expiration_count[] DATA_SECTION(D_L18_0015F76C) = {
#include "data_inc/l18/D_L18_0015F76C.inc"
};

u32 veldin2_hero_idle_anim_modes DATA_SECTION(D_L18_0015F7B8) =
#include "data_inc/l18/D_L18_0015F7B8.inc"
    ;

u32 l18_hero_run_start_frame[] DATA_SECTION(D_L18_0015F7BC) = {
#include "data_inc/l18/D_L18_0015F7BC.inc"
};

u32 veldin2_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L18_0015F7C8) = {
#include "data_inc/l18/D_L18_0015F7C8.inc"
};

u32 l18_splines DATA_SECTION(D_L18_0015F7EC) = 0;

u32 path_link_count[] DATA_SECTION(D_L18_0015F7F0) = {
#include "data_inc/l18/D_L18_0015F7F0.inc"
};

char D_L18_0015FD48[16] DATA_SECTION(D_L18_0015FD48) =
#include "data_inc/l18/D_L18_0015FD48.inc"
    ;

char D_L18_0015FD58[16] DATA_SECTION(D_L18_0015FD58) =
#include "data_inc/l18/D_L18_0015FD58.inc"
    ;

char D_L18_0015FD68[16] DATA_SECTION(D_L18_0015FD68) =
#include "data_inc/l18/D_L18_0015FD68.inc"
    ;

char D_L18_0015FD78[16] DATA_SECTION(D_L18_0015FD78) =
#include "data_inc/l18/D_L18_0015FD78.inc"
    ;

char D_L18_0015FD88[16] DATA_SECTION(D_L18_0015FD88) =
#include "data_inc/l18/D_L18_0015FD88.inc"
    ;

char D_L18_0015FD98[16] DATA_SECTION(D_L18_0015FD98) =
#include "data_inc/l18/D_L18_0015FD98.inc"
    ;

char D_L18_0015FDA8[16] DATA_SECTION(D_L18_0015FDA8) =
#include "data_inc/l18/D_L18_0015FDA8.inc"
    ;

char D_L18_0015FDB8[16] DATA_SECTION(D_L18_0015FDB8) =
#include "data_inc/l18/D_L18_0015FDB8.inc"
    ;

char D_L18_0015FDC8[16] DATA_SECTION(D_L18_0015FDC8) =
#include "data_inc/l18/D_L18_0015FDC8.inc"
    ;

char D_L18_0015FDD8[16] DATA_SECTION(D_L18_0015FDD8) =
#include "data_inc/l18/D_L18_0015FDD8.inc"
    ;

char D_L18_0015FDE8[16] DATA_SECTION(D_L18_0015FDE8) =
#include "data_inc/l18/D_L18_0015FDE8.inc"
    ;

char D_L18_0015FDF8[16] DATA_SECTION(D_L18_0015FDF8) =
#include "data_inc/l18/D_L18_0015FDF8.inc"
    ;

char D_L18_0015FE08[16] DATA_SECTION(D_L18_0015FE08) =
#include "data_inc/l18/D_L18_0015FE08.inc"
    ;

char D_L18_0015FE18[16] DATA_SECTION(D_L18_0015FE18) =
#include "data_inc/l18/D_L18_0015FE18.inc"
    ;

char D_L18_0015FE28[16] DATA_SECTION(D_L18_0015FE28) =
#include "data_inc/l18/D_L18_0015FE28.inc"
    ;

char D_L18_0015FE38[16] DATA_SECTION(D_L18_0015FE38) =
#include "data_inc/l18/D_L18_0015FE38.inc"
    ;

char D_L18_0015FE48[16] DATA_SECTION(D_L18_0015FE48) =
#include "data_inc/l18/D_L18_0015FE48.inc"
    ;

char D_L18_0015FE58[16] DATA_SECTION(D_L18_0015FE58) =
#include "data_inc/l18/D_L18_0015FE58.inc"
    ;

u32 D_L18_0015FE68[] DATA_SECTION(D_L18_0015FE68) = {
#include "data_inc/l18/D_L18_0015FE68.inc"
};

char D_L18_0015FED0[] DATA_SECTION(D_L18_0015FED0) =
#include "data_inc/l18/D_L18_0015FED0.inc"
    ;

char D_L18_0015FED8[16] DATA_SECTION(D_L18_0015FED8) =
#include "data_inc/l18/D_L18_0015FED8.inc"
    ;

char D_L18_0015FEE8[16] DATA_SECTION(D_L18_0015FEE8) =
#include "data_inc/l18/D_L18_0015FEE8.inc"
    ;

char D_L18_0015FEF8[16] DATA_SECTION(D_L18_0015FEF8) =
#include "data_inc/l18/D_L18_0015FEF8.inc"
    ;

char D_L18_0015FF08[16] DATA_SECTION(D_L18_0015FF08) =
#include "data_inc/l18/D_L18_0015FF08.inc"
    ;

char D_L18_0015FF18[16] DATA_SECTION(D_L18_0015FF18) =
#include "data_inc/l18/D_L18_0015FF18.inc"
    ;

char D_L18_0015FF28[16] DATA_SECTION(D_L18_0015FF28) =
#include "data_inc/l18/D_L18_0015FF28.inc"
    ;

char D_L18_0015FF38[16] DATA_SECTION(D_L18_0015FF38) =
#include "data_inc/l18/D_L18_0015FF38.inc"
    ;

char D_L18_0015FF48[16] DATA_SECTION(D_L18_0015FF48) =
#include "data_inc/l18/D_L18_0015FF48.inc"
    ;

char D_L18_0015FF58[16] DATA_SECTION(D_L18_0015FF58) =
#include "data_inc/l18/D_L18_0015FF58.inc"
    ;

char D_L18_0015FF68[16] DATA_SECTION(D_L18_0015FF68) =
#include "data_inc/l18/D_L18_0015FF68.inc"
    ;

char D_L18_0015FF78[16] DATA_SECTION(D_L18_0015FF78) =
#include "data_inc/l18/D_L18_0015FF78.inc"
    ;

char D_L18_0015FF88[16] DATA_SECTION(D_L18_0015FF88) =
#include "data_inc/l18/D_L18_0015FF88.inc"
    ;

u32 D_L18_0015FF98[] DATA_SECTION(D_L18_0015FF98) = {
#include "data_inc/l18/D_L18_0015FF98.inc"
};

u8 veldin2_moby_table_base[] DATA_SECTION(D_L18_00160000) = {
#include "data_inc/l18/D_L18_00160000.inc"
};

char D_L18_00160005[11] DATA_SECTION(D_L18_00160005) =
#include "data_inc/l18/D_L18_00160005.inc"
    ;

u16 D_L18_00160010 DATA_SECTION(D_L18_00160010) =
#include "data_inc/l18/D_L18_00160010.inc"
    ;

u16 D_L18_00160012[] DATA_SECTION(D_L18_00160012) = {
#include "data_inc/l18/D_L18_00160012.inc"
};

u16 D_L18_00160016 DATA_SECTION(D_L18_00160016) =
#include "data_inc/l18/D_L18_00160016.inc"
    ;

char D_L18_00160018[4] DATA_SECTION(D_L18_00160018) =
#include "data_inc/l18/D_L18_00160018.inc"
    ;

u8 D_L18_0016001C[] DATA_SECTION(D_L18_0016001C) = {
#include "data_inc/l18/D_L18_0016001C.inc"
};

char D_L18_00160031[15] DATA_SECTION(D_L18_00160031) =
#include "data_inc/l18/D_L18_00160031.inc"
    ;

u32 D_L18_00160040[6] DATA_SECTION(D_L18_00160040) = {0};

u32 veldin2_moby_table[3] DATA_SECTION(D_L18_00160058) = {0};

u32 l18_moby_list_head[34] DATA_SECTION(D_L18_00160064) = {0};

u32 D_L18_001600EC[] DATA_SECTION(D_L18_001600EC) = {
#include "data_inc/l18/D_L18_001600EC.inc"
};

u32 veldin2_arena_nodes[] DATA_SECTION(D_L18_0016016C) = {
#include "data_inc/l18/D_L18_0016016C.inc"
};

char D_L18_001601B8[8] DATA_SECTION(D_L18_001601B8) =
#include "data_inc/l18/D_L18_001601B8.inc"
    ;

u32 D_L18_001601C0[] DATA_SECTION(D_L18_001601C0) = {
#include "data_inc/l18/D_L18_001601C0.inc"
};

u32 D_L18_00160328[2] DATA_SECTION(D_L18_00160328) = {0};

u32 D_L18_00160330[4] DATA_SECTION(D_L18_00160330) = {0};

u32 D_L18_00160340[] DATA_SECTION(D_L18_00160340) = {
#include "data_inc/l18/D_L18_00160340.inc"
};

u32 D_L18_0016048C[] DATA_SECTION(D_L18_0016048C) = {
#include "data_inc/l18/D_L18_0016048C.inc"
};

char D_L18_00160710[16] DATA_SECTION(D_L18_00160710) =
#include "data_inc/l18/D_L18_00160710.inc"
    ;

char D_L18_00160720[16] DATA_SECTION(D_L18_00160720) =
#include "data_inc/l18/D_L18_00160720.inc"
    ;

char D_L18_00160730[16] DATA_SECTION(D_L18_00160730) =
#include "data_inc/l18/D_L18_00160730.inc"
    ;

char D_L18_00160740[16] DATA_SECTION(D_L18_00160740) =
#include "data_inc/l18/D_L18_00160740.inc"
    ;

char D_L18_00160750[] DATA_SECTION(D_L18_00160750) =
#include "data_inc/l18/D_L18_00160750.inc"
    ;

char D_L18_00160760[16] DATA_SECTION(D_L18_00160760) =
#include "data_inc/l18/D_L18_00160760.inc"
    ;

char D_L18_00160770[16] DATA_SECTION(D_L18_00160770) =
#include "data_inc/l18/D_L18_00160770.inc"
    ;

char D_L18_00160780[16] DATA_SECTION(D_L18_00160780) =
#include "data_inc/l18/D_L18_00160780.inc"
    ;

char D_L18_00160790[16] DATA_SECTION(D_L18_00160790) =
#include "data_inc/l18/D_L18_00160790.inc"
    ;

u32 D_L18_001607A0[] DATA_SECTION(D_L18_001607A0) = {
#include "data_inc/l18/D_L18_001607A0.inc"
};

char D_L18_00160C88[8] DATA_SECTION(D_L18_00160C88) =
#include "data_inc/l18/D_L18_00160C88.inc"
    ;

u32 D_L18_00160C90[] DATA_SECTION(D_L18_00160C90) = {
#include "data_inc/l18/D_L18_00160C90.inc"
};

char D_L18_00160CA0[8] DATA_SECTION(D_L18_00160CA0) =
#include "data_inc/l18/D_L18_00160CA0.inc"
    ;

char D_L18_00160CA8[8] DATA_SECTION(D_L18_00160CA8) =
#include "data_inc/l18/D_L18_00160CA8.inc"
    ;

char D_L18_00160CB0[] DATA_SECTION(D_L18_00160CB0) =
#include "data_inc/l18/D_L18_00160CB0.inc"
    ;

u32 D_L18_00160CB8[] DATA_SECTION(D_L18_00160CB8) = {
#include "data_inc/l18/D_L18_00160CB8.inc"
};

char D_L18_00160CD0[8] DATA_SECTION(D_L18_00160CD0) =
#include "data_inc/l18/D_L18_00160CD0.inc"
    ;

char D_L18_00160CD8[8] DATA_SECTION(D_L18_00160CD8) =
#include "data_inc/l18/D_L18_00160CD8.inc"
    ;

char D_L18_00160CE0[8] DATA_SECTION(D_L18_00160CE0) =
#include "data_inc/l18/D_L18_00160CE0.inc"
    ;

char D_L18_00160CE8[8] DATA_SECTION(D_L18_00160CE8) =
#include "data_inc/l18/D_L18_00160CE8.inc"
    ;

char D_L18_00160CF0[8] DATA_SECTION(D_L18_00160CF0) =
#include "data_inc/l18/D_L18_00160CF0.inc"
    ;

char D_L18_00160CF8[8] DATA_SECTION(D_L18_00160CF8) =
#include "data_inc/l18/D_L18_00160CF8.inc"
    ;

char D_L18_00160D00[] DATA_SECTION(D_L18_00160D00) =
#include "data_inc/l18/D_L18_00160D00.inc"
    ;

u32 D_L18_00160D08[] DATA_SECTION(D_L18_00160D08) = {
#include "data_inc/l18/D_L18_00160D08.inc"
};

u32 D_L18_00160D20[] DATA_SECTION(D_L18_00160D20) = {
#include "data_inc/l18/D_L18_00160D20.inc"
};

char D_L18_00160D30[8] DATA_SECTION(D_L18_00160D30) =
#include "data_inc/l18/D_L18_00160D30.inc"
    ;

u32 D_L18_00160D38[] DATA_SECTION(D_L18_00160D38) = {
#include "data_inc/l18/D_L18_00160D38.inc"
};

char D_L18_00160D50[8] DATA_SECTION(D_L18_00160D50) =
#include "data_inc/l18/D_L18_00160D50.inc"
    ;

u32 D_L18_00160D58[] DATA_SECTION(D_L18_00160D58) = {
#include "data_inc/l18/D_L18_00160D58.inc"
};

u32 D_L18_00160D68[] DATA_SECTION(D_L18_00160D68) = {
#include "data_inc/l18/D_L18_00160D68.inc"
};

char D_L18_00160D78[8] DATA_SECTION(D_L18_00160D78) =
#include "data_inc/l18/D_L18_00160D78.inc"
    ;

u32 D_L18_00160D80[] DATA_SECTION(D_L18_00160D80) = {
#include "data_inc/l18/D_L18_00160D80.inc"
};

u32 D_L18_00160D98[2] DATA_SECTION(D_L18_00160D98) = {0};

char D_L18_00160DA0[8] DATA_SECTION(D_L18_00160DA0) =
#include "data_inc/l18/D_L18_00160DA0.inc"
    ;

u32 D_L18_00160DA8[] DATA_SECTION(D_L18_00160DA8) = {
#include "data_inc/l18/D_L18_00160DA8.inc"
};

char D_L18_00160DC0[16] DATA_SECTION(D_L18_00160DC0) =
#include "data_inc/l18/D_L18_00160DC0.inc"
    ;

char D_L18_00160DD0[16] DATA_SECTION(D_L18_00160DD0) =
#include "data_inc/l18/D_L18_00160DD0.inc"
    ;

char D_L18_00160DE0[16] DATA_SECTION(D_L18_00160DE0) =
#include "data_inc/l18/D_L18_00160DE0.inc"
    ;

char D_L18_00160DF0[16] DATA_SECTION(D_L18_00160DF0) =
#include "data_inc/l18/D_L18_00160DF0.inc"
    ;

char D_L18_00160E00[16] DATA_SECTION(D_L18_00160E00) =
#include "data_inc/l18/D_L18_00160E00.inc"
    ;

char D_L18_00160E10[16] DATA_SECTION(D_L18_00160E10) =
#include "data_inc/l18/D_L18_00160E10.inc"
    ;

char D_L18_00160E20[16] DATA_SECTION(D_L18_00160E20) =
#include "data_inc/l18/D_L18_00160E20.inc"
    ;

char D_L18_00160E30[16] DATA_SECTION(D_L18_00160E30) =
#include "data_inc/l18/D_L18_00160E30.inc"
    ;

char D_L18_00160E40[16] DATA_SECTION(D_L18_00160E40) =
#include "data_inc/l18/D_L18_00160E40.inc"
    ;

char D_L18_00160E50[16] DATA_SECTION(D_L18_00160E50) =
#include "data_inc/l18/D_L18_00160E50.inc"
    ;

char D_L18_00160E60[16] DATA_SECTION(D_L18_00160E60) =
#include "data_inc/l18/D_L18_00160E60.inc"
    ;

char D_L18_00160E70[16] DATA_SECTION(D_L18_00160E70) =
#include "data_inc/l18/D_L18_00160E70.inc"
    ;

char D_L18_00160E80[16] DATA_SECTION(D_L18_00160E80) =
#include "data_inc/l18/D_L18_00160E80.inc"
    ;

char D_L18_00160E90[16] DATA_SECTION(D_L18_00160E90) =
#include "data_inc/l18/D_L18_00160E90.inc"
    ;

char D_L18_00160EA0[16] DATA_SECTION(D_L18_00160EA0) =
#include "data_inc/l18/D_L18_00160EA0.inc"
    ;

char D_L18_00160EB0[16] DATA_SECTION(D_L18_00160EB0) =
#include "data_inc/l18/D_L18_00160EB0.inc"
    ;

char D_L18_00160EC0[8] DATA_SECTION(D_L18_00160EC0) =
#include "data_inc/l18/D_L18_00160EC0.inc"
    ;

char D_L18_00160EC8[] DATA_SECTION(D_L18_00160EC8) =
#include "data_inc/l18/D_L18_00160EC8.inc"
    ;

char D_L18_00160ED8[] DATA_SECTION(D_L18_00160ED8) =
#include "data_inc/l18/D_L18_00160ED8.inc"
    ;

char D_L18_00160EE0[16] DATA_SECTION(D_L18_00160EE0) =
#include "data_inc/l18/D_L18_00160EE0.inc"
    ;

char D_L18_00160EF0[8] DATA_SECTION(D_L18_00160EF0) =
#include "data_inc/l18/D_L18_00160EF0.inc"
    ;

char D_L18_00160EF8[8] DATA_SECTION(D_L18_00160EF8) =
#include "data_inc/l18/D_L18_00160EF8.inc"
    ;

char D_L18_00160F00[8] DATA_SECTION(D_L18_00160F00) =
#include "data_inc/l18/D_L18_00160F00.inc"
    ;

u32 D_L18_00160F08[] DATA_SECTION(D_L18_00160F08) = {
#include "data_inc/l18/D_L18_00160F08.inc"
};

char D_L18_00160F20[8] DATA_SECTION(D_L18_00160F20) =
#include "data_inc/l18/D_L18_00160F20.inc"
    ;

u32 D_L18_00160F28[] DATA_SECTION(D_L18_00160F28) = {
#include "data_inc/l18/D_L18_00160F28.inc"
};

u32 veldin2_water_patches[2] DATA_SECTION(D_L18_00161350) = {0};

u32 veldin2_water_patch_count[] DATA_SECTION(D_L18_00161358) = {
#include "data_inc/l18/D_L18_00161358.inc"
};

u32 beam_effect_default_length[] DATA_SECTION(D_L18_001617DC) = {
#include "data_inc/l18/D_L18_001617DC.inc"
};

u32 deplanetizer_beam_color_a DATA_SECTION(D_L18_00161884) =
#include "data_inc/l18/D_L18_00161884.inc"
    ;

u32 deplanetizer_beam_color_b[] DATA_SECTION(D_L18_00161888) = {
#include "data_inc/l18/D_L18_00161888.inc"
};

float rocket_scale DATA_SECTION(D_L18_001619F0) =
#include "data_inc/l18/D_L18_001619F0.inc"
    ;

float rocket_target_pulse_lead_time[] DATA_SECTION(D_L18_001619F4) = {
#include "data_inc/l18/D_L18_001619F4.inc"
};

float rocket_explosion_damage DATA_SECTION(D_L18_001619FC) =
#include "data_inc/l18/D_L18_001619FC.inc"
    ;

u32 rocket_target_pulse_blend_minuend_selector_gp DATA_SECTION(D_L18_00161A00) = 0;

u32 rocket_target_pulse_blend_subtrahend_selector_gp DATA_SECTION(D_L18_00161A04) =
#include "data_inc/l18/D_L18_00161A04.inc"
    ;

u32 rocket_target_pulse_blend_alpha_factor_selector_gp DATA_SECTION(D_L18_00161A08) = 0;

u32 rocket_target_pulse_blend_addend_selector_gp DATA_SECTION(D_L18_00161A0C) =
#include "data_inc/l18/D_L18_00161A0C.inc"
    ;

u32 rocket_target_pulse_color_a DATA_SECTION(D_L18_00161A10) =
#include "data_inc/l18/D_L18_00161A10.inc"
    ;

u32 rocket_target_pulse_color_b DATA_SECTION(D_L18_00161A14) =
#include "data_inc/l18/D_L18_00161A14.inc"
    ;

u32 class238_move_params[] DATA_SECTION(D_L18_00161A18) = {
#include "data_inc/l18/D_L18_00161A18.inc"
};

float mine_launch_pitch_and_setback_gp DATA_SECTION(D_L18_00161A24) =
#include "data_inc/l18/D_L18_00161A24.inc"
    ;

float green_thruster_lock_scale DATA_SECTION(D_L18_00161A28) =
#include "data_inc/l18/D_L18_00161A28.inc"
    ;

float green_thruster_lock_active_height DATA_SECTION(D_L18_00161A2C) =
#include "data_inc/l18/D_L18_00161A2C.inc"
    ;

u32 green_thruster_lock_idle_height[] DATA_SECTION(D_L18_00161A30) = {
#include "data_inc/l18/D_L18_00161A30.inc"
};

float l18_thruster_pack_lock_red_scale_multiplier DATA_SECTION(D_L18_00161AA0) =
#include "data_inc/l18/D_L18_00161AA0.inc"
    ;

float l18_thruster_pack_lock_red_grounded_trigger_wait_height_offset DATA_SECTION(D_L18_00161AA4) =
#include "data_inc/l18/D_L18_00161AA4.inc"
    ;

float l18_thruster_pack_lock_red_approach_height_offset DATA_SECTION(D_L18_00161AA8) =
#include "data_inc/l18/D_L18_00161AA8.inc"
    ;

u32 timer_text_x DATA_SECTION(D_L18_00161AAC) =
#include "data_inc/l18/D_L18_00161AAC.inc"
    ;

char timer_text_y[4] DATA_SECTION(D_L18_00161AB0) =
#include "data_inc/l18/D_L18_00161AB0.inc"
    ;

u32 timer_color_dim DATA_SECTION(D_L18_00161AB4) =
#include "data_inc/l18/D_L18_00161AB4.inc"
    ;

u32 timer_color_bright DATA_SECTION(D_L18_00161AB8) =
#include "data_inc/l18/D_L18_00161AB8.inc"
    ;

u32 timer_frame_top DATA_SECTION(D_L18_00161ABC) =
#include "data_inc/l18/D_L18_00161ABC.inc"
    ;

u32 timer_frame_bottom DATA_SECTION(D_L18_00161AC0) =
#include "data_inc/l18/D_L18_00161AC0.inc"
    ;

u32 timer_frame_left DATA_SECTION(D_L18_00161AC4) =
#include "data_inc/l18/D_L18_00161AC4.inc"
    ;

char timer_frame_right[4] DATA_SECTION(D_L18_00161AC8) =
#include "data_inc/l18/D_L18_00161AC8.inc"
    ;

char l18_timer_frame_alpha[4] DATA_SECTION(D_L18_00161ACC) =
#include "data_inc/l18/D_L18_00161ACC.inc"
    ;

float floating_platform_sink_acceleration_config_84_nonzero_gp DATA_SECTION(D_L18_00161AD0) =
#include "data_inc/l18/D_L18_00161AD0.inc"
    ;

float floating_platform_sink_acceleration_config_84_zero_gp DATA_SECTION(D_L18_00161AD4) =
#include "data_inc/l18/D_L18_00161AD4.inc"
    ;

float floating_platform_bob_height DATA_SECTION(D_L18_00161AD8) =
#include "data_inc/l18/D_L18_00161AD8.inc"
    ;

float floating_platform_bob_speed DATA_SECTION(D_L18_00161ADC) =
#include "data_inc/l18/D_L18_00161ADC.inc"
    ;

float floating_platform_tilt_rate_degrees_config_84_nonzero_gp[] DATA_SECTION(D_L18_00161AE0) = {
#include "data_inc/l18/D_L18_00161AE0.inc"
};

float floating_platform_tilt_rate_degrees_config_84_zero_gp DATA_SECTION(D_L18_00161AE8) =
#include "data_inc/l18/D_L18_00161AE8.inc"
    ;

float sinking_platform_trigger_radius DATA_SECTION(D_L18_00161AEC) =
#include "data_inc/l18/D_L18_00161AEC.inc"
    ;

float floating_platform_motion_scale_input_start_gp DATA_SECTION(D_L18_00161AF0) =
#include "data_inc/l18/D_L18_00161AF0.inc"
    ;

float floating_platform_motion_scale_input_end_gp DATA_SECTION(D_L18_00161AF4) =
#include "data_inc/l18/D_L18_00161AF4.inc"
    ;

float floating_platform_spark_first_vector_length_base_rate_gp DATA_SECTION(D_L18_00161AF8) =
#include "data_inc/l18/D_L18_00161AF8.inc"
    ;

float l18_floating_platform_spark_second_vector_length_base_rate_gp DATA_SECTION(D_L18_00161AFC) =
#include "data_inc/l18/D_L18_00161AFC.inc"
    ;

float floating_platform_spark_second_vector_downward_z_rate_gp DATA_SECTION(D_L18_00161B00) =
#include "data_inc/l18/D_L18_00161B00.inc"
    ;

float floating_platform_spark_vector_length_relative_variation_limit_gp DATA_SECTION(D_L18_00161B04) =
#include "data_inc/l18/D_L18_00161B04.inc"
    ;

float floating_platform_spark_vector_offset_range_end_rate_gp DATA_SECTION(D_L18_00161B08) =
#include "data_inc/l18/D_L18_00161B08.inc"
    ;

u32 floating_platform_spark_frame_count_random_span_gp DATA_SECTION(D_L18_00161B0C) =
#include "data_inc/l18/D_L18_00161B0C.inc"
    ;

char floating_platform_spark_second_frame_count_base_gp[4] DATA_SECTION(D_L18_00161B10) =
#include "data_inc/l18/D_L18_00161B10.inc"
    ;

char floating_platform_spark_third_frame_count_base_gp[4] DATA_SECTION(D_L18_00161B14) =
#include "data_inc/l18/D_L18_00161B14.inc"
    ;

float floating_platform_spark_frame_count_relative_variation_limit_gp DATA_SECTION(D_L18_00161B18) =
#include "data_inc/l18/D_L18_00161B18.inc"
    ;

float floating_platform_spark_first_vector_w_range_start_gp DATA_SECTION(D_L18_00161B1C) =
#include "data_inc/l18/D_L18_00161B1C.inc"
    ;

float floating_platform_spark_first_vector_w_range_end_gp DATA_SECTION(D_L18_00161B20) =
#include "data_inc/l18/D_L18_00161B20.inc"
    ;

float floating_platform_spark_second_vector_w_range_start_gp DATA_SECTION(D_L18_00161B24) =
#include "data_inc/l18/D_L18_00161B24.inc"
    ;

float floating_platform_spark_second_vector_w_range_end_gp DATA_SECTION(D_L18_00161B28) =
#include "data_inc/l18/D_L18_00161B28.inc"
    ;

u32 floating_platform_spark_initial_color_range_start_gp DATA_SECTION(D_L18_00161B2C) =
#include "data_inc/l18/D_L18_00161B2C.inc"
    ;

u32 floating_platform_spark_initial_color_range_end_gp DATA_SECTION(D_L18_00161B30) =
#include "data_inc/l18/D_L18_00161B30.inc"
    ;

u32 floating_platform_spark_second_color_range_start_gp DATA_SECTION(D_L18_00161B34) =
#include "data_inc/l18/D_L18_00161B34.inc"
    ;

u32 floating_platform_spark_second_color_range_end_gp[] DATA_SECTION(D_L18_00161B38) = {
#include "data_inc/l18/D_L18_00161B38.inc"
};

u32 floating_platform_spark_lookup_index_and_flags_gp[] DATA_SECTION(D_L18_00161B44) = {
#include "data_inc/l18/D_L18_00161B44.inc"
};

float expanding_ring_cull_margin DATA_SECTION(D_L18_00161C84) =
#include "data_inc/l18/D_L18_00161C84.inc"
    ;

float ring_projectile_scale DATA_SECTION(D_L18_00161C88) =
#include "data_inc/l18/D_L18_00161C88.inc"
    ;

u32 ring_projectile_glow_color_a DATA_SECTION(D_L18_00161C8C) =
#include "data_inc/l18/D_L18_00161C8C.inc"
    ;

u32 ring_projectile_glow_color_b DATA_SECTION(D_L18_00161C90) =
#include "data_inc/l18/D_L18_00161C90.inc"
    ;

float ring_projectile_spark_gravity DATA_SECTION(D_L18_00161C94) =
#include "data_inc/l18/D_L18_00161C94.inc"
    ;

float ring_projectile_spark_speed_scale DATA_SECTION(D_L18_00161C98) =
#include "data_inc/l18/D_L18_00161C98.inc"
    ;

float ballistic_ring_trail_vector_offset_rate_gp DATA_SECTION(D_L18_00161C9C) =
#include "data_inc/l18/D_L18_00161C9C.inc"
    ;

u32 ring_projectile_spark_life DATA_SECTION(D_L18_00161CA0) =
#include "data_inc/l18/D_L18_00161CA0.inc"
    ;

u32 ballistic_ring_trail_spark_gravity_multiplier_base_gp DATA_SECTION(D_L18_00161CA4) =
#include "data_inc/l18/D_L18_00161CA4.inc"
    ;

char ring_projectile_spark_time3[4] DATA_SECTION(D_L18_00161CA8) =
#include "data_inc/l18/D_L18_00161CA8.inc"
    ;

float ballistic_ring_trail_spark_relative_variation_limit_gp DATA_SECTION(D_L18_00161CAC) =
#include "data_inc/l18/D_L18_00161CAC.inc"
    ;

float ballistic_ring_trail_first_spark_w_range_start_gp DATA_SECTION(D_L18_00161CB0) =
#include "data_inc/l18/D_L18_00161CB0.inc"
    ;

float ballistic_ring_trail_first_spark_w_range_end DATA_SECTION(D_L18_00161CB4) =
#include "data_inc/l18/D_L18_00161CB4.inc"
    ;

float ballistic_ring_trail_second_spark_w_range_start_gp DATA_SECTION(D_L18_00161CB8) =
#include "data_inc/l18/D_L18_00161CB8.inc"
    ;

float ballistic_ring_trail_second_spark_w_range_end_gp DATA_SECTION(D_L18_00161CBC) =
#include "data_inc/l18/D_L18_00161CBC.inc"
    ;

u32 ring_projectile_spark_start_color_a DATA_SECTION(D_L18_00161CC0) =
#include "data_inc/l18/D_L18_00161CC0.inc"
    ;

u32 ballistic_ring_trail_initial_color_end DATA_SECTION(D_L18_00161CC4) =
#include "data_inc/l18/D_L18_00161CC4.inc"
    ;

u32 ring_projectile_spark_end_color_a DATA_SECTION(D_L18_00161CC8) =
#include "data_inc/l18/D_L18_00161CC8.inc"
    ;

u32 ring_projectile_spark_end_color_b DATA_SECTION(D_L18_00161CCC) =
#include "data_inc/l18/D_L18_00161CCC.inc"
    ;

u32 ring_projectile_spark_count DATA_SECTION(D_L18_00161CD0) =
#include "data_inc/l18/D_L18_00161CD0.inc"
    ;

u32 ballistic_ring_trail_spark_resource_selector_gp DATA_SECTION(D_L18_00161CD4) =
#include "data_inc/l18/D_L18_00161CD4.inc"
    ;

u32 expanding_projectile_ring_blend_minuend_selector_gp DATA_SECTION(D_L18_00161CD8) = 0;

u32 expanding_projectile_ring_blend_subtrahend_selector_gp DATA_SECTION(D_L18_00161CDC) =
#include "data_inc/l18/D_L18_00161CDC.inc"
    ;

u32 expanding_projectile_ring_blend_alpha_factor_selector_gp DATA_SECTION(D_L18_00161CE0) = 0;

u32 expanding_projectile_ring_blend_addend_selector_gp[] DATA_SECTION(D_L18_00161CE4) = {
#include "data_inc/l18/D_L18_00161CE4.inc"
};

u32 projectile_ring_color_start DATA_SECTION(D_L18_00161CEC) =
#include "data_inc/l18/D_L18_00161CEC.inc"
    ;

char projectile_ring_color_end[4] DATA_SECTION(D_L18_00161CF0) =
#include "data_inc/l18/D_L18_00161CF0.inc"
    ;

float projectile_ring_segment_degrees DATA_SECTION(D_L18_00161CF4) =
#include "data_inc/l18/D_L18_00161CF4.inc"
    ;

float projectile_ring_height DATA_SECTION(D_L18_00161CF8) =
#include "data_inc/l18/D_L18_00161CF8.inc"
    ;

float projectile_ring_band_height DATA_SECTION(D_L18_00161CFC) =
#include "data_inc/l18/D_L18_00161CFC.inc"
    ;

float projectile_ring_layer_spacing DATA_SECTION(D_L18_00161D00) =
#include "data_inc/l18/D_L18_00161D00.inc"
    ;

float projectile_ring_phase_scale DATA_SECTION(D_L18_00161D04) =
#include "data_inc/l18/D_L18_00161D04.inc"
    ;

float projectile_ring_fade_in_rate DATA_SECTION(D_L18_00161D08) =
#include "data_inc/l18/D_L18_00161D08.inc"
    ;

float expanding_projectile_ring_fade_duration_input_gp DATA_SECTION(D_L18_00161D0C) =
#include "data_inc/l18/D_L18_00161D0C.inc"
    ;

u32 expanding_ring_particle_color_a DATA_SECTION(D_L18_00161D10) =
#include "data_inc/l18/D_L18_00161D10.inc"
    ;

u32 expanding_ring_particle_color_b DATA_SECTION(D_L18_00161D14) =
#include "data_inc/l18/D_L18_00161D14.inc"
    ;

float expanding_ring_particle_scale DATA_SECTION(D_L18_00161D18) =
#include "data_inc/l18/D_L18_00161D18.inc"
    ;

char expanding_ring_particle_life[4] DATA_SECTION(D_L18_00161D1C) =
#include "data_inc/l18/D_L18_00161D1C.inc"
    ;

char expanding_ring_flat_particle_life[8] DATA_SECTION(D_L18_00161D20) =
#include "data_inc/l18/D_L18_00161D20.inc"
    ;

float expanding_ring_particle_chance DATA_SECTION(D_L18_00161D28) =
#include "data_inc/l18/D_L18_00161D28.inc"
    ;

u32 class_274_ring_countdown_frames_gp DATA_SECTION(D_L18_00161D2C) =
#include "data_inc/l18/D_L18_00161D2C.inc"
    ;

float ring_effect_color_scroll_speed DATA_SECTION(D_L18_00161D30) =
#include "data_inc/l18/D_L18_00161D30.inc"
    ;

u32 class_274_ring_blend_minuend_selector_gp DATA_SECTION(D_L18_00161D34) = 0;

u32 class_274_ring_blend_subtrahend_selector_gp DATA_SECTION(D_L18_00161D38) =
#include "data_inc/l18/D_L18_00161D38.inc"
    ;

u32 class_274_ring_blend_alpha_factor_selector_gp DATA_SECTION(D_L18_00161D3C) = 0;

u32 class_274_ring_blend_addend_selector_gp[] DATA_SECTION(D_L18_00161D40) = {
#include "data_inc/l18/D_L18_00161D40.inc"
};

u32 class274_ring_color_start DATA_SECTION(D_L18_00161D48) =
#include "data_inc/l18/D_L18_00161D48.inc"
    ;

char class274_ring_color_end[4] DATA_SECTION(D_L18_00161D4C) =
#include "data_inc/l18/D_L18_00161D4C.inc"
    ;

float class274_ring_segment_degrees DATA_SECTION(D_L18_00161D50) =
#include "data_inc/l18/D_L18_00161D50.inc"
    ;

float class274_ring_height DATA_SECTION(D_L18_00161D54) =
#include "data_inc/l18/D_L18_00161D54.inc"
    ;

float class274_ring_band_height DATA_SECTION(D_L18_00161D58) =
#include "data_inc/l18/D_L18_00161D58.inc"
    ;

float class274_ring_layer_spacing[] DATA_SECTION(D_L18_00161D5C) = {
#include "data_inc/l18/D_L18_00161D5C.inc"
};

u32 class274_ring_fade_in_rate[] DATA_SECTION(D_L18_00161D64) = {
#include "data_inc/l18/D_L18_00161D64.inc"
};

float target_effect_first_rotation_rate_degrees_gp DATA_SECTION(D_L18_00161F60) =
#include "data_inc/l18/D_L18_00161F60.inc"
    ;

float target_effect_second_rotation_rate_degrees_gp DATA_SECTION(D_L18_00161F64) =
#include "data_inc/l18/D_L18_00161F64.inc"
    ;

float homing_spark_bolt_jitter[] DATA_SECTION(D_L18_00161F68) = {
#include "data_inc/l18/D_L18_00161F68.inc"
};

float homing_spark_travel_speed DATA_SECTION(D_L18_00161F70) =
#include "data_inc/l18/D_L18_00161F70.inc"
    ;

u32 l18_homing_spark_blend_minuend_selector DATA_SECTION(D_L18_00161F74) = 0;

u32 l18_homing_spark_blend_subtrahend_selector DATA_SECTION(D_L18_00161F78) =
#include "data_inc/l18/D_L18_00161F78.inc"
    ;

u32 l18_homing_spark_blend_alpha_factor_selector DATA_SECTION(D_L18_00161F7C) = 0;

u32 l18_homing_spark_blend_addend_selector[] DATA_SECTION(D_L18_00161F80) = {
#include "data_inc/l18/D_L18_00161F80.inc"
};

u32 l18_homing_spark_quad_colors[] DATA_SECTION(D_L18_00161F88) = {
#include "data_inc/l18/D_L18_00161F88.inc"
};

u32 l18_homing_spark_quad_texture_ids[] DATA_SECTION(D_L18_00161F98) = {
#include "data_inc/l18/D_L18_00161F98.inc"
};

u32 target_direction_spark_initial_color_range_start_gp DATA_SECTION(D_L18_00161FAC) =
#include "data_inc/l18/D_L18_00161FAC.inc"
    ;

u32 target_direction_spark_initial_color_range_end_gp DATA_SECTION(D_L18_00161FB0) =
#include "data_inc/l18/D_L18_00161FB0.inc"
    ;

u32 target_direction_spark_second_color_range_start_gp DATA_SECTION(D_L18_00161FB4) =
#include "data_inc/l18/D_L18_00161FB4.inc"
    ;

u32 target_direction_spark_second_color_range_end_gp DATA_SECTION(D_L18_00161FB8) =
#include "data_inc/l18/D_L18_00161FB8.inc"
    ;

float target_direction_spark_first_vector_w_range_start_gp DATA_SECTION(D_L18_00161FBC) =
#include "data_inc/l18/D_L18_00161FBC.inc"
    ;

float target_direction_spark_first_vector_w_range_end_gp DATA_SECTION(D_L18_00161FC0) =
#include "data_inc/l18/D_L18_00161FC0.inc"
    ;

float target_direction_spark_second_vector_w_range_start_gp DATA_SECTION(D_L18_00161FC4) =
#include "data_inc/l18/D_L18_00161FC4.inc"
    ;

float target_direction_spark_second_vector_w_range_end_gp DATA_SECTION(D_L18_00161FC8) =
#include "data_inc/l18/D_L18_00161FC8.inc"
    ;

float target_direction_spark_frame_count_range_start_gp DATA_SECTION(D_L18_00161FCC) =
#include "data_inc/l18/D_L18_00161FCC.inc"
    ;

float target_direction_spark_frame_count_range_end_gp DATA_SECTION(D_L18_00161FD0) =
#include "data_inc/l18/D_L18_00161FD0.inc"
    ;

float target_direction_spark_second_frame_count_range_start_gp DATA_SECTION(D_L18_00161FD4) =
#include "data_inc/l18/D_L18_00161FD4.inc"
    ;

float target_direction_spark_second_frame_count_range_end_gp DATA_SECTION(D_L18_00161FD8) =
#include "data_inc/l18/D_L18_00161FD8.inc"
    ;

float target_direction_spark_third_frame_count_range_start_gp DATA_SECTION(D_L18_00161FDC) =
#include "data_inc/l18/D_L18_00161FDC.inc"
    ;

float target_direction_spark_third_frame_count_range_end_gp DATA_SECTION(D_L18_00161FE0) =
#include "data_inc/l18/D_L18_00161FE0.inc"
    ;

float target_direction_spark_speed_range_start_gp DATA_SECTION(D_L18_00161FE4) =
#include "data_inc/l18/D_L18_00161FE4.inc"
    ;

float target_direction_spark_speed_range_end_gp DATA_SECTION(D_L18_00161FE8) =
#include "data_inc/l18/D_L18_00161FE8.inc"
    ;

float target_direction_spark_second_vector_scale_gp DATA_SECTION(D_L18_00161FEC) =
#include "data_inc/l18/D_L18_00161FEC.inc"
    ;

float target_direction_spark_downward_z_rate_range_start_gp DATA_SECTION(D_L18_00161FF0) =
#include "data_inc/l18/D_L18_00161FF0.inc"
    ;

float target_direction_spark_downward_z_rate_range_end_gp DATA_SECTION(D_L18_00161FF4) =
#include "data_inc/l18/D_L18_00161FF4.inc"
    ;

char target_direction_spark_lookup_index_and_flags_gp[4] DATA_SECTION(D_L18_00161FF8) =
#include "data_inc/l18/D_L18_00161FF8.inc"
    ;

char homing_spark_burst_spark_count[4] DATA_SECTION(D_L18_00161FFC) =
#include "data_inc/l18/D_L18_00161FFC.inc"
    ;

float homing_spark_burst_speed_min DATA_SECTION(D_L18_00162000) =
#include "data_inc/l18/D_L18_00162000.inc"
    ;

float homing_spark_burst_speed_max DATA_SECTION(D_L18_00162004) =
#include "data_inc/l18/D_L18_00162004.inc"
    ;

u32 explosion_burst_spark_initial_color_gp DATA_SECTION(D_L18_00162008) =
#include "data_inc/l18/D_L18_00162008.inc"
    ;

u32 explosion_burst_spark_second_color_gp DATA_SECTION(D_L18_0016200C) =
#include "data_inc/l18/D_L18_0016200C.inc"
    ;

u32 homing_spark_burst_life DATA_SECTION(D_L18_00162010) =
#include "data_inc/l18/D_L18_00162010.inc"
    ;

u32 homing_spark_burst_time2 DATA_SECTION(D_L18_00162014) =
#include "data_inc/l18/D_L18_00162014.inc"
    ;

char homing_spark_burst_time3[4] DATA_SECTION(D_L18_00162018) =
#include "data_inc/l18/D_L18_00162018.inc"
    ;

float explosion_burst_spark_vector_w_gp DATA_SECTION(D_L18_0016201C) =
#include "data_inc/l18/D_L18_0016201C.inc"
    ;

float explosion_burst_spark_second_vector_z_rate_gp DATA_SECTION(D_L18_00162020) =
#include "data_inc/l18/D_L18_00162020.inc"
    ;

float homing_spark_burst_end_speed_scale DATA_SECTION(D_L18_00162024) =
#include "data_inc/l18/D_L18_00162024.inc"
    ;

char homing_spark_plume_count[8] DATA_SECTION(D_L18_00162028) =
#include "data_inc/l18/D_L18_00162028.inc"
    ;

float homing_spark_plume_speed_min DATA_SECTION(D_L18_00162030) =
#include "data_inc/l18/D_L18_00162030.inc"
    ;

float homing_spark_plume_speed_max DATA_SECTION(D_L18_00162034) =
#include "data_inc/l18/D_L18_00162034.inc"
    ;

float explosion_burst_particle_scale_multiplier_gp DATA_SECTION(D_L18_00162038) =
#include "data_inc/l18/D_L18_00162038.inc"
    ;

u32 explosion_burst_particle_frame_count_range_start_gp DATA_SECTION(D_L18_0016203C) =
#include "data_inc/l18/D_L18_0016203C.inc"
    ;

char explosion_burst_particle_frame_count_range_end_gp[4] DATA_SECTION(D_L18_00162040) =
#include "data_inc/l18/D_L18_00162040.inc"
    ;

u32 explosion_burst_particle_second_frame_count_range_start_gp DATA_SECTION(D_L18_00162044) =
#include "data_inc/l18/D_L18_00162044.inc"
    ;

char explosion_burst_particle_second_frame_count_range_end_gp[4] DATA_SECTION(D_L18_00162048) =
#include "data_inc/l18/D_L18_00162048.inc"
    ;

float homing_spark_plume_spread_radius DATA_SECTION(D_L18_0016204C) =
#include "data_inc/l18/D_L18_0016204C.inc"
    ;

float explosion_burst_first_glow_scale_multiplier_gp DATA_SECTION(D_L18_00162050) =
#include "data_inc/l18/D_L18_00162050.inc"
    ;

u32 explosion_burst_first_glow_duration_frames_gp DATA_SECTION(D_L18_00162054) =
#include "data_inc/l18/D_L18_00162054.inc"
    ;

u8 l18_explosion_burst_first_glow_color_channel DATA_SECTION(D_L18_00162058) =
#include "data_inc/l18/D_L18_00162058.inc"
    ;

u8 homing_spark_glow1_gba DATA_SECTION(D_L18_00162059) =
#include "data_inc/l18/D_L18_00162059.inc"
    ;

u8 D_L18_0016205A DATA_SECTION(D_L18_0016205A) =
#include "data_inc/l18/D_L18_0016205A.inc"
    ;

u8 D_L18_0016205B DATA_SECTION(D_L18_0016205B) =
#include "data_inc/l18/D_L18_0016205B.inc"
    ;

float explosion_burst_second_glow_scale_multiplier_gp DATA_SECTION(D_L18_0016205C) =
#include "data_inc/l18/D_L18_0016205C.inc"
    ;

u32 explosion_burst_second_glow_duration_frames_gp DATA_SECTION(D_L18_00162060) =
#include "data_inc/l18/D_L18_00162060.inc"
    ;

u8 l18_explosion_burst_second_glow_color_channel DATA_SECTION(D_L18_00162064) =
#include "data_inc/l18/D_L18_00162064.inc"
    ;

u8 homing_spark_glow2_gba DATA_SECTION(D_L18_00162065) =
#include "data_inc/l18/D_L18_00162065.inc"
    ;

u8 D_L18_00162066 DATA_SECTION(D_L18_00162066) =
#include "data_inc/l18/D_L18_00162066.inc"
    ;

u8 D_L18_00162067 DATA_SECTION(D_L18_00162067) =
#include "data_inc/l18/D_L18_00162067.inc"
    ;

float explosion_burst_third_glow_scale_multiplier_gp DATA_SECTION(D_L18_00162068) =
#include "data_inc/l18/D_L18_00162068.inc"
    ;

u32 explosion_burst_third_glow_duration_frames_gp DATA_SECTION(D_L18_0016206C) =
#include "data_inc/l18/D_L18_0016206C.inc"
    ;

u8 l18_explosion_burst_third_glow_color_channel DATA_SECTION(D_L18_00162070) =
#include "data_inc/l18/D_L18_00162070.inc"
    ;

u8 homing_spark_glow3_gba DATA_SECTION(D_L18_00162071) =
#include "data_inc/l18/D_L18_00162071.inc"
    ;

u8 D_L18_00162072 DATA_SECTION(D_L18_00162072) =
#include "data_inc/l18/D_L18_00162072.inc"
    ;

u8 D_L18_00162073 DATA_SECTION(D_L18_00162073) =
#include "data_inc/l18/D_L18_00162073.inc"
    ;

float homing_spark_burst_shake_amplitude DATA_SECTION(D_L18_00162074) =
#include "data_inc/l18/D_L18_00162074.inc"
    ;

char homing_spark_burst_shake_frames[4] DATA_SECTION(D_L18_00162078) =
#include "data_inc/l18/D_L18_00162078.inc"
    ;

u32 electric_bolt_initialization_requested DATA_SECTION(D_L18_0016207C) =
#include "data_inc/l18/D_L18_0016207C.inc"
    ;

float electric_bolt_initial_length_scale_gp[] DATA_SECTION(D_L18_00162080) = {
#include "data_inc/l18/D_L18_00162080.inc"
};

float electric_bolt_wave_phase_step DATA_SECTION(D_L18_0016208C) =
#include "data_inc/l18/D_L18_0016208C.inc"
    ;

float electric_bolt_wave_height_start DATA_SECTION(D_L18_00162090) =
#include "data_inc/l18/D_L18_00162090.inc"
    ;

float electric_bolt_wave_height_end DATA_SECTION(D_L18_00162094) =
#include "data_inc/l18/D_L18_00162094.inc"
    ;

u32 electric_bolt_wave_phase DATA_SECTION(D_L18_00162098) = 0;

float electric_bolt_wave_phase_speed DATA_SECTION(D_L18_0016209C) =
#include "data_inc/l18/D_L18_0016209C.inc"
    ;

u32 electric_bolt_twist_phase DATA_SECTION(D_L18_001620A0) = 0;

float electric_bolt_twist_phase_speed DATA_SECTION(D_L18_001620A4) =
#include "data_inc/l18/D_L18_001620A4.inc"
    ;

float electric_bolt_twist_phase_step DATA_SECTION(D_L18_001620A8) =
#include "data_inc/l18/D_L18_001620A8.inc"
    ;

float electric_bolt_twist_height DATA_SECTION(D_L18_001620AC) =
#include "data_inc/l18/D_L18_001620AC.inc"
    ;

float electric_bolt_twist_width DATA_SECTION(D_L18_001620B0) =
#include "data_inc/l18/D_L18_001620B0.inc"
    ;

u32 electric_bolt_swell_phase DATA_SECTION(D_L18_001620B4) = 0;

float electric_bolt_swell_phase_speed DATA_SECTION(D_L18_001620B8) =
#include "data_inc/l18/D_L18_001620B8.inc"
    ;

u32 electric_bolt_swell_phase_step[] DATA_SECTION(D_L18_001620BC) = {
#include "data_inc/l18/D_L18_001620BC.inc"
};

u32 primary_bolt_z_jitter_range_start_gp DATA_SECTION(D_L18_001620D0) = 0;

u32 primary_bolt_z_jitter_range_end_gp[] DATA_SECTION(D_L18_001620D4) = {
#include "data_inc/l18/D_L18_001620D4.inc"
};

u32 electric_bolt_color[] DATA_SECTION(D_L18_001620E4) = {
#include "data_inc/l18/D_L18_001620E4.inc"
};

char electric_bolt_initial_frame_count_gp[4] DATA_SECTION(D_L18_00162110) =
#include "data_inc/l18/D_L18_00162110.inc"
    ;

float electric_bolt_particle_direction_scale_gp[] DATA_SECTION(D_L18_00162114) = {
#include "data_inc/l18/D_L18_00162114.inc"
};

u32 electric_bolt_wander_blend[] DATA_SECTION(D_L18_0016211C) = {
#include "data_inc/l18/D_L18_0016211C.inc"
};

u32 l18_billboard_quad_pair_first_color[] DATA_SECTION(D_L18_00162130) = {
#include "data_inc/l18/D_L18_00162130.inc"
};

float l18_billboard_quad_pair_first_corner_scale_base DATA_SECTION(D_L18_00162138) =
#include "data_inc/l18/D_L18_00162138.inc"
    ;

char l18_billboard_quad_pair_second_corner_scale_base[12] DATA_SECTION(D_L18_0016213C) =
#include "data_inc/l18/D_L18_0016213C.inc"
    ;

u16 electric_bolt_branch_timers[3] DATA_SECTION(D_L18_00162148) = {0};

u16 D_L18_0016214E DATA_SECTION(D_L18_0016214E) = 0;

u32 electric_bolt_branch_alpha[2] DATA_SECTION(D_L18_00162150) = {0};

u16 electric_bolt_branch_periods DATA_SECTION(D_L18_00162158) = 0;

u16 electric_bolt_branch_period_1_r DATA_SECTION(D_L18_0016215A) = 0;

u16 electric_bolt_branch_period_2_r DATA_SECTION(D_L18_0016215C) = 0;

u16 electric_bolt_branch_period_3_r DATA_SECTION(D_L18_0016215E) = 0;

u16 electric_bolt_branch_peak_ticks DATA_SECTION(D_L18_00162160) = 0;

u16 electric_bolt_branch_peak_ticks_1_r DATA_SECTION(D_L18_00162162) = 0;

u16 electric_bolt_branch_peak_ticks_2_r DATA_SECTION(D_L18_00162164) = 0;

u16 electric_bolt_branch_peak_ticks_3_r DATA_SECTION(D_L18_00162166) = 0;

u32 electric_bolt_scaled_initial_frame_count DATA_SECTION(D_L18_00162168) = 0;

u32 D_L18_0016216C[] DATA_SECTION(D_L18_0016216C) = {
#include "data_inc/l18/D_L18_0016216C.inc"
};

float l18_drek_missile_roll_rate_degrees_gp DATA_SECTION(D_L18_001622A0) =
#include "data_inc/l18/D_L18_001622A0.inc"
    ;

float l18_drek_missile_wander_horizontal_speed_gp DATA_SECTION(D_L18_001622A4) =
#include "data_inc/l18/D_L18_001622A4.inc"
    ;

float l18_drek_missile_dive_speed_gp DATA_SECTION(D_L18_001622A8) =
#include "data_inc/l18/D_L18_001622A8.inc"
    ;

float drek_missile_wander_z_offset_range_start_gp DATA_SECTION(D_L18_001622AC) =
#include "data_inc/l18/D_L18_001622AC.inc"
    ;

float drek_missile_wander_z_offset_range_end_gp DATA_SECTION(D_L18_001622B0) =
#include "data_inc/l18/D_L18_001622B0.inc"
    ;

float drek_missile_wander_radius_range_start_gp DATA_SECTION(D_L18_001622B4) =
#include "data_inc/l18/D_L18_001622B4.inc"
    ;

float drek_missile_wander_radius_range_end_gp DATA_SECTION(D_L18_001622B8) =
#include "data_inc/l18/D_L18_001622B8.inc"
    ;

float drek_missile_wander_vertical_velocity_to_pitch_scale_gp DATA_SECTION(D_L18_001622BC) =
#include "data_inc/l18/D_L18_001622BC.inc"
    ;

u32 drek_missile_effect_callbacks_last_queued_frame_gp DATA_SECTION(D_L18_001622C0) = 0;

u32 l18_drek_missile_wander_to_dive_random_bound_gp DATA_SECTION(D_L18_001622C4) =
#include "data_inc/l18/D_L18_001622C4.inc"
    ;

u32 l18_drek_missile_group_effects_disabled DATA_SECTION(D_L18_001622C8) = 0;

u32 drek_missile_trails_hidden DATA_SECTION(D_L18_001622CC) = 0;

u32 drek_missile_trail_alpha_a DATA_SECTION(D_L18_001622D0) = 0;

u32 drek_missile_trail_alpha_b DATA_SECTION(D_L18_001622D4) =
#include "data_inc/l18/D_L18_001622D4.inc"
    ;

u32 drek_missile_trail_alpha_c DATA_SECTION(D_L18_001622D8) = 0;

u32 drek_missile_trail_alpha_d DATA_SECTION(D_L18_001622DC) =
#include "data_inc/l18/D_L18_001622DC.inc"
    ;

float drek_missile_trail_color_head DATA_SECTION(D_L18_001622E0) =
#include "data_inc/l18/D_L18_001622E0.inc"
    ;

u32 drek_missile_trail_color_tail DATA_SECTION(D_L18_001622E4) =
#include "data_inc/l18/D_L18_001622E4.inc"
    ;

float drek_missile_glow_pulse_speed DATA_SECTION(D_L18_001622E8) =
#include "data_inc/l18/D_L18_001622E8.inc"
    ;

float drek_missile_dive_glow_pulse_speed DATA_SECTION(D_L18_001622EC) =
#include "data_inc/l18/D_L18_001622EC.inc"
    ;

u32 drek_missile_glow_color_a DATA_SECTION(D_L18_001622F0) =
#include "data_inc/l18/D_L18_001622F0.inc"
    ;

u32 drek_missile_glow_color_b DATA_SECTION(D_L18_001622F4) =
#include "data_inc/l18/D_L18_001622F4.inc"
    ;

float drek_missile_glow_size DATA_SECTION(D_L18_001622F8) =
#include "data_inc/l18/D_L18_001622F8.inc"
    ;

float drek_missile_glow_offset[] DATA_SECTION(D_L18_001622FC) = {
#include "data_inc/l18/D_L18_001622FC.inc"
};

u32 veldin2_moby_group_move_enabled[] DATA_SECTION(D_L18_00162318) = {
#include "data_inc/l18/D_L18_00162318.inc"
};

float veldin2_moby_group_accel DATA_SECTION(D_L18_00162320) =
#include "data_inc/l18/D_L18_00162320.inc"
    ;

float veldin2_moby_group_decel DATA_SECTION(D_L18_00162324) =
#include "data_inc/l18/D_L18_00162324.inc"
    ;

float veldin2_moby_group_max_speed DATA_SECTION(D_L18_00162328) =
#include "data_inc/l18/D_L18_00162328.inc"
    ;

float veldin2_moby_group_late_accel DATA_SECTION(D_L18_0016232C) =
#include "data_inc/l18/D_L18_0016232C.inc"
    ;

float veldin2_moby_group_late_decel DATA_SECTION(D_L18_00162330) =
#include "data_inc/l18/D_L18_00162330.inc"
    ;

float veldin2_moby_group_late_max_speed[] DATA_SECTION(D_L18_00162334) = {
#include "data_inc/l18/D_L18_00162334.inc"
};

float veldin2_moby_group_fall_progress DATA_SECTION(D_L18_00162344) =
#include "data_inc/l18/D_L18_00162344.inc"
    ;

float veldin2_moby_group_debris_progress DATA_SECTION(D_L18_00162348) =
#include "data_inc/l18/D_L18_00162348.inc"
    ;

char veldin2_moby_group_debris_start_rate[4] DATA_SECTION(D_L18_0016234C) =
#include "data_inc/l18/D_L18_0016234C.inc"
    ;

u32 veldin2_moby_group_debris_scale[] DATA_SECTION(D_L18_00162350) = {
#include "data_inc/l18/D_L18_00162350.inc"
};

u32 veldin2_glow_color_start DATA_SECTION(D_L18_00162358) =
#include "data_inc/l18/D_L18_00162358.inc"
    ;

char veldin2_glow_color_end[4] DATA_SECTION(D_L18_0016235C) =
#include "data_inc/l18/D_L18_0016235C.inc"
    ;

float veldin2_glow_layer_spacing DATA_SECTION(D_L18_00162360) =
#include "data_inc/l18/D_L18_00162360.inc"
    ;

float veldin2_glow_height_spread[] DATA_SECTION(D_L18_00162364) = {
#include "data_inc/l18/D_L18_00162364.inc"
};

float veldin2_glow_scroll_speed DATA_SECTION(D_L18_00162370) =
#include "data_inc/l18/D_L18_00162370.inc"
    ;

u32 glow_moby_blend_minuend_selector_gp DATA_SECTION(D_L18_00162374) = 0;

u32 glow_moby_blend_subtrahend_selector_gp DATA_SECTION(D_L18_00162378) =
#include "data_inc/l18/D_L18_00162378.inc"
    ;

u32 glow_moby_blend_factor_selector_gp DATA_SECTION(D_L18_0016237C) = 0;

u32 glow_moby_blend_addend_selector_gp[] DATA_SECTION(D_L18_00162380) = {
#include "data_inc/l18/D_L18_00162380.inc"
};

u32 veldin2_lift_count DATA_SECTION(D_L18_00162388) = 0;

u32 veldin2_lift_raised_flag[] DATA_SECTION(D_L18_0016238C) = {
#include "data_inc/l18/D_L18_0016238C.inc"
};

u32 lift_texture_u_offset_gp DATA_SECTION(D_L18_00162398) = 0;

float veldin2_lift_uv_scroll_speed DATA_SECTION(D_L18_0016239C) =
#include "data_inc/l18/D_L18_0016239C.inc"
    ;

u32 lift_mesh_blend_minuend_selector_gp DATA_SECTION(D_L18_001623A0) = 0;

u32 lift_mesh_blend_subtrahend_selector_gp DATA_SECTION(D_L18_001623A4) =
#include "data_inc/l18/D_L18_001623A4.inc"
    ;

u32 lift_mesh_blend_factor_selector_gp DATA_SECTION(D_L18_001623A8) = 0;

u32 lift_mesh_blend_addend_selector_gp DATA_SECTION(D_L18_001623AC) =
#include "data_inc/l18/D_L18_001623AC.inc"
    ;

u32 lift_mesh_blend_upper_word_gp DATA_SECTION(D_L18_001623B0) =
#include "data_inc/l18/D_L18_001623B0.inc"
    ;

char lift_mesh_effect_texture_index_gp[4] DATA_SECTION(D_L18_001623B4) =
#include "data_inc/l18/D_L18_001623B4.inc"
    ;

char lift_mesh_quad_color_gp[8] DATA_SECTION(D_L18_001623B8) =
#include "data_inc/l18/D_L18_001623B8.inc"
    ;

float l18_drek_boss_class_scale_multiplier_gp[] DATA_SECTION(D_L18_001623C0) = {
#include "data_inc/l18/D_L18_001623C0.inc"
};

float drek_boss_platform_target_range_gp DATA_SECTION(D_L18_001623C8) =
#include "data_inc/l18/D_L18_001623C8.inc"
    ;

u32 drek_boss_platform_tilt_frame_count_gp[] DATA_SECTION(D_L18_001623CC) = {
#include "data_inc/l18/D_L18_001623CC.inc"
};

float l18_drek_boss_hero_follow_target_distance DATA_SECTION(D_L18_001623DC) =
#include "data_inc/l18/D_L18_001623DC.inc"
    ;

float drek_boss_circling_default_near_hero_speed_gp DATA_SECTION(D_L18_001623E0) =
#include "data_inc/l18/D_L18_001623E0.inc"
    ;

float drek_boss_circling_default_far_hero_speed_gp DATA_SECTION(D_L18_001623E4) =
#include "data_inc/l18/D_L18_001623E4.inc"
    ;

float drek_boss_circling_base_far_hero_distance_gp DATA_SECTION(D_L18_001623E8) =
#include "data_inc/l18/D_L18_001623E8.inc"
    ;

float drek_boss_circling_base_near_hero_distance_gp DATA_SECTION(D_L18_001623EC) =
#include "data_inc/l18/D_L18_001623EC.inc"
    ;

u32 drek_boss_intro_started[] DATA_SECTION(D_L18_001623F0) = {
#include "data_inc/l18/D_L18_001623F0.inc"
};

float drek_boss_circle_and_fire_radius_gp DATA_SECTION(D_L18_00162400) =
#include "data_inc/l18/D_L18_00162400.inc"
    ;

float drek_boss_default_circling_radius_gp DATA_SECTION(D_L18_00162404) =
#include "data_inc/l18/D_L18_00162404.inc"
    ;

float l18_drek_boss_hero_follow_default_radius DATA_SECTION(D_L18_00162408) =
#include "data_inc/l18/D_L18_00162408.inc"
    ;

float drek_boss_hero_follow_mode_0f_radius_gp[] DATA_SECTION(D_L18_0016240C) = {
#include "data_inc/l18/D_L18_0016240C.inc"
};

char drek_boss_phase_camera_ticks[4] DATA_SECTION(D_L18_00162414) =
#include "data_inc/l18/D_L18_00162414.inc"
    ;

char drek_boss_arena_transition_frame_count_gp[4] DATA_SECTION(D_L18_00162418) =
#include "data_inc/l18/D_L18_00162418.inc"
    ;

u32 drek_boss_arena_phase_reset_requested_gp DATA_SECTION(D_L18_0016241C) = 0;

u32 drek_boss_camera_move_request DATA_SECTION(D_L18_00162420) = 0;

u32 drek_boss_camera_move_ticks DATA_SECTION(D_L18_00162424) =
#include "data_inc/l18/D_L18_00162424.inc"
    ;

char drek_boss_camera_move_hold_ticks[4] DATA_SECTION(D_L18_00162428) =
#include "data_inc/l18/D_L18_00162428.inc"
    ;

char drek_boss_electric_ball_ticks[4] DATA_SECTION(D_L18_0016242C) =
#include "data_inc/l18/D_L18_0016242C.inc"
    ;

u32 drek_boss_camera_reset_done DATA_SECTION(D_L18_00162430) = 0;

float drek_boss_big_head_manipulator_scale_gp DATA_SECTION(D_L18_00162434) =
#include "data_inc/l18/D_L18_00162434.inc"
    ;

u32 sinking_platform_fall_count[2] DATA_SECTION(D_L18_00162438) = {0};

float drek_boss_scalar_maximum_speed_gp DATA_SECTION(D_L18_00162440) =
#include "data_inc/l18/D_L18_00162440.inc"
    ;

float l18_drek_boss_scalar_acceleration_and_braking_gp DATA_SECTION(D_L18_00162444) =
#include "data_inc/l18/D_L18_00162444.inc"
    ;

float drek_boss_scalar_blend_min_hero_distance_gp DATA_SECTION(D_L18_00162448) =
#include "data_inc/l18/D_L18_00162448.inc"
    ;

float drek_boss_scalar_blend_max_hero_distance_gp DATA_SECTION(D_L18_0016244C) =
#include "data_inc/l18/D_L18_0016244C.inc"
    ;

float drek_boss_first_scalar_far_hero_target_gp DATA_SECTION(D_L18_00162450) =
#include "data_inc/l18/D_L18_00162450.inc"
    ;

float drek_boss_second_scalar_far_hero_target_gp DATA_SECTION(D_L18_00162454) =
#include "data_inc/l18/D_L18_00162454.inc"
    ;

float drek_boss_first_scalar_near_hero_target_gp DATA_SECTION(D_L18_00162458) =
#include "data_inc/l18/D_L18_00162458.inc"
    ;

float drek_boss_second_scalar_near_hero_target_gp DATA_SECTION(D_L18_0016245C) =
#include "data_inc/l18/D_L18_0016245C.inc"
    ;

float drek_boss_first_scalar_gated_follow_target_gp DATA_SECTION(D_L18_00162460) =
#include "data_inc/l18/D_L18_00162460.inc"
    ;

float drek_boss_second_scalar_gated_follow_target_gp DATA_SECTION(D_L18_00162464) =
#include "data_inc/l18/D_L18_00162464.inc"
    ;

float drek_boss_first_scalar_near_node_follow_target_gp DATA_SECTION(D_L18_00162468) =
#include "data_inc/l18/D_L18_00162468.inc"
    ;

float l18_drek_boss_second_scalar_near_node_follow_target_gp DATA_SECTION(D_L18_0016246C) =
#include "data_inc/l18/D_L18_0016246C.inc"
    ;

float drek_boss_follow_camera_distance_target_gp DATA_SECTION(D_L18_00162470) =
#include "data_inc/l18/D_L18_00162470.inc"
    ;

u32 drek_boss_follow_camera_height_target_gp[] DATA_SECTION(D_L18_00162474) = {
#include "data_inc/l18/D_L18_00162474.inc"
};

u32 drek_boss_firing_secondary_effect_initial_color_gp DATA_SECTION(D_L18_0016247C) =
#include "data_inc/l18/D_L18_0016247C.inc"
    ;

u32 drek_boss_firing_secondary_effect_final_color_gp[] DATA_SECTION(D_L18_00162480) = {
#include "data_inc/l18/D_L18_00162480.inc"
};

u32 drek_boss_firing_particle_count_gp DATA_SECTION(D_L18_00162498) =
#include "data_inc/l18/D_L18_00162498.inc"
    ;

float drek_boss_firing_particle_speed_range_start_gp DATA_SECTION(D_L18_0016249C) =
#include "data_inc/l18/D_L18_0016249C.inc"
    ;

float drek_boss_firing_particle_speed_range_end_gp DATA_SECTION(D_L18_001624A0) =
#include "data_inc/l18/D_L18_001624A0.inc"
    ;

float drek_boss_firing_particle_initial_size_gp DATA_SECTION(D_L18_001624A4) =
#include "data_inc/l18/D_L18_001624A4.inc"
    ;

float drek_boss_firing_particle_size_increment_gp DATA_SECTION(D_L18_001624A8) =
#include "data_inc/l18/D_L18_001624A8.inc"
    ;

u32 drek_boss_firing_particle_gravity_direction_scale_gp DATA_SECTION(D_L18_001624AC) = 0;

u32 drek_boss_firing_particle_increment_range_start_gp DATA_SECTION(D_L18_001624B0) = 0;

u32 drek_boss_firing_particle_increment_range_end_gp DATA_SECTION(D_L18_001624B4) =
#include "data_inc/l18/D_L18_001624B4.inc"
    ;

u32 drek_boss_firing_particle_lifetime_range_start_frames_gp DATA_SECTION(D_L18_001624B8) =
#include "data_inc/l18/D_L18_001624B8.inc"
    ;

char drek_boss_firing_particle_lifetime_range_end_frames_gp[4] DATA_SECTION(D_L18_001624BC) =
#include "data_inc/l18/D_L18_001624BC.inc"
    ;

u32 drek_boss_firing_particle_velocity_multiplier_gp[] DATA_SECTION(D_L18_001624C0) = {
#include "data_inc/l18/D_L18_001624C0.inc"
};

u32 drek_boss_firing_secondary_effect_count_gp DATA_SECTION(D_L18_001624C8) =
#include "data_inc/l18/D_L18_001624C8.inc"
    ;

float drek_boss_firing_secondary_effect_emission_length_range_start_gp DATA_SECTION(D_L18_001624CC) =
#include "data_inc/l18/D_L18_001624CC.inc"
    ;

float drek_boss_firing_secondary_effect_emission_length_range_end_gp DATA_SECTION(D_L18_001624D0) =
#include "data_inc/l18/D_L18_001624D0.inc"
    ;

u32 drek_boss_firing_secondary_effect_lifetime_range_start_frames_gp DATA_SECTION(D_L18_001624D4) =
#include "data_inc/l18/D_L18_001624D4.inc"
    ;

char drek_boss_firing_secondary_effect_lifetime_range_end_frames_gp[4] DATA_SECTION(D_L18_001624D8) =
#include "data_inc/l18/D_L18_001624D8.inc"
    ;

float drek_boss_firing_secondary_effect_initial_size_gp DATA_SECTION(D_L18_001624DC) =
#include "data_inc/l18/D_L18_001624DC.inc"
    ;

float drek_boss_rider_glow_size DATA_SECTION(D_L18_001624E0) =
#include "data_inc/l18/D_L18_001624E0.inc"
    ;

float drek_boss_rider_glow_offset DATA_SECTION(D_L18_001624E4) =
#include "data_inc/l18/D_L18_001624E4.inc"
    ;

u32 drek_boss_rider_glow_color_a DATA_SECTION(D_L18_001624E8) =
#include "data_inc/l18/D_L18_001624E8.inc"
    ;

u32 drek_boss_rider_glow_color_b DATA_SECTION(D_L18_001624EC) =
#include "data_inc/l18/D_L18_001624EC.inc"
    ;

char drek_boss_rider_glow_period[4] DATA_SECTION(D_L18_001624F0) =
#include "data_inc/l18/D_L18_001624F0.inc"
    ;

float drek_boss_animation_glow_quad_scale_gp DATA_SECTION(D_L18_001624F4) =
#include "data_inc/l18/D_L18_001624F4.inc"
    ;

u32 drek_boss_animation_glow_position_offset_scale_gp DATA_SECTION(D_L18_001624F8) = 0;

u32 drek_boss_animation_glow_blend_start_color_gp DATA_SECTION(D_L18_001624FC) =
#include "data_inc/l18/D_L18_001624FC.inc"
    ;

u32 drek_boss_animation_glow_blend_end_color_gp DATA_SECTION(D_L18_00162500) =
#include "data_inc/l18/D_L18_00162500.inc"
    ;

u32 drek_boss_animation_glow_cycle_period_frames_gp DATA_SECTION(D_L18_00162504) =
#include "data_inc/l18/D_L18_00162504.inc"
    ;

float rocket_tank_path_target_speed_gp DATA_SECTION(D_L18_00162508) =
#include "data_inc/l18/D_L18_00162508.inc"
    ;

float rocket_tank_shot_speed DATA_SECTION(D_L18_0016250C) =
#include "data_inc/l18/D_L18_0016250C.inc"
    ;

u32 rocket_tank_attached_moby_speed_reference_gp[] DATA_SECTION(D_L18_00162510) = {
#include "data_inc/l18/D_L18_00162510.inc"
};

float deplanetizer_camera_quad_scale_from DATA_SECTION(D_L18_00162520) =
#include "data_inc/l18/D_L18_00162520.inc"
    ;

float deplanetizer_camera_quad_scale_to DATA_SECTION(D_L18_00162524) =
#include "data_inc/l18/D_L18_00162524.inc"
    ;

u32 deplanetizer_quads_start_tick DATA_SECTION(D_L18_00162528) =
#include "data_inc/l18/D_L18_00162528.inc"
    ;

u32 deplanetizer_camera_quad_ramp_end_tick DATA_SECTION(D_L18_0016252C) =
#include "data_inc/l18/D_L18_0016252C.inc"
    ;

u32 deplanetizer_quads_end_tick DATA_SECTION(D_L18_00162530) =
#include "data_inc/l18/D_L18_00162530.inc"
    ;

char deplanetizer_state_7_glow_alpha_ramp_start_frame_gp[4] DATA_SECTION(D_L18_00162534) =
#include "data_inc/l18/D_L18_00162534.inc"
    ;

char deplanetizer_state_7_glow_alpha_ramp_end_frame_gp[4] DATA_SECTION(D_L18_00162538) =
#include "data_inc/l18/D_L18_00162538.inc"
    ;

char deplanetizer_state_7_three_quad_scale_ramp_start_frame_gp[4] DATA_SECTION(D_L18_0016253C) =
#include "data_inc/l18/D_L18_0016253C.inc"
    ;

char deplanetizer_state_7_three_quad_scale_ramp_end_frame_gp[4] DATA_SECTION(D_L18_00162540) =
#include "data_inc/l18/D_L18_00162540.inc"
    ;

char deplanetizer_state_7_camera_quad_start_frame_gp[4] DATA_SECTION(D_L18_00162544) =
#include "data_inc/l18/D_L18_00162544.inc"
    ;

char deplanetizer_state_7_camera_quad_scale_ramp_end_frame_gp[4] DATA_SECTION(D_L18_00162548) =
#include "data_inc/l18/D_L18_00162548.inc"
    ;

char deplanetizer_glow_start_tick[4] DATA_SECTION(D_L18_0016254C) =
#include "data_inc/l18/D_L18_0016254C.inc"
    ;

char deplanetizer_glow_end_tick[4] DATA_SECTION(D_L18_00162550) =
#include "data_inc/l18/D_L18_00162550.inc"
    ;

char deplanetizer_streak_start_tick[4] DATA_SECTION(D_L18_00162554) =
#include "data_inc/l18/D_L18_00162554.inc"
    ;

u32 deplanetizer_streak_end_tick[] DATA_SECTION(D_L18_00162558) = {
#include "data_inc/l18/D_L18_00162558.inc"
};

float deplanetizer_joint_trail_base_size_gp[] DATA_SECTION(D_L18_00162560) = {
#include "data_inc/l18/D_L18_00162560.inc"
};

float deplanetizer_burst_local_spawn_offset_x_gp[] DATA_SECTION(D_L18_00162570) = {
#include "data_inc/l18/D_L18_00162570.inc"
};

float deplanetizer_burst_velocity_scale_gp DATA_SECTION(D_L18_00162580) =
#include "data_inc/l18/D_L18_00162580.inc"
    ;

float deplanetizer_burst_particle_size_gp DATA_SECTION(D_L18_00162584) =
#include "data_inc/l18/D_L18_00162584.inc"
    ;

u32 deplanetizer_flare_outer_color DATA_SECTION(D_L18_00162588) =
#include "data_inc/l18/D_L18_00162588.inc"
    ;

u32 deplanetizer_flare_inner_color DATA_SECTION(D_L18_0016258C) =
#include "data_inc/l18/D_L18_0016258C.inc"
    ;

float deplanetizer_bone_glow_offset_scale_gp DATA_SECTION(D_L18_00162590) =
#include "data_inc/l18/D_L18_00162590.inc"
    ;

char deplanetizer_glow_tint_a[] DATA_SECTION(D_L18_00162594) =
#include "data_inc/l18/D_L18_00162594.inc"
    ;

float deplanetizer_glow_quad_a_scale DATA_SECTION(D_L18_00162598) =
#include "data_inc/l18/D_L18_00162598.inc"
    ;

float deplanetizer_glow_quad_b_scale DATA_SECTION(D_L18_0016259C) =
#include "data_inc/l18/D_L18_0016259C.inc"
    ;

u32 deplanetizer_glow_tint_b DATA_SECTION(D_L18_001625A0) =
#include "data_inc/l18/D_L18_001625A0.inc"
    ;

float deplanetizer_streak1_z_scale DATA_SECTION(D_L18_001625A4) =
#include "data_inc/l18/D_L18_001625A4.inc"
    ;

float deplanetizer_streak2_z_scale DATA_SECTION(D_L18_001625A8) =
#include "data_inc/l18/D_L18_001625A8.inc"
    ;

float deplanetizer_streak3_z_scale DATA_SECTION(D_L18_001625AC) =
#include "data_inc/l18/D_L18_001625AC.inc"
    ;

u32 deplanetizer_camera_quad_base_scale DATA_SECTION(D_L18_001625B0) = 0;

u32 deplanetizer_glow_quad_alpha DATA_SECTION(D_L18_001625B4) = 0;

u32 l18_deplanetizer_glow_moby DATA_SECTION(D_L18_001625B8) = 0;

u32 deplanetizer_three_quad_local_x_scale DATA_SECTION(D_L18_001625BC) = 0;

u32 deplanetizer_trail_prev_tip_a[4] DATA_SECTION(D_L18_001625C0) = {0};

u32 deplanetizer_trail_prev_tip_b[4] DATA_SECTION(D_L18_001625D0) = {0};

u32 deplanetizer_camera_quad_local_offset_x DATA_SECTION(D_L18_001625E0) = 0;

u32 l18_deplanetizer_camera_quad_local_offset_y DATA_SECTION(D_L18_001625E4) = 0;

u32 deplanetizer_flare_cam_offset_z DATA_SECTION(D_L18_001625E8) = 0;

u32 deplanetizer_flare_cam_offset_w DATA_SECTION(D_L18_001625EC) = 0;

u32 deplanetizer_glow_local_offset_x DATA_SECTION(D_L18_001625F0) = 0;

u32 deplanetizer_glow_local_offset_y DATA_SECTION(D_L18_001625F4) = 0;

u32 deplanetizer_glow_local_offset_z DATA_SECTION(D_L18_001625F8) = 0;

float deplanetizer_glow_local_offset_w[] DATA_SECTION(D_L18_001625FC) = {
#include "data_inc/l18/D_L18_001625FC.inc"
};

float cutscene_joint_trail_velocity_scale_gp DATA_SECTION(D_L18_00162608) =
#include "data_inc/l18/D_L18_00162608.inc"
    ;

float cutscene_joint_trail_first_spawn_particle_value_gp DATA_SECTION(D_L18_0016260C) =
#include "data_inc/l18/D_L18_0016260C.inc"
    ;

u32 cutscene_joint_trail_second_spawn_particle_value_gp[] DATA_SECTION(D_L18_00162610) = {
#include "data_inc/l18/D_L18_00162610.inc"
};

u32 gadgebot_params_block[] DATA_SECTION(D_L18_00162680) = {
#include "data_inc/l18/D_L18_00162680.inc"
};

float gadgebot_scale DATA_SECTION(D_L18_0016268C) =
#include "data_inc/l18/D_L18_0016268C.inc"
    ;

u32 gadgebot_sequence_2_start_frame_gp DATA_SECTION(D_L18_00162690) = 0;

u32 gadgebot_glows_queued_frame DATA_SECTION(D_L18_00162694) = 0;

u32 gadgebot_start_moby_byte73 DATA_SECTION(D_L18_00162698) = 0;

u32 gadgebot_glow_color_from DATA_SECTION(D_L18_0016269C) =
#include "data_inc/l18/D_L18_0016269C.inc"
    ;

u32 gadgebot_glow_color_to DATA_SECTION(D_L18_001626A0) =
#include "data_inc/l18/D_L18_001626A0.inc"
    ;

float gadgebot_glow_spin_rate DATA_SECTION(D_L18_001626A4) =
#include "data_inc/l18/D_L18_001626A4.inc"
    ;

float gadgebot_glow_spin_rate_attack DATA_SECTION(D_L18_001626A8) =
#include "data_inc/l18/D_L18_001626A8.inc"
    ;

float gadgebot_death_fall_gravity_gp DATA_SECTION(D_L18_001626AC) =
#include "data_inc/l18/D_L18_001626AC.inc"
    ;

float gadgebot_death_fall_horizontal_speed_approach_rate_gp DATA_SECTION(D_L18_001626B0) =
#include "data_inc/l18/D_L18_001626B0.inc"
    ;

float gadgebot_death_fall_base_horizontal_speed_gp DATA_SECTION(D_L18_001626B4) =
#include "data_inc/l18/D_L18_001626B4.inc"
    ;

float gadgebot_death_fall_base_vertical_speed_gp DATA_SECTION(D_L18_001626B8) =
#include "data_inc/l18/D_L18_001626B8.inc"
    ;

u32 gadgebot_launch_glow_blend_minuend_selector DATA_SECTION(D_L18_001626BC) = 0;

u32 gadgebot_launch_glow_blend_subtrahend_selector DATA_SECTION(D_L18_001626C0) =
#include "data_inc/l18/D_L18_001626C0.inc"
    ;

u32 gadgebot_launch_glow_blend_alpha_factor_selector DATA_SECTION(D_L18_001626C4) = 0;

u32 gadgebot_launch_glow_blend_addend_selector DATA_SECTION(D_L18_001626C8) =
#include "data_inc/l18/D_L18_001626C8.inc"
    ;

char gadgebot_launch_glow_tint_start[4] DATA_SECTION(D_L18_001626CC) =
#include "data_inc/l18/D_L18_001626CC.inc"
    ;

u32 gadgebot_launch_glow_tint_end DATA_SECTION(D_L18_001626D0) =
#include "data_inc/l18/D_L18_001626D0.inc"
    ;

u32 gadgebot_launch_glow_texture_index DATA_SECTION(D_L18_001626D4) =
#include "data_inc/l18/D_L18_001626D4.inc"
    ;

float gadgebot_launch_glow_z_offset DATA_SECTION(D_L18_001626D8) =
#include "data_inc/l18/D_L18_001626D8.inc"
    ;

float gadgebot_launch_glow_vertical_scale_adjustment DATA_SECTION(D_L18_001626DC) =
#include "data_inc/l18/D_L18_001626DC.inc"
    ;

float gadgebot_launch_glow_horizontal_scale_adjustment DATA_SECTION(D_L18_001626E0) =
#include "data_inc/l18/D_L18_001626E0.inc"
    ;

u32 gadgebot_joint_glow_alpha_gp[] DATA_SECTION(D_L18_001626E4) = {
#include "data_inc/l18/D_L18_001626E4.inc"
};
