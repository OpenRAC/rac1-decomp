/*
 * Loads one driver for the IOP, the second processor of the PS2, from the memory of the EE. InitOnce (initonce.c)
 * calls it for each driver.
 *
 * init.cpp in the original source; text 0x201D58-0x201E10. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/sif/load_module.h"

extern int sce_sif_alloc_iop_heap(int);

extern void sce_sif_free_iop_heap();

/* Copies a driver of `size` bytes to memory of the IOP and starts it. Returns 0 when it did not start.
   BUG: when the copy cannot begin (modid 0), it returns 1 all the same and keeps the memory. Nobody reads the
   result. */
int LoadIRXModule(void *module, void *size) {
    int buf[4];
    int result;
    int modid;
    int status;
    int ret = 1;

    result = sce_sif_alloc_iop_heap((int)size);
    buf[0] = (int)module;
    buf[1] = result;
    buf[2] = (int)size;
    buf[3] = 0;
    modid = sce_sif_set_dma(buf, 1);
    if (modid != 0) {
        while (sce_sif_dma_stat(modid) >= 0) {
        }
        status = sif_load_iop_module_buffer(result, 0, 0);
        if (status < 0) {
            ret = 0;
        }
        sce_sif_free_iop_heap(result);
    }
    return ret;
}
