/* Level 17 (Drek's Fleet), its data records
   lit: 0x0015F000 to 0x00162710
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L17_0015F000[] DATA_SECTION(D_L17_0015F000) = {
#include "data_inc/l17/D_L17_0015F000.inc"
};

char D_L17_0015F3C8[] DATA_SECTION(D_L17_0015F3C8) =
#include "data_inc/l17/D_L17_0015F3C8.inc"
    ;

char D_L17_0015F3D0[] DATA_SECTION(D_L17_0015F3D0) =
#include "data_inc/l17/D_L17_0015F3D0.inc"
    ;

char D_L17_0015F3D8[] DATA_SECTION(D_L17_0015F3D8) =
#include "data_inc/l17/D_L17_0015F3D8.inc"
    ;

char D_L17_0015F3E0[] DATA_SECTION(D_L17_0015F3E0) =
#include "data_inc/l17/D_L17_0015F3E0.inc"
    ;

u32 D_L17_0015F3E8[] DATA_SECTION(D_L17_0015F3E8) = {
#include "data_inc/l17/D_L17_0015F3E8.inc"
};

u32 fighter_jet_transition_fade_value[9] DATA_SECTION(D_L17_0015F4FC) = {0};

u32 fighter_jet_hp_bar_clut_lookup_base[] DATA_SECTION(D_L17_0015F520) = {
#include "data_inc/l17/D_L17_0015F520.inc"
};

u32 fleet_zero_vec[5] DATA_SECTION(D_L17_0015F660) = {0};

float fleet_shown_help_message[] DATA_SECTION(D_L17_0015F674) = {
#include "data_inc/l17/D_L17_0015F674.inc"
};

u32 fleet_game_mode[2] DATA_SECTION(D_L17_0015F6A8) = {0};

u32 fleet_frame_count[14] DATA_SECTION(D_L17_0015F6B0) = {0};

u32 fleet_occl_fallback_mode[12] DATA_SECTION(D_L17_0015F6E8) = {0};

u32 fleet_hero_fall_state_height[] DATA_SECTION(D_L17_0015F718) = {
#include "data_inc/l17/D_L17_0015F718.inc"
};

float fleet_hero_double_tap_timer[] DATA_SECTION(D_L17_0015F758) = {
#include "data_inc/l17/D_L17_0015F758.inc"
};

u32 fleet_look_stat_timer DATA_SECTION(D_L17_0015F768) = 0;

u32 l17_look_usage_event_count[] DATA_SECTION(D_L17_0015F76C) = {
#include "data_inc/l17/D_L17_0015F76C.inc"
};

u32 fleet_hero_run_step_start_frames DATA_SECTION(D_L17_0015F7B8) =
#include "data_inc/l17/D_L17_0015F7B8.inc"
    ;

u32 l17_hero_run_start_frame[] DATA_SECTION(D_L17_0015F7BC) = {
#include "data_inc/l17/D_L17_0015F7BC.inc"
};

u32 fleet_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L17_0015F7C8) = {
#include "data_inc/l17/D_L17_0015F7C8.inc"
};

char D_L17_0015FD48[16] DATA_SECTION(D_L17_0015FD48) =
#include "data_inc/l17/D_L17_0015FD48.inc"
    ;

char D_L17_0015FD58[16] DATA_SECTION(D_L17_0015FD58) =
#include "data_inc/l17/D_L17_0015FD58.inc"
    ;

char D_L17_0015FD68[16] DATA_SECTION(D_L17_0015FD68) =
#include "data_inc/l17/D_L17_0015FD68.inc"
    ;

char D_L17_0015FD78[16] DATA_SECTION(D_L17_0015FD78) =
#include "data_inc/l17/D_L17_0015FD78.inc"
    ;

char D_L17_0015FD88[16] DATA_SECTION(D_L17_0015FD88) =
#include "data_inc/l17/D_L17_0015FD88.inc"
    ;

char D_L17_0015FD98[16] DATA_SECTION(D_L17_0015FD98) =
#include "data_inc/l17/D_L17_0015FD98.inc"
    ;

char D_L17_0015FDA8[16] DATA_SECTION(D_L17_0015FDA8) =
#include "data_inc/l17/D_L17_0015FDA8.inc"
    ;

char D_L17_0015FDB8[16] DATA_SECTION(D_L17_0015FDB8) =
#include "data_inc/l17/D_L17_0015FDB8.inc"
    ;

char D_L17_0015FDC8[16] DATA_SECTION(D_L17_0015FDC8) =
#include "data_inc/l17/D_L17_0015FDC8.inc"
    ;

char D_L17_0015FDD8[16] DATA_SECTION(D_L17_0015FDD8) =
#include "data_inc/l17/D_L17_0015FDD8.inc"
    ;

char D_L17_0015FDE8[16] DATA_SECTION(D_L17_0015FDE8) =
#include "data_inc/l17/D_L17_0015FDE8.inc"
    ;

char D_L17_0015FDF8[16] DATA_SECTION(D_L17_0015FDF8) =
#include "data_inc/l17/D_L17_0015FDF8.inc"
    ;

char D_L17_0015FE08[16] DATA_SECTION(D_L17_0015FE08) =
#include "data_inc/l17/D_L17_0015FE08.inc"
    ;

char D_L17_0015FE18[16] DATA_SECTION(D_L17_0015FE18) =
#include "data_inc/l17/D_L17_0015FE18.inc"
    ;

char D_L17_0015FE28[16] DATA_SECTION(D_L17_0015FE28) =
#include "data_inc/l17/D_L17_0015FE28.inc"
    ;

char D_L17_0015FE38[16] DATA_SECTION(D_L17_0015FE38) =
#include "data_inc/l17/D_L17_0015FE38.inc"
    ;

char D_L17_0015FE48[16] DATA_SECTION(D_L17_0015FE48) =
#include "data_inc/l17/D_L17_0015FE48.inc"
    ;

char D_L17_0015FE58[16] DATA_SECTION(D_L17_0015FE58) =
#include "data_inc/l17/D_L17_0015FE58.inc"
    ;

u32 D_L17_0015FE68[] DATA_SECTION(D_L17_0015FE68) = {
#include "data_inc/l17/D_L17_0015FE68.inc"
};

char D_L17_0015FED0[] DATA_SECTION(D_L17_0015FED0) =
#include "data_inc/l17/D_L17_0015FED0.inc"
    ;

char D_L17_0015FED8[16] DATA_SECTION(D_L17_0015FED8) =
#include "data_inc/l17/D_L17_0015FED8.inc"
    ;

char D_L17_0015FEE8[16] DATA_SECTION(D_L17_0015FEE8) =
#include "data_inc/l17/D_L17_0015FEE8.inc"
    ;

char D_L17_0015FEF8[16] DATA_SECTION(D_L17_0015FEF8) =
#include "data_inc/l17/D_L17_0015FEF8.inc"
    ;

char D_L17_0015FF08[16] DATA_SECTION(D_L17_0015FF08) =
#include "data_inc/l17/D_L17_0015FF08.inc"
    ;

char D_L17_0015FF18[16] DATA_SECTION(D_L17_0015FF18) =
#include "data_inc/l17/D_L17_0015FF18.inc"
    ;

char D_L17_0015FF28[16] DATA_SECTION(D_L17_0015FF28) =
#include "data_inc/l17/D_L17_0015FF28.inc"
    ;

char D_L17_0015FF38[16] DATA_SECTION(D_L17_0015FF38) =
#include "data_inc/l17/D_L17_0015FF38.inc"
    ;

char D_L17_0015FF48[16] DATA_SECTION(D_L17_0015FF48) =
#include "data_inc/l17/D_L17_0015FF48.inc"
    ;

char D_L17_0015FF58[16] DATA_SECTION(D_L17_0015FF58) =
#include "data_inc/l17/D_L17_0015FF58.inc"
    ;

char D_L17_0015FF68[16] DATA_SECTION(D_L17_0015FF68) =
#include "data_inc/l17/D_L17_0015FF68.inc"
    ;

char D_L17_0015FF78[16] DATA_SECTION(D_L17_0015FF78) =
#include "data_inc/l17/D_L17_0015FF78.inc"
    ;

char D_L17_0015FF88[16] DATA_SECTION(D_L17_0015FF88) =
#include "data_inc/l17/D_L17_0015FF88.inc"
    ;

u32 D_L17_0015FF98[] DATA_SECTION(D_L17_0015FF98) = {
#include "data_inc/l17/D_L17_0015FF98.inc"
};

u8 D_L17_00160000[] DATA_SECTION(D_L17_00160000) = {
#include "data_inc/l17/D_L17_00160000.inc"
};

u8 D_L17_00160005[] DATA_SECTION(D_L17_00160005) = {
#include "data_inc/l17/D_L17_00160005.inc"
};

u16 D_L17_00160012[] DATA_SECTION(D_L17_00160012) = {
#include "data_inc/l17/D_L17_00160012.inc"
};

u16 D_L17_00160016 DATA_SECTION(D_L17_00160016) =
#include "data_inc/l17/D_L17_00160016.inc"
    ;

u8 D_L17_00160018[] DATA_SECTION(D_L17_00160018) = {
#include "data_inc/l17/D_L17_00160018.inc"
};

char D_L17_00160031[15] DATA_SECTION(D_L17_00160031) =
#include "data_inc/l17/D_L17_00160031.inc"
    ;

u32 D_L17_00160040[6] DATA_SECTION(D_L17_00160040) = {0};

u32 fleet_mobys DATA_SECTION(D_L17_00160058) = 0;

u32 fleet_moby_array_end DATA_SECTION(D_L17_0016005C) = 0;

u32 l17_moby_array_last DATA_SECTION(D_L17_00160060) = 0;

u32 fighter_jet_contact_moby_list_head[] DATA_SECTION(D_L17_00160064) = {
#include "data_inc/l17/D_L17_00160064.inc"
};

u32 fleet_camera_points[] DATA_SECTION(D_L17_0016016C) = {
#include "data_inc/l17/D_L17_0016016C.inc"
};

char D_L17_001601B8[8] DATA_SECTION(D_L17_001601B8) =
#include "data_inc/l17/D_L17_001601B8.inc"
    ;

u32 D_L17_001601C0[] DATA_SECTION(D_L17_001601C0) = {
#include "data_inc/l17/D_L17_001601C0.inc"
};

u32 D_L17_00160328[2] DATA_SECTION(D_L17_00160328) = {0};

u32 D_L17_00160330[4] DATA_SECTION(D_L17_00160330) = {0};

u32 D_L17_00160340[] DATA_SECTION(D_L17_00160340) = {
#include "data_inc/l17/D_L17_00160340.inc"
};

u32 D_L17_0016048C[] DATA_SECTION(D_L17_0016048C) = {
#include "data_inc/l17/D_L17_0016048C.inc"
};

char D_L17_00160710[16] DATA_SECTION(D_L17_00160710) =
#include "data_inc/l17/D_L17_00160710.inc"
    ;

char D_L17_00160720[16] DATA_SECTION(D_L17_00160720) =
#include "data_inc/l17/D_L17_00160720.inc"
    ;

char D_L17_00160730[16] DATA_SECTION(D_L17_00160730) =
#include "data_inc/l17/D_L17_00160730.inc"
    ;

char D_L17_00160740[16] DATA_SECTION(D_L17_00160740) =
#include "data_inc/l17/D_L17_00160740.inc"
    ;

char D_L17_00160750[] DATA_SECTION(D_L17_00160750) =
#include "data_inc/l17/D_L17_00160750.inc"
    ;

char D_L17_00160760[16] DATA_SECTION(D_L17_00160760) =
#include "data_inc/l17/D_L17_00160760.inc"
    ;

char D_L17_00160770[16] DATA_SECTION(D_L17_00160770) =
#include "data_inc/l17/D_L17_00160770.inc"
    ;

char D_L17_00160780[16] DATA_SECTION(D_L17_00160780) =
#include "data_inc/l17/D_L17_00160780.inc"
    ;

char D_L17_00160790[16] DATA_SECTION(D_L17_00160790) =
#include "data_inc/l17/D_L17_00160790.inc"
    ;

u32 D_L17_001607A0[] DATA_SECTION(D_L17_001607A0) = {
#include "data_inc/l17/D_L17_001607A0.inc"
};

char D_L17_00160C88[8] DATA_SECTION(D_L17_00160C88) =
#include "data_inc/l17/D_L17_00160C88.inc"
    ;

u32 D_L17_00160C90[] DATA_SECTION(D_L17_00160C90) = {
#include "data_inc/l17/D_L17_00160C90.inc"
};

char D_L17_00160CA0[8] DATA_SECTION(D_L17_00160CA0) =
#include "data_inc/l17/D_L17_00160CA0.inc"
    ;

char D_L17_00160CA8[8] DATA_SECTION(D_L17_00160CA8) =
#include "data_inc/l17/D_L17_00160CA8.inc"
    ;

char D_L17_00160CB0[] DATA_SECTION(D_L17_00160CB0) =
#include "data_inc/l17/D_L17_00160CB0.inc"
    ;

u32 D_L17_00160CB8[] DATA_SECTION(D_L17_00160CB8) = {
#include "data_inc/l17/D_L17_00160CB8.inc"
};

char D_L17_00160CD0[8] DATA_SECTION(D_L17_00160CD0) =
#include "data_inc/l17/D_L17_00160CD0.inc"
    ;

char D_L17_00160CD8[8] DATA_SECTION(D_L17_00160CD8) =
#include "data_inc/l17/D_L17_00160CD8.inc"
    ;

char D_L17_00160CE0[8] DATA_SECTION(D_L17_00160CE0) =
#include "data_inc/l17/D_L17_00160CE0.inc"
    ;

char D_L17_00160CE8[8] DATA_SECTION(D_L17_00160CE8) =
#include "data_inc/l17/D_L17_00160CE8.inc"
    ;

char D_L17_00160CF0[8] DATA_SECTION(D_L17_00160CF0) =
#include "data_inc/l17/D_L17_00160CF0.inc"
    ;

char D_L17_00160CF8[8] DATA_SECTION(D_L17_00160CF8) =
#include "data_inc/l17/D_L17_00160CF8.inc"
    ;

char D_L17_00160D00[] DATA_SECTION(D_L17_00160D00) =
#include "data_inc/l17/D_L17_00160D00.inc"
    ;

u32 D_L17_00160D08[] DATA_SECTION(D_L17_00160D08) = {
#include "data_inc/l17/D_L17_00160D08.inc"
};

u32 D_L17_00160D20[] DATA_SECTION(D_L17_00160D20) = {
#include "data_inc/l17/D_L17_00160D20.inc"
};

char D_L17_00160D30[8] DATA_SECTION(D_L17_00160D30) =
#include "data_inc/l17/D_L17_00160D30.inc"
    ;

u32 D_L17_00160D38[] DATA_SECTION(D_L17_00160D38) = {
#include "data_inc/l17/D_L17_00160D38.inc"
};

char D_L17_00160D50[8] DATA_SECTION(D_L17_00160D50) =
#include "data_inc/l17/D_L17_00160D50.inc"
    ;

u32 D_L17_00160D58[] DATA_SECTION(D_L17_00160D58) = {
#include "data_inc/l17/D_L17_00160D58.inc"
};

u32 D_L17_00160D68[] DATA_SECTION(D_L17_00160D68) = {
#include "data_inc/l17/D_L17_00160D68.inc"
};

char D_L17_00160D78[8] DATA_SECTION(D_L17_00160D78) =
#include "data_inc/l17/D_L17_00160D78.inc"
    ;

u32 D_L17_00160D80[] DATA_SECTION(D_L17_00160D80) = {
#include "data_inc/l17/D_L17_00160D80.inc"
};

u32 D_L17_00160D98[2] DATA_SECTION(D_L17_00160D98) = {0};

char D_L17_00160DA0[8] DATA_SECTION(D_L17_00160DA0) =
#include "data_inc/l17/D_L17_00160DA0.inc"
    ;

u32 D_L17_00160DA8[] DATA_SECTION(D_L17_00160DA8) = {
#include "data_inc/l17/D_L17_00160DA8.inc"
};

char D_L17_00160DC0[16] DATA_SECTION(D_L17_00160DC0) =
#include "data_inc/l17/D_L17_00160DC0.inc"
    ;

char D_L17_00160DD0[16] DATA_SECTION(D_L17_00160DD0) =
#include "data_inc/l17/D_L17_00160DD0.inc"
    ;

char D_L17_00160DE0[16] DATA_SECTION(D_L17_00160DE0) =
#include "data_inc/l17/D_L17_00160DE0.inc"
    ;

char D_L17_00160DF0[16] DATA_SECTION(D_L17_00160DF0) =
#include "data_inc/l17/D_L17_00160DF0.inc"
    ;

char D_L17_00160E00[16] DATA_SECTION(D_L17_00160E00) =
#include "data_inc/l17/D_L17_00160E00.inc"
    ;

char D_L17_00160E10[16] DATA_SECTION(D_L17_00160E10) =
#include "data_inc/l17/D_L17_00160E10.inc"
    ;

char D_L17_00160E20[16] DATA_SECTION(D_L17_00160E20) =
#include "data_inc/l17/D_L17_00160E20.inc"
    ;

char D_L17_00160E30[16] DATA_SECTION(D_L17_00160E30) =
#include "data_inc/l17/D_L17_00160E30.inc"
    ;

char D_L17_00160E40[16] DATA_SECTION(D_L17_00160E40) =
#include "data_inc/l17/D_L17_00160E40.inc"
    ;

char D_L17_00160E50[16] DATA_SECTION(D_L17_00160E50) =
#include "data_inc/l17/D_L17_00160E50.inc"
    ;

char D_L17_00160E60[16] DATA_SECTION(D_L17_00160E60) =
#include "data_inc/l17/D_L17_00160E60.inc"
    ;

char D_L17_00160E70[16] DATA_SECTION(D_L17_00160E70) =
#include "data_inc/l17/D_L17_00160E70.inc"
    ;

char D_L17_00160E80[16] DATA_SECTION(D_L17_00160E80) =
#include "data_inc/l17/D_L17_00160E80.inc"
    ;

char D_L17_00160E90[16] DATA_SECTION(D_L17_00160E90) =
#include "data_inc/l17/D_L17_00160E90.inc"
    ;

char D_L17_00160EA0[16] DATA_SECTION(D_L17_00160EA0) =
#include "data_inc/l17/D_L17_00160EA0.inc"
    ;

char D_L17_00160EB0[16] DATA_SECTION(D_L17_00160EB0) =
#include "data_inc/l17/D_L17_00160EB0.inc"
    ;

char D_L17_00160EC0[8] DATA_SECTION(D_L17_00160EC0) =
#include "data_inc/l17/D_L17_00160EC0.inc"
    ;

char D_L17_00160EC8[] DATA_SECTION(D_L17_00160EC8) =
#include "data_inc/l17/D_L17_00160EC8.inc"
    ;

char D_L17_00160ED8[] DATA_SECTION(D_L17_00160ED8) =
#include "data_inc/l17/D_L17_00160ED8.inc"
    ;

char D_L17_00160EE0[16] DATA_SECTION(D_L17_00160EE0) =
#include "data_inc/l17/D_L17_00160EE0.inc"
    ;

char D_L17_00160EF0[8] DATA_SECTION(D_L17_00160EF0) =
#include "data_inc/l17/D_L17_00160EF0.inc"
    ;

char D_L17_00160EF8[8] DATA_SECTION(D_L17_00160EF8) =
#include "data_inc/l17/D_L17_00160EF8.inc"
    ;

char D_L17_00160F00[8] DATA_SECTION(D_L17_00160F00) =
#include "data_inc/l17/D_L17_00160F00.inc"
    ;

u32 D_L17_00160F08[] DATA_SECTION(D_L17_00160F08) = {
#include "data_inc/l17/D_L17_00160F08.inc"
};

char D_L17_00160F20[8] DATA_SECTION(D_L17_00160F20) =
#include "data_inc/l17/D_L17_00160F20.inc"
    ;

u32 D_L17_00160F28[] DATA_SECTION(D_L17_00160F28) = {
#include "data_inc/l17/D_L17_00160F28.inc"
};

u32 fleet_water_patches[2] DATA_SECTION(D_L17_00161350) = {0};

u32 fleet_water_patch_count[] DATA_SECTION(D_L17_00161358) = {
#include "data_inc/l17/D_L17_00161358.inc"
};

u32 fleet_beam_endpoint_axis_offset[] DATA_SECTION(D_L17_00161518) = {
#include "data_inc/l17/D_L17_00161518.inc"
};

u32 fleet_turret_aim_vertex_indices[] DATA_SECTION(D_L17_00161A00) = {
#include "data_inc/l17/D_L17_00161A00.inc"
};

float fleet_radial_rotation_rate_degrees_factor DATA_SECTION(D_L17_00161BF8) =
#include "data_inc/l17/D_L17_00161BF8.inc"
    ;

float fleet_radial_base_elevation_degrees DATA_SECTION(D_L17_00161BFC) =
#include "data_inc/l17/D_L17_00161BFC.inc"
    ;

float fleet_ring_arc_deg DATA_SECTION(D_L17_00161C00) =
#include "data_inc/l17/D_L17_00161C00.inc"
    ;

float fleet_radial_radius DATA_SECTION(D_L17_00161C04) =
#include "data_inc/l17/D_L17_00161C04.inc"
    ;

u32 fleet_radial_particles_per_emission DATA_SECTION(D_L17_00161C08) =
#include "data_inc/l17/D_L17_00161C08.inc"
    ;

float fleet_radial_particle_scale DATA_SECTION(D_L17_00161C0C) =
#include "data_inc/l17/D_L17_00161C0C.inc"
    ;

float fleet_radial_particle_lifetime_range_end DATA_SECTION(D_L17_00161C10) =
#include "data_inc/l17/D_L17_00161C10.inc"
    ;

u32 fleet_radial_particle_color DATA_SECTION(D_L17_00161C14) =
#include "data_inc/l17/D_L17_00161C14.inc"
    ;

u32 fleet_ring_alpha_a DATA_SECTION(D_L17_00161C18) = 0;

u32 fleet_radial_blend_subtract_color_selector DATA_SECTION(D_L17_00161C1C) =
#include "data_inc/l17/D_L17_00161C1C.inc"
    ;

u32 fleet_radial_blend_alpha_factor_selector DATA_SECTION(D_L17_00161C20) = 0;

u32 fleet_radial_blend_add_color_selector[] DATA_SECTION(D_L17_00161C24) = {
#include "data_inc/l17/D_L17_00161C24.inc"
};

u32 fleet_ring_quad_color DATA_SECTION(D_L17_00161C38) =
#include "data_inc/l17/D_L17_00161C38.inc"
    ;

float fleet_ring_scroll_rate DATA_SECTION(D_L17_00161C3C) =
#include "data_inc/l17/D_L17_00161C3C.inc"
    ;

float fleet_ring_v_scroll_scale[] DATA_SECTION(D_L17_00161C40) = {
#include "data_inc/l17/D_L17_00161C40.inc"
};

u32 fleet_ring_u_scroll_scale[] DATA_SECTION(D_L17_00161C48) = {
#include "data_inc/l17/D_L17_00161C48.inc"
};

float l17_bobbing_vertical_amplitude DATA_SECTION(D_L17_00161DAC) =
#include "data_inc/l17/D_L17_00161DAC.inc"
    ;

u32 fleet_bobbing_phase_rate_degrees[] DATA_SECTION(D_L17_00161DB0) = {
#include "data_inc/l17/D_L17_00161DB0.inc"
};

float fleet_jet_board_radius DATA_SECTION(D_L17_00162060) =
#include "data_inc/l17/D_L17_00162060.inc"
    ;

float fleet_jet_launch_speed[] DATA_SECTION(D_L17_00162064) = {
#include "data_inc/l17/D_L17_00162064.inc"
};

float fighter_jet_startup_speed_step_gp DATA_SECTION(D_L17_00162078) =
#include "data_inc/l17/D_L17_00162078.inc"
    ;

float fighter_jet_cruise_speed_step_gp DATA_SECTION(D_L17_0016207C) =
#include "data_inc/l17/D_L17_0016207C.inc"
    ;

char l17_fighter_jet_startup_speed_ramp_count_limit[4] DATA_SECTION(D_L17_00162080) =
#include "data_inc/l17/D_L17_00162080.inc"
    ;

float fighter_jet_cruise_speed_gp DATA_SECTION(D_L17_00162084) =
#include "data_inc/l17/D_L17_00162084.inc"
    ;

float fighter_jet_boost_speed_limit_gp DATA_SECTION(D_L17_00162088) =
#include "data_inc/l17/D_L17_00162088.inc"
    ;

float fighter_jet_boost_speed_step_gp DATA_SECTION(D_L17_0016208C) =
#include "data_inc/l17/D_L17_0016208C.inc"
    ;

float fighter_jet_cruise_speed_return_factor_gp DATA_SECTION(D_L17_00162090) =
#include "data_inc/l17/D_L17_00162090.inc"
    ;

u32 l17_fighter_jet_steering_startup_count_threshold DATA_SECTION(D_L17_00162094) =
#include "data_inc/l17/D_L17_00162094.inc"
    ;

float fighter_jet_impact_yaw_response_scale_gp DATA_SECTION(D_L17_00162098) =
#include "data_inc/l17/D_L17_00162098.inc"
    ;

float fighter_jet_impact_pitch_response_scale_gp[] DATA_SECTION(D_L17_0016209C) = {
#include "data_inc/l17/D_L17_0016209C.inc"
};

float fleet_jet_pitch_rate DATA_SECTION(D_L17_001620A4) =
#include "data_inc/l17/D_L17_001620A4.inc"
    ;

float fleet_jet_yaw_rate DATA_SECTION(D_L17_001620A8) =
#include "data_inc/l17/D_L17_001620A8.inc"
    ;

float fleet_jet_sharp_pitch_rate DATA_SECTION(D_L17_001620AC) =
#include "data_inc/l17/D_L17_001620AC.inc"
    ;

float fleet_jet_sharp_yaw_rate DATA_SECTION(D_L17_001620B0) =
#include "data_inc/l17/D_L17_001620B0.inc"
    ;

float fighter_jet_camera_base_offset_x_gp DATA_SECTION(D_L17_001620B4) =
#include "data_inc/l17/D_L17_001620B4.inc"
    ;

float fighter_jet_camera_base_offset_z_gp DATA_SECTION(D_L17_001620B8) =
#include "data_inc/l17/D_L17_001620B8.inc"
    ;

float fleet_jet_near_cam_x DATA_SECTION(D_L17_001620BC) =
#include "data_inc/l17/D_L17_001620BC.inc"
    ;

float fighter_jet_camera_secondary_offset_z_gp DATA_SECTION(D_L17_001620C0) =
#include "data_inc/l17/D_L17_001620C0.inc"
    ;

float fleet_jet_cam_roll_per_yaw_steer DATA_SECTION(D_L17_001620C4) =
#include "data_inc/l17/D_L17_001620C4.inc"
    ;

float fleet_jet_cam_roll_follow DATA_SECTION(D_L17_001620C8) =
#include "data_inc/l17/D_L17_001620C8.inc"
    ;

float fighter_jet_camera_pitch_bias_gp[] DATA_SECTION(D_L17_001620CC) = {
#include "data_inc/l17/D_L17_001620CC.inc"
};

float fleet_jet_idle_anim_speed DATA_SECTION(D_L17_001620D4) =
#include "data_inc/l17/D_L17_001620D4.inc"
    ;

float fleet_jet_start_health DATA_SECTION(D_L17_001620D8) =
#include "data_inc/l17/D_L17_001620D8.inc"
    ;

float fleet_jet_bounce_speed_scale DATA_SECTION(D_L17_001620DC) =
#include "data_inc/l17/D_L17_001620DC.inc"
    ;

float fighter_jet_collision_damage_gp DATA_SECTION(D_L17_001620E0) =
#include "data_inc/l17/D_L17_001620E0.inc"
    ;

char fleet_jet_start_ammo[4] DATA_SECTION(D_L17_001620E4) =
#include "data_inc/l17/D_L17_001620E4.inc"
    ;

u32 fleet_jet_max_ammo DATA_SECTION(D_L17_001620E8) =
#include "data_inc/l17/D_L17_001620E8.inc"
    ;

float fighter_jet_aim_direction_base_length_gp DATA_SECTION(D_L17_001620EC) =
#include "data_inc/l17/D_L17_001620EC.inc"
    ;

u32 l17_fighter_jet_projectile_cooldown_reload DATA_SECTION(D_L17_001620F0) =
#include "data_inc/l17/D_L17_001620F0.inc"
    ;

float fighter_jet_rocket_base_scale_gp DATA_SECTION(D_L17_001620F4) =
#include "data_inc/l17/D_L17_001620F4.inc"
    ;

u32 l17_fighter_jet_rocket_cooldown_reload[] DATA_SECTION(D_L17_001620F8) = {
#include "data_inc/l17/D_L17_001620F8.inc"
};

float fleet_jet_max_health DATA_SECTION(D_L17_00162104) =
#include "data_inc/l17/D_L17_00162104.inc"
    ;

float fleet_jet_hit_deflect_per_damage DATA_SECTION(D_L17_00162108) =
#include "data_inc/l17/D_L17_00162108.inc"
    ;

float fleet_jet_roll_per_yaw_steer DATA_SECTION(D_L17_0016210C) =
#include "data_inc/l17/D_L17_0016210C.inc"
    ;

float fleet_jet_cam_y_per_yaw_steer[] DATA_SECTION(D_L17_00162110) = {
#include "data_inc/l17/D_L17_00162110.inc"
};

float fighter_jet_scale DATA_SECTION(D_L17_0016211C) =
#include "data_inc/l17/D_L17_0016211C.inc"
    ;

float fleet_frame_scale[] DATA_SECTION(D_L17_00162120) = {
#include "data_inc/l17/D_L17_00162120.inc"
};

float fighter_jet_horizontal_steering_error_gain_gp DATA_SECTION(D_L17_0016212C) =
#include "data_inc/l17/D_L17_0016212C.inc"
    ;

float fighter_jet_horizontal_steering_velocity_damping_gp DATA_SECTION(D_L17_00162130) =
#include "data_inc/l17/D_L17_00162130.inc"
    ;

float fighter_jet_horizontal_steering_settle_threshold_scale_gp DATA_SECTION(D_L17_00162134) =
#include "data_inc/l17/D_L17_00162134.inc"
    ;

float fighter_jet_rescaled_horizontal_steering_settle_threshold_scale_gp DATA_SECTION(D_L17_00162138) =
#include "data_inc/l17/D_L17_00162138.inc"
    ;

float fighter_jet_vertical_steering_error_gain_gp DATA_SECTION(D_L17_0016213C) =
#include "data_inc/l17/D_L17_0016213C.inc"
    ;

float fighter_jet_vertical_steering_velocity_damping_gp DATA_SECTION(D_L17_00162140) =
#include "data_inc/l17/D_L17_00162140.inc"
    ;

float fighter_jet_vertical_steering_settle_threshold_scale_gp DATA_SECTION(D_L17_00162144) =
#include "data_inc/l17/D_L17_00162144.inc"
    ;

float fighter_jet_rescaled_vertical_steering_settle_threshold_scale_gp DATA_SECTION(D_L17_00162148) =
#include "data_inc/l17/D_L17_00162148.inc"
    ;

float fighter_jet_roll_error_gain_gp DATA_SECTION(D_L17_0016214C) =
#include "data_inc/l17/D_L17_0016214C.inc"
    ;

float fighter_jet_roll_velocity_damping_gp DATA_SECTION(D_L17_00162150) =
#include "data_inc/l17/D_L17_00162150.inc"
    ;

float fighter_jet_roll_settle_threshold_scale_gp[] DATA_SECTION(D_L17_00162154) = {
#include "data_inc/l17/D_L17_00162154.inc"
};

float fighter_jet_camera_roll_error_gain_gp DATA_SECTION(D_L17_00162170) =
#include "data_inc/l17/D_L17_00162170.inc"
    ;

float fighter_jet_camera_roll_velocity_damping_gp DATA_SECTION(D_L17_00162174) =
#include "data_inc/l17/D_L17_00162174.inc"
    ;

float fighter_jet_camera_roll_settle_threshold_scale_gp DATA_SECTION(D_L17_00162178) =
#include "data_inc/l17/D_L17_00162178.inc"
    ;

float fighter_jet_camera_pitch_error_gain_gp DATA_SECTION(D_L17_0016217C) =
#include "data_inc/l17/D_L17_0016217C.inc"
    ;

float fighter_jet_camera_pitch_velocity_damping_gp DATA_SECTION(D_L17_00162180) =
#include "data_inc/l17/D_L17_00162180.inc"
    ;

float fighter_jet_camera_pitch_settle_threshold_scale_gp DATA_SECTION(D_L17_00162184) =
#include "data_inc/l17/D_L17_00162184.inc"
    ;

float fighter_jet_camera_yaw_error_gain_gp DATA_SECTION(D_L17_00162188) =
#include "data_inc/l17/D_L17_00162188.inc"
    ;

float fighter_jet_camera_yaw_velocity_damping_gp DATA_SECTION(D_L17_0016218C) =
#include "data_inc/l17/D_L17_0016218C.inc"
    ;

float fighter_jet_camera_yaw_settle_threshold_scale_gp DATA_SECTION(D_L17_00162190) =
#include "data_inc/l17/D_L17_00162190.inc"
    ;

float fighter_jet_camera_offset_x_error_gain_gp DATA_SECTION(D_L17_00162194) =
#include "data_inc/l17/D_L17_00162194.inc"
    ;

float fighter_jet_camera_offset_x_velocity_damping_gp DATA_SECTION(D_L17_00162198) =
#include "data_inc/l17/D_L17_00162198.inc"
    ;

float fighter_jet_camera_offset_x_settle_threshold_scale_gp DATA_SECTION(D_L17_0016219C) =
#include "data_inc/l17/D_L17_0016219C.inc"
    ;

float fighter_jet_camera_offset_y_error_gain_gp DATA_SECTION(D_L17_001621A0) =
#include "data_inc/l17/D_L17_001621A0.inc"
    ;

float fighter_jet_camera_offset_y_velocity_damping_gp DATA_SECTION(D_L17_001621A4) =
#include "data_inc/l17/D_L17_001621A4.inc"
    ;

float fighter_jet_camera_offset_y_settle_threshold_scale_gp DATA_SECTION(D_L17_001621A8) =
#include "data_inc/l17/D_L17_001621A8.inc"
    ;

float fighter_jet_camera_offset_z_error_gain_gp DATA_SECTION(D_L17_001621AC) =
#include "data_inc/l17/D_L17_001621AC.inc"
    ;

float fighter_jet_camera_offset_z_velocity_damping_gp DATA_SECTION(D_L17_001621B0) =
#include "data_inc/l17/D_L17_001621B0.inc"
    ;

float fighter_jet_camera_offset_z_settle_threshold_scale_gp DATA_SECTION(D_L17_001621B4) =
#include "data_inc/l17/D_L17_001621B4.inc"
    ;

float fleet_jet_cam_x_per_pitch_steer DATA_SECTION(D_L17_001621B8) =
#include "data_inc/l17/D_L17_001621B8.inc"
    ;

float fleet_jet_cam_z_per_pitch_steer DATA_SECTION(D_L17_001621BC) =
#include "data_inc/l17/D_L17_001621BC.inc"
    ;

float fleet_jet_cam_x_per_speed DATA_SECTION(D_L17_001621C0) =
#include "data_inc/l17/D_L17_001621C0.inc"
    ;

float fighter_jet_cruise_fov_gp DATA_SECTION(D_L17_001621C4) =
#include "data_inc/l17/D_L17_001621C4.inc"
    ;

float fighter_jet_boost_fov_gp DATA_SECTION(D_L17_001621C8) =
#include "data_inc/l17/D_L17_001621C8.inc"
    ;

float fighter_jet_fov_error_gain_gp DATA_SECTION(D_L17_001621CC) =
#include "data_inc/l17/D_L17_001621CC.inc"
    ;

float fighter_jet_fov_velocity_damping_gp DATA_SECTION(D_L17_001621D0) =
#include "data_inc/l17/D_L17_001621D0.inc"
    ;

float fighter_jet_fov_settle_threshold_scale_gp[] DATA_SECTION(D_L17_001621D4) = {
#include "data_inc/l17/D_L17_001621D4.inc"
};

char l17_fighter_jet_collision_damage_cooldown_reload[4] DATA_SECTION(D_L17_001621DC) =
#include "data_inc/l17/D_L17_001621DC.inc"
    ;

float fleet_jet_model_roll_per_yaw_steer DATA_SECTION(D_L17_001621E0) =
#include "data_inc/l17/D_L17_001621E0.inc"
    ;

float fleet_jet_model_pitch_per_pitch_steer DATA_SECTION(D_L17_001621E4) =
#include "data_inc/l17/D_L17_001621E4.inc"
    ;

u32 fleet_jet_model_yaw_per_yaw_steer DATA_SECTION(D_L17_001621E8) = 0;

u32 l17_fighter_jet_lock_timer_reload DATA_SECTION(D_L17_001621EC) =
#include "data_inc/l17/D_L17_001621EC.inc"
    ;

u32 fleet_jet_lock_anim_start DATA_SECTION(D_L17_001621F0) =
#include "data_inc/l17/D_L17_001621F0.inc"
    ;

char fleet_jet_lock_anim_frames[4] DATA_SECTION(D_L17_001621F4) =
#include "data_inc/l17/D_L17_001621F4.inc"
    ;

char fleet_jet_exit_fade_delay[4] DATA_SECTION(D_L17_001621F8) =
#include "data_inc/l17/D_L17_001621F8.inc"
    ;

u32 l17_fighter_jet_collision_death_respawn_delay DATA_SECTION(D_L17_001621FC) =
#include "data_inc/l17/D_L17_001621FC.inc"
    ;

u32 fleet_hud_health_clut DATA_SECTION(D_L17_00162200) = 0;

u32 fleet_hud_health_clut_saved DATA_SECTION(D_L17_00162204) = 0;

u32 l17_fighter_jet_offscreen_arrow_vertices[] DATA_SECTION(D_L17_00162208) = {
#include "data_inc/l17/D_L17_00162208.inc"
};

float fleet_jet_default_heading_target[] DATA_SECTION(D_L17_00162270) = {
#include "data_inc/l17/D_L17_00162270.inc"
};

u32 class1382_move_params[] DATA_SECTION(D_L17_00162280) = {
#include "data_inc/l17/D_L17_00162280.inc"
};

u32 ripple_pair_vertex_counts[] DATA_SECTION(D_L17_00162290) = {
#include "data_inc/l17/D_L17_00162290.inc"
};

u32 ripple_pair_world_vertex_tables[] DATA_SECTION(D_L17_00162298) = {
#include "data_inc/l17/D_L17_00162298.inc"
};

u32 ripple_pair_scrolled_uv_tables[] DATA_SECTION(D_L17_001622A0) = {
#include "data_inc/l17/D_L17_001622A0.inc"
};

u32 ripple_pair_colour_tables[] DATA_SECTION(D_L17_001622A8) = {
#include "data_inc/l17/D_L17_001622A8.inc"
};

u32 ripple_pair_template_vertex_tables[] DATA_SECTION(D_L17_001622B0) = {
#include "data_inc/l17/D_L17_001622B0.inc"
};

u32 ripple_pair_template_uv_tables[] DATA_SECTION(D_L17_001622B8) = {
#include "data_inc/l17/D_L17_001622B8.inc"
};

u32 ripple_pair_alpha_1_fix DATA_SECTION(D_L17_001622C8) =
#include "data_inc/l17/D_L17_001622C8.inc"
    ;

char ripple_pair_effect_texture_id[4] DATA_SECTION(D_L17_001622CC) =
#include "data_inc/l17/D_L17_001622CC.inc"
    ;

char ripple_pair_vertex_alpha[4] DATA_SECTION(D_L17_001622D0) =
#include "data_inc/l17/D_L17_001622D0.inc"
    ;

float fleet_ripple_pair_wavelength DATA_SECTION(D_L17_001622D4) =
#include "data_inc/l17/D_L17_001622D4.inc"
    ;

float fleet_ripple_pair_wave_period DATA_SECTION(D_L17_001622D8) =
#include "data_inc/l17/D_L17_001622D8.inc"
    ;

float fleet_ripple_pair_wave_height DATA_SECTION(D_L17_001622DC) =
#include "data_inc/l17/D_L17_001622DC.inc"
    ;

char fleet_ripple_pair_uv_scroll_speed[8] DATA_SECTION(D_L17_001622E0) =
#include "data_inc/l17/D_L17_001622E0.inc"
    ;

u32 ripple_pair_uv_scroll_factors[] DATA_SECTION(D_L17_001622E8) = {
#include "data_inc/l17/D_L17_001622E8.inc"
};

u32 ring_ripple_vertex_counts[] DATA_SECTION(D_L17_00162300) = {
#include "data_inc/l17/D_L17_00162300.inc"
};

u32 ring_ripple_world_vertex_tables[] DATA_SECTION(D_L17_00162320) = {
#include "data_inc/l17/D_L17_00162320.inc"
};

u32 ring_ripple_scrolled_uv_tables[] DATA_SECTION(D_L17_00162328) = {
#include "data_inc/l17/D_L17_00162328.inc"
};

u32 ring_ripple_colour_tables DATA_SECTION(D_L17_00162330) =
#include "data_inc/l17/D_L17_00162330.inc"
    ;

u32 ring_ripple_alpha_1_fix DATA_SECTION(D_L17_00162334) =
#include "data_inc/l17/D_L17_00162334.inc"
    ;

char ring_ripple_effect_texture_id[4] DATA_SECTION(D_L17_00162338) =
#include "data_inc/l17/D_L17_00162338.inc"
    ;

char ring_ripple_vertex_alpha[4] DATA_SECTION(D_L17_0016233C) =
#include "data_inc/l17/D_L17_0016233C.inc"
    ;

float ring_ripple_radial_phase_distance_scale_gp DATA_SECTION(D_L17_00162340) =
#include "data_inc/l17/D_L17_00162340.inc"
    ;

float ring_ripple_phase_period_gp DATA_SECTION(D_L17_00162344) =
#include "data_inc/l17/D_L17_00162344.inc"
    ;

float ring_ripple_z_amplitude_gp DATA_SECTION(D_L17_00162348) =
#include "data_inc/l17/D_L17_00162348.inc"
    ;

float ring_ripple_uv_scroll_rate_gp DATA_SECTION(D_L17_0016234C) =
#include "data_inc/l17/D_L17_0016234C.inc"
    ;

u32 ring_ripple_uv_scroll_factors[] DATA_SECTION(D_L17_00162350) = {
#include "data_inc/l17/D_L17_00162350.inc"
};

u32 radial_ripple_vertex_counts[] DATA_SECTION(D_L17_001623C0) = {
#include "data_inc/l17/D_L17_001623C0.inc"
};

u32 radial_ripple_world_vertex_tables[] DATA_SECTION(D_L17_001623E0) = {
#include "data_inc/l17/D_L17_001623E0.inc"
};

u32 radial_ripple_scrolled_uv_tables[] DATA_SECTION(D_L17_001623E8) = {
#include "data_inc/l17/D_L17_001623E8.inc"
};

u32 radial_ripple_colour_tables DATA_SECTION(D_L17_001623F0) =
#include "data_inc/l17/D_L17_001623F0.inc"
    ;

u32 radial_ripple_alpha_1_fix DATA_SECTION(D_L17_001623F4) =
#include "data_inc/l17/D_L17_001623F4.inc"
    ;

char radial_ripple_effect_texture_id[4] DATA_SECTION(D_L17_001623F8) =
#include "data_inc/l17/D_L17_001623F8.inc"
    ;

char radial_ripple_vertex_alpha[4] DATA_SECTION(D_L17_001623FC) =
#include "data_inc/l17/D_L17_001623FC.inc"
    ;

float fleet_light_ring_wavelength DATA_SECTION(D_L17_00162400) =
#include "data_inc/l17/D_L17_00162400.inc"
    ;

float fleet_light_ring_wave_period DATA_SECTION(D_L17_00162404) =
#include "data_inc/l17/D_L17_00162404.inc"
    ;

float fleet_light_ring_wave_height DATA_SECTION(D_L17_00162408) =
#include "data_inc/l17/D_L17_00162408.inc"
    ;

float fleet_light_ring_uv_scroll_speed DATA_SECTION(D_L17_0016240C) =
#include "data_inc/l17/D_L17_0016240C.inc"
    ;

float radial_ripple_uv_scroll_factors[] DATA_SECTION(D_L17_00162410) = {
#include "data_inc/l17/D_L17_00162410.inc"
};

float shuttle_scale_far DATA_SECTION(D_L17_00162428) =
#include "data_inc/l17/D_L17_00162428.inc"
    ;

u32 shuttle_scale_near[] DATA_SECTION(D_L17_0016242C) = {
#include "data_inc/l17/D_L17_0016242C.inc"
};

u32 backdrop_scrolling_quad_color[] DATA_SECTION(D_L17_00162438) = {
#include "data_inc/l17/D_L17_00162438.inc"
};

float fleet_backdrop_beam_scroll_speeds[] DATA_SECTION(D_L17_00162440) = {
#include "data_inc/l17/D_L17_00162440.inc"
};

float fleet_backdrop_bend_length DATA_SECTION(D_L17_00162450) =
#include "data_inc/l17/D_L17_00162450.inc"
    ;

float fleet_backdrop_base_length DATA_SECTION(D_L17_00162454) =
#include "data_inc/l17/D_L17_00162454.inc"
    ;

u32 fleet_backdrop_length_divisor[] DATA_SECTION(D_L17_00162458) = {
#include "data_inc/l17/D_L17_00162458.inc"
};

float fleet_blarg_ship_shot_speed[] DATA_SECTION(D_L17_00162468) = {
#include "data_inc/l17/D_L17_00162468.inc"
};

u32 reflection_strip_pair0_vertex_counts[] DATA_SECTION(D_L17_00162470) = {
#include "data_inc/l17/D_L17_00162470.inc"
};

u32 reflection_strip_pair0_position_tables[] DATA_SECTION(D_L17_00162478) = {
#include "data_inc/l17/D_L17_00162478.inc"
};

u32 reflection_strip_pair0_unused_pair_tables[] DATA_SECTION(D_L17_00162480) = {
#include "data_inc/l17/D_L17_00162480.inc"
};

u32 reflection_strip_pair0_direction_tables[] DATA_SECTION(D_L17_00162488) = {
#include "data_inc/l17/D_L17_00162488.inc"
};

u32 reflection_strip_pair0_colour_tables[] DATA_SECTION(D_L17_00162490) = {
#include "data_inc/l17/D_L17_00162490.inc"
};

u32 reflection_strip0_vertex_counts[] DATA_SECTION(D_L17_001624A0) = {
#include "data_inc/l17/D_L17_001624A0.inc"
};

u32 reflection_strip0_position_tables[] DATA_SECTION(D_L17_001624C0) = {
#include "data_inc/l17/D_L17_001624C0.inc"
};

u32 reflection_strip0_unused_pair_tables[] DATA_SECTION(D_L17_001624C8) = {
#include "data_inc/l17/D_L17_001624C8.inc"
};

u32 reflection_strip0_direction_tables[] DATA_SECTION(D_L17_001624D0) = {
#include "data_inc/l17/D_L17_001624D0.inc"
};

u32 reflection_strip0_colour_tables[] DATA_SECTION(D_L17_001624D8) = {
#include "data_inc/l17/D_L17_001624D8.inc"
};
