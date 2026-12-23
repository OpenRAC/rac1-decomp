#include "common.h"
#include "core/gs/gparam.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/callbacks.h"
#include "core/cdvd/commands.h"
#include "core/gs/gs_regs.h"
#include "data/executable.h"
#include "asm_functions/executable.h"

/*
 * core_text object 0x121750-0x121D18. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Five Sony SDK archive members back to back (each ends 8-byte aligned, so
 * no fill separates them): libcdvd's cdvd005.o (sceCdRead), cdvd015.o
 * (sceCdGetError), cdvd018.o (sceCdBreak) and cdvd039.o (sceCdReadClock),
 * then libgraph's graph001.o (sceGsResetGraph, sceGsGetGParam). Built with
 * Sony's 2.9-ee (Makefile.sn, EE29_CORE), like the prebuilt archives they
 * match.
 *
 * Users in the game: storage/wad.c and the loaders (reads at start), the
 * movie player's file thread, audio/stream.c and 989snd (reads while
 * playing), the pause menu and the save files (clock), and every place that
 * sets the video mode (sceGsResetGraph).
 */

extern void scePrintf();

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

/* sceCdRead: asks the IOP to read SECTORS sectors from LBA into BUF; sceCdSync tells when it is done. MODE has the
   number of tries, the speed and the sector size: 0 2048 bytes, 1 2328, 2 2340. Returns 0 when the drive is busy or not
   ready. */
int sce_cd_read(int lba, int sectors, void *buf, unsigned char *mode) {
    CdReadRequest *req = &native_cd_read_request;
    int size;
    int r;

    if ((cd_read_mode_flags & 1) == 0) {
        if (cd_ncmd_disk_ready() == CDVD_NOT_READY) {
            return 0;
        }
    }
    if (cd_ncmd_prechk(CDVD_CHECK_READ) == 0) {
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
        case CD_SECTORS_OF_2328:
            size = sectors * 2328;
            break;
        case CD_SECTORS_OF_2340:
            size = sectors * 2340;
            break;
        case CD_SECTORS_OF_2048:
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

    cd_callback_num = CDVD_RUNS_READ;
    *(volatile int *)&cd_read_pending = 1;
    r = sif_call_rpc(cd_ncmd_client, CDVD_N_READ, 1, (int)req, sizeof(CdReadRequest), 0, 0, (int)cd_read_end_callback,
                     (int)native_cd_read_completion_buffer);
    if (r < 0) {
        cd_callback_num = CDVD_RUNS_NOTHING;
        *(volatile int *)&cd_read_pending = 0;
        signal_semaphore(*(volatile int *)&cd_ncmd_sema);
        return 0;
    }
    if (cd_debug > 0) {
        scePrintf(native_cd_read_queued_debug_message);
    }
    return 1;
}

/* sceCdGetError: how the last command ended: 0 for no error, -1 when the question cannot be asked. S
   command. The failure arm comes first, as in cd_ncmd_disk_ready. */
int sce_cd_get_error(void) {
    int r;

    if (cd_scmd_prechk(CDVD_CHECK_GET_ERROR) == 0) {
        return -1;
    }
    if (sif_call_rpc(cd_scmd_client, CDVD_S_GET_ERROR, 0, 0, 0, (int)&cd_scmd_result, 4, 0, 0) < 0) {
        signal_semaphore(cd_scmd_sema);
        return -1;
    }
    r = *(int *)((unsigned int)&cd_scmd_result | CDVD_UNCACHED);
    signal_semaphore(cd_scmd_sema);
    return r;
}

extern volatile int cd_callback_num;

/* sceCdBreak: stops the read that is running. S command. cd_callback_num holds the command's number while
   it runs. The answer is read through its uncached address; the failure arm comes first. */
int sce_cd_break(void) {
    int r;

    if (cd_scmd_prechk(CDVD_CHECK_BREAK) == 0) {
        return 0;
    }
    cd_callback_num = CDVD_RUNS_BREAK;
    if (sif_call_rpc(cd_scmd_client, CDVD_S_BREAK, 0, 0, 0, (int)&cd_scmd_result, 4, 0, 0) < 0) {
        signal_semaphore(*(volatile int *)&cd_scmd_sema);
        cd_callback_num = CDVD_RUNS_NOTHING;
        return 0;
    }
    cd_callback_num = CDVD_RUNS_NOTHING;
    r = *(int *)((unsigned int)&cd_scmd_result | CDVD_UNCACHED);
    signal_semaphore(*(volatile int *)&cd_scmd_sema);
    return r;
}

extern char cd_read_clock_before_rpc_debug_message[];
extern char cd_read_clock_after_copy_debug_message[];
typedef struct {
    char b[8];
} CdClock;

/* sceCdReadClock: the console's clock, in Japan's time and in BCD digits (the game converts it with libscf). S command:
   the answer is a status word and the eight bytes of the clock. */
int sce_cd_read_clock(CdClock *out) {
    int r;

    if (cd_scmd_prechk(CDVD_CHECK_READ_CLOCK) == 0) {
        return 0;
    }
    if (cd_debug > 0) {
        scePrintf(cd_read_clock_before_rpc_debug_message);
    }
    if (sif_call_rpc(cd_scmd_client, CDVD_S_READ_CLOCK, 0, 0, 0, (int)&cd_scmd_result, 0x10, 0, 0) < 0) {
        signal_semaphore(cd_scmd_sema);
        return 0;
    }
    *out = *(CdClock *)(((unsigned int)&cd_scmd_result + 4) | CDVD_UNCACHED);
    if (cd_debug > 0) {
        scePrintf(cd_read_clock_after_copy_debug_message);
    }
    r = *(int *)((unsigned int)&cd_scmd_result | CDVD_UNCACHED);
    signal_semaphore(cd_scmd_sema);
    return r;
}

extern void *sceGsGetGParam(void); /* sceGsGetGParam */

/* sceGsResetGraph: sets up the output of the GS (interlace, video mode, frame or field). MODE is enum GsResetMode:
   GS_RESET_ALL also takes the vsync callback off.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
void sceGsResetGraph(short mode, short inter, short out, short ff) {
    GsGParam *gp;

    switch (mode) {
        case GS_RESET_ALL:
            gp = (GsGParam *)sceGsGetGParam();
            GS_REG64(GS_CSR) = GS_CSR_RESET;
            gp->interlace = inter;
            gp->omode = out;
            gp->version = (short)((GS_REG64(GS_CSR) >> 16) & 0xFF);
            gs_put_imr(0xFF00);
            gp->ffmode = (ff != 0);
            if (gp->vsync_callback != 0) {
                disable_intc_atomic(INTC_VBLANK_START);
                remove_intc_handler(INTC_VBLANK_START, gp->vsync_handler_id);
                gp->vsync_callback = 0;
                gp->vsync_handler_id = 0;
            }
            set_gs_crt(inter & 1, out & 0xFF, ff & 1);
            break;
        case GS_RESET_FIFO:
            GS_REG64(GS_CSR) = GS_CSR_FLUSH;
            break;
        case GS_RESET_OUTPUT:
            gp = (GsGParam *)sceGsGetGParam();
            gp->ffmode = (ff != 0);
            gp->interlace = inter;
            gp->omode = out;
            gp->version = (short)((GS_REG64(GS_CSR) >> 16) & 0xFF);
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
