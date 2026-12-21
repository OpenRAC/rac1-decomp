/* Level 07 (Umbris), its data records
   lit: 0x0015F000 to 0x00161EB8
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L07_0015F000[] DATA_SECTION(D_L07_0015F000) = {
#include "data_inc/l07/D_L07_0015F000.inc"
};

char D_L07_0015F3C8[] DATA_SECTION(D_L07_0015F3C8) =
#include "data_inc/l07/D_L07_0015F3C8.inc"
    ;

char D_L07_0015F3D0[] DATA_SECTION(D_L07_0015F3D0) =
#include "data_inc/l07/D_L07_0015F3D0.inc"
    ;

char D_L07_0015F3D8[] DATA_SECTION(D_L07_0015F3D8) =
#include "data_inc/l07/D_L07_0015F3D8.inc"
    ;

char D_L07_0015F3E0[] DATA_SECTION(D_L07_0015F3E0) =
#include "data_inc/l07/D_L07_0015F3E0.inc"
    ;

u32 D_L07_0015F3E8[] DATA_SECTION(D_L07_0015F3E8) = {
#include "data_inc/l07/D_L07_0015F3E8.inc"
};

float umbris_zero_vec[] DATA_SECTION(D_L07_0015F660) = {
#include "data_inc/l07/D_L07_0015F660.inc"
};

u32 umbris_scene_state[2] DATA_SECTION(D_L07_0015F6A8) = {0};

u32 umbris_frame_count[] DATA_SECTION(D_L07_0015F6B0) = {
#include "data_inc/l07/D_L07_0015F6B0.inc"
};

u32 umbris_mission_group_state[] DATA_SECTION(D_L07_0015FD08) = {
#include "data_inc/l07/D_L07_0015FD08.inc"
};

char D_L07_0015FD48[16] DATA_SECTION(D_L07_0015FD48) =
#include "data_inc/l07/D_L07_0015FD48.inc"
    ;

char D_L07_0015FD58[16] DATA_SECTION(D_L07_0015FD58) =
#include "data_inc/l07/D_L07_0015FD58.inc"
    ;

char D_L07_0015FD68[16] DATA_SECTION(D_L07_0015FD68) =
#include "data_inc/l07/D_L07_0015FD68.inc"
    ;

char D_L07_0015FD78[16] DATA_SECTION(D_L07_0015FD78) =
#include "data_inc/l07/D_L07_0015FD78.inc"
    ;

char D_L07_0015FD88[16] DATA_SECTION(D_L07_0015FD88) =
#include "data_inc/l07/D_L07_0015FD88.inc"
    ;

char D_L07_0015FD98[16] DATA_SECTION(D_L07_0015FD98) =
#include "data_inc/l07/D_L07_0015FD98.inc"
    ;

char D_L07_0015FDA8[16] DATA_SECTION(D_L07_0015FDA8) =
#include "data_inc/l07/D_L07_0015FDA8.inc"
    ;

char D_L07_0015FDB8[16] DATA_SECTION(D_L07_0015FDB8) =
#include "data_inc/l07/D_L07_0015FDB8.inc"
    ;

char D_L07_0015FDC8[16] DATA_SECTION(D_L07_0015FDC8) =
#include "data_inc/l07/D_L07_0015FDC8.inc"
    ;

char D_L07_0015FDD8[16] DATA_SECTION(D_L07_0015FDD8) =
#include "data_inc/l07/D_L07_0015FDD8.inc"
    ;

char D_L07_0015FDE8[16] DATA_SECTION(D_L07_0015FDE8) =
#include "data_inc/l07/D_L07_0015FDE8.inc"
    ;

char D_L07_0015FDF8[16] DATA_SECTION(D_L07_0015FDF8) =
#include "data_inc/l07/D_L07_0015FDF8.inc"
    ;

char D_L07_0015FE08[16] DATA_SECTION(D_L07_0015FE08) =
#include "data_inc/l07/D_L07_0015FE08.inc"
    ;

char D_L07_0015FE18[16] DATA_SECTION(D_L07_0015FE18) =
#include "data_inc/l07/D_L07_0015FE18.inc"
    ;

char D_L07_0015FE28[16] DATA_SECTION(D_L07_0015FE28) =
#include "data_inc/l07/D_L07_0015FE28.inc"
    ;

char D_L07_0015FE38[16] DATA_SECTION(D_L07_0015FE38) =
#include "data_inc/l07/D_L07_0015FE38.inc"
    ;

char D_L07_0015FE48[16] DATA_SECTION(D_L07_0015FE48) =
#include "data_inc/l07/D_L07_0015FE48.inc"
    ;

char D_L07_0015FE58[16] DATA_SECTION(D_L07_0015FE58) =
#include "data_inc/l07/D_L07_0015FE58.inc"
    ;

u32 D_L07_0015FE68[] DATA_SECTION(D_L07_0015FE68) = {
#include "data_inc/l07/D_L07_0015FE68.inc"
};

char D_L07_0015FED0[] DATA_SECTION(D_L07_0015FED0) =
#include "data_inc/l07/D_L07_0015FED0.inc"
    ;

char D_L07_0015FED8[16] DATA_SECTION(D_L07_0015FED8) =
#include "data_inc/l07/D_L07_0015FED8.inc"
    ;

char D_L07_0015FEE8[16] DATA_SECTION(D_L07_0015FEE8) =
#include "data_inc/l07/D_L07_0015FEE8.inc"
    ;

char D_L07_0015FEF8[16] DATA_SECTION(D_L07_0015FEF8) =
#include "data_inc/l07/D_L07_0015FEF8.inc"
    ;

char D_L07_0015FF08[16] DATA_SECTION(D_L07_0015FF08) =
#include "data_inc/l07/D_L07_0015FF08.inc"
    ;

char D_L07_0015FF18[16] DATA_SECTION(D_L07_0015FF18) =
#include "data_inc/l07/D_L07_0015FF18.inc"
    ;

char D_L07_0015FF28[16] DATA_SECTION(D_L07_0015FF28) =
#include "data_inc/l07/D_L07_0015FF28.inc"
    ;

char D_L07_0015FF38[16] DATA_SECTION(D_L07_0015FF38) =
#include "data_inc/l07/D_L07_0015FF38.inc"
    ;

char D_L07_0015FF48[16] DATA_SECTION(D_L07_0015FF48) =
#include "data_inc/l07/D_L07_0015FF48.inc"
    ;

char D_L07_0015FF58[16] DATA_SECTION(D_L07_0015FF58) =
#include "data_inc/l07/D_L07_0015FF58.inc"
    ;

char D_L07_0015FF68[16] DATA_SECTION(D_L07_0015FF68) =
#include "data_inc/l07/D_L07_0015FF68.inc"
    ;

char D_L07_0015FF78[16] DATA_SECTION(D_L07_0015FF78) =
#include "data_inc/l07/D_L07_0015FF78.inc"
    ;

char D_L07_0015FF88[16] DATA_SECTION(D_L07_0015FF88) =
#include "data_inc/l07/D_L07_0015FF88.inc"
    ;

u32 D_L07_0015FF98[] DATA_SECTION(D_L07_0015FF98) = {
#include "data_inc/l07/D_L07_0015FF98.inc"
};

u8 D_L07_00160000[] DATA_SECTION(D_L07_00160000) = {
#include "data_inc/l07/D_L07_00160000.inc"
};

u8 D_L07_00160005[] DATA_SECTION(D_L07_00160005) = {
#include "data_inc/l07/D_L07_00160005.inc"
};

u16 D_L07_00160012[] DATA_SECTION(D_L07_00160012) = {
#include "data_inc/l07/D_L07_00160012.inc"
};

u16 D_L07_00160016 DATA_SECTION(D_L07_00160016) =
#include "data_inc/l07/D_L07_00160016.inc"
    ;

u8 D_L07_00160018[] DATA_SECTION(D_L07_00160018) = {
#include "data_inc/l07/D_L07_00160018.inc"
};

char D_L07_00160031[15] DATA_SECTION(D_L07_00160031) =
#include "data_inc/l07/D_L07_00160031.inc"
    ;

u32 D_L07_00160040[6] DATA_SECTION(D_L07_00160040) = {0};

u32 level_mobys[3] DATA_SECTION(D_L07_00160058) = {0};

u32 ring_hit_candidate_list_head[] DATA_SECTION(D_L07_00160064) = {
#include "data_inc/l07/D_L07_00160064.inc"
};

u32 l07_cuboids[] DATA_SECTION(D_L07_0016016C) = {
#include "data_inc/l07/D_L07_0016016C.inc"
};

char D_L07_001601B8[8] DATA_SECTION(D_L07_001601B8) =
#include "data_inc/l07/D_L07_001601B8.inc"
    ;

u32 D_L07_001601C0[] DATA_SECTION(D_L07_001601C0) = {
#include "data_inc/l07/D_L07_001601C0.inc"
};

u32 D_L07_00160328[2] DATA_SECTION(D_L07_00160328) = {0};

u32 D_L07_00160330[4] DATA_SECTION(D_L07_00160330) = {0};

u32 D_L07_00160340[] DATA_SECTION(D_L07_00160340) = {
#include "data_inc/l07/D_L07_00160340.inc"
};

u32 D_L07_0016048C[] DATA_SECTION(D_L07_0016048C) = {
#include "data_inc/l07/D_L07_0016048C.inc"
};

char D_L07_00160710[16] DATA_SECTION(D_L07_00160710) =
#include "data_inc/l07/D_L07_00160710.inc"
    ;

char D_L07_00160720[16] DATA_SECTION(D_L07_00160720) =
#include "data_inc/l07/D_L07_00160720.inc"
    ;

char D_L07_00160730[16] DATA_SECTION(D_L07_00160730) =
#include "data_inc/l07/D_L07_00160730.inc"
    ;

char D_L07_00160740[16] DATA_SECTION(D_L07_00160740) =
#include "data_inc/l07/D_L07_00160740.inc"
    ;

char D_L07_00160750[] DATA_SECTION(D_L07_00160750) =
#include "data_inc/l07/D_L07_00160750.inc"
    ;

char D_L07_00160760[16] DATA_SECTION(D_L07_00160760) =
#include "data_inc/l07/D_L07_00160760.inc"
    ;

char D_L07_00160770[16] DATA_SECTION(D_L07_00160770) =
#include "data_inc/l07/D_L07_00160770.inc"
    ;

char D_L07_00160780[16] DATA_SECTION(D_L07_00160780) =
#include "data_inc/l07/D_L07_00160780.inc"
    ;

char D_L07_00160790[16] DATA_SECTION(D_L07_00160790) =
#include "data_inc/l07/D_L07_00160790.inc"
    ;

u32 D_L07_001607A0[] DATA_SECTION(D_L07_001607A0) = {
#include "data_inc/l07/D_L07_001607A0.inc"
};

char D_L07_00160C88[8] DATA_SECTION(D_L07_00160C88) =
#include "data_inc/l07/D_L07_00160C88.inc"
    ;

u32 D_L07_00160C90[] DATA_SECTION(D_L07_00160C90) = {
#include "data_inc/l07/D_L07_00160C90.inc"
};

char D_L07_00160CA0[8] DATA_SECTION(D_L07_00160CA0) =
#include "data_inc/l07/D_L07_00160CA0.inc"
    ;

char D_L07_00160CA8[8] DATA_SECTION(D_L07_00160CA8) =
#include "data_inc/l07/D_L07_00160CA8.inc"
    ;

char D_L07_00160CB0[] DATA_SECTION(D_L07_00160CB0) =
#include "data_inc/l07/D_L07_00160CB0.inc"
    ;

u32 D_L07_00160CB8[] DATA_SECTION(D_L07_00160CB8) = {
#include "data_inc/l07/D_L07_00160CB8.inc"
};

char D_L07_00160CD0[8] DATA_SECTION(D_L07_00160CD0) =
#include "data_inc/l07/D_L07_00160CD0.inc"
    ;

char D_L07_00160CD8[8] DATA_SECTION(D_L07_00160CD8) =
#include "data_inc/l07/D_L07_00160CD8.inc"
    ;

char D_L07_00160CE0[8] DATA_SECTION(D_L07_00160CE0) =
#include "data_inc/l07/D_L07_00160CE0.inc"
    ;

char D_L07_00160CE8[8] DATA_SECTION(D_L07_00160CE8) =
#include "data_inc/l07/D_L07_00160CE8.inc"
    ;

char D_L07_00160CF0[8] DATA_SECTION(D_L07_00160CF0) =
#include "data_inc/l07/D_L07_00160CF0.inc"
    ;

char D_L07_00160CF8[8] DATA_SECTION(D_L07_00160CF8) =
#include "data_inc/l07/D_L07_00160CF8.inc"
    ;

char D_L07_00160D00[] DATA_SECTION(D_L07_00160D00) =
#include "data_inc/l07/D_L07_00160D00.inc"
    ;

u32 D_L07_00160D08[] DATA_SECTION(D_L07_00160D08) = {
#include "data_inc/l07/D_L07_00160D08.inc"
};

u32 D_L07_00160D20[] DATA_SECTION(D_L07_00160D20) = {
#include "data_inc/l07/D_L07_00160D20.inc"
};

char D_L07_00160D30[8] DATA_SECTION(D_L07_00160D30) =
#include "data_inc/l07/D_L07_00160D30.inc"
    ;

u32 D_L07_00160D38[] DATA_SECTION(D_L07_00160D38) = {
#include "data_inc/l07/D_L07_00160D38.inc"
};

char D_L07_00160D50[8] DATA_SECTION(D_L07_00160D50) =
#include "data_inc/l07/D_L07_00160D50.inc"
    ;

u32 D_L07_00160D58[] DATA_SECTION(D_L07_00160D58) = {
#include "data_inc/l07/D_L07_00160D58.inc"
};

u32 D_L07_00160D68[] DATA_SECTION(D_L07_00160D68) = {
#include "data_inc/l07/D_L07_00160D68.inc"
};

char D_L07_00160D78[8] DATA_SECTION(D_L07_00160D78) =
#include "data_inc/l07/D_L07_00160D78.inc"
    ;

u32 D_L07_00160D80[] DATA_SECTION(D_L07_00160D80) = {
#include "data_inc/l07/D_L07_00160D80.inc"
};

u32 D_L07_00160D98[2] DATA_SECTION(D_L07_00160D98) = {0};

char D_L07_00160DA0[8] DATA_SECTION(D_L07_00160DA0) =
#include "data_inc/l07/D_L07_00160DA0.inc"
    ;

u32 D_L07_00160DA8[] DATA_SECTION(D_L07_00160DA8) = {
#include "data_inc/l07/D_L07_00160DA8.inc"
};

char D_L07_00160DC0[16] DATA_SECTION(D_L07_00160DC0) =
#include "data_inc/l07/D_L07_00160DC0.inc"
    ;

char D_L07_00160DD0[16] DATA_SECTION(D_L07_00160DD0) =
#include "data_inc/l07/D_L07_00160DD0.inc"
    ;

char D_L07_00160DE0[16] DATA_SECTION(D_L07_00160DE0) =
#include "data_inc/l07/D_L07_00160DE0.inc"
    ;

char D_L07_00160DF0[16] DATA_SECTION(D_L07_00160DF0) =
#include "data_inc/l07/D_L07_00160DF0.inc"
    ;

char D_L07_00160E00[16] DATA_SECTION(D_L07_00160E00) =
#include "data_inc/l07/D_L07_00160E00.inc"
    ;

char D_L07_00160E10[16] DATA_SECTION(D_L07_00160E10) =
#include "data_inc/l07/D_L07_00160E10.inc"
    ;

char D_L07_00160E20[16] DATA_SECTION(D_L07_00160E20) =
#include "data_inc/l07/D_L07_00160E20.inc"
    ;

char D_L07_00160E30[16] DATA_SECTION(D_L07_00160E30) =
#include "data_inc/l07/D_L07_00160E30.inc"
    ;

char D_L07_00160E40[16] DATA_SECTION(D_L07_00160E40) =
#include "data_inc/l07/D_L07_00160E40.inc"
    ;

char D_L07_00160E50[16] DATA_SECTION(D_L07_00160E50) =
#include "data_inc/l07/D_L07_00160E50.inc"
    ;

char D_L07_00160E60[16] DATA_SECTION(D_L07_00160E60) =
#include "data_inc/l07/D_L07_00160E60.inc"
    ;

char D_L07_00160E70[16] DATA_SECTION(D_L07_00160E70) =
#include "data_inc/l07/D_L07_00160E70.inc"
    ;

char D_L07_00160E80[16] DATA_SECTION(D_L07_00160E80) =
#include "data_inc/l07/D_L07_00160E80.inc"
    ;

char D_L07_00160E90[16] DATA_SECTION(D_L07_00160E90) =
#include "data_inc/l07/D_L07_00160E90.inc"
    ;

char D_L07_00160EA0[16] DATA_SECTION(D_L07_00160EA0) =
#include "data_inc/l07/D_L07_00160EA0.inc"
    ;

char D_L07_00160EB0[16] DATA_SECTION(D_L07_00160EB0) =
#include "data_inc/l07/D_L07_00160EB0.inc"
    ;

char D_L07_00160EC0[8] DATA_SECTION(D_L07_00160EC0) =
#include "data_inc/l07/D_L07_00160EC0.inc"
    ;

char D_L07_00160EC8[] DATA_SECTION(D_L07_00160EC8) =
#include "data_inc/l07/D_L07_00160EC8.inc"
    ;

char D_L07_00160ED8[] DATA_SECTION(D_L07_00160ED8) =
#include "data_inc/l07/D_L07_00160ED8.inc"
    ;

char D_L07_00160EE0[16] DATA_SECTION(D_L07_00160EE0) =
#include "data_inc/l07/D_L07_00160EE0.inc"
    ;

char D_L07_00160EF0[8] DATA_SECTION(D_L07_00160EF0) =
#include "data_inc/l07/D_L07_00160EF0.inc"
    ;

char D_L07_00160EF8[8] DATA_SECTION(D_L07_00160EF8) =
#include "data_inc/l07/D_L07_00160EF8.inc"
    ;

char D_L07_00160F00[8] DATA_SECTION(D_L07_00160F00) =
#include "data_inc/l07/D_L07_00160F00.inc"
    ;

u32 D_L07_00160F08[] DATA_SECTION(D_L07_00160F08) = {
#include "data_inc/l07/D_L07_00160F08.inc"
};

char D_L07_00160F20[8] DATA_SECTION(D_L07_00160F20) =
#include "data_inc/l07/D_L07_00160F20.inc"
    ;

u32 D_L07_00160F28[] DATA_SECTION(D_L07_00160F28) = {
#include "data_inc/l07/D_L07_00160F28.inc"
};

u32 umbris_water_ripple_params_0 DATA_SECTION(D_L07_00161288) = 0;

float umbris_water_ripple_params_1 DATA_SECTION(D_L07_0016128C) =
#include "data_inc/l07/D_L07_0016128C.inc"
    ;

float umbris_water_ripple_params_2 DATA_SECTION(D_L07_00161290) =
#include "data_inc/l07/D_L07_00161290.inc"
    ;

u32 umbris_water_ripple_params_3[] DATA_SECTION(D_L07_00161294) = {
#include "data_inc/l07/D_L07_00161294.inc"
};

u32 umbris_pool_draw_tiles DATA_SECTION(D_L07_00161350) = 0;

u32 l07_water_grid_geometry_descriptor_base DATA_SECTION(D_L07_00161354) = 0;

u32 umbris_pool_draw_count[] DATA_SECTION(D_L07_00161358) = {
#include "data_inc/l07/D_L07_00161358.inc"
};

u32 D_L07_00161940[] DATA_SECTION(D_L07_00161940) = {
#include "data_inc/l07/D_L07_00161940.inc"
};

u32 water_grid_override_index DATA_SECTION(D_L07_00161BC0) =
#include "data_inc/l07/D_L07_00161BC0.inc"
    ;

char l07_water_grid_override_visible_subtiles[4] DATA_SECTION(D_L07_00161BC4) =
#include "data_inc/l07/D_L07_00161BC4.inc"
    ;

u32 water_shared_byte_clear_enabled[] DATA_SECTION(D_L07_00161BC8) = {
#include "data_inc/l07/D_L07_00161BC8.inc"
};

u32 l07_sharkigator_water_gap_transition_states[] DATA_SECTION(D_L07_00161BD0) = {
#include "data_inc/l07/D_L07_00161BD0.inc"
};

u32 l07_sharkigator_water_gap_transition_sequences[] DATA_SECTION(D_L07_00161BE0) = {
#include "data_inc/l07/D_L07_00161BE0.inc"
};

u32 snagglebeast_start_cleared_word[2] DATA_SECTION(D_L07_00161BF4) = {0};

u32 snagglebeast_rope_reset_pending_gp DATA_SECTION(D_L07_00161BFC) =
#include "data_inc/l07/D_L07_00161BFC.inc"
    ;

u32 snagglebeast_rope_particles_reset_pending_gp DATA_SECTION(D_L07_00161C00) =
#include "data_inc/l07/D_L07_00161C00.inc"
    ;

u32 scroll_phase DATA_SECTION(D_L07_00161C04) = 0;

u32 row_start_phase DATA_SECTION(D_L07_00161C08) = 0;

float row_phase_step_gp DATA_SECTION(D_L07_00161C0C) =
#include "data_inc/l07/D_L07_00161C0C.inc"
    ;

u32 snagglebeast_rope_timer DATA_SECTION(D_L07_00161C10) = 0;

u32 snagglebeast_rope_wobble_phase[3] DATA_SECTION(D_L07_00161C14) = {0};

u32 snagglebeast_rope_sway_from[4] DATA_SECTION(D_L07_00161C20) = {0};

u32 snagglebeast_rope_sway_to[4] DATA_SECTION(D_L07_00161C30) = {0};

u8 rope_swing_target_angle[] DATA_SECTION(D_L07_00161C40) = {
#include "data_inc/l07/D_L07_00161C40.inc"
};

u8 D_L07_00161D29[] DATA_SECTION(D_L07_00161D29) = {
#include "data_inc/l07/D_L07_00161D29.inc"
};

u32 umbris_ammo_ratio_item_ids[] DATA_SECTION(D_L07_00161D30) = {
#include "data_inc/l07/D_L07_00161D30.inc"
};

float scene_trail_velocity_length DATA_SECTION(D_L07_00161D68) =
#include "data_inc/l07/D_L07_00161D68.inc"
    ;

float scene_trail_first_spawn_particle_value DATA_SECTION(D_L07_00161D6C) =
#include "data_inc/l07/D_L07_00161D6C.inc"
    ;

u32 scene_trail_second_spawn_particle_value[] DATA_SECTION(D_L07_00161D70) = {
#include "data_inc/l07/D_L07_00161D70.inc"
};
