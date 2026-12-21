/* Level 10 (Orxon), its data records
   vtbl: 0x001DD900 to 0x001DE170
   camvtbl: 0x001DE180 to 0x001DE234
   sndvtbl: 0x001DE280 to 0x001DE298
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"

u32 D_L10_001DD900[] DATA_SECTION(D_L10_001DD900) = {
#include "data_inc/l10/D_L10_001DD900.inc"
};

u32 D_L10_001DE128[] DATA_SECTION(D_L10_001DE128) = {
#include "data_inc/l10/D_L10_001DE128.inc"
};

u32 D_L10_001DE140[] DATA_SECTION(D_L10_001DE140) = {
#include "data_inc/l10/D_L10_001DE140.inc"
};

u32 D_L10_001DE158[] DATA_SECTION(D_L10_001DE158) = {
#include "data_inc/l10/D_L10_001DE158.inc"
};

u32 D_L10_001DE180[] DATA_SECTION(D_L10_001DE180) = {
#include "data_inc/l10/D_L10_001DE180.inc"
};

u32 D_L10_001DE280[] DATA_SECTION(D_L10_001DE280) = {
#include "data_inc/l10/D_L10_001DE280.inc"
};
