/* Level 12 (Hoven), its data records
   lit: 0x0015F000 to 0x001622E0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L12_0015F000[] DATA_SECTION(D_L12_0015F000) = {
#include "data_inc/l12/D_L12_0015F000.inc"
};

char D_L12_0015F3C8[] DATA_SECTION(D_L12_0015F3C8) =
#include "data_inc/l12/D_L12_0015F3C8.inc"
    ;

char D_L12_0015F3D0[] DATA_SECTION(D_L12_0015F3D0) =
#include "data_inc/l12/D_L12_0015F3D0.inc"
    ;

char D_L12_0015F3D8[] DATA_SECTION(D_L12_0015F3D8) =
#include "data_inc/l12/D_L12_0015F3D8.inc"
    ;

char D_L12_0015F3E0[] DATA_SECTION(D_L12_0015F3E0) =
#include "data_inc/l12/D_L12_0015F3E0.inc"
    ;

u32 D_L12_0015F3E8[] DATA_SECTION(D_L12_0015F3E8) = {
#include "data_inc/l12/D_L12_0015F3E8.inc"
};

u32 hoven_fade_level[2] DATA_SECTION(D_L12_0015F4FC) = {0};

u32 hoven_cutscene_active[] DATA_SECTION(D_L12_0015F504) = {
#include "data_inc/l12/D_L12_0015F504.inc"
};

u32 hoven_zero_vec[5] DATA_SECTION(D_L12_0015F660) = {0};

float item_selector_hud_activation_blocked[] DATA_SECTION(D_L12_0015F674) = {
#include "data_inc/l12/D_L12_0015F674.inc"
};

u32 hoven_cinematic_mode[2] DATA_SECTION(D_L12_0015F6A8) = {0};

u32 hoven_frame_count[26] DATA_SECTION(D_L12_0015F6B0) = {0};

u32 hoven_hero_fall_state_height[] DATA_SECTION(D_L12_0015F718) = {
#include "data_inc/l12/D_L12_0015F718.inc"
};

float hoven_hero_double_tap_timer[] DATA_SECTION(D_L12_0015F758) = {
#include "data_inc/l12/D_L12_0015F758.inc"
};

u32 hoven_look_stat_timer DATA_SECTION(D_L12_0015F768) = 0;

u32 l12_look_usage_event_count[] DATA_SECTION(D_L12_0015F76C) = {
#include "data_inc/l12/D_L12_0015F76C.inc"
};

u32 hoven_hero_idle_anim_modes DATA_SECTION(D_L12_0015F7B8) =
#include "data_inc/l12/D_L12_0015F7B8.inc"
    ;

u32 l12_hero_run_start_frame[] DATA_SECTION(D_L12_0015F7BC) = {
#include "data_inc/l12/D_L12_0015F7BC.inc"
};

u32 hoven_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L12_0015F7C8) = {
#include "data_inc/l12/D_L12_0015F7C8.inc"
};

char D_L12_0015FD48[16] DATA_SECTION(D_L12_0015FD48) =
#include "data_inc/l12/D_L12_0015FD48.inc"
    ;

char D_L12_0015FD58[16] DATA_SECTION(D_L12_0015FD58) =
#include "data_inc/l12/D_L12_0015FD58.inc"
    ;

char D_L12_0015FD68[16] DATA_SECTION(D_L12_0015FD68) =
#include "data_inc/l12/D_L12_0015FD68.inc"
    ;

char D_L12_0015FD78[16] DATA_SECTION(D_L12_0015FD78) =
#include "data_inc/l12/D_L12_0015FD78.inc"
    ;

char D_L12_0015FD88[16] DATA_SECTION(D_L12_0015FD88) =
#include "data_inc/l12/D_L12_0015FD88.inc"
    ;

char D_L12_0015FD98[16] DATA_SECTION(D_L12_0015FD98) =
#include "data_inc/l12/D_L12_0015FD98.inc"
    ;

char D_L12_0015FDA8[16] DATA_SECTION(D_L12_0015FDA8) =
#include "data_inc/l12/D_L12_0015FDA8.inc"
    ;

char D_L12_0015FDB8[16] DATA_SECTION(D_L12_0015FDB8) =
#include "data_inc/l12/D_L12_0015FDB8.inc"
    ;

char D_L12_0015FDC8[16] DATA_SECTION(D_L12_0015FDC8) =
#include "data_inc/l12/D_L12_0015FDC8.inc"
    ;

char D_L12_0015FDD8[16] DATA_SECTION(D_L12_0015FDD8) =
#include "data_inc/l12/D_L12_0015FDD8.inc"
    ;

char D_L12_0015FDE8[16] DATA_SECTION(D_L12_0015FDE8) =
#include "data_inc/l12/D_L12_0015FDE8.inc"
    ;

char D_L12_0015FDF8[16] DATA_SECTION(D_L12_0015FDF8) =
#include "data_inc/l12/D_L12_0015FDF8.inc"
    ;

char D_L12_0015FE08[16] DATA_SECTION(D_L12_0015FE08) =
#include "data_inc/l12/D_L12_0015FE08.inc"
    ;

char D_L12_0015FE18[16] DATA_SECTION(D_L12_0015FE18) =
#include "data_inc/l12/D_L12_0015FE18.inc"
    ;

char D_L12_0015FE28[16] DATA_SECTION(D_L12_0015FE28) =
#include "data_inc/l12/D_L12_0015FE28.inc"
    ;

char D_L12_0015FE38[16] DATA_SECTION(D_L12_0015FE38) =
#include "data_inc/l12/D_L12_0015FE38.inc"
    ;

char D_L12_0015FE48[16] DATA_SECTION(D_L12_0015FE48) =
#include "data_inc/l12/D_L12_0015FE48.inc"
    ;

char D_L12_0015FE58[16] DATA_SECTION(D_L12_0015FE58) =
#include "data_inc/l12/D_L12_0015FE58.inc"
    ;

u32 D_L12_0015FE68[] DATA_SECTION(D_L12_0015FE68) = {
#include "data_inc/l12/D_L12_0015FE68.inc"
};

char D_L12_0015FED0[] DATA_SECTION(D_L12_0015FED0) =
#include "data_inc/l12/D_L12_0015FED0.inc"
    ;

char D_L12_0015FED8[16] DATA_SECTION(D_L12_0015FED8) =
#include "data_inc/l12/D_L12_0015FED8.inc"
    ;

char D_L12_0015FEE8[16] DATA_SECTION(D_L12_0015FEE8) =
#include "data_inc/l12/D_L12_0015FEE8.inc"
    ;

char D_L12_0015FEF8[16] DATA_SECTION(D_L12_0015FEF8) =
#include "data_inc/l12/D_L12_0015FEF8.inc"
    ;

char D_L12_0015FF08[16] DATA_SECTION(D_L12_0015FF08) =
#include "data_inc/l12/D_L12_0015FF08.inc"
    ;

char D_L12_0015FF18[16] DATA_SECTION(D_L12_0015FF18) =
#include "data_inc/l12/D_L12_0015FF18.inc"
    ;

char D_L12_0015FF28[16] DATA_SECTION(D_L12_0015FF28) =
#include "data_inc/l12/D_L12_0015FF28.inc"
    ;

char D_L12_0015FF38[16] DATA_SECTION(D_L12_0015FF38) =
#include "data_inc/l12/D_L12_0015FF38.inc"
    ;

char D_L12_0015FF48[16] DATA_SECTION(D_L12_0015FF48) =
#include "data_inc/l12/D_L12_0015FF48.inc"
    ;

char D_L12_0015FF58[16] DATA_SECTION(D_L12_0015FF58) =
#include "data_inc/l12/D_L12_0015FF58.inc"
    ;

char D_L12_0015FF68[16] DATA_SECTION(D_L12_0015FF68) =
#include "data_inc/l12/D_L12_0015FF68.inc"
    ;

char D_L12_0015FF78[16] DATA_SECTION(D_L12_0015FF78) =
#include "data_inc/l12/D_L12_0015FF78.inc"
    ;

char D_L12_0015FF88[16] DATA_SECTION(D_L12_0015FF88) =
#include "data_inc/l12/D_L12_0015FF88.inc"
    ;

u32 D_L12_0015FF98[] DATA_SECTION(D_L12_0015FF98) = {
#include "data_inc/l12/D_L12_0015FF98.inc"
};

u8 D_L12_00160000[] DATA_SECTION(D_L12_00160000) = {
#include "data_inc/l12/D_L12_00160000.inc"
};

u8 D_L12_00160005[] DATA_SECTION(D_L12_00160005) = {
#include "data_inc/l12/D_L12_00160005.inc"
};

u16 D_L12_00160012[] DATA_SECTION(D_L12_00160012) = {
#include "data_inc/l12/D_L12_00160012.inc"
};

u16 D_L12_00160016 DATA_SECTION(D_L12_00160016) =
#include "data_inc/l12/D_L12_00160016.inc"
    ;

u8 D_L12_00160018[] DATA_SECTION(D_L12_00160018) = {
#include "data_inc/l12/D_L12_00160018.inc"
};

char D_L12_00160031[15] DATA_SECTION(D_L12_00160031) =
#include "data_inc/l12/D_L12_00160031.inc"
    ;

u32 D_L12_00160040[6] DATA_SECTION(D_L12_00160040) = {0};

u32 hoven_mobys[] DATA_SECTION(D_L12_00160058) = {
#include "data_inc/l12/D_L12_00160058.inc"
};

u32 hoven_camera_points[] DATA_SECTION(D_L12_0016016C) = {
#include "data_inc/l12/D_L12_0016016C.inc"
};

char D_L12_001601B8[8] DATA_SECTION(D_L12_001601B8) =
#include "data_inc/l12/D_L12_001601B8.inc"
    ;

u32 D_L12_001601C0[] DATA_SECTION(D_L12_001601C0) = {
#include "data_inc/l12/D_L12_001601C0.inc"
};

u32 D_L12_00160328[2] DATA_SECTION(D_L12_00160328) = {0};

u32 D_L12_00160330[4] DATA_SECTION(D_L12_00160330) = {0};

u32 D_L12_00160340[] DATA_SECTION(D_L12_00160340) = {
#include "data_inc/l12/D_L12_00160340.inc"
};

u32 D_L12_0016048C[] DATA_SECTION(D_L12_0016048C) = {
#include "data_inc/l12/D_L12_0016048C.inc"
};

char D_L12_00160710[16] DATA_SECTION(D_L12_00160710) =
#include "data_inc/l12/D_L12_00160710.inc"
    ;

char D_L12_00160720[16] DATA_SECTION(D_L12_00160720) =
#include "data_inc/l12/D_L12_00160720.inc"
    ;

char D_L12_00160730[16] DATA_SECTION(D_L12_00160730) =
#include "data_inc/l12/D_L12_00160730.inc"
    ;

char D_L12_00160740[16] DATA_SECTION(D_L12_00160740) =
#include "data_inc/l12/D_L12_00160740.inc"
    ;

char D_L12_00160750[] DATA_SECTION(D_L12_00160750) =
#include "data_inc/l12/D_L12_00160750.inc"
    ;

char D_L12_00160760[16] DATA_SECTION(D_L12_00160760) =
#include "data_inc/l12/D_L12_00160760.inc"
    ;

char D_L12_00160770[16] DATA_SECTION(D_L12_00160770) =
#include "data_inc/l12/D_L12_00160770.inc"
    ;

char D_L12_00160780[16] DATA_SECTION(D_L12_00160780) =
#include "data_inc/l12/D_L12_00160780.inc"
    ;

char D_L12_00160790[16] DATA_SECTION(D_L12_00160790) =
#include "data_inc/l12/D_L12_00160790.inc"
    ;

u32 D_L12_001607A0[] DATA_SECTION(D_L12_001607A0) = {
#include "data_inc/l12/D_L12_001607A0.inc"
};

char D_L12_00160C88[8] DATA_SECTION(D_L12_00160C88) =
#include "data_inc/l12/D_L12_00160C88.inc"
    ;

u32 D_L12_00160C90[] DATA_SECTION(D_L12_00160C90) = {
#include "data_inc/l12/D_L12_00160C90.inc"
};

char D_L12_00160CA0[8] DATA_SECTION(D_L12_00160CA0) =
#include "data_inc/l12/D_L12_00160CA0.inc"
    ;

char D_L12_00160CA8[8] DATA_SECTION(D_L12_00160CA8) =
#include "data_inc/l12/D_L12_00160CA8.inc"
    ;

char D_L12_00160CB0[] DATA_SECTION(D_L12_00160CB0) =
#include "data_inc/l12/D_L12_00160CB0.inc"
    ;

u32 D_L12_00160CB8[] DATA_SECTION(D_L12_00160CB8) = {
#include "data_inc/l12/D_L12_00160CB8.inc"
};

char D_L12_00160CD0[8] DATA_SECTION(D_L12_00160CD0) =
#include "data_inc/l12/D_L12_00160CD0.inc"
    ;

char D_L12_00160CD8[8] DATA_SECTION(D_L12_00160CD8) =
#include "data_inc/l12/D_L12_00160CD8.inc"
    ;

char D_L12_00160CE0[8] DATA_SECTION(D_L12_00160CE0) =
#include "data_inc/l12/D_L12_00160CE0.inc"
    ;

char D_L12_00160CE8[8] DATA_SECTION(D_L12_00160CE8) =
#include "data_inc/l12/D_L12_00160CE8.inc"
    ;

char D_L12_00160CF0[8] DATA_SECTION(D_L12_00160CF0) =
#include "data_inc/l12/D_L12_00160CF0.inc"
    ;

char D_L12_00160CF8[8] DATA_SECTION(D_L12_00160CF8) =
#include "data_inc/l12/D_L12_00160CF8.inc"
    ;

char D_L12_00160D00[] DATA_SECTION(D_L12_00160D00) =
#include "data_inc/l12/D_L12_00160D00.inc"
    ;

u32 D_L12_00160D08[] DATA_SECTION(D_L12_00160D08) = {
#include "data_inc/l12/D_L12_00160D08.inc"
};

u32 D_L12_00160D20[] DATA_SECTION(D_L12_00160D20) = {
#include "data_inc/l12/D_L12_00160D20.inc"
};

char D_L12_00160D30[8] DATA_SECTION(D_L12_00160D30) =
#include "data_inc/l12/D_L12_00160D30.inc"
    ;

u32 D_L12_00160D38[] DATA_SECTION(D_L12_00160D38) = {
#include "data_inc/l12/D_L12_00160D38.inc"
};

char D_L12_00160D50[8] DATA_SECTION(D_L12_00160D50) =
#include "data_inc/l12/D_L12_00160D50.inc"
    ;

u32 D_L12_00160D58[] DATA_SECTION(D_L12_00160D58) = {
#include "data_inc/l12/D_L12_00160D58.inc"
};

u32 D_L12_00160D68[] DATA_SECTION(D_L12_00160D68) = {
#include "data_inc/l12/D_L12_00160D68.inc"
};

char D_L12_00160D78[8] DATA_SECTION(D_L12_00160D78) =
#include "data_inc/l12/D_L12_00160D78.inc"
    ;

u32 D_L12_00160D80[] DATA_SECTION(D_L12_00160D80) = {
#include "data_inc/l12/D_L12_00160D80.inc"
};

u32 D_L12_00160D98[2] DATA_SECTION(D_L12_00160D98) = {0};

char D_L12_00160DA0[8] DATA_SECTION(D_L12_00160DA0) =
#include "data_inc/l12/D_L12_00160DA0.inc"
    ;

u32 D_L12_00160DA8[] DATA_SECTION(D_L12_00160DA8) = {
#include "data_inc/l12/D_L12_00160DA8.inc"
};

char D_L12_00160DC0[16] DATA_SECTION(D_L12_00160DC0) =
#include "data_inc/l12/D_L12_00160DC0.inc"
    ;

char D_L12_00160DD0[16] DATA_SECTION(D_L12_00160DD0) =
#include "data_inc/l12/D_L12_00160DD0.inc"
    ;

char D_L12_00160DE0[16] DATA_SECTION(D_L12_00160DE0) =
#include "data_inc/l12/D_L12_00160DE0.inc"
    ;

char D_L12_00160DF0[16] DATA_SECTION(D_L12_00160DF0) =
#include "data_inc/l12/D_L12_00160DF0.inc"
    ;

char D_L12_00160E00[16] DATA_SECTION(D_L12_00160E00) =
#include "data_inc/l12/D_L12_00160E00.inc"
    ;

char D_L12_00160E10[16] DATA_SECTION(D_L12_00160E10) =
#include "data_inc/l12/D_L12_00160E10.inc"
    ;

char D_L12_00160E20[16] DATA_SECTION(D_L12_00160E20) =
#include "data_inc/l12/D_L12_00160E20.inc"
    ;

char D_L12_00160E30[16] DATA_SECTION(D_L12_00160E30) =
#include "data_inc/l12/D_L12_00160E30.inc"
    ;

char D_L12_00160E40[16] DATA_SECTION(D_L12_00160E40) =
#include "data_inc/l12/D_L12_00160E40.inc"
    ;

char D_L12_00160E50[16] DATA_SECTION(D_L12_00160E50) =
#include "data_inc/l12/D_L12_00160E50.inc"
    ;

char D_L12_00160E60[16] DATA_SECTION(D_L12_00160E60) =
#include "data_inc/l12/D_L12_00160E60.inc"
    ;

char D_L12_00160E70[16] DATA_SECTION(D_L12_00160E70) =
#include "data_inc/l12/D_L12_00160E70.inc"
    ;

char D_L12_00160E80[16] DATA_SECTION(D_L12_00160E80) =
#include "data_inc/l12/D_L12_00160E80.inc"
    ;

char D_L12_00160E90[16] DATA_SECTION(D_L12_00160E90) =
#include "data_inc/l12/D_L12_00160E90.inc"
    ;

char D_L12_00160EA0[16] DATA_SECTION(D_L12_00160EA0) =
#include "data_inc/l12/D_L12_00160EA0.inc"
    ;

char D_L12_00160EB0[16] DATA_SECTION(D_L12_00160EB0) =
#include "data_inc/l12/D_L12_00160EB0.inc"
    ;

char D_L12_00160EC0[8] DATA_SECTION(D_L12_00160EC0) =
#include "data_inc/l12/D_L12_00160EC0.inc"
    ;

char D_L12_00160EC8[] DATA_SECTION(D_L12_00160EC8) =
#include "data_inc/l12/D_L12_00160EC8.inc"
    ;

char D_L12_00160ED8[] DATA_SECTION(D_L12_00160ED8) =
#include "data_inc/l12/D_L12_00160ED8.inc"
    ;

char D_L12_00160EE0[16] DATA_SECTION(D_L12_00160EE0) =
#include "data_inc/l12/D_L12_00160EE0.inc"
    ;

char D_L12_00160EF0[8] DATA_SECTION(D_L12_00160EF0) =
#include "data_inc/l12/D_L12_00160EF0.inc"
    ;

char D_L12_00160EF8[8] DATA_SECTION(D_L12_00160EF8) =
#include "data_inc/l12/D_L12_00160EF8.inc"
    ;

char D_L12_00160F00[8] DATA_SECTION(D_L12_00160F00) =
#include "data_inc/l12/D_L12_00160F00.inc"
    ;

u32 D_L12_00160F08[] DATA_SECTION(D_L12_00160F08) = {
#include "data_inc/l12/D_L12_00160F08.inc"
};

char D_L12_00160F20[8] DATA_SECTION(D_L12_00160F20) =
#include "data_inc/l12/D_L12_00160F20.inc"
    ;

u32 D_L12_00160F28[] DATA_SECTION(D_L12_00160F28) = {
#include "data_inc/l12/D_L12_00160F28.inc"
};

u32 l12_render_packet_cursor[] DATA_SECTION(D_L12_00161240) = {
#include "data_inc/l12/D_L12_00161240.inc"
};

u32 hoven_pool_draw_cleared_word DATA_SECTION(D_L12_00161288) = 0;

float hoven_pool_draw_fixed_scale DATA_SECTION(D_L12_0016128C) =
#include "data_inc/l12/D_L12_0016128C.inc"
    ;

float hoven_pool_draw_max_255 DATA_SECTION(D_L12_00161290) =
#include "data_inc/l12/D_L12_00161290.inc"
    ;

u32 hoven_pool_draw_param_48[] DATA_SECTION(D_L12_00161294) = {
#include "data_inc/l12/D_L12_00161294.inc"
};

u32 hoven_water_patches DATA_SECTION(D_L12_00161350) = 0;

u32 l12_water_tile_position_records DATA_SECTION(D_L12_00161354) = 0;

u32 hoven_water_patch_count[] DATA_SECTION(D_L12_00161358) = {
#include "data_inc/l12/D_L12_00161358.inc"
};

u32 hoven_water_tile_slot_count[] DATA_SECTION(D_L12_00161410) = {
#include "data_inc/l12/D_L12_00161410.inc"
};

char l12_anklebiter_spark_burst_count[4] DATA_SECTION(D_L12_001618BC) =
#include "data_inc/l12/D_L12_001618BC.inc"
    ;

u32 l12_anklebiter_sparks_per_burst DATA_SECTION(D_L12_001618C0) =
#include "data_inc/l12/D_L12_001618C0.inc"
    ;

float l12_anklebiter_spark_burst_origin_jitter DATA_SECTION(D_L12_001618C4) =
#include "data_inc/l12/D_L12_001618C4.inc"
    ;

float l12_anklebiter_spark_position_jitter DATA_SECTION(D_L12_001618C8) =
#include "data_inc/l12/D_L12_001618C8.inc"
    ;

float l12_anklebiter_spark_velocity_jitter_scale DATA_SECTION(D_L12_001618CC) =
#include "data_inc/l12/D_L12_001618CC.inc"
    ;

float l12_anklebiter_spark_horizontal_speed_range_start DATA_SECTION(D_L12_001618D0) =
#include "data_inc/l12/D_L12_001618D0.inc"
    ;

float l12_anklebiter_spark_horizontal_speed_range_end DATA_SECTION(D_L12_001618D4) =
#include "data_inc/l12/D_L12_001618D4.inc"
    ;

float l12_anklebiter_spark_vertical_speed_range_start DATA_SECTION(D_L12_001618D8) =
#include "data_inc/l12/D_L12_001618D8.inc"
    ;

float l12_anklebiter_spark_vertical_speed_range_end DATA_SECTION(D_L12_001618DC) =
#include "data_inc/l12/D_L12_001618DC.inc"
    ;

float l12_anklebiter_spark_downward_velocity_scale DATA_SECTION(D_L12_001618E0) =
#include "data_inc/l12/D_L12_001618E0.inc"
    ;

float hoven_troll_burst_start_size DATA_SECTION(D_L12_001618E4) =
#include "data_inc/l12/D_L12_001618E4.inc"
    ;

float hoven_troll_burst_end_size DATA_SECTION(D_L12_001618E8) =
#include "data_inc/l12/D_L12_001618E8.inc"
    ;

u32 l12_anklebiter_spark_start_color_range_start DATA_SECTION(D_L12_001618EC) =
#include "data_inc/l12/D_L12_001618EC.inc"
    ;

char l12_anklebiter_spark_end_color_range_start[4] DATA_SECTION(D_L12_001618F0) =
#include "data_inc/l12/D_L12_001618F0.inc"
    ;

u32 l12_anklebiter_spark_start_color_range_end DATA_SECTION(D_L12_001618F4) =
#include "data_inc/l12/D_L12_001618F4.inc"
    ;

char l12_anklebiter_spark_end_color_range_end[4] DATA_SECTION(D_L12_001618F8) =
#include "data_inc/l12/D_L12_001618F8.inc"
    ;

char l12_anklebiter_spark_life_frames[4] DATA_SECTION(D_L12_001618FC) =
#include "data_inc/l12/D_L12_001618FC.inc"
    ;

u32 l12_anklebiter_spark_fade_frames DATA_SECTION(D_L12_00161900) =
#include "data_inc/l12/D_L12_00161900.inc"
    ;

char l12_anklebiter_spark_random_time_base[4] DATA_SECTION(D_L12_00161904) =
#include "data_inc/l12/D_L12_00161904.inc"
    ;

float spark_scatter_vertical_z_range_start DATA_SECTION(D_L12_00161908) =
#include "data_inc/l12/D_L12_00161908.inc"
    ;

float spark_scatter_vertical_z_range_end DATA_SECTION(D_L12_0016190C) =
#include "data_inc/l12/D_L12_0016190C.inc"
    ;

float spark_scatter_radial_z_range_start DATA_SECTION(D_L12_00161910) =
#include "data_inc/l12/D_L12_00161910.inc"
    ;

float spark_scatter_radial_z_range_end DATA_SECTION(D_L12_00161914) =
#include "data_inc/l12/D_L12_00161914.inc"
    ;

float spark_scatter_radial_xy_scale_range_start DATA_SECTION(D_L12_00161918) =
#include "data_inc/l12/D_L12_00161918.inc"
    ;

float spark_scatter_radial_xy_scale_range_end DATA_SECTION(D_L12_0016191C) =
#include "data_inc/l12/D_L12_0016191C.inc"
    ;

float spark_scatter_vertical_vector_w DATA_SECTION(D_L12_00161920) =
#include "data_inc/l12/D_L12_00161920.inc"
    ;

float spark_scatter_radial_vector_w[] DATA_SECTION(D_L12_00161924) = {
#include "data_inc/l12/D_L12_00161924.inc"
};

u32 spark_scatter_frame_count_range_start DATA_SECTION(D_L12_0016192C) =
#include "data_inc/l12/D_L12_0016192C.inc"
    ;

char spark_scatter_frame_count_range_end[4] DATA_SECTION(D_L12_00161930) =
#include "data_inc/l12/D_L12_00161930.inc"
    ;

u32 spark_scatter_second_frame_count_range_start DATA_SECTION(D_L12_00161934) =
#include "data_inc/l12/D_L12_00161934.inc"
    ;

u32 spark_scatter_second_frame_count_range_end DATA_SECTION(D_L12_00161938) =
#include "data_inc/l12/D_L12_00161938.inc"
    ;

char spark_scatter_third_frame_count_range_start[4] DATA_SECTION(D_L12_0016193C) =
#include "data_inc/l12/D_L12_0016193C.inc"
    ;

char spark_scatter_third_frame_count_range_end[4] DATA_SECTION(D_L12_00161940) =
#include "data_inc/l12/D_L12_00161940.inc"
    ;

u32 l12_spark_scatter_start_color DATA_SECTION(D_L12_00161944) =
#include "data_inc/l12/D_L12_00161944.inc"
    ;

u32 l12_spark_scatter_end_color DATA_SECTION(D_L12_00161948) =
#include "data_inc/l12/D_L12_00161948.inc"
    ;

u32 l12_spark_scatter_table_index_and_mode DATA_SECTION(D_L12_0016194C) =
#include "data_inc/l12/D_L12_0016194C.inc"
    ;

float hoven_anklebiter_nonlethal_knockback_z_scale_gp DATA_SECTION(D_L12_00161950) =
#include "data_inc/l12/D_L12_00161950.inc"
    ;

float hoven_anklebiter_nonlethal_knockback_scale_gp DATA_SECTION(D_L12_00161954) =
#include "data_inc/l12/D_L12_00161954.inc"
    ;

float hoven_anklebiter_leap_launch_speed DATA_SECTION(D_L12_00161958) =
#include "data_inc/l12/D_L12_00161958.inc"
    ;

float hoven_anklebiter_leap_gravity[] DATA_SECTION(D_L12_0016195C) = {
#include "data_inc/l12/D_L12_0016195C.inc"
};

u32 l12_anklebiter_tuning_preset[] DATA_SECTION(D_L12_00161968) = {
#include "data_inc/l12/D_L12_00161968.inc"
};

float platform_tilt_offset_divisor DATA_SECTION(D_L12_00161994) =
#include "data_inc/l12/D_L12_00161994.inc"
    ;

float platform_tilt_approach_divisor[] DATA_SECTION(D_L12_00161998) = {
#include "data_inc/l12/D_L12_00161998.inc"
};

u32 platform_exhaust_local_offset[] DATA_SECTION(D_L12_001619A0) = {
#include "data_inc/l12/D_L12_001619A0.inc"
};

float planetbuster_death_cam_active[] DATA_SECTION(D_L12_00161A20) = {
#include "data_inc/l12/D_L12_00161A20.inc"
};

float helicopter_path_speed DATA_SECTION(D_L12_00161A28) =
#include "data_inc/l12/D_L12_00161A28.inc"
    ;

float helicopter_path_bank_scale DATA_SECTION(D_L12_00161A2C) =
#include "data_inc/l12/D_L12_00161A2C.inc"
    ;

float helicopter_rotation_smoothing_divisor DATA_SECTION(D_L12_00161A30) =
#include "data_inc/l12/D_L12_00161A30.inc"
    ;

u32 planetbuster_engaged[] DATA_SECTION(D_L12_00161A34) = {
#include "data_inc/l12/D_L12_00161A34.inc"
};

float water_reservoir_spin_speed DATA_SECTION(D_L12_00161A4C) =
#include "data_inc/l12/D_L12_00161A4C.inc"
    ;

char water_reservoir_transition_frames[4] DATA_SECTION(D_L12_00161A50) =
#include "data_inc/l12/D_L12_00161A50.inc"
    ;

float water_reservoir_spray_spread[] DATA_SECTION(D_L12_00161A54) = {
#include "data_inc/l12/D_L12_00161A54.inc"
};

float water_reservoir_effect_delta_fourth_component_range_start_gp DATA_SECTION(D_L12_00161A60) =
#include "data_inc/l12/D_L12_00161A60.inc"
    ;

float water_reservoir_effect_delta_fourth_component_range_end_gp DATA_SECTION(D_L12_00161A64) =
#include "data_inc/l12/D_L12_00161A64.inc"
    ;

u32 D_L12_00161A68 DATA_SECTION(D_L12_00161A68) =
#include "data_inc/l12/D_L12_00161A68.inc"
    ;

char water_reservoir_effect_delta_scale_divisor_gp[4] DATA_SECTION(D_L12_00161A6C) =
#include "data_inc/l12/D_L12_00161A6C.inc"
    ;

u32 D_L12_00161A70 DATA_SECTION(D_L12_00161A70) =
#include "data_inc/l12/D_L12_00161A70.inc"
    ;

float water_reservoir_drop_color DATA_SECTION(D_L12_00161A74) =
#include "data_inc/l12/D_L12_00161A74.inc"
    ;

u32 l12_water_reservoir_spark_table_selector DATA_SECTION(D_L12_00161A78) =
#include "data_inc/l12/D_L12_00161A78.inc"
    ;

float water_reservoir_unmirrored_effect_spawn_z_offset_gp DATA_SECTION(D_L12_00161A7C) =
#include "data_inc/l12/D_L12_00161A7C.inc"
    ;

float water_reservoir_effect_delta_z_reference_gp DATA_SECTION(D_L12_00161A80) =
#include "data_inc/l12/D_L12_00161A80.inc"
    ;

float water_reservoir_mirrored_effect_spawn_z_offset_gp DATA_SECTION(D_L12_00161A84) =
#include "data_inc/l12/D_L12_00161A84.inc"
    ;

float water_reservoir_level_speed DATA_SECTION(D_L12_00161A88) =
#include "data_inc/l12/D_L12_00161A88.inc"
    ;

u32 l12_water_reservoir_alpha_a_selector DATA_SECTION(D_L12_00161A8C) = 0;

u32 l12_water_reservoir_alpha_b_selector DATA_SECTION(D_L12_00161A90) =
#include "data_inc/l12/D_L12_00161A90.inc"
    ;

u32 l12_water_reservoir_alpha_c_selector DATA_SECTION(D_L12_00161A94) = 0;

u32 l12_water_reservoir_alpha_d_selector DATA_SECTION(D_L12_00161A98) =
#include "data_inc/l12/D_L12_00161A98.inc"
    ;

float l12_water_reservoir_tween_start_color DATA_SECTION(D_L12_00161A9C) =
#include "data_inc/l12/D_L12_00161A9C.inc"
    ;

float l12_water_reservoir_tween_end_color DATA_SECTION(D_L12_00161AA0) =
#include "data_inc/l12/D_L12_00161AA0.inc"
    ;

u32 water_reservoir_segment_cosine_scale_gp[] DATA_SECTION(D_L12_00161AA4) = {
#include "data_inc/l12/D_L12_00161AA4.inc"
};

u32 oscillating_link_strip_blend_minuend_color_selector DATA_SECTION(D_L12_00161E4C) = 0;

u32 oscillating_link_strip_blend_subtrahend_color_selector DATA_SECTION(D_L12_00161E50) =
#include "data_inc/l12/D_L12_00161E50.inc"
    ;

u32 oscillating_link_strip_blend_alpha_factor_selector DATA_SECTION(D_L12_00161E54) = 0;

u32 oscillating_link_strip_blend_addend_color_selector[] DATA_SECTION(D_L12_00161E58) = {
#include "data_inc/l12/D_L12_00161E58.inc"
};

u32 oscillating_link_strip_fade_source_color DATA_SECTION(D_L12_00161E6C) =
#include "data_inc/l12/D_L12_00161E6C.inc"
    ;

u32 oscillating_link_strip_fade_target_color DATA_SECTION(D_L12_00161E70) =
#include "data_inc/l12/D_L12_00161E70.inc"
    ;

float electric_arc_tex_u_step DATA_SECTION(D_L12_00161E74) =
#include "data_inc/l12/D_L12_00161E74.inc"
    ;

u32 electric_arc_tex_scroll DATA_SECTION(D_L12_00161E78) = 0;

float electric_arc_tex_scroll_speed DATA_SECTION(D_L12_00161E7C) =
#include "data_inc/l12/D_L12_00161E7C.inc"
    ;

float electric_arc_jitter DATA_SECTION(D_L12_00161E80) =
#include "data_inc/l12/D_L12_00161E80.inc"
    ;

u32 oscillating_link_strip_reset_ticks DATA_SECTION(D_L12_00161E84) = 0;

u32 oscillating_link_strip_fade_pivot_ticks[] DATA_SECTION(D_L12_00161E88) = {
#include "data_inc/l12/D_L12_00161E88.inc"
};

float hoven_turret_hud_gauge_center_x DATA_SECTION(D_L12_00161E94) =
#include "data_inc/l12/D_L12_00161E94.inc"
    ;

float hoven_turret_hud_gauge_center_y DATA_SECTION(D_L12_00161E98) =
#include "data_inc/l12/D_L12_00161E98.inc"
    ;

float hoven_turret_hud_frame_half_width DATA_SECTION(D_L12_00161E9C) =
#include "data_inc/l12/D_L12_00161E9C.inc"
    ;

float hoven_turret_hud_frame_half_height DATA_SECTION(D_L12_00161EA0) =
#include "data_inc/l12/D_L12_00161EA0.inc"
    ;

float hoven_turret_hud_health_dial_radius_x DATA_SECTION(D_L12_00161EA4) =
#include "data_inc/l12/D_L12_00161EA4.inc"
    ;

float hoven_turret_hud_health_dial_radius_y DATA_SECTION(D_L12_00161EA8) =
#include "data_inc/l12/D_L12_00161EA8.inc"
    ;

u32 hoven_turret_hud_health_dial_vertex_0_uv DATA_SECTION(D_L12_00161EAC) =
#include "data_inc/l12/D_L12_00161EAC.inc"
    ;

u32 hoven_turret_hud_health_dial_vertex_1_uv DATA_SECTION(D_L12_00161EB0) =
#include "data_inc/l12/D_L12_00161EB0.inc"
    ;

u32 hoven_turret_hud_health_dial_vertex_2_uv DATA_SECTION(D_L12_00161EB4) =
#include "data_inc/l12/D_L12_00161EB4.inc"
    ;

u32 hoven_turret_hud_health_dial_vertex_3_uv DATA_SECTION(D_L12_00161EB8) = 0;

u32 hoven_turret_hud_yaw_indicator_texture_index DATA_SECTION(D_L12_00161EBC) =
#include "data_inc/l12/D_L12_00161EBC.inc"
    ;

u32 hoven_turret_hud_pitch_indicator_texture_index DATA_SECTION(D_L12_00161EC0) =
#include "data_inc/l12/D_L12_00161EC0.inc"
    ;

float hoven_turret_hud_orientation_indicator_radius_x DATA_SECTION(D_L12_00161EC4) =
#include "data_inc/l12/D_L12_00161EC4.inc"
    ;

float hoven_turret_hud_orientation_indicator_radius_y DATA_SECTION(D_L12_00161EC8) =
#include "data_inc/l12/D_L12_00161EC8.inc"
    ;

u32 hoven_turret_hud_orientation_indicator_vertex_0_uv DATA_SECTION(D_L12_00161ECC) = 0;

u32 hoven_turret_hud_orientation_indicator_vertex_1_uv DATA_SECTION(D_L12_00161ED0) =
#include "data_inc/l12/D_L12_00161ED0.inc"
    ;

u32 hoven_turret_hud_orientation_indicator_vertex_2_uv DATA_SECTION(D_L12_00161ED4) =
#include "data_inc/l12/D_L12_00161ED4.inc"
    ;

u32 hoven_turret_hud_orientation_indicator_vertex_3_uv DATA_SECTION(D_L12_00161ED8) =
#include "data_inc/l12/D_L12_00161ED8.inc"
    ;

u32 hoven_turret_hud_frame_texture_index_offset DATA_SECTION(D_L12_00161EDC) =
#include "data_inc/l12/D_L12_00161EDC.inc"
    ;

float hoven_turret_destruction_view_offset_distance_min DATA_SECTION(D_L12_00161EE0) =
#include "data_inc/l12/D_L12_00161EE0.inc"
    ;

float hoven_turret_destruction_view_offset_distance_max[] DATA_SECTION(D_L12_00161EE4) = {
#include "data_inc/l12/D_L12_00161EE4.inc"
};

float hoven_turret_pitch_min DATA_SECTION(D_L12_00161F28) =
#include "data_inc/l12/D_L12_00161F28.inc"
    ;

float hoven_turret_pitch_max DATA_SECTION(D_L12_00161F2C) =
#include "data_inc/l12/D_L12_00161F2C.inc"
    ;

u32 hoven_turret_hud_frame_color[] DATA_SECTION(D_L12_00161F30) = {
#include "data_inc/l12/D_L12_00161F30.inc"
};

float hoven_turret_yaw_input_rate DATA_SECTION(D_L12_00161F50) =
#include "data_inc/l12/D_L12_00161F50.inc"
    ;

float hoven_turret_pitch_input_rate DATA_SECTION(D_L12_00161F54) =
#include "data_inc/l12/D_L12_00161F54.inc"
    ;

float hoven_turret_yaw_acceleration_rate DATA_SECTION(D_L12_00161F58) =
#include "data_inc/l12/D_L12_00161F58.inc"
    ;

float hoven_turret_pitch_acceleration_rate DATA_SECTION(D_L12_00161F5C) =
#include "data_inc/l12/D_L12_00161F5C.inc"
    ;

float hoven_turret_yaw_braking_rate DATA_SECTION(D_L12_00161F60) =
#include "data_inc/l12/D_L12_00161F60.inc"
    ;

float hoven_turret_pitch_braking_rate DATA_SECTION(D_L12_00161F64) =
#include "data_inc/l12/D_L12_00161F64.inc"
    ;

float hoven_turret_firing_offset_rate[] DATA_SECTION(D_L12_00161F68) = {
#include "data_inc/l12/D_L12_00161F68.inc"
};

float hoven_turret_camera_local_offset[] DATA_SECTION(D_L12_00161F70) = {
#include "data_inc/l12/D_L12_00161F70.inc"
};

u32 hoven_turret_manned DATA_SECTION(D_L12_00161F80) = 0;

u32 hoven_turret_destroyed DATA_SECTION(D_L12_00161F84) = 0;

u32 hoven_turret_hud_frame_vertex_0_uv DATA_SECTION(D_L12_00161F88) = 0;

u32 hoven_turret_hud_frame_vertex_1_uv DATA_SECTION(D_L12_00161F8C) =
#include "data_inc/l12/D_L12_00161F8C.inc"
    ;

u32 hoven_turret_hud_frame_vertex_2_uv DATA_SECTION(D_L12_00161F90) =
#include "data_inc/l12/D_L12_00161F90.inc"
    ;

u32 hoven_turret_hud_frame_vertex_3_uv[] DATA_SECTION(D_L12_00161F94) = {
#include "data_inc/l12/D_L12_00161F94.inc"
};

u32 hoven_turret_attempts DATA_SECTION(D_L12_00161FA0) = 0;

u32 planetbuster_defeated DATA_SECTION(D_L12_00161FA4) = 0;

float planetbuster_maximus_rotation_oscillation_common_factor_phase_rate_degrees DATA_SECTION(D_L12_00161FA8) =
#include "data_inc/l12/D_L12_00161FA8.inc"
    ;

float planetbuster_maximus_rotation_oscillation_component_mix_phase_rate_degrees DATA_SECTION(D_L12_00161FAC) =
#include "data_inc/l12/D_L12_00161FAC.inc"
    ;

float planetbuster_sway_amplitude DATA_SECTION(D_L12_00161FB0) =
#include "data_inc/l12/D_L12_00161FB0.inc"
    ;

u32 l12_planetbuster_maximus_proximity_fire_counter[3] DATA_SECTION(D_L12_00161FB4) = {0};

u32 planetbuster_fall_pos[4] DATA_SECTION(D_L12_00161FC0) = {0};

u32 planetbuster_maximus_detached_owner_rotation[4] DATA_SECTION(D_L12_00161FD0) = {0};

u32 planetbuster_path_pos[4] DATA_SECTION(D_L12_00161FE0) = {0};

u32 planetbuster_path_rot[] DATA_SECTION(D_L12_00161FF0) = {
#include "data_inc/l12/D_L12_00161FF0.inc"
};

float hoven_jitter_quad_color DATA_SECTION(D_L12_00162010) =
#include "data_inc/l12/D_L12_00162010.inc"
    ;

u32 hoven_jitter_quad_back_color[] DATA_SECTION(D_L12_00162014) = {
#include "data_inc/l12/D_L12_00162014.inc"
};

u32 hoven_jitter_quad_blend_a DATA_SECTION(D_L12_0016203C) = 0;

u32 hoven_jitter_quad_blend_b DATA_SECTION(D_L12_00162040) =
#include "data_inc/l12/D_L12_00162040.inc"
    ;

u32 hoven_jitter_quad_blend_c DATA_SECTION(D_L12_00162044) = 0;

u32 hoven_jitter_quad_blend_d DATA_SECTION(D_L12_00162048) =
#include "data_inc/l12/D_L12_00162048.inc"
    ;

u32 hoven_jitter_quad_back_blend_a DATA_SECTION(D_L12_0016204C) = 0;

u32 hoven_jitter_quad_back_blend_b DATA_SECTION(D_L12_00162050) =
#include "data_inc/l12/D_L12_00162050.inc"
    ;

u32 hoven_jitter_quad_back_blend_c DATA_SECTION(D_L12_00162054) = 0;

u32 hoven_jitter_quad_back_blend_d[] DATA_SECTION(D_L12_00162058) = {
#include "data_inc/l12/D_L12_00162058.inc"
};

char hoven_scrolling_second_layer_fixed_alpha[4] DATA_SECTION(D_L12_00162154) =
#include "data_inc/l12/D_L12_00162154.inc"
    ;

u32 hoven_scrolling_clipped_uv_scroll_rates DATA_SECTION(D_L12_00162158) = 0;

float D_L12_0016215C DATA_SECTION(D_L12_0016215C) =
#include "data_inc/l12/D_L12_0016215C.inc"
    ;

float hoven_scrolling_layer_phase_rates DATA_SECTION(D_L12_00162160) =
#include "data_inc/l12/D_L12_00162160.inc"
    ;

float D_L12_00162164[] DATA_SECTION(D_L12_00162164) = {
#include "data_inc/l12/D_L12_00162164.inc"
};

u32 hoven_layer_colors_scaled[2] DATA_SECTION(D_L12_00162170) = {0};

u32 hoven_layer_uv_scroll DATA_SECTION(D_L12_00162178) = 0;

u32 hoven_layer_uv_scroll_v[3] DATA_SECTION(D_L12_0016217C) = {0};

u32 hoven_overlay_uv_scroll DATA_SECTION(D_L12_00162188) = 0;

u32 D_L12_0016218C[] DATA_SECTION(D_L12_0016218C) = {
#include "data_inc/l12/D_L12_0016218C.inc"
};
