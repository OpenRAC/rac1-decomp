/* Data owned by src/game/ui/menu.c. Its values come from your own baserom (tools/data_in_c.py). */
#include "common.h"
#include "structs/data/game_ui_menu.h"

int max_coverage_save_result_by_level[20] DATA_SECTION(D_0013D668) = {0};

u32 menu_item_decimal_format[] DATA_SECTION(D_0015FE60) = {
#include "data_inc/D_0015FE60.inc"
};

char menu_token_error_text[] DATA_SECTION(D_0015FE68) =
#include "data_inc/D_0015FE68.inc"
    ;

int marker_half_size[] DATA_SECTION(D_0015FE70) = {
#include "data_inc/D_0015FE70.inc"
};

int map_point_mobys[] DATA_SECTION(D_00199578) = {
#include "data_inc/D_00199578.inc"
};

u32 level_map_transforms[] DATA_SECTION(D_0019EA70) = {
#include "data_inc/D_0019EA70.inc"
};

int map_coverage_active[127] DATA_SECTION(D_001A0218) = {0};

int map_filter_flag_0 DATA_SECTION(D_001A04A8) = {0};

int map_filter_flag_1 DATA_SECTION(D_001A04AC) = {0};

s32 map_filter_flag_2 DATA_SECTION(D_001A04B0) = {0};

int map_filter_flag_3 DATA_SECTION(D_001A04B4) = {0};

int map_filter_flag_4 DATA_SECTION(D_001A04B8) = {0};

int map_filter_flag_5 DATA_SECTION(D_001A04BC) = {0};

#include "data_inc/D_001A04C0.refs"
int map_filter_flag_6[] DATA_SECTION(D_001A04C0) = {
#include "data_inc/D_001A04C0.inc"
};

#include "data_inc/D_001A0538.refs"
u32 menu_state_handlers[] DATA_SECTION(D_001A0538) = {
#include "data_inc/D_001A0538.inc"
};

int level_object_index_boundaries[] DATA_SECTION(D_001E06B8) = {
#include "data_inc/D_001E06B8.inc"
};

NibbleBits map_coverage_nibble_contribution_table DATA_SECTION(D_001E83B0) = {
#include "data_inc/D_001E83B0.inc"
};
