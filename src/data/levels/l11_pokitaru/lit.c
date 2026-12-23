/* Level 11 (Pokitaru), its data records
   lit: 0x0015F000 to 0x00162818
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/menu.h"
#include "structs/moby.h"

u32 D_L11_0015F000[] DATA_SECTION(D_L11_0015F000) = {
#include "data_inc/l11/D_L11_0015F000.inc"
};

char D_L11_0015F3C8[] DATA_SECTION(D_L11_0015F3C8) =
#include "data_inc/l11/D_L11_0015F3C8.inc"
    ;

char D_L11_0015F3D0[] DATA_SECTION(D_L11_0015F3D0) =
#include "data_inc/l11/D_L11_0015F3D0.inc"
    ;

char D_L11_0015F3D8[] DATA_SECTION(D_L11_0015F3D8) =
#include "data_inc/l11/D_L11_0015F3D8.inc"
    ;

char D_L11_0015F3E0[] DATA_SECTION(D_L11_0015F3E0) =
#include "data_inc/l11/D_L11_0015F3E0.inc"
    ;

u32 D_L11_0015F3E8[] DATA_SECTION(D_L11_0015F3E8) = {
#include "data_inc/l11/D_L11_0015F3E8.inc"
};

float pokitaru_fade_level[9] DATA_SECTION(D_L11_0015F4FC) = {0};

u32 pokitaru_effect_texture_data_base[] DATA_SECTION(D_L11_0015F520) = {
#include "data_inc/l11/D_L11_0015F520.inc"
};

float pokitaru_zero_vec[5] DATA_SECTION(D_L11_0015F660) = {0};

float pokitaru_help_message_owner[] DATA_SECTION(D_L11_0015F674) = {
#include "data_inc/l11/D_L11_0015F674.inc"
};

int pokitaru_game_mode[2] DATA_SECTION(D_L11_0015F6A8) = {0};

int pokitaru_frame_count[14] DATA_SECTION(D_L11_0015F6B0) = {0};

int pokitaru_occl_fallback_mode[12] DATA_SECTION(D_L11_0015F6E8) = {0};

float pokitaru_death_height[2] DATA_SECTION(D_L11_0015F718) = {0};

int pokitaru_banner_frames_left[] DATA_SECTION(D_L11_0015F720) = {
#include "data_inc/l11/D_L11_0015F720.inc"
};

float pokitaru_hero_hover_end_tap_timer[] DATA_SECTION(D_L11_0015F758) = {
#include "data_inc/l11/D_L11_0015F758.inc"
};

int pokitaru_look_stat_timer DATA_SECTION(D_L11_0015F768) = {0};

u32 pokitaru_look_stat_count[] DATA_SECTION(D_L11_0015F76C) = {
#include "data_inc/l11/D_L11_0015F76C.inc"
};

short pokitaru_hero_run_step_start_frames[] DATA_SECTION(D_L11_0015F7B8) = {
#include "data_inc/l11/D_L11_0015F7B8.inc"
};

u32 pokitaru_hero_run_step_start_frames_1[] DATA_SECTION(D_L11_0015F7BC) = {
#include "data_inc/l11/D_L11_0015F7BC.inc"
};

short pokitaru_hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L11_0015F7C8) = {
#include "data_inc/l11/D_L11_0015F7C8.inc"
};

u32 pokitaru_mission_state_at_load[] DATA_SECTION(D_L11_0015FD08) = {
#include "data_inc/l11/D_L11_0015FD08.inc"
};

char D_L11_0015FD48[16] DATA_SECTION(D_L11_0015FD48) =
#include "data_inc/l11/D_L11_0015FD48.inc"
    ;

char D_L11_0015FD58[16] DATA_SECTION(D_L11_0015FD58) =
#include "data_inc/l11/D_L11_0015FD58.inc"
    ;

char D_L11_0015FD68[16] DATA_SECTION(D_L11_0015FD68) =
#include "data_inc/l11/D_L11_0015FD68.inc"
    ;

char D_L11_0015FD78[16] DATA_SECTION(D_L11_0015FD78) =
#include "data_inc/l11/D_L11_0015FD78.inc"
    ;

char D_L11_0015FD88[16] DATA_SECTION(D_L11_0015FD88) =
#include "data_inc/l11/D_L11_0015FD88.inc"
    ;

char D_L11_0015FD98[16] DATA_SECTION(D_L11_0015FD98) =
#include "data_inc/l11/D_L11_0015FD98.inc"
    ;

char D_L11_0015FDA8[16] DATA_SECTION(D_L11_0015FDA8) =
#include "data_inc/l11/D_L11_0015FDA8.inc"
    ;

char D_L11_0015FDB8[16] DATA_SECTION(D_L11_0015FDB8) =
#include "data_inc/l11/D_L11_0015FDB8.inc"
    ;

char D_L11_0015FDC8[16] DATA_SECTION(D_L11_0015FDC8) =
#include "data_inc/l11/D_L11_0015FDC8.inc"
    ;

char D_L11_0015FDD8[16] DATA_SECTION(D_L11_0015FDD8) =
#include "data_inc/l11/D_L11_0015FDD8.inc"
    ;

char D_L11_0015FDE8[16] DATA_SECTION(D_L11_0015FDE8) =
#include "data_inc/l11/D_L11_0015FDE8.inc"
    ;

char D_L11_0015FDF8[16] DATA_SECTION(D_L11_0015FDF8) =
#include "data_inc/l11/D_L11_0015FDF8.inc"
    ;

char D_L11_0015FE08[16] DATA_SECTION(D_L11_0015FE08) =
#include "data_inc/l11/D_L11_0015FE08.inc"
    ;

char D_L11_0015FE18[16] DATA_SECTION(D_L11_0015FE18) =
#include "data_inc/l11/D_L11_0015FE18.inc"
    ;

char D_L11_0015FE28[16] DATA_SECTION(D_L11_0015FE28) =
#include "data_inc/l11/D_L11_0015FE28.inc"
    ;

char D_L11_0015FE38[16] DATA_SECTION(D_L11_0015FE38) =
#include "data_inc/l11/D_L11_0015FE38.inc"
    ;

char D_L11_0015FE48[16] DATA_SECTION(D_L11_0015FE48) =
#include "data_inc/l11/D_L11_0015FE48.inc"
    ;

char D_L11_0015FE58[16] DATA_SECTION(D_L11_0015FE58) =
#include "data_inc/l11/D_L11_0015FE58.inc"
    ;

u32 D_L11_0015FE68[] DATA_SECTION(D_L11_0015FE68) = {
#include "data_inc/l11/D_L11_0015FE68.inc"
};

char D_L11_0015FED0[] DATA_SECTION(D_L11_0015FED0) =
#include "data_inc/l11/D_L11_0015FED0.inc"
    ;

char D_L11_0015FED8[16] DATA_SECTION(D_L11_0015FED8) =
#include "data_inc/l11/D_L11_0015FED8.inc"
    ;

char D_L11_0015FEE8[16] DATA_SECTION(D_L11_0015FEE8) =
#include "data_inc/l11/D_L11_0015FEE8.inc"
    ;

char D_L11_0015FEF8[16] DATA_SECTION(D_L11_0015FEF8) =
#include "data_inc/l11/D_L11_0015FEF8.inc"
    ;

char D_L11_0015FF08[16] DATA_SECTION(D_L11_0015FF08) =
#include "data_inc/l11/D_L11_0015FF08.inc"
    ;

char D_L11_0015FF18[16] DATA_SECTION(D_L11_0015FF18) =
#include "data_inc/l11/D_L11_0015FF18.inc"
    ;

char D_L11_0015FF28[16] DATA_SECTION(D_L11_0015FF28) =
#include "data_inc/l11/D_L11_0015FF28.inc"
    ;

char D_L11_0015FF38[16] DATA_SECTION(D_L11_0015FF38) =
#include "data_inc/l11/D_L11_0015FF38.inc"
    ;

char D_L11_0015FF48[16] DATA_SECTION(D_L11_0015FF48) =
#include "data_inc/l11/D_L11_0015FF48.inc"
    ;

char D_L11_0015FF58[16] DATA_SECTION(D_L11_0015FF58) =
#include "data_inc/l11/D_L11_0015FF58.inc"
    ;

char D_L11_0015FF68[16] DATA_SECTION(D_L11_0015FF68) =
#include "data_inc/l11/D_L11_0015FF68.inc"
    ;

char D_L11_0015FF78[16] DATA_SECTION(D_L11_0015FF78) =
#include "data_inc/l11/D_L11_0015FF78.inc"
    ;

char D_L11_0015FF88[16] DATA_SECTION(D_L11_0015FF88) =
#include "data_inc/l11/D_L11_0015FF88.inc"
    ;

u32 D_L11_0015FF98[] DATA_SECTION(D_L11_0015FF98) = {
#include "data_inc/l11/D_L11_0015FF98.inc"
};

u8 D_L11_00160000 DATA_SECTION(D_L11_00160000) =
#include "data_inc/l11/D_L11_00160000.inc"
    ;

u8 D_L11_00160001[] DATA_SECTION(D_L11_00160001) = {
#include "data_inc/l11/D_L11_00160001.inc"
};

u8 D_L11_00160005[] DATA_SECTION(D_L11_00160005) = {
#include "data_inc/l11/D_L11_00160005.inc"
};

u16 D_L11_00160012[] DATA_SECTION(D_L11_00160012) = {
#include "data_inc/l11/D_L11_00160012.inc"
};

u16 D_L11_00160016 DATA_SECTION(D_L11_00160016) =
#include "data_inc/l11/D_L11_00160016.inc"
    ;

u8 D_L11_00160018[] DATA_SECTION(D_L11_00160018) = {
#include "data_inc/l11/D_L11_00160018.inc"
};

char D_L11_00160031[11] DATA_SECTION(D_L11_00160031) =
#include "data_inc/l11/D_L11_00160031.inc"
    ;

int pokitaru_free_moby_slot_count DATA_SECTION(D_L11_0016003C) = {0};

u32 D_L11_00160040[6] DATA_SECTION(D_L11_00160040) = {0};

u32 pokitaru_mobys[3] DATA_SECTION(D_L11_00160058) = {0};

u32 pokitaru_updated_mobys[4] DATA_SECTION(D_L11_00160064) = {0};

u32 pokitaru_moby_group_count[] DATA_SECTION(D_L11_00160074) = {
#include "data_inc/l11/D_L11_00160074.inc"
};

u32 pokitaru_cuboids[] DATA_SECTION(D_L11_0016016C) = {
#include "data_inc/l11/D_L11_0016016C.inc"
};

char D_L11_001601B8[8] DATA_SECTION(D_L11_001601B8) =
#include "data_inc/l11/D_L11_001601B8.inc"
    ;

u32 D_L11_001601C0[] DATA_SECTION(D_L11_001601C0) = {
#include "data_inc/l11/D_L11_001601C0.inc"
};

int D_L11_00160328[2] DATA_SECTION(D_L11_00160328) = {0};

MenuTextItem D_L11_00160330 DATA_SECTION(D_L11_00160330) = {0};
DATA_ALIGNMENT(D_L11_00160330, u32);

u32 D_L11_00160340[] DATA_SECTION(D_L11_00160340) = {
#include "data_inc/l11/D_L11_00160340.inc"
};

u32 D_L11_0016048C[] DATA_SECTION(D_L11_0016048C) = {
#include "data_inc/l11/D_L11_0016048C.inc"
};

char D_L11_00160710[16] DATA_SECTION(D_L11_00160710) =
#include "data_inc/l11/D_L11_00160710.inc"
    ;

char D_L11_00160720[16] DATA_SECTION(D_L11_00160720) =
#include "data_inc/l11/D_L11_00160720.inc"
    ;

char D_L11_00160730[16] DATA_SECTION(D_L11_00160730) =
#include "data_inc/l11/D_L11_00160730.inc"
    ;

char D_L11_00160740[16] DATA_SECTION(D_L11_00160740) =
#include "data_inc/l11/D_L11_00160740.inc"
    ;

char D_L11_00160750[] DATA_SECTION(D_L11_00160750) =
#include "data_inc/l11/D_L11_00160750.inc"
    ;

char D_L11_00160760[16] DATA_SECTION(D_L11_00160760) =
#include "data_inc/l11/D_L11_00160760.inc"
    ;

char D_L11_00160770[16] DATA_SECTION(D_L11_00160770) =
#include "data_inc/l11/D_L11_00160770.inc"
    ;

char D_L11_00160780[16] DATA_SECTION(D_L11_00160780) =
#include "data_inc/l11/D_L11_00160780.inc"
    ;

char D_L11_00160790[16] DATA_SECTION(D_L11_00160790) =
#include "data_inc/l11/D_L11_00160790.inc"
    ;

u32 D_L11_001607A0[] DATA_SECTION(D_L11_001607A0) = {
#include "data_inc/l11/D_L11_001607A0.inc"
};

u32 l11_screen_triangle_strip_setup_gif_tag_template[] DATA_SECTION(D_L11_00160960) = {
#include "data_inc/l11/D_L11_00160960.inc"
};

u32 l11_screen_triangle_strip_vertex_gif_tag_template[] DATA_SECTION(D_L11_00160970) = {
#include "data_inc/l11/D_L11_00160970.inc"
};

char D_L11_00160C88[8] DATA_SECTION(D_L11_00160C88) =
#include "data_inc/l11/D_L11_00160C88.inc"
    ;

u32 D_L11_00160C90[] DATA_SECTION(D_L11_00160C90) = {
#include "data_inc/l11/D_L11_00160C90.inc"
};

char D_L11_00160CA0[8] DATA_SECTION(D_L11_00160CA0) =
#include "data_inc/l11/D_L11_00160CA0.inc"
    ;

char D_L11_00160CA8[8] DATA_SECTION(D_L11_00160CA8) =
#include "data_inc/l11/D_L11_00160CA8.inc"
    ;

char D_L11_00160CB0[] DATA_SECTION(D_L11_00160CB0) =
#include "data_inc/l11/D_L11_00160CB0.inc"
    ;

u32 D_L11_00160CB8[] DATA_SECTION(D_L11_00160CB8) = {
#include "data_inc/l11/D_L11_00160CB8.inc"
};

char D_L11_00160CD0[8] DATA_SECTION(D_L11_00160CD0) =
#include "data_inc/l11/D_L11_00160CD0.inc"
    ;

char D_L11_00160CD8[8] DATA_SECTION(D_L11_00160CD8) =
#include "data_inc/l11/D_L11_00160CD8.inc"
    ;

char D_L11_00160CE0[8] DATA_SECTION(D_L11_00160CE0) =
#include "data_inc/l11/D_L11_00160CE0.inc"
    ;

char D_L11_00160CE8[8] DATA_SECTION(D_L11_00160CE8) =
#include "data_inc/l11/D_L11_00160CE8.inc"
    ;

char D_L11_00160CF0[8] DATA_SECTION(D_L11_00160CF0) =
#include "data_inc/l11/D_L11_00160CF0.inc"
    ;

char D_L11_00160CF8[8] DATA_SECTION(D_L11_00160CF8) =
#include "data_inc/l11/D_L11_00160CF8.inc"
    ;

char D_L11_00160D00[] DATA_SECTION(D_L11_00160D00) =
#include "data_inc/l11/D_L11_00160D00.inc"
    ;

u32 D_L11_00160D08[] DATA_SECTION(D_L11_00160D08) = {
#include "data_inc/l11/D_L11_00160D08.inc"
};

u32 D_L11_00160D20[] DATA_SECTION(D_L11_00160D20) = {
#include "data_inc/l11/D_L11_00160D20.inc"
};

char D_L11_00160D30[8] DATA_SECTION(D_L11_00160D30) =
#include "data_inc/l11/D_L11_00160D30.inc"
    ;

u32 D_L11_00160D38[] DATA_SECTION(D_L11_00160D38) = {
#include "data_inc/l11/D_L11_00160D38.inc"
};

char D_L11_00160D50[8] DATA_SECTION(D_L11_00160D50) =
#include "data_inc/l11/D_L11_00160D50.inc"
    ;

u32 D_L11_00160D58[] DATA_SECTION(D_L11_00160D58) = {
#include "data_inc/l11/D_L11_00160D58.inc"
};

u32 D_L11_00160D68[] DATA_SECTION(D_L11_00160D68) = {
#include "data_inc/l11/D_L11_00160D68.inc"
};

char D_L11_00160D78[8] DATA_SECTION(D_L11_00160D78) =
#include "data_inc/l11/D_L11_00160D78.inc"
    ;

u32 D_L11_00160D80[] DATA_SECTION(D_L11_00160D80) = {
#include "data_inc/l11/D_L11_00160D80.inc"
};

u32 D_L11_00160D98[2] DATA_SECTION(D_L11_00160D98) = {0};

char D_L11_00160DA0[8] DATA_SECTION(D_L11_00160DA0) =
#include "data_inc/l11/D_L11_00160DA0.inc"
    ;

u32 D_L11_00160DA8[] DATA_SECTION(D_L11_00160DA8) = {
#include "data_inc/l11/D_L11_00160DA8.inc"
};

char D_L11_00160DC0[16] DATA_SECTION(D_L11_00160DC0) =
#include "data_inc/l11/D_L11_00160DC0.inc"
    ;

char D_L11_00160DD0[16] DATA_SECTION(D_L11_00160DD0) =
#include "data_inc/l11/D_L11_00160DD0.inc"
    ;

char D_L11_00160DE0[16] DATA_SECTION(D_L11_00160DE0) =
#include "data_inc/l11/D_L11_00160DE0.inc"
    ;

char D_L11_00160DF0[16] DATA_SECTION(D_L11_00160DF0) =
#include "data_inc/l11/D_L11_00160DF0.inc"
    ;

char D_L11_00160E00[16] DATA_SECTION(D_L11_00160E00) =
#include "data_inc/l11/D_L11_00160E00.inc"
    ;

char D_L11_00160E10[16] DATA_SECTION(D_L11_00160E10) =
#include "data_inc/l11/D_L11_00160E10.inc"
    ;

char D_L11_00160E20[16] DATA_SECTION(D_L11_00160E20) =
#include "data_inc/l11/D_L11_00160E20.inc"
    ;

char D_L11_00160E30[16] DATA_SECTION(D_L11_00160E30) =
#include "data_inc/l11/D_L11_00160E30.inc"
    ;

char D_L11_00160E40[16] DATA_SECTION(D_L11_00160E40) =
#include "data_inc/l11/D_L11_00160E40.inc"
    ;

char D_L11_00160E50[16] DATA_SECTION(D_L11_00160E50) =
#include "data_inc/l11/D_L11_00160E50.inc"
    ;

char D_L11_00160E60[16] DATA_SECTION(D_L11_00160E60) =
#include "data_inc/l11/D_L11_00160E60.inc"
    ;

char D_L11_00160E70[16] DATA_SECTION(D_L11_00160E70) =
#include "data_inc/l11/D_L11_00160E70.inc"
    ;

char D_L11_00160E80[16] DATA_SECTION(D_L11_00160E80) =
#include "data_inc/l11/D_L11_00160E80.inc"
    ;

char D_L11_00160E90[16] DATA_SECTION(D_L11_00160E90) =
#include "data_inc/l11/D_L11_00160E90.inc"
    ;

char D_L11_00160EA0[16] DATA_SECTION(D_L11_00160EA0) =
#include "data_inc/l11/D_L11_00160EA0.inc"
    ;

char D_L11_00160EB0[16] DATA_SECTION(D_L11_00160EB0) =
#include "data_inc/l11/D_L11_00160EB0.inc"
    ;

char D_L11_00160EC0[8] DATA_SECTION(D_L11_00160EC0) =
#include "data_inc/l11/D_L11_00160EC0.inc"
    ;

char D_L11_00160EC8[] DATA_SECTION(D_L11_00160EC8) =
#include "data_inc/l11/D_L11_00160EC8.inc"
    ;

char D_L11_00160ED8[] DATA_SECTION(D_L11_00160ED8) =
#include "data_inc/l11/D_L11_00160ED8.inc"
    ;

char D_L11_00160EE0[16] DATA_SECTION(D_L11_00160EE0) =
#include "data_inc/l11/D_L11_00160EE0.inc"
    ;

char D_L11_00160EF0[8] DATA_SECTION(D_L11_00160EF0) =
#include "data_inc/l11/D_L11_00160EF0.inc"
    ;

char D_L11_00160EF8[8] DATA_SECTION(D_L11_00160EF8) =
#include "data_inc/l11/D_L11_00160EF8.inc"
    ;

char D_L11_00160F00[8] DATA_SECTION(D_L11_00160F00) =
#include "data_inc/l11/D_L11_00160F00.inc"
    ;

u32 D_L11_00160F08[] DATA_SECTION(D_L11_00160F08) = {
#include "data_inc/l11/D_L11_00160F08.inc"
};

char D_L11_00160F20[8] DATA_SECTION(D_L11_00160F20) =
#include "data_inc/l11/D_L11_00160F20.inc"
    ;

u32 D_L11_00160F28[] DATA_SECTION(D_L11_00160F28) = {
#include "data_inc/l11/D_L11_00160F28.inc"
};

u32 l11_gif_packet_cursor[] DATA_SECTION(D_L11_00161240) = {
#include "data_inc/l11/D_L11_00161240.inc"
};

u8 pokitaru_underwater_screen_tint_r DATA_SECTION(D_L11_00161280) =
#include "data_inc/l11/D_L11_00161280.inc"
    ;

u8 pokitaru_underwater_screen_tint_g DATA_SECTION(D_L11_00161281) =
#include "data_inc/l11/D_L11_00161281.inc"
    ;

u8 pokitaru_underwater_screen_tint_b DATA_SECTION(D_L11_00161282) =
#include "data_inc/l11/D_L11_00161282.inc"
    ;

u8 pokitaru_underwater_screen_tint_a DATA_SECTION(D_L11_00161283) =
#include "data_inc/l11/D_L11_00161283.inc"
    ;

u8 pokitaru_water_fog_red DATA_SECTION(D_L11_00161284) =
#include "data_inc/l11/D_L11_00161284.inc"
    ;

u8 pokitaru_water_fog_green DATA_SECTION(D_L11_00161285) =
#include "data_inc/l11/D_L11_00161285.inc"
    ;

u16 pokitaru_water_fog_blue DATA_SECTION(D_L11_00161286) =
#include "data_inc/l11/D_L11_00161286.inc"
    ;

int pokitaru_water_fog_near_dist DATA_SECTION(D_L11_00161288) = {0};

float pokitaru_water_fog_far_dist DATA_SECTION(D_L11_0016128C) =
#include "data_inc/l11/D_L11_0016128C.inc"
    ;

float pokitaru_water_fog_near_intensity DATA_SECTION(D_L11_00161290) =
#include "data_inc/l11/D_L11_00161290.inc"
    ;

u32 pokitaru_water_fog_far_intensity[] DATA_SECTION(D_L11_00161294) = {
#include "data_inc/l11/D_L11_00161294.inc"
};

int pokitaru_pool_draw_tiles DATA_SECTION(D_L11_00161350) = {0};

int pokitaru_pool_draw_places DATA_SECTION(D_L11_00161354) = {0};

int pokitaru_pool_draw_count DATA_SECTION(D_L11_00161358) = {0};

int D_L11_0016135C DATA_SECTION(D_L11_0016135C) = {0};

float D_L11_00161360 DATA_SECTION(D_L11_00161360) = 0;

float D_L11_00161364 DATA_SECTION(D_L11_00161364) = 0;

float pokitaru_ocean_tide_z DATA_SECTION(D_L11_00161368) = 0;

u32 D_L11_0016136C[] DATA_SECTION(D_L11_0016136C) = {
#include "data_inc/l11/D_L11_0016136C.inc"
};

float resort_owner_walk_speed DATA_SECTION(D_L11_00161460) =
#include "data_inc/l11/D_L11_00161460.inc"
    ;

float resort_owner_run_speed[] DATA_SECTION(D_L11_00161464) = {
#include "data_inc/l11/D_L11_00161464.inc"
};

float l11_resort_owner_boat_seat_offset[] DATA_SECTION(D_L11_00161470) = {
#include "data_inc/l11/D_L11_00161470.inc"
};

short l11_resort_owner_boat_seat_rotation[8] DATA_SECTION(D_L11_00161480) = {0};

float l11_resort_owner_boat_exit_offset[] DATA_SECTION(D_L11_00161490) = {
#include "data_inc/l11/D_L11_00161490.inc"
};

float resort_owner_approach_offset_up DATA_SECTION(D_L11_001614A0) =
#include "data_inc/l11/D_L11_001614A0.inc"
    ;

float resort_owner_approach_offset_side DATA_SECTION(D_L11_001614A4) =
#include "data_inc/l11/D_L11_001614A4.inc"
    ;

u32 resort_owner_approach_offset_forward[] DATA_SECTION(D_L11_001614A8) = {
#include "data_inc/l11/D_L11_001614A8.inc"
};

float pokitaru_teleporter_accel DATA_SECTION(D_L11_001619A0) =
#include "data_inc/l11/D_L11_001619A0.inc"
    ;

float pokitaru_teleporter_decel DATA_SECTION(D_L11_001619A4) =
#include "data_inc/l11/D_L11_001619A4.inc"
    ;

u32 pokitaru_teleporter_max_speed[] DATA_SECTION(D_L11_001619A8) = {
#include "data_inc/l11/D_L11_001619A8.inc"
};

u32 l11_teleporter_ring_blend_a_selector DATA_SECTION(D_L11_001619B0) = 0;

u32 l11_teleporter_ring_blend_b_selector DATA_SECTION(D_L11_001619B4) =
#include "data_inc/l11/D_L11_001619B4.inc"
    ;

u32 l11_teleporter_ring_blend_c_selector DATA_SECTION(D_L11_001619B8) = 0;

u32 l11_teleporter_ring_blend_d_selector DATA_SECTION(D_L11_001619BC) =
#include "data_inc/l11/D_L11_001619BC.inc"
    ;

u32 l11_teleporter_ring_effect_texture_index DATA_SECTION(D_L11_001619C0) =
#include "data_inc/l11/D_L11_001619C0.inc"
    ;

u32 l11_teleporter_ring_vertex_color DATA_SECTION(D_L11_001619C4) =
#include "data_inc/l11/D_L11_001619C4.inc"
    ;

u32 pokitaru_teleporter_ring_height[] DATA_SECTION(D_L11_001619C8) = {
#include "data_inc/l11/D_L11_001619C8.inc"
};

u32 blarg_ship_shot_trail_color_a DATA_SECTION(D_L11_00161E50) =
#include "data_inc/l11/D_L11_00161E50.inc"
    ;

u32 blarg_ship_shot_trail_color_b DATA_SECTION(D_L11_00161E54) =
#include "data_inc/l11/D_L11_00161E54.inc"
    ;

char blarg_ship_shot_trail_life_ticks[4] DATA_SECTION(D_L11_00161E58) =
#include "data_inc/l11/D_L11_00161E58.inc"
    ;

u32 blarg_ship_shot_trail_size DATA_SECTION(D_L11_00161E5C) =
#include "data_inc/l11/D_L11_00161E5C.inc"
    ;

float blarg_ship_shot_trail_speed_scale DATA_SECTION(D_L11_00161E60) =
#include "data_inc/l11/D_L11_00161E60.inc"
    ;

float boat_top_speed DATA_SECTION(D_L11_00161E64) =
#include "data_inc/l11/D_L11_00161E64.inc"
    ;

float boat_turn_acceleration DATA_SECTION(D_L11_00161E68) =
#include "data_inc/l11/D_L11_00161E68.inc"
    ;

float boat_turn_speed[] DATA_SECTION(D_L11_00161E6C) = {
#include "data_inc/l11/D_L11_00161E6C.inc"
};

float boat_camera_distance DATA_SECTION(D_L11_00161E7C) =
#include "data_inc/l11/D_L11_00161E7C.inc"
    ;

u32 boat_camera_height[] DATA_SECTION(D_L11_00161E80) = {
#include "data_inc/l11/D_L11_00161E80.inc"
};

float pokitaru_wave_texture_scale[] DATA_SECTION(D_L11_00161E88) = {
#include "data_inc/l11/D_L11_00161E88.inc"
};

u32 wave_offset DATA_SECTION(D_L11_00161E98) = 0;

u32 D_L11_00161E9C[3] DATA_SECTION(D_L11_00161E9C) = {0};

float pokitaru_ocean_height DATA_SECTION(D_L11_00161EA8) = 0;

u32 pokitaru_ocean_base_height[] DATA_SECTION(D_L11_00161EAC) = {
#include "data_inc/l11/D_L11_00161EAC.inc"
};

float building_bridge_height_offset DATA_SECTION(D_L11_00161F3C) =
#include "data_inc/l11/D_L11_00161F3C.inc"
    ;

float building_bridge_child_axis2_offset_length DATA_SECTION(D_L11_00161F40) =
#include "data_inc/l11/D_L11_00161F40.inc"
    ;

float building_bridge_side_offset DATA_SECTION(D_L11_00161F44) =
#include "data_inc/l11/D_L11_00161F44.inc"
    ;

float building_bridge_fold_rotation_x_degrees DATA_SECTION(D_L11_00161F48) =
#include "data_inc/l11/D_L11_00161F48.inc"
    ;

float building_bridge_tilt_deg[] DATA_SECTION(D_L11_00161F4C) = {
#include "data_inc/l11/D_L11_00161F4C.inc"
};

float building_bridge_fold_rotation_x_progress DATA_SECTION(D_L11_00161F54) = 0;

float building_bridge_left_swing_progress DATA_SECTION(D_L11_00161F58) = 0;

float building_bridge_even_source_child_rotation_x_progress DATA_SECTION(D_L11_00161F5C) = 0;

float building_bridge_odd_turn_progress DATA_SECTION(D_L11_00161F60) = 0;

float building_bridge_even_attached_child_rotation_y_progress DATA_SECTION(D_L11_00161F64) = 0;

float building_bridge_final_child_axis0_spacing_progress DATA_SECTION(D_L11_00161F68) = 0;

float building_bridge_camera_pose_blend_progress DATA_SECTION(D_L11_00161F6C) = 0;

float building_bridge_fold_rotation_x_progress_step DATA_SECTION(D_L11_00161F70) = 0;

float building_bridge_odd_source_child_rotation_x_progress_step DATA_SECTION(D_L11_00161F74) = 0;

float building_bridge_even_source_child_rotation_x_progress_step DATA_SECTION(D_L11_00161F78) = 0;

float building_bridge_odd_attached_child_rotation_y_progress_step DATA_SECTION(D_L11_00161F7C) = 0;

float building_bridge_even_attached_child_rotation_y_progress_step DATA_SECTION(D_L11_00161F80) = 0;

float building_bridge_final_child_axis0_spacing_progress_step DATA_SECTION(D_L11_00161F84) = 0;

float building_bridge_camera_pose_blend_progress_step DATA_SECTION(D_L11_00161F88) = 0;

float building_bridge_attached_child_source_axis2_offset_length DATA_SECTION(D_L11_00161F8C) =
#include "data_inc/l11/D_L11_00161F8C.inc"
    ;

float building_bridge_attached_child_source_axis1_offset_length DATA_SECTION(D_L11_00161F90) =
#include "data_inc/l11/D_L11_00161F90.inc"
    ;

float building_bridge_attached_child_rotation_y_degrees DATA_SECTION(D_L11_00161F94) =
#include "data_inc/l11/D_L11_00161F94.inc"
    ;

char building_bridge_slider_height[8] DATA_SECTION(D_L11_00161F98) =
#include "data_inc/l11/D_L11_00161F98.inc"
    ;

Moby *building_bridge_fourth_mobys[4] DATA_SECTION(D_L11_00161FA0) = {0};

Moby *building_bridge_second_mobys[4] DATA_SECTION(D_L11_00161FB0) = {0};

Moby *building_bridge_third_mobys[4] DATA_SECTION(D_L11_00161FC0) = {0};

float fan_bridge_row_offset DATA_SECTION(D_L11_00161FD0) =
#include "data_inc/l11/D_L11_00161FD0.inc"
    ;

float fan_bridge_side_offset DATA_SECTION(D_L11_00161FD4) =
#include "data_inc/l11/D_L11_00161FD4.inc"
    ;

float fan_bridge_child_offset[] DATA_SECTION(D_L11_00161FD8) = {
#include "data_inc/l11/D_L11_00161FD8.inc"
};

int fan_bridge_cleared_word DATA_SECTION(D_L11_00161FE4) = {0};

float fan_bridge_camera_accel DATA_SECTION(D_L11_00161FE8) =
#include "data_inc/l11/D_L11_00161FE8.inc"
    ;

float fan_bridge_camera_decel DATA_SECTION(D_L11_00161FEC) =
#include "data_inc/l11/D_L11_00161FEC.inc"
    ;

float fan_bridge_camera_max_speed DATA_SECTION(D_L11_00161FF0) =
#include "data_inc/l11/D_L11_00161FF0.inc"
    ;

int pokitaru_pool_tile_count DATA_SECTION(D_L11_00161FF4) = {0};

float seesaw_hero_offset_scale DATA_SECTION(D_L11_00161FF8) =
#include "data_inc/l11/D_L11_00161FF8.inc"
    ;

float seesaw_spring_factor DATA_SECTION(D_L11_00161FFC) =
#include "data_inc/l11/D_L11_00161FFC.inc"
    ;

float seesaw_damping_factor DATA_SECTION(D_L11_00162000) =
#include "data_inc/l11/D_L11_00162000.inc"
    ;

float seesaw_min_push_rate_deg DATA_SECTION(D_L11_00162004) =
#include "data_inc/l11/D_L11_00162004.inc"
    ;

float seesaw_push_rate_deg DATA_SECTION(D_L11_00162008) =
#include "data_inc/l11/D_L11_00162008.inc"
    ;

float seesaw_spring_rate_deg DATA_SECTION(D_L11_0016200C) =
#include "data_inc/l11/D_L11_0016200C.inc"
    ;

float seesaw_damping_rate_deg DATA_SECTION(D_L11_00162010) =
#include "data_inc/l11/D_L11_00162010.inc"
    ;

float seesaw_slip_angle_deg DATA_SECTION(D_L11_00162014) =
#include "data_inc/l11/D_L11_00162014.inc"
    ;

float psytcopus_knockback_base_gravity_gp DATA_SECTION(D_L11_00162018) =
#include "data_inc/l11/D_L11_00162018.inc"
    ;

float psytcopus_hurt_knockback_base_vertical_speed_gp DATA_SECTION(D_L11_0016201C) =
#include "data_inc/l11/D_L11_0016201C.inc"
    ;

float psytcopus_hurt_knockback_base_horizontal_speed_gp DATA_SECTION(D_L11_00162020) =
#include "data_inc/l11/D_L11_00162020.inc"
    ;

float psytcopus_death_knockback_base_vertical_speed_gp DATA_SECTION(D_L11_00162024) =
#include "data_inc/l11/D_L11_00162024.inc"
    ;

float psytcopus_death_knockback_base_horizontal_speed_gp DATA_SECTION(D_L11_00162028) =
#include "data_inc/l11/D_L11_00162028.inc"
    ;

u32 psytcopus_scale_factor[] DATA_SECTION(D_L11_0016202C) = {
#include "data_inc/l11/D_L11_0016202C.inc"
};

float psytcopus_sphere_offset_forward DATA_SECTION(D_L11_00162058) =
#include "data_inc/l11/D_L11_00162058.inc"
    ;

float psytcopus_sphere_offset_up DATA_SECTION(D_L11_0016205C) =
#include "data_inc/l11/D_L11_0016205C.inc"
    ;

float ship_board_radius DATA_SECTION(D_L11_00162060) = 0;

float ship_start_speed[] DATA_SECTION(D_L11_00162064) = {
#include "data_inc/l11/D_L11_00162064.inc"
};

float ship_launch_accel DATA_SECTION(D_L11_00162078) =
#include "data_inc/l11/D_L11_00162078.inc"
    ;

float ship_cruise_accel DATA_SECTION(D_L11_0016207C) =
#include "data_inc/l11/D_L11_0016207C.inc"
    ;

char ship_launch_frames[4] DATA_SECTION(D_L11_00162080) =
#include "data_inc/l11/D_L11_00162080.inc"
    ;

float ship_cruise_speed DATA_SECTION(D_L11_00162084) =
#include "data_inc/l11/D_L11_00162084.inc"
    ;

float ship_boost_speed DATA_SECTION(D_L11_00162088) =
#include "data_inc/l11/D_L11_00162088.inc"
    ;

float ship_boost_accel DATA_SECTION(D_L11_0016208C) =
#include "data_inc/l11/D_L11_0016208C.inc"
    ;

float ship_slowdown_rate DATA_SECTION(D_L11_00162090) =
#include "data_inc/l11/D_L11_00162090.inc"
    ;

int ship_steer_start_frames DATA_SECTION(D_L11_00162094) = {
#include "data_inc/l11/D_L11_00162094.inc"
};

float ship_bounce_yaw_scale DATA_SECTION(D_L11_00162098) =
#include "data_inc/l11/D_L11_00162098.inc"
    ;

float ship_bounce_pitch_scale[] DATA_SECTION(D_L11_0016209C) = {
#include "data_inc/l11/D_L11_0016209C.inc"
};

float ship_pitch_rate DATA_SECTION(D_L11_001620A4) =
#include "data_inc/l11/D_L11_001620A4.inc"
    ;

float ship_yaw_rate DATA_SECTION(D_L11_001620A8) =
#include "data_inc/l11/D_L11_001620A8.inc"
    ;

float ship_alt_pitch_rate DATA_SECTION(D_L11_001620AC) =
#include "data_inc/l11/D_L11_001620AC.inc"
    ;

float ship_alt_yaw_rate DATA_SECTION(D_L11_001620B0) =
#include "data_inc/l11/D_L11_001620B0.inc"
    ;

float ship_camera_back_offset DATA_SECTION(D_L11_001620B4) =
#include "data_inc/l11/D_L11_001620B4.inc"
    ;

float ship_camera_up_offset[] DATA_SECTION(D_L11_001620B8) = {
#include "data_inc/l11/D_L11_001620B8.inc"
};

float ship_camera_roll_stick DATA_SECTION(D_L11_001620C4) =
#include "data_inc/l11/D_L11_001620C4.inc"
    ;

float ship_camera_roll_follow DATA_SECTION(D_L11_001620C8) =
#include "data_inc/l11/D_L11_001620C8.inc"
    ;

float ship_camera_pitch_offset[] DATA_SECTION(D_L11_001620CC) = {
#include "data_inc/l11/D_L11_001620CC.inc"
};

float ship_start_hp DATA_SECTION(D_L11_001620D8) =
#include "data_inc/l11/D_L11_001620D8.inc"
    ;

float ship_bump_speed_scale DATA_SECTION(D_L11_001620DC) =
#include "data_inc/l11/D_L11_001620DC.inc"
    ;

float ship_bump_damage DATA_SECTION(D_L11_001620E0) =
#include "data_inc/l11/D_L11_001620E0.inc"
    ;

char ship_start_missiles[4] DATA_SECTION(D_L11_001620E4) =
#include "data_inc/l11/D_L11_001620E4.inc"
    ;

u32 ship_max_missiles DATA_SECTION(D_L11_001620E8) =
#include "data_inc/l11/D_L11_001620E8.inc"
    ;

float ship_shot_speed_gp DATA_SECTION(D_L11_001620EC) =
#include "data_inc/l11/D_L11_001620EC.inc"
    ;

int l11_ship_shot_cooldown_frames DATA_SECTION(D_L11_001620F0) = {
#include "data_inc/l11/D_L11_001620F0.inc"
};

float ship_rocket_speed_gp DATA_SECTION(D_L11_001620F4) =
#include "data_inc/l11/D_L11_001620F4.inc"
    ;

int l11_ship_rocket_cooldown_frames[] DATA_SECTION(D_L11_001620F8) = {
#include "data_inc/l11/D_L11_001620F8.inc"
};

float ship_max_hp DATA_SECTION(D_L11_00162104) =
#include "data_inc/l11/D_L11_00162104.inc"
    ;

float ship_hit_deflect_scale DATA_SECTION(D_L11_00162108) =
#include "data_inc/l11/D_L11_00162108.inc"
    ;

float ship_bank_angle DATA_SECTION(D_L11_0016210C) =
#include "data_inc/l11/D_L11_0016210C.inc"
    ;

float ship_camera_side_shift[] DATA_SECTION(D_L11_00162110) = {
#include "data_inc/l11/D_L11_00162110.inc"
};

float ship_camera_offset_scale DATA_SECTION(D_L11_0016211C) =
#include "data_inc/l11/D_L11_0016211C.inc"
    ;

float ship_speed_scale[] DATA_SECTION(D_L11_00162120) = {
#include "data_inc/l11/D_L11_00162120.inc"
};

float ship_stick_x_spring_stiffness DATA_SECTION(D_L11_0016212C) =
#include "data_inc/l11/D_L11_0016212C.inc"
    ;

float ship_stick_x_spring_damping DATA_SECTION(D_L11_00162130) =
#include "data_inc/l11/D_L11_00162130.inc"
    ;

float ship_stick_x_spring_max_speed DATA_SECTION(D_L11_00162134) =
#include "data_inc/l11/D_L11_00162134.inc"
    ;

float ship_stick_x_spring_max_speed_alt DATA_SECTION(D_L11_00162138) =
#include "data_inc/l11/D_L11_00162138.inc"
    ;

float ship_stick_y_spring_stiffness DATA_SECTION(D_L11_0016213C) =
#include "data_inc/l11/D_L11_0016213C.inc"
    ;

float ship_stick_y_spring_damping DATA_SECTION(D_L11_00162140) =
#include "data_inc/l11/D_L11_00162140.inc"
    ;

float ship_stick_y_spring_max_speed DATA_SECTION(D_L11_00162144) =
#include "data_inc/l11/D_L11_00162144.inc"
    ;

float ship_stick_y_spring_max_speed_alt DATA_SECTION(D_L11_00162148) =
#include "data_inc/l11/D_L11_00162148.inc"
    ;

float ship_bank_spring_stiffness DATA_SECTION(D_L11_0016214C) =
#include "data_inc/l11/D_L11_0016214C.inc"
    ;

float ship_bank_spring_damping DATA_SECTION(D_L11_00162150) =
#include "data_inc/l11/D_L11_00162150.inc"
    ;

float ship_bank_spring_max_speed[] DATA_SECTION(D_L11_00162154) = {
#include "data_inc/l11/D_L11_00162154.inc"
};

float ship_camera_roll_spring_stiffness DATA_SECTION(D_L11_00162170) =
#include "data_inc/l11/D_L11_00162170.inc"
    ;

float ship_camera_roll_spring_damping DATA_SECTION(D_L11_00162174) =
#include "data_inc/l11/D_L11_00162174.inc"
    ;

float ship_camera_roll_spring_max_speed DATA_SECTION(D_L11_00162178) =
#include "data_inc/l11/D_L11_00162178.inc"
    ;

float ship_camera_pitch_spring_stiffness DATA_SECTION(D_L11_0016217C) =
#include "data_inc/l11/D_L11_0016217C.inc"
    ;

float ship_camera_pitch_spring_damping DATA_SECTION(D_L11_00162180) =
#include "data_inc/l11/D_L11_00162180.inc"
    ;

float ship_camera_pitch_spring_max_speed DATA_SECTION(D_L11_00162184) =
#include "data_inc/l11/D_L11_00162184.inc"
    ;

float ship_camera_yaw_spring_stiffness DATA_SECTION(D_L11_00162188) =
#include "data_inc/l11/D_L11_00162188.inc"
    ;

float ship_camera_yaw_spring_damping DATA_SECTION(D_L11_0016218C) =
#include "data_inc/l11/D_L11_0016218C.inc"
    ;

float ship_camera_yaw_spring_max_speed DATA_SECTION(D_L11_00162190) =
#include "data_inc/l11/D_L11_00162190.inc"
    ;

float ship_camera_x_spring_stiffness DATA_SECTION(D_L11_00162194) =
#include "data_inc/l11/D_L11_00162194.inc"
    ;

float ship_camera_x_spring_damping DATA_SECTION(D_L11_00162198) =
#include "data_inc/l11/D_L11_00162198.inc"
    ;

float ship_camera_x_spring_max_speed DATA_SECTION(D_L11_0016219C) =
#include "data_inc/l11/D_L11_0016219C.inc"
    ;

float ship_camera_y_spring_stiffness DATA_SECTION(D_L11_001621A0) =
#include "data_inc/l11/D_L11_001621A0.inc"
    ;

float ship_camera_y_spring_damping DATA_SECTION(D_L11_001621A4) =
#include "data_inc/l11/D_L11_001621A4.inc"
    ;

float ship_camera_y_spring_max_speed DATA_SECTION(D_L11_001621A8) =
#include "data_inc/l11/D_L11_001621A8.inc"
    ;

float ship_camera_z_spring_stiffness DATA_SECTION(D_L11_001621AC) =
#include "data_inc/l11/D_L11_001621AC.inc"
    ;

float ship_camera_z_spring_damping DATA_SECTION(D_L11_001621B0) =
#include "data_inc/l11/D_L11_001621B0.inc"
    ;

float ship_camera_z_spring_max_speed DATA_SECTION(D_L11_001621B4) =
#include "data_inc/l11/D_L11_001621B4.inc"
    ;

float ship_camera_pitch_back_shift DATA_SECTION(D_L11_001621B8) =
#include "data_inc/l11/D_L11_001621B8.inc"
    ;

float ship_camera_pitch_up_shift DATA_SECTION(D_L11_001621BC) =
#include "data_inc/l11/D_L11_001621BC.inc"
    ;

float ship_camera_speed_back_shift DATA_SECTION(D_L11_001621C0) =
#include "data_inc/l11/D_L11_001621C0.inc"
    ;

float ship_fov DATA_SECTION(D_L11_001621C4) =
#include "data_inc/l11/D_L11_001621C4.inc"
    ;

float ship_boost_fov[] DATA_SECTION(D_L11_001621C8) = {
#include "data_inc/l11/D_L11_001621C8.inc"
};

char ship_bump_cooldown[4] DATA_SECTION(D_L11_001621DC) =
#include "data_inc/l11/D_L11_001621DC.inc"
    ;

float ship_model_roll_tilt DATA_SECTION(D_L11_001621E0) =
#include "data_inc/l11/D_L11_001621E0.inc"
    ;

float ship_model_pitch_tilt DATA_SECTION(D_L11_001621E4) =
#include "data_inc/l11/D_L11_001621E4.inc"
    ;

u32 ship_model_yaw_tilt[] DATA_SECTION(D_L11_001621E8) = {
#include "data_inc/l11/D_L11_001621E8.inc"
};

int lock_hold_frames DATA_SECTION(D_L11_001621F0) = {
#include "data_inc/l11/D_L11_001621F0.inc"
};

char lock_fade_frames[4] DATA_SECTION(D_L11_001621F4) =
#include "data_inc/l11/D_L11_001621F4.inc"
    ;

char ship_mission_end_ticks[4] DATA_SECTION(D_L11_001621F8) =
#include "data_inc/l11/D_L11_001621F8.inc"
    ;

u32 ship_hud_clut DATA_SECTION(D_L11_001621FC) = 0;

int ship_hud_clut_saved[] DATA_SECTION(D_L11_00162200) = {
#include "data_inc/l11/D_L11_00162200.inc"
};

short jet_first_flame[] DATA_SECTION(D_L11_00162258) = {
#include "data_inc/l11/D_L11_00162258.inc"
};

short jet_second_flame[] DATA_SECTION(D_L11_00162268) = {
#include "data_inc/l11/D_L11_00162268.inc"
};

short jet_third_flame[] DATA_SECTION(D_L11_00162278) = {
#include "data_inc/l11/D_L11_00162278.inc"
};

short jet_side_flame[] DATA_SECTION(D_L11_00162288) = {
#include "data_inc/l11/D_L11_00162288.inc"
};

short jet_last_flame[] DATA_SECTION(D_L11_00162298) = {
#include "data_inc/l11/D_L11_00162298.inc"
};

u32 D_L11_001622F0[] DATA_SECTION(D_L11_001622F0) = {
#include "data_inc/l11/D_L11_001622F0.inc"
};

float puffoid_suck_anims[3] DATA_SECTION(D_L11_00162350) = {0};

float puffoid_scale DATA_SECTION(D_L11_0016235C) =
#include "data_inc/l11/D_L11_0016235C.inc"
    ;

float puffoid_knock_gravity DATA_SECTION(D_L11_00162360) =
#include "data_inc/l11/D_L11_00162360.inc"
    ;

float puffoid_hit_knock_speed_z DATA_SECTION(D_L11_00162364) =
#include "data_inc/l11/D_L11_00162364.inc"
    ;

float puffoid_hit_knock_speed DATA_SECTION(D_L11_00162368) =
#include "data_inc/l11/D_L11_00162368.inc"
    ;

float puffoid_kill_knock_speed_z DATA_SECTION(D_L11_0016236C) =
#include "data_inc/l11/D_L11_0016236C.inc"
    ;

float puffoid_kill_knock_speed DATA_SECTION(D_L11_00162370) =
#include "data_inc/l11/D_L11_00162370.inc"
    ;

float puffoid_attack_range DATA_SECTION(D_L11_00162374) =
#include "data_inc/l11/D_L11_00162374.inc"
    ;

float puffoid_chase_heading_offset_limit_degrees_gp DATA_SECTION(D_L11_00162378) =
#include "data_inc/l11/D_L11_00162378.inc"
    ;

float puffoid_jump_horizontal_speed_gp DATA_SECTION(D_L11_0016237C) =
#include "data_inc/l11/D_L11_0016237C.inc"
    ;

float l11_puffoid_jump_gravity[] DATA_SECTION(D_L11_00162380) = {
#include "data_inc/l11/D_L11_00162380.inc"
};

float l11_puffoid_horizontal_speed_limit[] DATA_SECTION(D_L11_0016238C) = {
#include "data_inc/l11/D_L11_0016238C.inc"
};

float two_door_gate_door_height DATA_SECTION(D_L11_00162398) =
#include "data_inc/l11/D_L11_00162398.inc"
    ;

float two_door_gate_tilt_deg DATA_SECTION(D_L11_0016239C) = 0;

float two_door_gate_open_angle_deg[] DATA_SECTION(D_L11_001623A0) = {
#include "data_inc/l11/D_L11_001623A0.inc"
};

float oil_tanker_path_step DATA_SECTION(D_L11_001623B0) =
#include "data_inc/l11/D_L11_001623B0.inc"
    ;

float oil_tanker_link_spacing_gp DATA_SECTION(D_L11_001623B4) =
#include "data_inc/l11/D_L11_001623B4.inc"
    ;

float oil_tanker_hook_distance_gp DATA_SECTION(D_L11_001623B8) =
#include "data_inc/l11/D_L11_001623B8.inc"
    ;

char oil_tanker_link_marker_cooldown_frames_gp[4] DATA_SECTION(D_L11_001623BC) =
#include "data_inc/l11/D_L11_001623BC.inc"
    ;

u32 oil_tanker_debris_speed[] DATA_SECTION(D_L11_001623C0) = {
#include "data_inc/l11/D_L11_001623C0.inc"
};

int oil_tanker_link_drop_chance_gp[] DATA_SECTION(D_L11_001623D0) = {
#include "data_inc/l11/D_L11_001623D0.inc"
};

float oil_tanker_link_drop_local_offset_gp[] DATA_SECTION(D_L11_001623E0) = {
#include "data_inc/l11/D_L11_001623E0.inc"
};

float oil_tanker_link_drop_size_min_gp DATA_SECTION(D_L11_001623F0) =
#include "data_inc/l11/D_L11_001623F0.inc"
    ;

float oil_tanker_link_drop_size_max_gp DATA_SECTION(D_L11_001623F4) =
#include "data_inc/l11/D_L11_001623F4.inc"
    ;

float oil_tanker_link_drop_random_speed_gp DATA_SECTION(D_L11_001623F8) =
#include "data_inc/l11/D_L11_001623F8.inc"
    ;

u32 oil_tanker_link_fragment_velocity_scale_gp[] DATA_SECTION(D_L11_001623FC) = {
#include "data_inc/l11/D_L11_001623FC.inc"
};

u32 energy_sphere_particle_color_start_gp DATA_SECTION(D_L11_00162410) =
#include "data_inc/l11/D_L11_00162410.inc"
    ;

u32 energy_sphere_particle_color_end_gp DATA_SECTION(D_L11_00162414) =
#include "data_inc/l11/D_L11_00162414.inc"
    ;

float energy_sphere_particle_scale_target_gp DATA_SECTION(D_L11_00162418) =
#include "data_inc/l11/D_L11_00162418.inc"
    ;

float energy_sphere_spawn_spark_start_color_gp DATA_SECTION(D_L11_0016241C) =
#include "data_inc/l11/D_L11_0016241C.inc"
    ;

int energy_sphere_spawn_spark_end_color_gp DATA_SECTION(D_L11_00162420) = {
#include "data_inc/l11/D_L11_00162420.inc"
};

int energy_sphere_spawn_spark_in_ticks_gp DATA_SECTION(D_L11_00162424) = {
#include "data_inc/l11/D_L11_00162424.inc"
};

int energy_sphere_spawn_spark_mid_ticks_gp DATA_SECTION(D_L11_00162428) = {
#include "data_inc/l11/D_L11_00162428.inc"
};

int energy_sphere_spawn_spark_out_ticks_gp DATA_SECTION(D_L11_0016242C) = {
#include "data_inc/l11/D_L11_0016242C.inc"
};

float energy_sphere_spawn_spark_start_size_gp DATA_SECTION(D_L11_00162430) =
#include "data_inc/l11/D_L11_00162430.inc"
    ;

float energy_sphere_spawn_spark_end_size_gp DATA_SECTION(D_L11_00162434) =
#include "data_inc/l11/D_L11_00162434.inc"
    ;

int energy_sphere_spark_texture_gp DATA_SECTION(D_L11_00162438) = {
#include "data_inc/l11/D_L11_00162438.inc"
};

float energy_sphere_spark_speed_min_gp DATA_SECTION(D_L11_0016243C) =
#include "data_inc/l11/D_L11_0016243C.inc"
    ;

float energy_sphere_spark_speed_max_gp DATA_SECTION(D_L11_00162440) =
#include "data_inc/l11/D_L11_00162440.inc"
    ;

float energy_sphere_spark_start_size_gp DATA_SECTION(D_L11_00162444) =
#include "data_inc/l11/D_L11_00162444.inc"
    ;

float energy_sphere_spark_end_size_gp DATA_SECTION(D_L11_00162448) =
#include "data_inc/l11/D_L11_00162448.inc"
    ;

int energy_sphere_spark_color_range_start_gp DATA_SECTION(D_L11_0016244C) = {
#include "data_inc/l11/D_L11_0016244C.inc"
};

int energy_sphere_spark_color_range_end_gp DATA_SECTION(D_L11_00162450) = {
#include "data_inc/l11/D_L11_00162450.inc"
};

char energy_sphere_spark_in_ticks_gp[4] DATA_SECTION(D_L11_00162454) =
#include "data_inc/l11/D_L11_00162454.inc"
    ;

char energy_sphere_spark_mid_ticks_gp[4] DATA_SECTION(D_L11_00162458) =
#include "data_inc/l11/D_L11_00162458.inc"
    ;

char energy_sphere_spark_out_ticks_gp[4] DATA_SECTION(D_L11_0016245C) =
#include "data_inc/l11/D_L11_0016245C.inc"
    ;

float blarg_ship_shot_speed_gp[] DATA_SECTION(D_L11_00162460) = {
#include "data_inc/l11/D_L11_00162460.inc"
};

float blarg_ship_trail_length[] DATA_SECTION(D_L11_00162480) = {
#include "data_inc/l11/D_L11_00162480.inc"
};

float tanker_drop_fall_gravity_gp DATA_SECTION(D_L11_00162490) =
#include "data_inc/l11/D_L11_00162490.inc"
    ;

float tanker_drop_sink_gravity_gp DATA_SECTION(D_L11_00162494) =
#include "data_inc/l11/D_L11_00162494.inc"
    ;

float tanker_drop_brake_gp DATA_SECTION(D_L11_00162498) =
#include "data_inc/l11/D_L11_00162498.inc"
    ;

float tanker_drop_speed_left_in_water_gp DATA_SECTION(D_L11_0016249C) =
#include "data_inc/l11/D_L11_0016249C.inc"
    ;

int tanker_drop_spark_chance_gp DATA_SECTION(D_L11_001624A0) = {
#include "data_inc/l11/D_L11_001624A0.inc"
};

float tanker_drop_bubble_size DATA_SECTION(D_L11_001624A4) =
#include "data_inc/l11/D_L11_001624A4.inc"
    ;

int tanker_drop_bubble_color_a_gp DATA_SECTION(D_L11_001624A8) = {
#include "data_inc/l11/D_L11_001624A8.inc"
};

int tanker_drop_bubble_color_b_gp DATA_SECTION(D_L11_001624AC) = {
#include "data_inc/l11/D_L11_001624AC.inc"
};

int tanker_drop_ring_color_a_gp DATA_SECTION(D_L11_001624B0) = {
#include "data_inc/l11/D_L11_001624B0.inc"
};

int tanker_drop_ring_color_b_gp DATA_SECTION(D_L11_001624B4) = {
#include "data_inc/l11/D_L11_001624B4.inc"
};

float tanker_drop_spark_spread_speed_gp DATA_SECTION(D_L11_001624B8) =
#include "data_inc/l11/D_L11_001624B8.inc"
    ;

float tanker_drop_spark_rise_speed_min_gp DATA_SECTION(D_L11_001624BC) =
#include "data_inc/l11/D_L11_001624BC.inc"
    ;

float tanker_drop_spark_rise_speed_max_gp DATA_SECTION(D_L11_001624C0) =
#include "data_inc/l11/D_L11_001624C0.inc"
    ;

float tanker_drop_spark_start_size_gp DATA_SECTION(D_L11_001624C4) =
#include "data_inc/l11/D_L11_001624C4.inc"
    ;

float tanker_drop_spark_end_size_gp DATA_SECTION(D_L11_001624C8) =
#include "data_inc/l11/D_L11_001624C8.inc"
    ;

float tanker_drop_spark_start_color_a_gp DATA_SECTION(D_L11_001624CC) =
#include "data_inc/l11/D_L11_001624CC.inc"
    ;

float tanker_drop_spark_start_color_b_gp DATA_SECTION(D_L11_001624D0) =
#include "data_inc/l11/D_L11_001624D0.inc"
    ;

int tanker_drop_spark_end_color_a_gp DATA_SECTION(D_L11_001624D4) = {
#include "data_inc/l11/D_L11_001624D4.inc"
};

int tanker_drop_spark_end_color_b_gp DATA_SECTION(D_L11_001624D8) = {
#include "data_inc/l11/D_L11_001624D8.inc"
};

char tanker_drop_spark_in_ticks_gp[4] DATA_SECTION(D_L11_001624DC) =
#include "data_inc/l11/D_L11_001624DC.inc"
    ;

char tanker_drop_spark_mid_ticks_gp[4] DATA_SECTION(D_L11_001624E0) =
#include "data_inc/l11/D_L11_001624E0.inc"
    ;

u32 tanker_drop_spark_out_ticks_gp[] DATA_SECTION(D_L11_001624E4) = {
#include "data_inc/l11/D_L11_001624E4.inc"
};

float green_pool_center_x DATA_SECTION(D_L11_00162578) =
#include "data_inc/l11/D_L11_00162578.inc"
    ;

float green_pool_center_y DATA_SECTION(D_L11_0016257C) =
#include "data_inc/l11/D_L11_0016257C.inc"
    ;

float green_pool_center_z DATA_SECTION(D_L11_00162580) =
#include "data_inc/l11/D_L11_00162580.inc"
    ;

float green_pool_bounds_radius DATA_SECTION(D_L11_00162584) =
#include "data_inc/l11/D_L11_00162584.inc"
    ;

char green_pool_texture_2c_fixed_alpha[4] DATA_SECTION(D_L11_00162588) =
#include "data_inc/l11/D_L11_00162588.inc"
    ;

u32 green_pool_texture_29_fixed_alpha_scale[] DATA_SECTION(D_L11_0016258C) = {
#include "data_inc/l11/D_L11_0016258C.inc"
};

char green_pool_texture_2a_pair_zero_fixed_alpha[4] DATA_SECTION(D_L11_001625A8) =
#include "data_inc/l11/D_L11_001625A8.inc"
    ;

u32 green_pool_texture_2a_pair_one_fixed_alpha[] DATA_SECTION(D_L11_001625AC) = {
#include "data_inc/l11/D_L11_001625AC.inc"
};

char green_pool_texture_2b_fixed_alpha[4] DATA_SECTION(D_L11_001625B8) =
#include "data_inc/l11/D_L11_001625B8.inc"
    ;

int green_pool_color_tables_initialized DATA_SECTION(D_L11_001625BC) = {0};

short green_pool_mesh_vertex_counts[] DATA_SECTION(D_L11_001625C0) = {
#include "data_inc/l11/D_L11_001625C0.inc"
};

int green_pool_position_tables[] DATA_SECTION(D_L11_001625D0) = {
#include "data_inc/l11/D_L11_001625D0.inc"
};

int green_pool_uv_tables[] DATA_SECTION(D_L11_001625E0) = {
#include "data_inc/l11/D_L11_001625E0.inc"
};

short green_pool_mesh_colors[] DATA_SECTION(D_L11_00162600) = {
#include "data_inc/l11/D_L11_00162600.inc"
};

u32 D_L11_00162610[] DATA_SECTION(D_L11_00162610) = {
#include "data_inc/l11/D_L11_00162610.inc"
};

int green_pool_texture_29_distance_fade_alpha[2] DATA_SECTION(D_L11_00162620) = {0};

u32 green_pool_scroll_entries DATA_SECTION(D_L11_00162628) = 0;

float green_pool_scroll_entries_b[3] DATA_SECTION(D_L11_0016262C) = {0};

u32 green_pool_2b_scroll DATA_SECTION(D_L11_00162638) = 0;

float D_L11_0016263C DATA_SECTION(D_L11_0016263C) = 0;

u32 green_pool_wobble_phase DATA_SECTION(D_L11_00162640) = 0;

u32 D_L11_00162644 DATA_SECTION(D_L11_00162644) = 0;

float green_falls_center_x DATA_SECTION(D_L11_00162648) =
#include "data_inc/l11/D_L11_00162648.inc"
    ;

float green_falls_center_y DATA_SECTION(D_L11_0016264C) =
#include "data_inc/l11/D_L11_0016264C.inc"
    ;

float green_falls_center_z DATA_SECTION(D_L11_00162650) =
#include "data_inc/l11/D_L11_00162650.inc"
    ;

float green_falls_bounds_radius DATA_SECTION(D_L11_00162654) =
#include "data_inc/l11/D_L11_00162654.inc"
    ;

char green_falls_texture_2c_fixed_alpha[4] DATA_SECTION(D_L11_00162658) =
#include "data_inc/l11/D_L11_00162658.inc"
    ;

u32 green_falls_texture_29_fixed_alpha_scale[] DATA_SECTION(D_L11_0016265C) = {
#include "data_inc/l11/D_L11_0016265C.inc"
};

char green_falls_texture_2a_pair_zero_fixed_alpha[4] DATA_SECTION(D_L11_00162678) =
#include "data_inc/l11/D_L11_00162678.inc"
    ;

u32 green_falls_texture_2a_pair_one_fixed_alpha[] DATA_SECTION(D_L11_0016267C) = {
#include "data_inc/l11/D_L11_0016267C.inc"
};

char green_falls_texture_2b_fixed_alpha[4] DATA_SECTION(D_L11_00162688) =
#include "data_inc/l11/D_L11_00162688.inc"
    ;

int green_falls_color_tables_initialized DATA_SECTION(D_L11_0016268C) = {0};

u32 D_L11_00162690[] DATA_SECTION(D_L11_00162690) = {
#include "data_inc/l11/D_L11_00162690.inc"
};

int green_falls_fade_alpha[2] DATA_SECTION(D_L11_001626A0) = {0};

u32 green_falls_scroll_entries DATA_SECTION(D_L11_001626A8) = 0;

float green_falls_scroll_entries_b[3] DATA_SECTION(D_L11_001626AC) = {0};

u32 green_falls_2b_scroll DATA_SECTION(D_L11_001626B8) = 0;

float D_L11_001626BC DATA_SECTION(D_L11_001626BC) = 0;

u32 green_falls_sine_phases DATA_SECTION(D_L11_001626C0) = 0;

u32 D_L11_001626C4[] DATA_SECTION(D_L11_001626C4) = {
#include "data_inc/l11/D_L11_001626C4.inc"
};
