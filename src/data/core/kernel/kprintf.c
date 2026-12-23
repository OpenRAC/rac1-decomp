/* Data owned by src/core/kernel/kprintf.c. Its values come from your own baserom (tools/data_in_c.py). */
#include "common.h"

extern void serialPutchar();
extern u32 D_00152A48[];

int deci2_buffered_byte_count DATA_SECTION(D_0012FCFC) = {0};

void (*kprintf_putchar_hook)(s32) DATA_SECTION(D_0012FD00) = (void (*)(s32))serialPutchar;

int sif_cmd_init_done DATA_SECTION(D_0012FD04) = {0};

int RpcCommandState[] DATA_SECTION(D_0012FD08) = {
#include "data_inc/D_0012FD08.inc"
};

s32 fio_async_semas[] DATA_SECTION(D_0012FD10) = {
#include "data_inc/D_0012FD10.inc"
};

u32 sif_file_completion_bank_index DATA_SECTION(D_0012FD90) = 0;

int FsResetState DATA_SECTION(D_0012FD94) = {0};

s32 fs_double_buffered DATA_SECTION(D_0012FD98) = {0};

int fio_wait_sema DATA_SECTION(D_0012FD9C) = {
#include "data_inc/D_0012FD9C.inc"
};

int fio_iob_sema DATA_SECTION(D_0012FDA0) = {
#include "data_inc/D_0012FDA0.inc"
};

int fio_async_table_sema DATA_SECTION(D_0012FDA4) = {
#include "data_inc/D_0012FDA4.inc"
};

void *server_version_record_address DATA_SECTION(D_0012FDA8) = D_00152A48;

int iop_heap_bind_state DATA_SECTION(D_0012FDAC) = {
#include "data_inc/D_0012FDAC.inc"
};

u32 D_00152A48[] DATA_SECTION(D_00152A48) = {
#include "data_inc/D_00152A48.inc"
};
