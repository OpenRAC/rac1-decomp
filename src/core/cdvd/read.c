#include "common.h"
#include "core/gs/gparam.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/callbacks.h"
#include "data/executable.h"
#include "asm_functions/executable.h"

/*
 * core_text object 0x121750-0x121D18. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Six Sony SDK archive members back to back (each ends 8-byte aligned, so
 * no fill separates them): libcdvd's cdvd005.o (sceCdRead), cdvd015.o
 * (sceCdGetError, sce_cd_get_error), cdvd018.o (sceCdBreak, sce_cd_break)
 * and cdvd039.o (sceCdReadClock), then libgraph's graph001.o
 * (sceGsResetGraph, sceGsGetGParam = sceGsGetGParam). Built with Sony's
 * 2.9-ee (Makefile.sn, EE29_CORE), like the prebuilt archives they match.
 */

extern void scePrintf();

/* sceCdRead: queue one CD/DVD read request (lba, sectors, buffer, mode)
 * in the request block at native_cd_read_request and start it through the RPC
 * sif_call_rpc. Returns 1 when the RPC was accepted, 0 otherwise.
 * The volatile state clears precede the semaphore read; the verified
 * GNU 2.10-ee profile fills SignalSema's call slot with that word load.
 * Sector size by mode->datapattern: 1 -> 0x918, 2 -> 0x924, else 0x800. */

extern int cd_read_mode_flags NOT_SDA;
/* The request of a read, as the IOP takes it. */
typedef struct {
    int lba; /* 0x00 */
    int sectors; /* 0x04 */
    void *buf; /* 0x08 */
    unsigned char mode[3]; /* 0x0C: tries, speed, sector size (sceCdRMode) */
    unsigned char pad_0F;
    void *recv; /* 0x10: where the unaligned parts go */
    void *response; /* 0x14 */
} CdReadRequest;
extern CdReadRequest native_cd_read_request;
extern char native_cd_read_completion_buffer[];
extern int native_cd_read_response NOT_SDA;
extern char native_cd_read_submit_debug_message[];
extern char native_cd_read_queued_debug_message[];
extern volatile int cd_callback_num;
extern void sceSifWriteBackDCache(void *, int);

/* sceCdRead: asks the IOP to read SECTORS sectors from LBA into BUF. Returns 0 when the drive is busy or not ready. */
int sce_cd_read(int lba, int sectors, void *buf, unsigned char *mode) {
    CdReadRequest *req = &native_cd_read_request;
    int size;
    int r;

    if ((cd_read_mode_flags & 1) == 0) {
        if (cd_ncmd_disk_ready() == 6) {
            return 0;
        }
    }
    if (cd_ncmd_prechk(4) == 0) {
        return 0;
    }

    req->lba = lba;
    req->sectors = sectors;
    req->buf = buf;
    req->mode[0] = mode[0];
    req->mode[1] = mode[1];
    req->mode[2] = mode[2];
    req->recv = native_cd_read_completion_buffer;
    req->response = &native_cd_read_response;

    switch (mode[2]) {
        case 1:
            size = sectors * 2328;
            break;
        case 2:
            size = sectors * 2340;
            break;
        case 0:
        default:
            size = sectors << 11; /* 2048 */
            break;
    }

    native_cd_read_response = 0;
    if ((*(volatile int *)&cd_read_mode_flags & 2) == 0) {
        sceSifWriteBackDCache(buf, size);
    }
    sceSifWriteBackDCache(native_cd_read_completion_buffer, 0x90);
    sceSifWriteBackDCache(req, sizeof(CdReadRequest));
    sceSifWriteBackDCache(&native_cd_read_response, 4);
    if (cd_debug > 0) {
        scePrintf(native_cd_read_submit_debug_message);
    }

    cd_callback_num = 1;
    *(volatile int *)&cd_read_pending = 1;
    r = sif_call_rpc(cd_ncmd_client, 1, 1, req, sizeof(CdReadRequest), 0, 0, (void *)cd_read_end_callback,
                     native_cd_read_completion_buffer);
    if (r < 0) {
        cd_callback_num = 0;
        *(volatile int *)&cd_read_pending = 0;
        signal_semaphore(*(volatile int *)&cd_ncmd_sema);
        return 0;
    }
    if (cd_debug > 0) {
        scePrintf(native_cd_read_queued_debug_message);
    }
    return 1;
}

/* sceCdGetError, cd_ncmd_disk_ready's sibling: S-command 3, RPC 4, and -1
   rather than 0 as the failure result.

   The RPC failure is handled first (SignalSema, return -1), then the
   success path. That is the layout retail has, and it keeps 2.9-ee from
   cross-jumping the two `return -1` tails into one (SIZE 144/152 with
   the success path first, which 2.95.3 needed). */
int sce_cd_get_error(void) {
    int r;

    if (cd_scmd_prechk(3) == 0) {
        return -1;
    }
    if (sif_call_rpc(cd_scmd_client, 4, 0, 0, 0, &cd_scmd_result, 4, 0, 0) < 0) {
        signal_semaphore(cd_scmd_sema);
        return -1;
    }
    r = *(int *)((unsigned int)&cd_scmd_result | 0x20000000);
    signal_semaphore(cd_scmd_sema);
    return r;
}

extern volatile int cd_callback_num;

/* sceCdBreak, sibling of sce_cd_get_error: S-command 0x1E, RPC 0x16 on
   cd_scmd_client under the cd_scmd_sema semaphore, with the cd_callback_num busy flag
   set around it; returns the reply word read uncached. The volatile flag
   and semaphore reads stay out of the delay slots, where reorg never puts
   a volatile access (this module sees its globals as volatile, as
   cdvd000.o does).

   As in sce_cd_get_error, the RPC failure path comes first: with the success
   path first 2.9-ee merges the two `return 0` tails (SIZE 176/184). */
int sce_cd_break(void) {
    int r;

    if (cd_scmd_prechk(0x1E) == 0) {
        return 0;
    }
    cd_callback_num = 8;
    if (sif_call_rpc(cd_scmd_client, 0x16, 0, 0, 0, &cd_scmd_result, 4, 0, 0) < 0) {
        signal_semaphore(*(volatile int *)&cd_scmd_sema);
        cd_callback_num = 0;
        return 0;
    }
    cd_callback_num = 0;
    r = *(int *)((unsigned int)&cd_scmd_result | 0x20000000);
    signal_semaphore(*(volatile int *)&cd_scmd_sema);
    return r;
}

extern char cd_read_clock_before_rpc_debug_message[];
extern char cd_read_clock_after_copy_debug_message[];
typedef struct {
    char b[8];
} CdClock;

/* sceCdReadClock: S-command 0xF, RPC 1 with a 0x10-byte reply; the
   8-byte clock after the status word is copied out uncached. Failure
   path first, as in sce_cd_get_error. */
int sce_cd_read_clock(CdClock *out) {
    int r;

    if (cd_scmd_prechk(0xF) == 0) {
        return 0;
    }
    if (cd_debug > 0) {
        scePrintf(cd_read_clock_before_rpc_debug_message);
    }
    if (sif_call_rpc(cd_scmd_client, 1, 0, 0, 0, &cd_scmd_result, 0x10, 0, 0) < 0) {
        signal_semaphore(cd_scmd_sema);
        return 0;
    }
    *out = *(CdClock *)(((unsigned int)&cd_scmd_result + 4) | 0x20000000);
    if (cd_debug > 0) {
        scePrintf(cd_read_clock_after_copy_debug_message);
    }
    r = *(int *)((unsigned int)&cd_scmd_result | 0x20000000);
    signal_semaphore(cd_scmd_sema);
    return r;
}


extern void *sceGsGetGParam(void);          /* sceGsGetGParam */

/* sceGsResetGraph. Adapted from Lombyte's project (GPL-3.0) for PAL. */
void sceGsResetGraph(short mode, short inter, short out, short ff) {
    GsGParam *gp;

    switch (mode) {
        case 0:
            gp = (GsGParam *)sceGsGetGParam();
            *(volatile unsigned long *)0x12001000 = 0x200;
            gp->interlace = inter;
            gp->omode = out;
            gp->version = (short)((*(volatile unsigned long *)0x12001000 >> 16) & 0xFF);
            gs_put_imr(0xFF00);
            gp->ffmode = (ff != 0);
            if (gp->vsync_callback != 0) {
                disable_intc_atomic(2);
                remove_intc_handler(2, gp->vsync_handler_id);
                gp->vsync_callback = 0;
                gp->vsync_handler_id = 0;
            }
            set_gs_crt(inter & 1, out & 0xFF, ff & 1);
            break;
        case 1:
            *(volatile unsigned long *)0x12001000 = 0x100;
            break;
        case 5:
            gp = (GsGParam *)sceGsGetGParam();
            gp->ffmode = (ff != 0);
            gp->interlace = inter;
            gp->omode = out;
            gp->version = (short)((*(volatile unsigned long *)0x12001000 >> 16) & 0xFF);
            set_gs_crt(inter & 1, out & 0xFF, ff & 1);
            break;
    }
}

extern char CoreDataTable[];

/* sceGsGetGParam: the GS settings (interlace, mode, field or frame). */
void *sceGsGetGParam(void) {
    return CoreDataTable;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00121D14);
