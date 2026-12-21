/* Level 13 (Gemlik Base), its data records
   lit: 0x0015F000 to 0x00162158
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L13_0015F000[] DATA_SECTION(D_L13_0015F000) = {
#include "data_inc/l13/D_L13_0015F000.inc"
};

u32 l13_camera_defs[] DATA_SECTION(D_L13_0015F050) = {
#include "data_inc/l13/D_L13_0015F050.inc"
};

char D_L13_0015F3C8[] DATA_SECTION(D_L13_0015F3C8) =
#include "data_inc/l13/D_L13_0015F3C8.inc"
    ;

char D_L13_0015F3D0[] DATA_SECTION(D_L13_0015F3D0) =
#include "data_inc/l13/D_L13_0015F3D0.inc"
    ;

char D_L13_0015F3D8[] DATA_SECTION(D_L13_0015F3D8) =
#include "data_inc/l13/D_L13_0015F3D8.inc"
    ;

char D_L13_0015F3E0[] DATA_SECTION(D_L13_0015F3E0) =
#include "data_inc/l13/D_L13_0015F3E0.inc"
    ;

u32 D_L13_0015F3E8[] DATA_SECTION(D_L13_0015F3E8) = {
#include "data_inc/l13/D_L13_0015F3E8.inc"
};

u32 gemlik_fade_level[2] DATA_SECTION(D_L13_0015F4FC) = {0};

u32 gemlik_scripted_camera_active[7] DATA_SECTION(D_L13_0015F504) = {0};

u32 l13_texture_palette_data_base[] DATA_SECTION(D_L13_0015F520) = {
#include "data_inc/l13/D_L13_0015F520.inc"
};

float gemlik_zero_vec[] DATA_SECTION(D_L13_0015F660) = {
#include "data_inc/l13/D_L13_0015F660.inc"
};

u32 gemlik_game_mode[2] DATA_SECTION(D_L13_0015F6A8) = {0};

u32 gemlik_frame_count DATA_SECTION(D_L13_0015F6B0) = 0;

u32 optional_glow_suppression_level DATA_SECTION(D_L13_0015F6B4) = 0;

u32 blarg_space_fighter_fire_suppression_level[12] DATA_SECTION(D_L13_0015F6B8) = {0};

u32 gemlik_play_mode[] DATA_SECTION(D_L13_0015F6E8) = {
#include "data_inc/l13/D_L13_0015F6E8.inc"
};

u32 gemlik_mission_group_state[] DATA_SECTION(D_L13_0015FD08) = {
#include "data_inc/l13/D_L13_0015FD08.inc"
};

char D_L13_0015FD48[16] DATA_SECTION(D_L13_0015FD48) =
#include "data_inc/l13/D_L13_0015FD48.inc"
    ;

char D_L13_0015FD58[16] DATA_SECTION(D_L13_0015FD58) =
#include "data_inc/l13/D_L13_0015FD58.inc"
    ;

char D_L13_0015FD68[16] DATA_SECTION(D_L13_0015FD68) =
#include "data_inc/l13/D_L13_0015FD68.inc"
    ;

char D_L13_0015FD78[16] DATA_SECTION(D_L13_0015FD78) =
#include "data_inc/l13/D_L13_0015FD78.inc"
    ;

char D_L13_0015FD88[16] DATA_SECTION(D_L13_0015FD88) =
#include "data_inc/l13/D_L13_0015FD88.inc"
    ;

char D_L13_0015FD98[16] DATA_SECTION(D_L13_0015FD98) =
#include "data_inc/l13/D_L13_0015FD98.inc"
    ;

char D_L13_0015FDA8[16] DATA_SECTION(D_L13_0015FDA8) =
#include "data_inc/l13/D_L13_0015FDA8.inc"
    ;

char D_L13_0015FDB8[16] DATA_SECTION(D_L13_0015FDB8) =
#include "data_inc/l13/D_L13_0015FDB8.inc"
    ;

char D_L13_0015FDC8[16] DATA_SECTION(D_L13_0015FDC8) =
#include "data_inc/l13/D_L13_0015FDC8.inc"
    ;

char D_L13_0015FDD8[16] DATA_SECTION(D_L13_0015FDD8) =
#include "data_inc/l13/D_L13_0015FDD8.inc"
    ;

char D_L13_0015FDE8[16] DATA_SECTION(D_L13_0015FDE8) =
#include "data_inc/l13/D_L13_0015FDE8.inc"
    ;

char D_L13_0015FDF8[16] DATA_SECTION(D_L13_0015FDF8) =
#include "data_inc/l13/D_L13_0015FDF8.inc"
    ;

char D_L13_0015FE08[16] DATA_SECTION(D_L13_0015FE08) =
#include "data_inc/l13/D_L13_0015FE08.inc"
    ;

char D_L13_0015FE18[16] DATA_SECTION(D_L13_0015FE18) =
#include "data_inc/l13/D_L13_0015FE18.inc"
    ;

char D_L13_0015FE28[16] DATA_SECTION(D_L13_0015FE28) =
#include "data_inc/l13/D_L13_0015FE28.inc"
    ;

char D_L13_0015FE38[16] DATA_SECTION(D_L13_0015FE38) =
#include "data_inc/l13/D_L13_0015FE38.inc"
    ;

char D_L13_0015FE48[16] DATA_SECTION(D_L13_0015FE48) =
#include "data_inc/l13/D_L13_0015FE48.inc"
    ;

char D_L13_0015FE58[16] DATA_SECTION(D_L13_0015FE58) =
#include "data_inc/l13/D_L13_0015FE58.inc"
    ;

u32 D_L13_0015FE68[] DATA_SECTION(D_L13_0015FE68) = {
#include "data_inc/l13/D_L13_0015FE68.inc"
};

char D_L13_0015FED0[] DATA_SECTION(D_L13_0015FED0) =
#include "data_inc/l13/D_L13_0015FED0.inc"
    ;

char D_L13_0015FED8[16] DATA_SECTION(D_L13_0015FED8) =
#include "data_inc/l13/D_L13_0015FED8.inc"
    ;

char D_L13_0015FEE8[16] DATA_SECTION(D_L13_0015FEE8) =
#include "data_inc/l13/D_L13_0015FEE8.inc"
    ;

char D_L13_0015FEF8[16] DATA_SECTION(D_L13_0015FEF8) =
#include "data_inc/l13/D_L13_0015FEF8.inc"
    ;

char D_L13_0015FF08[16] DATA_SECTION(D_L13_0015FF08) =
#include "data_inc/l13/D_L13_0015FF08.inc"
    ;

char D_L13_0015FF18[16] DATA_SECTION(D_L13_0015FF18) =
#include "data_inc/l13/D_L13_0015FF18.inc"
    ;

char D_L13_0015FF28[16] DATA_SECTION(D_L13_0015FF28) =
#include "data_inc/l13/D_L13_0015FF28.inc"
    ;

char D_L13_0015FF38[16] DATA_SECTION(D_L13_0015FF38) =
#include "data_inc/l13/D_L13_0015FF38.inc"
    ;

char D_L13_0015FF48[16] DATA_SECTION(D_L13_0015FF48) =
#include "data_inc/l13/D_L13_0015FF48.inc"
    ;

char D_L13_0015FF58[16] DATA_SECTION(D_L13_0015FF58) =
#include "data_inc/l13/D_L13_0015FF58.inc"
    ;

char D_L13_0015FF68[16] DATA_SECTION(D_L13_0015FF68) =
#include "data_inc/l13/D_L13_0015FF68.inc"
    ;

char D_L13_0015FF78[16] DATA_SECTION(D_L13_0015FF78) =
#include "data_inc/l13/D_L13_0015FF78.inc"
    ;

char D_L13_0015FF88[16] DATA_SECTION(D_L13_0015FF88) =
#include "data_inc/l13/D_L13_0015FF88.inc"
    ;

u32 D_L13_0015FF98[] DATA_SECTION(D_L13_0015FF98) = {
#include "data_inc/l13/D_L13_0015FF98.inc"
};

u8 D_L13_00160000[] DATA_SECTION(D_L13_00160000) = {
#include "data_inc/l13/D_L13_00160000.inc"
};

u8 D_L13_00160005[] DATA_SECTION(D_L13_00160005) = {
#include "data_inc/l13/D_L13_00160005.inc"
};

u16 D_L13_00160012[] DATA_SECTION(D_L13_00160012) = {
#include "data_inc/l13/D_L13_00160012.inc"
};

u16 D_L13_00160016 DATA_SECTION(D_L13_00160016) =
#include "data_inc/l13/D_L13_00160016.inc"
    ;

u8 D_L13_00160018[] DATA_SECTION(D_L13_00160018) = {
#include "data_inc/l13/D_L13_00160018.inc"
};

char D_L13_00160031[15] DATA_SECTION(D_L13_00160031) =
#include "data_inc/l13/D_L13_00160031.inc"
    ;

u32 D_L13_00160040[6] DATA_SECTION(D_L13_00160040) = {0};

u32 moby_base[2] DATA_SECTION(D_L13_00160058) = {0};

u32 l13_moby_scan_inclusive_end DATA_SECTION(D_L13_00160060) = 0;

u32 level13_moby_list_head[] DATA_SECTION(D_L13_00160064) = {
#include "data_inc/l13/D_L13_00160064.inc"
};

u32 gemlik_scene_points[] DATA_SECTION(D_L13_0016016C) = {
#include "data_inc/l13/D_L13_0016016C.inc"
};

char D_L13_001601B8[8] DATA_SECTION(D_L13_001601B8) =
#include "data_inc/l13/D_L13_001601B8.inc"
    ;

u32 D_L13_001601C0[] DATA_SECTION(D_L13_001601C0) = {
#include "data_inc/l13/D_L13_001601C0.inc"
};

u32 D_L13_00160328[2] DATA_SECTION(D_L13_00160328) = {0};

u32 D_L13_00160330[4] DATA_SECTION(D_L13_00160330) = {0};

u32 D_L13_00160340[] DATA_SECTION(D_L13_00160340) = {
#include "data_inc/l13/D_L13_00160340.inc"
};

u32 D_L13_0016048C[] DATA_SECTION(D_L13_0016048C) = {
#include "data_inc/l13/D_L13_0016048C.inc"
};

float starfighter_light_offset[] DATA_SECTION(D_L13_001606E0) = {
#include "data_inc/l13/D_L13_001606E0.inc"
};

float gemlik_reference_axis[] DATA_SECTION(D_L13_00160700) = {
#include "data_inc/l13/D_L13_00160700.inc"
};

char D_L13_00160710[16] DATA_SECTION(D_L13_00160710) =
#include "data_inc/l13/D_L13_00160710.inc"
    ;

char D_L13_00160720[16] DATA_SECTION(D_L13_00160720) =
#include "data_inc/l13/D_L13_00160720.inc"
    ;

char D_L13_00160730[16] DATA_SECTION(D_L13_00160730) =
#include "data_inc/l13/D_L13_00160730.inc"
    ;

char D_L13_00160740[16] DATA_SECTION(D_L13_00160740) =
#include "data_inc/l13/D_L13_00160740.inc"
    ;

char D_L13_00160750[] DATA_SECTION(D_L13_00160750) =
#include "data_inc/l13/D_L13_00160750.inc"
    ;

char D_L13_00160760[16] DATA_SECTION(D_L13_00160760) =
#include "data_inc/l13/D_L13_00160760.inc"
    ;

char D_L13_00160770[16] DATA_SECTION(D_L13_00160770) =
#include "data_inc/l13/D_L13_00160770.inc"
    ;

char D_L13_00160780[16] DATA_SECTION(D_L13_00160780) =
#include "data_inc/l13/D_L13_00160780.inc"
    ;

char D_L13_00160790[16] DATA_SECTION(D_L13_00160790) =
#include "data_inc/l13/D_L13_00160790.inc"
    ;

u32 D_L13_001607A0[] DATA_SECTION(D_L13_001607A0) = {
#include "data_inc/l13/D_L13_001607A0.inc"
};

u32 l13_shape_2d_prim_tag[] DATA_SECTION(D_L13_00160960) = {
#include "data_inc/l13/D_L13_00160960.inc"
};

u32 l13_shape_2d_points_tag[] DATA_SECTION(D_L13_00160970) = {
#include "data_inc/l13/D_L13_00160970.inc"
};

char D_L13_00160C88[8] DATA_SECTION(D_L13_00160C88) =
#include "data_inc/l13/D_L13_00160C88.inc"
    ;

u32 D_L13_00160C90[] DATA_SECTION(D_L13_00160C90) = {
#include "data_inc/l13/D_L13_00160C90.inc"
};

char D_L13_00160CA0[8] DATA_SECTION(D_L13_00160CA0) =
#include "data_inc/l13/D_L13_00160CA0.inc"
    ;

char D_L13_00160CA8[8] DATA_SECTION(D_L13_00160CA8) =
#include "data_inc/l13/D_L13_00160CA8.inc"
    ;

char D_L13_00160CB0[] DATA_SECTION(D_L13_00160CB0) =
#include "data_inc/l13/D_L13_00160CB0.inc"
    ;

u32 D_L13_00160CB8[] DATA_SECTION(D_L13_00160CB8) = {
#include "data_inc/l13/D_L13_00160CB8.inc"
};

char D_L13_00160CD0[8] DATA_SECTION(D_L13_00160CD0) =
#include "data_inc/l13/D_L13_00160CD0.inc"
    ;

char D_L13_00160CD8[8] DATA_SECTION(D_L13_00160CD8) =
#include "data_inc/l13/D_L13_00160CD8.inc"
    ;

char D_L13_00160CE0[8] DATA_SECTION(D_L13_00160CE0) =
#include "data_inc/l13/D_L13_00160CE0.inc"
    ;

char D_L13_00160CE8[8] DATA_SECTION(D_L13_00160CE8) =
#include "data_inc/l13/D_L13_00160CE8.inc"
    ;

char D_L13_00160CF0[8] DATA_SECTION(D_L13_00160CF0) =
#include "data_inc/l13/D_L13_00160CF0.inc"
    ;

char D_L13_00160CF8[8] DATA_SECTION(D_L13_00160CF8) =
#include "data_inc/l13/D_L13_00160CF8.inc"
    ;

char D_L13_00160D00[] DATA_SECTION(D_L13_00160D00) =
#include "data_inc/l13/D_L13_00160D00.inc"
    ;

u32 D_L13_00160D08[] DATA_SECTION(D_L13_00160D08) = {
#include "data_inc/l13/D_L13_00160D08.inc"
};

u32 D_L13_00160D20[] DATA_SECTION(D_L13_00160D20) = {
#include "data_inc/l13/D_L13_00160D20.inc"
};

char D_L13_00160D30[8] DATA_SECTION(D_L13_00160D30) =
#include "data_inc/l13/D_L13_00160D30.inc"
    ;

u32 D_L13_00160D38[] DATA_SECTION(D_L13_00160D38) = {
#include "data_inc/l13/D_L13_00160D38.inc"
};

char D_L13_00160D50[8] DATA_SECTION(D_L13_00160D50) =
#include "data_inc/l13/D_L13_00160D50.inc"
    ;

u32 D_L13_00160D58[] DATA_SECTION(D_L13_00160D58) = {
#include "data_inc/l13/D_L13_00160D58.inc"
};

u32 D_L13_00160D68[] DATA_SECTION(D_L13_00160D68) = {
#include "data_inc/l13/D_L13_00160D68.inc"
};

char D_L13_00160D78[8] DATA_SECTION(D_L13_00160D78) =
#include "data_inc/l13/D_L13_00160D78.inc"
    ;

u32 D_L13_00160D80[] DATA_SECTION(D_L13_00160D80) = {
#include "data_inc/l13/D_L13_00160D80.inc"
};

u32 D_L13_00160D98[2] DATA_SECTION(D_L13_00160D98) = {0};

char D_L13_00160DA0[8] DATA_SECTION(D_L13_00160DA0) =
#include "data_inc/l13/D_L13_00160DA0.inc"
    ;

u32 D_L13_00160DA8[] DATA_SECTION(D_L13_00160DA8) = {
#include "data_inc/l13/D_L13_00160DA8.inc"
};

char D_L13_00160DC0[16] DATA_SECTION(D_L13_00160DC0) =
#include "data_inc/l13/D_L13_00160DC0.inc"
    ;

char D_L13_00160DD0[16] DATA_SECTION(D_L13_00160DD0) =
#include "data_inc/l13/D_L13_00160DD0.inc"
    ;

char D_L13_00160DE0[16] DATA_SECTION(D_L13_00160DE0) =
#include "data_inc/l13/D_L13_00160DE0.inc"
    ;

char D_L13_00160DF0[16] DATA_SECTION(D_L13_00160DF0) =
#include "data_inc/l13/D_L13_00160DF0.inc"
    ;

char D_L13_00160E00[16] DATA_SECTION(D_L13_00160E00) =
#include "data_inc/l13/D_L13_00160E00.inc"
    ;

char D_L13_00160E10[16] DATA_SECTION(D_L13_00160E10) =
#include "data_inc/l13/D_L13_00160E10.inc"
    ;

char D_L13_00160E20[16] DATA_SECTION(D_L13_00160E20) =
#include "data_inc/l13/D_L13_00160E20.inc"
    ;

char D_L13_00160E30[16] DATA_SECTION(D_L13_00160E30) =
#include "data_inc/l13/D_L13_00160E30.inc"
    ;

char D_L13_00160E40[16] DATA_SECTION(D_L13_00160E40) =
#include "data_inc/l13/D_L13_00160E40.inc"
    ;

char D_L13_00160E50[16] DATA_SECTION(D_L13_00160E50) =
#include "data_inc/l13/D_L13_00160E50.inc"
    ;

char D_L13_00160E60[16] DATA_SECTION(D_L13_00160E60) =
#include "data_inc/l13/D_L13_00160E60.inc"
    ;

char D_L13_00160E70[16] DATA_SECTION(D_L13_00160E70) =
#include "data_inc/l13/D_L13_00160E70.inc"
    ;

char D_L13_00160E80[16] DATA_SECTION(D_L13_00160E80) =
#include "data_inc/l13/D_L13_00160E80.inc"
    ;

char D_L13_00160E90[16] DATA_SECTION(D_L13_00160E90) =
#include "data_inc/l13/D_L13_00160E90.inc"
    ;

char D_L13_00160EA0[16] DATA_SECTION(D_L13_00160EA0) =
#include "data_inc/l13/D_L13_00160EA0.inc"
    ;

char D_L13_00160EB0[16] DATA_SECTION(D_L13_00160EB0) =
#include "data_inc/l13/D_L13_00160EB0.inc"
    ;

char D_L13_00160EC0[8] DATA_SECTION(D_L13_00160EC0) =
#include "data_inc/l13/D_L13_00160EC0.inc"
    ;

char D_L13_00160EC8[] DATA_SECTION(D_L13_00160EC8) =
#include "data_inc/l13/D_L13_00160EC8.inc"
    ;

char D_L13_00160ED8[] DATA_SECTION(D_L13_00160ED8) =
#include "data_inc/l13/D_L13_00160ED8.inc"
    ;

char D_L13_00160EE0[16] DATA_SECTION(D_L13_00160EE0) =
#include "data_inc/l13/D_L13_00160EE0.inc"
    ;

char D_L13_00160EF0[8] DATA_SECTION(D_L13_00160EF0) =
#include "data_inc/l13/D_L13_00160EF0.inc"
    ;

char D_L13_00160EF8[8] DATA_SECTION(D_L13_00160EF8) =
#include "data_inc/l13/D_L13_00160EF8.inc"
    ;

char D_L13_00160F00[8] DATA_SECTION(D_L13_00160F00) =
#include "data_inc/l13/D_L13_00160F00.inc"
    ;

u32 D_L13_00160F08[] DATA_SECTION(D_L13_00160F08) = {
#include "data_inc/l13/D_L13_00160F08.inc"
};

char D_L13_00160F20[8] DATA_SECTION(D_L13_00160F20) =
#include "data_inc/l13/D_L13_00160F20.inc"
    ;

u32 D_L13_00160F28[] DATA_SECTION(D_L13_00160F28) = {
#include "data_inc/l13/D_L13_00160F28.inc"
};

u32 gemlik_dma_packet_cursor[] DATA_SECTION(D_L13_00161240) = {
#include "data_inc/l13/D_L13_00161240.inc"
};

u32 gemlik_pool_draw_cleared_word DATA_SECTION(D_L13_00161288) = 0;

float gemlik_pool_draw_fixed_scale DATA_SECTION(D_L13_0016128C) =
#include "data_inc/l13/D_L13_0016128C.inc"
    ;

float gemlik_pool_draw_max_255 DATA_SECTION(D_L13_00161290) =
#include "data_inc/l13/D_L13_00161290.inc"
    ;

u32 gemlik_pool_draw_param_48[] DATA_SECTION(D_L13_00161294) = {
#include "data_inc/l13/D_L13_00161294.inc"
};

u32 l13_gemlik_pool_tiles DATA_SECTION(D_L13_00161350) = 0;

u32 l13_gemlik_pool_binding_records DATA_SECTION(D_L13_00161354) = 0;

u32 gemlik_pool_tile_count[] DATA_SECTION(D_L13_00161358) = {
#include "data_inc/l13/D_L13_00161358.inc"
};

float gemlik_turret_shot_speed DATA_SECTION(D_L13_00161410) =
#include "data_inc/l13/D_L13_00161410.inc"
    ;

u32 l13_blarg_turret_fire_interval_frames DATA_SECTION(D_L13_00161414) =
#include "data_inc/l13/D_L13_00161414.inc"
    ;

float robosquawker_knockback_lift DATA_SECTION(D_L13_00161418) =
#include "data_inc/l13/D_L13_00161418.inc"
    ;

float robosquawker_knockback_speed DATA_SECTION(D_L13_0016141C) =
#include "data_inc/l13/D_L13_0016141C.inc"
    ;

float robosquawker_jump_speed DATA_SECTION(D_L13_00161420) =
#include "data_inc/l13/D_L13_00161420.inc"
    ;

float robosquawker_jump_gravity DATA_SECTION(D_L13_00161424) =
#include "data_inc/l13/D_L13_00161424.inc"
    ;

u32 robosquawker_move_params[] DATA_SECTION(D_L13_00161428) = {
#include "data_inc/l13/D_L13_00161428.inc"
};

u32 robosquawker_explosion_slots[] DATA_SECTION(D_L13_00161438) = {
#include "data_inc/l13/D_L13_00161438.inc"
};

u32 jet_hud_palette DATA_SECTION(D_L13_00161450) = 0;

u32 jet_hud_palette_ready DATA_SECTION(D_L13_00161454) = 0;

u32 l13_fighter_jet_offscreen_arrow_vertices[] DATA_SECTION(D_L13_00161458) = {
#include "data_inc/l13/D_L13_00161458.inc"
};

u32 l13_fighter_jet_first_spawn_particle_definition[] DATA_SECTION(D_L13_00161468) = {
#include "data_inc/l13/D_L13_00161468.inc"
};

u32 l13_fighter_jet_second_spawn_particle_definition[] DATA_SECTION(D_L13_00161478) = {
#include "data_inc/l13/D_L13_00161478.inc"
};

u32 l13_fighter_jet_third_spawn_particle_definition[] DATA_SECTION(D_L13_00161488) = {
#include "data_inc/l13/D_L13_00161488.inc"
};

u32 l13_fighter_jet_extra_offset_particle_definition[] DATA_SECTION(D_L13_00161498) = {
#include "data_inc/l13/D_L13_00161498.inc"
};

u32 l13_fighter_jet_extra_joint_particle_definition[] DATA_SECTION(D_L13_001614A8) = {
#include "data_inc/l13/D_L13_001614A8.inc"
};

float fighter_jet_steering_reference_position[] DATA_SECTION(D_L13_001614C0) = {
#include "data_inc/l13/D_L13_001614C0.inc"
};

u32 jet_boarding_group_ids_b[] DATA_SECTION(D_L13_001614D0) = {
#include "data_inc/l13/D_L13_001614D0.inc"
};

u32 hovering_rocket_attacker_scale_multiplier[] DATA_SECTION(D_L13_00161520) = {
#include "data_inc/l13/D_L13_00161520.inc"
};

u32 hovering_rocket_attacker_launch_vector_speed[] DATA_SECTION(D_L13_0016152C) = {
#include "data_inc/l13/D_L13_0016152C.inc"
};

u32 l13_starfighter_owner_unavailable_voice_line_index DATA_SECTION(D_L13_001619E0) = 0;

u32 l13_starfighter_boss_start_counter DATA_SECTION(D_L13_001619E4) =
#include "data_inc/l13/D_L13_001619E4.inc"
    ;

char qwarks_starfighter_high_elapsed_time_adjustment_message[16] DATA_SECTION(D_L13_001619E8) =
#include "data_inc/l13/D_L13_001619E8.inc"
    ;

u32 qwarks_starfighter_mid_elapsed_time_adjustment_message[] DATA_SECTION(D_L13_001619F8) = {
#include "data_inc/l13/D_L13_001619F8.inc"
};

u32 poison_vessel_blast_ticks DATA_SECTION(D_L13_00161EBC) =
#include "data_inc/l13/D_L13_00161EBC.inc"
    ;

float poison_vessel_blast_radius_start DATA_SECTION(D_L13_00161EC0) =
#include "data_inc/l13/D_L13_00161EC0.inc"
    ;

float poison_vessel_blast_radius_end DATA_SECTION(D_L13_00161EC4) =
#include "data_inc/l13/D_L13_00161EC4.inc"
    ;

u32 poison_vessel_blast_damage[] DATA_SECTION(D_L13_00161EC8) = {
#include "data_inc/l13/D_L13_00161EC8.inc"
};

float blarg_commando_scale[] DATA_SECTION(D_L13_00161EE8) = {
#include "data_inc/l13/D_L13_00161EE8.inc"
};

float blarg_space_commando_stun_horizontal_knockback_speed DATA_SECTION(D_L13_00161EF0) =
#include "data_inc/l13/D_L13_00161EF0.inc"
    ;

float blarg_space_commando_stun_vertical_knockback_speed DATA_SECTION(D_L13_00161EF4) =
#include "data_inc/l13/D_L13_00161EF4.inc"
    ;

float blarg_space_commando_dying_horizontal_knockback_speed DATA_SECTION(D_L13_00161EF8) =
#include "data_inc/l13/D_L13_00161EF8.inc"
    ;

float blarg_space_commando_dying_vertical_knockback_speed DATA_SECTION(D_L13_00161EFC) =
#include "data_inc/l13/D_L13_00161EFC.inc"
    ;

char blarg_commando_attack_ticks[4] DATA_SECTION(D_L13_00161F00) =
#include "data_inc/l13/D_L13_00161F00.inc"
    ;

float blarg_commando_engage_range DATA_SECTION(D_L13_00161F04) =
#include "data_inc/l13/D_L13_00161F04.inc"
    ;

float space_commando_move_ctl_step_scale DATA_SECTION(D_L13_00161F08) =
#include "data_inc/l13/D_L13_00161F08.inc"
    ;

float gemlik_trail_pull DATA_SECTION(D_L13_00161F0C) =
#include "data_inc/l13/D_L13_00161F0C.inc"
    ;

float gemlik_trail_arc_degrees DATA_SECTION(D_L13_00161F10) =
#include "data_inc/l13/D_L13_00161F10.inc"
    ;

u32 l13_gemlik_trail_lifetime_frames[] DATA_SECTION(D_L13_00161F14) = {
#include "data_inc/l13/D_L13_00161F14.inc"
};

u32 gemlik_trail_spark_lower DATA_SECTION(D_L13_00161F40) =
#include "data_inc/l13/D_L13_00161F40.inc"
    ;

float gemlik_trail_spark_upper DATA_SECTION(D_L13_00161F44) =
#include "data_inc/l13/D_L13_00161F44.inc"
    ;

float point_spark_first_vector_w DATA_SECTION(D_L13_00161F48) =
#include "data_inc/l13/D_L13_00161F48.inc"
    ;

float point_spark_second_vector_w DATA_SECTION(D_L13_00161F4C) =
#include "data_inc/l13/D_L13_00161F4C.inc"
    ;

float point_spark_frame_count_range_start DATA_SECTION(D_L13_00161F50) =
#include "data_inc/l13/D_L13_00161F50.inc"
    ;

float point_spark_frame_count_range_end DATA_SECTION(D_L13_00161F54) =
#include "data_inc/l13/D_L13_00161F54.inc"
    ;

float point_spark_second_frame_count_range_start DATA_SECTION(D_L13_00161F58) =
#include "data_inc/l13/D_L13_00161F58.inc"
    ;

float point_spark_second_frame_count_range_end DATA_SECTION(D_L13_00161F5C) =
#include "data_inc/l13/D_L13_00161F5C.inc"
    ;

float point_spark_third_frame_count_range_start DATA_SECTION(D_L13_00161F60) =
#include "data_inc/l13/D_L13_00161F60.inc"
    ;

float point_spark_third_frame_count_range_end DATA_SECTION(D_L13_00161F64) =
#include "data_inc/l13/D_L13_00161F64.inc"
    ;

float point_spark_xy_multiplier_range_start DATA_SECTION(D_L13_00161F68) =
#include "data_inc/l13/D_L13_00161F68.inc"
    ;

float point_spark_xy_multiplier_range_end DATA_SECTION(D_L13_00161F6C) =
#include "data_inc/l13/D_L13_00161F6C.inc"
    ;

float point_spark_z_range_start DATA_SECTION(D_L13_00161F70) =
#include "data_inc/l13/D_L13_00161F70.inc"
    ;

float point_spark_z_range_end DATA_SECTION(D_L13_00161F74) =
#include "data_inc/l13/D_L13_00161F74.inc"
    ;

float point_spark_spawn_random_threshold DATA_SECTION(D_L13_00161F78) =
#include "data_inc/l13/D_L13_00161F78.inc"
    ;

u32 l13_point_spark_table_index_and_flags DATA_SECTION(D_L13_00161F7C) =
#include "data_inc/l13/D_L13_00161F7C.inc"
    ;

u32 gemlik_pool_override_tile_index DATA_SECTION(D_L13_00161F80) =
#include "data_inc/l13/D_L13_00161F80.inc"
    ;

u32 gemlik_pool_override_tile_visible_subtiles[] DATA_SECTION(D_L13_00161F84) = {
#include "data_inc/l13/D_L13_00161F84.inc"
};

u32 moby_spark_first_batch_initial_word_gp DATA_SECTION(D_L13_00161F98) =
#include "data_inc/l13/D_L13_00161F98.inc"
    ;

u32 moby_spark_first_batch_second_word_gp DATA_SECTION(D_L13_00161F9C) =
#include "data_inc/l13/D_L13_00161F9C.inc"
    ;

u32 moby_spark_second_batch_initial_word_gp DATA_SECTION(D_L13_00161FA0) =
#include "data_inc/l13/D_L13_00161FA0.inc"
    ;

u32 moby_spark_second_batch_second_word_gp DATA_SECTION(D_L13_00161FA4) =
#include "data_inc/l13/D_L13_00161FA4.inc"
    ;

u32 moby_spark_first_batch_frame_count_base_gp DATA_SECTION(D_L13_00161FA8) = 0;

float moby_spark_first_batch_second_frame_count_base_gp DATA_SECTION(D_L13_00161FAC) =
#include "data_inc/l13/D_L13_00161FAC.inc"
    ;

float moby_spark_first_batch_third_frame_count_base_gp DATA_SECTION(D_L13_00161FB0) =
#include "data_inc/l13/D_L13_00161FB0.inc"
    ;

float moby_spark_first_batch_horizontal_acceleration_gp DATA_SECTION(D_L13_00161FB4) =
#include "data_inc/l13/D_L13_00161FB4.inc"
    ;

float moby_spark_first_batch_vertical_acceleration_base_gp[] DATA_SECTION(D_L13_00161FB8) = {
#include "data_inc/l13/D_L13_00161FB8.inc"
};

float moby_spark_first_batch_vertical_velocity_base_gp DATA_SECTION(D_L13_00161FC0) =
#include "data_inc/l13/D_L13_00161FC0.inc"
    ;

u32 moby_spark_second_batch_frame_count_base_gp DATA_SECTION(D_L13_00161FC4) = 0;

float moby_spark_second_batch_second_frame_count_base_gp DATA_SECTION(D_L13_00161FC8) =
#include "data_inc/l13/D_L13_00161FC8.inc"
    ;

float moby_spark_second_batch_third_frame_count_base_gp[] DATA_SECTION(D_L13_00161FCC) = {
#include "data_inc/l13/D_L13_00161FCC.inc"
};

float moby_spark_second_batch_vertical_velocity_base_gp DATA_SECTION(D_L13_00161FD4) =
#include "data_inc/l13/D_L13_00161FD4.inc"
    ;

float moby_spark_second_batch_horizontal_acceleration_gp DATA_SECTION(D_L13_00161FD8) =
#include "data_inc/l13/D_L13_00161FD8.inc"
    ;

float moby_spark_second_batch_vertical_acceleration_base_gp DATA_SECTION(D_L13_00161FDC) =
#include "data_inc/l13/D_L13_00161FDC.inc"
    ;

float gemlik_spark1_spread_deg DATA_SECTION(D_L13_00161FE0) =
#include "data_inc/l13/D_L13_00161FE0.inc"
    ;

float gemlik_spark2_spread_deg DATA_SECTION(D_L13_00161FE4) =
#include "data_inc/l13/D_L13_00161FE4.inc"
    ;

float moby_spark_second_batch_discarded_random_bound_gp DATA_SECTION(D_L13_00161FE8) =
#include "data_inc/l13/D_L13_00161FE8.inc"
    ;

float moby_spark_first_batch_discarded_velocity_w_initializer_gp DATA_SECTION(D_L13_00161FEC) =
#include "data_inc/l13/D_L13_00161FEC.inc"
    ;

float moby_spark_first_batch_acceleration_w_initializer_gp DATA_SECTION(D_L13_00161FF0) =
#include "data_inc/l13/D_L13_00161FF0.inc"
    ;

float moby_spark_second_batch_discarded_velocity_w_initializer_gp DATA_SECTION(D_L13_00161FF4) =
#include "data_inc/l13/D_L13_00161FF4.inc"
    ;

u32 moby_spark_second_batch_acceleration_w_initializer_gp[] DATA_SECTION(D_L13_00161FF8) = {
#include "data_inc/l13/D_L13_00161FF8.inc"
};
