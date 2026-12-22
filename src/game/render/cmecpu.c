/*
 * One function in assembly, a part of the animation of mobys.
 *
 * cmecpu.cpp in the original source; text 0x1EE9F8-0x1EFD70. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/records.h"
#include "structs/misc.h"


/* cmecpu_process: called from MobyAnimProc for the model of a moby (what it does to it is not worked out). */
ASM_FUNC("asm/handwritten/text", func_001EE9F8);
