/*
 * One function in assembly: it skins and lights the model of a moby.
 *
 * cmecpu.cpp in the original source; text 0x1EE9F8-0x1EFD70. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/records.h"
#include "structs/misc.h"


/* cmecpu_process(record, work memory): MobyAnimProc calls it for each moby that is drawn, after its pose, whose joint
   matrices are still in the scratchpad. It moves each corner of the model with up to three joints, works out its colour
   under the lights of the moby, and writes both into the packet, where moby_proc left room for them. Then the same for
   the parts that shine like metal, when there are any. Returns the next record. */
ASM_FUNC("asm/handwritten/text", func_001EE9F8);
