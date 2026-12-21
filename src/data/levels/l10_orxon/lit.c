/* Level 10 (Orxon), its data records
   lit: 0x0015F000 to 0x001622A0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L10_0015F000[] DATA_SECTION(D_L10_0015F000) = {
#include "data_inc/l10/D_L10_0015F000.inc"
};

u32 l10_descriptor_table[] DATA_SECTION(D_L10_0015F050) = {
#include "data_inc/l10/D_L10_0015F050.inc"
};

char D_L10_0015F3C8[] DATA_SECTION(D_L10_0015F3C8) =
#include "data_inc/l10/D_L10_0015F3C8.inc"
    ;

char D_L10_0015F3D0[] DATA_SECTION(D_L10_0015F3D0) =
#include "data_inc/l10/D_L10_0015F3D0.inc"
    ;

char D_L10_0015F3D8[] DATA_SECTION(D_L10_0015F3D8) =
#include "data_inc/l10/D_L10_0015F3D8.inc"
    ;

char D_L10_0015F3E0[] DATA_SECTION(D_L10_0015F3E0) =
#include "data_inc/l10/D_L10_0015F3E0.inc"
    ;

u32 D_L10_0015F3E8[] DATA_SECTION(D_L10_0015F3E8) = {
#include "data_inc/l10/D_L10_0015F3E8.inc"
};

u32 quad_uv_animation_phase_input DATA_SECTION(D_L10_0015F4F8) = 0;

u32 l10_path_camera_transition_amount[2] DATA_SECTION(D_L10_0015F4FC) = {0};

u32 l10_path_flythrough_active[] DATA_SECTION(D_L10_0015F504) = {
#include "data_inc/l10/D_L10_0015F504.inc"
};

float orxon_zero_vec[] DATA_SECTION(D_L10_0015F660) = {
#include "data_inc/l10/D_L10_0015F660.inc"
};

u32 orxon_cinematic_mode[2] DATA_SECTION(D_L10_0015F6A8) = {0};

u32 orxon_frame_count[28] DATA_SECTION(D_L10_0015F6B0) = {0};

u32 dialogue_message_duration[] DATA_SECTION(D_L10_0015F720) = {
#include "data_inc/l10/D_L10_0015F720.inc"
};

u32 l10_gate_persistence_eligibility_by_mission[] DATA_SECTION(D_L10_0015FD08) = {
#include "data_inc/l10/D_L10_0015FD08.inc"
};

char D_L10_0015FD48[16] DATA_SECTION(D_L10_0015FD48) =
#include "data_inc/l10/D_L10_0015FD48.inc"
    ;

char D_L10_0015FD58[16] DATA_SECTION(D_L10_0015FD58) =
#include "data_inc/l10/D_L10_0015FD58.inc"
    ;

char D_L10_0015FD68[16] DATA_SECTION(D_L10_0015FD68) =
#include "data_inc/l10/D_L10_0015FD68.inc"
    ;

char D_L10_0015FD78[16] DATA_SECTION(D_L10_0015FD78) =
#include "data_inc/l10/D_L10_0015FD78.inc"
    ;

char D_L10_0015FD88[16] DATA_SECTION(D_L10_0015FD88) =
#include "data_inc/l10/D_L10_0015FD88.inc"
    ;

char D_L10_0015FD98[16] DATA_SECTION(D_L10_0015FD98) =
#include "data_inc/l10/D_L10_0015FD98.inc"
    ;

char D_L10_0015FDA8[16] DATA_SECTION(D_L10_0015FDA8) =
#include "data_inc/l10/D_L10_0015FDA8.inc"
    ;

char D_L10_0015FDB8[16] DATA_SECTION(D_L10_0015FDB8) =
#include "data_inc/l10/D_L10_0015FDB8.inc"
    ;

char D_L10_0015FDC8[16] DATA_SECTION(D_L10_0015FDC8) =
#include "data_inc/l10/D_L10_0015FDC8.inc"
    ;

char D_L10_0015FDD8[16] DATA_SECTION(D_L10_0015FDD8) =
#include "data_inc/l10/D_L10_0015FDD8.inc"
    ;

char D_L10_0015FDE8[16] DATA_SECTION(D_L10_0015FDE8) =
#include "data_inc/l10/D_L10_0015FDE8.inc"
    ;

char D_L10_0015FDF8[16] DATA_SECTION(D_L10_0015FDF8) =
#include "data_inc/l10/D_L10_0015FDF8.inc"
    ;

char D_L10_0015FE08[16] DATA_SECTION(D_L10_0015FE08) =
#include "data_inc/l10/D_L10_0015FE08.inc"
    ;

char D_L10_0015FE18[16] DATA_SECTION(D_L10_0015FE18) =
#include "data_inc/l10/D_L10_0015FE18.inc"
    ;

char D_L10_0015FE28[16] DATA_SECTION(D_L10_0015FE28) =
#include "data_inc/l10/D_L10_0015FE28.inc"
    ;

char D_L10_0015FE38[16] DATA_SECTION(D_L10_0015FE38) =
#include "data_inc/l10/D_L10_0015FE38.inc"
    ;

char D_L10_0015FE48[16] DATA_SECTION(D_L10_0015FE48) =
#include "data_inc/l10/D_L10_0015FE48.inc"
    ;

char D_L10_0015FE58[16] DATA_SECTION(D_L10_0015FE58) =
#include "data_inc/l10/D_L10_0015FE58.inc"
    ;

u32 D_L10_0015FE68[] DATA_SECTION(D_L10_0015FE68) = {
#include "data_inc/l10/D_L10_0015FE68.inc"
};

char D_L10_0015FED0[] DATA_SECTION(D_L10_0015FED0) =
#include "data_inc/l10/D_L10_0015FED0.inc"
    ;

char D_L10_0015FED8[16] DATA_SECTION(D_L10_0015FED8) =
#include "data_inc/l10/D_L10_0015FED8.inc"
    ;

char D_L10_0015FEE8[16] DATA_SECTION(D_L10_0015FEE8) =
#include "data_inc/l10/D_L10_0015FEE8.inc"
    ;

char D_L10_0015FEF8[16] DATA_SECTION(D_L10_0015FEF8) =
#include "data_inc/l10/D_L10_0015FEF8.inc"
    ;

char D_L10_0015FF08[16] DATA_SECTION(D_L10_0015FF08) =
#include "data_inc/l10/D_L10_0015FF08.inc"
    ;

char D_L10_0015FF18[16] DATA_SECTION(D_L10_0015FF18) =
#include "data_inc/l10/D_L10_0015FF18.inc"
    ;

char D_L10_0015FF28[16] DATA_SECTION(D_L10_0015FF28) =
#include "data_inc/l10/D_L10_0015FF28.inc"
    ;

char D_L10_0015FF38[16] DATA_SECTION(D_L10_0015FF38) =
#include "data_inc/l10/D_L10_0015FF38.inc"
    ;

char D_L10_0015FF48[16] DATA_SECTION(D_L10_0015FF48) =
#include "data_inc/l10/D_L10_0015FF48.inc"
    ;

char D_L10_0015FF58[16] DATA_SECTION(D_L10_0015FF58) =
#include "data_inc/l10/D_L10_0015FF58.inc"
    ;

char D_L10_0015FF68[16] DATA_SECTION(D_L10_0015FF68) =
#include "data_inc/l10/D_L10_0015FF68.inc"
    ;

char D_L10_0015FF78[16] DATA_SECTION(D_L10_0015FF78) =
#include "data_inc/l10/D_L10_0015FF78.inc"
    ;

char D_L10_0015FF88[16] DATA_SECTION(D_L10_0015FF88) =
#include "data_inc/l10/D_L10_0015FF88.inc"
    ;

u32 D_L10_0015FF98[] DATA_SECTION(D_L10_0015FF98) = {
#include "data_inc/l10/D_L10_0015FF98.inc"
};

u8 D_L10_00160000[] DATA_SECTION(D_L10_00160000) = {
#include "data_inc/l10/D_L10_00160000.inc"
};

u8 D_L10_00160005[] DATA_SECTION(D_L10_00160005) = {
#include "data_inc/l10/D_L10_00160005.inc"
};

u16 D_L10_00160012[] DATA_SECTION(D_L10_00160012) = {
#include "data_inc/l10/D_L10_00160012.inc"
};

u16 D_L10_00160016 DATA_SECTION(D_L10_00160016) =
#include "data_inc/l10/D_L10_00160016.inc"
    ;

u8 D_L10_00160018[] DATA_SECTION(D_L10_00160018) = {
#include "data_inc/l10/D_L10_00160018.inc"
};

char D_L10_00160031[15] DATA_SECTION(D_L10_00160031) =
#include "data_inc/l10/D_L10_00160031.inc"
    ;

u32 D_L10_00160040[6] DATA_SECTION(D_L10_00160040) = {0};

u32 orxon_mobys[3] DATA_SECTION(D_L10_00160058) = {0};

u32 l10_conditional_help_moby_list_head[] DATA_SECTION(D_L10_00160064) = {
#include "data_inc/l10/D_L10_00160064.inc"
};

u32 l10_cuboids[] DATA_SECTION(D_L10_0016016C) = {
#include "data_inc/l10/D_L10_0016016C.inc"
};

char D_L10_001601B8[8] DATA_SECTION(D_L10_001601B8) =
#include "data_inc/l10/D_L10_001601B8.inc"
    ;

u32 D_L10_001601C0[] DATA_SECTION(D_L10_001601C0) = {
#include "data_inc/l10/D_L10_001601C0.inc"
};

u32 D_L10_00160328[2] DATA_SECTION(D_L10_00160328) = {0};

u32 D_L10_00160330[4] DATA_SECTION(D_L10_00160330) = {0};

u32 D_L10_00160340[] DATA_SECTION(D_L10_00160340) = {
#include "data_inc/l10/D_L10_00160340.inc"
};

u32 D_L10_0016048C[] DATA_SECTION(D_L10_0016048C) = {
#include "data_inc/l10/D_L10_0016048C.inc"
};

char D_L10_00160710[16] DATA_SECTION(D_L10_00160710) =
#include "data_inc/l10/D_L10_00160710.inc"
    ;

char D_L10_00160720[16] DATA_SECTION(D_L10_00160720) =
#include "data_inc/l10/D_L10_00160720.inc"
    ;

char D_L10_00160730[16] DATA_SECTION(D_L10_00160730) =
#include "data_inc/l10/D_L10_00160730.inc"
    ;

char D_L10_00160740[16] DATA_SECTION(D_L10_00160740) =
#include "data_inc/l10/D_L10_00160740.inc"
    ;

char D_L10_00160750[] DATA_SECTION(D_L10_00160750) =
#include "data_inc/l10/D_L10_00160750.inc"
    ;

char D_L10_00160760[16] DATA_SECTION(D_L10_00160760) =
#include "data_inc/l10/D_L10_00160760.inc"
    ;

char D_L10_00160770[16] DATA_SECTION(D_L10_00160770) =
#include "data_inc/l10/D_L10_00160770.inc"
    ;

char D_L10_00160780[16] DATA_SECTION(D_L10_00160780) =
#include "data_inc/l10/D_L10_00160780.inc"
    ;

char D_L10_00160790[16] DATA_SECTION(D_L10_00160790) =
#include "data_inc/l10/D_L10_00160790.inc"
    ;

u32 D_L10_001607A0[] DATA_SECTION(D_L10_001607A0) = {
#include "data_inc/l10/D_L10_001607A0.inc"
};

char D_L10_00160C88[8] DATA_SECTION(D_L10_00160C88) =
#include "data_inc/l10/D_L10_00160C88.inc"
    ;

u32 D_L10_00160C90[] DATA_SECTION(D_L10_00160C90) = {
#include "data_inc/l10/D_L10_00160C90.inc"
};

char D_L10_00160CA0[8] DATA_SECTION(D_L10_00160CA0) =
#include "data_inc/l10/D_L10_00160CA0.inc"
    ;

char D_L10_00160CA8[8] DATA_SECTION(D_L10_00160CA8) =
#include "data_inc/l10/D_L10_00160CA8.inc"
    ;

char D_L10_00160CB0[] DATA_SECTION(D_L10_00160CB0) =
#include "data_inc/l10/D_L10_00160CB0.inc"
    ;

u32 D_L10_00160CB8[] DATA_SECTION(D_L10_00160CB8) = {
#include "data_inc/l10/D_L10_00160CB8.inc"
};

char D_L10_00160CD0[8] DATA_SECTION(D_L10_00160CD0) =
#include "data_inc/l10/D_L10_00160CD0.inc"
    ;

char D_L10_00160CD8[8] DATA_SECTION(D_L10_00160CD8) =
#include "data_inc/l10/D_L10_00160CD8.inc"
    ;

char D_L10_00160CE0[8] DATA_SECTION(D_L10_00160CE0) =
#include "data_inc/l10/D_L10_00160CE0.inc"
    ;

char D_L10_00160CE8[8] DATA_SECTION(D_L10_00160CE8) =
#include "data_inc/l10/D_L10_00160CE8.inc"
    ;

char D_L10_00160CF0[8] DATA_SECTION(D_L10_00160CF0) =
#include "data_inc/l10/D_L10_00160CF0.inc"
    ;

char D_L10_00160CF8[8] DATA_SECTION(D_L10_00160CF8) =
#include "data_inc/l10/D_L10_00160CF8.inc"
    ;

char D_L10_00160D00[] DATA_SECTION(D_L10_00160D00) =
#include "data_inc/l10/D_L10_00160D00.inc"
    ;

u32 D_L10_00160D08[] DATA_SECTION(D_L10_00160D08) = {
#include "data_inc/l10/D_L10_00160D08.inc"
};

u32 D_L10_00160D20[] DATA_SECTION(D_L10_00160D20) = {
#include "data_inc/l10/D_L10_00160D20.inc"
};

char D_L10_00160D30[8] DATA_SECTION(D_L10_00160D30) =
#include "data_inc/l10/D_L10_00160D30.inc"
    ;

u32 D_L10_00160D38[] DATA_SECTION(D_L10_00160D38) = {
#include "data_inc/l10/D_L10_00160D38.inc"
};

char D_L10_00160D50[8] DATA_SECTION(D_L10_00160D50) =
#include "data_inc/l10/D_L10_00160D50.inc"
    ;

u32 D_L10_00160D58[] DATA_SECTION(D_L10_00160D58) = {
#include "data_inc/l10/D_L10_00160D58.inc"
};

u32 D_L10_00160D68[] DATA_SECTION(D_L10_00160D68) = {
#include "data_inc/l10/D_L10_00160D68.inc"
};

char D_L10_00160D78[8] DATA_SECTION(D_L10_00160D78) =
#include "data_inc/l10/D_L10_00160D78.inc"
    ;

u32 D_L10_00160D80[] DATA_SECTION(D_L10_00160D80) = {
#include "data_inc/l10/D_L10_00160D80.inc"
};

u32 D_L10_00160D98[2] DATA_SECTION(D_L10_00160D98) = {0};

char D_L10_00160DA0[8] DATA_SECTION(D_L10_00160DA0) =
#include "data_inc/l10/D_L10_00160DA0.inc"
    ;

u32 D_L10_00160DA8[] DATA_SECTION(D_L10_00160DA8) = {
#include "data_inc/l10/D_L10_00160DA8.inc"
};

char D_L10_00160DC0[16] DATA_SECTION(D_L10_00160DC0) =
#include "data_inc/l10/D_L10_00160DC0.inc"
    ;

char D_L10_00160DD0[16] DATA_SECTION(D_L10_00160DD0) =
#include "data_inc/l10/D_L10_00160DD0.inc"
    ;

char D_L10_00160DE0[16] DATA_SECTION(D_L10_00160DE0) =
#include "data_inc/l10/D_L10_00160DE0.inc"
    ;

char D_L10_00160DF0[16] DATA_SECTION(D_L10_00160DF0) =
#include "data_inc/l10/D_L10_00160DF0.inc"
    ;

char D_L10_00160E00[16] DATA_SECTION(D_L10_00160E00) =
#include "data_inc/l10/D_L10_00160E00.inc"
    ;

char D_L10_00160E10[16] DATA_SECTION(D_L10_00160E10) =
#include "data_inc/l10/D_L10_00160E10.inc"
    ;

char D_L10_00160E20[16] DATA_SECTION(D_L10_00160E20) =
#include "data_inc/l10/D_L10_00160E20.inc"
    ;

char D_L10_00160E30[16] DATA_SECTION(D_L10_00160E30) =
#include "data_inc/l10/D_L10_00160E30.inc"
    ;

char D_L10_00160E40[16] DATA_SECTION(D_L10_00160E40) =
#include "data_inc/l10/D_L10_00160E40.inc"
    ;

char D_L10_00160E50[16] DATA_SECTION(D_L10_00160E50) =
#include "data_inc/l10/D_L10_00160E50.inc"
    ;

char D_L10_00160E60[16] DATA_SECTION(D_L10_00160E60) =
#include "data_inc/l10/D_L10_00160E60.inc"
    ;

char D_L10_00160E70[16] DATA_SECTION(D_L10_00160E70) =
#include "data_inc/l10/D_L10_00160E70.inc"
    ;

char D_L10_00160E80[16] DATA_SECTION(D_L10_00160E80) =
#include "data_inc/l10/D_L10_00160E80.inc"
    ;

char D_L10_00160E90[16] DATA_SECTION(D_L10_00160E90) =
#include "data_inc/l10/D_L10_00160E90.inc"
    ;

char D_L10_00160EA0[16] DATA_SECTION(D_L10_00160EA0) =
#include "data_inc/l10/D_L10_00160EA0.inc"
    ;

char D_L10_00160EB0[16] DATA_SECTION(D_L10_00160EB0) =
#include "data_inc/l10/D_L10_00160EB0.inc"
    ;

char D_L10_00160EC0[8] DATA_SECTION(D_L10_00160EC0) =
#include "data_inc/l10/D_L10_00160EC0.inc"
    ;

char D_L10_00160EC8[] DATA_SECTION(D_L10_00160EC8) =
#include "data_inc/l10/D_L10_00160EC8.inc"
    ;

char D_L10_00160ED8[] DATA_SECTION(D_L10_00160ED8) =
#include "data_inc/l10/D_L10_00160ED8.inc"
    ;

char D_L10_00160EE0[16] DATA_SECTION(D_L10_00160EE0) =
#include "data_inc/l10/D_L10_00160EE0.inc"
    ;

char D_L10_00160EF0[8] DATA_SECTION(D_L10_00160EF0) =
#include "data_inc/l10/D_L10_00160EF0.inc"
    ;

char D_L10_00160EF8[8] DATA_SECTION(D_L10_00160EF8) =
#include "data_inc/l10/D_L10_00160EF8.inc"
    ;

char D_L10_00160F00[8] DATA_SECTION(D_L10_00160F00) =
#include "data_inc/l10/D_L10_00160F00.inc"
    ;

u32 D_L10_00160F08[] DATA_SECTION(D_L10_00160F08) = {
#include "data_inc/l10/D_L10_00160F08.inc"
};

char D_L10_00160F20[8] DATA_SECTION(D_L10_00160F20) =
#include "data_inc/l10/D_L10_00160F20.inc"
    ;

u32 D_L10_00160F28[] DATA_SECTION(D_L10_00160F28) = {
#include "data_inc/l10/D_L10_00160F28.inc"
};

u32 orxon_relocation_reset_flag[] DATA_SECTION(D_L10_00161410) = {
#include "data_inc/l10/D_L10_00161410.inc"
};

char telepot_pad_effect_ticks[4] DATA_SECTION(D_L10_00161920) =
#include "data_inc/l10/D_L10_00161920.inc"
    ;

char telepot_pad_fade_ticks[4] DATA_SECTION(D_L10_00161924) =
#include "data_inc/l10/D_L10_00161924.inc"
    ;

u32 gadgebot_telepot_camera_effect_remaining_frames[] DATA_SECTION(D_L10_00161928) = {
#include "data_inc/l10/D_L10_00161928.inc"
};

float bombthrower_grass_spawn_height DATA_SECTION(D_L10_00161C6C) =
#include "data_inc/l10/D_L10_00161C6C.inc"
    ;

char l10_bombthrower_grass_launch_delay_min_frames[4] DATA_SECTION(D_L10_00161C70) =
#include "data_inc/l10/D_L10_00161C70.inc"
    ;

u32 l10_bombthrower_grass_launch_delay_max_frames DATA_SECTION(D_L10_00161C74) =
#include "data_inc/l10/D_L10_00161C74.inc"
    ;

float bombthrower_grass_yaw_spread DATA_SECTION(D_L10_00161C78) =
#include "data_inc/l10/D_L10_00161C78.inc"
    ;

float bombthrower_grass_pitch_min DATA_SECTION(D_L10_00161C7C) =
#include "data_inc/l10/D_L10_00161C7C.inc"
    ;

float bombthrower_grass_pitch_max DATA_SECTION(D_L10_00161C80) =
#include "data_inc/l10/D_L10_00161C80.inc"
    ;

float bombthrower_grass_speed_min DATA_SECTION(D_L10_00161C84) =
#include "data_inc/l10/D_L10_00161C84.inc"
    ;

float bombthrower_grass_speed_max DATA_SECTION(D_L10_00161C88) =
#include "data_inc/l10/D_L10_00161C88.inc"
    ;

float lab_door_half_depth DATA_SECTION(D_L10_00161C8C) =
#include "data_inc/l10/D_L10_00161C8C.inc"
    ;

u32 lab_door_half_width[] DATA_SECTION(D_L10_00161C90) = {
#include "data_inc/l10/D_L10_00161C90.inc"
};

u32 data_processor_linked_effect_blend_minuend_selector_gp DATA_SECTION(D_L10_00161CF0) = 0;

u32 data_processor_linked_effect_blend_subtrahend_selector_gp DATA_SECTION(D_L10_00161CF4) =
#include "data_inc/l10/D_L10_00161CF4.inc"
    ;

u32 data_processor_linked_effect_blend_alpha_factor_selector_gp DATA_SECTION(D_L10_00161CF8) = 0;

u32 data_processor_linked_effect_blend_addend_selector_gp[] DATA_SECTION(D_L10_00161CFC) = {
#include "data_inc/l10/D_L10_00161CFC.inc"
};

u32 data_processor_color_start DATA_SECTION(D_L10_00161D10) =
#include "data_inc/l10/D_L10_00161D10.inc"
    ;

u32 data_processor_color_end DATA_SECTION(D_L10_00161D14) =
#include "data_inc/l10/D_L10_00161D14.inc"
    ;

float data_processor_fade_seconds[] DATA_SECTION(D_L10_00161D18) = {
#include "data_inc/l10/D_L10_00161D18.inc"
};

u32 l10_data_processor_linked_effect_initial_strip_order[] DATA_SECTION(D_L10_00161D28) = {
#include "data_inc/l10/D_L10_00161D28.inc"
};

float l10_jitter_strand_random_vector_time_scale DATA_SECTION(D_L10_00161DD4) =
#include "data_inc/l10/D_L10_00161DD4.inc"
    ;

float jitter_strand_row_y_span_gp DATA_SECTION(D_L10_00161DD8) =
#include "data_inc/l10/D_L10_00161DD8.inc"
    ;

float jitter_strand_phase_advance_rate_gp DATA_SECTION(D_L10_00161DDC) =
#include "data_inc/l10/D_L10_00161DDC.inc"
    ;

float data_processor_linked_effect_row_uv_phase_step DATA_SECTION(D_L10_00161DE0) =
#include "data_inc/l10/D_L10_00161DE0.inc"
    ;

u32 data_strand_life_ticks DATA_SECTION(D_L10_00161DE4) = 0;

u32 data_strand_fade_in_ticks[] DATA_SECTION(D_L10_00161DE8) = {
#include "data_inc/l10/D_L10_00161DE8.inc"
};

float l10_darter_attack_distance DATA_SECTION(D_L10_00161E7C) =
#include "data_inc/l10/D_L10_00161E7C.inc"
    ;

u32 orxon_group_command_ticks DATA_SECTION(D_L10_00161E80) =
#include "data_inc/l10/D_L10_00161E80.inc"
    ;

float l10_darter_min_wander_height_offset DATA_SECTION(D_L10_00161E84) =
#include "data_inc/l10/D_L10_00161E84.inc"
    ;

float l10_darter_max_wander_height_offset DATA_SECTION(D_L10_00161E88) =
#include "data_inc/l10/D_L10_00161E88.inc"
    ;

float l10_darter_bob_amplitude DATA_SECTION(D_L10_00161E8C) =
#include "data_inc/l10/D_L10_00161E8C.inc"
    ;

float l10_darter_bob_period_seconds DATA_SECTION(D_L10_00161E90) =
#include "data_inc/l10/D_L10_00161E90.inc"
    ;

float l10_darter_max_height_offset DATA_SECTION(D_L10_00161E94) =
#include "data_inc/l10/D_L10_00161E94.inc"
    ;

float l10_darter_height_change_interval_seconds DATA_SECTION(D_L10_00161E98) =
#include "data_inc/l10/D_L10_00161E98.inc"
    ;

float class1199_start_b58 DATA_SECTION(D_L10_00161E9C) =
#include "data_inc/l10/D_L10_00161E9C.inc"
    ;

float class1199_start_b5a DATA_SECTION(D_L10_00161EA0) =
#include "data_inc/l10/D_L10_00161EA0.inc"
    ;

float l10_toxic_crab_size_scale DATA_SECTION(D_L10_00161EA4) =
#include "data_inc/l10/D_L10_00161EA4.inc"
    ;

float toxic_crab_death_knockback_gravity_gp DATA_SECTION(D_L10_00161EA8) =
#include "data_inc/l10/D_L10_00161EA8.inc"
    ;

float toxic_crab_hit_gravity[] DATA_SECTION(D_L10_00161EAC) = {
#include "data_inc/l10/D_L10_00161EAC.inc"
};

float toxic_crab_obstacle_pause_distance_gp[] DATA_SECTION(D_L10_00161EB4) = {
#include "data_inc/l10/D_L10_00161EB4.inc"
};

float toxic_crab_aggro_radius DATA_SECTION(D_L10_00161EC0) =
#include "data_inc/l10/D_L10_00161EC0.inc"
    ;

float toxic_crab_back_away_distance_limit_gp DATA_SECTION(D_L10_00161EC4) =
#include "data_inc/l10/D_L10_00161EC4.inc"
    ;

float toxic_crab_group_spread_deg DATA_SECTION(D_L10_00161EC8) =
#include "data_inc/l10/D_L10_00161EC8.inc"
    ;

u32 toxic_crab_pursuit_heading_threshold_degrees_gp[] DATA_SECTION(D_L10_00161ECC) = {
#include "data_inc/l10/D_L10_00161ECC.inc"
};

float type_52_particle_header_value DATA_SECTION(D_L10_00161ED8) =
#include "data_inc/l10/D_L10_00161ED8.inc"
    ;

char type_52_particle_data_value[4] DATA_SECTION(D_L10_00161EDC) =
#include "data_inc/l10/D_L10_00161EDC.inc"
    ;

float type_52_particle_scale_upper_bound DATA_SECTION(D_L10_00161EE0) =
#include "data_inc/l10/D_L10_00161EE0.inc"
    ;

float type_52_particle_random_value_upper_bound DATA_SECTION(D_L10_00161EE4) =
#include "data_inc/l10/D_L10_00161EE4.inc"
    ;

char type_52_particle_divisor_lower_bound[4] DATA_SECTION(D_L10_00161EE8) =
#include "data_inc/l10/D_L10_00161EE8.inc"
    ;

char type_52_particle_divisor_upper_bound[4] DATA_SECTION(D_L10_00161EEC) =
#include "data_inc/l10/D_L10_00161EEC.inc"
    ;

float type_52_particle_offset_radius_upper_bound DATA_SECTION(D_L10_00161EF0) =
#include "data_inc/l10/D_L10_00161EF0.inc"
    ;

char l10_toxic_crab_particle_group_count[4] DATA_SECTION(D_L10_00161EF4) =
#include "data_inc/l10/D_L10_00161EF4.inc"
    ;

u32 l10_toxic_crab_particles_per_group DATA_SECTION(D_L10_00161EF8) =
#include "data_inc/l10/D_L10_00161EF8.inc"
    ;

float l10_toxic_crab_particle_group_position_jitter DATA_SECTION(D_L10_00161EFC) =
#include "data_inc/l10/D_L10_00161EFC.inc"
    ;

float l10_toxic_crab_particle_position_jitter DATA_SECTION(D_L10_00161F00) =
#include "data_inc/l10/D_L10_00161F00.inc"
    ;

float l10_toxic_crab_particle_adjusted_velocity_jitter DATA_SECTION(D_L10_00161F04) =
#include "data_inc/l10/D_L10_00161F04.inc"
    ;

float l10_toxic_crab_particle_speed_lower_bound DATA_SECTION(D_L10_00161F08) =
#include "data_inc/l10/D_L10_00161F08.inc"
    ;

float l10_toxic_crab_particle_speed_upper_bound DATA_SECTION(D_L10_00161F0C) =
#include "data_inc/l10/D_L10_00161F0C.inc"
    ;

float l10_toxic_crab_particle_rise_lower_bound DATA_SECTION(D_L10_00161F10) =
#include "data_inc/l10/D_L10_00161F10.inc"
    ;

float l10_toxic_crab_particle_rise_upper_bound DATA_SECTION(D_L10_00161F14) =
#include "data_inc/l10/D_L10_00161F14.inc"
    ;

float l10_toxic_crab_particle_vertical_velocity_drop_scale DATA_SECTION(D_L10_00161F18) =
#include "data_inc/l10/D_L10_00161F18.inc"
    ;

float toxic_crab_debris_start_size DATA_SECTION(D_L10_00161F1C) =
#include "data_inc/l10/D_L10_00161F1C.inc"
    ;

float toxic_crab_debris_end_size DATA_SECTION(D_L10_00161F20) =
#include "data_inc/l10/D_L10_00161F20.inc"
    ;

u32 l10_toxic_crab_particle_start_color_a DATA_SECTION(D_L10_00161F24) =
#include "data_inc/l10/D_L10_00161F24.inc"
    ;

char l10_toxic_crab_particle_end_color_a[4] DATA_SECTION(D_L10_00161F28) =
#include "data_inc/l10/D_L10_00161F28.inc"
    ;

u32 l10_toxic_crab_particle_start_color_b DATA_SECTION(D_L10_00161F2C) =
#include "data_inc/l10/D_L10_00161F2C.inc"
    ;

char l10_toxic_crab_particle_end_color_b[4] DATA_SECTION(D_L10_00161F30) =
#include "data_inc/l10/D_L10_00161F30.inc"
    ;

char l10_toxic_crab_particle_life_frames[4] DATA_SECTION(D_L10_00161F34) =
#include "data_inc/l10/D_L10_00161F34.inc"
    ;

u32 l10_toxic_crab_particle_fade_frames DATA_SECTION(D_L10_00161F38) =
#include "data_inc/l10/D_L10_00161F38.inc"
    ;

u32 l10_toxic_crab_particle_random_duration_base[] DATA_SECTION(D_L10_00161F3C) = {
#include "data_inc/l10/D_L10_00161F3C.inc"
};

char orxon_blarg_ship_start_timer_ticks[4] DATA_SECTION(D_L10_00161F64) =
#include "data_inc/l10/D_L10_00161F64.inc"
    ;

float blarg_ship_rocket_speed DATA_SECTION(D_L10_00161F68) =
#include "data_inc/l10/D_L10_00161F68.inc"
    ;

float blarg_ship_fire_anim_speed DATA_SECTION(D_L10_00161F6C) =
#include "data_inc/l10/D_L10_00161F6C.inc"
    ;

u32 orxon_vent_puff_color_a DATA_SECTION(D_L10_00161F70) =
#include "data_inc/l10/D_L10_00161F70.inc"
    ;

u32 orxon_vent_puff_color_b DATA_SECTION(D_L10_00161F74) =
#include "data_inc/l10/D_L10_00161F74.inc"
    ;

float orxon_vent_puff_speed_max DATA_SECTION(D_L10_00161F78) =
#include "data_inc/l10/D_L10_00161F78.inc"
    ;

float orxon_vent_puff_speed_min DATA_SECTION(D_L10_00161F7C) =
#include "data_inc/l10/D_L10_00161F7C.inc"
    ;

float directional_particle_gravity_gp DATA_SECTION(D_L10_00161F80) =
#include "data_inc/l10/D_L10_00161F80.inc"
    ;

u32 orxon_vent_spark_percent[] DATA_SECTION(D_L10_00161F84) = {
#include "data_inc/l10/D_L10_00161F84.inc"
};

u32 hero_inside_conditional_help_volume[] DATA_SECTION(D_L10_00161FB8) = {
#include "data_inc/l10/D_L10_00161FB8.inc"
};

u32 quad_layer_count[] DATA_SECTION(D_L10_00161FC0) = {
#include "data_inc/l10/D_L10_00161FC0.inc"
};

u32 quad_layer_alpha_a_selectors[] DATA_SECTION(D_L10_00161FC8) = {
#include "data_inc/l10/D_L10_00161FC8.inc"
};

u32 quad_layer_alpha_b_selectors[] DATA_SECTION(D_L10_00161FD0) = {
#include "data_inc/l10/D_L10_00161FD0.inc"
};

u32 quad_layer_alpha_c_selectors[] DATA_SECTION(D_L10_00161FD8) = {
#include "data_inc/l10/D_L10_00161FD8.inc"
};

u32 quad_layer_alpha_d_selectors[] DATA_SECTION(D_L10_00161FE0) = {
#include "data_inc/l10/D_L10_00161FE0.inc"
};

float burst_spark_vertical_vector_z_scale_gp DATA_SECTION(D_L10_00161FE8) =
#include "data_inc/l10/D_L10_00161FE8.inc"
    ;

float burst_spark_random_vector_z_bias_scale_gp DATA_SECTION(D_L10_00161FEC) =
#include "data_inc/l10/D_L10_00161FEC.inc"
    ;

float burst_spark_random_vector_radius_scale_gp DATA_SECTION(D_L10_00161FF0) =
#include "data_inc/l10/D_L10_00161FF0.inc"
    ;

float burst_spark_vertical_vector_fourth_component_min_gp DATA_SECTION(D_L10_00161FF4) =
#include "data_inc/l10/D_L10_00161FF4.inc"
    ;

float burst_spark_vertical_vector_fourth_component_max_gp DATA_SECTION(D_L10_00161FF8) =
#include "data_inc/l10/D_L10_00161FF8.inc"
    ;

float burst_spark_random_vector_fourth_component_min_gp DATA_SECTION(D_L10_00161FFC) =
#include "data_inc/l10/D_L10_00161FFC.inc"
    ;

float burst_spark_random_vector_fourth_component_max_gp DATA_SECTION(D_L10_00162000) =
#include "data_inc/l10/D_L10_00162000.inc"
    ;

u32 orxon_spark_time1 DATA_SECTION(D_L10_00162004) =
#include "data_inc/l10/D_L10_00162004.inc"
    ;

char orxon_spark_time2[4] DATA_SECTION(D_L10_00162008) =
#include "data_inc/l10/D_L10_00162008.inc"
    ;

char orxon_spark_time3[4] DATA_SECTION(D_L10_0016200C) =
#include "data_inc/l10/D_L10_0016200C.inc"
    ;

float orxon_spark_time_spread DATA_SECTION(D_L10_00162010) =
#include "data_inc/l10/D_L10_00162010.inc"
    ;

float l10_burst_spark_initial_color_from DATA_SECTION(D_L10_00162014) =
#include "data_inc/l10/D_L10_00162014.inc"
    ;

float l10_burst_spark_initial_color_to DATA_SECTION(D_L10_00162018) =
#include "data_inc/l10/D_L10_00162018.inc"
    ;

u32 l10_burst_spark_second_color_from DATA_SECTION(D_L10_0016201C) =
#include "data_inc/l10/D_L10_0016201C.inc"
    ;

u32 l10_burst_spark_second_color_to DATA_SECTION(D_L10_00162020) =
#include "data_inc/l10/D_L10_00162020.inc"
    ;

u32 orxon_spark_interval_min DATA_SECTION(D_L10_00162024) =
#include "data_inc/l10/D_L10_00162024.inc"
    ;

u32 orxon_spark_interval_max DATA_SECTION(D_L10_00162028) =
#include "data_inc/l10/D_L10_00162028.inc"
    ;

char orxon_spark_burst_ticks_min[4] DATA_SECTION(D_L10_0016202C) =
#include "data_inc/l10/D_L10_0016202C.inc"
    ;

u32 orxon_spark_burst_ticks_max DATA_SECTION(D_L10_00162030) =
#include "data_inc/l10/D_L10_00162030.inc"
    ;

char orxon_spark_pause_ticks_min[4] DATA_SECTION(D_L10_00162034) =
#include "data_inc/l10/D_L10_00162034.inc"
    ;

u32 orxon_spark_pause_ticks_max DATA_SECTION(D_L10_00162038) =
#include "data_inc/l10/D_L10_00162038.inc"
    ;

float orxon_smoke_start_speed_z DATA_SECTION(D_L10_0016203C) =
#include "data_inc/l10/D_L10_0016203C.inc"
    ;

u32 orxon_smoke_end_speed_z DATA_SECTION(D_L10_00162040) = 0;

float orxon_smoke_jitter DATA_SECTION(D_L10_00162044) =
#include "data_inc/l10/D_L10_00162044.inc"
    ;

float orxon_smoke_start_size_min DATA_SECTION(D_L10_00162048) =
#include "data_inc/l10/D_L10_00162048.inc"
    ;

float orxon_smoke_start_size_max DATA_SECTION(D_L10_0016204C) =
#include "data_inc/l10/D_L10_0016204C.inc"
    ;

float orxon_smoke_end_size_min DATA_SECTION(D_L10_00162050) =
#include "data_inc/l10/D_L10_00162050.inc"
    ;

float orxon_smoke_end_size_max DATA_SECTION(D_L10_00162054) =
#include "data_inc/l10/D_L10_00162054.inc"
    ;

char orxon_smoke_time1[4] DATA_SECTION(D_L10_00162058) =
#include "data_inc/l10/D_L10_00162058.inc"
    ;

char orxon_smoke_time2[4] DATA_SECTION(D_L10_0016205C) =
#include "data_inc/l10/D_L10_0016205C.inc"
    ;

char orxon_smoke_time3[4] DATA_SECTION(D_L10_00162060) =
#include "data_inc/l10/D_L10_00162060.inc"
    ;

float orxon_smoke_time_spread DATA_SECTION(D_L10_00162064) =
#include "data_inc/l10/D_L10_00162064.inc"
    ;

float l10_timed_spark_initial_color_from DATA_SECTION(D_L10_00162068) =
#include "data_inc/l10/D_L10_00162068.inc"
    ;

float l10_timed_spark_initial_color_to DATA_SECTION(D_L10_0016206C) =
#include "data_inc/l10/D_L10_0016206C.inc"
    ;

u32 l10_timed_spark_second_color_from DATA_SECTION(D_L10_00162070) =
#include "data_inc/l10/D_L10_00162070.inc"
    ;

u32 l10_timed_spark_second_color_to DATA_SECTION(D_L10_00162074) =
#include "data_inc/l10/D_L10_00162074.inc"
    ;

char orxon_smoke_interval_min[4] DATA_SECTION(D_L10_00162078) =
#include "data_inc/l10/D_L10_00162078.inc"
    ;

char orxon_smoke_interval_max[4] DATA_SECTION(D_L10_0016207C) =
#include "data_inc/l10/D_L10_0016207C.inc"
    ;

float height_adjusted_spark_vector_z_adjustment_scale_gp DATA_SECTION(D_L10_00162080) =
#include "data_inc/l10/D_L10_00162080.inc"
    ;

float height_adjusted_spark_random_vector_radius_scale_gp DATA_SECTION(D_L10_00162084) =
#include "data_inc/l10/D_L10_00162084.inc"
    ;

float height_adjusted_spark_first_vector_fourth_component_min_gp DATA_SECTION(D_L10_00162088) =
#include "data_inc/l10/D_L10_00162088.inc"
    ;

float height_adjusted_spark_first_vector_fourth_component_max_gp DATA_SECTION(D_L10_0016208C) =
#include "data_inc/l10/D_L10_0016208C.inc"
    ;

float height_adjusted_spark_random_vector_fourth_component_min_gp DATA_SECTION(D_L10_00162090) =
#include "data_inc/l10/D_L10_00162090.inc"
    ;

float height_adjusted_spark_random_vector_fourth_component_max_gp DATA_SECTION(D_L10_00162094) =
#include "data_inc/l10/D_L10_00162094.inc"
    ;

u32 height_adjusted_spark_base_frame_count_gp DATA_SECTION(D_L10_00162098) =
#include "data_inc/l10/D_L10_00162098.inc"
    ;

char height_adjusted_spark_base_third_frame_count_gp[4] DATA_SECTION(D_L10_0016209C) =
#include "data_inc/l10/D_L10_0016209C.inc"
    ;

float height_adjusted_spark_frame_count_scale_spread_gp DATA_SECTION(D_L10_001620A0) =
#include "data_inc/l10/D_L10_001620A0.inc"
    ;

u32 l10_height_adjusted_spark_initial_color_from DATA_SECTION(D_L10_001620A4) =
#include "data_inc/l10/D_L10_001620A4.inc"
    ;

u32 l10_height_adjusted_spark_initial_color_to DATA_SECTION(D_L10_001620A8) =
#include "data_inc/l10/D_L10_001620A8.inc"
    ;

u32 l10_height_adjusted_spark_second_color_from DATA_SECTION(D_L10_001620AC) =
#include "data_inc/l10/D_L10_001620AC.inc"
    ;

u32 l10_height_adjusted_spark_second_color_to DATA_SECTION(D_L10_001620B0) =
#include "data_inc/l10/D_L10_001620B0.inc"
    ;

u32 height_adjusted_spark_timer_reset_min_gp DATA_SECTION(D_L10_001620B4) =
#include "data_inc/l10/D_L10_001620B4.inc"
    ;

u32 height_adjusted_spark_timer_reset_max_gp DATA_SECTION(D_L10_001620B8) =
#include "data_inc/l10/D_L10_001620B8.inc"
    ;

u32 orxon_drip_burst_ticks_min DATA_SECTION(D_L10_001620BC) =
#include "data_inc/l10/D_L10_001620BC.inc"
    ;

u32 height_adjusted_spark_active_duration_max_gp DATA_SECTION(D_L10_001620C0) =
#include "data_inc/l10/D_L10_001620C0.inc"
    ;

char height_adjusted_spark_pause_duration_min_gp[4] DATA_SECTION(D_L10_001620C4) =
#include "data_inc/l10/D_L10_001620C4.inc"
    ;

u32 height_adjusted_spark_pause_duration_max_gp DATA_SECTION(D_L10_001620C8) =
#include "data_inc/l10/D_L10_001620C8.inc"
    ;

u32 l10_height_adjusted_spark_lookup_index_and_flags DATA_SECTION(D_L10_001620CC) =
#include "data_inc/l10/D_L10_001620CC.inc"
    ;

u32 height_adjusted_spark_height_derived_frame_count_scale_gp[] DATA_SECTION(D_L10_001620D0) = {
#include "data_inc/l10/D_L10_001620D0.inc"
};
