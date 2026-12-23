/* Level 04 (Eudora), its data records
   lit: 0x0015F000 to 0x00161FF0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/menu.h"

u32 D_L04_0015F000[] DATA_SECTION(D_L04_0015F000) = {
#include "data_inc/l04/D_L04_0015F000.inc"
};

char D_L04_0015F3C8[] DATA_SECTION(D_L04_0015F3C8) =
#include "data_inc/l04/D_L04_0015F3C8.inc"
    ;

char D_L04_0015F3D0[] DATA_SECTION(D_L04_0015F3D0) =
#include "data_inc/l04/D_L04_0015F3D0.inc"
    ;

char D_L04_0015F3D8[] DATA_SECTION(D_L04_0015F3D8) =
#include "data_inc/l04/D_L04_0015F3D8.inc"
    ;

char D_L04_0015F3E0[] DATA_SECTION(D_L04_0015F3E0) =
#include "data_inc/l04/D_L04_0015F3E0.inc"
    ;

u32 D_L04_0015F3E8[] DATA_SECTION(D_L04_0015F3E8) = {
#include "data_inc/l04/D_L04_0015F3E8.inc"
};

float eudora_zero_vector[] DATA_SECTION(D_L04_0015F660) = {
#include "data_inc/l04/D_L04_0015F660.inc"
};

int eudora_game_mode[30] DATA_SECTION(D_L04_0015F6A8) = {0};

s32 eudora_banner_frames_left[] DATA_SECTION(D_L04_0015F720) = {
#include "data_inc/l04/D_L04_0015F720.inc"
};

char D_L04_0015FD48[16] DATA_SECTION(D_L04_0015FD48) =
#include "data_inc/l04/D_L04_0015FD48.inc"
    ;

char D_L04_0015FD58[16] DATA_SECTION(D_L04_0015FD58) =
#include "data_inc/l04/D_L04_0015FD58.inc"
    ;

char D_L04_0015FD68[16] DATA_SECTION(D_L04_0015FD68) =
#include "data_inc/l04/D_L04_0015FD68.inc"
    ;

char D_L04_0015FD78[16] DATA_SECTION(D_L04_0015FD78) =
#include "data_inc/l04/D_L04_0015FD78.inc"
    ;

char D_L04_0015FD88[16] DATA_SECTION(D_L04_0015FD88) =
#include "data_inc/l04/D_L04_0015FD88.inc"
    ;

char D_L04_0015FD98[16] DATA_SECTION(D_L04_0015FD98) =
#include "data_inc/l04/D_L04_0015FD98.inc"
    ;

char D_L04_0015FDA8[16] DATA_SECTION(D_L04_0015FDA8) =
#include "data_inc/l04/D_L04_0015FDA8.inc"
    ;

char D_L04_0015FDB8[16] DATA_SECTION(D_L04_0015FDB8) =
#include "data_inc/l04/D_L04_0015FDB8.inc"
    ;

char D_L04_0015FDC8[16] DATA_SECTION(D_L04_0015FDC8) =
#include "data_inc/l04/D_L04_0015FDC8.inc"
    ;

char D_L04_0015FDD8[16] DATA_SECTION(D_L04_0015FDD8) =
#include "data_inc/l04/D_L04_0015FDD8.inc"
    ;

char D_L04_0015FDE8[16] DATA_SECTION(D_L04_0015FDE8) =
#include "data_inc/l04/D_L04_0015FDE8.inc"
    ;

char D_L04_0015FDF8[16] DATA_SECTION(D_L04_0015FDF8) =
#include "data_inc/l04/D_L04_0015FDF8.inc"
    ;

char D_L04_0015FE08[16] DATA_SECTION(D_L04_0015FE08) =
#include "data_inc/l04/D_L04_0015FE08.inc"
    ;

char D_L04_0015FE18[16] DATA_SECTION(D_L04_0015FE18) =
#include "data_inc/l04/D_L04_0015FE18.inc"
    ;

char D_L04_0015FE28[16] DATA_SECTION(D_L04_0015FE28) =
#include "data_inc/l04/D_L04_0015FE28.inc"
    ;

char D_L04_0015FE38[16] DATA_SECTION(D_L04_0015FE38) =
#include "data_inc/l04/D_L04_0015FE38.inc"
    ;

char D_L04_0015FE48[16] DATA_SECTION(D_L04_0015FE48) =
#include "data_inc/l04/D_L04_0015FE48.inc"
    ;

char D_L04_0015FE58[16] DATA_SECTION(D_L04_0015FE58) =
#include "data_inc/l04/D_L04_0015FE58.inc"
    ;

u32 D_L04_0015FE68[] DATA_SECTION(D_L04_0015FE68) = {
#include "data_inc/l04/D_L04_0015FE68.inc"
};

char D_L04_0015FED0[] DATA_SECTION(D_L04_0015FED0) =
#include "data_inc/l04/D_L04_0015FED0.inc"
    ;

char D_L04_0015FED8[16] DATA_SECTION(D_L04_0015FED8) =
#include "data_inc/l04/D_L04_0015FED8.inc"
    ;

char D_L04_0015FEE8[16] DATA_SECTION(D_L04_0015FEE8) =
#include "data_inc/l04/D_L04_0015FEE8.inc"
    ;

char D_L04_0015FEF8[16] DATA_SECTION(D_L04_0015FEF8) =
#include "data_inc/l04/D_L04_0015FEF8.inc"
    ;

char D_L04_0015FF08[16] DATA_SECTION(D_L04_0015FF08) =
#include "data_inc/l04/D_L04_0015FF08.inc"
    ;

char D_L04_0015FF18[16] DATA_SECTION(D_L04_0015FF18) =
#include "data_inc/l04/D_L04_0015FF18.inc"
    ;

char D_L04_0015FF28[16] DATA_SECTION(D_L04_0015FF28) =
#include "data_inc/l04/D_L04_0015FF28.inc"
    ;

char D_L04_0015FF38[16] DATA_SECTION(D_L04_0015FF38) =
#include "data_inc/l04/D_L04_0015FF38.inc"
    ;

char D_L04_0015FF48[16] DATA_SECTION(D_L04_0015FF48) =
#include "data_inc/l04/D_L04_0015FF48.inc"
    ;

char D_L04_0015FF58[16] DATA_SECTION(D_L04_0015FF58) =
#include "data_inc/l04/D_L04_0015FF58.inc"
    ;

char D_L04_0015FF68[16] DATA_SECTION(D_L04_0015FF68) =
#include "data_inc/l04/D_L04_0015FF68.inc"
    ;

char D_L04_0015FF78[16] DATA_SECTION(D_L04_0015FF78) =
#include "data_inc/l04/D_L04_0015FF78.inc"
    ;

char D_L04_0015FF88[16] DATA_SECTION(D_L04_0015FF88) =
#include "data_inc/l04/D_L04_0015FF88.inc"
    ;

u32 D_L04_0015FF98[] DATA_SECTION(D_L04_0015FF98) = {
#include "data_inc/l04/D_L04_0015FF98.inc"
};

u8 D_L04_00160000[] DATA_SECTION(D_L04_00160000) = {
#include "data_inc/l04/D_L04_00160000.inc"
};

u8 D_L04_00160005[] DATA_SECTION(D_L04_00160005) = {
#include "data_inc/l04/D_L04_00160005.inc"
};

u16 D_L04_00160012[] DATA_SECTION(D_L04_00160012) = {
#include "data_inc/l04/D_L04_00160012.inc"
};

u16 D_L04_00160016 DATA_SECTION(D_L04_00160016) =
#include "data_inc/l04/D_L04_00160016.inc"
    ;

u8 D_L04_00160018[] DATA_SECTION(D_L04_00160018) = {
#include "data_inc/l04/D_L04_00160018.inc"
};

char D_L04_00160031[15] DATA_SECTION(D_L04_00160031) =
#include "data_inc/l04/D_L04_00160031.inc"
    ;

u32 D_L04_00160040[6] DATA_SECTION(D_L04_00160040) = {0};

u32 eudora_mobys[3] DATA_SECTION(D_L04_00160058) = {0};

u32 eudora_updated_mobys[] DATA_SECTION(D_L04_00160064) = {
#include "data_inc/l04/D_L04_00160064.inc"
};

u32 eudora_cuboids[] DATA_SECTION(D_L04_0016016C) = {
#include "data_inc/l04/D_L04_0016016C.inc"
};

char D_L04_001601B8[8] DATA_SECTION(D_L04_001601B8) =
#include "data_inc/l04/D_L04_001601B8.inc"
    ;

u32 D_L04_001601C0[] DATA_SECTION(D_L04_001601C0) = {
#include "data_inc/l04/D_L04_001601C0.inc"
};

int D_L04_00160328[2] DATA_SECTION(D_L04_00160328) = {0};

MenuTextItem D_L04_00160330 DATA_SECTION(D_L04_00160330) = {0};
DATA_ALIGNMENT(D_L04_00160330, u32);

u32 D_L04_00160340[] DATA_SECTION(D_L04_00160340) = {
#include "data_inc/l04/D_L04_00160340.inc"
};

u32 D_L04_0016048C[] DATA_SECTION(D_L04_0016048C) = {
#include "data_inc/l04/D_L04_0016048C.inc"
};

char D_L04_00160710[16] DATA_SECTION(D_L04_00160710) =
#include "data_inc/l04/D_L04_00160710.inc"
    ;

char D_L04_00160720[16] DATA_SECTION(D_L04_00160720) =
#include "data_inc/l04/D_L04_00160720.inc"
    ;

char D_L04_00160730[16] DATA_SECTION(D_L04_00160730) =
#include "data_inc/l04/D_L04_00160730.inc"
    ;

char D_L04_00160740[16] DATA_SECTION(D_L04_00160740) =
#include "data_inc/l04/D_L04_00160740.inc"
    ;

char D_L04_00160750[] DATA_SECTION(D_L04_00160750) =
#include "data_inc/l04/D_L04_00160750.inc"
    ;

char D_L04_00160760[16] DATA_SECTION(D_L04_00160760) =
#include "data_inc/l04/D_L04_00160760.inc"
    ;

char D_L04_00160770[16] DATA_SECTION(D_L04_00160770) =
#include "data_inc/l04/D_L04_00160770.inc"
    ;

char D_L04_00160780[16] DATA_SECTION(D_L04_00160780) =
#include "data_inc/l04/D_L04_00160780.inc"
    ;

char D_L04_00160790[16] DATA_SECTION(D_L04_00160790) =
#include "data_inc/l04/D_L04_00160790.inc"
    ;

u32 D_L04_001607A0[] DATA_SECTION(D_L04_001607A0) = {
#include "data_inc/l04/D_L04_001607A0.inc"
};

char D_L04_00160C88[8] DATA_SECTION(D_L04_00160C88) =
#include "data_inc/l04/D_L04_00160C88.inc"
    ;

u32 D_L04_00160C90[] DATA_SECTION(D_L04_00160C90) = {
#include "data_inc/l04/D_L04_00160C90.inc"
};

char D_L04_00160CA0[8] DATA_SECTION(D_L04_00160CA0) =
#include "data_inc/l04/D_L04_00160CA0.inc"
    ;

char D_L04_00160CA8[8] DATA_SECTION(D_L04_00160CA8) =
#include "data_inc/l04/D_L04_00160CA8.inc"
    ;

char D_L04_00160CB0[] DATA_SECTION(D_L04_00160CB0) =
#include "data_inc/l04/D_L04_00160CB0.inc"
    ;

u32 D_L04_00160CB8[] DATA_SECTION(D_L04_00160CB8) = {
#include "data_inc/l04/D_L04_00160CB8.inc"
};

char D_L04_00160CD0[8] DATA_SECTION(D_L04_00160CD0) =
#include "data_inc/l04/D_L04_00160CD0.inc"
    ;

char D_L04_00160CD8[8] DATA_SECTION(D_L04_00160CD8) =
#include "data_inc/l04/D_L04_00160CD8.inc"
    ;

char D_L04_00160CE0[8] DATA_SECTION(D_L04_00160CE0) =
#include "data_inc/l04/D_L04_00160CE0.inc"
    ;

char D_L04_00160CE8[8] DATA_SECTION(D_L04_00160CE8) =
#include "data_inc/l04/D_L04_00160CE8.inc"
    ;

char D_L04_00160CF0[8] DATA_SECTION(D_L04_00160CF0) =
#include "data_inc/l04/D_L04_00160CF0.inc"
    ;

char D_L04_00160CF8[8] DATA_SECTION(D_L04_00160CF8) =
#include "data_inc/l04/D_L04_00160CF8.inc"
    ;

char D_L04_00160D00[] DATA_SECTION(D_L04_00160D00) =
#include "data_inc/l04/D_L04_00160D00.inc"
    ;

u32 D_L04_00160D08[] DATA_SECTION(D_L04_00160D08) = {
#include "data_inc/l04/D_L04_00160D08.inc"
};

u32 D_L04_00160D20[] DATA_SECTION(D_L04_00160D20) = {
#include "data_inc/l04/D_L04_00160D20.inc"
};

char D_L04_00160D30[8] DATA_SECTION(D_L04_00160D30) =
#include "data_inc/l04/D_L04_00160D30.inc"
    ;

u32 D_L04_00160D38[] DATA_SECTION(D_L04_00160D38) = {
#include "data_inc/l04/D_L04_00160D38.inc"
};

char D_L04_00160D50[8] DATA_SECTION(D_L04_00160D50) =
#include "data_inc/l04/D_L04_00160D50.inc"
    ;

u32 D_L04_00160D58[] DATA_SECTION(D_L04_00160D58) = {
#include "data_inc/l04/D_L04_00160D58.inc"
};

u32 D_L04_00160D68[] DATA_SECTION(D_L04_00160D68) = {
#include "data_inc/l04/D_L04_00160D68.inc"
};

char D_L04_00160D78[8] DATA_SECTION(D_L04_00160D78) =
#include "data_inc/l04/D_L04_00160D78.inc"
    ;

u32 D_L04_00160D80[] DATA_SECTION(D_L04_00160D80) = {
#include "data_inc/l04/D_L04_00160D80.inc"
};

u32 D_L04_00160D98[2] DATA_SECTION(D_L04_00160D98) = {0};

char D_L04_00160DA0[8] DATA_SECTION(D_L04_00160DA0) =
#include "data_inc/l04/D_L04_00160DA0.inc"
    ;

u32 D_L04_00160DA8[] DATA_SECTION(D_L04_00160DA8) = {
#include "data_inc/l04/D_L04_00160DA8.inc"
};

char D_L04_00160DC0[16] DATA_SECTION(D_L04_00160DC0) =
#include "data_inc/l04/D_L04_00160DC0.inc"
    ;

char D_L04_00160DD0[16] DATA_SECTION(D_L04_00160DD0) =
#include "data_inc/l04/D_L04_00160DD0.inc"
    ;

char D_L04_00160DE0[16] DATA_SECTION(D_L04_00160DE0) =
#include "data_inc/l04/D_L04_00160DE0.inc"
    ;

char D_L04_00160DF0[16] DATA_SECTION(D_L04_00160DF0) =
#include "data_inc/l04/D_L04_00160DF0.inc"
    ;

char D_L04_00160E00[16] DATA_SECTION(D_L04_00160E00) =
#include "data_inc/l04/D_L04_00160E00.inc"
    ;

char D_L04_00160E10[16] DATA_SECTION(D_L04_00160E10) =
#include "data_inc/l04/D_L04_00160E10.inc"
    ;

char D_L04_00160E20[16] DATA_SECTION(D_L04_00160E20) =
#include "data_inc/l04/D_L04_00160E20.inc"
    ;

char D_L04_00160E30[16] DATA_SECTION(D_L04_00160E30) =
#include "data_inc/l04/D_L04_00160E30.inc"
    ;

char D_L04_00160E40[16] DATA_SECTION(D_L04_00160E40) =
#include "data_inc/l04/D_L04_00160E40.inc"
    ;

char D_L04_00160E50[16] DATA_SECTION(D_L04_00160E50) =
#include "data_inc/l04/D_L04_00160E50.inc"
    ;

char D_L04_00160E60[16] DATA_SECTION(D_L04_00160E60) =
#include "data_inc/l04/D_L04_00160E60.inc"
    ;

char D_L04_00160E70[16] DATA_SECTION(D_L04_00160E70) =
#include "data_inc/l04/D_L04_00160E70.inc"
    ;

char D_L04_00160E80[16] DATA_SECTION(D_L04_00160E80) =
#include "data_inc/l04/D_L04_00160E80.inc"
    ;

char D_L04_00160E90[16] DATA_SECTION(D_L04_00160E90) =
#include "data_inc/l04/D_L04_00160E90.inc"
    ;

char D_L04_00160EA0[16] DATA_SECTION(D_L04_00160EA0) =
#include "data_inc/l04/D_L04_00160EA0.inc"
    ;

char D_L04_00160EB0[16] DATA_SECTION(D_L04_00160EB0) =
#include "data_inc/l04/D_L04_00160EB0.inc"
    ;

char D_L04_00160EC0[8] DATA_SECTION(D_L04_00160EC0) =
#include "data_inc/l04/D_L04_00160EC0.inc"
    ;

char D_L04_00160EC8[] DATA_SECTION(D_L04_00160EC8) =
#include "data_inc/l04/D_L04_00160EC8.inc"
    ;

char D_L04_00160ED8[] DATA_SECTION(D_L04_00160ED8) =
#include "data_inc/l04/D_L04_00160ED8.inc"
    ;

char D_L04_00160EE0[16] DATA_SECTION(D_L04_00160EE0) =
#include "data_inc/l04/D_L04_00160EE0.inc"
    ;

char D_L04_00160EF0[8] DATA_SECTION(D_L04_00160EF0) =
#include "data_inc/l04/D_L04_00160EF0.inc"
    ;

char D_L04_00160EF8[8] DATA_SECTION(D_L04_00160EF8) =
#include "data_inc/l04/D_L04_00160EF8.inc"
    ;

char D_L04_00160F00[8] DATA_SECTION(D_L04_00160F00) =
#include "data_inc/l04/D_L04_00160F00.inc"
    ;

u32 D_L04_00160F08[] DATA_SECTION(D_L04_00160F08) = {
#include "data_inc/l04/D_L04_00160F08.inc"
};

char D_L04_00160F20[8] DATA_SECTION(D_L04_00160F20) =
#include "data_inc/l04/D_L04_00160F20.inc"
    ;

u32 D_L04_00160F28[] DATA_SECTION(D_L04_00160F28) = {
#include "data_inc/l04/D_L04_00160F28.inc"
};

int eudora_swarm_initialized[] DATA_SECTION(D_L04_00161450) = {
#include "data_inc/l04/D_L04_00161450.inc"
};

u32 circular_saw_suck_anims[] DATA_SECTION(D_L04_00161908) = {
#include "data_inc/l04/D_L04_00161908.inc"
};

float eudora_circular_saw_separation_weight[] DATA_SECTION(D_L04_00161914) = {
#include "data_inc/l04/D_L04_00161914.inc"
};

u32 eudora_circular_saw_hit_joints[] DATA_SECTION(D_L04_00161920) = {
#include "data_inc/l04/D_L04_00161920.inc"
};

u32 eudora_circular_saw_walk_anims[] DATA_SECTION(D_L04_00161930) = {
#include "data_inc/l04/D_L04_00161930.inc"
};

float puff_edge_scale DATA_SECTION(D_L04_00161940) =
#include "data_inc/l04/D_L04_00161940.inc"
    ;

float eudora_smoke_puff_rise_speed[] DATA_SECTION(D_L04_00161944) = {
#include "data_inc/l04/D_L04_00161944.inc"
};

float smoke_trail_puff_position_jitter_scale_gp DATA_SECTION(D_L04_0016194C) =
#include "data_inc/l04/D_L04_0016194C.inc"
    ;

char eudora_puff_count_a[4] DATA_SECTION(D_L04_00161950) =
#include "data_inc/l04/D_L04_00161950.inc"
    ;

char eudora_puff_count_b[4] DATA_SECTION(D_L04_00161954) =
#include "data_inc/l04/D_L04_00161954.inc"
    ;

char eudora_puff_count_c[4] DATA_SECTION(D_L04_00161958) =
#include "data_inc/l04/D_L04_00161958.inc"
    ;

char eudora_puff_count_d[4] DATA_SECTION(D_L04_0016195C) =
#include "data_inc/l04/D_L04_0016195C.inc"
    ;

int eudora_puff_count_e DATA_SECTION(D_L04_00161960) = {
#include "data_inc/l04/D_L04_00161960.inc"
};

int eudora_puff_count_f DATA_SECTION(D_L04_00161964) = {
#include "data_inc/l04/D_L04_00161964.inc"
};

int eudora_puff_count_g DATA_SECTION(D_L04_00161968) = {
#include "data_inc/l04/D_L04_00161968.inc"
};

u32 eudora_puff_count_h[] DATA_SECTION(D_L04_0016196C) = {
#include "data_inc/l04/D_L04_0016196C.inc"
};

u32 floating_platform_ring_rotation_rate_degrees[] DATA_SECTION(D_L04_001619EC) = {
#include "data_inc/l04/D_L04_001619EC.inc"
};

float woodcut_debris_bounce_spin_min_degrees_gp DATA_SECTION(D_L04_00161E08) = 0;

u32 woodcut_debris_bounce_spin_max_degrees_gp[] DATA_SECTION(D_L04_00161E0C) = {
#include "data_inc/l04/D_L04_00161E0C.inc"
};
