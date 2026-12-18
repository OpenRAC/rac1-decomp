#ifndef STRUCTS_DMA_REGS_H
#define STRUCTS_DMA_REGS_H

/* The registers of the EE that the C code uses itself. */
#define HW_REG(address) (*(volatile unsigned int *)(address))

/* The IPU, which unpacks movies. */
#define IPU_COMMAND 0x10002000
#define IPU_CONTROL 0x10002010 /* bits 4 to 7: rows in its output */
#define IPU_POSITION 0x10002020 /* bits 0 to 6: the bit it reads; 8 to 11 and 16 to 17: rows in its input */
#define IPU_INPUT_TOP 0x10002030 /* the next 32 bits of its input */

/* DMA channels 3 (from the IPU) and 4 (to the IPU). */
#define DMA_FROM_IPU_CONTROL 0x1000B000
#define DMA_FROM_IPU_ADDRESS 0x1000B010
#define DMA_FROM_IPU_COUNT 0x1000B020
#define DMA_TO_IPU_CONTROL 0x1000B400
#define DMA_TO_IPU_ADDRESS 0x1000B410
#define DMA_TO_IPU_COUNT 0x1000B420
#define DMA_TO_IPU_TAG 0x1000B430

/* DMA channels 8 (from scratchpad) and 9 (to scratchpad). */
#define DMA_FROM_SPR_CONTROL 0x1000D000
#define DMA_FROM_SPR_ADDRESS 0x1000D010
#define DMA_FROM_SPR_COUNT 0x1000D020
#define DMA_FROM_SPR_SPR_ADDRESS 0x1000D080
#define DMA_TO_SPR_CONTROL 0x1000D400
#define DMA_TO_SPR_ADDRESS 0x1000D410
#define DMA_TO_SPR_COUNT 0x1000D420
#define DMA_TO_SPR_TAG 0x1000D430
#define DMA_TO_SPR_SPR_ADDRESS 0x1000D480

/* For all channels. */
#define DMA_CONTROL 0x1000E000
#define DMA_STATUS 0x1000E010
#define DMA_HOLD_READ 0x1000F520
#define DMA_HOLD_WRITE 0x1000F590
#define DMA_HOLD_ALL 0x10000

/* DMA_..._CONTROL */
#define DMA_CHAIN_FROM_MEMORY 5
#define DMA_BUSY 0x100

/* An address without its bits for the cache, as the DMA wants it. */
#define PHYSICAL_ADDRESS 0x0FFFFFFF
/* The same memory, but not through the cache. */
#define UNCACHED(address) (((unsigned int)(address) & PHYSICAL_ADDRESS) | 0x20000000)

#endif /* STRUCTS_DMA_REGS_H */
