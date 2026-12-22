#ifndef CORE_GS_GS_REGS_H
#define CORE_GS_GS_REGS_H

/* What the EE reaches directly of the GS and of the way to it: the registers of the GS itself, VIF1 and the GIF.
   Names as in the public documentation of the PS2. The DMA channels are in structs/dma_regs.h. */

/* The registers of the GS have 64 bits. */
#define GS_REG64(address) (*(volatile unsigned long *)(address))
#define GS_PMODE 0x12000000 /* which read circuits are on, and how they mix */
#define GS_SMODE2 0x12000020 /* interlace, and frames or fields */
#define GS_DISPFB1 0x12000070 /* read circuit 1: where the picture is */
#define GS_DISPLAY1 0x12000080 /* and where it goes on the screen */
#define GS_DISPFB2 0x12000090 /* the same of read circuit 2 */
#define GS_DISPLAY2 0x120000A0
#define GS_EXTDATA 0x120000C0
#define GS_BGCOLOR 0x120000E0
#define GS_CSR 0x12001000
#define GS_BUSDIR 0x12001040 /* 1: from the GS to the EE */

/* GS_PMODE */
#define GS_PMODE_CIRCUIT_2 0x2 /* EN2: only read circuit 2 is on */
#define GS_PMODE_ONE 0x4 /* CRTMD: always 1 */
#define GS_PMODE_FIXED_ALPHA 0x20 /* MMOD: the circuits mix by the alpha in this register */
#define GS_PMODE_ALPHA_2 0x40 /* AMOD: the alpha that goes out is that of circuit 2 */

/* GS_SMODE2 */
#define GS_SMODE2_INTERLACE 1 /* INT */
#define GS_SMODE2_FRAME 2 /* FFMD: every line is read (frames), not every second one (fields) */

/* GS_CSR */
#define GS_CSR_FINISH 2 /* all drawing is done; writing it clears it */
#define GS_CSR_FLUSH 0x100
#define GS_CSR_RESET 0x200
#define GS_CSR_FIELD_SHIFT 13 /* the bit of the field that is shown */

/* The GIF, which feeds the GS */
#define GIF_CONTROL 0x10003000 /* 1: reset */
#define GIF_STATUS 0x10003020

/* In a tag for the GIF */
#define GIF_TAG_COUNT 0x7FFF /* NLOOP */
#define GIF_FLG_IMAGE 2 /* FLG: pixels follow */

/* VIF1, which feeds VU1 and the GIF */
#define VIF1_STATUS 0x10003C00
#define VIF1_RESET 0x10003C10 /* FBRST */
#define VIF1_ERROR 0x10003C20 /* ERR */
#define VIF1_FIFO 0x10005000

/* VIF1_STATUS */
#define VIF1_FROM_GS 0x800000 /* the FIFO goes to the EE */
#define VIF1_FIFO_COUNT 0x1F000000 /* quadwords in the FIFO */

#define INTC_VBLANK_START 2 /* the interrupt at the start of a V-sync */

/* How often the functions of libgraph and libdma look at a register before they give up */
#define GS_POLL_MAX 0x1000000

#define GS_REG_FINISH 0x61 /* asks for GS_CSR_FINISH */

/* Formats of the pixels in the memory of the GS (PSM) */
enum GsPixelFormat {
    PSM_CT32 = 0x00,
    PSM_CT24 = 0x01,
    PSM_CT16 = 0x02,
    PSM_CT16S = 0x0A,
    PSM_T8 = 0x13, /* 8 bits, a place in a palette */
    PSM_T4 = 0x14,
    PSM_T8H = 0x1B, /* 8 bits in the top byte of 32 */
    PSM_T4HL = 0x24,
    PSM_T4HH = 0x2C,
    PSM_Z32 = 0x30, /* depth */
    PSM_Z24 = 0x31,
    PSM_Z16 = 0x32,
    PSM_Z16S = 0x3A
};

/* GsGParam.omode: the video mode */
enum GsVideoMode { GS_MODE_NTSC = 2, GS_MODE_PAL = 3, GS_MODE_480P = 0x50 };

#endif /* CORE_GS_GS_REGS_H */
