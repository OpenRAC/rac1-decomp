/* Level 03 (Kerwan), its data records
   lit: 0x0015F000 to 0x00161F08
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L03_0015F000[] DATA_SECTION(D_L03_0015F000) = {
#include "data_inc/l03/D_L03_0015F000.inc"
};

u32 kerwan_camera_descriptors[] DATA_SECTION(D_L03_0015F050) = {
#include "data_inc/l03/D_L03_0015F050.inc"
};

char D_L03_0015F3C8[] DATA_SECTION(D_L03_0015F3C8) =
#include "data_inc/l03/D_L03_0015F3C8.inc"
    ;

char D_L03_0015F3D0[] DATA_SECTION(D_L03_0015F3D0) =
#include "data_inc/l03/D_L03_0015F3D0.inc"
    ;

char D_L03_0015F3D8[] DATA_SECTION(D_L03_0015F3D8) =
#include "data_inc/l03/D_L03_0015F3D8.inc"
    ;

char D_L03_0015F3E0[] DATA_SECTION(D_L03_0015F3E0) =
#include "data_inc/l03/D_L03_0015F3E0.inc"
    ;

u32 D_L03_0015F3E8[] DATA_SECTION(D_L03_0015F3E8) = {
#include "data_inc/l03/D_L03_0015F3E8.inc"
};

u32 kerwan_zero_vec[5] DATA_SECTION(D_L03_0015F660) = {0};

float kerwan_help_message_selector[] DATA_SECTION(D_L03_0015F674) = {
#include "data_inc/l03/D_L03_0015F674.inc"
};

u32 helga_big_head_cutscene_adjustment[10] DATA_SECTION(D_L03_0015F680) = {0};

u32 kerwan_game_mode[2] DATA_SECTION(D_L03_0015F6A8) = {0};

u32 kerwan_frame_count[26] DATA_SECTION(D_L03_0015F6B0) = {0};

u32 kerwan_hero_fall_state_height[] DATA_SECTION(D_L03_0015F718) = {
#include "data_inc/l03/D_L03_0015F718.inc"
};

float kerwan_hero_double_tap_timer[] DATA_SECTION(D_L03_0015F758) = {
#include "data_inc/l03/D_L03_0015F758.inc"
};

u32 kerwan_usage_event_timer DATA_SECTION(D_L03_0015F768) = 0;

u32 kerwan_usage_event_count[] DATA_SECTION(D_L03_0015F76C) = {
#include "data_inc/l03/D_L03_0015F76C.inc"
};

u32 kerwan_hero_idle_anim_modes DATA_SECTION(D_L03_0015F7B8) =
#include "data_inc/l03/D_L03_0015F7B8.inc"
    ;

u32 l03_hero_run_start_frame[] DATA_SECTION(D_L03_0015F7BC) = {
#include "data_inc/l03/D_L03_0015F7BC.inc"
};

u32 kerwan_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L03_0015F7C8) = {
#include "data_inc/l03/D_L03_0015F7C8.inc"
};

u32 l03_splines DATA_SECTION(D_L03_0015F7EC) = 0;

u32 registered_path_count[] DATA_SECTION(D_L03_0015F7F0) = {
#include "data_inc/l03/D_L03_0015F7F0.inc"
};

u32 mission_collection_recording_filter[] DATA_SECTION(D_L03_0015FD08) = {
#include "data_inc/l03/D_L03_0015FD08.inc"
};

char D_L03_0015FD48[16] DATA_SECTION(D_L03_0015FD48) =
#include "data_inc/l03/D_L03_0015FD48.inc"
    ;

char D_L03_0015FD58[16] DATA_SECTION(D_L03_0015FD58) =
#include "data_inc/l03/D_L03_0015FD58.inc"
    ;

char D_L03_0015FD68[16] DATA_SECTION(D_L03_0015FD68) =
#include "data_inc/l03/D_L03_0015FD68.inc"
    ;

char D_L03_0015FD78[16] DATA_SECTION(D_L03_0015FD78) =
#include "data_inc/l03/D_L03_0015FD78.inc"
    ;

char D_L03_0015FD88[16] DATA_SECTION(D_L03_0015FD88) =
#include "data_inc/l03/D_L03_0015FD88.inc"
    ;

char D_L03_0015FD98[16] DATA_SECTION(D_L03_0015FD98) =
#include "data_inc/l03/D_L03_0015FD98.inc"
    ;

char D_L03_0015FDA8[16] DATA_SECTION(D_L03_0015FDA8) =
#include "data_inc/l03/D_L03_0015FDA8.inc"
    ;

char D_L03_0015FDB8[16] DATA_SECTION(D_L03_0015FDB8) =
#include "data_inc/l03/D_L03_0015FDB8.inc"
    ;

char D_L03_0015FDC8[16] DATA_SECTION(D_L03_0015FDC8) =
#include "data_inc/l03/D_L03_0015FDC8.inc"
    ;

char D_L03_0015FDD8[16] DATA_SECTION(D_L03_0015FDD8) =
#include "data_inc/l03/D_L03_0015FDD8.inc"
    ;

char D_L03_0015FDE8[16] DATA_SECTION(D_L03_0015FDE8) =
#include "data_inc/l03/D_L03_0015FDE8.inc"
    ;

char D_L03_0015FDF8[16] DATA_SECTION(D_L03_0015FDF8) =
#include "data_inc/l03/D_L03_0015FDF8.inc"
    ;

char D_L03_0015FE08[16] DATA_SECTION(D_L03_0015FE08) =
#include "data_inc/l03/D_L03_0015FE08.inc"
    ;

char D_L03_0015FE18[16] DATA_SECTION(D_L03_0015FE18) =
#include "data_inc/l03/D_L03_0015FE18.inc"
    ;

char D_L03_0015FE28[16] DATA_SECTION(D_L03_0015FE28) =
#include "data_inc/l03/D_L03_0015FE28.inc"
    ;

char D_L03_0015FE38[16] DATA_SECTION(D_L03_0015FE38) =
#include "data_inc/l03/D_L03_0015FE38.inc"
    ;

char D_L03_0015FE48[16] DATA_SECTION(D_L03_0015FE48) =
#include "data_inc/l03/D_L03_0015FE48.inc"
    ;

char D_L03_0015FE58[16] DATA_SECTION(D_L03_0015FE58) =
#include "data_inc/l03/D_L03_0015FE58.inc"
    ;

char D_L03_0015FE68[20] DATA_SECTION(D_L03_0015FE68) =
#include "data_inc/l03/D_L03_0015FE68.inc"
    ;

u32 kerwan_train_in_motion[] DATA_SECTION(D_L03_0015FE7C) = {
#include "data_inc/l03/D_L03_0015FE7C.inc"
};

char D_L03_0015FED0[] DATA_SECTION(D_L03_0015FED0) =
#include "data_inc/l03/D_L03_0015FED0.inc"
    ;

char D_L03_0015FED8[16] DATA_SECTION(D_L03_0015FED8) =
#include "data_inc/l03/D_L03_0015FED8.inc"
    ;

char D_L03_0015FEE8[16] DATA_SECTION(D_L03_0015FEE8) =
#include "data_inc/l03/D_L03_0015FEE8.inc"
    ;

char D_L03_0015FEF8[16] DATA_SECTION(D_L03_0015FEF8) =
#include "data_inc/l03/D_L03_0015FEF8.inc"
    ;

char D_L03_0015FF08[16] DATA_SECTION(D_L03_0015FF08) =
#include "data_inc/l03/D_L03_0015FF08.inc"
    ;

char D_L03_0015FF18[16] DATA_SECTION(D_L03_0015FF18) =
#include "data_inc/l03/D_L03_0015FF18.inc"
    ;

char D_L03_0015FF28[16] DATA_SECTION(D_L03_0015FF28) =
#include "data_inc/l03/D_L03_0015FF28.inc"
    ;

char D_L03_0015FF38[16] DATA_SECTION(D_L03_0015FF38) =
#include "data_inc/l03/D_L03_0015FF38.inc"
    ;

char D_L03_0015FF48[16] DATA_SECTION(D_L03_0015FF48) =
#include "data_inc/l03/D_L03_0015FF48.inc"
    ;

char D_L03_0015FF58[16] DATA_SECTION(D_L03_0015FF58) =
#include "data_inc/l03/D_L03_0015FF58.inc"
    ;

char D_L03_0015FF68[16] DATA_SECTION(D_L03_0015FF68) =
#include "data_inc/l03/D_L03_0015FF68.inc"
    ;

char D_L03_0015FF78[16] DATA_SECTION(D_L03_0015FF78) =
#include "data_inc/l03/D_L03_0015FF78.inc"
    ;

char D_L03_0015FF88[16] DATA_SECTION(D_L03_0015FF88) =
#include "data_inc/l03/D_L03_0015FF88.inc"
    ;

u32 D_L03_0015FF98[] DATA_SECTION(D_L03_0015FF98) = {
#include "data_inc/l03/D_L03_0015FF98.inc"
};

u8 D_L03_00160000[] DATA_SECTION(D_L03_00160000) = {
#include "data_inc/l03/D_L03_00160000.inc"
};

u8 D_L03_00160005[] DATA_SECTION(D_L03_00160005) = {
#include "data_inc/l03/D_L03_00160005.inc"
};

u16 D_L03_00160012[] DATA_SECTION(D_L03_00160012) = {
#include "data_inc/l03/D_L03_00160012.inc"
};

u16 D_L03_00160016 DATA_SECTION(D_L03_00160016) =
#include "data_inc/l03/D_L03_00160016.inc"
    ;

u8 D_L03_00160018[] DATA_SECTION(D_L03_00160018) = {
#include "data_inc/l03/D_L03_00160018.inc"
};

char D_L03_00160031[15] DATA_SECTION(D_L03_00160031) =
#include "data_inc/l03/D_L03_00160031.inc"
    ;

u32 D_L03_00160040[6] DATA_SECTION(D_L03_00160040) = {0};

u32 kerwan_mobys[3] DATA_SECTION(D_L03_00160058) = {0};

u32 kerwan_moby_list[] DATA_SECTION(D_L03_00160064) = {
#include "data_inc/l03/D_L03_00160064.inc"
};

u32 l03_cuboids[] DATA_SECTION(D_L03_0016016C) = {
#include "data_inc/l03/D_L03_0016016C.inc"
};

char D_L03_001601B8[8] DATA_SECTION(D_L03_001601B8) =
#include "data_inc/l03/D_L03_001601B8.inc"
    ;

u32 D_L03_001601C0[] DATA_SECTION(D_L03_001601C0) = {
#include "data_inc/l03/D_L03_001601C0.inc"
};

u32 D_L03_00160328[2] DATA_SECTION(D_L03_00160328) = {0};

u32 D_L03_00160330[4] DATA_SECTION(D_L03_00160330) = {0};

u32 D_L03_00160340[] DATA_SECTION(D_L03_00160340) = {
#include "data_inc/l03/D_L03_00160340.inc"
};

u32 D_L03_0016048C[] DATA_SECTION(D_L03_0016048C) = {
#include "data_inc/l03/D_L03_0016048C.inc"
};

char D_L03_00160710[16] DATA_SECTION(D_L03_00160710) =
#include "data_inc/l03/D_L03_00160710.inc"
    ;

char D_L03_00160720[16] DATA_SECTION(D_L03_00160720) =
#include "data_inc/l03/D_L03_00160720.inc"
    ;

char D_L03_00160730[16] DATA_SECTION(D_L03_00160730) =
#include "data_inc/l03/D_L03_00160730.inc"
    ;

char D_L03_00160740[16] DATA_SECTION(D_L03_00160740) =
#include "data_inc/l03/D_L03_00160740.inc"
    ;

char D_L03_00160750[] DATA_SECTION(D_L03_00160750) =
#include "data_inc/l03/D_L03_00160750.inc"
    ;

char D_L03_00160760[16] DATA_SECTION(D_L03_00160760) =
#include "data_inc/l03/D_L03_00160760.inc"
    ;

char D_L03_00160770[16] DATA_SECTION(D_L03_00160770) =
#include "data_inc/l03/D_L03_00160770.inc"
    ;

char D_L03_00160780[16] DATA_SECTION(D_L03_00160780) =
#include "data_inc/l03/D_L03_00160780.inc"
    ;

char D_L03_00160790[16] DATA_SECTION(D_L03_00160790) =
#include "data_inc/l03/D_L03_00160790.inc"
    ;

u32 D_L03_001607A0[] DATA_SECTION(D_L03_001607A0) = {
#include "data_inc/l03/D_L03_001607A0.inc"
};

u32 kerwan_red_ship_update_slot[] DATA_SECTION(D_L03_001607F0) = {
#include "data_inc/l03/D_L03_001607F0.inc"
};

char D_L03_00160C88[8] DATA_SECTION(D_L03_00160C88) =
#include "data_inc/l03/D_L03_00160C88.inc"
    ;

u32 D_L03_00160C90[] DATA_SECTION(D_L03_00160C90) = {
#include "data_inc/l03/D_L03_00160C90.inc"
};

char D_L03_00160CA0[8] DATA_SECTION(D_L03_00160CA0) =
#include "data_inc/l03/D_L03_00160CA0.inc"
    ;

char D_L03_00160CA8[8] DATA_SECTION(D_L03_00160CA8) =
#include "data_inc/l03/D_L03_00160CA8.inc"
    ;

char D_L03_00160CB0[] DATA_SECTION(D_L03_00160CB0) =
#include "data_inc/l03/D_L03_00160CB0.inc"
    ;

u32 D_L03_00160CB8[] DATA_SECTION(D_L03_00160CB8) = {
#include "data_inc/l03/D_L03_00160CB8.inc"
};

char D_L03_00160CD0[8] DATA_SECTION(D_L03_00160CD0) =
#include "data_inc/l03/D_L03_00160CD0.inc"
    ;

char D_L03_00160CD8[8] DATA_SECTION(D_L03_00160CD8) =
#include "data_inc/l03/D_L03_00160CD8.inc"
    ;

char D_L03_00160CE0[8] DATA_SECTION(D_L03_00160CE0) =
#include "data_inc/l03/D_L03_00160CE0.inc"
    ;

char D_L03_00160CE8[8] DATA_SECTION(D_L03_00160CE8) =
#include "data_inc/l03/D_L03_00160CE8.inc"
    ;

char D_L03_00160CF0[8] DATA_SECTION(D_L03_00160CF0) =
#include "data_inc/l03/D_L03_00160CF0.inc"
    ;

char D_L03_00160CF8[8] DATA_SECTION(D_L03_00160CF8) =
#include "data_inc/l03/D_L03_00160CF8.inc"
    ;

char D_L03_00160D00[] DATA_SECTION(D_L03_00160D00) =
#include "data_inc/l03/D_L03_00160D00.inc"
    ;

u32 D_L03_00160D08[] DATA_SECTION(D_L03_00160D08) = {
#include "data_inc/l03/D_L03_00160D08.inc"
};

u32 D_L03_00160D20[] DATA_SECTION(D_L03_00160D20) = {
#include "data_inc/l03/D_L03_00160D20.inc"
};

char D_L03_00160D30[8] DATA_SECTION(D_L03_00160D30) =
#include "data_inc/l03/D_L03_00160D30.inc"
    ;

u32 D_L03_00160D38[] DATA_SECTION(D_L03_00160D38) = {
#include "data_inc/l03/D_L03_00160D38.inc"
};

char D_L03_00160D50[8] DATA_SECTION(D_L03_00160D50) =
#include "data_inc/l03/D_L03_00160D50.inc"
    ;

u32 D_L03_00160D58[] DATA_SECTION(D_L03_00160D58) = {
#include "data_inc/l03/D_L03_00160D58.inc"
};

u32 D_L03_00160D68[] DATA_SECTION(D_L03_00160D68) = {
#include "data_inc/l03/D_L03_00160D68.inc"
};

char D_L03_00160D78[8] DATA_SECTION(D_L03_00160D78) =
#include "data_inc/l03/D_L03_00160D78.inc"
    ;

u32 D_L03_00160D80[] DATA_SECTION(D_L03_00160D80) = {
#include "data_inc/l03/D_L03_00160D80.inc"
};

u32 D_L03_00160D98[2] DATA_SECTION(D_L03_00160D98) = {0};

char D_L03_00160DA0[8] DATA_SECTION(D_L03_00160DA0) =
#include "data_inc/l03/D_L03_00160DA0.inc"
    ;

u32 D_L03_00160DA8[] DATA_SECTION(D_L03_00160DA8) = {
#include "data_inc/l03/D_L03_00160DA8.inc"
};

char D_L03_00160DC0[16] DATA_SECTION(D_L03_00160DC0) =
#include "data_inc/l03/D_L03_00160DC0.inc"
    ;

char D_L03_00160DD0[16] DATA_SECTION(D_L03_00160DD0) =
#include "data_inc/l03/D_L03_00160DD0.inc"
    ;

char D_L03_00160DE0[16] DATA_SECTION(D_L03_00160DE0) =
#include "data_inc/l03/D_L03_00160DE0.inc"
    ;

char D_L03_00160DF0[16] DATA_SECTION(D_L03_00160DF0) =
#include "data_inc/l03/D_L03_00160DF0.inc"
    ;

char D_L03_00160E00[16] DATA_SECTION(D_L03_00160E00) =
#include "data_inc/l03/D_L03_00160E00.inc"
    ;

char D_L03_00160E10[16] DATA_SECTION(D_L03_00160E10) =
#include "data_inc/l03/D_L03_00160E10.inc"
    ;

char D_L03_00160E20[16] DATA_SECTION(D_L03_00160E20) =
#include "data_inc/l03/D_L03_00160E20.inc"
    ;

char D_L03_00160E30[16] DATA_SECTION(D_L03_00160E30) =
#include "data_inc/l03/D_L03_00160E30.inc"
    ;

char D_L03_00160E40[16] DATA_SECTION(D_L03_00160E40) =
#include "data_inc/l03/D_L03_00160E40.inc"
    ;

char D_L03_00160E50[16] DATA_SECTION(D_L03_00160E50) =
#include "data_inc/l03/D_L03_00160E50.inc"
    ;

char D_L03_00160E60[16] DATA_SECTION(D_L03_00160E60) =
#include "data_inc/l03/D_L03_00160E60.inc"
    ;

char D_L03_00160E70[16] DATA_SECTION(D_L03_00160E70) =
#include "data_inc/l03/D_L03_00160E70.inc"
    ;

char D_L03_00160E80[16] DATA_SECTION(D_L03_00160E80) =
#include "data_inc/l03/D_L03_00160E80.inc"
    ;

char D_L03_00160E90[16] DATA_SECTION(D_L03_00160E90) =
#include "data_inc/l03/D_L03_00160E90.inc"
    ;

char D_L03_00160EA0[16] DATA_SECTION(D_L03_00160EA0) =
#include "data_inc/l03/D_L03_00160EA0.inc"
    ;

char D_L03_00160EB0[16] DATA_SECTION(D_L03_00160EB0) =
#include "data_inc/l03/D_L03_00160EB0.inc"
    ;

char D_L03_00160EC0[8] DATA_SECTION(D_L03_00160EC0) =
#include "data_inc/l03/D_L03_00160EC0.inc"
    ;

char D_L03_00160EC8[] DATA_SECTION(D_L03_00160EC8) =
#include "data_inc/l03/D_L03_00160EC8.inc"
    ;

char D_L03_00160ED8[] DATA_SECTION(D_L03_00160ED8) =
#include "data_inc/l03/D_L03_00160ED8.inc"
    ;

char D_L03_00160EE0[16] DATA_SECTION(D_L03_00160EE0) =
#include "data_inc/l03/D_L03_00160EE0.inc"
    ;

char D_L03_00160EF0[8] DATA_SECTION(D_L03_00160EF0) =
#include "data_inc/l03/D_L03_00160EF0.inc"
    ;

char D_L03_00160EF8[8] DATA_SECTION(D_L03_00160EF8) =
#include "data_inc/l03/D_L03_00160EF8.inc"
    ;

char D_L03_00160F00[8] DATA_SECTION(D_L03_00160F00) =
#include "data_inc/l03/D_L03_00160F00.inc"
    ;

u32 D_L03_00160F08[] DATA_SECTION(D_L03_00160F08) = {
#include "data_inc/l03/D_L03_00160F08.inc"
};

char D_L03_00160F20[8] DATA_SECTION(D_L03_00160F20) =
#include "data_inc/l03/D_L03_00160F20.inc"
    ;

u32 D_L03_00160F28[] DATA_SECTION(D_L03_00160F28) = {
#include "data_inc/l03/D_L03_00160F28.inc"
};

u32 kerwan_water_patches[2] DATA_SECTION(D_L03_00161350) = {0};

u32 kerwan_water_patch_count[] DATA_SECTION(D_L03_00161358) = {
#include "data_inc/l03/D_L03_00161358.inc"
};

u32 metropolis_train_carriage_spacing[] DATA_SECTION(D_L03_001613F0) = {
#include "data_inc/l03/D_L03_001613F0.inc"
};

u32 kerwan_moby573_spawn_d0_record[] DATA_SECTION(D_L03_00161950) = {
#include "data_inc/l03/D_L03_00161950.inc"
};

float kerwan_hit_knock_height DATA_SECTION(D_L03_00161960) =
#include "data_inc/l03/D_L03_00161960.inc"
    ;

float kerwan_path_enemy_knockback_horizontal_distance DATA_SECTION(D_L03_00161964) =
#include "data_inc/l03/D_L03_00161964.inc"
    ;

float kerwan_path_enemy_knockback_horizontal_deceleration[] DATA_SECTION(D_L03_00161968) = {
#include "data_inc/l03/D_L03_00161968.inc"
};

u32 kerwan_path_enemy_spawn_counter DATA_SECTION(D_L03_00161974) = 0;

float kerwan_mine_layer_kill_knock_speed DATA_SECTION(D_L03_00161978) =
#include "data_inc/l03/D_L03_00161978.inc"
    ;

float kerwan_mine_layer_hit_knock_speed DATA_SECTION(D_L03_0016197C) =
#include "data_inc/l03/D_L03_0016197C.inc"
    ;

float mine_layer_nonlethal_knockback_horizontal_speed_scale_gp DATA_SECTION(D_L03_00161980) =
#include "data_inc/l03/D_L03_00161980.inc"
    ;

float mine_layer_nonlethal_knockback_vertical_launch_input_gp DATA_SECTION(D_L03_00161984) =
#include "data_inc/l03/D_L03_00161984.inc"
    ;

float mine_layer_lethal_knockback_horizontal_speed_scale_gp DATA_SECTION(D_L03_00161988) =
#include "data_inc/l03/D_L03_00161988.inc"
    ;

float mine_layer_lethal_knockback_vertical_launch_input_gp DATA_SECTION(D_L03_0016198C) =
#include "data_inc/l03/D_L03_0016198C.inc"
    ;

float kerwan_mine_layer_mine_forward_speed DATA_SECTION(D_L03_00161990) =
#include "data_inc/l03/D_L03_00161990.inc"
    ;

float kerwan_mine_layer_mine_up_speed DATA_SECTION(D_L03_00161994) =
#include "data_inc/l03/D_L03_00161994.inc"
    ;

u32 kerwan_mine_layer_fire_ticks DATA_SECTION(D_L03_00161998) =
#include "data_inc/l03/D_L03_00161998.inc"
    ;

float kerwan_mine_layer_patrol_anim_speed DATA_SECTION(D_L03_0016199C) =
#include "data_inc/l03/D_L03_0016199C.inc"
    ;

u32 kerwan_mine_layer_scale_factor[] DATA_SECTION(D_L03_001619A0) = {
#include "data_inc/l03/D_L03_001619A0.inc"
};

float blarg_helicopter_bob_period DATA_SECTION(D_L03_00161A14) =
#include "data_inc/l03/D_L03_00161A14.inc"
    ;

float blarg_helicopter_bob_amplitude DATA_SECTION(D_L03_00161A18) =
#include "data_inc/l03/D_L03_00161A18.inc"
    ;

u32 blarg_helicopter_path_min_speed_gp[] DATA_SECTION(D_L03_00161A1C) = {
#include "data_inc/l03/D_L03_00161A1C.inc"
};

float taxi_bobbing_amplitude DATA_SECTION(D_L03_00161B70) =
#include "data_inc/l03/D_L03_00161B70.inc"
    ;

float taxi_bobbing_phase_rate_degrees DATA_SECTION(D_L03_00161B74) =
#include "data_inc/l03/D_L03_00161B74.inc"
    ;

float taxi_rocking_amplitude DATA_SECTION(D_L03_00161B78) =
#include "data_inc/l03/D_L03_00161B78.inc"
    ;

float taxi_rocking_first_phase_rate_degrees DATA_SECTION(D_L03_00161B7C) =
#include "data_inc/l03/D_L03_00161B7C.inc"
    ;

float taxi_rocking_second_phase_rate_degrees DATA_SECTION(D_L03_00161B80) =
#include "data_inc/l03/D_L03_00161B80.inc"
    ;

u32 kerwan_rail_taxi_debug_draw_path DATA_SECTION(D_L03_00161B84) = 0;

float kerwan_rail_taxi_max_speed DATA_SECTION(D_L03_00161B88) =
#include "data_inc/l03/D_L03_00161B88.inc"
    ;

float kerwan_rail_taxi_speed_accel DATA_SECTION(D_L03_00161B8C) =
#include "data_inc/l03/D_L03_00161B8C.inc"
    ;

float kerwan_rail_taxi_pitch_accel_deg DATA_SECTION(D_L03_00161B90) =
#include "data_inc/l03/D_L03_00161B90.inc"
    ;

float kerwan_rail_taxi_yaw_accel_deg DATA_SECTION(D_L03_00161B94) =
#include "data_inc/l03/D_L03_00161B94.inc"
    ;

float kerwan_rail_taxi_roll_accel_deg DATA_SECTION(D_L03_00161B98) =
#include "data_inc/l03/D_L03_00161B98.inc"
    ;

float kerwan_rail_taxi_turn_roll_factor[] DATA_SECTION(D_L03_00161B9C) = {
#include "data_inc/l03/D_L03_00161B9C.inc"
};

float kerwan_rocket_trail_z_scale[] DATA_SECTION(D_L03_00161BA8) = {
#include "data_inc/l03/D_L03_00161BA8.inc"
};

u32 homing_spark_turn_rate_degrees_gp[] DATA_SECTION(D_L03_00161BB0) = {
#include "data_inc/l03/D_L03_00161BB0.inc"
};

float kerwan_big_head_scale DATA_SECTION(D_L03_00161C34) =
#include "data_inc/l03/D_L03_00161C34.inc"
    ;

char helga_dialogue_script[8] DATA_SECTION(D_L03_00161C38) =
#include "data_inc/l03/D_L03_00161C38.inc"
    ;

u32 path_mover_distance_step DATA_SECTION(D_L03_00161C40) = 0;

float shared_manipulator_attachment_scale[] DATA_SECTION(D_L03_00161C44) = {
#include "data_inc/l03/D_L03_00161C44.inc"
};

float kerwan_moby_bob_height DATA_SECTION(D_L03_00161C58) =
#include "data_inc/l03/D_L03_00161C58.inc"
    ;

float kerwan_moby_bob_rate_deg DATA_SECTION(D_L03_00161C5C) =
#include "data_inc/l03/D_L03_00161C5C.inc"
    ;

float kerwan_moby_sway_amplitude DATA_SECTION(D_L03_00161C60) =
#include "data_inc/l03/D_L03_00161C60.inc"
    ;

float kerwan_moby_sway_rate_a_deg DATA_SECTION(D_L03_00161C64) =
#include "data_inc/l03/D_L03_00161C64.inc"
    ;

u32 kerwan_moby_sway_rate_b_deg[] DATA_SECTION(D_L03_00161C68) = {
#include "data_inc/l03/D_L03_00161C68.inc"
};

float camera_target_height_stiffness DATA_SECTION(D_L03_00161EF0) =
#include "data_inc/l03/D_L03_00161EF0.inc"
    ;

float camera_target_height_damping[] DATA_SECTION(D_L03_00161EF4) = {
#include "data_inc/l03/D_L03_00161EF4.inc"
};
