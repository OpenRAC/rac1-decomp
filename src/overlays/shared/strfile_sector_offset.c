/* A copy of getFIFOindex (src/game/movie/vibuf.c) in the level programs. Starts at 0x002F0A30 (was
   movie_strfile_002F0A30.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/dma_regs.h"
#include "structs/movie.h"

/* In which slot of the ring of picture data an address is. When the DMA has read the tag at the end, which has no data,
   its address is the one just behind that tag, among the tags and not in the ring. It goes on with the first slot. */
u32 Strfile_GetSectorOffset(ViBuf *buf, u32 address) {
    if (address == (((buf->slot_count << 4) + (u32)buf->tags + 16) & PHYSICAL_ADDRESS))
        return 0;
    return (address - buf->data) >> VI_SLOT_LOG2;
}
