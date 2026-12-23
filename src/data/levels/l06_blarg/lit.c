/* Level 06 (Blarg Station (Nebula G34)), its data records
   lit: 0x0015F000 to 0x00162610
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/menu.h"

u32 D_L06_0015F000[] DATA_SECTION(D_L06_0015F000) = {
#include "data_inc/l06/D_L06_0015F000.inc"
};

u32 blarg_camera_descriptors[] DATA_SECTION(D_L06_0015F050) = {
#include "data_inc/l06/D_L06_0015F050.inc"
};

char D_L06_0015F3C8[] DATA_SECTION(D_L06_0015F3C8) =
#include "data_inc/l06/D_L06_0015F3C8.inc"
    ;

char D_L06_0015F3D0[] DATA_SECTION(D_L06_0015F3D0) =
#include "data_inc/l06/D_L06_0015F3D0.inc"
    ;

char D_L06_0015F3D8[] DATA_SECTION(D_L06_0015F3D8) =
#include "data_inc/l06/D_L06_0015F3D8.inc"
    ;

char D_L06_0015F3E0[] DATA_SECTION(D_L06_0015F3E0) =
#include "data_inc/l06/D_L06_0015F3E0.inc"
    ;

u32 D_L06_0015F3E8[] DATA_SECTION(D_L06_0015F3E8) = {
#include "data_inc/l06/D_L06_0015F3E8.inc"
};

float blarg_fade_level DATA_SECTION(D_L06_0015F4FC) = 0;

float blarg_white_fade_level DATA_SECTION(D_L06_0015F500) = 0;

int blarg_letterbox_enabled DATA_SECTION(D_L06_0015F504) = {0};

int blarg_letterbox_bar_height[] DATA_SECTION(D_L06_0015F508) = {
#include "data_inc/l06/D_L06_0015F508.inc"
};

u32 blarg_zero_vec[5] DATA_SECTION(D_L06_0015F660) = {0};

float blarg_help_message_owner[] DATA_SECTION(D_L06_0015F674) = {
#include "data_inc/l06/D_L06_0015F674.inc"
};

u32 blarg_game_mode[2] DATA_SECTION(D_L06_0015F6A8) = {0};

int blarg_frame_count[26] DATA_SECTION(D_L06_0015F6B0) = {0};

u32 blarg_death_height[] DATA_SECTION(D_L06_0015F718) = {
#include "data_inc/l06/D_L06_0015F718.inc"
};

float blarg_hero_hover_end_tap_timer[] DATA_SECTION(D_L06_0015F758) = {
#include "data_inc/l06/D_L06_0015F758.inc"
};

int blarg_look_stat_timer DATA_SECTION(D_L06_0015F768) = {0};

u32 blarg_look_stat_count[] DATA_SECTION(D_L06_0015F76C) = {
#include "data_inc/l06/D_L06_0015F76C.inc"
};

short blarg_hero_run_step_start_frames[] DATA_SECTION(D_L06_0015F7B8) = {
#include "data_inc/l06/D_L06_0015F7B8.inc"
};

u32 blarg_hero_run_step_start_frames_1[] DATA_SECTION(D_L06_0015F7BC) = {
#include "data_inc/l06/D_L06_0015F7BC.inc"
};

short blarg_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L06_0015F7C8) = {
#include "data_inc/l06/D_L06_0015F7C8.inc"
};

u32 l06_hud_segment_meter_center_x[] DATA_SECTION(D_L06_0015F9BC) = {
#include "data_inc/l06/D_L06_0015F9BC.inc"
};

float l06_hud_segment_meter_last_segment_fill_scale DATA_SECTION(D_L06_0015F9C4) =
#include "data_inc/l06/D_L06_0015F9C4.inc"
    ;

u32 l06_hud_segment_meter_first_segment_fill_scale[] DATA_SECTION(D_L06_0015F9C8) = {
#include "data_inc/l06/D_L06_0015F9C8.inc"
};

char D_L06_0015FD48[16] DATA_SECTION(D_L06_0015FD48) =
#include "data_inc/l06/D_L06_0015FD48.inc"
    ;

char D_L06_0015FD58[16] DATA_SECTION(D_L06_0015FD58) =
#include "data_inc/l06/D_L06_0015FD58.inc"
    ;

char D_L06_0015FD68[16] DATA_SECTION(D_L06_0015FD68) =
#include "data_inc/l06/D_L06_0015FD68.inc"
    ;

char D_L06_0015FD78[16] DATA_SECTION(D_L06_0015FD78) =
#include "data_inc/l06/D_L06_0015FD78.inc"
    ;

char D_L06_0015FD88[16] DATA_SECTION(D_L06_0015FD88) =
#include "data_inc/l06/D_L06_0015FD88.inc"
    ;

char D_L06_0015FD98[16] DATA_SECTION(D_L06_0015FD98) =
#include "data_inc/l06/D_L06_0015FD98.inc"
    ;

char D_L06_0015FDA8[16] DATA_SECTION(D_L06_0015FDA8) =
#include "data_inc/l06/D_L06_0015FDA8.inc"
    ;

char D_L06_0015FDB8[16] DATA_SECTION(D_L06_0015FDB8) =
#include "data_inc/l06/D_L06_0015FDB8.inc"
    ;

char D_L06_0015FDC8[16] DATA_SECTION(D_L06_0015FDC8) =
#include "data_inc/l06/D_L06_0015FDC8.inc"
    ;

char D_L06_0015FDD8[16] DATA_SECTION(D_L06_0015FDD8) =
#include "data_inc/l06/D_L06_0015FDD8.inc"
    ;

char D_L06_0015FDE8[16] DATA_SECTION(D_L06_0015FDE8) =
#include "data_inc/l06/D_L06_0015FDE8.inc"
    ;

char D_L06_0015FDF8[16] DATA_SECTION(D_L06_0015FDF8) =
#include "data_inc/l06/D_L06_0015FDF8.inc"
    ;

char D_L06_0015FE08[16] DATA_SECTION(D_L06_0015FE08) =
#include "data_inc/l06/D_L06_0015FE08.inc"
    ;

char D_L06_0015FE18[16] DATA_SECTION(D_L06_0015FE18) =
#include "data_inc/l06/D_L06_0015FE18.inc"
    ;

char D_L06_0015FE28[16] DATA_SECTION(D_L06_0015FE28) =
#include "data_inc/l06/D_L06_0015FE28.inc"
    ;

char D_L06_0015FE38[16] DATA_SECTION(D_L06_0015FE38) =
#include "data_inc/l06/D_L06_0015FE38.inc"
    ;

char D_L06_0015FE48[16] DATA_SECTION(D_L06_0015FE48) =
#include "data_inc/l06/D_L06_0015FE48.inc"
    ;

char D_L06_0015FE58[16] DATA_SECTION(D_L06_0015FE58) =
#include "data_inc/l06/D_L06_0015FE58.inc"
    ;

char D_L06_0015FE68[16] DATA_SECTION(D_L06_0015FE68) =
#include "data_inc/l06/D_L06_0015FE68.inc"
    ;

int blarg_rotated_map_transform_enabled[] DATA_SECTION(D_L06_0015FE78) = {
#include "data_inc/l06/D_L06_0015FE78.inc"
};

char D_L06_0015FED0[] DATA_SECTION(D_L06_0015FED0) =
#include "data_inc/l06/D_L06_0015FED0.inc"
    ;

char D_L06_0015FED8[16] DATA_SECTION(D_L06_0015FED8) =
#include "data_inc/l06/D_L06_0015FED8.inc"
    ;

char D_L06_0015FEE8[16] DATA_SECTION(D_L06_0015FEE8) =
#include "data_inc/l06/D_L06_0015FEE8.inc"
    ;

char D_L06_0015FEF8[16] DATA_SECTION(D_L06_0015FEF8) =
#include "data_inc/l06/D_L06_0015FEF8.inc"
    ;

char D_L06_0015FF08[16] DATA_SECTION(D_L06_0015FF08) =
#include "data_inc/l06/D_L06_0015FF08.inc"
    ;

char D_L06_0015FF18[16] DATA_SECTION(D_L06_0015FF18) =
#include "data_inc/l06/D_L06_0015FF18.inc"
    ;

char D_L06_0015FF28[16] DATA_SECTION(D_L06_0015FF28) =
#include "data_inc/l06/D_L06_0015FF28.inc"
    ;

char D_L06_0015FF38[16] DATA_SECTION(D_L06_0015FF38) =
#include "data_inc/l06/D_L06_0015FF38.inc"
    ;

char D_L06_0015FF48[16] DATA_SECTION(D_L06_0015FF48) =
#include "data_inc/l06/D_L06_0015FF48.inc"
    ;

char D_L06_0015FF58[16] DATA_SECTION(D_L06_0015FF58) =
#include "data_inc/l06/D_L06_0015FF58.inc"
    ;

char D_L06_0015FF68[16] DATA_SECTION(D_L06_0015FF68) =
#include "data_inc/l06/D_L06_0015FF68.inc"
    ;

char D_L06_0015FF78[16] DATA_SECTION(D_L06_0015FF78) =
#include "data_inc/l06/D_L06_0015FF78.inc"
    ;

char D_L06_0015FF88[16] DATA_SECTION(D_L06_0015FF88) =
#include "data_inc/l06/D_L06_0015FF88.inc"
    ;

u32 D_L06_0015FF98[] DATA_SECTION(D_L06_0015FF98) = {
#include "data_inc/l06/D_L06_0015FF98.inc"
};

u8 D_L06_00160000[] DATA_SECTION(D_L06_00160000) = {
#include "data_inc/l06/D_L06_00160000.inc"
};

u8 D_L06_00160005[] DATA_SECTION(D_L06_00160005) = {
#include "data_inc/l06/D_L06_00160005.inc"
};

u8 D_L06_00160011 DATA_SECTION(D_L06_00160011) =
#include "data_inc/l06/D_L06_00160011.inc"
    ;

u16 D_L06_00160012 DATA_SECTION(D_L06_00160012) =
#include "data_inc/l06/D_L06_00160012.inc"
    ;

u8 D_L06_00160014 DATA_SECTION(D_L06_00160014) =
#include "data_inc/l06/D_L06_00160014.inc"
    ;

u8 D_L06_00160015 DATA_SECTION(D_L06_00160015) =
#include "data_inc/l06/D_L06_00160015.inc"
    ;

u16 D_L06_00160016 DATA_SECTION(D_L06_00160016) =
#include "data_inc/l06/D_L06_00160016.inc"
    ;

u8 D_L06_00160018[] DATA_SECTION(D_L06_00160018) = {
#include "data_inc/l06/D_L06_00160018.inc"
};

char D_L06_00160031[15] DATA_SECTION(D_L06_00160031) =
#include "data_inc/l06/D_L06_00160031.inc"
    ;

u32 blarg_moby_class_count[6] DATA_SECTION(D_L06_00160040) = {0};

int blarg_mobys[] DATA_SECTION(D_L06_00160058) = {
#include "data_inc/l06/D_L06_00160058.inc"
};

u32 blarg_cuboids[] DATA_SECTION(D_L06_0016016C) = {
#include "data_inc/l06/D_L06_0016016C.inc"
};

char D_L06_001601B8[8] DATA_SECTION(D_L06_001601B8) =
#include "data_inc/l06/D_L06_001601B8.inc"
    ;

u32 D_L06_001601C0[] DATA_SECTION(D_L06_001601C0) = {
#include "data_inc/l06/D_L06_001601C0.inc"
};

int D_L06_00160328[2] DATA_SECTION(D_L06_00160328) = {0};

MenuTextItem D_L06_00160330 DATA_SECTION(D_L06_00160330) = {0};
DATA_ALIGNMENT(D_L06_00160330, u32);

u32 D_L06_00160340[] DATA_SECTION(D_L06_00160340) = {
#include "data_inc/l06/D_L06_00160340.inc"
};

u32 D_L06_0016048C[] DATA_SECTION(D_L06_0016048C) = {
#include "data_inc/l06/D_L06_0016048C.inc"
};

char D_L06_00160710[16] DATA_SECTION(D_L06_00160710) =
#include "data_inc/l06/D_L06_00160710.inc"
    ;

char D_L06_00160720[16] DATA_SECTION(D_L06_00160720) =
#include "data_inc/l06/D_L06_00160720.inc"
    ;

char D_L06_00160730[16] DATA_SECTION(D_L06_00160730) =
#include "data_inc/l06/D_L06_00160730.inc"
    ;

char D_L06_00160740[16] DATA_SECTION(D_L06_00160740) =
#include "data_inc/l06/D_L06_00160740.inc"
    ;

char D_L06_00160750[] DATA_SECTION(D_L06_00160750) =
#include "data_inc/l06/D_L06_00160750.inc"
    ;

char D_L06_00160760[16] DATA_SECTION(D_L06_00160760) =
#include "data_inc/l06/D_L06_00160760.inc"
    ;

char D_L06_00160770[16] DATA_SECTION(D_L06_00160770) =
#include "data_inc/l06/D_L06_00160770.inc"
    ;

char D_L06_00160780[16] DATA_SECTION(D_L06_00160780) =
#include "data_inc/l06/D_L06_00160780.inc"
    ;

char D_L06_00160790[16] DATA_SECTION(D_L06_00160790) =
#include "data_inc/l06/D_L06_00160790.inc"
    ;

u32 D_L06_001607A0[] DATA_SECTION(D_L06_001607A0) = {
#include "data_inc/l06/D_L06_001607A0.inc"
};

char D_L06_00160C88[8] DATA_SECTION(D_L06_00160C88) =
#include "data_inc/l06/D_L06_00160C88.inc"
    ;

u32 D_L06_00160C90[] DATA_SECTION(D_L06_00160C90) = {
#include "data_inc/l06/D_L06_00160C90.inc"
};

char D_L06_00160CA0[8] DATA_SECTION(D_L06_00160CA0) =
#include "data_inc/l06/D_L06_00160CA0.inc"
    ;

char D_L06_00160CA8[8] DATA_SECTION(D_L06_00160CA8) =
#include "data_inc/l06/D_L06_00160CA8.inc"
    ;

char D_L06_00160CB0[] DATA_SECTION(D_L06_00160CB0) =
#include "data_inc/l06/D_L06_00160CB0.inc"
    ;

u32 D_L06_00160CB8[] DATA_SECTION(D_L06_00160CB8) = {
#include "data_inc/l06/D_L06_00160CB8.inc"
};

char D_L06_00160CD0[8] DATA_SECTION(D_L06_00160CD0) =
#include "data_inc/l06/D_L06_00160CD0.inc"
    ;

char D_L06_00160CD8[8] DATA_SECTION(D_L06_00160CD8) =
#include "data_inc/l06/D_L06_00160CD8.inc"
    ;

char D_L06_00160CE0[8] DATA_SECTION(D_L06_00160CE0) =
#include "data_inc/l06/D_L06_00160CE0.inc"
    ;

char D_L06_00160CE8[8] DATA_SECTION(D_L06_00160CE8) =
#include "data_inc/l06/D_L06_00160CE8.inc"
    ;

char D_L06_00160CF0[8] DATA_SECTION(D_L06_00160CF0) =
#include "data_inc/l06/D_L06_00160CF0.inc"
    ;

char D_L06_00160CF8[8] DATA_SECTION(D_L06_00160CF8) =
#include "data_inc/l06/D_L06_00160CF8.inc"
    ;

char D_L06_00160D00[] DATA_SECTION(D_L06_00160D00) =
#include "data_inc/l06/D_L06_00160D00.inc"
    ;

u32 D_L06_00160D08[] DATA_SECTION(D_L06_00160D08) = {
#include "data_inc/l06/D_L06_00160D08.inc"
};

u32 D_L06_00160D20[] DATA_SECTION(D_L06_00160D20) = {
#include "data_inc/l06/D_L06_00160D20.inc"
};

char D_L06_00160D30[8] DATA_SECTION(D_L06_00160D30) =
#include "data_inc/l06/D_L06_00160D30.inc"
    ;

u32 D_L06_00160D38[] DATA_SECTION(D_L06_00160D38) = {
#include "data_inc/l06/D_L06_00160D38.inc"
};

char D_L06_00160D50[8] DATA_SECTION(D_L06_00160D50) =
#include "data_inc/l06/D_L06_00160D50.inc"
    ;

u32 D_L06_00160D58[] DATA_SECTION(D_L06_00160D58) = {
#include "data_inc/l06/D_L06_00160D58.inc"
};

u32 D_L06_00160D68[] DATA_SECTION(D_L06_00160D68) = {
#include "data_inc/l06/D_L06_00160D68.inc"
};

char D_L06_00160D78[8] DATA_SECTION(D_L06_00160D78) =
#include "data_inc/l06/D_L06_00160D78.inc"
    ;

u32 D_L06_00160D80[] DATA_SECTION(D_L06_00160D80) = {
#include "data_inc/l06/D_L06_00160D80.inc"
};

u32 D_L06_00160D98[2] DATA_SECTION(D_L06_00160D98) = {0};

char D_L06_00160DA0[8] DATA_SECTION(D_L06_00160DA0) =
#include "data_inc/l06/D_L06_00160DA0.inc"
    ;

u32 D_L06_00160DA8[] DATA_SECTION(D_L06_00160DA8) = {
#include "data_inc/l06/D_L06_00160DA8.inc"
};

char D_L06_00160DC0[16] DATA_SECTION(D_L06_00160DC0) =
#include "data_inc/l06/D_L06_00160DC0.inc"
    ;

char D_L06_00160DD0[16] DATA_SECTION(D_L06_00160DD0) =
#include "data_inc/l06/D_L06_00160DD0.inc"
    ;

char D_L06_00160DE0[16] DATA_SECTION(D_L06_00160DE0) =
#include "data_inc/l06/D_L06_00160DE0.inc"
    ;

char D_L06_00160DF0[16] DATA_SECTION(D_L06_00160DF0) =
#include "data_inc/l06/D_L06_00160DF0.inc"
    ;

char D_L06_00160E00[16] DATA_SECTION(D_L06_00160E00) =
#include "data_inc/l06/D_L06_00160E00.inc"
    ;

char D_L06_00160E10[16] DATA_SECTION(D_L06_00160E10) =
#include "data_inc/l06/D_L06_00160E10.inc"
    ;

char D_L06_00160E20[16] DATA_SECTION(D_L06_00160E20) =
#include "data_inc/l06/D_L06_00160E20.inc"
    ;

char D_L06_00160E30[16] DATA_SECTION(D_L06_00160E30) =
#include "data_inc/l06/D_L06_00160E30.inc"
    ;

char D_L06_00160E40[16] DATA_SECTION(D_L06_00160E40) =
#include "data_inc/l06/D_L06_00160E40.inc"
    ;

char D_L06_00160E50[16] DATA_SECTION(D_L06_00160E50) =
#include "data_inc/l06/D_L06_00160E50.inc"
    ;

char D_L06_00160E60[16] DATA_SECTION(D_L06_00160E60) =
#include "data_inc/l06/D_L06_00160E60.inc"
    ;

char D_L06_00160E70[16] DATA_SECTION(D_L06_00160E70) =
#include "data_inc/l06/D_L06_00160E70.inc"
    ;

char D_L06_00160E80[16] DATA_SECTION(D_L06_00160E80) =
#include "data_inc/l06/D_L06_00160E80.inc"
    ;

char D_L06_00160E90[16] DATA_SECTION(D_L06_00160E90) =
#include "data_inc/l06/D_L06_00160E90.inc"
    ;

char D_L06_00160EA0[16] DATA_SECTION(D_L06_00160EA0) =
#include "data_inc/l06/D_L06_00160EA0.inc"
    ;

char D_L06_00160EB0[16] DATA_SECTION(D_L06_00160EB0) =
#include "data_inc/l06/D_L06_00160EB0.inc"
    ;

char D_L06_00160EC0[8] DATA_SECTION(D_L06_00160EC0) =
#include "data_inc/l06/D_L06_00160EC0.inc"
    ;

char D_L06_00160EC8[] DATA_SECTION(D_L06_00160EC8) =
#include "data_inc/l06/D_L06_00160EC8.inc"
    ;

char D_L06_00160ED8[] DATA_SECTION(D_L06_00160ED8) =
#include "data_inc/l06/D_L06_00160ED8.inc"
    ;

char D_L06_00160EE0[16] DATA_SECTION(D_L06_00160EE0) =
#include "data_inc/l06/D_L06_00160EE0.inc"
    ;

char D_L06_00160EF0[8] DATA_SECTION(D_L06_00160EF0) =
#include "data_inc/l06/D_L06_00160EF0.inc"
    ;

char D_L06_00160EF8[8] DATA_SECTION(D_L06_00160EF8) =
#include "data_inc/l06/D_L06_00160EF8.inc"
    ;

char D_L06_00160F00[8] DATA_SECTION(D_L06_00160F00) =
#include "data_inc/l06/D_L06_00160F00.inc"
    ;

u32 D_L06_00160F08[] DATA_SECTION(D_L06_00160F08) = {
#include "data_inc/l06/D_L06_00160F08.inc"
};

char D_L06_00160F20[8] DATA_SECTION(D_L06_00160F20) =
#include "data_inc/l06/D_L06_00160F20.inc"
    ;

u32 D_L06_00160F28[] DATA_SECTION(D_L06_00160F28) = {
#include "data_inc/l06/D_L06_00160F28.inc"
};

u32 D_L06_00160F40[] DATA_SECTION(D_L06_00160F40) = {
#include "data_inc/l06/D_L06_00160F40.inc"
};

u32 D_L06_00160F60[] DATA_SECTION(D_L06_00160F60) = {
#include "data_inc/l06/D_L06_00160F60.inc"
};

u32 D_L06_00160F80[] DATA_SECTION(D_L06_00160F80) = {
#include "data_inc/l06/D_L06_00160F80.inc"
};

int gadgebot_container_blend_minuend_selector_gp DATA_SECTION(D_L06_00161900) = {0};

int gadgebot_container_blend_subtrahend_selector_gp DATA_SECTION(D_L06_00161904) = {
#include "data_inc/l06/D_L06_00161904.inc"
};

int gadgebot_container_blend_factor_selector_gp DATA_SECTION(D_L06_00161908) = {
#include "data_inc/l06/D_L06_00161908.inc"
};

int gadgebot_container_blend_addend_selector_gp DATA_SECTION(D_L06_0016190C) = {
#include "data_inc/l06/D_L06_0016190C.inc"
};

char gadgebot_container_blend_fixed_alpha_gp[4] DATA_SECTION(D_L06_00161910) =
#include "data_inc/l06/D_L06_00161910.inc"
    ;

char gadgebot_container_texture_index_gp[4] DATA_SECTION(D_L06_00161914) =
#include "data_inc/l06/D_L06_00161914.inc"
    ;

int gadgebot_container_quad_color_gp DATA_SECTION(D_L06_00161918) = {
#include "data_inc/l06/D_L06_00161918.inc"
};

u32 gadgebot_container_vertex_normal_scale_gp[] DATA_SECTION(D_L06_0016191C) = {
#include "data_inc/l06/D_L06_0016191C.inc"
};

short blarg_frog_suck_anims[] DATA_SECTION(D_L06_00161C80) = {
#include "data_inc/l06/D_L06_00161C80.inc"
};

float frog_facing_rotation_blend_factor_gp DATA_SECTION(D_L06_00161C90) =
#include "data_inc/l06/D_L06_00161C90.inc"
    ;

float frog_glow_phase_rate_degrees_gp DATA_SECTION(D_L06_00161C94) =
#include "data_inc/l06/D_L06_00161C94.inc"
    ;

int frog_glow_color_start_gp DATA_SECTION(D_L06_00161C98) = {
#include "data_inc/l06/D_L06_00161C98.inc"
};

int frog_glow_color_end_gp DATA_SECTION(D_L06_00161C9C) = {
#include "data_inc/l06/D_L06_00161C9C.inc"
};

int l06_frog_updates_disabled DATA_SECTION(D_L06_00161CA0) = {0};

int frog_look_turn_count DATA_SECTION(D_L06_00161CA4) = {0};

s32 frog_death_spark_burst_count DATA_SECTION(D_L06_00161CA8) = {
#include "data_inc/l06/D_L06_00161CA8.inc"
};

char frog_death_sparks_per_burst[4] DATA_SECTION(D_L06_00161CAC) =
#include "data_inc/l06/D_L06_00161CAC.inc"
    ;

float frog_death_spark_burst_position_jitter_bound DATA_SECTION(D_L06_00161CB0) =
#include "data_inc/l06/D_L06_00161CB0.inc"
    ;

float frog_death_spark_position_jitter_bound DATA_SECTION(D_L06_00161CB4) =
#include "data_inc/l06/D_L06_00161CB4.inc"
    ;

float frog_death_spark_velocity_jitter_bound DATA_SECTION(D_L06_00161CB8) =
#include "data_inc/l06/D_L06_00161CB8.inc"
    ;

float frog_death_spark_horizontal_speed_min DATA_SECTION(D_L06_00161CBC) =
#include "data_inc/l06/D_L06_00161CBC.inc"
    ;

float frog_death_spark_horizontal_speed_max DATA_SECTION(D_L06_00161CC0) =
#include "data_inc/l06/D_L06_00161CC0.inc"
    ;

float frog_death_spark_vertical_speed_min DATA_SECTION(D_L06_00161CC4) =
#include "data_inc/l06/D_L06_00161CC4.inc"
    ;

float frog_death_spark_vertical_speed_max DATA_SECTION(D_L06_00161CC8) =
#include "data_inc/l06/D_L06_00161CC8.inc"
    ;

float frog_death_spark_gravity DATA_SECTION(D_L06_00161CCC) =
#include "data_inc/l06/D_L06_00161CCC.inc"
    ;

float blarg_frog_spark_start_size DATA_SECTION(D_L06_00161CD0) =
#include "data_inc/l06/D_L06_00161CD0.inc"
    ;

float blarg_frog_spark_end_size DATA_SECTION(D_L06_00161CD4) =
#include "data_inc/l06/D_L06_00161CD4.inc"
    ;

s32 frog_death_spark_start_color_a DATA_SECTION(D_L06_00161CD8) = {
#include "data_inc/l06/D_L06_00161CD8.inc"
};

char frog_death_spark_end_color_a[4] DATA_SECTION(D_L06_00161CDC) =
#include "data_inc/l06/D_L06_00161CDC.inc"
    ;

s32 frog_death_spark_start_color_b DATA_SECTION(D_L06_00161CE0) = {
#include "data_inc/l06/D_L06_00161CE0.inc"
};

char frog_death_spark_end_color_b[4] DATA_SECTION(D_L06_00161CE4) =
#include "data_inc/l06/D_L06_00161CE4.inc"
    ;

char frog_death_spark_in_ticks_base[4] DATA_SECTION(D_L06_00161CE8) =
#include "data_inc/l06/D_L06_00161CE8.inc"
    ;

s32 frog_death_spark_out_ticks_base DATA_SECTION(D_L06_00161CEC) = {
#include "data_inc/l06/D_L06_00161CEC.inc"
};

char frog_death_spark_random_ticks_base[4] DATA_SECTION(D_L06_00161CF0) =
#include "data_inc/l06/D_L06_00161CF0.inc"
    ;

u32 frog_death_spark_push_scale_max[] DATA_SECTION(D_L06_00161CF4) = {
#include "data_inc/l06/D_L06_00161CF4.inc"
};

float gadgebot_lamp_z_offset DATA_SECTION(D_L06_00161D70) =
#include "data_inc/l06/D_L06_00161D70.inc"
    ;

int cached_gadgebot_target_count_gp DATA_SECTION(D_L06_00161D74) = {0};

int gadgebot_target_cache_frame_gp DATA_SECTION(D_L06_00161D78) = {
#include "data_inc/l06/D_L06_00161D78.inc"
};

float toxic_gas_puff_speed DATA_SECTION(D_L06_00161D7C) =
#include "data_inc/l06/D_L06_00161D7C.inc"
    ;

float toxic_gas_vent_max_collision_range_gp DATA_SECTION(D_L06_00161D80) =
#include "data_inc/l06/D_L06_00161D80.inc"
    ;

float toxic_gas_puff_start_size DATA_SECTION(D_L06_00161D84) =
#include "data_inc/l06/D_L06_00161D84.inc"
    ;

float toxic_gas_puff_end_size DATA_SECTION(D_L06_00161D88) =
#include "data_inc/l06/D_L06_00161D88.inc"
    ;

int toxic_gas_puff_start_color DATA_SECTION(D_L06_00161D8C) = {
#include "data_inc/l06/D_L06_00161D8C.inc"
};

int toxic_gas_puff_end_color DATA_SECTION(D_L06_00161D90) = {
#include "data_inc/l06/D_L06_00161D90.inc"
};

int toxic_gas_puff_in_ticks_min DATA_SECTION(D_L06_00161D94) = {
#include "data_inc/l06/D_L06_00161D94.inc"
};

int toxic_gas_puff_in_ticks_max DATA_SECTION(D_L06_00161D98) = {
#include "data_inc/l06/D_L06_00161D98.inc"
};

int toxic_gas_puff_mid_ticks_min DATA_SECTION(D_L06_00161D9C) = {
#include "data_inc/l06/D_L06_00161D9C.inc"
};

char toxic_gas_puff_mid_ticks_max[4] DATA_SECTION(D_L06_00161DA0) =
#include "data_inc/l06/D_L06_00161DA0.inc"
    ;

int toxic_gas_puff_out_ticks DATA_SECTION(D_L06_00161DA4) = {
#include "data_inc/l06/D_L06_00161DA4.inc"
};

float toxic_gas_puff_drift DATA_SECTION(D_L06_00161DA8) =
#include "data_inc/l06/D_L06_00161DA8.inc"
    ;

float toxic_gas_puff_drift_scale DATA_SECTION(D_L06_00161DAC) =
#include "data_inc/l06/D_L06_00161DAC.inc"
    ;

float toxic_gas_puff_spread DATA_SECTION(D_L06_00161DB0) =
#include "data_inc/l06/D_L06_00161DB0.inc"
    ;

float toxic_gas_vent_near_info_30 DATA_SECTION(D_L06_00161DB4) =
#include "data_inc/l06/D_L06_00161DB4.inc"
    ;

float toxic_gas_vent_near_info_34[] DATA_SECTION(D_L06_00161DB8) = {
#include "data_inc/l06/D_L06_00161DB8.inc"
};

float iris_door_turn_acceleration_degrees DATA_SECTION(D_L06_00161DC8) =
#include "data_inc/l06/D_L06_00161DC8.inc"
    ;

float iris_door_turn_deceleration_degrees DATA_SECTION(D_L06_00161DCC) =
#include "data_inc/l06/D_L06_00161DCC.inc"
    ;

float iris_door_turn_speed_degrees DATA_SECTION(D_L06_00161DD0) =
#include "data_inc/l06/D_L06_00161DD0.inc"
    ;

float iris_door_hero_cannot_open DATA_SECTION(D_L06_00161DD4) = 0;

u32 iris_door_blade_offset[] DATA_SECTION(D_L06_00161DD8) = {
#include "data_inc/l06/D_L06_00161DD8.inc"
};

float drawbridge_first_row_local_offset_gp[] DATA_SECTION(D_L06_00161DE0) = {
#include "data_inc/l06/D_L06_00161DE0.inc"
};

float drawbridge_second_row_local_offset_gp[] DATA_SECTION(D_L06_00161DF0) = {
#include "data_inc/l06/D_L06_00161DF0.inc"
};

float drawbridge_min_segment_distance_base_gp DATA_SECTION(D_L06_00161E00) =
#include "data_inc/l06/D_L06_00161E00.inc"
    ;

float drawbridge_min_segment_distance_step_gp DATA_SECTION(D_L06_00161E04) =
#include "data_inc/l06/D_L06_00161E04.inc"
    ;

float drawbridge_slide DATA_SECTION(D_L06_00161E08) = 0;

float drawbridge_fold_angle DATA_SECTION(D_L06_00161E0C) = 0;

float drawbridge_upper_fold_angle DATA_SECTION(D_L06_00161E10) = 0;

float drawbridge_extension_max_speed_gp DATA_SECTION(D_L06_00161E14) =
#include "data_inc/l06/D_L06_00161E14.inc"
    ;

float drawbridge_fold_max_speed DATA_SECTION(D_L06_00161E18) =
#include "data_inc/l06/D_L06_00161E18.inc"
    ;

float drawbridge_upper_fold_max_speed DATA_SECTION(D_L06_00161E1C) =
#include "data_inc/l06/D_L06_00161E1C.inc"
    ;

float drawbridge_extension_acceleration_gp DATA_SECTION(D_L06_00161E20) =
#include "data_inc/l06/D_L06_00161E20.inc"
    ;

float drawbridge_fold_acceleration DATA_SECTION(D_L06_00161E24) =
#include "data_inc/l06/D_L06_00161E24.inc"
    ;

float drawbridge_upper_fold_acceleration DATA_SECTION(D_L06_00161E28) =
#include "data_inc/l06/D_L06_00161E28.inc"
    ;

float drawbridge_extension_speed DATA_SECTION(D_L06_00161E2C) = 0;

float drawbridge_fold_speed DATA_SECTION(D_L06_00161E30) = 0;

float drawbridge_upper_fold_speed[2] DATA_SECTION(D_L06_00161E34) = {0};

float drawbridge_fold_start_slide DATA_SECTION(D_L06_00161E3C) =
#include "data_inc/l06/D_L06_00161E3C.inc"
    ;

float drawbridge_upper_fold_start_angle[] DATA_SECTION(D_L06_00161E40) = {
#include "data_inc/l06/D_L06_00161E40.inc"
};

int l06_beam_barrier_gs_alpha_a_selector DATA_SECTION(D_L06_00161E60) = {0};

int l06_beam_barrier_gs_alpha_b_selector DATA_SECTION(D_L06_00161E64) = {
#include "data_inc/l06/D_L06_00161E64.inc"
};

int l06_beam_barrier_gs_alpha_c_selector DATA_SECTION(D_L06_00161E68) = {0};

u32 l06_beam_barrier_gs_alpha_d_selector[] DATA_SECTION(D_L06_00161E6C) = {
#include "data_inc/l06/D_L06_00161E6C.inc"
};

int beam_barrier_strand_color DATA_SECTION(D_L06_00161E80) = {
#include "data_inc/l06/D_L06_00161E80.inc"
};

int l06_beam_barrier_strand_color_at_ends DATA_SECTION(D_L06_00161E84) = {
#include "data_inc/l06/D_L06_00161E84.inc"
};

float beam_barrier_texture_u_step_gp DATA_SECTION(D_L06_00161E88) =
#include "data_inc/l06/D_L06_00161E88.inc"
    ;

float l06_beam_barrier_texture_u_phase DATA_SECTION(D_L06_00161E8C) = 0;

float beam_barrier_render_phase_speed_gp DATA_SECTION(D_L06_00161E90) =
#include "data_inc/l06/D_L06_00161E90.inc"
    ;

float beam_barrier_strand_jitter_max_speed_gp DATA_SECTION(D_L06_00161E94) =
#include "data_inc/l06/D_L06_00161E94.inc"
    ;

float l06_beam_barrier_strand_length DATA_SECTION(D_L06_00161E98) =
#include "data_inc/l06/D_L06_00161E98.inc"
    ;

float l06_beam_barrier_transform_scale DATA_SECTION(D_L06_00161E9C) =
#include "data_inc/l06/D_L06_00161E9C.inc"
    ;

float beam_barrier_rotation_x_speed_degrees_gp DATA_SECTION(D_L06_00161EA0) =
#include "data_inc/l06/D_L06_00161EA0.inc"
    ;

float beam_barrier_class_scale_multiplier_gp DATA_SECTION(D_L06_00161EA4) =
#include "data_inc/l06/D_L06_00161EA4.inc"
    ;

float beam_barrier_collision_z_offset_gp DATA_SECTION(D_L06_00161EA8) =
#include "data_inc/l06/D_L06_00161EA8.inc"
    ;

int beam_barrier_burst_color_from_gp DATA_SECTION(D_L06_00161EAC) = {
#include "data_inc/l06/D_L06_00161EAC.inc"
};

int beam_barrier_burst_color_to_gp DATA_SECTION(D_L06_00161EB0) = {
#include "data_inc/l06/D_L06_00161EB0.inc"
};

float beam_barrier_burst_scale_min_gp DATA_SECTION(D_L06_00161EB4) =
#include "data_inc/l06/D_L06_00161EB4.inc"
    ;

float beam_barrier_burst_scale_max_gp DATA_SECTION(D_L06_00161EB8) =
#include "data_inc/l06/D_L06_00161EB8.inc"
    ;

int beam_barrier_burst_lifetime_min_frames_gp DATA_SECTION(D_L06_00161EBC) = {
#include "data_inc/l06/D_L06_00161EBC.inc"
};

char beam_barrier_burst_lifetime_max_frames_gp[4] DATA_SECTION(D_L06_00161EC0) =
#include "data_inc/l06/D_L06_00161EC0.inc"
    ;

float beam_barrier_burst_drift_min_speed_gp DATA_SECTION(D_L06_00161EC4) =
#include "data_inc/l06/D_L06_00161EC4.inc"
    ;

float beam_barrier_burst_drift_max_speed_gp[] DATA_SECTION(D_L06_00161EC8) = {
#include "data_inc/l06/D_L06_00161EC8.inc"
};

int beam_barrier_strand_timers DATA_SECTION(D_L06_00161ED0) = {0};

u32 D_L06_00161ED4 DATA_SECTION(D_L06_00161ED4) = 0;

u32 D_L06_00161ED8 DATA_SECTION(D_L06_00161ED8) = 0;

u32 D_L06_00161EDC DATA_SECTION(D_L06_00161EDC) = 0;

int beam_barrier_strand_life DATA_SECTION(D_L06_00161EE0) = {0};

int beam_barrier_strand_fade_ticks DATA_SECTION(D_L06_00161EE4) = {0};

float energy_sphere_holder_beam_color_start_gp DATA_SECTION(D_L06_00161EE8) =
#include "data_inc/l06/D_L06_00161EE8.inc"
    ;

int energy_sphere_holder_beam_color_end_gp DATA_SECTION(D_L06_00161EEC) = {
#include "data_inc/l06/D_L06_00161EEC.inc"
};

int energy_sphere_holder_beam_blends_gp DATA_SECTION(D_L06_00161EF0) = {
#include "data_inc/l06/D_L06_00161EF0.inc"
};

char energy_sphere_holder_beam_texture_index_gp[4] DATA_SECTION(D_L06_00161EF4) =
#include "data_inc/l06/D_L06_00161EF4.inc"
    ;

int energy_sphere_holder_spark_color_gp DATA_SECTION(D_L06_00161EF8) = {
#include "data_inc/l06/D_L06_00161EF8.inc"
};

float energy_sphere_holder_spark_size_scale_gp DATA_SECTION(D_L06_00161EFC) =
#include "data_inc/l06/D_L06_00161EFC.inc"
    ;

int energy_sphere_holder_spark_lifetime_frames_gp DATA_SECTION(D_L06_00161F00) = {
#include "data_inc/l06/D_L06_00161F00.inc"
};

float energy_sphere_rotation_rate_x_degrees_gp DATA_SECTION(D_L06_00161F04) =
#include "data_inc/l06/D_L06_00161F04.inc"
    ;

float energy_sphere_rotation_rate_y_degrees_gp DATA_SECTION(D_L06_00161F08) =
#include "data_inc/l06/D_L06_00161F08.inc"
    ;

float energy_sphere_rotation_rate_z_degrees_gp DATA_SECTION(D_L06_00161F0C) =
#include "data_inc/l06/D_L06_00161F0C.inc"
    ;

float blarg_energy_sphere_scale_factor DATA_SECTION(D_L06_00161F10) =
#include "data_inc/l06/D_L06_00161F10.inc"
    ;

float energy_sphere_destruction_speed_range_start_gp DATA_SECTION(D_L06_00161F14) =
#include "data_inc/l06/D_L06_00161F14.inc"
    ;

float energy_sphere_destruction_speed_range_end_gp[] DATA_SECTION(D_L06_00161F18) = {
#include "data_inc/l06/D_L06_00161F18.inc"
};

u32 l06_energy_sphere_destruction_particle_lifetime DATA_SECTION(D_L06_00161F24) =
#include "data_inc/l06/D_L06_00161F24.inc"
    ;

int energy_sphere_destruction_nonzero_branch_color_start_gp DATA_SECTION(D_L06_00161F28) = {
#include "data_inc/l06/D_L06_00161F28.inc"
};

float energy_sphere_destruction_nonzero_branch_color_end_gp DATA_SECTION(D_L06_00161F2C) =
#include "data_inc/l06/D_L06_00161F2C.inc"
    ;

int energy_sphere_destruction_zero_branch_color_start_gp DATA_SECTION(D_L06_00161F30) = {
#include "data_inc/l06/D_L06_00161F30.inc"
};

float energy_sphere_destruction_zero_branch_color_end_gp DATA_SECTION(D_L06_00161F34) =
#include "data_inc/l06/D_L06_00161F34.inc"
    ;

float energy_sphere_destruction_scale_range_start_gp DATA_SECTION(D_L06_00161F38) =
#include "data_inc/l06/D_L06_00161F38.inc"
    ;

float energy_sphere_destruction_scale_range_end_gp DATA_SECTION(D_L06_00161F3C) =
#include "data_inc/l06/D_L06_00161F3C.inc"
    ;

float alien_snapper_scale DATA_SECTION(D_L06_00161F40) =
#include "data_inc/l06/D_L06_00161F40.inc"
    ;

float l06_alien_snapper_gravity[] DATA_SECTION(D_L06_00161F44) = {
#include "data_inc/l06/D_L06_00161F44.inc"
};

float l06_alien_snapper_bite_approach_radius DATA_SECTION(D_L06_00161F54) =
#include "data_inc/l06/D_L06_00161F54.inc"
    ;

float l06_alien_snapper_max_home_distance[] DATA_SECTION(D_L06_00161F58) = {
#include "data_inc/l06/D_L06_00161F58.inc"
};

float l06_alien_snapper_base_targeting_radius DATA_SECTION(D_L06_00161F60) =
#include "data_inc/l06/D_L06_00161F60.inc"
    ;

float l06_alien_snapper_retreat_distance_limit DATA_SECTION(D_L06_00161F64) =
#include "data_inc/l06/D_L06_00161F64.inc"
    ;

float alien_snapper_gap_angle_limit_degrees_gp DATA_SECTION(D_L06_00161F68) =
#include "data_inc/l06/D_L06_00161F68.inc"
    ;

int l06_alien_snapper_retreat_bite_override_enabled DATA_SECTION(D_L06_00161F6C) = {
#include "data_inc/l06/D_L06_00161F6C.inc"
};

int l06_alien_snapper_retreat_bite_start_frame DATA_SECTION(D_L06_00161F70) = {0};

float alien_snapper_glow_phase_speed_degrees_gp DATA_SECTION(D_L06_00161F74) =
#include "data_inc/l06/D_L06_00161F74.inc"
    ;

int l06_alien_snapper_glow_gray_color DATA_SECTION(D_L06_00161F78) = {
#include "data_inc/l06/D_L06_00161F78.inc"
};

int l06_alien_snapper_glow_tinted_color DATA_SECTION(D_L06_00161F7C) = {
#include "data_inc/l06/D_L06_00161F7C.inc"
};

int alien_queen_head_joint DATA_SECTION(D_L06_00161F80) = {
#include "data_inc/l06/D_L06_00161F80.inc"
};

float alien_queen_walk_speed DATA_SECTION(D_L06_00161F84) =
#include "data_inc/l06/D_L06_00161F84.inc"
    ;

float alien_queen_orbit_speed_gp DATA_SECTION(D_L06_00161F88) =
#include "data_inc/l06/D_L06_00161F88.inc"
    ;

float alien_queen_movement_acceleration_gp DATA_SECTION(D_L06_00161F8C) =
#include "data_inc/l06/D_L06_00161F8C.inc"
    ;

float alien_queen_attack_range DATA_SECTION(D_L06_00161F90) =
#include "data_inc/l06/D_L06_00161F90.inc"
    ;

float alien_queen_back_off_range DATA_SECTION(D_L06_00161F94) =
#include "data_inc/l06/D_L06_00161F94.inc"
    ;

float alien_queen_attack_arc DATA_SECTION(D_L06_00161F98) =
#include "data_inc/l06/D_L06_00161F98.inc"
    ;

float alien_queen_glow_phase_speed_degrees_gp DATA_SECTION(D_L06_00161F9C) =
#include "data_inc/l06/D_L06_00161F9C.inc"
    ;

int l06_alien_queen_glow_tween_start_color DATA_SECTION(D_L06_00161FA0) = {
#include "data_inc/l06/D_L06_00161FA0.inc"
};

u32 l06_alien_queen_glow_tween_end_color[] DATA_SECTION(D_L06_00161FA4) = {
#include "data_inc/l06/D_L06_00161FA4.inc"
};

float split_door_open_distance DATA_SECTION(D_L06_00161FAC) =
#include "data_inc/l06/D_L06_00161FAC.inc"
    ;

float split_door_lower_open_distance DATA_SECTION(D_L06_00161FB0) =
#include "data_inc/l06/D_L06_00161FB0.inc"
    ;

float split_door_jam_distance DATA_SECTION(D_L06_00161FB4) =
#include "data_inc/l06/D_L06_00161FB4.inc"
    ;

float split_door_lower_jam_distance DATA_SECTION(D_L06_00161FB8) =
#include "data_inc/l06/D_L06_00161FB8.inc"
    ;

float split_door_jam_tilt DATA_SECTION(D_L06_00161FBC) =
#include "data_inc/l06/D_L06_00161FBC.inc"
    ;

float split_door_lower_jam_tilt DATA_SECTION(D_L06_00161FC0) =
#include "data_inc/l06/D_L06_00161FC0.inc"
    ;

float split_door_jam_accel DATA_SECTION(D_L06_00161FC4) =
#include "data_inc/l06/D_L06_00161FC4.inc"
    ;

float split_door_jam_decel DATA_SECTION(D_L06_00161FC8) =
#include "data_inc/l06/D_L06_00161FC8.inc"
    ;

float split_door_jam_max_speed DATA_SECTION(D_L06_00161FCC) =
#include "data_inc/l06/D_L06_00161FCC.inc"
    ;

float split_door_jam_tilt_accel DATA_SECTION(D_L06_00161FD0) =
#include "data_inc/l06/D_L06_00161FD0.inc"
    ;

float split_door_jam_tilt_decel DATA_SECTION(D_L06_00161FD4) =
#include "data_inc/l06/D_L06_00161FD4.inc"
    ;

float split_door_jam_tilt_max_speed DATA_SECTION(D_L06_00161FD8) =
#include "data_inc/l06/D_L06_00161FD8.inc"
    ;

char split_door_rest_ticks_min[4] DATA_SECTION(D_L06_00161FDC) =
#include "data_inc/l06/D_L06_00161FDC.inc"
    ;

int split_door_rest_ticks_max DATA_SECTION(D_L06_00161FE0) = {
#include "data_inc/l06/D_L06_00161FE0.inc"
};

int split_door_jerk_ticks_min DATA_SECTION(D_L06_00161FE4) = {
#include "data_inc/l06/D_L06_00161FE4.inc"
};

int split_door_jerk_ticks_max DATA_SECTION(D_L06_00161FE8) = {
#include "data_inc/l06/D_L06_00161FE8.inc"
};

float split_door_jam_repeats DATA_SECTION(D_L06_00161FEC) = 0;

float blarg_lift_scale DATA_SECTION(D_L06_00161FF0) =
#include "data_inc/l06/D_L06_00161FF0.inc"
    ;

float blarg_lift_max_speed DATA_SECTION(D_L06_00161FF4) =
#include "data_inc/l06/D_L06_00161FF4.inc"
    ;

float blarg_lift_acceleration DATA_SECTION(D_L06_00161FF8) =
#include "data_inc/l06/D_L06_00161FF8.inc"
    ;

int blarg_lift_pulse_dim_color DATA_SECTION(D_L06_00161FFC) = {
#include "data_inc/l06/D_L06_00161FFC.inc"
};

int blarg_lift_pulse_bright_color DATA_SECTION(D_L06_00162000) = {
#include "data_inc/l06/D_L06_00162000.inc"
};

int blarg_lift_moving_color DATA_SECTION(D_L06_00162004) = {
#include "data_inc/l06/D_L06_00162004.inc"
};

int blarg_lift_hydrodisplacer_scene_seen DATA_SECTION(D_L06_00162008) = {
#include "data_inc/l06/D_L06_00162008.inc"
};

int dual_texture_mesh_blend_color_a_selector_gp DATA_SECTION(D_L06_0016200C) = {0};

int dual_texture_mesh_blend_color_b_selector_gp DATA_SECTION(D_L06_00162010) = {
#include "data_inc/l06/D_L06_00162010.inc"
};

int dual_texture_mesh_blend_alpha_c_selector_gp DATA_SECTION(D_L06_00162014) = {0};

int dual_texture_mesh_blend_color_d_selector_gp DATA_SECTION(D_L06_00162018) = {
#include "data_inc/l06/D_L06_00162018.inc"
};

int dual_texture_mesh_blend_fixed_alpha_gp DATA_SECTION(D_L06_0016201C) = {
#include "data_inc/l06/D_L06_0016201C.inc"
};

int dual_texture_mesh_first_pass_texture_index_gp DATA_SECTION(D_L06_00162020) = {
#include "data_inc/l06/D_L06_00162020.inc"
};

unsigned int l06_dual_texture_mesh_first_pass_vertex_color DATA_SECTION(D_L06_00162024) = {
#include "data_inc/l06/D_L06_00162024.inc"
};

int dual_texture_mesh_second_pass_vertex_color_gp DATA_SECTION(D_L06_00162028) = {
#include "data_inc/l06/D_L06_00162028.inc"
};

float dual_texture_mesh_position_scale_gp DATA_SECTION(D_L06_0016202C) =
#include "data_inc/l06/D_L06_0016202C.inc"
    ;

float dual_texture_mesh_first_pass_u_offset_multiplier_gp DATA_SECTION(D_L06_00162030) =
#include "data_inc/l06/D_L06_00162030.inc"
    ;

float dual_texture_mesh_first_pass_v_offset_multiplier_gp DATA_SECTION(D_L06_00162034) =
#include "data_inc/l06/D_L06_00162034.inc"
    ;

float space_commando_scale DATA_SECTION(D_L06_00162038) =
#include "data_inc/l06/D_L06_00162038.inc"
    ;

float space_commando_sight_range DATA_SECTION(D_L06_0016203C) =
#include "data_inc/l06/D_L06_0016203C.inc"
    ;

float space_commando_hit_knockback_speed DATA_SECTION(D_L06_00162040) =
#include "data_inc/l06/D_L06_00162040.inc"
    ;

float space_commando_hit_knockback_lift DATA_SECTION(D_L06_00162044) =
#include "data_inc/l06/D_L06_00162044.inc"
    ;

float space_commando_death_knockback_speed DATA_SECTION(D_L06_00162048) =
#include "data_inc/l06/D_L06_00162048.inc"
    ;

float space_commando_death_knockback_lift DATA_SECTION(D_L06_0016204C) =
#include "data_inc/l06/D_L06_0016204C.inc"
    ;

char space_commando_aim_ticks[4] DATA_SECTION(D_L06_00162050) =
#include "data_inc/l06/D_L06_00162050.inc"
    ;

float space_commando_melee_range DATA_SECTION(D_L06_00162054) =
#include "data_inc/l06/D_L06_00162054.inc"
    ;

float blarg_space_commando_walk_speed DATA_SECTION(D_L06_00162058) =
#include "data_inc/l06/D_L06_00162058.inc"
    ;

float space_commando_vehicle_melee_anim_speed DATA_SECTION(D_L06_0016205C) =
#include "data_inc/l06/D_L06_0016205C.inc"
    ;

float space_commando_beam_spread_speed DATA_SECTION(D_L06_00162060) =
#include "data_inc/l06/D_L06_00162060.inc"
    ;

float space_commando_beam_fan_degrees DATA_SECTION(D_L06_00162064) =
#include "data_inc/l06/D_L06_00162064.inc"
    ;

int space_commando_beam_ticks DATA_SECTION(D_L06_00162068) = {
#include "data_inc/l06/D_L06_00162068.inc"
};

s32 beam_blend_minuend_selector_gp DATA_SECTION(D_L06_0016206C) = {0};

s32 beam_blend_subtrahend_selector_gp DATA_SECTION(D_L06_00162070) = {
#include "data_inc/l06/D_L06_00162070.inc"
};

s32 beam_blend_alpha_multiplier_selector_gp DATA_SECTION(D_L06_00162074) = {0};

s32 beam_blend_addend_selector_gp DATA_SECTION(D_L06_00162078) = {
#include "data_inc/l06/D_L06_00162078.inc"
};

s32 beam_blend_fixed_alpha_gp DATA_SECTION(D_L06_0016207C) = {
#include "data_inc/l06/D_L06_0016207C.inc"
};

s32 space_commando_beam_texture DATA_SECTION(D_L06_00162080) = {
#include "data_inc/l06/D_L06_00162080.inc"
};

s32 space_commando_beam_outer_color_a DATA_SECTION(D_L06_00162084) = {0};

s32 space_commando_beam_outer_color_b DATA_SECTION(D_L06_00162088) = {
#include "data_inc/l06/D_L06_00162088.inc"
};

s32 space_commando_beam_inner_color_a DATA_SECTION(D_L06_0016208C) = {0};

s32 space_commando_beam_inner_color_b DATA_SECTION(D_L06_00162090) = {
#include "data_inc/l06/D_L06_00162090.inc"
};

u32 space_commando_beam_spark_start_color_gp DATA_SECTION(D_L06_00162094) =
#include "data_inc/l06/D_L06_00162094.inc"
    ;

float space_commando_beam_spark_end_color_gp DATA_SECTION(D_L06_00162098) =
#include "data_inc/l06/D_L06_00162098.inc"
    ;

float space_commando_beam_spark_start_size DATA_SECTION(D_L06_0016209C) =
#include "data_inc/l06/D_L06_0016209C.inc"
    ;

float space_commando_beam_spark_end_size DATA_SECTION(D_L06_001620A0) =
#include "data_inc/l06/D_L06_001620A0.inc"
    ;

float space_commando_beam_spark_in_ticks_min DATA_SECTION(D_L06_001620A4) =
#include "data_inc/l06/D_L06_001620A4.inc"
    ;

float space_commando_beam_spark_in_ticks_max DATA_SECTION(D_L06_001620A8) =
#include "data_inc/l06/D_L06_001620A8.inc"
    ;

float space_commando_beam_spark_mid_ticks_min DATA_SECTION(D_L06_001620AC) =
#include "data_inc/l06/D_L06_001620AC.inc"
    ;

float space_commando_beam_spark_mid_ticks_max DATA_SECTION(D_L06_001620B0) =
#include "data_inc/l06/D_L06_001620B0.inc"
    ;

float space_commando_beam_spark_out_ticks_min DATA_SECTION(D_L06_001620B4) =
#include "data_inc/l06/D_L06_001620B4.inc"
    ;

float space_commando_beam_spark_out_ticks_max DATA_SECTION(D_L06_001620B8) =
#include "data_inc/l06/D_L06_001620B8.inc"
    ;

float space_commando_beam_spark_speed_min DATA_SECTION(D_L06_001620BC) =
#include "data_inc/l06/D_L06_001620BC.inc"
    ;

float space_commando_beam_spark_speed_max DATA_SECTION(D_L06_001620C0) =
#include "data_inc/l06/D_L06_001620C0.inc"
    ;

float space_commando_beam_spark_lift_min DATA_SECTION(D_L06_001620C4) =
#include "data_inc/l06/D_L06_001620C4.inc"
    ;

float space_commando_beam_spark_lift_max DATA_SECTION(D_L06_001620C8) =
#include "data_inc/l06/D_L06_001620C8.inc"
    ;

float space_commando_beam_spark_chance DATA_SECTION(D_L06_001620CC) =
#include "data_inc/l06/D_L06_001620CC.inc"
    ;

u32 space_commando_beam_spark_texture_gp DATA_SECTION(D_L06_001620D0) =
#include "data_inc/l06/D_L06_001620D0.inc"
    ;

char blarg_tube_fade_ticks[4] DATA_SECTION(D_L06_001620D4) =
#include "data_inc/l06/D_L06_001620D4.inc"
    ;

float blarg_tube_scale DATA_SECTION(D_L06_001620D8) =
#include "data_inc/l06/D_L06_001620D8.inc"
    ;

float blarg_tube_base_z DATA_SECTION(D_L06_001620DC) =
#include "data_inc/l06/D_L06_001620DC.inc"
    ;

float blarg_tube_camera_pitch_deg DATA_SECTION(D_L06_001620E0) =
#include "data_inc/l06/D_L06_001620E0.inc"
    ;

int blarg_tube_alpha_a DATA_SECTION(D_L06_001620E4) = {0};

int blarg_tube_alpha_b DATA_SECTION(D_L06_001620E8) = {
#include "data_inc/l06/D_L06_001620E8.inc"
};

int blarg_tube_alpha_c DATA_SECTION(D_L06_001620EC) = {0};

int blarg_tube_alpha_d DATA_SECTION(D_L06_001620F0) = {
#include "data_inc/l06/D_L06_001620F0.inc"
};

int blarg_tube_texture DATA_SECTION(D_L06_001620F4) = {
#include "data_inc/l06/D_L06_001620F4.inc"
};

int blarg_tube_alpha_fix DATA_SECTION(D_L06_001620F8) = {
#include "data_inc/l06/D_L06_001620F8.inc"
};

u32 blarg_tube_color[] DATA_SECTION(D_L06_001620FC) = {
#include "data_inc/l06/D_L06_001620FC.inc"
};

float blarg_tube_mesh_scale[] DATA_SECTION(D_L06_00162104) = {
#include "data_inc/l06/D_L06_00162104.inc"
};

u32 spinning_fragment_scale_factor_gp[] DATA_SECTION(D_L06_00162110) = {
#include "data_inc/l06/D_L06_00162110.inc"
};

float warship_bob_height[] DATA_SECTION(D_L06_00162120) = {
#include "data_inc/l06/D_L06_00162120.inc"
};

float blarg_sequence_camera_pos_damping DATA_SECTION(D_L06_00162128) =
#include "data_inc/l06/D_L06_00162128.inc"
    ;

float blarg_sequence_camera_pos_stiffness DATA_SECTION(D_L06_0016212C) =
#include "data_inc/l06/D_L06_0016212C.inc"
    ;

float blarg_sequence_camera_pos_max_speed DATA_SECTION(D_L06_00162130) = 0;

float blarg_sequence_camera_turn_damping DATA_SECTION(D_L06_00162134) =
#include "data_inc/l06/D_L06_00162134.inc"
    ;

float blarg_sequence_camera_turn_stiffness[] DATA_SECTION(D_L06_00162138) = {
#include "data_inc/l06/D_L06_00162138.inc"
};

float blarg_sequence_camera_turn_max_speed[2] DATA_SECTION(D_L06_00162140) = {0};

short blarg_random_line_used[2] DATA_SECTION(D_L06_00162148) = {0};

int blarg_random_line_used_1 DATA_SECTION(D_L06_0016214C) = {0};

int blarg_random_line_used_2 DATA_SECTION(D_L06_00162150) = {0};

float l06_linked_sequence_post_path_countdown_duration DATA_SECTION(D_L06_00162154) =
#include "data_inc/l06/D_L06_00162154.inc"
    ;

char timer_text_center_x_gp[4] DATA_SECTION(D_L06_00162158) =
#include "data_inc/l06/D_L06_00162158.inc"
    ;

u32 timer_text_y_gp DATA_SECTION(D_L06_0016215C) =
#include "data_inc/l06/D_L06_0016215C.inc"
    ;

short timer_text_color_at_zero_blend_gp[] DATA_SECTION(D_L06_00162160) = {
#include "data_inc/l06/D_L06_00162160.inc"
};

u32 timer_text_color_at_unit_blend_gp DATA_SECTION(D_L06_00162164) =
#include "data_inc/l06/D_L06_00162164.inc"
    ;

short timer_frame_top_offset[] DATA_SECTION(D_L06_00162168) = {
#include "data_inc/l06/D_L06_00162168.inc"
};

u32 timer_frame_bottom_offset DATA_SECTION(D_L06_0016216C) =
#include "data_inc/l06/D_L06_0016216C.inc"
    ;

short timer_frame_left_x_addend_gp[] DATA_SECTION(D_L06_00162170) = {
#include "data_inc/l06/D_L06_00162170.inc"
};

char timer_frame_right_x_addend_gp[4] DATA_SECTION(D_L06_00162174) =
#include "data_inc/l06/D_L06_00162174.inc"
    ;

char timer_frame_alpha[12] DATA_SECTION(D_L06_00162178) =
#include "data_inc/l06/D_L06_00162178.inc"
    ;

float shuttle_scale_at_warship DATA_SECTION(D_L06_00162184) =
#include "data_inc/l06/D_L06_00162184.inc"
    ;

u32 shuttle_scale[] DATA_SECTION(D_L06_00162188) = {
#include "data_inc/l06/D_L06_00162188.inc"
};

int shuttle_forced_return_requested_gp DATA_SECTION(D_L06_00162190) = {0};

int shuttle_flash_requested DATA_SECTION(D_L06_00162194) = {0};

int shuttle_flash_ticks DATA_SECTION(D_L06_00162198) = {
#include "data_inc/l06/D_L06_00162198.inc"
};

int l06_shuttle_projected_sprite_start_color DATA_SECTION(D_L06_0016219C) = {
#include "data_inc/l06/D_L06_0016219C.inc"
};

int l06_shuttle_projected_sprite_end_color DATA_SECTION(D_L06_001621A0) = {
#include "data_inc/l06/D_L06_001621A0.inc"
};

float l06_shuttle_explosion_spark_start_speed_min DATA_SECTION(D_L06_001621A4) = 0;

float l06_shuttle_explosion_spark_start_speed_max DATA_SECTION(D_L06_001621A8) =
#include "data_inc/l06/D_L06_001621A8.inc"
    ;

float l06_shuttle_explosion_spark_start_size_min DATA_SECTION(D_L06_001621AC) =
#include "data_inc/l06/D_L06_001621AC.inc"
    ;

float l06_shuttle_explosion_spark_start_size_max DATA_SECTION(D_L06_001621B0) =
#include "data_inc/l06/D_L06_001621B0.inc"
    ;

float l06_shuttle_explosion_spark_end_speed_min DATA_SECTION(D_L06_001621B4) = 0;

float l06_shuttle_explosion_spark_end_speed_max DATA_SECTION(D_L06_001621B8) =
#include "data_inc/l06/D_L06_001621B8.inc"
    ;

float l06_shuttle_explosion_spark_end_size_min DATA_SECTION(D_L06_001621BC) =
#include "data_inc/l06/D_L06_001621BC.inc"
    ;

float l06_shuttle_explosion_spark_end_size_max DATA_SECTION(D_L06_001621C0) =
#include "data_inc/l06/D_L06_001621C0.inc"
    ;

int l06_shuttle_explosion_spark_start_color_a DATA_SECTION(D_L06_001621C4) = {
#include "data_inc/l06/D_L06_001621C4.inc"
};

int l06_shuttle_explosion_spark_start_color_b DATA_SECTION(D_L06_001621C8) = {
#include "data_inc/l06/D_L06_001621C8.inc"
};

int l06_shuttle_explosion_spark_end_color_a DATA_SECTION(D_L06_001621CC) = {
#include "data_inc/l06/D_L06_001621CC.inc"
};

int l06_shuttle_explosion_spark_end_color_b DATA_SECTION(D_L06_001621D0) = {
#include "data_inc/l06/D_L06_001621D0.inc"
};

int l06_shuttle_explosion_spark_in_ticks DATA_SECTION(D_L06_001621D4) = {
#include "data_inc/l06/D_L06_001621D4.inc"
};

char l06_shuttle_explosion_spark_mid_ticks[4] DATA_SECTION(D_L06_001621D8) =
#include "data_inc/l06/D_L06_001621D8.inc"
    ;

char l06_shuttle_explosion_spark_out_ticks[4] DATA_SECTION(D_L06_001621DC) =
#include "data_inc/l06/D_L06_001621DC.inc"
    ;

int shuttle_explosion_particles_per_piece DATA_SECTION(D_L06_001621E0) = {
#include "data_inc/l06/D_L06_001621E0.inc"
};

int l06_shuttle_explosion_spark_texture DATA_SECTION(D_L06_001621E4) = {
#include "data_inc/l06/D_L06_001621E4.inc"
};

int shuttle_explosion_spark_adds DATA_SECTION(D_L06_001621E8) = {
#include "data_inc/l06/D_L06_001621E8.inc"
};

float warship_breakup_particle_max_speed DATA_SECTION(D_L06_001621EC) =
#include "data_inc/l06/D_L06_001621EC.inc"
    ;

int warship_breakup_particle_in_ticks DATA_SECTION(D_L06_001621F0) = {
#include "data_inc/l06/D_L06_001621F0.inc"
};

char warship_breakup_particle_mid_ticks[4] DATA_SECTION(D_L06_001621F4) =
#include "data_inc/l06/D_L06_001621F4.inc"
    ;

char warship_breakup_particle_out_ticks[4] DATA_SECTION(D_L06_001621F8) =
#include "data_inc/l06/D_L06_001621F8.inc"
    ;

float warship_breakup_particle_timing_variation_fraction DATA_SECTION(D_L06_001621FC) =
#include "data_inc/l06/D_L06_001621FC.inc"
    ;

float warship_breakup_particle_start_size_min DATA_SECTION(D_L06_00162200) =
#include "data_inc/l06/D_L06_00162200.inc"
    ;

float warship_breakup_particle_start_size_max DATA_SECTION(D_L06_00162204) =
#include "data_inc/l06/D_L06_00162204.inc"
    ;

float warship_breakup_particle_end_size_min DATA_SECTION(D_L06_00162208) =
#include "data_inc/l06/D_L06_00162208.inc"
    ;

float warship_breakup_particle_end_size_max DATA_SECTION(D_L06_0016220C) =
#include "data_inc/l06/D_L06_0016220C.inc"
    ;

int warship_breakup_particle_start_color_a DATA_SECTION(D_L06_00162210) = {
#include "data_inc/l06/D_L06_00162210.inc"
};

int warship_breakup_particle_start_color_b DATA_SECTION(D_L06_00162214) = {
#include "data_inc/l06/D_L06_00162214.inc"
};

int warship_breakup_particle_end_color_a DATA_SECTION(D_L06_00162218) = {
#include "data_inc/l06/D_L06_00162218.inc"
};

int warship_breakup_particle_end_color_b DATA_SECTION(D_L06_0016221C) = {
#include "data_inc/l06/D_L06_0016221C.inc"
};

int warship_breakup_particles_per_piece DATA_SECTION(D_L06_00162220) = {
#include "data_inc/l06/D_L06_00162220.inc"
};

int warship_breakup_particle_texture DATA_SECTION(D_L06_00162224) = {
#include "data_inc/l06/D_L06_00162224.inc"
};

float red_button_camera_pos_damping DATA_SECTION(D_L06_00162228) =
#include "data_inc/l06/D_L06_00162228.inc"
    ;

float red_button_camera_pos_stiffness DATA_SECTION(D_L06_0016222C) =
#include "data_inc/l06/D_L06_0016222C.inc"
    ;

float red_button_camera_pos_max_speed DATA_SECTION(D_L06_00162230) = 0;

float red_button_camera_turn_damping DATA_SECTION(D_L06_00162234) =
#include "data_inc/l06/D_L06_00162234.inc"
    ;

float red_button_camera_turn_stiffness[] DATA_SECTION(D_L06_00162238) = {
#include "data_inc/l06/D_L06_00162238.inc"
};

float red_button_camera_turn_max_speed DATA_SECTION(D_L06_00162240) = 0;

float red_button_burst_scale DATA_SECTION(D_L06_00162244) =
#include "data_inc/l06/D_L06_00162244.inc"
    ;

int red_button_particle_emission_count_gp[] DATA_SECTION(D_L06_00162248) = {
#include "data_inc/l06/D_L06_00162248.inc"
};

int electric_fence_blend_color_a_selector DATA_SECTION(D_L06_00162250) = {0};

int electric_fence_blend_color_b_selector DATA_SECTION(D_L06_00162254) = {
#include "data_inc/l06/D_L06_00162254.inc"
};

int electric_fence_blend_alpha_c_selector DATA_SECTION(D_L06_00162258) = {0};

u32 electric_fence_blend_color_d_selector[] DATA_SECTION(D_L06_0016225C) = {
#include "data_inc/l06/D_L06_0016225C.inc"
};

int electric_fence_color DATA_SECTION(D_L06_00162270) = {
#include "data_inc/l06/D_L06_00162270.inc"
};

int electric_fence_color_at_ends DATA_SECTION(D_L06_00162274) = {
#include "data_inc/l06/D_L06_00162274.inc"
};

float electric_fence_collision_local_x_offset DATA_SECTION(D_L06_00162278) =
#include "data_inc/l06/D_L06_00162278.inc"
    ;

float electric_fence_collision_local_y_offset DATA_SECTION(D_L06_0016227C) =
#include "data_inc/l06/D_L06_0016227C.inc"
    ;

float electric_fence_collision_local_z_offset DATA_SECTION(D_L06_00162280) =
#include "data_inc/l06/D_L06_00162280.inc"
    ;

float electric_fence_texture_u_step DATA_SECTION(D_L06_00162284) =
#include "data_inc/l06/D_L06_00162284.inc"
    ;

float electric_fence_uv_scroll DATA_SECTION(D_L06_00162288) = 0;

float electric_fence_phase_rate DATA_SECTION(D_L06_0016228C) =
#include "data_inc/l06/D_L06_0016228C.inc"
    ;

float electric_fence_increment_random_scale_bound DATA_SECTION(D_L06_00162290) =
#include "data_inc/l06/D_L06_00162290.inc"
    ;

float electric_fence_x_extent DATA_SECTION(D_L06_00162294) =
#include "data_inc/l06/D_L06_00162294.inc"
    ;

float electric_fence_matrix_scale[] DATA_SECTION(D_L06_00162298) = {
#include "data_inc/l06/D_L06_00162298.inc"
};

float electric_fence_moby_scale_multiplier DATA_SECTION(D_L06_001622A0) =
#include "data_inc/l06/D_L06_001622A0.inc"
    ;

int electric_fence_burst_color_blend_a DATA_SECTION(D_L06_001622A4) = {
#include "data_inc/l06/D_L06_001622A4.inc"
};

int electric_fence_burst_color_blend_b DATA_SECTION(D_L06_001622A8) = {
#include "data_inc/l06/D_L06_001622A8.inc"
};

float electric_fence_burst_min_particle_scale DATA_SECTION(D_L06_001622AC) =
#include "data_inc/l06/D_L06_001622AC.inc"
    ;

float electric_fence_burst_max_particle_scale DATA_SECTION(D_L06_001622B0) =
#include "data_inc/l06/D_L06_001622B0.inc"
    ;

int electric_fence_burst_min_lifetime_frames DATA_SECTION(D_L06_001622B4) = {
#include "data_inc/l06/D_L06_001622B4.inc"
};

char electric_fence_burst_max_lifetime_frames[4] DATA_SECTION(D_L06_001622B8) =
#include "data_inc/l06/D_L06_001622B8.inc"
    ;

float electric_fence_burst_velocity_random_scale_bound_a DATA_SECTION(D_L06_001622BC) =
#include "data_inc/l06/D_L06_001622BC.inc"
    ;

float electric_fence_burst_velocity_random_scale_bound_b DATA_SECTION(D_L06_001622C0) =
#include "data_inc/l06/D_L06_001622C0.inc"
    ;

int electric_fence_regen_ticks DATA_SECTION(D_L06_001622C4) = {0};

int electric_fence_fade_ticks[] DATA_SECTION(D_L06_001622C8) = {
#include "data_inc/l06/D_L06_001622C8.inc"
};

float bot_door_lock_number_bob_amplitude_gp DATA_SECTION(D_L06_0016236C) =
#include "data_inc/l06/D_L06_0016236C.inc"
    ;

float bot_door_lock_number_bob_period_gp DATA_SECTION(D_L06_00162370) =
#include "data_inc/l06/D_L06_00162370.inc"
    ;

float bot_door_lock_color_pulse_period_gp DATA_SECTION(D_L06_00162374) =
#include "data_inc/l06/D_L06_00162374.inc"
    ;

float bot_door_lock_number_color_pulse_amplitude_gp DATA_SECTION(D_L06_00162378) =
#include "data_inc/l06/D_L06_00162378.inc"
    ;

float bot_door_lock_max_effect_horizontal_scale_gp DATA_SECTION(D_L06_0016237C) =
#include "data_inc/l06/D_L06_0016237C.inc"
    ;

float spark_burst_start_speed DATA_SECTION(D_L06_00162380) =
#include "data_inc/l06/D_L06_00162380.inc"
    ;

float spark_burst_end_rise_speed DATA_SECTION(D_L06_00162384) =
#include "data_inc/l06/D_L06_00162384.inc"
    ;

float spark_burst_end_side_speed_max DATA_SECTION(D_L06_00162388) =
#include "data_inc/l06/D_L06_00162388.inc"
    ;

float spark_burst_speed_jitter DATA_SECTION(D_L06_0016238C) =
#include "data_inc/l06/D_L06_0016238C.inc"
    ;

int spark_burst_in_ticks DATA_SECTION(D_L06_00162390) = {
#include "data_inc/l06/D_L06_00162390.inc"
};

int l06_spark_burst_mid_ticks DATA_SECTION(D_L06_00162394) = {
#include "data_inc/l06/D_L06_00162394.inc"
};

char l06_spark_burst_out_ticks[4] DATA_SECTION(D_L06_00162398) =
#include "data_inc/l06/D_L06_00162398.inc"
    ;

float spark_burst_ticks_jitter DATA_SECTION(D_L06_0016239C) =
#include "data_inc/l06/D_L06_0016239C.inc"
    ;

float spark_burst_start_size_min DATA_SECTION(D_L06_001623A0) =
#include "data_inc/l06/D_L06_001623A0.inc"
    ;

float spark_burst_start_size_max DATA_SECTION(D_L06_001623A4) =
#include "data_inc/l06/D_L06_001623A4.inc"
    ;

float spark_burst_end_size_min DATA_SECTION(D_L06_001623A8) =
#include "data_inc/l06/D_L06_001623A8.inc"
    ;

float spark_burst_end_size_max DATA_SECTION(D_L06_001623AC) =
#include "data_inc/l06/D_L06_001623AC.inc"
    ;

int spark_burst_start_color_from DATA_SECTION(D_L06_001623B0) = {
#include "data_inc/l06/D_L06_001623B0.inc"
};

int spark_burst_start_color_to DATA_SECTION(D_L06_001623B4) = {
#include "data_inc/l06/D_L06_001623B4.inc"
};

int spark_burst_end_color_from DATA_SECTION(D_L06_001623B8) = {
#include "data_inc/l06/D_L06_001623B8.inc"
};

int spark_burst_end_color_to DATA_SECTION(D_L06_001623BC) = {
#include "data_inc/l06/D_L06_001623BC.inc"
};

float spark_spray_start_speed DATA_SECTION(D_L06_001623C0) =
#include "data_inc/l06/D_L06_001623C0.inc"
    ;

float spark_spray_end_speed DATA_SECTION(D_L06_001623C4) =
#include "data_inc/l06/D_L06_001623C4.inc"
    ;

float spark_spray_end_fall_speed DATA_SECTION(D_L06_001623C8) =
#include "data_inc/l06/D_L06_001623C8.inc"
    ;

float spark_spray_speed_jitter DATA_SECTION(D_L06_001623CC) =
#include "data_inc/l06/D_L06_001623CC.inc"
    ;

float spark_spray_spread_speed_max DATA_SECTION(D_L06_001623D0) =
#include "data_inc/l06/D_L06_001623D0.inc"
    ;

int spark_spray_in_ticks DATA_SECTION(D_L06_001623D4) = {0};

int l06_spark_spray_mid_ticks DATA_SECTION(D_L06_001623D8) = {
#include "data_inc/l06/D_L06_001623D8.inc"
};

int l06_spark_spray_out_ticks DATA_SECTION(D_L06_001623DC) = {
#include "data_inc/l06/D_L06_001623DC.inc"
};

float spark_spray_ticks_jitter DATA_SECTION(D_L06_001623E0) =
#include "data_inc/l06/D_L06_001623E0.inc"
    ;

float spark_spray_start_size_min DATA_SECTION(D_L06_001623E4) =
#include "data_inc/l06/D_L06_001623E4.inc"
    ;

float spark_spray_start_size_max DATA_SECTION(D_L06_001623E8) =
#include "data_inc/l06/D_L06_001623E8.inc"
    ;

float spark_spray_end_size_min DATA_SECTION(D_L06_001623EC) =
#include "data_inc/l06/D_L06_001623EC.inc"
    ;

float spark_spray_end_size_max DATA_SECTION(D_L06_001623F0) =
#include "data_inc/l06/D_L06_001623F0.inc"
    ;

int spark_spray_start_color_from DATA_SECTION(D_L06_001623F4) = {
#include "data_inc/l06/D_L06_001623F4.inc"
};

int spark_spray_start_color_to DATA_SECTION(D_L06_001623F8) = {
#include "data_inc/l06/D_L06_001623F8.inc"
};

int spark_spray_end_color_from DATA_SECTION(D_L06_001623FC) = {
#include "data_inc/l06/D_L06_001623FC.inc"
};

int spark_spray_end_color_to DATA_SECTION(D_L06_00162400) = {
#include "data_inc/l06/D_L06_00162400.inc"
};

int spark_spray_timer_range_start DATA_SECTION(D_L06_00162404) = {
#include "data_inc/l06/D_L06_00162404.inc"
};

char spark_spray_timer_range_end[4] DATA_SECTION(D_L06_00162408) =
#include "data_inc/l06/D_L06_00162408.inc"
    ;

u32 spark_spray_texture[] DATA_SECTION(D_L06_0016240C) = {
#include "data_inc/l06/D_L06_0016240C.inc"
};

s32 projected_quad_texture_gp DATA_SECTION(D_L06_001624A4) = {
#include "data_inc/l06/D_L06_001624A4.inc"
};

s32 projected_quad_base_radius_gp DATA_SECTION(D_L06_001624A8) = {
#include "data_inc/l06/D_L06_001624A8.inc"
};

s32 projected_quad_top_right_uv_gp DATA_SECTION(D_L06_001624AC) = {0};

s32 projected_quad_top_left_uv_gp DATA_SECTION(D_L06_001624B0) = {
#include "data_inc/l06/D_L06_001624B0.inc"
};

s32 projected_quad_bottom_right_uv_gp DATA_SECTION(D_L06_001624B4) = {
#include "data_inc/l06/D_L06_001624B4.inc"
};

s32 projected_quad_bottom_left_uv_gp[] DATA_SECTION(D_L06_001624B8) = {
#include "data_inc/l06/D_L06_001624B8.inc"
};
