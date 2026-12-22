/*
 * Shows the unpacked pictures of a film: the packet that sends one to the GS, and the two interrupts that send the
 * next one and free it.
 *
 * movie/disp.cpp in the original source; text 0x23C5E0-0x23C9C0. Name and boundary from the NTSC split of this
 * game, mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/misc.h"
#include "structs/dma_regs.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "data/executable.h"
#include "core/gs/put_draw_env.h"

extern int draw_buffer_address MACRO_ADDR;
extern DisplayBuffers *active_fs_aa_buffer MACRO_ADDR;

#define BLOCK 16 /* the IPU gives blocks of 16 by 16 pixels, row by row from the top, then the next column */
#define BLOCK_BYTES (BLOCK * BLOCK * 4)

/* Makes the packet that sends a picture of a movie to the GS, block by block, and then draws it in the picture that
   the TV shows. */
void setImageTag(unsigned long *packet, unsigned int image, int width, int height) {
    int columns, rows;
    int column, row;

    packet[0] = DMA_CNT(3);
    packet[1] = 0;
    packet[2] = GIF_AD(2);
    packet[3] = GIF_REGS_AD;
    packet[4] = ((long)(draw_buffer_address >> 8) << 32) | (8UL << 48) /* 512 pixels wide */;
    packet[5] = GS_REG_BITBLTBUF;
    packet[6] = BLOCK | ((long)BLOCK << 32);
    packet[7] = GS_REG_TRXREG;
    packet += 8;
    columns = width >> 4;
    rows = height >> 4;
    for (column = 0; column < columns; column++) {
        for (row = 0; row < rows; row++) {
            packet[0] = DMA_CNT(4);
            packet[1] = 0;
            packet[2] = GIF_AD(2);
            packet[3] = GIF_REGS_AD;
            packet[4] = ((unsigned long)(column << 4) << 32) | ((unsigned long)(row << 4) << 48);
            packet[5] = GS_REG_TRXPOS;
            packet[6] = 0;
            packet[7] = GS_REG_TRXDIR;
            packet[8] = GIF_IMAGE | (BLOCK_BYTES / 16);
            packet[9] = 0;
            ((unsigned int *)packet)[20] = DMA_REF(BLOCK_BYTES / 16);
            ((unsigned int *)packet)[21] = image & PHYSICAL_ADDRESS;
            packet[11] = 0;
            image += BLOCK_BYTES;
            packet += 12;
        }
    }
    ((unsigned int *)packet)[0] = DMA_REF(9);
    ((unsigned int *)packet)[1] = (unsigned int)&active_fs_aa_buffer->storage_tag & PHYSICAL_ADDRESS;
    ((unsigned int *)packet)[2] = 0;
    ((unsigned int *)packet)[3] = VIF_DIRECT(9);
    ((unsigned int *)packet)[4] = DMA_REF(37);
    ((unsigned int *)packet)[5] = (unsigned int)fs_aa_resample_packet;
    ((unsigned int *)packet)[6] = 0;
    ((unsigned int *)packet)[7] = VIF_DIRECT(37);
    packet += 4;
    packet[0] = DMA_END;
    packet[1] = 0;
}

/* vblankHandler: the interrupt of each vertical blank. A picture takes two of them, one for each half picture: in the
   first one it is sent to the GS and drawn, in the second one it is only drawn again (the end of its packet). */
ASM_FUNC("asm/handwritten/text", func_0023C7A8);

/* handler_endimage: the interrupt when a packet was sent. After the second one of a picture its place is free again. */
ASM_FUNC("asm/handwritten/text", func_0023C910);

extern volatile int movie_display_active MACRO_ADDR; /* vblankHandler reads it */
extern volatile int movie_vblank_count MACRO_ADDR;

/* Shows pictures from here on, starting with the other half picture than `field`. */
void startDisplay(int field) {
    while (sce_gs_sync_v(0) == field) {
    }
    movie_display_active = 1;
    movie_vblank_count = 0;
}

/* Stops to show pictures. */
void endDisplay(void) {
    movie_display_active = 0;
}
