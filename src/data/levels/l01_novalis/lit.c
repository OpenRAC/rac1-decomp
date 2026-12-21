/* Level 01 (Novalis), its data records
   lit: 0x0015F000 to 0x001622F8
   Each block runs from an address the level's code names, or its own data points at, to the next;
   the jump tables come with their functions. Its values come from your own baserom/overlays
   (tools/overlay_data.py). */
#include "common.h"

u32 D_L01_0015F000[] DATA_SECTION(D_L01_0015F000) = {
#include "data_inc/l01/D_L01_0015F000.inc"
};

u32 D_L01_0015F050[] DATA_SECTION(D_L01_0015F050) = {
#include "data_inc/l01/D_L01_0015F050.inc"
};

char D_L01_0015F3C8[] DATA_SECTION(D_L01_0015F3C8) =
#include "data_inc/l01/D_L01_0015F3C8.inc"
    ;

char D_L01_0015F3D0[] DATA_SECTION(D_L01_0015F3D0) =
#include "data_inc/l01/D_L01_0015F3D0.inc"
    ;

char D_L01_0015F3D8[] DATA_SECTION(D_L01_0015F3D8) =
#include "data_inc/l01/D_L01_0015F3D8.inc"
    ;

char D_L01_0015F3E0[] DATA_SECTION(D_L01_0015F3E0) =
#include "data_inc/l01/D_L01_0015F3E0.inc"
    ;

u32 D_L01_0015F3E8[] DATA_SECTION(D_L01_0015F3E8) = {
#include "data_inc/l01/D_L01_0015F3E8.inc"
};

u32 D_L01_0015F4FC[2] DATA_SECTION(D_L01_0015F4FC) = {0};

u32 D_L01_0015F504[] DATA_SECTION(D_L01_0015F504) = {
#include "data_inc/l01/D_L01_0015F504.inc"
};

float D_L01_0015F660[] DATA_SECTION(D_L01_0015F660) = {
#include "data_inc/l01/D_L01_0015F660.inc"
};

u32 D_L01_0015F6A8[2] DATA_SECTION(D_L01_0015F6A8) = {0};

u32 D_L01_0015F6B0 DATA_SECTION(D_L01_0015F6B0) = 0;

u32 D_L01_0015F6B4[4] DATA_SECTION(D_L01_0015F6B4) = {0};

u32 D_L01_0015F6C4[4] DATA_SECTION(D_L01_0015F6C4) = {0};

u32 D_L01_0015F6D4[14] DATA_SECTION(D_L01_0015F6D4) = {0};

u32 D_L01_0015F70C[3] DATA_SECTION(D_L01_0015F70C) = {0};

u32 D_L01_0015F718[2] DATA_SECTION(D_L01_0015F718) = {0};

u32 D_L01_0015F720[] DATA_SECTION(D_L01_0015F720) = {
#include "data_inc/l01/D_L01_0015F720.inc"
};

u32 D_L01_0015F768 DATA_SECTION(D_L01_0015F768) = 0;

u32 D_L01_0015F76C[] DATA_SECTION(D_L01_0015F76C) = {
#include "data_inc/l01/D_L01_0015F76C.inc"
};

u32 D_L01_0015F7BC[] DATA_SECTION(D_L01_0015F7BC) = {
#include "data_inc/l01/D_L01_0015F7BC.inc"
};

u32 D_L01_0015F7EC[] DATA_SECTION(D_L01_0015F7EC) = {
#include "data_inc/l01/D_L01_0015F7EC.inc"
};

u32 D_L01_0015FD08[] DATA_SECTION(D_L01_0015FD08) = {
#include "data_inc/l01/D_L01_0015FD08.inc"
};

char D_L01_0015FD48[16] DATA_SECTION(D_L01_0015FD48) =
#include "data_inc/l01/D_L01_0015FD48.inc"
    ;

char D_L01_0015FD58[16] DATA_SECTION(D_L01_0015FD58) =
#include "data_inc/l01/D_L01_0015FD58.inc"
    ;

char D_L01_0015FD68[16] DATA_SECTION(D_L01_0015FD68) =
#include "data_inc/l01/D_L01_0015FD68.inc"
    ;

char D_L01_0015FD78[16] DATA_SECTION(D_L01_0015FD78) =
#include "data_inc/l01/D_L01_0015FD78.inc"
    ;

char D_L01_0015FD88[16] DATA_SECTION(D_L01_0015FD88) =
#include "data_inc/l01/D_L01_0015FD88.inc"
    ;

char D_L01_0015FD98[16] DATA_SECTION(D_L01_0015FD98) =
#include "data_inc/l01/D_L01_0015FD98.inc"
    ;

char D_L01_0015FDA8[16] DATA_SECTION(D_L01_0015FDA8) =
#include "data_inc/l01/D_L01_0015FDA8.inc"
    ;

char D_L01_0015FDB8[16] DATA_SECTION(D_L01_0015FDB8) =
#include "data_inc/l01/D_L01_0015FDB8.inc"
    ;

char D_L01_0015FDC8[16] DATA_SECTION(D_L01_0015FDC8) =
#include "data_inc/l01/D_L01_0015FDC8.inc"
    ;

char D_L01_0015FDD8[16] DATA_SECTION(D_L01_0015FDD8) =
#include "data_inc/l01/D_L01_0015FDD8.inc"
    ;

char D_L01_0015FDE8[16] DATA_SECTION(D_L01_0015FDE8) =
#include "data_inc/l01/D_L01_0015FDE8.inc"
    ;

char D_L01_0015FDF8[16] DATA_SECTION(D_L01_0015FDF8) =
#include "data_inc/l01/D_L01_0015FDF8.inc"
    ;

char D_L01_0015FE08[16] DATA_SECTION(D_L01_0015FE08) =
#include "data_inc/l01/D_L01_0015FE08.inc"
    ;

char D_L01_0015FE18[16] DATA_SECTION(D_L01_0015FE18) =
#include "data_inc/l01/D_L01_0015FE18.inc"
    ;

char D_L01_0015FE28[16] DATA_SECTION(D_L01_0015FE28) =
#include "data_inc/l01/D_L01_0015FE28.inc"
    ;

char D_L01_0015FE38[16] DATA_SECTION(D_L01_0015FE38) =
#include "data_inc/l01/D_L01_0015FE38.inc"
    ;

char D_L01_0015FE48[16] DATA_SECTION(D_L01_0015FE48) =
#include "data_inc/l01/D_L01_0015FE48.inc"
    ;

char D_L01_0015FE58[16] DATA_SECTION(D_L01_0015FE58) =
#include "data_inc/l01/D_L01_0015FE58.inc"
    ;

u32 D_L01_0015FE68[] DATA_SECTION(D_L01_0015FE68) = {
#include "data_inc/l01/D_L01_0015FE68.inc"
};

char D_L01_0015FED0[] DATA_SECTION(D_L01_0015FED0) =
#include "data_inc/l01/D_L01_0015FED0.inc"
    ;

char D_L01_0015FED8[16] DATA_SECTION(D_L01_0015FED8) =
#include "data_inc/l01/D_L01_0015FED8.inc"
    ;

char D_L01_0015FEE8[16] DATA_SECTION(D_L01_0015FEE8) =
#include "data_inc/l01/D_L01_0015FEE8.inc"
    ;

char D_L01_0015FEF8[16] DATA_SECTION(D_L01_0015FEF8) =
#include "data_inc/l01/D_L01_0015FEF8.inc"
    ;

char D_L01_0015FF08[16] DATA_SECTION(D_L01_0015FF08) =
#include "data_inc/l01/D_L01_0015FF08.inc"
    ;

char D_L01_0015FF18[16] DATA_SECTION(D_L01_0015FF18) =
#include "data_inc/l01/D_L01_0015FF18.inc"
    ;

char D_L01_0015FF28[16] DATA_SECTION(D_L01_0015FF28) =
#include "data_inc/l01/D_L01_0015FF28.inc"
    ;

char D_L01_0015FF38[16] DATA_SECTION(D_L01_0015FF38) =
#include "data_inc/l01/D_L01_0015FF38.inc"
    ;

char D_L01_0015FF48[16] DATA_SECTION(D_L01_0015FF48) =
#include "data_inc/l01/D_L01_0015FF48.inc"
    ;

char D_L01_0015FF58[16] DATA_SECTION(D_L01_0015FF58) =
#include "data_inc/l01/D_L01_0015FF58.inc"
    ;

char D_L01_0015FF68[16] DATA_SECTION(D_L01_0015FF68) =
#include "data_inc/l01/D_L01_0015FF68.inc"
    ;

char D_L01_0015FF78[16] DATA_SECTION(D_L01_0015FF78) =
#include "data_inc/l01/D_L01_0015FF78.inc"
    ;

char D_L01_0015FF88[16] DATA_SECTION(D_L01_0015FF88) =
#include "data_inc/l01/D_L01_0015FF88.inc"
    ;

u32 D_L01_0015FF98[] DATA_SECTION(D_L01_0015FF98) = {
#include "data_inc/l01/D_L01_0015FF98.inc"
};

u8 D_L01_00160000[] DATA_SECTION(D_L01_00160000) = {
#include "data_inc/l01/D_L01_00160000.inc"
};

u8 D_L01_00160005[] DATA_SECTION(D_L01_00160005) = {
#include "data_inc/l01/D_L01_00160005.inc"
};

u16 D_L01_0016000A[] DATA_SECTION(D_L01_0016000A) = {
#include "data_inc/l01/D_L01_0016000A.inc"
};

u16 D_L01_00160012[] DATA_SECTION(D_L01_00160012) = {
#include "data_inc/l01/D_L01_00160012.inc"
};

u16 D_L01_00160016 DATA_SECTION(D_L01_00160016) =
#include "data_inc/l01/D_L01_00160016.inc"
    ;

u8 D_L01_00160018[] DATA_SECTION(D_L01_00160018) = {
#include "data_inc/l01/D_L01_00160018.inc"
};

u8 D_L01_00160031[] DATA_SECTION(D_L01_00160031) = {
#include "data_inc/l01/D_L01_00160031.inc"
};

u8 D_L01_00160038 DATA_SECTION(D_L01_00160038) =
#include "data_inc/l01/D_L01_00160038.inc"
    ;

u8 D_L01_00160039[7] DATA_SECTION(D_L01_00160039) = {0};

u32 D_L01_00160040[6] DATA_SECTION(D_L01_00160040) = {0};

u32 D_L01_00160058[3] DATA_SECTION(D_L01_00160058) = {0};

u32 D_L01_00160064[34] DATA_SECTION(D_L01_00160064) = {0};

u32 D_L01_001600EC[] DATA_SECTION(D_L01_001600EC) = {
#include "data_inc/l01/D_L01_001600EC.inc"
};

u32 D_L01_0016016C[] DATA_SECTION(D_L01_0016016C) = {
#include "data_inc/l01/D_L01_0016016C.inc"
};

char D_L01_001601B8[8] DATA_SECTION(D_L01_001601B8) =
#include "data_inc/l01/D_L01_001601B8.inc"
    ;

u32 D_L01_001601C0[] DATA_SECTION(D_L01_001601C0) = {
#include "data_inc/l01/D_L01_001601C0.inc"
};

u32 D_L01_00160328[2] DATA_SECTION(D_L01_00160328) = {0};

u32 D_L01_00160330[4] DATA_SECTION(D_L01_00160330) = {0};

u32 D_L01_00160340[] DATA_SECTION(D_L01_00160340) = {
#include "data_inc/l01/D_L01_00160340.inc"
};

u32 D_L01_0016048C[] DATA_SECTION(D_L01_0016048C) = {
#include "data_inc/l01/D_L01_0016048C.inc"
};

char D_L01_00160710[16] DATA_SECTION(D_L01_00160710) =
#include "data_inc/l01/D_L01_00160710.inc"
    ;

char D_L01_00160720[16] DATA_SECTION(D_L01_00160720) =
#include "data_inc/l01/D_L01_00160720.inc"
    ;

char D_L01_00160730[16] DATA_SECTION(D_L01_00160730) =
#include "data_inc/l01/D_L01_00160730.inc"
    ;

char D_L01_00160740[16] DATA_SECTION(D_L01_00160740) =
#include "data_inc/l01/D_L01_00160740.inc"
    ;

char D_L01_00160750[] DATA_SECTION(D_L01_00160750) =
#include "data_inc/l01/D_L01_00160750.inc"
    ;

char D_L01_00160760[16] DATA_SECTION(D_L01_00160760) =
#include "data_inc/l01/D_L01_00160760.inc"
    ;

char D_L01_00160770[16] DATA_SECTION(D_L01_00160770) =
#include "data_inc/l01/D_L01_00160770.inc"
    ;

char D_L01_00160780[16] DATA_SECTION(D_L01_00160780) =
#include "data_inc/l01/D_L01_00160780.inc"
    ;

char D_L01_00160790[16] DATA_SECTION(D_L01_00160790) =
#include "data_inc/l01/D_L01_00160790.inc"
    ;

u32 D_L01_001607A0[] DATA_SECTION(D_L01_001607A0) = {
#include "data_inc/l01/D_L01_001607A0.inc"
};

u32 D_L01_001607F0[] DATA_SECTION(D_L01_001607F0) = {
#include "data_inc/l01/D_L01_001607F0.inc"
};

char D_L01_00160C88[8] DATA_SECTION(D_L01_00160C88) =
#include "data_inc/l01/D_L01_00160C88.inc"
    ;

u32 D_L01_00160C90[] DATA_SECTION(D_L01_00160C90) = {
#include "data_inc/l01/D_L01_00160C90.inc"
};

char D_L01_00160CA0[8] DATA_SECTION(D_L01_00160CA0) =
#include "data_inc/l01/D_L01_00160CA0.inc"
    ;

char D_L01_00160CA8[8] DATA_SECTION(D_L01_00160CA8) =
#include "data_inc/l01/D_L01_00160CA8.inc"
    ;

char D_L01_00160CB0[] DATA_SECTION(D_L01_00160CB0) =
#include "data_inc/l01/D_L01_00160CB0.inc"
    ;

u32 D_L01_00160CB8[] DATA_SECTION(D_L01_00160CB8) = {
#include "data_inc/l01/D_L01_00160CB8.inc"
};

char D_L01_00160CD0[8] DATA_SECTION(D_L01_00160CD0) =
#include "data_inc/l01/D_L01_00160CD0.inc"
    ;

char D_L01_00160CD8[8] DATA_SECTION(D_L01_00160CD8) =
#include "data_inc/l01/D_L01_00160CD8.inc"
    ;

char D_L01_00160CE0[8] DATA_SECTION(D_L01_00160CE0) =
#include "data_inc/l01/D_L01_00160CE0.inc"
    ;

char D_L01_00160CE8[8] DATA_SECTION(D_L01_00160CE8) =
#include "data_inc/l01/D_L01_00160CE8.inc"
    ;

char D_L01_00160CF0[8] DATA_SECTION(D_L01_00160CF0) =
#include "data_inc/l01/D_L01_00160CF0.inc"
    ;

char D_L01_00160CF8[8] DATA_SECTION(D_L01_00160CF8) =
#include "data_inc/l01/D_L01_00160CF8.inc"
    ;

char D_L01_00160D00[] DATA_SECTION(D_L01_00160D00) =
#include "data_inc/l01/D_L01_00160D00.inc"
    ;

u32 D_L01_00160D08[] DATA_SECTION(D_L01_00160D08) = {
#include "data_inc/l01/D_L01_00160D08.inc"
};

u32 D_L01_00160D20[] DATA_SECTION(D_L01_00160D20) = {
#include "data_inc/l01/D_L01_00160D20.inc"
};

char D_L01_00160D30[8] DATA_SECTION(D_L01_00160D30) =
#include "data_inc/l01/D_L01_00160D30.inc"
    ;

u32 D_L01_00160D38[] DATA_SECTION(D_L01_00160D38) = {
#include "data_inc/l01/D_L01_00160D38.inc"
};

char D_L01_00160D50[8] DATA_SECTION(D_L01_00160D50) =
#include "data_inc/l01/D_L01_00160D50.inc"
    ;

u32 D_L01_00160D58[] DATA_SECTION(D_L01_00160D58) = {
#include "data_inc/l01/D_L01_00160D58.inc"
};

u32 D_L01_00160D68[] DATA_SECTION(D_L01_00160D68) = {
#include "data_inc/l01/D_L01_00160D68.inc"
};

char D_L01_00160D78[8] DATA_SECTION(D_L01_00160D78) =
#include "data_inc/l01/D_L01_00160D78.inc"
    ;

u32 D_L01_00160D80[] DATA_SECTION(D_L01_00160D80) = {
#include "data_inc/l01/D_L01_00160D80.inc"
};

u32 D_L01_00160D98[2] DATA_SECTION(D_L01_00160D98) = {0};

char D_L01_00160DA0[8] DATA_SECTION(D_L01_00160DA0) =
#include "data_inc/l01/D_L01_00160DA0.inc"
    ;

u32 D_L01_00160DA8[] DATA_SECTION(D_L01_00160DA8) = {
#include "data_inc/l01/D_L01_00160DA8.inc"
};

char D_L01_00160DC0[16] DATA_SECTION(D_L01_00160DC0) =
#include "data_inc/l01/D_L01_00160DC0.inc"
    ;

char D_L01_00160DD0[16] DATA_SECTION(D_L01_00160DD0) =
#include "data_inc/l01/D_L01_00160DD0.inc"
    ;

char D_L01_00160DE0[16] DATA_SECTION(D_L01_00160DE0) =
#include "data_inc/l01/D_L01_00160DE0.inc"
    ;

char D_L01_00160DF0[16] DATA_SECTION(D_L01_00160DF0) =
#include "data_inc/l01/D_L01_00160DF0.inc"
    ;

char D_L01_00160E00[16] DATA_SECTION(D_L01_00160E00) =
#include "data_inc/l01/D_L01_00160E00.inc"
    ;

char D_L01_00160E10[16] DATA_SECTION(D_L01_00160E10) =
#include "data_inc/l01/D_L01_00160E10.inc"
    ;

char D_L01_00160E20[16] DATA_SECTION(D_L01_00160E20) =
#include "data_inc/l01/D_L01_00160E20.inc"
    ;

char D_L01_00160E30[16] DATA_SECTION(D_L01_00160E30) =
#include "data_inc/l01/D_L01_00160E30.inc"
    ;

char D_L01_00160E40[16] DATA_SECTION(D_L01_00160E40) =
#include "data_inc/l01/D_L01_00160E40.inc"
    ;

char D_L01_00160E50[16] DATA_SECTION(D_L01_00160E50) =
#include "data_inc/l01/D_L01_00160E50.inc"
    ;

char D_L01_00160E60[16] DATA_SECTION(D_L01_00160E60) =
#include "data_inc/l01/D_L01_00160E60.inc"
    ;

char D_L01_00160E70[16] DATA_SECTION(D_L01_00160E70) =
#include "data_inc/l01/D_L01_00160E70.inc"
    ;

char D_L01_00160E80[16] DATA_SECTION(D_L01_00160E80) =
#include "data_inc/l01/D_L01_00160E80.inc"
    ;

char D_L01_00160E90[16] DATA_SECTION(D_L01_00160E90) =
#include "data_inc/l01/D_L01_00160E90.inc"
    ;

char D_L01_00160EA0[16] DATA_SECTION(D_L01_00160EA0) =
#include "data_inc/l01/D_L01_00160EA0.inc"
    ;

char D_L01_00160EB0[16] DATA_SECTION(D_L01_00160EB0) =
#include "data_inc/l01/D_L01_00160EB0.inc"
    ;

char D_L01_00160EC0[8] DATA_SECTION(D_L01_00160EC0) =
#include "data_inc/l01/D_L01_00160EC0.inc"
    ;

char D_L01_00160EC8[] DATA_SECTION(D_L01_00160EC8) =
#include "data_inc/l01/D_L01_00160EC8.inc"
    ;

char D_L01_00160ED8[] DATA_SECTION(D_L01_00160ED8) =
#include "data_inc/l01/D_L01_00160ED8.inc"
    ;

char D_L01_00160EE0[16] DATA_SECTION(D_L01_00160EE0) =
#include "data_inc/l01/D_L01_00160EE0.inc"
    ;

char D_L01_00160EF0[8] DATA_SECTION(D_L01_00160EF0) =
#include "data_inc/l01/D_L01_00160EF0.inc"
    ;

char D_L01_00160EF8[8] DATA_SECTION(D_L01_00160EF8) =
#include "data_inc/l01/D_L01_00160EF8.inc"
    ;

char D_L01_00160F00[8] DATA_SECTION(D_L01_00160F00) =
#include "data_inc/l01/D_L01_00160F00.inc"
    ;

u32 D_L01_00160F08[] DATA_SECTION(D_L01_00160F08) = {
#include "data_inc/l01/D_L01_00160F08.inc"
};

char D_L01_00160F20[8] DATA_SECTION(D_L01_00160F20) =
#include "data_inc/l01/D_L01_00160F20.inc"
    ;

u32 D_L01_00160F28[] DATA_SECTION(D_L01_00160F28) = {
#include "data_inc/l01/D_L01_00160F28.inc"
};

u32 D_L01_00160F40[] DATA_SECTION(D_L01_00160F40) = {
#include "data_inc/l01/D_L01_00160F40.inc"
};

u32 D_L01_00160F60[] DATA_SECTION(D_L01_00160F60) = {
#include "data_inc/l01/D_L01_00160F60.inc"
};

u32 D_L01_00160F80[] DATA_SECTION(D_L01_00160F80) = {
#include "data_inc/l01/D_L01_00160F80.inc"
};

u32 D_L01_00161240[3] DATA_SECTION(D_L01_00161240) = {0};

u32 D_L01_0016124C[] DATA_SECTION(D_L01_0016124C) = {
#include "data_inc/l01/D_L01_0016124C.inc"
};

u8 D_L01_00161280 DATA_SECTION(D_L01_00161280) =
#include "data_inc/l01/D_L01_00161280.inc"
    ;

u8 D_L01_00161281 DATA_SECTION(D_L01_00161281) =
#include "data_inc/l01/D_L01_00161281.inc"
    ;

u8 D_L01_00161282 DATA_SECTION(D_L01_00161282) =
#include "data_inc/l01/D_L01_00161282.inc"
    ;

u8 D_L01_00161283 DATA_SECTION(D_L01_00161283) =
#include "data_inc/l01/D_L01_00161283.inc"
    ;

u8 D_L01_00161284 DATA_SECTION(D_L01_00161284) =
#include "data_inc/l01/D_L01_00161284.inc"
    ;

u8 D_L01_00161285 DATA_SECTION(D_L01_00161285) =
#include "data_inc/l01/D_L01_00161285.inc"
    ;

u16 D_L01_00161286 DATA_SECTION(D_L01_00161286) =
#include "data_inc/l01/D_L01_00161286.inc"
    ;

u32 D_L01_00161288 DATA_SECTION(D_L01_00161288) = 0;

float D_L01_0016128C DATA_SECTION(D_L01_0016128C) =
#include "data_inc/l01/D_L01_0016128C.inc"
    ;

float D_L01_00161290 DATA_SECTION(D_L01_00161290) =
#include "data_inc/l01/D_L01_00161290.inc"
    ;

u32 D_L01_00161294[] DATA_SECTION(D_L01_00161294) = {
#include "data_inc/l01/D_L01_00161294.inc"
};

u32 D_L01_001612C0[] DATA_SECTION(D_L01_001612C0) = {
#include "data_inc/l01/D_L01_001612C0.inc"
};

u32 D_L01_001612E0[] DATA_SECTION(D_L01_001612E0) = {
#include "data_inc/l01/D_L01_001612E0.inc"
};

u32 D_L01_00161300[] DATA_SECTION(D_L01_00161300) = {
#include "data_inc/l01/D_L01_00161300.inc"
};

u32 D_L01_00161350 DATA_SECTION(D_L01_00161350) = 0;

u32 D_L01_00161354 DATA_SECTION(D_L01_00161354) = 0;

u32 D_L01_00161358[] DATA_SECTION(D_L01_00161358) = {
#include "data_inc/l01/D_L01_00161358.inc"
};

float D_L01_00161A30 DATA_SECTION(D_L01_00161A30) =
#include "data_inc/l01/D_L01_00161A30.inc"
    ;

u32 D_L01_00161A34[] DATA_SECTION(D_L01_00161A34) = {
#include "data_inc/l01/D_L01_00161A34.inc"
};

u32 D_L01_00161B10[] DATA_SECTION(D_L01_00161B10) = {
#include "data_inc/l01/D_L01_00161B10.inc"
};

float D_L01_00161BB0[] DATA_SECTION(D_L01_00161BB0) = {
#include "data_inc/l01/D_L01_00161BB0.inc"
};

float D_L01_00161BC0[] DATA_SECTION(D_L01_00161BC0) = {
#include "data_inc/l01/D_L01_00161BC0.inc"
};

float D_L01_00161BD0[] DATA_SECTION(D_L01_00161BD0) = {
#include "data_inc/l01/D_L01_00161BD0.inc"
};

float D_L01_00161BE0[] DATA_SECTION(D_L01_00161BE0) = {
#include "data_inc/l01/D_L01_00161BE0.inc"
};

float D_L01_00161BF0[] DATA_SECTION(D_L01_00161BF0) = {
#include "data_inc/l01/D_L01_00161BF0.inc"
};

float D_L01_00161C00[] DATA_SECTION(D_L01_00161C00) = {
#include "data_inc/l01/D_L01_00161C00.inc"
};

float D_L01_00161C10[] DATA_SECTION(D_L01_00161C10) = {
#include "data_inc/l01/D_L01_00161C10.inc"
};

float D_L01_00161C20[] DATA_SECTION(D_L01_00161C20) = {
#include "data_inc/l01/D_L01_00161C20.inc"
};

u32 D_L01_00161C40[4] DATA_SECTION(D_L01_00161C40) = {0};

float D_L01_00161C50[] DATA_SECTION(D_L01_00161C50) = {
#include "data_inc/l01/D_L01_00161C50.inc"
};

u32 D_L01_00161C70[] DATA_SECTION(D_L01_00161C70) = {
#include "data_inc/l01/D_L01_00161C70.inc"
};

u32 D_L01_00161C98[] DATA_SECTION(D_L01_00161C98) = {
#include "data_inc/l01/D_L01_00161C98.inc"
};

u32 D_L01_00161CA8[] DATA_SECTION(D_L01_00161CA8) = {
#include "data_inc/l01/D_L01_00161CA8.inc"
};

u32 D_L01_00161CD0[] DATA_SECTION(D_L01_00161CD0) = {
#include "data_inc/l01/D_L01_00161CD0.inc"
};

u32 D_L01_00161CE0[] DATA_SECTION(D_L01_00161CE0) = {
#include "data_inc/l01/D_L01_00161CE0.inc"
};

u32 D_L01_00161CF0[] DATA_SECTION(D_L01_00161CF0) = {
#include "data_inc/l01/D_L01_00161CF0.inc"
};

u32 D_L01_00161D00[] DATA_SECTION(D_L01_00161D00) = {
#include "data_inc/l01/D_L01_00161D00.inc"
};

u32 D_L01_00161D14[] DATA_SECTION(D_L01_00161D14) = {
#include "data_inc/l01/D_L01_00161D14.inc"
};

float D_L01_00161D80[] DATA_SECTION(D_L01_00161D80) = {
#include "data_inc/l01/D_L01_00161D80.inc"
};

float D_L01_00161D90[] DATA_SECTION(D_L01_00161D90) = {
#include "data_inc/l01/D_L01_00161D90.inc"
};

float D_L01_00161DA0[] DATA_SECTION(D_L01_00161DA0) = {
#include "data_inc/l01/D_L01_00161DA0.inc"
};

float D_L01_00161DB0[] DATA_SECTION(D_L01_00161DB0) = {
#include "data_inc/l01/D_L01_00161DB0.inc"
};

char D_L01_00161DC8[16] DATA_SECTION(D_L01_00161DC8) =
#include "data_inc/l01/D_L01_00161DC8.inc"
    ;

u32 D_L01_00161DD8[] DATA_SECTION(D_L01_00161DD8) = {
#include "data_inc/l01/D_L01_00161DD8.inc"
};

float D_L01_00161FA0 DATA_SECTION(D_L01_00161FA0) =
#include "data_inc/l01/D_L01_00161FA0.inc"
    ;

float D_L01_00161FA4 DATA_SECTION(D_L01_00161FA4) =
#include "data_inc/l01/D_L01_00161FA4.inc"
    ;

float D_L01_00161FA8[] DATA_SECTION(D_L01_00161FA8) = {
#include "data_inc/l01/D_L01_00161FA8.inc"
};

float D_L01_00161FB0 DATA_SECTION(D_L01_00161FB0) =
#include "data_inc/l01/D_L01_00161FB0.inc"
    ;

float D_L01_00161FB4 DATA_SECTION(D_L01_00161FB4) =
#include "data_inc/l01/D_L01_00161FB4.inc"
    ;

float D_L01_00161FB8 DATA_SECTION(D_L01_00161FB8) =
#include "data_inc/l01/D_L01_00161FB8.inc"
    ;

u32 D_L01_00161FBC[] DATA_SECTION(D_L01_00161FBC) = {
#include "data_inc/l01/D_L01_00161FBC.inc"
};

u32 D_L01_00161FE0[] DATA_SECTION(D_L01_00161FE0) = {
#include "data_inc/l01/D_L01_00161FE0.inc"
};

u32 D_L01_00162058 DATA_SECTION(D_L01_00162058) =
#include "data_inc/l01/D_L01_00162058.inc"
    ;

u32 D_L01_0016205C[] DATA_SECTION(D_L01_0016205C) = {
#include "data_inc/l01/D_L01_0016205C.inc"
};

float D_L01_001620A0[] DATA_SECTION(D_L01_001620A0) = {
#include "data_inc/l01/D_L01_001620A0.inc"
};

float D_L01_001620B0[] DATA_SECTION(D_L01_001620B0) = {
#include "data_inc/l01/D_L01_001620B0.inc"
};

u32 D_L01_001620C0[] DATA_SECTION(D_L01_001620C0) = {
#include "data_inc/l01/D_L01_001620C0.inc"
};

u32 D_L01_00162100[] DATA_SECTION(D_L01_00162100) = {
#include "data_inc/l01/D_L01_00162100.inc"
};

float D_L01_00162154 DATA_SECTION(D_L01_00162154) =
#include "data_inc/l01/D_L01_00162154.inc"
    ;

float D_L01_00162158 DATA_SECTION(D_L01_00162158) =
#include "data_inc/l01/D_L01_00162158.inc"
    ;

float D_L01_0016215C DATA_SECTION(D_L01_0016215C) =
#include "data_inc/l01/D_L01_0016215C.inc"
    ;

float D_L01_00162160 DATA_SECTION(D_L01_00162160) =
#include "data_inc/l01/D_L01_00162160.inc"
    ;

float D_L01_00162164 DATA_SECTION(D_L01_00162164) =
#include "data_inc/l01/D_L01_00162164.inc"
    ;

float D_L01_00162168 DATA_SECTION(D_L01_00162168) =
#include "data_inc/l01/D_L01_00162168.inc"
    ;

u32 D_L01_0016216C[] DATA_SECTION(D_L01_0016216C) = {
#include "data_inc/l01/D_L01_0016216C.inc"
};

u32 D_L01_001621A0 DATA_SECTION(D_L01_001621A0) = 0;

u32 D_L01_001621A4[] DATA_SECTION(D_L01_001621A4) = {
#include "data_inc/l01/D_L01_001621A4.inc"
};
