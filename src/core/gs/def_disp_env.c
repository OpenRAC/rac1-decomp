#include "common.h"
#include "core/gs/gparam.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/kernel/kprintf.h"
#include "asm_functions/executable.h"
#include "core/cdvd/read.h"
#include "core/libc/atoi_calloc.h"
#include "core/gs/gs_env.h"
#include "core/gs/gs_regs.h"

/*
 * core_text object 0x121D18-0x122140. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph, graph003.o (checkModelVersion, _GetGsDxDyOffset,
 * sceGsSetDefDispEnv). Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like the prebuilt libgraph.a.
 *
 * Offers: the display settings (which part of video memory goes to the TV,
 * and where). Used by render/framebuf.c and the overlays' screen setup.
 */

extern void scePrintf();

extern int sceOpen(void *path, int mode);

extern void sceClose(int fd);

extern char romver_path[];

/* checkModelVersion: is the console newer than 8 June 2001? Reads the version string of the boot ROM (rom0:ROMVER) and
 * compares the date at its end, read as one number, with 20010608. */
int checkModelVersion(void) {
    int fd;
    char buf[256];
    char *p;
    unsigned int n;

    fd = sceOpen(romver_path, 1);
    if (fd < 0) {
        return -1;
    }
    n = 0;
    p = buf;
    while (n < 256) {
        sceRead(fd, p, 1);
        if (*p++ == 0) {
            break;
        }
        n++;
    }
    sceClose(fd);
    return 20010608 < libc_atoi(&buf[n - 9]);
}

ASM_FUNC("asm/handwritten/core_text", func_00121DB8);

extern char gs_def_disp_env_mode_error_msg[];

/* sceGsSetDefDispEnv: fills DISP for a W x H picture at DX, DY, for the video mode in use. */
void sceGsDefDispEnv(GsDispEnv *disp, short psm, short w, short h, short dx, short dy) {
    GsGParam *gp;
    int dx1, dy1, dx2, dy2;
    int mode;
    short omode;
    unsigned short imode;

    gp = sceGsGetGParam();
    if (gp->omode != GS_MODE_NTSC && gp->omode != GS_MODE_PAL && checkModelVersion() != 0) {
        _GetGsDxDyOffset(gp->omode, &dx1, &dy1, &dx2, &dy2);
    } else {
        dy2 = 0;
        dx2 = 0;
        dy1 = 0;
        dx1 = 0;
    }
    imode = gp->interlace;
    disp->pmode = GS_PMODE_CIRCUIT_2 | GS_PMODE_ONE | GS_PMODE_FIXED_ALPHA | GS_PMODE_ALPHA_2;
    if (gp->interlace != 0) {
        if (gp->ffmode != 0) {
            disp->smode2 = GS_SMODE2_INTERLACE | GS_SMODE2_FRAME;
        } else {
            disp->smode2 = GS_SMODE2_INTERLACE;
        }
    } else {
        disp->smode2 = GS_SMODE2_FRAME;
    }
    disp->dispfb = ((unsigned long)(psm & 0xF) << 15) | ((unsigned long)(((w + 63) >> 6) & 0x3F) << 9);
    omode = gp->omode;
    if (omode == GS_MODE_NTSC) {
        if ((short)imode == 1) {
            int magh = (w + 2559) / w;
            unsigned long dxo = (unsigned long)dx1 + 636;
            disp->display =
                ((((unsigned long)(magh - 1) << 23) |
                  (((dx * magh + dxo) & 0xFFF) | ((unsigned long)(gp->ffmode ? (h << 1) - 1 : h - 1) << 44))) |
                 (((unsigned long)(dy + dy1 + 50) & 0xFFF) << 12)) |
                ((unsigned long)(magh * w - 1) << 32);
        } else {
            int magh = (w + 2559) / w;
            unsigned long dxo = (unsigned long)dx1 + 636;
            magh = (w + 2559) / w;
            disp->display = ((((unsigned long)((w + 2559) / w - 1) << 23) |
                              (((dx * ((w + 2559) / w) + dxo) & 0xFFF) | ((unsigned long)(h - 1) << 44))) |
                             (((unsigned long)(dy + dy1 + 25) & 0xFFF) << 12)) |
                            ((unsigned long)((w + 2559) / w * w - 1) << 32);
        }
    } else if (omode == GS_MODE_PAL) {
        if ((short)imode == 1) {
            int magh = (w + 2559) / w;
            unsigned long dxo = (unsigned long)dx1 + 656;
            disp->display =
                ((((unsigned long)(magh - 1) << 23) |
                  (((dx * magh + dxo) & 0xFFF) | ((unsigned long)(gp->ffmode ? (h << 1) - 1 : h - 1) << 44))) |
                 (((unsigned long)(dy + dy1 + 72) & 0xFFF) << 12)) |
                ((unsigned long)(magh * w - 1) << 32);
        } else {
            int magh = (w + 2559) / w;
            unsigned long dxo = (unsigned long)dx1 + 656;
            magh = (w + 2559) / w;
            disp->display = ((((unsigned long)((w + 2559) / w - 1) << 23) |
                              (((dx * ((w + 2559) / w) + dxo) & 0xFFF) | ((unsigned long)(h - 1) << 44))) |
                             (((unsigned long)(dy + dy1 + 36) & 0xFFF) << 12)) |
                            ((unsigned long)((w + 2559) / w * w - 1) << 32);
        }
    } else if (omode == GS_MODE_480P) {
        unsigned long dxo = (unsigned long)(dx * 2) + 232;
        disp->display =
            ((((unsigned long)(h - 1) << 44) | ((((720 - w) / 2 * 2 + (unsigned long)dx1 + dxo) & 0xFFF) | 0x800000)) |
             (((unsigned long)(dy + dy1 + 35) & 0xFFF) << 12)) |
            ((unsigned long)(w * 2 - 1) << 32);
    } else {
        scePrintf(gs_def_disp_env_mode_error_msg);
    }
    disp->bgcolor = 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012213C);
