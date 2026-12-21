/* Level 14 (Oltanis), its data records
   lit: 0x0015F000 to 0x001625A4
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L14_0015F000[] DATA_SECTION(D_L14_0015F000) = {
#include "data_inc/l14/D_L14_0015F000.inc"
};

u32 oltanis_camera_descriptors[] DATA_SECTION(D_L14_0015F050) = {
#include "data_inc/l14/D_L14_0015F050.inc"
};

char D_L14_0015F3C8[] DATA_SECTION(D_L14_0015F3C8) =
#include "data_inc/l14/D_L14_0015F3C8.inc"
    ;

char D_L14_0015F3D0[] DATA_SECTION(D_L14_0015F3D0) =
#include "data_inc/l14/D_L14_0015F3D0.inc"
    ;

char D_L14_0015F3D8[] DATA_SECTION(D_L14_0015F3D8) =
#include "data_inc/l14/D_L14_0015F3D8.inc"
    ;

char D_L14_0015F3E0[] DATA_SECTION(D_L14_0015F3E0) =
#include "data_inc/l14/D_L14_0015F3E0.inc"
    ;

u32 D_L14_0015F3E8[] DATA_SECTION(D_L14_0015F3E8) = {
#include "data_inc/l14/D_L14_0015F3E8.inc"
};

u32 path_camera_active[] DATA_SECTION(D_L14_0015F504) = {
#include "data_inc/l14/D_L14_0015F504.inc"
};

u32 oltanis_zero_vector[5] DATA_SECTION(D_L14_0015F660) = {0};

float oltanis_shown_help_message[] DATA_SECTION(D_L14_0015F674) = {
#include "data_inc/l14/D_L14_0015F674.inc"
};

u32 oltanis_game_mode[2] DATA_SECTION(D_L14_0015F6A8) = {0};

u32 oltanis_frame_count[23] DATA_SECTION(D_L14_0015F6B0) = {0};

u32 D_L14_0015F70C[3] DATA_SECTION(D_L14_0015F70C) = {0};

u32 oltanis_hero_fall_state_height[] DATA_SECTION(D_L14_0015F718) = {
#include "data_inc/l14/D_L14_0015F718.inc"
};

float oltanis_hero_double_tap_timer[] DATA_SECTION(D_L14_0015F758) = {
#include "data_inc/l14/D_L14_0015F758.inc"
};

u32 oltanis_look_stat_timer DATA_SECTION(D_L14_0015F768) = 0;

u32 l14_look_usage_event_count[] DATA_SECTION(D_L14_0015F76C) = {
#include "data_inc/l14/D_L14_0015F76C.inc"
};

u32 oltanis_hero_run_step_start_frames DATA_SECTION(D_L14_0015F7B8) =
#include "data_inc/l14/D_L14_0015F7B8.inc"
    ;

u32 l14_hero_run_start_frame[] DATA_SECTION(D_L14_0015F7BC) = {
#include "data_inc/l14/D_L14_0015F7BC.inc"
};

u32 oltanis_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L14_0015F7C8) = {
#include "data_inc/l14/D_L14_0015F7C8.inc"
};

u32 race_paths[] DATA_SECTION(D_L14_0015F7EC) = {
#include "data_inc/l14/D_L14_0015F7EC.inc"
};

char D_L14_0015FD88[16] DATA_SECTION(D_L14_0015FD88) =
#include "data_inc/l14/D_L14_0015FD88.inc"
    ;

char D_L14_0015FD98[16] DATA_SECTION(D_L14_0015FD98) =
#include "data_inc/l14/D_L14_0015FD98.inc"
    ;

char D_L14_0015FDA8[16] DATA_SECTION(D_L14_0015FDA8) =
#include "data_inc/l14/D_L14_0015FDA8.inc"
    ;

char D_L14_0015FDB8[16] DATA_SECTION(D_L14_0015FDB8) =
#include "data_inc/l14/D_L14_0015FDB8.inc"
    ;

char D_L14_0015FDC8[16] DATA_SECTION(D_L14_0015FDC8) =
#include "data_inc/l14/D_L14_0015FDC8.inc"
    ;

char D_L14_0015FDD8[16] DATA_SECTION(D_L14_0015FDD8) =
#include "data_inc/l14/D_L14_0015FDD8.inc"
    ;

char D_L14_0015FDE8[16] DATA_SECTION(D_L14_0015FDE8) =
#include "data_inc/l14/D_L14_0015FDE8.inc"
    ;

char D_L14_0015FDF8[16] DATA_SECTION(D_L14_0015FDF8) =
#include "data_inc/l14/D_L14_0015FDF8.inc"
    ;

char D_L14_0015FE08[16] DATA_SECTION(D_L14_0015FE08) =
#include "data_inc/l14/D_L14_0015FE08.inc"
    ;

char D_L14_0015FE18[16] DATA_SECTION(D_L14_0015FE18) =
#include "data_inc/l14/D_L14_0015FE18.inc"
    ;

char D_L14_0015FE28[16] DATA_SECTION(D_L14_0015FE28) =
#include "data_inc/l14/D_L14_0015FE28.inc"
    ;

char D_L14_0015FE38[16] DATA_SECTION(D_L14_0015FE38) =
#include "data_inc/l14/D_L14_0015FE38.inc"
    ;

char D_L14_0015FE48[16] DATA_SECTION(D_L14_0015FE48) =
#include "data_inc/l14/D_L14_0015FE48.inc"
    ;

char D_L14_0015FE58[16] DATA_SECTION(D_L14_0015FE58) =
#include "data_inc/l14/D_L14_0015FE58.inc"
    ;

char D_L14_0015FE68[16] DATA_SECTION(D_L14_0015FE68) =
#include "data_inc/l14/D_L14_0015FE68.inc"
    ;

char D_L14_0015FE78[16] DATA_SECTION(D_L14_0015FE78) =
#include "data_inc/l14/D_L14_0015FE78.inc"
    ;

char D_L14_0015FE88[16] DATA_SECTION(D_L14_0015FE88) =
#include "data_inc/l14/D_L14_0015FE88.inc"
    ;

char D_L14_0015FE98[16] DATA_SECTION(D_L14_0015FE98) =
#include "data_inc/l14/D_L14_0015FE98.inc"
    ;

u32 D_L14_0015FEA8[] DATA_SECTION(D_L14_0015FEA8) = {
#include "data_inc/l14/D_L14_0015FEA8.inc"
};

char D_L14_0015FF10[] DATA_SECTION(D_L14_0015FF10) =
#include "data_inc/l14/D_L14_0015FF10.inc"
    ;

char D_L14_0015FF18[16] DATA_SECTION(D_L14_0015FF18) =
#include "data_inc/l14/D_L14_0015FF18.inc"
    ;

char D_L14_0015FF28[16] DATA_SECTION(D_L14_0015FF28) =
#include "data_inc/l14/D_L14_0015FF28.inc"
    ;

char D_L14_0015FF38[16] DATA_SECTION(D_L14_0015FF38) =
#include "data_inc/l14/D_L14_0015FF38.inc"
    ;

char D_L14_0015FF48[16] DATA_SECTION(D_L14_0015FF48) =
#include "data_inc/l14/D_L14_0015FF48.inc"
    ;

char D_L14_0015FF58[16] DATA_SECTION(D_L14_0015FF58) =
#include "data_inc/l14/D_L14_0015FF58.inc"
    ;

char D_L14_0015FF68[16] DATA_SECTION(D_L14_0015FF68) =
#include "data_inc/l14/D_L14_0015FF68.inc"
    ;

char D_L14_0015FF78[16] DATA_SECTION(D_L14_0015FF78) =
#include "data_inc/l14/D_L14_0015FF78.inc"
    ;

char D_L14_0015FF88[16] DATA_SECTION(D_L14_0015FF88) =
#include "data_inc/l14/D_L14_0015FF88.inc"
    ;

char D_L14_0015FF98[16] DATA_SECTION(D_L14_0015FF98) =
#include "data_inc/l14/D_L14_0015FF98.inc"
    ;

char D_L14_0015FFA8[16] DATA_SECTION(D_L14_0015FFA8) =
#include "data_inc/l14/D_L14_0015FFA8.inc"
    ;

char D_L14_0015FFB8[16] DATA_SECTION(D_L14_0015FFB8) =
#include "data_inc/l14/D_L14_0015FFB8.inc"
    ;

char D_L14_0015FFC8[16] DATA_SECTION(D_L14_0015FFC8) =
#include "data_inc/l14/D_L14_0015FFC8.inc"
    ;

u32 D_L14_0015FFD8[] DATA_SECTION(D_L14_0015FFD8) = {
#include "data_inc/l14/D_L14_0015FFD8.inc"
};

u8 D_L14_00160000[] DATA_SECTION(D_L14_00160000) = {
#include "data_inc/l14/D_L14_00160000.inc"
};

u8 D_L14_00160005[] DATA_SECTION(D_L14_00160005) = {
#include "data_inc/l14/D_L14_00160005.inc"
};

char D_L14_00160012[4] DATA_SECTION(D_L14_00160012) =
#include "data_inc/l14/D_L14_00160012.inc"
    ;

u16 D_L14_00160016 DATA_SECTION(D_L14_00160016) = 0;

u8 D_L14_00160018[] DATA_SECTION(D_L14_00160018) = {
#include "data_inc/l14/D_L14_00160018.inc"
};

u8 D_L14_00160031[] DATA_SECTION(D_L14_00160031) = {
#include "data_inc/l14/D_L14_00160031.inc"
};

u32 D_L14_00160040[] DATA_SECTION(D_L14_00160040) = {
#include "data_inc/l14/D_L14_00160040.inc"
};

u32 oltanis_mobys DATA_SECTION(D_L14_00160098) = 0;

u32 floating_mine_respawn_address_limit[6] DATA_SECTION(D_L14_0016009C) = {0};

u32 moby_group_index_limit[] DATA_SECTION(D_L14_001600B4) = {
#include "data_inc/l14/D_L14_001600B4.inc"
};

u32 l14_cuboids[] DATA_SECTION(D_L14_001601AC) = {
#include "data_inc/l14/D_L14_001601AC.inc"
};

char D_L14_001601F8[8] DATA_SECTION(D_L14_001601F8) =
#include "data_inc/l14/D_L14_001601F8.inc"
    ;

u32 D_L14_00160200[] DATA_SECTION(D_L14_00160200) = {
#include "data_inc/l14/D_L14_00160200.inc"
};

u32 D_L14_00160368[2] DATA_SECTION(D_L14_00160368) = {0};

u32 D_L14_00160370[4] DATA_SECTION(D_L14_00160370) = {0};

u32 D_L14_00160380[] DATA_SECTION(D_L14_00160380) = {
#include "data_inc/l14/D_L14_00160380.inc"
};

u32 D_L14_001604CC[] DATA_SECTION(D_L14_001604CC) = {
#include "data_inc/l14/D_L14_001604CC.inc"
};

char D_L14_00160750[16] DATA_SECTION(D_L14_00160750) =
#include "data_inc/l14/D_L14_00160750.inc"
    ;

char D_L14_00160760[16] DATA_SECTION(D_L14_00160760) =
#include "data_inc/l14/D_L14_00160760.inc"
    ;

char D_L14_00160770[16] DATA_SECTION(D_L14_00160770) =
#include "data_inc/l14/D_L14_00160770.inc"
    ;

char D_L14_00160780[16] DATA_SECTION(D_L14_00160780) =
#include "data_inc/l14/D_L14_00160780.inc"
    ;

char D_L14_00160790[] DATA_SECTION(D_L14_00160790) =
#include "data_inc/l14/D_L14_00160790.inc"
    ;

char D_L14_001607A0[16] DATA_SECTION(D_L14_001607A0) =
#include "data_inc/l14/D_L14_001607A0.inc"
    ;

char D_L14_001607B0[16] DATA_SECTION(D_L14_001607B0) =
#include "data_inc/l14/D_L14_001607B0.inc"
    ;

char D_L14_001607C0[16] DATA_SECTION(D_L14_001607C0) =
#include "data_inc/l14/D_L14_001607C0.inc"
    ;

char D_L14_001607D0[16] DATA_SECTION(D_L14_001607D0) =
#include "data_inc/l14/D_L14_001607D0.inc"
    ;

u32 D_L14_001607E0[] DATA_SECTION(D_L14_001607E0) = {
#include "data_inc/l14/D_L14_001607E0.inc"
};

char D_L14_00160CC8[8] DATA_SECTION(D_L14_00160CC8) =
#include "data_inc/l14/D_L14_00160CC8.inc"
    ;

u32 D_L14_00160CD0[] DATA_SECTION(D_L14_00160CD0) = {
#include "data_inc/l14/D_L14_00160CD0.inc"
};

char D_L14_00160CE0[8] DATA_SECTION(D_L14_00160CE0) =
#include "data_inc/l14/D_L14_00160CE0.inc"
    ;

char D_L14_00160CE8[8] DATA_SECTION(D_L14_00160CE8) =
#include "data_inc/l14/D_L14_00160CE8.inc"
    ;

char D_L14_00160CF0[] DATA_SECTION(D_L14_00160CF0) =
#include "data_inc/l14/D_L14_00160CF0.inc"
    ;

u32 D_L14_00160CF8[] DATA_SECTION(D_L14_00160CF8) = {
#include "data_inc/l14/D_L14_00160CF8.inc"
};

char D_L14_00160D10[8] DATA_SECTION(D_L14_00160D10) =
#include "data_inc/l14/D_L14_00160D10.inc"
    ;

char D_L14_00160D18[8] DATA_SECTION(D_L14_00160D18) =
#include "data_inc/l14/D_L14_00160D18.inc"
    ;

char D_L14_00160D20[8] DATA_SECTION(D_L14_00160D20) =
#include "data_inc/l14/D_L14_00160D20.inc"
    ;

char D_L14_00160D28[8] DATA_SECTION(D_L14_00160D28) =
#include "data_inc/l14/D_L14_00160D28.inc"
    ;

char D_L14_00160D30[8] DATA_SECTION(D_L14_00160D30) =
#include "data_inc/l14/D_L14_00160D30.inc"
    ;

char D_L14_00160D38[8] DATA_SECTION(D_L14_00160D38) =
#include "data_inc/l14/D_L14_00160D38.inc"
    ;

char D_L14_00160D40[] DATA_SECTION(D_L14_00160D40) =
#include "data_inc/l14/D_L14_00160D40.inc"
    ;

u32 D_L14_00160D48[] DATA_SECTION(D_L14_00160D48) = {
#include "data_inc/l14/D_L14_00160D48.inc"
};

u32 D_L14_00160D60[] DATA_SECTION(D_L14_00160D60) = {
#include "data_inc/l14/D_L14_00160D60.inc"
};

char D_L14_00160D70[8] DATA_SECTION(D_L14_00160D70) =
#include "data_inc/l14/D_L14_00160D70.inc"
    ;

u32 D_L14_00160D78[] DATA_SECTION(D_L14_00160D78) = {
#include "data_inc/l14/D_L14_00160D78.inc"
};

char D_L14_00160D90[8] DATA_SECTION(D_L14_00160D90) =
#include "data_inc/l14/D_L14_00160D90.inc"
    ;

u32 D_L14_00160D98[] DATA_SECTION(D_L14_00160D98) = {
#include "data_inc/l14/D_L14_00160D98.inc"
};

u32 D_L14_00160DA8[] DATA_SECTION(D_L14_00160DA8) = {
#include "data_inc/l14/D_L14_00160DA8.inc"
};

char D_L14_00160DB8[8] DATA_SECTION(D_L14_00160DB8) =
#include "data_inc/l14/D_L14_00160DB8.inc"
    ;

u32 D_L14_00160DC0[] DATA_SECTION(D_L14_00160DC0) = {
#include "data_inc/l14/D_L14_00160DC0.inc"
};

u32 D_L14_00160DD8[2] DATA_SECTION(D_L14_00160DD8) = {0};

char D_L14_00160DE0[8] DATA_SECTION(D_L14_00160DE0) =
#include "data_inc/l14/D_L14_00160DE0.inc"
    ;

u32 D_L14_00160DE8[] DATA_SECTION(D_L14_00160DE8) = {
#include "data_inc/l14/D_L14_00160DE8.inc"
};

char D_L14_00160E00[16] DATA_SECTION(D_L14_00160E00) =
#include "data_inc/l14/D_L14_00160E00.inc"
    ;

char D_L14_00160E10[16] DATA_SECTION(D_L14_00160E10) =
#include "data_inc/l14/D_L14_00160E10.inc"
    ;

char D_L14_00160E20[16] DATA_SECTION(D_L14_00160E20) =
#include "data_inc/l14/D_L14_00160E20.inc"
    ;

char D_L14_00160E30[16] DATA_SECTION(D_L14_00160E30) =
#include "data_inc/l14/D_L14_00160E30.inc"
    ;

char D_L14_00160E40[16] DATA_SECTION(D_L14_00160E40) =
#include "data_inc/l14/D_L14_00160E40.inc"
    ;

char D_L14_00160E50[16] DATA_SECTION(D_L14_00160E50) =
#include "data_inc/l14/D_L14_00160E50.inc"
    ;

char D_L14_00160E60[16] DATA_SECTION(D_L14_00160E60) =
#include "data_inc/l14/D_L14_00160E60.inc"
    ;

char D_L14_00160E70[16] DATA_SECTION(D_L14_00160E70) =
#include "data_inc/l14/D_L14_00160E70.inc"
    ;

char D_L14_00160E80[16] DATA_SECTION(D_L14_00160E80) =
#include "data_inc/l14/D_L14_00160E80.inc"
    ;

char D_L14_00160E90[16] DATA_SECTION(D_L14_00160E90) =
#include "data_inc/l14/D_L14_00160E90.inc"
    ;

char D_L14_00160EA0[16] DATA_SECTION(D_L14_00160EA0) =
#include "data_inc/l14/D_L14_00160EA0.inc"
    ;

char D_L14_00160EB0[16] DATA_SECTION(D_L14_00160EB0) =
#include "data_inc/l14/D_L14_00160EB0.inc"
    ;

char D_L14_00160EC0[16] DATA_SECTION(D_L14_00160EC0) =
#include "data_inc/l14/D_L14_00160EC0.inc"
    ;

char D_L14_00160ED0[16] DATA_SECTION(D_L14_00160ED0) =
#include "data_inc/l14/D_L14_00160ED0.inc"
    ;

char D_L14_00160EE0[16] DATA_SECTION(D_L14_00160EE0) =
#include "data_inc/l14/D_L14_00160EE0.inc"
    ;

char D_L14_00160EF0[16] DATA_SECTION(D_L14_00160EF0) =
#include "data_inc/l14/D_L14_00160EF0.inc"
    ;

char D_L14_00160F00[8] DATA_SECTION(D_L14_00160F00) =
#include "data_inc/l14/D_L14_00160F00.inc"
    ;

char D_L14_00160F08[] DATA_SECTION(D_L14_00160F08) =
#include "data_inc/l14/D_L14_00160F08.inc"
    ;

char D_L14_00160F18[] DATA_SECTION(D_L14_00160F18) =
#include "data_inc/l14/D_L14_00160F18.inc"
    ;

char D_L14_00160F20[16] DATA_SECTION(D_L14_00160F20) =
#include "data_inc/l14/D_L14_00160F20.inc"
    ;

char D_L14_00160F30[8] DATA_SECTION(D_L14_00160F30) =
#include "data_inc/l14/D_L14_00160F30.inc"
    ;

char D_L14_00160F38[8] DATA_SECTION(D_L14_00160F38) =
#include "data_inc/l14/D_L14_00160F38.inc"
    ;

char D_L14_00160F40[8] DATA_SECTION(D_L14_00160F40) =
#include "data_inc/l14/D_L14_00160F40.inc"
    ;

u32 D_L14_00160F48[] DATA_SECTION(D_L14_00160F48) = {
#include "data_inc/l14/D_L14_00160F48.inc"
};

char D_L14_00160F60[8] DATA_SECTION(D_L14_00160F60) =
#include "data_inc/l14/D_L14_00160F60.inc"
    ;

u32 D_L14_00160F68[] DATA_SECTION(D_L14_00160F68) = {
#include "data_inc/l14/D_L14_00160F68.inc"
};

float interceptor_cull_radius DATA_SECTION(D_L14_00161464) =
#include "data_inc/l14/D_L14_00161464.inc"
    ;

float l14_blarg_heavy_interceptor_path_easing_error_gain DATA_SECTION(D_L14_00161468) =
#include "data_inc/l14/D_L14_00161468.inc"
    ;

float l14_blarg_heavy_interceptor_path_easing_damping_coefficient DATA_SECTION(D_L14_0016146C) =
#include "data_inc/l14/D_L14_0016146C.inc"
    ;

float interceptor_bob_height DATA_SECTION(D_L14_00161470) =
#include "data_inc/l14/D_L14_00161470.inc"
    ;

float interceptor_bob_rate DATA_SECTION(D_L14_00161474) =
#include "data_inc/l14/D_L14_00161474.inc"
    ;

float interceptor_wobble_amount DATA_SECTION(D_L14_00161478) =
#include "data_inc/l14/D_L14_00161478.inc"
    ;

float interceptor_wobble_rate_a DATA_SECTION(D_L14_0016147C) =
#include "data_inc/l14/D_L14_0016147C.inc"
    ;

float interceptor_wobble_rate_b DATA_SECTION(D_L14_00161480) =
#include "data_inc/l14/D_L14_00161480.inc"
    ;

u32 interceptor_heading_change_interval DATA_SECTION(D_L14_00161484) =
#include "data_inc/l14/D_L14_00161484.inc"
    ;

float interceptor_heading_change_angle DATA_SECTION(D_L14_00161488) =
#include "data_inc/l14/D_L14_00161488.inc"
    ;

float interceptor_heading_stiffness DATA_SECTION(D_L14_0016148C) =
#include "data_inc/l14/D_L14_0016148C.inc"
    ;

float interceptor_heading_damping DATA_SECTION(D_L14_00161490) =
#include "data_inc/l14/D_L14_00161490.inc"
    ;

float interceptor_heading_max_rate DATA_SECTION(D_L14_00161494) =
#include "data_inc/l14/D_L14_00161494.inc"
    ;

char blarg_heavy_interceptor_target_tracking_duration_frames_gp[4] DATA_SECTION(D_L14_00161498) =
#include "data_inc/l14/D_L14_00161498.inc"
    ;

char blarg_heavy_interceptor_death_fall_duration_frames_gp[4] DATA_SECTION(D_L14_0016149C) =
#include "data_inc/l14/D_L14_0016149C.inc"
    ;

float blarg_heavy_interceptor_death_launch_vector_magnitude_range_start_gp DATA_SECTION(D_L14_001614A0) =
#include "data_inc/l14/D_L14_001614A0.inc"
    ;

float blarg_heavy_interceptor_death_launch_vector_magnitude_range_end_gp DATA_SECTION(D_L14_001614A4) =
#include "data_inc/l14/D_L14_001614A4.inc"
    ;

float blarg_heavy_interceptor_death_launch_vertical_velocity_range_start_gp DATA_SECTION(D_L14_001614A8) =
#include "data_inc/l14/D_L14_001614A8.inc"
    ;

float blarg_heavy_interceptor_death_launch_vertical_velocity_range_end_gp DATA_SECTION(D_L14_001614AC) =
#include "data_inc/l14/D_L14_001614AC.inc"
    ;

float blarg_heavy_interceptor_death_fall_gravity_gp DATA_SECTION(D_L14_001614B0) =
#include "data_inc/l14/D_L14_001614B0.inc"
    ;

float blarg_heavy_interceptor_death_fall_velocity_retention_factor_gp DATA_SECTION(D_L14_001614B4) =
#include "data_inc/l14/D_L14_001614B4.inc"
    ;

float blarg_heavy_interceptor_death_fall_horizontal_drag_speed_threshold_gp DATA_SECTION(D_L14_001614B8) =
#include "data_inc/l14/D_L14_001614B8.inc"
    ;

float blarg_heavy_interceptor_group_wait_return_path_traversal_speed_gp DATA_SECTION(D_L14_001614BC) =
#include "data_inc/l14/D_L14_001614BC.inc"
    ;

float blarg_heavy_interceptor_group_wait_return_path_position_easing_factor_gp DATA_SECTION(D_L14_001614C0) =
#include "data_inc/l14/D_L14_001614C0.inc"
    ;

float blarg_heavy_interceptor_return_path_position_damping_coefficient_gp DATA_SECTION(D_L14_001614C4) =
#include "data_inc/l14/D_L14_001614C4.inc"
    ;

char blarg_heavy_interceptor_patrol_glow_red_gp[4] DATA_SECTION(D_L14_001614C8) =
#include "data_inc/l14/D_L14_001614C8.inc"
    ;

char blarg_heavy_interceptor_patrol_glow_green_gp[4] DATA_SECTION(D_L14_001614CC) =
#include "data_inc/l14/D_L14_001614CC.inc"
    ;

char blarg_heavy_interceptor_patrol_glow_blue_gp[4] DATA_SECTION(D_L14_001614D0) =
#include "data_inc/l14/D_L14_001614D0.inc"
    ;

char blarg_heavy_interceptor_tracking_and_group_wait_glow_red_gp[4] DATA_SECTION(D_L14_001614D4) =
#include "data_inc/l14/D_L14_001614D4.inc"
    ;

char blarg_heavy_interceptor_tracking_and_group_wait_glow_green_gp[4] DATA_SECTION(D_L14_001614D8) =
#include "data_inc/l14/D_L14_001614D8.inc"
    ;

u32 blarg_heavy_interceptor_tracking_and_group_wait_glow_blue_gp DATA_SECTION(D_L14_001614DC) = 0;

u32 interceptor_ring_vertex_count[] DATA_SECTION(D_L14_001614E0) = {
#include "data_inc/l14/D_L14_001614E0.inc"
};

float interceptor_beam_offset DATA_SECTION(D_L14_001614FC) =
#include "data_inc/l14/D_L14_001614FC.inc"
    ;

float interceptor_beam_offset_step DATA_SECTION(D_L14_00161500) =
#include "data_inc/l14/D_L14_00161500.inc"
    ;

float interceptor_beam_quad_size DATA_SECTION(D_L14_00161504) =
#include "data_inc/l14/D_L14_00161504.inc"
    ;

float interceptor_beam_quad_size_step DATA_SECTION(D_L14_00161508) =
#include "data_inc/l14/D_L14_00161508.inc"
    ;

u32 interceptor_beam_r DATA_SECTION(D_L14_0016150C) =
#include "data_inc/l14/D_L14_0016150C.inc"
    ;

char interceptor_beam_g[4] DATA_SECTION(D_L14_00161510) =
#include "data_inc/l14/D_L14_00161510.inc"
    ;

char interceptor_beam_b[4] DATA_SECTION(D_L14_00161514) =
#include "data_inc/l14/D_L14_00161514.inc"
    ;

char interceptor_beam_a[4] DATA_SECTION(D_L14_00161518) =
#include "data_inc/l14/D_L14_00161518.inc"
    ;

u32 interceptor_beam_r_fade DATA_SECTION(D_L14_0016151C) = 0;

u32 interceptor_beam_g_fade DATA_SECTION(D_L14_00161520) =
#include "data_inc/l14/D_L14_00161520.inc"
    ;

u32 interceptor_beam_b_fade DATA_SECTION(D_L14_00161524) =
#include "data_inc/l14/D_L14_00161524.inc"
    ;

u32 interceptor_beam_a_fade[] DATA_SECTION(D_L14_00161528) = {
#include "data_inc/l14/D_L14_00161528.inc"
};

float interceptor_glow_size DATA_SECTION(D_L14_0016153C) =
#include "data_inc/l14/D_L14_0016153C.inc"
    ;

float interceptor_glow_forward_offset DATA_SECTION(D_L14_00161540) =
#include "data_inc/l14/D_L14_00161540.inc"
    ;

float blarg_heavy_interceptor_glow_minimum_camera_separation_gp DATA_SECTION(D_L14_00161544) =
#include "data_inc/l14/D_L14_00161544.inc"
    ;

float blarg_heavy_interceptor_camera_pulled_glow_default_color_gp[] DATA_SECTION(D_L14_00161548) = {
#include "data_inc/l14/D_L14_00161548.inc"
};

float plasmabot_nozzle_bone_x_offset_gp DATA_SECTION(D_L14_00161570) =
#include "data_inc/l14/D_L14_00161570.inc"
    ;

float plasmabot_green_glow_camera_offset DATA_SECTION(D_L14_00161574) =
#include "data_inc/l14/D_L14_00161574.inc"
    ;

float plasmabot_beam_bone_x_offset_gp DATA_SECTION(D_L14_00161578) =
#include "data_inc/l14/D_L14_00161578.inc"
    ;

float plasmabot_beam_endpoint_bone_y_offset_gp DATA_SECTION(D_L14_0016157C) =
#include "data_inc/l14/D_L14_0016157C.inc"
    ;

float plasmabot_beam_bone_z_offset_gp DATA_SECTION(D_L14_00161580) =
#include "data_inc/l14/D_L14_00161580.inc"
    ;

float plasmabot_red_glow_camera_offset DATA_SECTION(D_L14_00161584) =
#include "data_inc/l14/D_L14_00161584.inc"
    ;

float plasmabot_red_glow_size DATA_SECTION(D_L14_00161588) =
#include "data_inc/l14/D_L14_00161588.inc"
    ;

float plasmabot_target_range DATA_SECTION(D_L14_0016158C) =
#include "data_inc/l14/D_L14_0016158C.inc"
    ;

float plasmabot_knockback_lift_factor[] DATA_SECTION(D_L14_00161590) = {
#include "data_inc/l14/D_L14_00161590.inc"
};

float plasmabot_path_speed DATA_SECTION(D_L14_001615A0) =
#include "data_inc/l14/D_L14_001615A0.inc"
    ;

float plasmabot_planar_drag DATA_SECTION(D_L14_001615A4) =
#include "data_inc/l14/D_L14_001615A4.inc"
    ;

char plasmabot_beam_cooldown_frames[4] DATA_SECTION(D_L14_001615A8) =
#include "data_inc/l14/D_L14_001615A8.inc"
    ;

float l14_plasmabot_beam_trace_endpoint_distance DATA_SECTION(D_L14_001615AC) =
#include "data_inc/l14/D_L14_001615AC.inc"
    ;

float l14_plasmabot_aim_sweep_half_angle DATA_SECTION(D_L14_001615B0) =
#include "data_inc/l14/D_L14_001615B0.inc"
    ;

char l14_plasmabot_aim_sweep_duration_frames[4] DATA_SECTION(D_L14_001615B4) =
#include "data_inc/l14/D_L14_001615B4.inc"
    ;

char plasmabot_path_traversal_delay_frames[4] DATA_SECTION(D_L14_001615B8) =
#include "data_inc/l14/D_L14_001615B8.inc"
    ;

float l14_plasmabot_beam_origin_offset_distance DATA_SECTION(D_L14_001615BC) =
#include "data_inc/l14/D_L14_001615BC.inc"
    ;

float plasmabot_glow_quad_size DATA_SECTION(D_L14_001615C0) =
#include "data_inc/l14/D_L14_001615C0.inc"
    ;

float plasmabot_glow_camera_pull DATA_SECTION(D_L14_001615C4) =
#include "data_inc/l14/D_L14_001615C4.inc"
    ;

float plasmabot_glow_camera_margin DATA_SECTION(D_L14_001615C8) =
#include "data_inc/l14/D_L14_001615C8.inc"
    ;

u32 plasmabot_glow_color DATA_SECTION(D_L14_001615CC) =
#include "data_inc/l14/D_L14_001615CC.inc"
    ;

float machinegun_turret_retraction_depth_gp DATA_SECTION(D_L14_001615D0) =
#include "data_inc/l14/D_L14_001615D0.inc"
    ;

char machinegun_turret_rise_time[4] DATA_SECTION(D_L14_001615D4) =
#include "data_inc/l14/D_L14_001615D4.inc"
    ;

float machinegun_turret_rise_anim_scale DATA_SECTION(D_L14_001615D8) =
#include "data_inc/l14/D_L14_001615D8.inc"
    ;

float machinegun_turret_aiming_phase_increment_gp[] DATA_SECTION(D_L14_001615DC) = {
#include "data_inc/l14/D_L14_001615DC.inc"
};

float machinegun_turret_bolt_launch_vector_magnitude_gp DATA_SECTION(D_L14_001615E4) =
#include "data_inc/l14/D_L14_001615E4.inc"
    ;

float machinegun_turret_center_bolt_spawn_base_offset_magnitude_gp DATA_SECTION(D_L14_001615E8) =
#include "data_inc/l14/D_L14_001615E8.inc"
    ;

float machinegun_turret_off_center_bolt_spawn_base_offset_magnitude_gp DATA_SECTION(D_L14_001615EC) =
#include "data_inc/l14/D_L14_001615EC.inc"
    ;

float machinegun_turret_bolt_spawn_launch_axis_offset_magnitude_gp DATA_SECTION(D_L14_001615F0) =
#include "data_inc/l14/D_L14_001615F0.inc"
    ;

float machinegun_turret_bolt_spawn_symmetric_offset_magnitude_gp DATA_SECTION(D_L14_001615F4) =
#include "data_inc/l14/D_L14_001615F4.inc"
    ;

u32 machinegun_turret_firing_cadence_divisor_gp DATA_SECTION(D_L14_001615F8) =
#include "data_inc/l14/D_L14_001615F8.inc"
    ;

u32 machinegun_turret_target_wait_timeout_frames_gp DATA_SECTION(D_L14_001615FC) =
#include "data_inc/l14/D_L14_001615FC.inc"
    ;

float minibomber_vertical_oscillation_amplitude_gp DATA_SECTION(D_L14_00161600) =
#include "data_inc/l14/D_L14_00161600.inc"
    ;

float minibomber_vertical_oscillation_phase_increment_target_gp DATA_SECTION(D_L14_00161604) =
#include "data_inc/l14/D_L14_00161604.inc"
    ;

float minibomber_tilt_amount DATA_SECTION(D_L14_00161608) =
#include "data_inc/l14/D_L14_00161608.inc"
    ;

float minibomber_rotation_oscillation_first_phase_increment_gp DATA_SECTION(D_L14_0016160C) =
#include "data_inc/l14/D_L14_0016160C.inc"
    ;

float minibomber_rotation_oscillation_second_phase_increment_gp DATA_SECTION(D_L14_00161610) =
#include "data_inc/l14/D_L14_00161610.inc"
    ;

float minibomber_intro_exit_path_step_distance_gp DATA_SECTION(D_L14_00161614) =
#include "data_inc/l14/D_L14_00161614.inc"
    ;

float minibomber_traversal_path_step_distance_gp DATA_SECTION(D_L14_00161618) =
#include "data_inc/l14/D_L14_00161618.inc"
    ;

float minibomber_retrace_path_step_distance_gp[] DATA_SECTION(D_L14_0016161C) = {
#include "data_inc/l14/D_L14_0016161C.inc"
};

u32 minibomber_bomb_aim_duration_frames DATA_SECTION(D_L14_00161624) =
#include "data_inc/l14/D_L14_00161624.inc"
    ;

char minibomber_aim_return_duration_frames[4] DATA_SECTION(D_L14_00161628) =
#include "data_inc/l14/D_L14_00161628.inc"
    ;

char minibomber_bomb_flight_duration_frames[4] DATA_SECTION(D_L14_0016162C) =
#include "data_inc/l14/D_L14_0016162C.inc"
    ;

float minibomber_bomb_gravity DATA_SECTION(D_L14_00161630) =
#include "data_inc/l14/D_L14_00161630.inc"
    ;

char minibomber_bomb_initial_fade_timer_frames[4] DATA_SECTION(D_L14_00161634) =
#include "data_inc/l14/D_L14_00161634.inc"
    ;

float minibomber_path_traversal_trigger_distance DATA_SECTION(D_L14_00161638) =
#include "data_inc/l14/D_L14_00161638.inc"
    ;

float minibomber_intro_exit_position_error_gain_gp DATA_SECTION(D_L14_0016163C) =
#include "data_inc/l14/D_L14_0016163C.inc"
    ;

float minibomber_position_velocity_damping_gp DATA_SECTION(D_L14_00161640) =
#include "data_inc/l14/D_L14_00161640.inc"
    ;

u32 minibomber_position_snap_threshold_scale_gp DATA_SECTION(D_L14_00161644) = 0;

float minibomber_intro_exit_heading_error_gain_gp DATA_SECTION(D_L14_00161648) =
#include "data_inc/l14/D_L14_00161648.inc"
    ;

float minibomber_heading_velocity_damping_gp DATA_SECTION(D_L14_0016164C) =
#include "data_inc/l14/D_L14_0016164C.inc"
    ;

u32 minibomber_heading_velocity_limit_gp DATA_SECTION(D_L14_00161650) = 0;

float minibomber_retrace_and_traversal_position_error_gain_gp DATA_SECTION(D_L14_00161654) =
#include "data_inc/l14/D_L14_00161654.inc"
    ;

u32 minibomber_retrace_and_traversal_heading_error_gain_gp[] DATA_SECTION(D_L14_00161658) = {
#include "data_inc/l14/D_L14_00161658.inc"
};

float flying_debris_gravity DATA_SECTION(D_L14_001616A0) =
#include "data_inc/l14/D_L14_001616A0.inc"
    ;

float flying_debris_drag DATA_SECTION(D_L14_001616A4) =
#include "data_inc/l14/D_L14_001616A4.inc"
    ;

u32 flying_debris_min_speed[] DATA_SECTION(D_L14_001616A8) = {
#include "data_inc/l14/D_L14_001616A8.inc"
};

float D_L14_00161A3C DATA_SECTION(D_L14_00161A3C) =
#include "data_inc/l14/D_L14_00161A3C.inc"
    ;

u32 D_L14_00161A40 DATA_SECTION(D_L14_00161A40) =
#include "data_inc/l14/D_L14_00161A40.inc"
    ;

u32 D_L14_00161A44 DATA_SECTION(D_L14_00161A44) =
#include "data_inc/l14/D_L14_00161A44.inc"
    ;

u32 D_L14_00161A48 DATA_SECTION(D_L14_00161A48) =
#include "data_inc/l14/D_L14_00161A48.inc"
    ;

u32 D_L14_00161A4C DATA_SECTION(D_L14_00161A4C) = 0;

float D_L14_00161A50 DATA_SECTION(D_L14_00161A50) =
#include "data_inc/l14/D_L14_00161A50.inc"
    ;

float D_L14_00161A54 DATA_SECTION(D_L14_00161A54) =
#include "data_inc/l14/D_L14_00161A54.inc"
    ;

u32 D_L14_00161A58[] DATA_SECTION(D_L14_00161A58) = {
#include "data_inc/l14/D_L14_00161A58.inc"
};

char D_L14_00161AFC[4] DATA_SECTION(D_L14_00161AFC) =
#include "data_inc/l14/D_L14_00161AFC.inc"
    ;

float l14_racer_path_follow_speed DATA_SECTION(D_L14_00161B00) =
#include "data_inc/l14/D_L14_00161B00.inc"
    ;

char level14_racer_path_follow_initial_timer_frames_gp[4] DATA_SECTION(D_L14_00161B04) =
#include "data_inc/l14/D_L14_00161B04.inc"
    ;

float racer_path_lead_distance_gp DATA_SECTION(D_L14_00161B08) =
#include "data_inc/l14/D_L14_00161B08.inc"
    ;

u32 l14_racer_weapon_aim_duration_frames DATA_SECTION(D_L14_00161B0C) =
#include "data_inc/l14/D_L14_00161B0C.inc"
    ;

float weapon_aim_final_path_step DATA_SECTION(D_L14_00161B10) =
#include "data_inc/l14/D_L14_00161B10.inc"
    ;

float muzzle_flash_joint_axis_offset DATA_SECTION(D_L14_00161B14) =
#include "data_inc/l14/D_L14_00161B14.inc"
    ;

float muzzle_flash_particle_full_blend_endpoint DATA_SECTION(D_L14_00161B18) =
#include "data_inc/l14/D_L14_00161B18.inc"
    ;

float muzzle_light_full_blend_position_w DATA_SECTION(D_L14_00161B1C) =
#include "data_inc/l14/D_L14_00161B1C.inc"
    ;

float muzzle_light_color_component_x DATA_SECTION(D_L14_00161B20) =
#include "data_inc/l14/D_L14_00161B20.inc"
    ;

float muzzle_light_color_component_y DATA_SECTION(D_L14_00161B24) =
#include "data_inc/l14/D_L14_00161B24.inc"
    ;

float muzzle_light_color_component_z DATA_SECTION(D_L14_00161B28) =
#include "data_inc/l14/D_L14_00161B28.inc"
    ;

float level14_racer_exit_debris_path_initialization_scale_gp DATA_SECTION(D_L14_00161B2C) =
#include "data_inc/l14/D_L14_00161B2C.inc"
    ;

u32 joint_effect_light_range[] DATA_SECTION(D_L14_00161B30) = {
#include "data_inc/l14/D_L14_00161B30.inc"
};

float unused_platform_tilt_argument DATA_SECTION(D_L14_00161BCC) =
#include "data_inc/l14/D_L14_00161BCC.inc"
    ;

float platform_max_tilt_degrees DATA_SECTION(D_L14_00161BD0) =
#include "data_inc/l14/D_L14_00161BD0.inc"
    ;

float platform_tilt_direction_z_offset DATA_SECTION(D_L14_00161BD4) =
#include "data_inc/l14/D_L14_00161BD4.inc"
    ;

float plasmabot_debris_min_speed DATA_SECTION(D_L14_00161BD8) =
#include "data_inc/l14/D_L14_00161BD8.inc"
    ;

float plasmabot_debris_max_speed DATA_SECTION(D_L14_00161BDC) =
#include "data_inc/l14/D_L14_00161BDC.inc"
    ;

float plasmabot_debris_min_spin DATA_SECTION(D_L14_00161BE0) =
#include "data_inc/l14/D_L14_00161BE0.inc"
    ;

float plasmabot_debris_max_spin DATA_SECTION(D_L14_00161BE4) =
#include "data_inc/l14/D_L14_00161BE4.inc"
    ;

float spinning_debris_gravity DATA_SECTION(D_L14_00161BE8) =
#include "data_inc/l14/D_L14_00161BE8.inc"
    ;

float spinning_debris_drag DATA_SECTION(D_L14_00161BEC) =
#include "data_inc/l14/D_L14_00161BEC.inc"
    ;

float spinning_debris_drag_min_speed[] DATA_SECTION(D_L14_00161BF0) = {
#include "data_inc/l14/D_L14_00161BF0.inc"
};

float path_debris_min_speed DATA_SECTION(D_L14_00161C00) =
#include "data_inc/l14/D_L14_00161C00.inc"
    ;

float path_debris_max_speed DATA_SECTION(D_L14_00161C04) =
#include "data_inc/l14/D_L14_00161C04.inc"
    ;

float path_debris_min_spin DATA_SECTION(D_L14_00161C08) =
#include "data_inc/l14/D_L14_00161C08.inc"
    ;

float path_debris_max_spin DATA_SECTION(D_L14_00161C0C) =
#include "data_inc/l14/D_L14_00161C0C.inc"
    ;

float path_debris_gravity DATA_SECTION(D_L14_00161C10) =
#include "data_inc/l14/D_L14_00161C10.inc"
    ;

float path_debris_drag DATA_SECTION(D_L14_00161C14) =
#include "data_inc/l14/D_L14_00161C14.inc"
    ;

u32 path_debris_drag_min_speed[] DATA_SECTION(D_L14_00161C18) = {
#include "data_inc/l14/D_L14_00161C18.inc"
};

float path_lift_hero_pull_speed DATA_SECTION(D_L14_00161C58) =
#include "data_inc/l14/D_L14_00161C58.inc"
    ;

char path_lift_board_time[4] DATA_SECTION(D_L14_00161C5C) =
#include "data_inc/l14/D_L14_00161C5C.inc"
    ;

u32 path_lift_leave_time[] DATA_SECTION(D_L14_00161C60) = {
#include "data_inc/l14/D_L14_00161C60.inc"
};

u32 wind_push_linger_time DATA_SECTION(D_L14_00161CD4) =
#include "data_inc/l14/D_L14_00161CD4.inc"
    ;

float wind_drift_speed DATA_SECTION(D_L14_00161CD8) =
#include "data_inc/l14/D_L14_00161CD8.inc"
    ;

u32 wind_spark_color DATA_SECTION(D_L14_00161CDC) =
#include "data_inc/l14/D_L14_00161CDC.inc"
    ;

u32 wind_spark_max_alpha[] DATA_SECTION(D_L14_00161CE0) = {
#include "data_inc/l14/D_L14_00161CE0.inc"
};

u32 wind_spark_fade_ticks DATA_SECTION(D_L14_00161CFC) =
#include "data_inc/l14/D_L14_00161CFC.inc"
    ;

u32 wind_spark_speed_min DATA_SECTION(D_L14_00161D00) =
#include "data_inc/l14/D_L14_00161D00.inc"
    ;

char wind_spark_speed_max[4] DATA_SECTION(D_L14_00161D04) =
#include "data_inc/l14/D_L14_00161D04.inc"
    ;

float wind_spark_size_min DATA_SECTION(D_L14_00161D08) =
#include "data_inc/l14/D_L14_00161D08.inc"
    ;

float wind_spark_size_max[] DATA_SECTION(D_L14_00161D0C) = {
#include "data_inc/l14/D_L14_00161D0C.inc"
};

float looping_path_moby_speed DATA_SECTION(D_L14_00161D14) =
#include "data_inc/l14/D_L14_00161D14.inc"
    ;

u32 looping_path_moby_pulse_speed[] DATA_SECTION(D_L14_00161D18) = {
#include "data_inc/l14/D_L14_00161D18.inc"
};

u32 lightning_arc_interval_remaining_frames_gp DATA_SECTION(D_L14_00161D20) = 0;

char lightning_arc_interval_frames_gp[4] DATA_SECTION(D_L14_00161D24) =
#include "data_inc/l14/D_L14_00161D24.inc"
    ;

u32 lightning_arc_initialized_gp DATA_SECTION(D_L14_00161D28) = 0;

float lightning_displaced_endpoint_z_setting_gp DATA_SECTION(D_L14_00161D2C) =
#include "data_inc/l14/D_L14_00161D2C.inc"
    ;

float lightning_visibility_test_point_w_gp DATA_SECTION(D_L14_00161D30) =
#include "data_inc/l14/D_L14_00161D30.inc"
    ;

float lightning_visibility_test_z_offset_gp DATA_SECTION(D_L14_00161D34) =
#include "data_inc/l14/D_L14_00161D34.inc"
    ;

float lightning_arc_pulse_speed DATA_SECTION(D_L14_00161D38) =
#include "data_inc/l14/D_L14_00161D38.inc"
    ;

u32 lightning_arc_pulse_progress DATA_SECTION(D_L14_00161D3C) = 0;

char lightning_grow_ticks[4] DATA_SECTION(D_L14_00161D40) =
#include "data_inc/l14/D_L14_00161D40.inc"
    ;

float lightning_arc_segment_length DATA_SECTION(D_L14_00161D44) =
#include "data_inc/l14/D_L14_00161D44.inc"
    ;

u32 lightning_arc_outer_base_color_gp DATA_SECTION(D_L14_00161D48) =
#include "data_inc/l14/D_L14_00161D48.inc"
    ;

u32 lightning_arc_inner_base_color_gp DATA_SECTION(D_L14_00161D4C) =
#include "data_inc/l14/D_L14_00161D4C.inc"
    ;

float lightning_arc_outer_half_width_end_gp DATA_SECTION(D_L14_00161D50) =
#include "data_inc/l14/D_L14_00161D50.inc"
    ;

float lightning_arc_outer_half_width_start_gp DATA_SECTION(D_L14_00161D54) =
#include "data_inc/l14/D_L14_00161D54.inc"
    ;

float lightning_arc_glow_width_scale DATA_SECTION(D_L14_00161D58) =
#include "data_inc/l14/D_L14_00161D58.inc"
    ;

u32 lightning_main_arc_z_step_range_start_gp DATA_SECTION(D_L14_00161D5C) = 0;

float lightning_main_arc_z_step_range_end_gp DATA_SECTION(D_L14_00161D60) =
#include "data_inc/l14/D_L14_00161D60.inc"
    ;

float lightning_arc_max_offset DATA_SECTION(D_L14_00161D64) =
#include "data_inc/l14/D_L14_00161D64.inc"
    ;

char lightning_arc_life_min[4] DATA_SECTION(D_L14_00161D68) =
#include "data_inc/l14/D_L14_00161D68.inc"
    ;

char lightning_arc_life_max[4] DATA_SECTION(D_L14_00161D6C) =
#include "data_inc/l14/D_L14_00161D6C.inc"
    ;

float lightning_arc_particle_speed_range_start_gp DATA_SECTION(D_L14_00161D70) =
#include "data_inc/l14/D_L14_00161D70.inc"
    ;

float lightning_arc_particle_speed_range_end_gp DATA_SECTION(D_L14_00161D74) =
#include "data_inc/l14/D_L14_00161D74.inc"
    ;

float lightning_spark_vel_scale DATA_SECTION(D_L14_00161D78) =
#include "data_inc/l14/D_L14_00161D78.inc"
    ;

float lightning_arc_particle_scale_range_start_gp DATA_SECTION(D_L14_00161D7C) =
#include "data_inc/l14/D_L14_00161D7C.inc"
    ;

float lightning_arc_particle_scale_range_end_gp DATA_SECTION(D_L14_00161D80) =
#include "data_inc/l14/D_L14_00161D80.inc"
    ;

u32 lightning_arc_remaining_frames[3] DATA_SECTION(D_L14_00161D84) = {0};

u32 lightning_arc_start_pos[3] DATA_SECTION(D_L14_00161D90) = {0};

u32 lightning_path_endpoint_w DATA_SECTION(D_L14_00161D9C) = 0;

u32 lightning_arc_end_pos DATA_SECTION(D_L14_00161DA0) = 0;

u32 lightning_displaced_endpoint_y DATA_SECTION(D_L14_00161DA4) = 0;

u32 lightning_displaced_endpoint_z[2] DATA_SECTION(D_L14_00161DA8) = {0};

u16 lightning_arc_alpha_fade DATA_SECTION(D_L14_00161DB0) = 0;

u16 lightning_arc_alpha_pulse_offset DATA_SECTION(D_L14_00161DB2) = 0;

u32 lightning_arc_alpha_pulse_phase DATA_SECTION(D_L14_00161DB4) = 0;

u32 lightning_arc_owner_moby DATA_SECTION(D_L14_00161DB8) = 0;

u32 lightning_arc_initial_lifetime_frames DATA_SECTION(D_L14_00161DBC) = 0;

u32 lightning_arc_inverse_fade_duration DATA_SECTION(D_L14_00161DC0) = 0;

u32 lightning_arc_sound_pending DATA_SECTION(D_L14_00161DC4) = 0;

u32 lightning_branch_starts[] DATA_SECTION(D_L14_00161DC8) = {
#include "data_inc/l14/D_L14_00161DC8.inc"
};

u32 elevator_path_step_rate_gp[] DATA_SECTION(D_L14_00161DE4) = {
#include "data_inc/l14/D_L14_00161DE4.inc"
};

char qwark_oltanis_dialogue_name[16] DATA_SECTION(D_L14_00161FF0) =
#include "data_inc/l14/D_L14_00161FF0.inc"
    ;

float enemy_fighter_exhaust_base_row0_offset_gp DATA_SECTION(D_L14_00162000) =
#include "data_inc/l14/D_L14_00162000.inc"
    ;

float enemy_fighter_exhaust_paired_emitter_offset_gp DATA_SECTION(D_L14_00162004) =
#include "data_inc/l14/D_L14_00162004.inc"
    ;

float enemy_fighter_exhaust_base_row2_offset_gp DATA_SECTION(D_L14_00162008) =
#include "data_inc/l14/D_L14_00162008.inc"
    ;

float enemy_fighter_exhaust_ring_row0_offset_gp[] DATA_SECTION(D_L14_0016200C) = {
#include "data_inc/l14/D_L14_0016200C.inc"
};

u32 enemy_fighter_exhaust_paired_puff_color_gp DATA_SECTION(D_L14_00162014) =
#include "data_inc/l14/D_L14_00162014.inc"
    ;

float enemy_fighter_path_step_rate_gp DATA_SECTION(D_L14_00162018) =
#include "data_inc/l14/D_L14_00162018.inc"
    ;

float enemy_fighter_flight_spring_strength_gp DATA_SECTION(D_L14_0016201C) =
#include "data_inc/l14/D_L14_0016201C.inc"
    ;

float enemy_fighter_flight_spring_damping_gp DATA_SECTION(D_L14_00162020) =
#include "data_inc/l14/D_L14_00162020.inc"
    ;

float enemy_fighter_bank_angle_scale_gp DATA_SECTION(D_L14_00162024) =
#include "data_inc/l14/D_L14_00162024.inc"
    ;

float enemy_fighter_bank_yaw_error_scale_gp DATA_SECTION(D_L14_00162028) =
#include "data_inc/l14/D_L14_00162028.inc"
    ;

u32 enemy_fighter_respawn_delay DATA_SECTION(D_L14_0016202C) =
#include "data_inc/l14/D_L14_0016202C.inc"
    ;

float rocket_strike_fighter_exhaust_base_row0_offset_gp DATA_SECTION(D_L14_00162030) =
#include "data_inc/l14/D_L14_00162030.inc"
    ;

float rocket_strike_fighter_exhaust_paired_emitter_offset_gp DATA_SECTION(D_L14_00162034) =
#include "data_inc/l14/D_L14_00162034.inc"
    ;

float rocket_strike_fighter_exhaust_base_row2_offset_gp DATA_SECTION(D_L14_00162038) =
#include "data_inc/l14/D_L14_00162038.inc"
    ;

float rocket_strike_fighter_exhaust_ring_row0_offset_gp DATA_SECTION(D_L14_0016203C) =
#include "data_inc/l14/D_L14_0016203C.inc"
    ;

float rocket_strike_fighter_exhaust_grey_puff_row0_offset_gp DATA_SECTION(D_L14_00162040) =
#include "data_inc/l14/D_L14_00162040.inc"
    ;

u32 rocket_strike_fighter_exhaust_paired_puff_color_gp DATA_SECTION(D_L14_00162044) =
#include "data_inc/l14/D_L14_00162044.inc"
    ;

float rocket_strike_fighter_path_step_rate_gp DATA_SECTION(D_L14_00162048) =
#include "data_inc/l14/D_L14_00162048.inc"
    ;

float rocket_strike_fighter_flight_spring_strength_gp DATA_SECTION(D_L14_0016204C) =
#include "data_inc/l14/D_L14_0016204C.inc"
    ;

float rocket_strike_fighter_flight_spring_damping_gp DATA_SECTION(D_L14_00162050) =
#include "data_inc/l14/D_L14_00162050.inc"
    ;

float rocket_strike_fighter_bank_angle_scale_gp DATA_SECTION(D_L14_00162054) =
#include "data_inc/l14/D_L14_00162054.inc"
    ;

float rocket_strike_fighter_bank_yaw_error_scale_gp DATA_SECTION(D_L14_00162058) =
#include "data_inc/l14/D_L14_00162058.inc"
    ;

u32 fighter921_wait_time DATA_SECTION(D_L14_0016205C) =
#include "data_inc/l14/D_L14_0016205C.inc"
    ;

float oltanis_bolt_thief_puff_right_offset DATA_SECTION(D_L14_00162060) =
#include "data_inc/l14/D_L14_00162060.inc"
    ;

u32 oltanis_bolt_thief_puff_forward_offset DATA_SECTION(D_L14_00162064) = 0;

u32 oltanis_bolt_thief_puff_up_offset DATA_SECTION(D_L14_00162068) = 0;

float oltanis_bolt_thief_puff_ring_right_offset DATA_SECTION(D_L14_0016206C) =
#include "data_inc/l14/D_L14_0016206C.inc"
    ;

float oltanis_bolt_thief_puff_final_right_offset DATA_SECTION(D_L14_00162070) =
#include "data_inc/l14/D_L14_00162070.inc"
    ;

u32 l14_rocket_initial_exhaust_puff_color DATA_SECTION(D_L14_00162074) =
#include "data_inc/l14/D_L14_00162074.inc"
    ;

float flyer_speed DATA_SECTION(D_L14_00162078) =
#include "data_inc/l14/D_L14_00162078.inc"
    ;

float flyer_turn_rate DATA_SECTION(D_L14_0016207C) =
#include "data_inc/l14/D_L14_0016207C.inc"
    ;

u32 flyer_timer_ticks[] DATA_SECTION(D_L14_00162080) = {
#include "data_inc/l14/D_L14_00162080.inc"
};

float oltanis_bolt_thief_path_speed DATA_SECTION(D_L14_00162088) =
#include "data_inc/l14/D_L14_00162088.inc"
    ;

float oltanis_bolt_thief_spring_stiffness DATA_SECTION(D_L14_0016208C) =
#include "data_inc/l14/D_L14_0016208C.inc"
    ;

float oltanis_bolt_thief_spring_damping DATA_SECTION(D_L14_00162090) =
#include "data_inc/l14/D_L14_00162090.inc"
    ;

float linked_moby_offset_x DATA_SECTION(D_L14_00162094) =
#include "data_inc/l14/D_L14_00162094.inc"
    ;

float linked_moby_offset_y DATA_SECTION(D_L14_00162098) =
#include "data_inc/l14/D_L14_00162098.inc"
    ;

float offset_particles_first_offset_x DATA_SECTION(D_L14_0016209C) =
#include "data_inc/l14/D_L14_0016209C.inc"
    ;

float offset_particles_first_offset_y DATA_SECTION(D_L14_001620A0) =
#include "data_inc/l14/D_L14_001620A0.inc"
    ;

float offset_particles_second_offset_x DATA_SECTION(D_L14_001620A4) =
#include "data_inc/l14/D_L14_001620A4.inc"
    ;

float offset_particles_second_offset_y[] DATA_SECTION(D_L14_001620A8) = {
#include "data_inc/l14/D_L14_001620A8.inc"
};

u32 offset_particles_color DATA_SECTION(D_L14_001620B4) =
#include "data_inc/l14/D_L14_001620B4.inc"
    ;

u32 oltanis_sam_dialogue_name[] DATA_SECTION(D_L14_001620B8) = {
#include "data_inc/l14/D_L14_001620B8.inc"
};

u32 floating_mine_glow_phase_step_gp[] DATA_SECTION(D_L14_001620D0) = {
#include "data_inc/l14/D_L14_001620D0.inc"
};

float oltanis_spark_contact_radius DATA_SECTION(D_L14_00162158) =
#include "data_inc/l14/D_L14_00162158.inc"
    ;

u32 oltanis_spark_trail_ticks DATA_SECTION(D_L14_0016215C) =
#include "data_inc/l14/D_L14_0016215C.inc"
    ;

float oltanis_spark_min_speed DATA_SECTION(D_L14_00162160) =
#include "data_inc/l14/D_L14_00162160.inc"
    ;

float oltanis_spark_roll_slowdown DATA_SECTION(D_L14_00162164) =
#include "data_inc/l14/D_L14_00162164.inc"
    ;

float oltanis_spark_start_scale[] DATA_SECTION(D_L14_00162168) = {
#include "data_inc/l14/D_L14_00162168.inc"
};

float oltanis_spark_bounce_damping DATA_SECTION(D_L14_00162170) =
#include "data_inc/l14/D_L14_00162170.inc"
    ;

float spark_first_bounce_horizontal_speed_gp DATA_SECTION(D_L14_00162174) =
#include "data_inc/l14/D_L14_00162174.inc"
    ;

float l14_spark_rolling_fade_source_rgb[] DATA_SECTION(D_L14_00162178) = {
#include "data_inc/l14/D_L14_00162178.inc"
};

u32 l14_electric_beam_pending_pulse_count DATA_SECTION(D_L14_00162188) = 0;

char electric_beam_min_pulse_duration_frames_gp[4] DATA_SECTION(D_L14_0016218C) =
#include "data_inc/l14/D_L14_0016218C.inc"
    ;

char electric_beam_max_pulse_duration_frames_gp[4] DATA_SECTION(D_L14_00162190) =
#include "data_inc/l14/D_L14_00162190.inc"
    ;

u32 electric_beam_color_transition_countdown_gp DATA_SECTION(D_L14_00162194) =
#include "data_inc/l14/D_L14_00162194.inc"
    ;

u32 vendor_beam_fade_end_ticks DATA_SECTION(D_L14_00162198) = 0;

u32 l14_electric_beam_update_disabled DATA_SECTION(D_L14_0016219C) = 0;

u32 vendor_beam_anim_disabled DATA_SECTION(D_L14_001621A0) = 0;

u32 vendor_beam_draw_disabled DATA_SECTION(D_L14_001621A4) = 0;

u32 electric_beam_damage_disabled_gp DATA_SECTION(D_L14_001621A8) = 0;

u32 electric_beam_effect_texture_index_gp DATA_SECTION(D_L14_001621AC) =
#include "data_inc/l14/D_L14_001621AC.inc"
    ;

u32 electric_beam_blend_minuend_selector_gp DATA_SECTION(D_L14_001621B0) = 0;

u32 electric_beam_blend_subtrahend_selector_gp DATA_SECTION(D_L14_001621B4) =
#include "data_inc/l14/D_L14_001621B4.inc"
    ;

u32 electric_beam_blend_alpha_factor_selector_gp DATA_SECTION(D_L14_001621B8) = 0;

u32 electric_beam_blend_addend_selector_gp DATA_SECTION(D_L14_001621BC) =
#include "data_inc/l14/D_L14_001621BC.inc"
    ;

u32 electric_beam_initial_color_gp DATA_SECTION(D_L14_001621C0) =
#include "data_inc/l14/D_L14_001621C0.inc"
    ;

u32 electric_beam_transition_color_gp DATA_SECTION(D_L14_001621C4) =
#include "data_inc/l14/D_L14_001621C4.inc"
    ;

u32 electric_beam_final_color_gp DATA_SECTION(D_L14_001621C8) =
#include "data_inc/l14/D_L14_001621C8.inc"
    ;

float electric_beam_displacement_radius_gp DATA_SECTION(D_L14_001621CC) =
#include "data_inc/l14/D_L14_001621CC.inc"
    ;

u32 electric_beam_max_point_speed_gp[] DATA_SECTION(D_L14_001621D0) = {
#include "data_inc/l14/D_L14_001621D0.inc"
};

u32 electric_beam_spark_initial_word_gp DATA_SECTION(D_L14_001621D8) =
#include "data_inc/l14/D_L14_001621D8.inc"
    ;

u32 electric_beam_spark_second_word_gp[] DATA_SECTION(D_L14_001621DC) = {
#include "data_inc/l14/D_L14_001621DC.inc"
};

u32 electric_beam_spark_step_w_gp[] DATA_SECTION(D_L14_001621E4) = {
#include "data_inc/l14/D_L14_001621E4.inc"
};

u32 vendor_beam_spark_tex_a DATA_SECTION(D_L14_001621EC) =
#include "data_inc/l14/D_L14_001621EC.inc"
    ;

u32 electric_beam_branch_end_spark_color_gp[] DATA_SECTION(D_L14_001621F0) = {
#include "data_inc/l14/D_L14_001621F0.inc"
};

u32 oltanis_beam_slot_states[36] DATA_SECTION(D_L14_00162218) = {0};

u32 oltanis_beam_slot_owners[4] DATA_SECTION(D_L14_001622A8) = {0};

float oltanis_pickup_ground_offset DATA_SECTION(D_L14_001622B8) =
#include "data_inc/l14/D_L14_001622B8.inc"
    ;

float oltanis_pickup_spin_speed DATA_SECTION(D_L14_001622BC) =
#include "data_inc/l14/D_L14_001622BC.inc"
    ;

float oltanis_pickup_offset_scale DATA_SECTION(D_L14_001622C0) =
#include "data_inc/l14/D_L14_001622C0.inc"
    ;

float unfolding_column_initial_position_offset_scale DATA_SECTION(D_L14_001622C4) =
#include "data_inc/l14/D_L14_001622C4.inc"
    ;

float unfolding_column_piece_spacing DATA_SECTION(D_L14_001622C8) =
#include "data_inc/l14/D_L14_001622C8.inc"
    ;

u32 unfolding_column_first_piece_offset DATA_SECTION(D_L14_001622CC) = 0;

float unfolding_column_pivot_final_angle_degrees DATA_SECTION(D_L14_001622D0) =
#include "data_inc/l14/D_L14_001622D0.inc"
    ;

u32 unfolding_column_piece_unfold_frames[] DATA_SECTION(D_L14_001622D4) = {
#include "data_inc/l14/D_L14_001622D4.inc"
};

u32 unfolding_column_pivot_swing_frames[] DATA_SECTION(D_L14_001622DC) = {
#include "data_inc/l14/D_L14_001622DC.inc"
};

u32 wind_push_vector DATA_SECTION(D_L14_00162300) = 0;

u32 D_L14_00162304 DATA_SECTION(D_L14_00162304) = 0;

u32 D_L14_00162308[2] DATA_SECTION(D_L14_00162308) = {0};

u32 D_L14_00162310[] DATA_SECTION(D_L14_00162310) = {
#include "data_inc/l14/D_L14_00162310.inc"
};

float flying_car_tracking_spring_gain_gp DATA_SECTION(D_L14_0016233C) =
#include "data_inc/l14/D_L14_0016233C.inc"
    ;

float flying_car_motion_spring_damping_gp DATA_SECTION(D_L14_00162340) =
#include "data_inc/l14/D_L14_00162340.inc"
    ;

float oltanis_flying_car_max_bank DATA_SECTION(D_L14_00162344) =
#include "data_inc/l14/D_L14_00162344.inc"
    ;

float flying_car_full_bank_yaw_error_gp DATA_SECTION(D_L14_00162348) =
#include "data_inc/l14/D_L14_00162348.inc"
    ;

u32 oltanis_flying_car_respawn_ticks DATA_SECTION(D_L14_0016234C) =
#include "data_inc/l14/D_L14_0016234C.inc"
    ;

float flying_car_max_sink_offset_rate_gp[] DATA_SECTION(D_L14_00162350) = {
#include "data_inc/l14/D_L14_00162350.inc"
};

float flying_car_sink_offset_recovery_rate_gp DATA_SECTION(D_L14_00162358) =
#include "data_inc/l14/D_L14_00162358.inc"
    ;

float flying_car_burst_height_threshold_gp DATA_SECTION(D_L14_0016235C) =
#include "data_inc/l14/D_L14_0016235C.inc"
    ;

float flying_car_rotation_oscillation_amplitude_gp DATA_SECTION(D_L14_00162360) =
#include "data_inc/l14/D_L14_00162360.inc"
    ;

float flying_car_rotation_oscillation_common_phase_update_gp DATA_SECTION(D_L14_00162364) =
#include "data_inc/l14/D_L14_00162364.inc"
    ;

u32 flying_car_rotation_oscillation_axis_phase_update_gp[] DATA_SECTION(D_L14_00162368) = {
#include "data_inc/l14/D_L14_00162368.inc"
};

float path_key_camera_heading_offset_spring_gain DATA_SECTION(D_L14_00162560) =
#include "data_inc/l14/D_L14_00162560.inc"
    ;

float path_key_camera_placement_elevation_spring_gain DATA_SECTION(D_L14_00162564) =
#include "data_inc/l14/D_L14_00162564.inc"
    ;

float path_key_camera_placement_distance_spring_gain DATA_SECTION(D_L14_00162568) =
#include "data_inc/l14/D_L14_00162568.inc"
    ;

float path_key_camera_lateral_axis_rotation_spring_gain DATA_SECTION(D_L14_0016256C) =
#include "data_inc/l14/D_L14_0016256C.inc"
    ;

float path_key_camera_up_axis_rotation_spring_gain DATA_SECTION(D_L14_00162570) =
#include "data_inc/l14/D_L14_00162570.inc"
    ;

float path_key_camera_heading_blend_step_factor DATA_SECTION(D_L14_00162574) =
#include "data_inc/l14/D_L14_00162574.inc"
    ;

u32 D_L14_00162578 DATA_SECTION(D_L14_00162578) = 0;

float oltanis_key_cam_lean_second_deg DATA_SECTION(D_L14_0016257C) =
#include "data_inc/l14/D_L14_0016257C.inc"
    ;

float oltanis_key_cam_lean_first_deg DATA_SECTION(D_L14_00162580) =
#include "data_inc/l14/D_L14_00162580.inc"
    ;

u32 oltanis_key_cam_key_count DATA_SECTION(D_L14_00162584) = 0;

u32 oltanis_key_cam_key_index DATA_SECTION(D_L14_00162588) = 0;

u32 oltanis_key_cam_yaw DATA_SECTION(D_L14_0016258C) = 0;

u32 oltanis_key_cam_path_progress[5] DATA_SECTION(D_L14_00162590) = {0};
