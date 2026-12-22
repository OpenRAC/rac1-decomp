/* Writes to blocks of the stash that are there already. The stash is the store in the memory of the IOP
   (src/game/system/stash.c). Starts at 0x00295010 (was stash_00295010.c). */
#include "common.h"
#include "structs/misc.h"
#include "include_asm.h"
#include "asm_functions/executable.h"

extern StashBlock l00_stash_slots[];

#define STASH_BLOCKS 64
#define STASH_NO_BLOCK -3
#define STASH_PAST_END -1

/* Starts to copy QWC units of 16 bytes from ADDRESS into a block, from its unit OFFSET on. Returns 0, or
   STASH_NO_BLOCK, or STASH_PAST_END when the block is not that long. The copy still runs when this returns. */
int send_dma_to_stash_slot(int address, unsigned int slot, int offset, int qwc) {
    int dma[4];
    int block_qwc;
    if (slot >= STASH_BLOCKS)
        return STASH_NO_BLOCK;
    block_qwc = l00_stash_slots[slot].qwc;
    if (block_qwc == 0)
        return STASH_NO_BLOCK;
    if (block_qwc < offset + qwc)
        return STASH_PAST_END;
    dma[0] = address;
    dma[1] = (int)((char *)l00_stash_slots[slot].ram + offset * 16);
    dma[2] = qwc * 16;
    dma[3] = 0;
    sce_sif_set_dma(dma, 1 /* one copy */);
    return 0;
}

/* How long a block is, in units of 16 bytes, or STASH_NO_BLOCK. Nothing calls it. */
int GetStashSlotSize(unsigned int slot) {
    if (slot >= STASH_BLOCKS)
        return STASH_NO_BLOCK;
    return l00_stash_slots[slot].qwc;
}

/* The end of that function, `return STASH_NO_BLOCK`, which the split of the program counts as one of its own
   (config/overlays/joined.tsv). */
int GetStashSlotSize_Tail(void) {
    return STASH_NO_BLOCK;
}
