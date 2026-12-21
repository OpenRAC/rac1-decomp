/* Level 16 (Kalebo III), its data records
   lit: 0x0015F000 to 0x00162264
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L16_0015F000[] DATA_SECTION(D_L16_0015F000) = {
#include "data_inc/l16/D_L16_0015F000.inc"
};

char D_L16_0015F3C8[] DATA_SECTION(D_L16_0015F3C8) =
#include "data_inc/l16/D_L16_0015F3C8.inc"
    ;

char D_L16_0015F3D0[] DATA_SECTION(D_L16_0015F3D0) =
#include "data_inc/l16/D_L16_0015F3D0.inc"
    ;

char D_L16_0015F3D8[] DATA_SECTION(D_L16_0015F3D8) =
#include "data_inc/l16/D_L16_0015F3D8.inc"
    ;

char D_L16_0015F3E0[] DATA_SECTION(D_L16_0015F3E0) =
#include "data_inc/l16/D_L16_0015F3E0.inc"
    ;

u32 D_L16_0015F3E8[] DATA_SECTION(D_L16_0015F3E8) = {
#include "data_inc/l16/D_L16_0015F3E8.inc"
};

u32 kalebo3_zero_vec[5] DATA_SECTION(D_L16_0015F660) = {0};

float kalebo3_help_message_selector[] DATA_SECTION(D_L16_0015F674) = {
#include "data_inc/l16/D_L16_0015F674.inc"
};

u32 kalebo3_game_mode[2] DATA_SECTION(D_L16_0015F6A8) = {0};

u32 kalebo3_frame_count DATA_SECTION(D_L16_0015F6B0) = 0;

u32 blarg_elite_commando_extra_glow_gate[25] DATA_SECTION(D_L16_0015F6B4) = {0};

u32 kalebo3_hero_fall_state_height[] DATA_SECTION(D_L16_0015F718) = {
#include "data_inc/l16/D_L16_0015F718.inc"
};

float kalebo3_hero_double_tap_timer[] DATA_SECTION(D_L16_0015F758) = {
#include "data_inc/l16/D_L16_0015F758.inc"
};

u32 kalebo3_look_stat_timer DATA_SECTION(D_L16_0015F768) = 0;

u32 l16_recorded_look_usage_count[] DATA_SECTION(D_L16_0015F76C) = {
#include "data_inc/l16/D_L16_0015F76C.inc"
};

u32 kalebo3_hero_idle_anim_modes DATA_SECTION(D_L16_0015F7C8) =
#include "data_inc/l16/D_L16_0015F7C8.inc"
    ;

u32 run_animation_start_frame_after_landing[] DATA_SECTION(D_L16_0015F7CC) = {
#include "data_inc/l16/D_L16_0015F7CC.inc"
};

u32 kalebo3_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L16_0015F7D8) = {
#include "data_inc/l16/D_L16_0015F7D8.inc"
};

char D_L16_0015FD88[16] DATA_SECTION(D_L16_0015FD88) =
#include "data_inc/l16/D_L16_0015FD88.inc"
    ;

char D_L16_0015FD98[16] DATA_SECTION(D_L16_0015FD98) =
#include "data_inc/l16/D_L16_0015FD98.inc"
    ;

char D_L16_0015FDA8[16] DATA_SECTION(D_L16_0015FDA8) =
#include "data_inc/l16/D_L16_0015FDA8.inc"
    ;

char D_L16_0015FDB8[16] DATA_SECTION(D_L16_0015FDB8) =
#include "data_inc/l16/D_L16_0015FDB8.inc"
    ;

char D_L16_0015FDC8[16] DATA_SECTION(D_L16_0015FDC8) =
#include "data_inc/l16/D_L16_0015FDC8.inc"
    ;

char D_L16_0015FDD8[16] DATA_SECTION(D_L16_0015FDD8) =
#include "data_inc/l16/D_L16_0015FDD8.inc"
    ;

char D_L16_0015FDE8[16] DATA_SECTION(D_L16_0015FDE8) =
#include "data_inc/l16/D_L16_0015FDE8.inc"
    ;

char D_L16_0015FDF8[16] DATA_SECTION(D_L16_0015FDF8) =
#include "data_inc/l16/D_L16_0015FDF8.inc"
    ;

char D_L16_0015FE08[16] DATA_SECTION(D_L16_0015FE08) =
#include "data_inc/l16/D_L16_0015FE08.inc"
    ;

char D_L16_0015FE18[16] DATA_SECTION(D_L16_0015FE18) =
#include "data_inc/l16/D_L16_0015FE18.inc"
    ;

char D_L16_0015FE28[16] DATA_SECTION(D_L16_0015FE28) =
#include "data_inc/l16/D_L16_0015FE28.inc"
    ;

char D_L16_0015FE38[16] DATA_SECTION(D_L16_0015FE38) =
#include "data_inc/l16/D_L16_0015FE38.inc"
    ;

char D_L16_0015FE48[16] DATA_SECTION(D_L16_0015FE48) =
#include "data_inc/l16/D_L16_0015FE48.inc"
    ;

char D_L16_0015FE58[16] DATA_SECTION(D_L16_0015FE58) =
#include "data_inc/l16/D_L16_0015FE58.inc"
    ;

char D_L16_0015FE68[16] DATA_SECTION(D_L16_0015FE68) =
#include "data_inc/l16/D_L16_0015FE68.inc"
    ;

char D_L16_0015FE78[16] DATA_SECTION(D_L16_0015FE78) =
#include "data_inc/l16/D_L16_0015FE78.inc"
    ;

char D_L16_0015FE88[16] DATA_SECTION(D_L16_0015FE88) =
#include "data_inc/l16/D_L16_0015FE88.inc"
    ;

char D_L16_0015FE98[16] DATA_SECTION(D_L16_0015FE98) =
#include "data_inc/l16/D_L16_0015FE98.inc"
    ;

u32 D_L16_0015FEA8[] DATA_SECTION(D_L16_0015FEA8) = {
#include "data_inc/l16/D_L16_0015FEA8.inc"
};

char D_L16_0015FF10[] DATA_SECTION(D_L16_0015FF10) =
#include "data_inc/l16/D_L16_0015FF10.inc"
    ;

char D_L16_0015FF18[16] DATA_SECTION(D_L16_0015FF18) =
#include "data_inc/l16/D_L16_0015FF18.inc"
    ;

char D_L16_0015FF28[16] DATA_SECTION(D_L16_0015FF28) =
#include "data_inc/l16/D_L16_0015FF28.inc"
    ;

char D_L16_0015FF38[16] DATA_SECTION(D_L16_0015FF38) =
#include "data_inc/l16/D_L16_0015FF38.inc"
    ;

char D_L16_0015FF48[16] DATA_SECTION(D_L16_0015FF48) =
#include "data_inc/l16/D_L16_0015FF48.inc"
    ;

char D_L16_0015FF58[16] DATA_SECTION(D_L16_0015FF58) =
#include "data_inc/l16/D_L16_0015FF58.inc"
    ;

char D_L16_0015FF68[16] DATA_SECTION(D_L16_0015FF68) =
#include "data_inc/l16/D_L16_0015FF68.inc"
    ;

char D_L16_0015FF78[16] DATA_SECTION(D_L16_0015FF78) =
#include "data_inc/l16/D_L16_0015FF78.inc"
    ;

char D_L16_0015FF88[16] DATA_SECTION(D_L16_0015FF88) =
#include "data_inc/l16/D_L16_0015FF88.inc"
    ;

char D_L16_0015FF98[16] DATA_SECTION(D_L16_0015FF98) =
#include "data_inc/l16/D_L16_0015FF98.inc"
    ;

char D_L16_0015FFA8[16] DATA_SECTION(D_L16_0015FFA8) =
#include "data_inc/l16/D_L16_0015FFA8.inc"
    ;

char D_L16_0015FFB8[16] DATA_SECTION(D_L16_0015FFB8) =
#include "data_inc/l16/D_L16_0015FFB8.inc"
    ;

char D_L16_0015FFC8[16] DATA_SECTION(D_L16_0015FFC8) =
#include "data_inc/l16/D_L16_0015FFC8.inc"
    ;

u32 D_L16_0015FFD8[] DATA_SECTION(D_L16_0015FFD8) = {
#include "data_inc/l16/D_L16_0015FFD8.inc"
};

u8 D_L16_00160000[] DATA_SECTION(D_L16_00160000) = {
#include "data_inc/l16/D_L16_00160000.inc"
};

u8 D_L16_00160005[] DATA_SECTION(D_L16_00160005) = {
#include "data_inc/l16/D_L16_00160005.inc"
};

char D_L16_00160012[4] DATA_SECTION(D_L16_00160012) =
#include "data_inc/l16/D_L16_00160012.inc"
    ;

u16 D_L16_00160016 DATA_SECTION(D_L16_00160016) = 0;

u8 D_L16_00160018[] DATA_SECTION(D_L16_00160018) = {
#include "data_inc/l16/D_L16_00160018.inc"
};

u8 D_L16_00160031[] DATA_SECTION(D_L16_00160031) = {
#include "data_inc/l16/D_L16_00160031.inc"
};

u32 D_L16_00160040[] DATA_SECTION(D_L16_00160040) = {
#include "data_inc/l16/D_L16_00160040.inc"
};

u32 kalebo3_moby_array[] DATA_SECTION(D_L16_00160098) = {
#include "data_inc/l16/D_L16_00160098.inc"
};

u32 kalebo3_level_cuboids[4] DATA_SECTION(D_L16_001601AC) = {0};

u32 elevator_reference_transform_table[] DATA_SECTION(D_L16_001601BC) = {
#include "data_inc/l16/D_L16_001601BC.inc"
};

char D_L16_001601F8[8] DATA_SECTION(D_L16_001601F8) =
#include "data_inc/l16/D_L16_001601F8.inc"
    ;

u32 D_L16_00160200[] DATA_SECTION(D_L16_00160200) = {
#include "data_inc/l16/D_L16_00160200.inc"
};

u32 D_L16_00160368[2] DATA_SECTION(D_L16_00160368) = {0};

u32 D_L16_00160370[4] DATA_SECTION(D_L16_00160370) = {0};

u32 D_L16_00160380[] DATA_SECTION(D_L16_00160380) = {
#include "data_inc/l16/D_L16_00160380.inc"
};

u32 D_L16_001604CC[] DATA_SECTION(D_L16_001604CC) = {
#include "data_inc/l16/D_L16_001604CC.inc"
};

char D_L16_00160750[16] DATA_SECTION(D_L16_00160750) =
#include "data_inc/l16/D_L16_00160750.inc"
    ;

char D_L16_00160760[16] DATA_SECTION(D_L16_00160760) =
#include "data_inc/l16/D_L16_00160760.inc"
    ;

char D_L16_00160770[16] DATA_SECTION(D_L16_00160770) =
#include "data_inc/l16/D_L16_00160770.inc"
    ;

char D_L16_00160780[16] DATA_SECTION(D_L16_00160780) =
#include "data_inc/l16/D_L16_00160780.inc"
    ;

char D_L16_00160790[] DATA_SECTION(D_L16_00160790) =
#include "data_inc/l16/D_L16_00160790.inc"
    ;

char D_L16_001607A0[16] DATA_SECTION(D_L16_001607A0) =
#include "data_inc/l16/D_L16_001607A0.inc"
    ;

char D_L16_001607B0[16] DATA_SECTION(D_L16_001607B0) =
#include "data_inc/l16/D_L16_001607B0.inc"
    ;

char D_L16_001607C0[16] DATA_SECTION(D_L16_001607C0) =
#include "data_inc/l16/D_L16_001607C0.inc"
    ;

char D_L16_001607D0[16] DATA_SECTION(D_L16_001607D0) =
#include "data_inc/l16/D_L16_001607D0.inc"
    ;

u32 D_L16_001607E0[] DATA_SECTION(D_L16_001607E0) = {
#include "data_inc/l16/D_L16_001607E0.inc"
};

char D_L16_00160CC8[8] DATA_SECTION(D_L16_00160CC8) =
#include "data_inc/l16/D_L16_00160CC8.inc"
    ;

u32 D_L16_00160CD0[] DATA_SECTION(D_L16_00160CD0) = {
#include "data_inc/l16/D_L16_00160CD0.inc"
};

char D_L16_00160CE0[8] DATA_SECTION(D_L16_00160CE0) =
#include "data_inc/l16/D_L16_00160CE0.inc"
    ;

char D_L16_00160CE8[8] DATA_SECTION(D_L16_00160CE8) =
#include "data_inc/l16/D_L16_00160CE8.inc"
    ;

char D_L16_00160CF0[] DATA_SECTION(D_L16_00160CF0) =
#include "data_inc/l16/D_L16_00160CF0.inc"
    ;

u32 D_L16_00160CF8[] DATA_SECTION(D_L16_00160CF8) = {
#include "data_inc/l16/D_L16_00160CF8.inc"
};

char D_L16_00160D10[8] DATA_SECTION(D_L16_00160D10) =
#include "data_inc/l16/D_L16_00160D10.inc"
    ;

char D_L16_00160D18[8] DATA_SECTION(D_L16_00160D18) =
#include "data_inc/l16/D_L16_00160D18.inc"
    ;

char D_L16_00160D20[8] DATA_SECTION(D_L16_00160D20) =
#include "data_inc/l16/D_L16_00160D20.inc"
    ;

char D_L16_00160D28[8] DATA_SECTION(D_L16_00160D28) =
#include "data_inc/l16/D_L16_00160D28.inc"
    ;

char D_L16_00160D30[8] DATA_SECTION(D_L16_00160D30) =
#include "data_inc/l16/D_L16_00160D30.inc"
    ;

char D_L16_00160D38[8] DATA_SECTION(D_L16_00160D38) =
#include "data_inc/l16/D_L16_00160D38.inc"
    ;

char D_L16_00160D40[] DATA_SECTION(D_L16_00160D40) =
#include "data_inc/l16/D_L16_00160D40.inc"
    ;

u32 D_L16_00160D48[] DATA_SECTION(D_L16_00160D48) = {
#include "data_inc/l16/D_L16_00160D48.inc"
};

u32 D_L16_00160D60[] DATA_SECTION(D_L16_00160D60) = {
#include "data_inc/l16/D_L16_00160D60.inc"
};

char D_L16_00160D70[8] DATA_SECTION(D_L16_00160D70) =
#include "data_inc/l16/D_L16_00160D70.inc"
    ;

u32 D_L16_00160D78[] DATA_SECTION(D_L16_00160D78) = {
#include "data_inc/l16/D_L16_00160D78.inc"
};

char D_L16_00160D90[8] DATA_SECTION(D_L16_00160D90) =
#include "data_inc/l16/D_L16_00160D90.inc"
    ;

u32 D_L16_00160D98[] DATA_SECTION(D_L16_00160D98) = {
#include "data_inc/l16/D_L16_00160D98.inc"
};

u32 D_L16_00160DA8[] DATA_SECTION(D_L16_00160DA8) = {
#include "data_inc/l16/D_L16_00160DA8.inc"
};

char D_L16_00160DB8[8] DATA_SECTION(D_L16_00160DB8) =
#include "data_inc/l16/D_L16_00160DB8.inc"
    ;

u32 D_L16_00160DC0[] DATA_SECTION(D_L16_00160DC0) = {
#include "data_inc/l16/D_L16_00160DC0.inc"
};

u32 D_L16_00160DD8[2] DATA_SECTION(D_L16_00160DD8) = {0};

char D_L16_00160DE0[8] DATA_SECTION(D_L16_00160DE0) =
#include "data_inc/l16/D_L16_00160DE0.inc"
    ;

u32 D_L16_00160DE8[] DATA_SECTION(D_L16_00160DE8) = {
#include "data_inc/l16/D_L16_00160DE8.inc"
};

char D_L16_00160E00[16] DATA_SECTION(D_L16_00160E00) =
#include "data_inc/l16/D_L16_00160E00.inc"
    ;

char D_L16_00160E10[16] DATA_SECTION(D_L16_00160E10) =
#include "data_inc/l16/D_L16_00160E10.inc"
    ;

char D_L16_00160E20[16] DATA_SECTION(D_L16_00160E20) =
#include "data_inc/l16/D_L16_00160E20.inc"
    ;

char D_L16_00160E30[16] DATA_SECTION(D_L16_00160E30) =
#include "data_inc/l16/D_L16_00160E30.inc"
    ;

char D_L16_00160E40[16] DATA_SECTION(D_L16_00160E40) =
#include "data_inc/l16/D_L16_00160E40.inc"
    ;

char D_L16_00160E50[16] DATA_SECTION(D_L16_00160E50) =
#include "data_inc/l16/D_L16_00160E50.inc"
    ;

char D_L16_00160E60[16] DATA_SECTION(D_L16_00160E60) =
#include "data_inc/l16/D_L16_00160E60.inc"
    ;

char D_L16_00160E70[16] DATA_SECTION(D_L16_00160E70) =
#include "data_inc/l16/D_L16_00160E70.inc"
    ;

char D_L16_00160E80[16] DATA_SECTION(D_L16_00160E80) =
#include "data_inc/l16/D_L16_00160E80.inc"
    ;

char D_L16_00160E90[16] DATA_SECTION(D_L16_00160E90) =
#include "data_inc/l16/D_L16_00160E90.inc"
    ;

char D_L16_00160EA0[16] DATA_SECTION(D_L16_00160EA0) =
#include "data_inc/l16/D_L16_00160EA0.inc"
    ;

char D_L16_00160EB0[16] DATA_SECTION(D_L16_00160EB0) =
#include "data_inc/l16/D_L16_00160EB0.inc"
    ;

char D_L16_00160EC0[16] DATA_SECTION(D_L16_00160EC0) =
#include "data_inc/l16/D_L16_00160EC0.inc"
    ;

char D_L16_00160ED0[16] DATA_SECTION(D_L16_00160ED0) =
#include "data_inc/l16/D_L16_00160ED0.inc"
    ;

char D_L16_00160EE0[16] DATA_SECTION(D_L16_00160EE0) =
#include "data_inc/l16/D_L16_00160EE0.inc"
    ;

char D_L16_00160EF0[16] DATA_SECTION(D_L16_00160EF0) =
#include "data_inc/l16/D_L16_00160EF0.inc"
    ;

char D_L16_00160F00[8] DATA_SECTION(D_L16_00160F00) =
#include "data_inc/l16/D_L16_00160F00.inc"
    ;

char D_L16_00160F08[] DATA_SECTION(D_L16_00160F08) =
#include "data_inc/l16/D_L16_00160F08.inc"
    ;

char D_L16_00160F18[] DATA_SECTION(D_L16_00160F18) =
#include "data_inc/l16/D_L16_00160F18.inc"
    ;

char D_L16_00160F20[16] DATA_SECTION(D_L16_00160F20) =
#include "data_inc/l16/D_L16_00160F20.inc"
    ;

char D_L16_00160F30[8] DATA_SECTION(D_L16_00160F30) =
#include "data_inc/l16/D_L16_00160F30.inc"
    ;

char D_L16_00160F38[8] DATA_SECTION(D_L16_00160F38) =
#include "data_inc/l16/D_L16_00160F38.inc"
    ;

char D_L16_00160F40[8] DATA_SECTION(D_L16_00160F40) =
#include "data_inc/l16/D_L16_00160F40.inc"
    ;

u32 D_L16_00160F48[] DATA_SECTION(D_L16_00160F48) = {
#include "data_inc/l16/D_L16_00160F48.inc"
};

char D_L16_00160F60[8] DATA_SECTION(D_L16_00160F60) =
#include "data_inc/l16/D_L16_00160F60.inc"
    ;

u32 D_L16_00160F68[] DATA_SECTION(D_L16_00160F68) = {
#include "data_inc/l16/D_L16_00160F68.inc"
};

u32 kalebo3_water_patches[2] DATA_SECTION(D_L16_00161390) = {0};

u32 kalebo3_water_patch_count[] DATA_SECTION(D_L16_00161398) = {
#include "data_inc/l16/D_L16_00161398.inc"
};

float rocket_50_spawn_max_yaw_deg DATA_SECTION(D_L16_001614A8) =
#include "data_inc/l16/D_L16_001614A8.inc"
    ;

u32 rocket_50_spawn_max_pitch_deg[] DATA_SECTION(D_L16_001614AC) = {
#include "data_inc/l16/D_L16_001614AC.inc"
};

float reposition_effect_velocity_elevation_degrees DATA_SECTION(D_L16_001619A8) =
#include "data_inc/l16/D_L16_001619A8.inc"
    ;

float reposition_effect_velocity_scale_range_start DATA_SECTION(D_L16_001619AC) =
#include "data_inc/l16/D_L16_001619AC.inc"
    ;

float reposition_effect_velocity_scale_range_end DATA_SECTION(D_L16_001619B0) =
#include "data_inc/l16/D_L16_001619B0.inc"
    ;

float reposition_effect_spawn_z_offset DATA_SECTION(D_L16_001619B4) =
#include "data_inc/l16/D_L16_001619B4.inc"
    ;

u32 reposition_effect_radius_range_start DATA_SECTION(D_L16_001619B8) = 0;

u32 reposition_effect_radius_range_end[] DATA_SECTION(D_L16_001619BC) = {
#include "data_inc/l16/D_L16_001619BC.inc"
};

float conveyor_belt_base_speed DATA_SECTION(D_L16_00161A4C) =
#include "data_inc/l16/D_L16_00161A4C.inc"
    ;

u32 conveyor_belt_pulse_texture_id DATA_SECTION(D_L16_00161A50) =
#include "data_inc/l16/D_L16_00161A50.inc"
    ;

u32 conveyor_belt_scrolling_texture_id DATA_SECTION(D_L16_00161A54) =
#include "data_inc/l16/D_L16_00161A54.inc"
    ;

u32 conveyor_belt_alpha_blend_a_selector DATA_SECTION(D_L16_00161A58) = 0;

u32 conveyor_belt_alpha_blend_b_selector DATA_SECTION(D_L16_00161A5C) =
#include "data_inc/l16/D_L16_00161A5C.inc"
    ;

u32 conveyor_belt_alpha_blend_c_selector DATA_SECTION(D_L16_00161A60) = 0;

u32 conveyor_belt_alpha_blend_d_selector DATA_SECTION(D_L16_00161A64) =
#include "data_inc/l16/D_L16_00161A64.inc"
    ;

u32 conveyor_belt_pulse_color_start DATA_SECTION(D_L16_00161A68) =
#include "data_inc/l16/D_L16_00161A68.inc"
    ;

u32 conveyor_belt_pulse_color_end DATA_SECTION(D_L16_00161A6C) =
#include "data_inc/l16/D_L16_00161A6C.inc"
    ;

u32 conveyor_belt_scrolling_vertex_color[] DATA_SECTION(D_L16_00161A70) = {
#include "data_inc/l16/D_L16_00161A70.inc"
};

u32 test_dummy_hold_joint DATA_SECTION(D_L16_00161A88) = 0;

float test_dummy_bomb_horizontal_launch_speed DATA_SECTION(D_L16_00161A8C) =
#include "data_inc/l16/D_L16_00161A8C.inc"
    ;

float test_dummy_path_movement_speed_limit_gp DATA_SECTION(D_L16_00161A90) =
#include "data_inc/l16/D_L16_00161A90.inc"
    ;

float test_dummy_spray_range_gp[] DATA_SECTION(D_L16_00161A94) = {
#include "data_inc/l16/D_L16_00161A94.inc"
};

float test_dummy_glow_phase_rate_degrees DATA_SECTION(D_L16_00161A9C) =
#include "data_inc/l16/D_L16_00161A9C.inc"
    ;

u32 test_dummy_glow_pulse_color_start DATA_SECTION(D_L16_00161AA0) =
#include "data_inc/l16/D_L16_00161AA0.inc"
    ;

float test_dummy_glow_pulse_color_end DATA_SECTION(D_L16_00161AA4) =
#include "data_inc/l16/D_L16_00161AA4.inc"
    ;

u32 linked_pair_ribbon_alpha_blend_a_selector DATA_SECTION(D_L16_00161AA8) = 0;

u32 linked_pair_ribbon_alpha_blend_b_selector DATA_SECTION(D_L16_00161AAC) =
#include "data_inc/l16/D_L16_00161AAC.inc"
    ;

u32 linked_pair_ribbon_alpha_blend_c_selector DATA_SECTION(D_L16_00161AB0) = 0;

u32 linked_pair_ribbon_alpha_blend_d_selector DATA_SECTION(D_L16_00161AB4) =
#include "data_inc/l16/D_L16_00161AB4.inc"
    ;

float linked_pair_ribbon_origin_z_offset DATA_SECTION(D_L16_00161AB8) =
#include "data_inc/l16/D_L16_00161AB8.inc"
    ;

float linked_pair_ribbon_pass_z_step DATA_SECTION(D_L16_00161ABC) =
#include "data_inc/l16/D_L16_00161ABC.inc"
    ;

u32 linked_pair_ribbon_texture_id DATA_SECTION(D_L16_00161AC0) =
#include "data_inc/l16/D_L16_00161AC0.inc"
    ;

u32 linked_pair_ribbon_vertex_color DATA_SECTION(D_L16_00161AC4) =
#include "data_inc/l16/D_L16_00161AC4.inc"
    ;

u32 hoverboard_dummy_spray_initial_color DATA_SECTION(D_L16_00161AC8) =
#include "data_inc/l16/D_L16_00161AC8.inc"
    ;

u32 hoverboard_dummy_spray_final_color[] DATA_SECTION(D_L16_00161ACC) = {
#include "data_inc/l16/D_L16_00161ACC.inc"
};

u32 blarg_elite_commando_bobbing_and_voice_enabled_gp DATA_SECTION(D_L16_00161B34) =
#include "data_inc/l16/D_L16_00161B34.inc"
    ;

u32 blarg_elite_commando_joint_aim_enabled_gp DATA_SECTION(D_L16_00161B38) =
#include "data_inc/l16/D_L16_00161B38.inc"
    ;

u32 blarg_elite_commando_joint_sparks_enabled_gp DATA_SECTION(D_L16_00161B3C) =
#include "data_inc/l16/D_L16_00161B3C.inc"
    ;

float door_647_group_activation_value DATA_SECTION(D_L16_00161B40) =
#include "data_inc/l16/D_L16_00161B40.inc"
    ;

float test_dummy_door_height_offset DATA_SECTION(D_L16_00161B44) =
#include "data_inc/l16/D_L16_00161B44.inc"
    ;

u32 last_test_dummy_door_sound_request_frame DATA_SECTION(D_L16_00161B48) = 0;

u32 triggered_scene_rotation_y[] DATA_SECTION(D_L16_00161B4C) = {
#include "data_inc/l16/D_L16_00161B4C.inc"
};

u32 challenge_layout_param[] DATA_SECTION(D_L16_00161D34) = {
#include "data_inc/l16/D_L16_00161D34.inc"
};

float armed_transport_bounds_scale DATA_SECTION(D_L16_00161E38) =
#include "data_inc/l16/D_L16_00161E38.inc"
    ;

float armed_transport_spawn_direction_scale DATA_SECTION(D_L16_00161E3C) =
#include "data_inc/l16/D_L16_00161E3C.inc"
    ;

float armed_transport_max_path_speed DATA_SECTION(D_L16_00161E40) =
#include "data_inc/l16/D_L16_00161E40.inc"
    ;

float armed_transport_path_acceleration_coefficient_gp DATA_SECTION(D_L16_00161E44) =
#include "data_inc/l16/D_L16_00161E44.inc"
    ;

float armed_transport_bob_phase_speed_degrees DATA_SECTION(D_L16_00161E48) =
#include "data_inc/l16/D_L16_00161E48.inc"
    ;

float armed_transport_bob_amplitude DATA_SECTION(D_L16_00161E4C) =
#include "data_inc/l16/D_L16_00161E4C.inc"
    ;

float bolt_thief_path_speed DATA_SECTION(D_L16_00161E50) =
#include "data_inc/l16/D_L16_00161E50.inc"
    ;

float kalebo3_path_spring_stiffness DATA_SECTION(D_L16_00161E54) =
#include "data_inc/l16/D_L16_00161E54.inc"
    ;

u32 kalebo3_path_spring_damping[] DATA_SECTION(D_L16_00161E58) = {
#include "data_inc/l16/D_L16_00161E58.inc"
};

u32 l16_grindrail_gate_command_duration_frames DATA_SECTION(D_L16_00161E98) =
#include "data_inc/l16/D_L16_00161E98.inc"
    ;

u32 l16_grindrail_gate_glow_bright_color DATA_SECTION(D_L16_00161E9C) =
#include "data_inc/l16/D_L16_00161E9C.inc"
    ;

u32 l16_grindrail_gate_glow_dim_color DATA_SECTION(D_L16_00161EA0) =
#include "data_inc/l16/D_L16_00161EA0.inc"
    ;

u32 l16_local_bounds_trigger_command_timeout_frames DATA_SECTION(D_L16_00161EA4) =
#include "data_inc/l16/D_L16_00161EA4.inc"
    ;

u32 l16_local_bounds_trigger_dim_glow_color DATA_SECTION(D_L16_00161EA8) =
#include "data_inc/l16/D_L16_00161EA8.inc"
    ;

u32 l16_local_bounds_trigger_bright_glow_color DATA_SECTION(D_L16_00161EAC) =
#include "data_inc/l16/D_L16_00161EAC.inc"
    ;

float grindrail_button_local_offset[] DATA_SECTION(D_L16_00161EB0) = {
#include "data_inc/l16/D_L16_00161EB0.inc"
};

float grindrail_barrier_ring_rotation_speed DATA_SECTION(D_L16_00161EC0) =
#include "data_inc/l16/D_L16_00161EC0.inc"
    ;

float grindrail_barrier_ring_phase_speed DATA_SECTION(D_L16_00161EC4) =
#include "data_inc/l16/D_L16_00161EC4.inc"
    ;

float grindrail_barrier_accent_rotation_speeds[] DATA_SECTION(D_L16_00161EC8) = {
#include "data_inc/l16/D_L16_00161EC8.inc"
};

u32 grindrail_barrier_ring_blend_start_color DATA_SECTION(D_L16_00161ED8) =
#include "data_inc/l16/D_L16_00161ED8.inc"
    ;

u32 grindrail_barrier_ring_base_color DATA_SECTION(D_L16_00161EDC) =
#include "data_inc/l16/D_L16_00161EDC.inc"
    ;

u32 grindrail_barrier_accent_color[] DATA_SECTION(D_L16_00161EE0) = {
#include "data_inc/l16/D_L16_00161EE0.inc"
};

u32 grindrail_barrier_blend_minuend_selector DATA_SECTION(D_L16_00161EE8) = 0;

u32 grindrail_barrier_blend_subtrahend_selector DATA_SECTION(D_L16_00161EEC) =
#include "data_inc/l16/D_L16_00161EEC.inc"
    ;

u32 grindrail_barrier_blend_multiplier_selector DATA_SECTION(D_L16_00161EF0) = 0;

u32 grindrail_barrier_blend_addend_selector DATA_SECTION(D_L16_00161EF4) =
#include "data_inc/l16/D_L16_00161EF4.inc"
    ;

u32 grindrail_barrier_ring_texture_id DATA_SECTION(D_L16_00161EF8) =
#include "data_inc/l16/D_L16_00161EF8.inc"
    ;

u32 grindrail_barrier_accent_texture_id DATA_SECTION(D_L16_00161EFC) =
#include "data_inc/l16/D_L16_00161EFC.inc"
    ;

u32 grindrail_barrier_ring_quad_count[] DATA_SECTION(D_L16_00161F00) = {
#include "data_inc/l16/D_L16_00161F00.inc"
};

u32 chomper_move_params[] DATA_SECTION(D_L16_00161F08) = {
#include "data_inc/l16/D_L16_00161F08.inc"
};

float chomper_knockback_gravity DATA_SECTION(D_L16_00161F14) =
#include "data_inc/l16/D_L16_00161F14.inc"
    ;

float chomper_knockback_horizontal_speed_approach_rate DATA_SECTION(D_L16_00161F18) =
#include "data_inc/l16/D_L16_00161F18.inc"
    ;

float chomper_knockback_vertical_speed DATA_SECTION(D_L16_00161F1C) =
#include "data_inc/l16/D_L16_00161F1C.inc"
    ;

float chomper_knockback_horizontal_speed[] DATA_SECTION(D_L16_00161F20) = {
#include "data_inc/l16/D_L16_00161F20.inc"
};

float path_walker_gap_range_start DATA_SECTION(D_L16_00161F28) =
#include "data_inc/l16/D_L16_00161F28.inc"
    ;

float path_walker_gap_range_end DATA_SECTION(D_L16_00161F2C) =
#include "data_inc/l16/D_L16_00161F2C.inc"
    ;

float path_walker_speed_range_start DATA_SECTION(D_L16_00161F30) =
#include "data_inc/l16/D_L16_00161F30.inc"
    ;

float path_walker_speed_range_end DATA_SECTION(D_L16_00161F34) =
#include "data_inc/l16/D_L16_00161F34.inc"
    ;

float path_walker_speed_approach_acceleration DATA_SECTION(D_L16_00161F38) =
#include "data_inc/l16/D_L16_00161F38.inc"
    ;

float path_walker_height_range_start DATA_SECTION(D_L16_00161F3C) =
#include "data_inc/l16/D_L16_00161F3C.inc"
    ;

float path_walker_height_range_end[] DATA_SECTION(D_L16_00161F40) = {
#include "data_inc/l16/D_L16_00161F40.inc"
};

float path_walker_reposition_advance_rate DATA_SECTION(D_L16_00161F4C) =
#include "data_inc/l16/D_L16_00161F4C.inc"
    ;

char path_walker_draw_distance[4] DATA_SECTION(D_L16_00161F50) =
#include "data_inc/l16/D_L16_00161F50.inc"
    ;

float path_walker_initial_scale_multiplier DATA_SECTION(D_L16_00161F54) =
#include "data_inc/l16/D_L16_00161F54.inc"
    ;

u32 l16_path_walker_particle_initial_color DATA_SECTION(D_L16_00161F58) =
#include "data_inc/l16/D_L16_00161F58.inc"
    ;

u32 path_walker_particle_color_end DATA_SECTION(D_L16_00161F5C) =
#include "data_inc/l16/D_L16_00161F5C.inc"
    ;

float path_walker_particle_movement_velocity_scale DATA_SECTION(D_L16_00161F60) =
#include "data_inc/l16/D_L16_00161F60.inc"
    ;

float path_walker_particle_random_velocity_scale DATA_SECTION(D_L16_00161F64) =
#include "data_inc/l16/D_L16_00161F64.inc"
    ;

float path_walker_particle_target_scalar_scale DATA_SECTION(D_L16_00161F68) =
#include "data_inc/l16/D_L16_00161F68.inc"
    ;

float elevator_height_offset[] DATA_SECTION(D_L16_00161F6C) = {
#include "data_inc/l16/D_L16_00161F6C.inc"
};

float elevator_max_speed DATA_SECTION(D_L16_00161F78) =
#include "data_inc/l16/D_L16_00161F78.inc"
    ;

float elevator_height_acceleration[] DATA_SECTION(D_L16_00161F7C) = {
#include "data_inc/l16/D_L16_00161F7C.inc"
};

float elevator_ring_outer_radius DATA_SECTION(D_L16_00161F84) =
#include "data_inc/l16/D_L16_00161F84.inc"
    ;

float elevator_ring_half_height DATA_SECTION(D_L16_00161F88) =
#include "data_inc/l16/D_L16_00161F88.inc"
    ;

u32 l16_elevator_ring_blend_color_a_selector DATA_SECTION(D_L16_00161F8C) = 0;

u32 l16_elevator_ring_blend_color_b_selector DATA_SECTION(D_L16_00161F90) =
#include "data_inc/l16/D_L16_00161F90.inc"
    ;

u32 l16_elevator_ring_blend_alpha_selector DATA_SECTION(D_L16_00161F94) = 0;

u32 l16_elevator_ring_blend_color_d_selector DATA_SECTION(D_L16_00161F98) =
#include "data_inc/l16/D_L16_00161F98.inc"
    ;

u32 l16_elevator_ring_tint_start_color DATA_SECTION(D_L16_00161F9C) =
#include "data_inc/l16/D_L16_00161F9C.inc"
    ;

float l16_elevator_ring_tint_end_color[] DATA_SECTION(D_L16_00161FA0) = {
#include "data_inc/l16/D_L16_00161FA0.inc"
};

u32 elevator_ring_segment_angle_degrees[] DATA_SECTION(D_L16_00161FA8) = {
#include "data_inc/l16/D_L16_00161FA8.inc"
};

u32 reflection_mesh_trio_vertex_counts[] DATA_SECTION(D_L16_00161FB0) = {
#include "data_inc/l16/D_L16_00161FB0.inc"
};

u32 reflection_mesh_trio_position_tables[] DATA_SECTION(D_L16_00161FC0) = {
#include "data_inc/l16/D_L16_00161FC0.inc"
};

u32 reflection_mesh_trio_unused_pair_tables[] DATA_SECTION(D_L16_00161FD0) = {
#include "data_inc/l16/D_L16_00161FD0.inc"
};

u32 reflection_mesh_trio_direction_tables[] DATA_SECTION(D_L16_00161FE0) = {
#include "data_inc/l16/D_L16_00161FE0.inc"
};

u32 reflection_mesh_trio_colour_tables[] DATA_SECTION(D_L16_00161FF0) = {
#include "data_inc/l16/D_L16_00161FF0.inc"
};

u32 single_reflection_mesh_vertex_counts[] DATA_SECTION(D_L16_00162000) = {
#include "data_inc/l16/D_L16_00162000.inc"
};

u32 single_reflection_mesh_position_tables[] DATA_SECTION(D_L16_00162020) = {
#include "data_inc/l16/D_L16_00162020.inc"
};

u32 single_reflection_mesh_unused_pair_tables[] DATA_SECTION(D_L16_00162028) = {
#include "data_inc/l16/D_L16_00162028.inc"
};

u32 single_reflection_mesh_direction_tables[] DATA_SECTION(D_L16_00162030) = {
#include "data_inc/l16/D_L16_00162030.inc"
};

u32 single_reflection_mesh_colour_tables[] DATA_SECTION(D_L16_00162038) = {
#include "data_inc/l16/D_L16_00162038.inc"
};

u32 l16_single_reflection_mesh_bounds[4] DATA_SECTION(D_L16_00162040) = {0};

u32 reflection_mesh_pair_vertex_counts[] DATA_SECTION(D_L16_00162050) = {
#include "data_inc/l16/D_L16_00162050.inc"
};

u32 reflection_mesh_pair_position_tables[] DATA_SECTION(D_L16_00162058) = {
#include "data_inc/l16/D_L16_00162058.inc"
};

u32 reflection_mesh_pair_unused_pair_tables[] DATA_SECTION(D_L16_00162060) = {
#include "data_inc/l16/D_L16_00162060.inc"
};

u32 reflection_mesh_pair_direction_tables[] DATA_SECTION(D_L16_00162068) = {
#include "data_inc/l16/D_L16_00162068.inc"
};

u32 reflection_mesh_pair_colour_tables[] DATA_SECTION(D_L16_00162070) = {
#include "data_inc/l16/D_L16_00162070.inc"
};

u32 reflection_mesh_batch_vertex_counts[] DATA_SECTION(D_L16_00162078) = {
#include "data_inc/l16/D_L16_00162078.inc"
};

u32 reflection_mesh_batch_position_tables[] DATA_SECTION(D_L16_00162088) = {
#include "data_inc/l16/D_L16_00162088.inc"
};

u32 reflection_mesh_batch_unused_pair_tables[] DATA_SECTION(D_L16_00162098) = {
#include "data_inc/l16/D_L16_00162098.inc"
};

u32 reflection_mesh_batch_direction_tables[] DATA_SECTION(D_L16_001620A8) = {
#include "data_inc/l16/D_L16_001620A8.inc"
};

u32 reflection_mesh_batch_colour_tables[] DATA_SECTION(D_L16_001620B8) = {
#include "data_inc/l16/D_L16_001620B8.inc"
};

u32 reflection_mesh_trio_b_vertex_counts[] DATA_SECTION(D_L16_001620C8) = {
#include "data_inc/l16/D_L16_001620C8.inc"
};

u32 reflection_mesh_trio_b_position_tables[] DATA_SECTION(D_L16_001620D8) = {
#include "data_inc/l16/D_L16_001620D8.inc"
};
