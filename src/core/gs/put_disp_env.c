#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/read.h"
#include "core/gs/gparam.h"
#include "core/gs/gs_env.h"
#include "core/gs/gs_regs.h"

/*
 * core_text object 0x122140-0x122200. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph, graph004.o (sceGsPutDispEnv). Built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE), like the prebuilt libgraph.a.
 *
 * Used by render/framebuf.c to show the frame that is ready.
 */

/* sceGsPutDispEnv: writes the display settings to the GS: PMODE, DISPFB, DISPLAY, and the last field. GS version 1
 * (GsGParam.version) gets them in read circuit 1 and EXTDATA, without SMODE2; later versions in read circuit 2 and
 * BGCOLOR, with SMODE2. */
void sce_gs_put_disp_env(GsDispEnv *env) {
    GsGParam *gp = sceGsGetGParam();

    if (gp->version == 1) {
        GS_REG64(GS_PMODE) = env->pmode;
        GS_REG64(GS_DISPFB1) = env->dispfb;
        GS_REG64(GS_DISPLAY1) = env->display;
        GS_REG64(GS_EXTDATA) = env->bgcolor;
    } else {
        GS_REG64(GS_PMODE) = env->pmode;
        GS_REG64(GS_SMODE2) = env->smode2;
        GS_REG64(GS_DISPFB2) = env->dispfb;
        GS_REG64(GS_DISPLAY2) = env->display;
        GS_REG64(GS_BGCOLOR) = env->bgcolor;
    }
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_001221FC);
