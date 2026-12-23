/* Data owned by src/core/mc/memory_card.c. Its values come from your own baserom (tools/data_in_c.py). */
#include "common.h"

int mc_current_func[] DATA_SECTION(D_00132EA8) = {
#include "data_inc/D_00132EA8.inc"
};

int pad2_initialized[2] DATA_SECTION(D_00132ED0) = {0};

#include "data_inc/D_00132ED8.refs"
int pad2_last_dma_counters[] DATA_SECTION(D_00132ED8) = {
#include "data_inc/D_00132ED8.inc"
};

u32 mc_rpc_bind_error_message[] DATA_SECTION(D_00153550) = {
#include "data_inc/D_00153550.inc"
};

char mcserv_old_release_message[] DATA_SECTION(D_00153568) =
#include "data_inc/D_00153568.inc"
    ;

u32 mcman_old_release_message[] DATA_SECTION(D_00153590) = {
#include "data_inc/D_00153590.inc"
};

u32 dbc_rpc_bind_failure_message[] DATA_SECTION(D_001535D8) = {
#include "data_inc/D_001535D8.inc"
};

u32 dbc_module_version_mismatch_message[] DATA_SECTION(D_001535F0) = {
#include "data_inc/D_001535F0.inc"
};

char str_dbc_version_pair_fmt[] DATA_SECTION(D_00153618) =
#include "data_inc/D_00153618.inc"
    ;

u32 str_dbc_sif_dma_addr_fmt[] DATA_SECTION(D_00153640) = {
#include "data_inc/D_00153640.inc"
};

char dbc_set_work_address_rpc_error_message[] DATA_SECTION(D_00153658) =
#include "data_inc/D_00153658.inc"
    ;

u32 socket_create_rpc_error_message[] DATA_SECTION(D_00153678) = {
#include "data_inc/D_00153678.inc"
};

u32 dbc_get_dep_number_rpc_error_message[] DATA_SECTION(D_001536B8) = {
#include "data_inc/D_001536B8.inc"
};

u32 dbc_receive_rpc_error_message[] DATA_SECTION(D_001537A0) = {
#include "data_inc/D_001537A0.inc"
};
