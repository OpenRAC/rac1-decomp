/* Level 08 (Batalia), its data records
   vtbl: 0x001FCC00 to 0x001FD530
   camvtbl: 0x001FD580 to 0x001FD634
   sndvtbl: 0x001FD680 to 0x001FD6B0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L08_001FCC00[] DATA_SECTION(D_L08_001FCC00) = {
#include "data_inc/l08/D_L08_001FCC00.inc"
};

u32 D_L08_001FD4E8[] DATA_SECTION(D_L08_001FD4E8) = {
#include "data_inc/l08/D_L08_001FD4E8.inc"
};

u32 D_L08_001FD500[] DATA_SECTION(D_L08_001FD500) = {
#include "data_inc/l08/D_L08_001FD500.inc"
};

u32 D_L08_001FD518[] DATA_SECTION(D_L08_001FD518) = {
#include "data_inc/l08/D_L08_001FD518.inc"
};

u32 D_L08_001FD580[] DATA_SECTION(D_L08_001FD580) = {
#include "data_inc/l08/D_L08_001FD580.inc"
};

u32 D_L08_001FD680[] DATA_SECTION(D_L08_001FD680) = {
#include "data_inc/l08/D_L08_001FD680.inc"
};
