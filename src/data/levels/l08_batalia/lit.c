/* Level 08 (Batalia), its data records
   lit: 0x0015F000 to 0x0016267C
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L08_0015F000[] DATA_SECTION(D_L08_0015F000) = {
#include "data_inc/l08/D_L08_0015F000.inc"
};

char D_L08_0015F3C8[] DATA_SECTION(D_L08_0015F3C8) =
#include "data_inc/l08/D_L08_0015F3C8.inc"
    ;

char D_L08_0015F3D0[] DATA_SECTION(D_L08_0015F3D0) =
#include "data_inc/l08/D_L08_0015F3D0.inc"
    ;

char D_L08_0015F3D8[] DATA_SECTION(D_L08_0015F3D8) =
#include "data_inc/l08/D_L08_0015F3D8.inc"
    ;

char D_L08_0015F3E0[] DATA_SECTION(D_L08_0015F3E0) =
#include "data_inc/l08/D_L08_0015F3E0.inc"
    ;

u32 D_L08_0015F3E8[] DATA_SECTION(D_L08_0015F3E8) = {
#include "data_inc/l08/D_L08_0015F3E8.inc"
};

u32 l08_effect_animation_time[] DATA_SECTION(D_L08_0015F4F8) = {
#include "data_inc/l08/D_L08_0015F4F8.inc"
};

u32 batalia_zero_vec[5] DATA_SECTION(D_L08_0015F660) = {0};

u32 batalia_help_message_selector[2] DATA_SECTION(D_L08_0015F674) = {0};

float batalia_big_head_cutscene_fov_scale DATA_SECTION(D_L08_0015F67C) =
#include "data_inc/l08/D_L08_0015F67C.inc"
    ;

u32 batalia_big_head_cutscene_camera_pullback[5] DATA_SECTION(D_L08_0015F680) = {0};

u32 bomber_tank_part1_destroyed DATA_SECTION(D_L08_0015F694) = 0;

u32 bomber_tank_part2_destroyed DATA_SECTION(D_L08_0015F698) = 0;

u32 bomber_tank_part3_destroyed DATA_SECTION(D_L08_0015F69C) = 0;

u32 bomber_tank_part4_destroyed[2] DATA_SECTION(D_L08_0015F6A0) = {0};

u32 batalia_game_mode[2] DATA_SECTION(D_L08_0015F6A8) = {0};

u32 batalia_frame_count DATA_SECTION(D_L08_0015F6B0) = 0;

u32 batalia_frame_cpu_load DATA_SECTION(D_L08_0015F6B4) = 0;

u32 batalia_draw_frame_load[24] DATA_SECTION(D_L08_0015F6B8) = {0};

u32 batalia_hero_fall_state_height[] DATA_SECTION(D_L08_0015F718) = {
#include "data_inc/l08/D_L08_0015F718.inc"
};

float batalia_hero_double_tap_timer[] DATA_SECTION(D_L08_0015F758) = {
#include "data_inc/l08/D_L08_0015F758.inc"
};

u32 batalia_usage_event_timer DATA_SECTION(D_L08_0015F768) = 0;

u32 l08_look_timer_completion_count[] DATA_SECTION(D_L08_0015F76C) = {
#include "data_inc/l08/D_L08_0015F76C.inc"
};

u32 batalia_hero_idle_anim_modes DATA_SECTION(D_L08_0015F7B8) =
#include "data_inc/l08/D_L08_0015F7B8.inc"
    ;

u32 hero_animation_4_start_frame[] DATA_SECTION(D_L08_0015F7BC) = {
#include "data_inc/l08/D_L08_0015F7BC.inc"
};

u32 batalia_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L08_0015F7C8) = {
#include "data_inc/l08/D_L08_0015F7C8.inc"
};

u32 batalia_mission_group_state[] DATA_SECTION(D_L08_0015FD08) = {
#include "data_inc/l08/D_L08_0015FD08.inc"
};

char D_L08_0015FD48[16] DATA_SECTION(D_L08_0015FD48) =
#include "data_inc/l08/D_L08_0015FD48.inc"
    ;

char D_L08_0015FD58[16] DATA_SECTION(D_L08_0015FD58) =
#include "data_inc/l08/D_L08_0015FD58.inc"
    ;

char D_L08_0015FD68[16] DATA_SECTION(D_L08_0015FD68) =
#include "data_inc/l08/D_L08_0015FD68.inc"
    ;

char D_L08_0015FD78[16] DATA_SECTION(D_L08_0015FD78) =
#include "data_inc/l08/D_L08_0015FD78.inc"
    ;

char D_L08_0015FD88[16] DATA_SECTION(D_L08_0015FD88) =
#include "data_inc/l08/D_L08_0015FD88.inc"
    ;

char D_L08_0015FD98[16] DATA_SECTION(D_L08_0015FD98) =
#include "data_inc/l08/D_L08_0015FD98.inc"
    ;

char D_L08_0015FDA8[16] DATA_SECTION(D_L08_0015FDA8) =
#include "data_inc/l08/D_L08_0015FDA8.inc"
    ;

char D_L08_0015FDB8[16] DATA_SECTION(D_L08_0015FDB8) =
#include "data_inc/l08/D_L08_0015FDB8.inc"
    ;

char D_L08_0015FDC8[16] DATA_SECTION(D_L08_0015FDC8) =
#include "data_inc/l08/D_L08_0015FDC8.inc"
    ;

char D_L08_0015FDD8[16] DATA_SECTION(D_L08_0015FDD8) =
#include "data_inc/l08/D_L08_0015FDD8.inc"
    ;

char D_L08_0015FDE8[16] DATA_SECTION(D_L08_0015FDE8) =
#include "data_inc/l08/D_L08_0015FDE8.inc"
    ;

char D_L08_0015FDF8[16] DATA_SECTION(D_L08_0015FDF8) =
#include "data_inc/l08/D_L08_0015FDF8.inc"
    ;

char D_L08_0015FE08[16] DATA_SECTION(D_L08_0015FE08) =
#include "data_inc/l08/D_L08_0015FE08.inc"
    ;

char D_L08_0015FE18[16] DATA_SECTION(D_L08_0015FE18) =
#include "data_inc/l08/D_L08_0015FE18.inc"
    ;

char D_L08_0015FE28[16] DATA_SECTION(D_L08_0015FE28) =
#include "data_inc/l08/D_L08_0015FE28.inc"
    ;

char D_L08_0015FE38[16] DATA_SECTION(D_L08_0015FE38) =
#include "data_inc/l08/D_L08_0015FE38.inc"
    ;

char D_L08_0015FE48[16] DATA_SECTION(D_L08_0015FE48) =
#include "data_inc/l08/D_L08_0015FE48.inc"
    ;

char D_L08_0015FE58[16] DATA_SECTION(D_L08_0015FE58) =
#include "data_inc/l08/D_L08_0015FE58.inc"
    ;

u32 D_L08_0015FE68[] DATA_SECTION(D_L08_0015FE68) = {
#include "data_inc/l08/D_L08_0015FE68.inc"
};

char D_L08_0015FED0[] DATA_SECTION(D_L08_0015FED0) =
#include "data_inc/l08/D_L08_0015FED0.inc"
    ;

char D_L08_0015FED8[16] DATA_SECTION(D_L08_0015FED8) =
#include "data_inc/l08/D_L08_0015FED8.inc"
    ;

char D_L08_0015FEE8[16] DATA_SECTION(D_L08_0015FEE8) =
#include "data_inc/l08/D_L08_0015FEE8.inc"
    ;

char D_L08_0015FEF8[16] DATA_SECTION(D_L08_0015FEF8) =
#include "data_inc/l08/D_L08_0015FEF8.inc"
    ;

char D_L08_0015FF08[16] DATA_SECTION(D_L08_0015FF08) =
#include "data_inc/l08/D_L08_0015FF08.inc"
    ;

char D_L08_0015FF18[16] DATA_SECTION(D_L08_0015FF18) =
#include "data_inc/l08/D_L08_0015FF18.inc"
    ;

char D_L08_0015FF28[16] DATA_SECTION(D_L08_0015FF28) =
#include "data_inc/l08/D_L08_0015FF28.inc"
    ;

char D_L08_0015FF38[16] DATA_SECTION(D_L08_0015FF38) =
#include "data_inc/l08/D_L08_0015FF38.inc"
    ;

char D_L08_0015FF48[16] DATA_SECTION(D_L08_0015FF48) =
#include "data_inc/l08/D_L08_0015FF48.inc"
    ;

char D_L08_0015FF58[16] DATA_SECTION(D_L08_0015FF58) =
#include "data_inc/l08/D_L08_0015FF58.inc"
    ;

char D_L08_0015FF68[16] DATA_SECTION(D_L08_0015FF68) =
#include "data_inc/l08/D_L08_0015FF68.inc"
    ;

char D_L08_0015FF78[16] DATA_SECTION(D_L08_0015FF78) =
#include "data_inc/l08/D_L08_0015FF78.inc"
    ;

char D_L08_0015FF88[16] DATA_SECTION(D_L08_0015FF88) =
#include "data_inc/l08/D_L08_0015FF88.inc"
    ;

u32 D_L08_0015FF98[] DATA_SECTION(D_L08_0015FF98) = {
#include "data_inc/l08/D_L08_0015FF98.inc"
};

u8 D_L08_00160000[] DATA_SECTION(D_L08_00160000) = {
#include "data_inc/l08/D_L08_00160000.inc"
};

u8 D_L08_00160005[] DATA_SECTION(D_L08_00160005) = {
#include "data_inc/l08/D_L08_00160005.inc"
};

u16 D_L08_00160012[] DATA_SECTION(D_L08_00160012) = {
#include "data_inc/l08/D_L08_00160012.inc"
};

u16 D_L08_00160016 DATA_SECTION(D_L08_00160016) =
#include "data_inc/l08/D_L08_00160016.inc"
    ;

u8 D_L08_00160018[] DATA_SECTION(D_L08_00160018) = {
#include "data_inc/l08/D_L08_00160018.inc"
};

char D_L08_00160031[11] DATA_SECTION(D_L08_00160031) =
#include "data_inc/l08/D_L08_00160031.inc"
    ;

u32 available_moby_slot_count DATA_SECTION(D_L08_0016003C) = 0;

u32 D_L08_00160040[6] DATA_SECTION(D_L08_00160040) = {0};

u32 batalia_mobys DATA_SECTION(D_L08_00160058) = 0;

u32 batalia_mobys_last[] DATA_SECTION(D_L08_0016005C) = {
#include "data_inc/l08/D_L08_0016005C.inc"
};

u32 batalia_scene_points[] DATA_SECTION(D_L08_0016016C) = {
#include "data_inc/l08/D_L08_0016016C.inc"
};

char D_L08_001601B8[8] DATA_SECTION(D_L08_001601B8) =
#include "data_inc/l08/D_L08_001601B8.inc"
    ;

u32 D_L08_001601C0[] DATA_SECTION(D_L08_001601C0) = {
#include "data_inc/l08/D_L08_001601C0.inc"
};

float moby_offset_effect_size_gp DATA_SECTION(D_L08_00160280) =
#include "data_inc/l08/D_L08_00160280.inc"
    ;

u32 moby_offset_effect_color_gp DATA_SECTION(D_L08_00160284) =
#include "data_inc/l08/D_L08_00160284.inc"
    ;

u32 moby_offset_effect_offset_length_gp[] DATA_SECTION(D_L08_00160288) = {
#include "data_inc/l08/D_L08_00160288.inc"
};

u32 batalia_ground_scatter_hero_offset[4] DATA_SECTION(D_L08_001602D0) = {0};

u32 ground_particle_scatter_floor_z[] DATA_SECTION(D_L08_001602E0) = {
#include "data_inc/l08/D_L08_001602E0.inc"
};

u32 D_L08_00160328[2] DATA_SECTION(D_L08_00160328) = {0};

u32 D_L08_00160330[4] DATA_SECTION(D_L08_00160330) = {0};

u32 D_L08_00160340[] DATA_SECTION(D_L08_00160340) = {
#include "data_inc/l08/D_L08_00160340.inc"
};

u32 D_L08_0016048C[] DATA_SECTION(D_L08_0016048C) = {
#include "data_inc/l08/D_L08_0016048C.inc"
};

char D_L08_00160710[16] DATA_SECTION(D_L08_00160710) =
#include "data_inc/l08/D_L08_00160710.inc"
    ;

char D_L08_00160720[16] DATA_SECTION(D_L08_00160720) =
#include "data_inc/l08/D_L08_00160720.inc"
    ;

char D_L08_00160730[16] DATA_SECTION(D_L08_00160730) =
#include "data_inc/l08/D_L08_00160730.inc"
    ;

char D_L08_00160740[16] DATA_SECTION(D_L08_00160740) =
#include "data_inc/l08/D_L08_00160740.inc"
    ;

char D_L08_00160750[] DATA_SECTION(D_L08_00160750) =
#include "data_inc/l08/D_L08_00160750.inc"
    ;

char D_L08_00160760[16] DATA_SECTION(D_L08_00160760) =
#include "data_inc/l08/D_L08_00160760.inc"
    ;

char D_L08_00160770[16] DATA_SECTION(D_L08_00160770) =
#include "data_inc/l08/D_L08_00160770.inc"
    ;

char D_L08_00160780[16] DATA_SECTION(D_L08_00160780) =
#include "data_inc/l08/D_L08_00160780.inc"
    ;

char D_L08_00160790[16] DATA_SECTION(D_L08_00160790) =
#include "data_inc/l08/D_L08_00160790.inc"
    ;

u32 D_L08_001607A0[] DATA_SECTION(D_L08_001607A0) = {
#include "data_inc/l08/D_L08_001607A0.inc"
};

char D_L08_00160C88[8] DATA_SECTION(D_L08_00160C88) =
#include "data_inc/l08/D_L08_00160C88.inc"
    ;

u32 D_L08_00160C90[] DATA_SECTION(D_L08_00160C90) = {
#include "data_inc/l08/D_L08_00160C90.inc"
};

char D_L08_00160CA0[8] DATA_SECTION(D_L08_00160CA0) =
#include "data_inc/l08/D_L08_00160CA0.inc"
    ;

char D_L08_00160CA8[8] DATA_SECTION(D_L08_00160CA8) =
#include "data_inc/l08/D_L08_00160CA8.inc"
    ;

char D_L08_00160CB0[] DATA_SECTION(D_L08_00160CB0) =
#include "data_inc/l08/D_L08_00160CB0.inc"
    ;

u32 D_L08_00160CB8[] DATA_SECTION(D_L08_00160CB8) = {
#include "data_inc/l08/D_L08_00160CB8.inc"
};

char D_L08_00160CD0[8] DATA_SECTION(D_L08_00160CD0) =
#include "data_inc/l08/D_L08_00160CD0.inc"
    ;

char D_L08_00160CD8[8] DATA_SECTION(D_L08_00160CD8) =
#include "data_inc/l08/D_L08_00160CD8.inc"
    ;

char D_L08_00160CE0[8] DATA_SECTION(D_L08_00160CE0) =
#include "data_inc/l08/D_L08_00160CE0.inc"
    ;

char D_L08_00160CE8[8] DATA_SECTION(D_L08_00160CE8) =
#include "data_inc/l08/D_L08_00160CE8.inc"
    ;

char D_L08_00160CF0[8] DATA_SECTION(D_L08_00160CF0) =
#include "data_inc/l08/D_L08_00160CF0.inc"
    ;

char D_L08_00160CF8[8] DATA_SECTION(D_L08_00160CF8) =
#include "data_inc/l08/D_L08_00160CF8.inc"
    ;

char D_L08_00160D00[] DATA_SECTION(D_L08_00160D00) =
#include "data_inc/l08/D_L08_00160D00.inc"
    ;

u32 D_L08_00160D08[] DATA_SECTION(D_L08_00160D08) = {
#include "data_inc/l08/D_L08_00160D08.inc"
};

u32 D_L08_00160D20[] DATA_SECTION(D_L08_00160D20) = {
#include "data_inc/l08/D_L08_00160D20.inc"
};

char D_L08_00160D30[8] DATA_SECTION(D_L08_00160D30) =
#include "data_inc/l08/D_L08_00160D30.inc"
    ;

u32 D_L08_00160D38[] DATA_SECTION(D_L08_00160D38) = {
#include "data_inc/l08/D_L08_00160D38.inc"
};

char D_L08_00160D50[8] DATA_SECTION(D_L08_00160D50) =
#include "data_inc/l08/D_L08_00160D50.inc"
    ;

u32 D_L08_00160D58[] DATA_SECTION(D_L08_00160D58) = {
#include "data_inc/l08/D_L08_00160D58.inc"
};

u32 D_L08_00160D68[] DATA_SECTION(D_L08_00160D68) = {
#include "data_inc/l08/D_L08_00160D68.inc"
};

char D_L08_00160D78[8] DATA_SECTION(D_L08_00160D78) =
#include "data_inc/l08/D_L08_00160D78.inc"
    ;

u32 D_L08_00160D80[] DATA_SECTION(D_L08_00160D80) = {
#include "data_inc/l08/D_L08_00160D80.inc"
};

u32 D_L08_00160D98[2] DATA_SECTION(D_L08_00160D98) = {0};

char D_L08_00160DA0[8] DATA_SECTION(D_L08_00160DA0) =
#include "data_inc/l08/D_L08_00160DA0.inc"
    ;

u32 D_L08_00160DA8[] DATA_SECTION(D_L08_00160DA8) = {
#include "data_inc/l08/D_L08_00160DA8.inc"
};

char D_L08_00160DC0[16] DATA_SECTION(D_L08_00160DC0) =
#include "data_inc/l08/D_L08_00160DC0.inc"
    ;

char D_L08_00160DD0[16] DATA_SECTION(D_L08_00160DD0) =
#include "data_inc/l08/D_L08_00160DD0.inc"
    ;

char D_L08_00160DE0[16] DATA_SECTION(D_L08_00160DE0) =
#include "data_inc/l08/D_L08_00160DE0.inc"
    ;

char D_L08_00160DF0[16] DATA_SECTION(D_L08_00160DF0) =
#include "data_inc/l08/D_L08_00160DF0.inc"
    ;

char D_L08_00160E00[16] DATA_SECTION(D_L08_00160E00) =
#include "data_inc/l08/D_L08_00160E00.inc"
    ;

char D_L08_00160E10[16] DATA_SECTION(D_L08_00160E10) =
#include "data_inc/l08/D_L08_00160E10.inc"
    ;

char D_L08_00160E20[16] DATA_SECTION(D_L08_00160E20) =
#include "data_inc/l08/D_L08_00160E20.inc"
    ;

char D_L08_00160E30[16] DATA_SECTION(D_L08_00160E30) =
#include "data_inc/l08/D_L08_00160E30.inc"
    ;

char D_L08_00160E40[16] DATA_SECTION(D_L08_00160E40) =
#include "data_inc/l08/D_L08_00160E40.inc"
    ;

char D_L08_00160E50[16] DATA_SECTION(D_L08_00160E50) =
#include "data_inc/l08/D_L08_00160E50.inc"
    ;

char D_L08_00160E60[16] DATA_SECTION(D_L08_00160E60) =
#include "data_inc/l08/D_L08_00160E60.inc"
    ;

char D_L08_00160E70[16] DATA_SECTION(D_L08_00160E70) =
#include "data_inc/l08/D_L08_00160E70.inc"
    ;

char D_L08_00160E80[16] DATA_SECTION(D_L08_00160E80) =
#include "data_inc/l08/D_L08_00160E80.inc"
    ;

char D_L08_00160E90[16] DATA_SECTION(D_L08_00160E90) =
#include "data_inc/l08/D_L08_00160E90.inc"
    ;

char D_L08_00160EA0[16] DATA_SECTION(D_L08_00160EA0) =
#include "data_inc/l08/D_L08_00160EA0.inc"
    ;

char D_L08_00160EB0[16] DATA_SECTION(D_L08_00160EB0) =
#include "data_inc/l08/D_L08_00160EB0.inc"
    ;

char D_L08_00160EC0[8] DATA_SECTION(D_L08_00160EC0) =
#include "data_inc/l08/D_L08_00160EC0.inc"
    ;

char D_L08_00160EC8[] DATA_SECTION(D_L08_00160EC8) =
#include "data_inc/l08/D_L08_00160EC8.inc"
    ;

char D_L08_00160ED8[] DATA_SECTION(D_L08_00160ED8) =
#include "data_inc/l08/D_L08_00160ED8.inc"
    ;

char D_L08_00160EE0[16] DATA_SECTION(D_L08_00160EE0) =
#include "data_inc/l08/D_L08_00160EE0.inc"
    ;

char D_L08_00160EF0[8] DATA_SECTION(D_L08_00160EF0) =
#include "data_inc/l08/D_L08_00160EF0.inc"
    ;

char D_L08_00160EF8[8] DATA_SECTION(D_L08_00160EF8) =
#include "data_inc/l08/D_L08_00160EF8.inc"
    ;

char D_L08_00160F00[8] DATA_SECTION(D_L08_00160F00) =
#include "data_inc/l08/D_L08_00160F00.inc"
    ;

u32 D_L08_00160F08[] DATA_SECTION(D_L08_00160F08) = {
#include "data_inc/l08/D_L08_00160F08.inc"
};

char D_L08_00160F20[8] DATA_SECTION(D_L08_00160F20) =
#include "data_inc/l08/D_L08_00160F20.inc"
    ;

u32 D_L08_00160F28[] DATA_SECTION(D_L08_00160F28) = {
#include "data_inc/l08/D_L08_00160F28.inc"
};

u32 batalia_pool_draw_tiles[2] DATA_SECTION(D_L08_00161350) = {0};

u32 batalia_pool_draw_count[] DATA_SECTION(D_L08_00161358) = {
#include "data_inc/l08/D_L08_00161358.inc"
};

char bolt_pickup_collision_clearance_distance_gp[12] DATA_SECTION(D_L08_001614DC) =
#include "data_inc/l08/D_L08_001614DC.inc"
    ;

u32 bolt_pickup_collision_stop_speed_threshold_gp DATA_SECTION(D_L08_001614E8) = 0;

float bolt_pickup_collision_speed_reduction_gp DATA_SECTION(D_L08_001614EC) =
#include "data_inc/l08/D_L08_001614EC.inc"
    ;

char bolt_pickup_bob_period_ticks_gp[4] DATA_SECTION(D_L08_001614F0) =
#include "data_inc/l08/D_L08_001614F0.inc"
    ;

float bolt_pickup_bob_amplitude_gp DATA_SECTION(D_L08_001614F4) =
#include "data_inc/l08/D_L08_001614F4.inc"
    ;

float bolt_pickup_spin_increment_range_start_gp DATA_SECTION(D_L08_001614F8) =
#include "data_inc/l08/D_L08_001614F8.inc"
    ;

u32 bolt_pickup_spin_increment_range_end_gp[] DATA_SECTION(D_L08_001614FC) = {
#include "data_inc/l08/D_L08_001614FC.inc"
};

float bomb_downward_acceleration_gp[] DATA_SECTION(D_L08_001618F0) = {
#include "data_inc/l08/D_L08_001618F0.inc"
};

u32 l08_bomb_moving_particle_initial_colors[] DATA_SECTION(D_L08_001618F8) = {
#include "data_inc/l08/D_L08_001618F8.inc"
};

float scoutbot_beam_colors[] DATA_SECTION(D_L08_00161908) = {
#include "data_inc/l08/D_L08_00161908.inc"
};

u32 scoutbot_pvar_d0_data[] DATA_SECTION(D_L08_00161918) = {
#include "data_inc/l08/D_L08_00161918.inc"
};

u32 scoutbot_beam_base_z DATA_SECTION(D_L08_00161924) =
#include "data_inc/l08/D_L08_00161924.inc"
    ;

float scoutbot_glow_position_offset_scale_gp DATA_SECTION(D_L08_00161928) =
#include "data_inc/l08/D_L08_00161928.inc"
    ;

float scoutbot_glow_quad_vertex_scale_gp DATA_SECTION(D_L08_0016192C) =
#include "data_inc/l08/D_L08_0016192C.inc"
    ;

float batalia_bomber_tank_anim_ref_speed[] DATA_SECTION(D_L08_00161930) = {
#include "data_inc/l08/D_L08_00161930.inc"
};

u32 batalia_bomber_tank_shot_speed[] DATA_SECTION(D_L08_00161938) = {
#include "data_inc/l08/D_L08_00161938.inc"
};

float bomber_tank_vars_b58_init DATA_SECTION(D_L08_0016195C) =
#include "data_inc/l08/D_L08_0016195C.inc"
    ;

float bomber_tank_vars_b5a_init DATA_SECTION(D_L08_00161960) =
#include "data_inc/l08/D_L08_00161960.inc"
    ;

u32 bomber_tank_joint_particle_initial_color_gp DATA_SECTION(D_L08_00161964) =
#include "data_inc/l08/D_L08_00161964.inc"
    ;

u32 bomber_tank_joint_particle_second_color_gp DATA_SECTION(D_L08_00161968) =
#include "data_inc/l08/D_L08_00161968.inc"
    ;

float batalia_bomber_tank_spark_speed DATA_SECTION(D_L08_0016196C) =
#include "data_inc/l08/D_L08_0016196C.inc"
    ;

float batalia_bomber_tank_spark_accel_z[] DATA_SECTION(D_L08_00161970) = {
#include "data_inc/l08/D_L08_00161970.inc"
};

float batalia_bomber_tank_spark_spread DATA_SECTION(D_L08_00161978) =
#include "data_inc/l08/D_L08_00161978.inc"
    ;

u32 bomber_tank_joint_particle_duration_frames_range_start_gp DATA_SECTION(D_L08_0016197C) =
#include "data_inc/l08/D_L08_0016197C.inc"
    ;

u32 bomber_tank_joint_particle_second_frame_count_range_start_gp DATA_SECTION(D_L08_00161980) =
#include "data_inc/l08/D_L08_00161980.inc"
    ;

u32 bomber_tank_joint_particle_third_frame_count_range_start_gp DATA_SECTION(D_L08_00161984) =
#include "data_inc/l08/D_L08_00161984.inc"
    ;

float bomber_tank_joint_particle_velocity_w_gp DATA_SECTION(D_L08_00161988) =
#include "data_inc/l08/D_L08_00161988.inc"
    ;

u32 bomber_tank_joint_particle_spread_vector_w_gp[] DATA_SECTION(D_L08_0016198C) = {
#include "data_inc/l08/D_L08_0016198C.inc"
};

u32 water_entry_plane_initialized_gp[] DATA_SECTION(D_L08_00161A00) = {
#include "data_inc/l08/D_L08_00161A00.inc"
};

float batalia_bombthrower_walk_speed_max DATA_SECTION(D_L08_00161A08) =
#include "data_inc/l08/D_L08_00161A08.inc"
    ;

float l08_bombthrower_throw_timing_speed_gp[] DATA_SECTION(D_L08_00161A0C) = {
#include "data_inc/l08/D_L08_00161A0C.inc"
};

u32 l08_bombthrower_aim_shortening_rate_gp DATA_SECTION(D_L08_00161A18) = 0;

float l08_bombthrower_death_horizontal_knockback_speed_gp DATA_SECTION(D_L08_00161A1C) =
#include "data_inc/l08/D_L08_00161A1C.inc"
    ;

float l08_bombthrower_death_vertical_knockback_speed_gp[] DATA_SECTION(D_L08_00161A20) = {
#include "data_inc/l08/D_L08_00161A20.inc"
};

float line_puff_initial_z_velocity_range_end_gp[] DATA_SECTION(D_L08_00161A28) = {
#include "data_inc/l08/D_L08_00161A28.inc"
};

char line_puff_position_jitter_range_end_gp[8] DATA_SECTION(D_L08_00161A30) =
#include "data_inc/l08/D_L08_00161A30.inc"
    ;

u32 line_puff_duration_frames_gp DATA_SECTION(D_L08_00161A38) = 0;

u32 batalia_bombthrower_scale[] DATA_SECTION(D_L08_00161A3C) = {
#include "data_inc/l08/D_L08_00161A3C.inc"
};

u32 l08_bombthrower_fade_interpolation_divisor_gp[] DATA_SECTION(D_L08_00161A60) = {
#include "data_inc/l08/D_L08_00161A60.inc"
};

float rocket_configured_heading_speed_base_gp DATA_SECTION(D_L08_00161A90) =
#include "data_inc/l08/D_L08_00161A90.inc"
    ;

float rocket_guidance_velocity_correction_limit_gp DATA_SECTION(D_L08_00161A94) =
#include "data_inc/l08/D_L08_00161A94.inc"
    ;

float rocket_route_speed_gp DATA_SECTION(D_L08_00161A98) =
#include "data_inc/l08/D_L08_00161A98.inc"
    ;

float rocket_target_hit_distance_gp[] DATA_SECTION(D_L08_00161A9C) = {
#include "data_inc/l08/D_L08_00161A9C.inc"
};

u32 rocket_effect_radial_speed_range_end_gp[] DATA_SECTION(D_L08_00161AA4) = {
#include "data_inc/l08/D_L08_00161AA4.inc"
};

char rocket_guidance_effect_frame_count_gp[4] DATA_SECTION(D_L08_00161AB0) =
#include "data_inc/l08/D_L08_00161AB0.inc"
    ;

float rocket_guidance_effect_velocity_w_gp DATA_SECTION(D_L08_00161AB4) =
#include "data_inc/l08/D_L08_00161AB4.inc"
    ;

float rocket_guidance_effect_auxiliary_vector_w_gp DATA_SECTION(D_L08_00161AB8) =
#include "data_inc/l08/D_L08_00161AB8.inc"
    ;

float rocket_guidance_effect_initial_color_gp DATA_SECTION(D_L08_00161ABC) =
#include "data_inc/l08/D_L08_00161ABC.inc"
    ;

char rocket_guidance_effect_second_color_gp[4] DATA_SECTION(D_L08_00161AC0) =
#include "data_inc/l08/D_L08_00161AC0.inc"
    ;

u32 rocket_color_red_gp DATA_SECTION(D_L08_00161AC4) =
#include "data_inc/l08/D_L08_00161AC4.inc"
    ;

char rocket_color_green_gp[4] DATA_SECTION(D_L08_00161AC8) =
#include "data_inc/l08/D_L08_00161AC8.inc"
    ;

char rocket_color_blue_gp[4] DATA_SECTION(D_L08_00161ACC) =
#include "data_inc/l08/D_L08_00161ACC.inc"
    ;

float rocket_scale_multiplier_gp DATA_SECTION(D_L08_00161AD0) =
#include "data_inc/l08/D_L08_00161AD0.inc"
    ;

float batalia_path_mover_speed DATA_SECTION(D_L08_00161AD4) =
#include "data_inc/l08/D_L08_00161AD4.inc"
    ;

float moby_motion_spark_first_displacement_scale_gp DATA_SECTION(D_L08_00161AD8) =
#include "data_inc/l08/D_L08_00161AD8.inc"
    ;

float moby_motion_spark_second_displacement_scale_gp DATA_SECTION(D_L08_00161ADC) =
#include "data_inc/l08/D_L08_00161ADC.inc"
    ;

float moby_motion_spark_jitter_magnitude_range_end_gp DATA_SECTION(D_L08_00161AE0) =
#include "data_inc/l08/D_L08_00161AE0.inc"
    ;

u32 moby_motion_spark_frame_count_random_span_gp DATA_SECTION(D_L08_00161AE4) =
#include "data_inc/l08/D_L08_00161AE4.inc"
    ;

char moby_motion_spark_second_frame_count_base_gp[4] DATA_SECTION(D_L08_00161AE8) =
#include "data_inc/l08/D_L08_00161AE8.inc"
    ;

u32 moby_motion_spark_third_frame_count_base_gp DATA_SECTION(D_L08_00161AEC) =
#include "data_inc/l08/D_L08_00161AEC.inc"
    ;

float moby_motion_spark_frame_count_variation_extent_gp DATA_SECTION(D_L08_00161AF0) =
#include "data_inc/l08/D_L08_00161AF0.inc"
    ;

float moby_motion_spark_first_vector_w_range_start_gp DATA_SECTION(D_L08_00161AF4) =
#include "data_inc/l08/D_L08_00161AF4.inc"
    ;

float moby_motion_spark_first_vector_w_range_end_gp DATA_SECTION(D_L08_00161AF8) =
#include "data_inc/l08/D_L08_00161AF8.inc"
    ;

float moby_motion_spark_second_vector_w_range_start_gp DATA_SECTION(D_L08_00161AFC) =
#include "data_inc/l08/D_L08_00161AFC.inc"
    ;

float moby_motion_spark_second_vector_w_range_end_gp DATA_SECTION(D_L08_00161B00) =
#include "data_inc/l08/D_L08_00161B00.inc"
    ;

u32 moby_motion_spark_initial_color_start_gp DATA_SECTION(D_L08_00161B04) =
#include "data_inc/l08/D_L08_00161B04.inc"
    ;

u32 moby_motion_spark_initial_color_end_gp DATA_SECTION(D_L08_00161B08) =
#include "data_inc/l08/D_L08_00161B08.inc"
    ;

u32 moby_motion_spark_second_color_start_gp DATA_SECTION(D_L08_00161B0C) =
#include "data_inc/l08/D_L08_00161B0C.inc"
    ;

u32 moby_motion_spark_second_color_end_gp[] DATA_SECTION(D_L08_00161B10) = {
#include "data_inc/l08/D_L08_00161B10.inc"
};

float batalia_cannon_dismount_offset_gp[] DATA_SECTION(D_L08_00161B20) = {
#include "data_inc/l08/D_L08_00161B20.inc"
};

float batalia_cannon_hud_radar_distance_scale[] DATA_SECTION(D_L08_00161B50) = {
#include "data_inc/l08/D_L08_00161B50.inc"
};

u32 batalia_cannon_hud_frame_colour[] DATA_SECTION(D_L08_00161B58) = {
#include "data_inc/l08/D_L08_00161B58.inc"
};

u32 batalia_cannon_hud_blink_marker_color DATA_SECTION(D_L08_00161B64) =
#include "data_inc/l08/D_L08_00161B64.inc"
    ;

u32 batalia_cannon_hud_indexed_marker_color DATA_SECTION(D_L08_00161B68) =
#include "data_inc/l08/D_L08_00161B68.inc"
    ;

u32 batalia_cannon_hud_linked_marker_color[] DATA_SECTION(D_L08_00161B6C) = {
#include "data_inc/l08/D_L08_00161B6C.inc"
};

float batalia_cannon_max_yaw_rate_gp DATA_SECTION(D_L08_00161B78) =
#include "data_inc/l08/D_L08_00161B78.inc"
    ;

float batalia_cannon_max_pitch_rate_gp DATA_SECTION(D_L08_00161B7C) =
#include "data_inc/l08/D_L08_00161B7C.inc"
    ;

float batalia_cannon_yaw_acceleration_gp DATA_SECTION(D_L08_00161B80) =
#include "data_inc/l08/D_L08_00161B80.inc"
    ;

float batalia_cannon_pitch_acceleration_gp DATA_SECTION(D_L08_00161B84) =
#include "data_inc/l08/D_L08_00161B84.inc"
    ;

float batalia_cannon_yaw_deceleration_gp DATA_SECTION(D_L08_00161B88) =
#include "data_inc/l08/D_L08_00161B88.inc"
    ;

float batalia_cannon_pitch_deceleration_gp DATA_SECTION(D_L08_00161B8C) =
#include "data_inc/l08/D_L08_00161B8C.inc"
    ;

float batalia_cannon_rocket_speed_gp[] DATA_SECTION(D_L08_00161B90) = {
#include "data_inc/l08/D_L08_00161B90.inc"
};

char batalia_cannon_left_gun_offset_gp[16] DATA_SECTION(D_L08_00161BA0) =
#include "data_inc/l08/D_L08_00161BA0.inc"
    ;

char batalia_cannon_right_gun_offset_gp[16] DATA_SECTION(D_L08_00161BB0) =
#include "data_inc/l08/D_L08_00161BB0.inc"
    ;

float batalia_cannon_left_muzzle_offset_gp[] DATA_SECTION(D_L08_00161BC0) = {
#include "data_inc/l08/D_L08_00161BC0.inc"
};

float batalia_cannon_right_muzzle_offset_gp[] DATA_SECTION(D_L08_00161BD0) = {
#include "data_inc/l08/D_L08_00161BD0.inc"
};

float batalia_cannon_camera_offset_gp[] DATA_SECTION(D_L08_00161BE0) = {
#include "data_inc/l08/D_L08_00161BE0.inc"
};

float batalia_cannon_hud_dial_center_x DATA_SECTION(D_L08_00161BF0) =
#include "data_inc/l08/D_L08_00161BF0.inc"
    ;

float batalia_cannon_hud_dial_center_y DATA_SECTION(D_L08_00161BF4) =
#include "data_inc/l08/D_L08_00161BF4.inc"
    ;

float batalia_cannon_hud_dial_frame_half_width DATA_SECTION(D_L08_00161BF8) =
#include "data_inc/l08/D_L08_00161BF8.inc"
    ;

float batalia_cannon_hud_dial_frame_half_height DATA_SECTION(D_L08_00161BFC) =
#include "data_inc/l08/D_L08_00161BFC.inc"
    ;

float batalia_cannon_hud_health_dial_radius_x DATA_SECTION(D_L08_00161C00) =
#include "data_inc/l08/D_L08_00161C00.inc"
    ;

float batalia_cannon_hud_health_dial_radius_y DATA_SECTION(D_L08_00161C04) =
#include "data_inc/l08/D_L08_00161C04.inc"
    ;

float batalia_cannon_hud_needle_radius_x DATA_SECTION(D_L08_00161C08) =
#include "data_inc/l08/D_L08_00161C08.inc"
    ;

float batalia_cannon_hud_needle_radius_y DATA_SECTION(D_L08_00161C0C) =
#include "data_inc/l08/D_L08_00161C0C.inc"
    ;

float batalia_cannon_hud_radar_center_x DATA_SECTION(D_L08_00161C10) =
#include "data_inc/l08/D_L08_00161C10.inc"
    ;

float batalia_cannon_hud_radar_center_y DATA_SECTION(D_L08_00161C14) =
#include "data_inc/l08/D_L08_00161C14.inc"
    ;

float batalia_cannon_hud_radar_frame_half_width DATA_SECTION(D_L08_00161C18) =
#include "data_inc/l08/D_L08_00161C18.inc"
    ;

float batalia_cannon_hud_radar_frame_half_height DATA_SECTION(D_L08_00161C1C) =
#include "data_inc/l08/D_L08_00161C1C.inc"
    ;

float batalia_cannon_hud_linked_marker_half_width DATA_SECTION(D_L08_00161C20) =
#include "data_inc/l08/D_L08_00161C20.inc"
    ;

float batalia_cannon_hud_linked_marker_half_height DATA_SECTION(D_L08_00161C24) =
#include "data_inc/l08/D_L08_00161C24.inc"
    ;

float batalia_cannon_hud_indexed_marker_half_width DATA_SECTION(D_L08_00161C28) =
#include "data_inc/l08/D_L08_00161C28.inc"
    ;

float batalia_cannon_hud_indexed_marker_half_height DATA_SECTION(D_L08_00161C2C) =
#include "data_inc/l08/D_L08_00161C2C.inc"
    ;

u32 batalia_cannon_hud_frame_texture_offset DATA_SECTION(D_L08_00161C30) =
#include "data_inc/l08/D_L08_00161C30.inc"
    ;

u32 batalia_cannon_hud_marker_texture DATA_SECTION(D_L08_00161C34) =
#include "data_inc/l08/D_L08_00161C34.inc"
    ;

u32 batalia_cannon_hud_yaw_needle_texture DATA_SECTION(D_L08_00161C38) =
#include "data_inc/l08/D_L08_00161C38.inc"
    ;

u32 batalia_cannon_hud_pitch_needle_texture DATA_SECTION(D_L08_00161C3C) =
#include "data_inc/l08/D_L08_00161C3C.inc"
    ;

u32 batalia_cannon_hud_frame_uv0 DATA_SECTION(D_L08_00161C40) = 0;

u32 batalia_cannon_hud_frame_uv1 DATA_SECTION(D_L08_00161C44) =
#include "data_inc/l08/D_L08_00161C44.inc"
    ;

u32 batalia_cannon_hud_frame_uv2 DATA_SECTION(D_L08_00161C48) =
#include "data_inc/l08/D_L08_00161C48.inc"
    ;

u32 batalia_cannon_hud_frame_uv3 DATA_SECTION(D_L08_00161C4C) =
#include "data_inc/l08/D_L08_00161C4C.inc"
    ;

u32 batalia_cannon_hud_marker_uv0 DATA_SECTION(D_L08_00161C50) = 0;

u32 batalia_cannon_hud_marker_uv1 DATA_SECTION(D_L08_00161C54) =
#include "data_inc/l08/D_L08_00161C54.inc"
    ;

u32 batalia_cannon_hud_marker_uv2 DATA_SECTION(D_L08_00161C58) =
#include "data_inc/l08/D_L08_00161C58.inc"
    ;

u32 batalia_cannon_hud_marker_uv3 DATA_SECTION(D_L08_00161C5C) =
#include "data_inc/l08/D_L08_00161C5C.inc"
    ;

u32 batalia_cannon_hud_health_dial_uv0 DATA_SECTION(D_L08_00161C60) =
#include "data_inc/l08/D_L08_00161C60.inc"
    ;

u32 batalia_cannon_hud_health_dial_uv1 DATA_SECTION(D_L08_00161C64) =
#include "data_inc/l08/D_L08_00161C64.inc"
    ;

u32 batalia_cannon_hud_health_dial_uv2 DATA_SECTION(D_L08_00161C68) =
#include "data_inc/l08/D_L08_00161C68.inc"
    ;

u32 batalia_cannon_hud_health_dial_uv3 DATA_SECTION(D_L08_00161C6C) = 0;

u32 batalia_cannon_hud_needle_uv0 DATA_SECTION(D_L08_00161C70) = 0;

u32 batalia_cannon_hud_needle_uv1 DATA_SECTION(D_L08_00161C74) =
#include "data_inc/l08/D_L08_00161C74.inc"
    ;

u32 batalia_cannon_hud_needle_uv2 DATA_SECTION(D_L08_00161C78) =
#include "data_inc/l08/D_L08_00161C78.inc"
    ;

u32 batalia_cannon_hud_needle_uv3 DATA_SECTION(D_L08_00161C7C) =
#include "data_inc/l08/D_L08_00161C7C.inc"
    ;

float batalia_cannon_visual_offset_gp[] DATA_SECTION(D_L08_00161C80) = {
#include "data_inc/l08/D_L08_00161C80.inc"
};

char falling_debris_burst_particle_count[4] DATA_SECTION(D_L08_00161C90) =
#include "data_inc/l08/D_L08_00161C90.inc"
    ;

float l08_falling_debris_burst_initial_particle_word DATA_SECTION(D_L08_00161C94) =
#include "data_inc/l08/D_L08_00161C94.inc"
    ;

float l08_falling_debris_burst_second_particle_word DATA_SECTION(D_L08_00161C98) =
#include "data_inc/l08/D_L08_00161C98.inc"
    ;

float falling_debris_burst_primary_vertical_scale DATA_SECTION(D_L08_00161C9C) =
#include "data_inc/l08/D_L08_00161C9C.inc"
    ;

float falling_debris_burst_secondary_vertical_scale DATA_SECTION(D_L08_00161CA0) =
#include "data_inc/l08/D_L08_00161CA0.inc"
    ;

u32 falling_debris_burst_primary_planar_scale DATA_SECTION(D_L08_00161CA4) = 0;

float falling_debris_burst_secondary_planar_scale DATA_SECTION(D_L08_00161CA8) =
#include "data_inc/l08/D_L08_00161CA8.inc"
    ;

u32 falling_debris_burst_frame_count_random_min DATA_SECTION(D_L08_00161CAC) =
#include "data_inc/l08/D_L08_00161CAC.inc"
    ;

u32 falling_debris_burst_secondary_frame_count_random_min DATA_SECTION(D_L08_00161CB0) =
#include "data_inc/l08/D_L08_00161CB0.inc"
    ;

u32 falling_debris_burst_tertiary_frame_count_random_min DATA_SECTION(D_L08_00161CB4) =
#include "data_inc/l08/D_L08_00161CB4.inc"
    ;

float falling_debris_burst_primary_vector_w DATA_SECTION(D_L08_00161CB8) =
#include "data_inc/l08/D_L08_00161CB8.inc"
    ;

float falling_debris_burst_secondary_vector_w DATA_SECTION(D_L08_00161CBC) =
#include "data_inc/l08/D_L08_00161CBC.inc"
    ;

u32 falling_debris_smoke_choices[] DATA_SECTION(D_L08_00161CC0) = {
#include "data_inc/l08/D_L08_00161CC0.inc"
};

float gunship_path_speed_gp DATA_SECTION(D_L08_00161CC8) =
#include "data_inc/l08/D_L08_00161CC8.inc"
    ;

float gunship_part_spin_speed_degrees_gp[] DATA_SECTION(D_L08_00161CCC) = {
#include "data_inc/l08/D_L08_00161CCC.inc"
};

float gunship_turn_acceleration_degrees_gp DATA_SECTION(D_L08_00161CD4) =
#include "data_inc/l08/D_L08_00161CD4.inc"
    ;

float gunship_max_turn_speed_degrees_gp DATA_SECTION(D_L08_00161CD8) =
#include "data_inc/l08/D_L08_00161CD8.inc"
    ;

u32 gunship_updates_disabled_gp DATA_SECTION(D_L08_00161CDC) = 0;

float bolt_thief_waypoint_speed_gp[] DATA_SECTION(D_L08_00161CE0) = {
#include "data_inc/l08/D_L08_00161CE0.inc"
};

float bolt_pickup_quad_center_offset_along_moby_e0 DATA_SECTION(D_L08_00161CEC) =
#include "data_inc/l08/D_L08_00161CEC.inc"
    ;

float bolt_pickup_quad_center_offset_along_moby_c0 DATA_SECTION(D_L08_00161CF0) =
#include "data_inc/l08/D_L08_00161CF0.inc"
    ;

float batalia_bolt_tilt_deg DATA_SECTION(D_L08_00161CF4) =
#include "data_inc/l08/D_L08_00161CF4.inc"
    ;

float batalia_bolt5_tilt_deg DATA_SECTION(D_L08_00161CF8) =
#include "data_inc/l08/D_L08_00161CF8.inc"
    ;

float batalia_bolt10_tilt_deg DATA_SECTION(D_L08_00161CFC) =
#include "data_inc/l08/D_L08_00161CFC.inc"
    ;

float batalia_bolt_lift DATA_SECTION(D_L08_00161D00) =
#include "data_inc/l08/D_L08_00161D00.inc"
    ;

float batalia_bolt5_lift DATA_SECTION(D_L08_00161D04) =
#include "data_inc/l08/D_L08_00161D04.inc"
    ;

float batalia_bolt10_lift DATA_SECTION(D_L08_00161D08) =
#include "data_inc/l08/D_L08_00161D08.inc"
    ;

float batalia_bolt_forward_offset DATA_SECTION(D_L08_00161D0C) =
#include "data_inc/l08/D_L08_00161D0C.inc"
    ;

float batalia_bolt5_forward_offset DATA_SECTION(D_L08_00161D10) =
#include "data_inc/l08/D_L08_00161D10.inc"
    ;

float batalia_bolt10_forward_offset DATA_SECTION(D_L08_00161D14) =
#include "data_inc/l08/D_L08_00161D14.inc"
    ;

float l08_bolt_pickup_collection_target_speed DATA_SECTION(D_L08_00161D18) =
#include "data_inc/l08/D_L08_00161D18.inc"
    ;

float l08_bolt_pickup_collection_acceleration[] DATA_SECTION(D_L08_00161D1C) = {
#include "data_inc/l08/D_L08_00161D1C.inc"
};

float l08_bolt_pickup_collection_launch_spin_speed_degrees DATA_SECTION(D_L08_00161D24) =
#include "data_inc/l08/D_L08_00161D24.inc"
    ;

float l08_bolt_pickup_detached_fall_spin_speed_degrees DATA_SECTION(D_L08_00161D28) =
#include "data_inc/l08/D_L08_00161D28.inc"
    ;

float bolt_pickup_default_surface_orbit_speed_degrees DATA_SECTION(D_L08_00161D2C) =
#include "data_inc/l08/D_L08_00161D2C.inc"
    ;

float l08_bolt_pickup_default_surface_roll_speed_degrees DATA_SECTION(D_L08_00161D30) =
#include "data_inc/l08/D_L08_00161D30.inc"
    ;

float l08_five_bolt_pickup_surface_orbit_speed_degrees DATA_SECTION(D_L08_00161D34) =
#include "data_inc/l08/D_L08_00161D34.inc"
    ;

float five_bolt_pickup_surface_roll_speed_degrees DATA_SECTION(D_L08_00161D38) =
#include "data_inc/l08/D_L08_00161D38.inc"
    ;

float l08_ten_bolt_pickup_surface_orbit_speed_degrees DATA_SECTION(D_L08_00161D3C) =
#include "data_inc/l08/D_L08_00161D3C.inc"
    ;

float ten_bolt_pickup_surface_roll_speed_degrees DATA_SECTION(D_L08_00161D40) =
#include "data_inc/l08/D_L08_00161D40.inc"
    ;

float batalia_bolt_scale DATA_SECTION(D_L08_00161D44) =
#include "data_inc/l08/D_L08_00161D44.inc"
    ;

float batalia_bolt5_scale DATA_SECTION(D_L08_00161D48) =
#include "data_inc/l08/D_L08_00161D48.inc"
    ;

float batalia_bolt10_scale DATA_SECTION(D_L08_00161D4C) =
#include "data_inc/l08/D_L08_00161D4C.inc"
    ;

u32 bolt_pickup_collection_alpha_fade_enabled DATA_SECTION(D_L08_00161D50) = 0;

u32 l08_bolt_pickup_collection_scale_fade_enabled DATA_SECTION(D_L08_00161D54) =
#include "data_inc/l08/D_L08_00161D54.inc"
    ;

u32 bolt_pickup_rotating_quad_enabled DATA_SECTION(D_L08_00161D58) =
#include "data_inc/l08/D_L08_00161D58.inc"
    ;

u32 l08_bolt_pickup_initial_rotating_quad_color DATA_SECTION(D_L08_00161D5C) =
#include "data_inc/l08/D_L08_00161D5C.inc"
    ;

float l08_bolt_pickup_surface_return_base_duration DATA_SECTION(D_L08_00161D60) =
#include "data_inc/l08/D_L08_00161D60.inc"
    ;

u32 l08_bolt_pickup_last_collection_sound_frame DATA_SECTION(D_L08_00161D64) = 0;

float moby_creation_default_timer_frames_gp DATA_SECTION(D_L08_00161D68) =
#include "data_inc/l08/D_L08_00161D68.inc"
    ;

float homing_projectile_trail_particle_count_limit_gp DATA_SECTION(D_L08_00161D6C) =
#include "data_inc/l08/D_L08_00161D6C.inc"
    ;

float moby_creation_particle_count_limit_gp DATA_SECTION(D_L08_00161D70) =
#include "data_inc/l08/D_L08_00161D70.inc"
    ;

float homing_projectile_spin_rate_degrees_gp DATA_SECTION(D_L08_00161D74) =
#include "data_inc/l08/D_L08_00161D74.inc"
    ;

u32 homing_projectile_trail_initial_spark_word_gp DATA_SECTION(D_L08_00161D78) =
#include "data_inc/l08/D_L08_00161D78.inc"
    ;

u32 homing_projectile_trail_second_spark_word_gp DATA_SECTION(D_L08_00161D7C) =
#include "data_inc/l08/D_L08_00161D7C.inc"
    ;

u32 moby_creation_initial_spark_word_gp DATA_SECTION(D_L08_00161D80) =
#include "data_inc/l08/D_L08_00161D80.inc"
    ;

u32 moby_creation_second_spark_word_gp DATA_SECTION(D_L08_00161D84) =
#include "data_inc/l08/D_L08_00161D84.inc"
    ;

u32 moby_creation_initial_particle_word_gp DATA_SECTION(D_L08_00161D88) =
#include "data_inc/l08/D_L08_00161D88.inc"
    ;

u32 moby_creation_second_particle_word_gp DATA_SECTION(D_L08_00161D8C) =
#include "data_inc/l08/D_L08_00161D8C.inc"
    ;

float homing_projectile_trail_spread_speed_limit_gp DATA_SECTION(D_L08_00161D90) =
#include "data_inc/l08/D_L08_00161D90.inc"
    ;

float moby_creation_particle_spread_speed_base_gp DATA_SECTION(D_L08_00161D94) =
#include "data_inc/l08/D_L08_00161D94.inc"
    ;

u32 l08_turret_rocket_spark_first_frame_count_base DATA_SECTION(D_L08_00161D98) =
#include "data_inc/l08/D_L08_00161D98.inc"
    ;

u32 l08_turret_rocket_spark_second_frame_count_base DATA_SECTION(D_L08_00161D9C) =
#include "data_inc/l08/D_L08_00161D9C.inc"
    ;

u32 l08_turret_rocket_spark_third_frame_count_base DATA_SECTION(D_L08_00161DA0) =
#include "data_inc/l08/D_L08_00161DA0.inc"
    ;

float moby_creation_particle_primary_motion_w_gp DATA_SECTION(D_L08_00161DA4) =
#include "data_inc/l08/D_L08_00161DA4.inc"
    ;

float moby_creation_particle_secondary_motion_w_gp DATA_SECTION(D_L08_00161DA8) =
#include "data_inc/l08/D_L08_00161DA8.inc"
    ;

float homing_projectile_trail_primary_motion_w_gp DATA_SECTION(D_L08_00161DAC) =
#include "data_inc/l08/D_L08_00161DAC.inc"
    ;

float homing_projectile_trail_secondary_motion_w_gp DATA_SECTION(D_L08_00161DB0) =
#include "data_inc/l08/D_L08_00161DB0.inc"
    ;

float shrub_path_speed_gp DATA_SECTION(D_L08_00161DB4) =
#include "data_inc/l08/D_L08_00161DB4.inc"
    ;

float shrub_part_spin_speed_degrees_gp[] DATA_SECTION(D_L08_00161DB8) = {
#include "data_inc/l08/D_L08_00161DB8.inc"
};

u32 shrub_updates_disabled_gp DATA_SECTION(D_L08_00161DC0) = 0;

float heavy_gunship_path_speed_gp DATA_SECTION(D_L08_00161DC4) =
#include "data_inc/l08/D_L08_00161DC4.inc"
    ;

float heavy_gunship_part_spin_speed_degrees_gp[] DATA_SECTION(D_L08_00161DC8) = {
#include "data_inc/l08/D_L08_00161DC8.inc"
};

u32 heavy_gunship_updates_disabled_gp[] DATA_SECTION(D_L08_00161DD0) = {
#include "data_inc/l08/D_L08_00161DD0.inc"
};

float layered_mesh_effect_center_x DATA_SECTION(D_L08_00161E50) =
#include "data_inc/l08/D_L08_00161E50.inc"
    ;

float layered_mesh_effect_center_y DATA_SECTION(D_L08_00161E54) =
#include "data_inc/l08/D_L08_00161E54.inc"
    ;

float layered_mesh_effect_center_z DATA_SECTION(D_L08_00161E58) =
#include "data_inc/l08/D_L08_00161E58.inc"
    ;

float layered_mesh_effect_culling_radius DATA_SECTION(D_L08_00161E5C) =
#include "data_inc/l08/D_L08_00161E5C.inc"
    ;

char scrolled_mesh_unscaled_fixed_alpha[4] DATA_SECTION(D_L08_00161E60) =
#include "data_inc/l08/D_L08_00161E60.inc"
    ;

char scrolled_mesh_subtractive_base_fixed_alpha[4] DATA_SECTION(D_L08_00161E64) =
#include "data_inc/l08/D_L08_00161E64.inc"
    ;

char scrolled_mesh_additive_base_fixed_alpha[8] DATA_SECTION(D_L08_00161E68) =
#include "data_inc/l08/D_L08_00161E68.inc"
    ;

float scroll_entry_x_rates_gp DATA_SECTION(D_L08_00161E70) =
#include "data_inc/l08/D_L08_00161E70.inc"
    ;

float scroll_speed_y[] DATA_SECTION(D_L08_00161E74) = {
#include "data_inc/l08/D_L08_00161E74.inc"
};

char offset_mesh_first_pass_fixed_alpha[4] DATA_SECTION(D_L08_00161E80) =
#include "data_inc/l08/D_L08_00161E80.inc"
    ;

u32 offset_mesh_second_pass_fixed_alpha[] DATA_SECTION(D_L08_00161E84) = {
#include "data_inc/l08/D_L08_00161E84.inc"
};

char pair_offset_mesh_fixed_alpha[4] DATA_SECTION(D_L08_00161E90) =
#include "data_inc/l08/D_L08_00161E90.inc"
    ;

u32 layered_mesh_rgba_tables_initialized DATA_SECTION(D_L08_00161E94) = 0;

u32 layered_mesh_effect_fade_alpha[2] DATA_SECTION(D_L08_00161E98) = {0};

u32 scroll_pos_x DATA_SECTION(D_L08_00161EA0) = 0;

u32 scroll_pos_y[3] DATA_SECTION(D_L08_00161EA4) = {0};

u32 batalia_mesh8_scroll_offset DATA_SECTION(D_L08_00161EB0) = 0;

u32 D_L08_00161EB4 DATA_SECTION(D_L08_00161EB4) = 0;

u32 l08_layered_mesh_effect_sine_phase_pair DATA_SECTION(D_L08_00161EB8) = 0;

u32 D_L08_00161EBC[] DATA_SECTION(D_L08_00161EBC) = {
#include "data_inc/l08/D_L08_00161EBC.inc"
};

float landmine_spin_rate_degrees_gp DATA_SECTION(D_L08_00162000) =
#include "data_inc/l08/D_L08_00162000.inc"
    ;

u32 spark_emitter_default_initial_spark_word_gp DATA_SECTION(D_L08_00162004) =
#include "data_inc/l08/D_L08_00162004.inc"
    ;

u32 spark_emitter_default_second_spark_word_gp DATA_SECTION(D_L08_00162008) =
#include "data_inc/l08/D_L08_00162008.inc"
    ;

float spark_emitter_default_primary_z_increment_base_gp DATA_SECTION(D_L08_0016200C) =
#include "data_inc/l08/D_L08_0016200C.inc"
    ;

u32 spark_emitter_default_primary_magnitude_base_gp DATA_SECTION(D_L08_00162010) = 0;

float spark_emitter_default_secondary_z_increment_base_gp DATA_SECTION(D_L08_00162014) =
#include "data_inc/l08/D_L08_00162014.inc"
    ;

float spark_emitter_default_secondary_magnitude_base_gp DATA_SECTION(D_L08_00162018) =
#include "data_inc/l08/D_L08_00162018.inc"
    ;

char spark_emitter_default_frame_count_base_gp[4] DATA_SECTION(D_L08_0016201C) =
#include "data_inc/l08/D_L08_0016201C.inc"
    ;

char spark_emitter_default_second_frame_count_base_gp[4] DATA_SECTION(D_L08_00162020) =
#include "data_inc/l08/D_L08_00162020.inc"
    ;

char spark_emitter_default_third_frame_count_base_gp[4] DATA_SECTION(D_L08_00162024) =
#include "data_inc/l08/D_L08_00162024.inc"
    ;

char spark_emitter_default_timer_reset_gp[4] DATA_SECTION(D_L08_00162028) =
#include "data_inc/l08/D_L08_00162028.inc"
    ;

float spark_emitter_default_primary_motion_w_gp DATA_SECTION(D_L08_0016202C) =
#include "data_inc/l08/D_L08_0016202C.inc"
    ;

float spark_emitter_default_secondary_motion_w_gp DATA_SECTION(D_L08_00162030) =
#include "data_inc/l08/D_L08_00162030.inc"
    ;

u32 spark_emitter_default_primary_spread_limit_gp DATA_SECTION(D_L08_00162034) = 0;

u32 spark_emitter_default_secondary_spread_limit_gp[] DATA_SECTION(D_L08_00162038) = {
#include "data_inc/l08/D_L08_00162038.inc"
};

float l08_paratrooper_model_scale_multiplier DATA_SECTION(D_L08_00162210) =
#include "data_inc/l08/D_L08_00162210.inc"
    ;

float paratrooper_knock_gravity[] DATA_SECTION(D_L08_00162214) = {
#include "data_inc/l08/D_L08_00162214.inc"
};

float l08_paratrooper_recovery_knockback_xy_speed DATA_SECTION(D_L08_0016221C) =
#include "data_inc/l08/D_L08_0016221C.inc"
    ;

float l08_paratrooper_death_knockback_z_speed DATA_SECTION(D_L08_00162220) =
#include "data_inc/l08/D_L08_00162220.inc"
    ;

float l08_paratrooper_death_knockback_xy_speed[] DATA_SECTION(D_L08_00162224) = {
#include "data_inc/l08/D_L08_00162224.inc"
};

float paratrooper_move_speed DATA_SECTION(D_L08_00162240) =
#include "data_inc/l08/D_L08_00162240.inc"
    ;

float paratrooper_shove_dist DATA_SECTION(D_L08_00162244) =
#include "data_inc/l08/D_L08_00162244.inc"
    ;

float paratrooper_shove_rate DATA_SECTION(D_L08_00162248) =
#include "data_inc/l08/D_L08_00162248.inc"
    ;

u32 paratrooper_fire_delay DATA_SECTION(D_L08_0016224C) =
#include "data_inc/l08/D_L08_0016224C.inc"
    ;

float paratrooper_shot_drop_step DATA_SECTION(D_L08_00162250) =
#include "data_inc/l08/D_L08_00162250.inc"
    ;

float paratrooper_shot_speed DATA_SECTION(D_L08_00162254) =
#include "data_inc/l08/D_L08_00162254.inc"
    ;

float paratrooper_melee_range DATA_SECTION(D_L08_00162258) =
#include "data_inc/l08/D_L08_00162258.inc"
    ;

u32 paratrooper_max_hops DATA_SECTION(D_L08_0016225C) =
#include "data_inc/l08/D_L08_0016225C.inc"
    ;

u32 paratrooper_hop_height[] DATA_SECTION(D_L08_00162260) = {
#include "data_inc/l08/D_L08_00162260.inc"
};

u32 commando_height_probe_distance_limit_gp[] DATA_SECTION(D_L08_00162268) = {
#include "data_inc/l08/D_L08_00162268.inc"
};

u32 commando_name_string[] DATA_SECTION(D_L08_00162270) = {
#include "data_inc/l08/D_L08_00162270.inc"
};

u32 batalia_deserter_name_text[] DATA_SECTION(D_L08_00162378) = {
#include "data_inc/l08/D_L08_00162378.inc"
};

float batalia_plumber_manipulator_replicated_value[] DATA_SECTION(D_L08_00162390) = {
#include "data_inc/l08/D_L08_00162390.inc"
};

u32 batalia_plumber_name_text[] DATA_SECTION(D_L08_00162398) = {
#include "data_inc/l08/D_L08_00162398.inc"
};

float ground_particle_scatter_minimum_z_scale_gp DATA_SECTION(D_L08_001623D0) =
#include "data_inc/l08/D_L08_001623D0.inc"
    ;

float ground_particle_scatter_reference_height_offset_gp DATA_SECTION(D_L08_001623D4) =
#include "data_inc/l08/D_L08_001623D4.inc"
    ;

float ground_particle_scatter_xy_offset_random_range_gp DATA_SECTION(D_L08_001623D8) =
#include "data_inc/l08/D_L08_001623D8.inc"
    ;

float ground_particle_scatter_count_interpolation_start_override_gp DATA_SECTION(D_L08_001623DC) =
#include "data_inc/l08/D_L08_001623DC.inc"
    ;

float ground_particle_scatter_count_interpolation_end_override_gp DATA_SECTION(D_L08_001623E0) =
#include "data_inc/l08/D_L08_001623E0.inc"
    ;

float ground_particle_scatter_minimum_z_scale_override_gp DATA_SECTION(D_L08_001623E4) =
#include "data_inc/l08/D_L08_001623E4.inc"
    ;

u32 ground_particle_scatter_distant_spawn_argument_gp DATA_SECTION(D_L08_001623E8) =
#include "data_inc/l08/D_L08_001623E8.inc"
    ;

float ground_particle_scatter_ground_height_floor_offset_gp DATA_SECTION(D_L08_001623EC) =
#include "data_inc/l08/D_L08_001623EC.inc"
    ;

u32 ground_particle_scatter_spawn_vector_xy_bias DATA_SECTION(D_L08_001623F0) = 0;

u32 ground_particle_scatter_spawn_vector_y_bias[3] DATA_SECTION(D_L08_001623F4) = {0};

u32 ground_particle_scatter_refresh_countdown DATA_SECTION(D_L08_00162400) = 0;

u32 ground_particle_scatter_base_attempt_count[3] DATA_SECTION(D_L08_00162404) = {0};

float batalia_effect_reference_position_x DATA_SECTION(D_L08_00162410) =
#include "data_inc/l08/D_L08_00162410.inc"
    ;

float batalia_effect_reference_position_y DATA_SECTION(D_L08_00162414) =
#include "data_inc/l08/D_L08_00162414.inc"
    ;

float batalia_effect_reference_position_z DATA_SECTION(D_L08_00162418) =
#include "data_inc/l08/D_L08_00162418.inc"
    ;

float batalia_effect_culling_radius DATA_SECTION(D_L08_0016241C) =
#include "data_inc/l08/D_L08_0016241C.inc"
    ;

char batalia_texture_3a_blend_factor[4] DATA_SECTION(D_L08_00162420) =
#include "data_inc/l08/D_L08_00162420.inc"
    ;

char batalia_texture_3b_pair_one_blend_factor_base[4] DATA_SECTION(D_L08_00162424) =
#include "data_inc/l08/D_L08_00162424.inc"
    ;

u32 batalia_texture_3b_pair_two_blend_factor_base[] DATA_SECTION(D_L08_00162428) = {
#include "data_inc/l08/D_L08_00162428.inc"
};

char batalia_texture_3c_pair_zero_blend_factor[4] DATA_SECTION(D_L08_00162440) =
#include "data_inc/l08/D_L08_00162440.inc"
    ;

u32 batalia_texture_3c_pair_one_blend_factor[] DATA_SECTION(D_L08_00162444) = {
#include "data_inc/l08/D_L08_00162444.inc"
};

char batalia_texture_3d_blend_factor[4] DATA_SECTION(D_L08_00162450) =
#include "data_inc/l08/D_L08_00162450.inc"
    ;

u32 batalia_rgba_tables_initialized DATA_SECTION(D_L08_00162454) = 0;

u32 batalia_offset_batch_vertex_counts[] DATA_SECTION(D_L08_00162458) = {
#include "data_inc/l08/D_L08_00162458.inc"
};

u32 batalia_offset_batch_position_tables[] DATA_SECTION(D_L08_00162460) = {
#include "data_inc/l08/D_L08_00162460.inc"
};

u32 batalia_offset_batch_uv_tables[] DATA_SECTION(D_L08_00162468) = {
#include "data_inc/l08/D_L08_00162468.inc"
};

u32 batalia_offset_batch_colour_tables[] DATA_SECTION(D_L08_00162478) = {
#include "data_inc/l08/D_L08_00162478.inc"
};

u32 batalia_textured_effect_fade_alpha[2] DATA_SECTION(D_L08_00162480) = {0};

u32 batalia_textured_mesh6_scroll_offset DATA_SECTION(D_L08_00162488) = 0;

u32 D_L08_0016248C[3] DATA_SECTION(D_L08_0016248C) = {0};

u32 batalia_textured_mesh2_scroll_offset DATA_SECTION(D_L08_00162498) = 0;

u32 D_L08_0016249C DATA_SECTION(D_L08_0016249C) = 0;

u32 D_L08_001624A0 DATA_SECTION(D_L08_001624A0) = 0;

u32 D_L08_001624A4[] DATA_SECTION(D_L08_001624A4) = {
#include "data_inc/l08/D_L08_001624A4.inc"
};

u32 smoothed_below_reference_ground_fraction_gp DATA_SECTION(D_L08_00162678) = 0;
