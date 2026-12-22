/*
 * The packet of a frame: one list of DMA tags that goes to VU1 and the GS, with the functions that add to it and
 * send it. Its parts are marked, so that the CPU can wait for one of them. See docs/game/render.md.
 *
 * vuchain.cpp in the original source; text 0x2347F0-0x2352C8. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/display.h"
#include "structs/level_memory.h"
#include "structs/gs_packet.h"
#include "structs/dma_regs.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/render/draw.h"
#include "game/system/stub.h"
#include "core/gs/dma_and_sync_v.h"

extern void VU1_addGSregister(int, long);

/* The registers of the DMA channel to VU0. */
#define DMA_VIF0_CONTROL 0x10008000
#define DMA_VIF0_COUNT 0x10008020
#define DMA_VIF0_TAG 0x10008030
#define DMA_START_CHAIN 0x145 /* from the memory, with tags that go to the VIF too */

/* Sends a program to VU0, and waits until it is there. */
void VU0_loadMicroProgram(long *program) {
    while (HW_REG(DMA_VIF0_CONTROL) & DMA_BUSY) {
        spin_wait(16);
    }
    HW_REG(DMA_VIF0_COUNT) = 0;
    HW_REG(DMA_VIF0_TAG) = (unsigned int)program & PHYSICAL_ADDRESS;
    HW_REG(DMA_VIF0_CONTROL) = DMA_START_CHAIN;
    while (HW_REG(DMA_VIF0_CONTROL) & DMA_BUSY) {
        spin_wait(16);
    }
}

#include "enums/level.h"

extern int g_current_level_index MACRO_ADDR;
extern int current_vu_chain MACRO_ADDR;
extern int vu_chain_table[];

/* Sets how large the packet of a frame may be in this level. */
void select_level_vu_chain(void) {
    int level = g_current_level_index;
    if (level >= LEVEL_COUNT) {
        level = 0;
    }
    current_vu_chain = vu_chain_table[level];
}

/* The packet of a frame: everything that is drawn, in one list for the DMA. There are two of them, as one is sent while
   the next one is written. g_render_packet_cursor is where the next part goes. */
extern int *g_render_packet_cursor MACRO_ADDR;
extern int previous_render_packet_cursor MACRO_ADDR;

extern int vu1_chain_buffer_index MACRO_ADDR;

extern int render_packet_end MACRO_ADDR;
extern int vu1_chain_safe_end MACRO_ADDR;
extern int vu1_chain_buffers[2];
extern LevelMemory level_resource_buffers;

#define CHAIN_SAFE_BYTES 8192 /* nothing that can be left out is added behind this much before the end */

extern int vu1_chain_reserved_bytes MACRO_ADDR;

/* Starts with the first of the two packets. */
void VU1_initChain(void) {
    int packet = level_resource_buffers.draw_lists[0];
    int end;

    vu1_chain_buffers[0] = packet;
    vu1_chain_buffers[1] = level_resource_buffers.draw_lists[1];
    vu1_chain_buffer_index = 0;
    g_render_packet_cursor = (int *)packet;
    end = (int)g_render_packet_cursor + current_vu_chain - vu1_chain_reserved_bytes;
    render_packet_end = end;
    vu1_chain_safe_end = end - CHAIN_SAFE_BYTES;
}

/* Goes on with the other packet. */
void VU1_swapChain(void) {
    int buffer = 1 - vu1_chain_buffer_index;
    int packet = vu1_chain_buffers[buffer];
    int end;

    previous_render_packet_cursor = (int)g_render_packet_cursor;
    vu1_chain_buffer_index = buffer;
    g_render_packet_cursor = (int *)packet;
    end = (int)g_render_packet_cursor + current_vu_chain - vu1_chain_reserved_bytes;
    render_packet_end = end;
    vu1_chain_safe_end = end - CHAIN_SAFE_BYTES;
}

#define CHAIN_ALL_PARTS 0x1F /* all of enum ChainPart */

extern int vu1_chain_peak_bytes MACRO_ADDR;
extern volatile int vif_chain_flags SDATA(vif_chain_flags);
extern char vu1_chain_overflow_message[];

/* Ends the packet and sends it. When it is too large nothing is sent, and the parts count as done.
   BUG: it only looks at that when the packet is larger than all before it, so the next one of the same size is sent.
   KEPT: vif_chain_flags is volatile, so its store stays out of the delay slot. */
void VU1_sendChain(void) {
    int size;
    int is_too_large;
    int *channel;

    vif_chain_flags |= CHAIN_ALL_PARTS;
    size = (int)g_render_packet_cursor - vu1_chain_buffers[vu1_chain_buffer_index];
    is_too_large = 0;
    if (vu1_chain_peak_bytes < size) {
        vu1_chain_peak_bytes = size;
        if (current_vu_chain < size) {
            STUB_printf(vu1_chain_overflow_message);
            is_too_large = 1;
        }
    }
    if (is_too_large == 0) {
        g_render_packet_cursor[0] = DMA_END;
        g_render_packet_cursor[1] = 0;
        g_render_packet_cursor[2] = 0;
        g_render_packet_cursor[3] = 0;
        channel = sce_dma_get_chan(1);
        *channel |= 0xC0 /* tags go to the VIF too (0x40), and stop at interrupts (0x80) */;
        flush_cache(0);
        sce_dma_send(channel, vu1_chain_buffers[vu1_chain_buffer_index]);
    } else {
        vif_chain_flags = 0;
    }
}

extern volatile int vif_chain_flags SDATA(vif_chain_flags);
extern char vu1_chain_sync_timeout_message[];

/* Waits until the parts of the packet in `mask` (enum ChainPart) are drawn. If that takes too long, the GS starts
   again. */
void VU1_syncChain(int mask) {
    int tries = 0;
    while ((*(int *)&vif_chain_flags & mask) != 0) {
        spin_wait(1024);
        if (tries > 100000) {
            STUB_printf(vu1_chain_sync_timeout_message);
            reset_graphics();
            break;
        }
        tries++;
    }
}

/* Adds rows of 16 bytes that are somewhere else in memory. */
void VU1_addDataRef(void *data, int rows) {
    g_render_packet_cursor[0] = DMA_REF(rows);
    g_render_packet_cursor[1] = (int)data;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = 0;
    g_render_packet_cursor += 4;
}

LINKER_REMNANT("asm/remnants/text", func_00234B98);

#define VIF_UNPACK_ROWS 0x6C000000

/* Adds rows of 16 bytes for the data memory of VU1 at `address`. */
void write_vif_unpack_packet(int address, void *src, int rows) {
    g_render_packet_cursor[0] = DMA_CNT(rows);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = VIF_STCYCL(4, 4);
    g_render_packet_cursor[3] = address | (rows << 16) | VIF_UNPACK_ROWS;
    g_render_packet_cursor += 4;
    FastMemCopy(g_render_packet_cursor, src, rows * 16);
    g_render_packet_cursor += rows * 4;
}

LINKER_REMNANT("asm/remnants/text", func_00234C48);

/* Adds one VIF code. */
void vu1_add_vif_code(int code) {
    g_render_packet_cursor[0] = DMA_CNT(0);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = code;
    g_render_packet_cursor += 4;
}

/* In the first and the second word of a GIF tag: the last one, and one register in its list. */
#define GIF_LAST 0x8000
#define GIF_ONE_REGISTER 0x10000000

/* Sets a register of the GS (GS_REG_...).
   The name is the one in Lombyte's project for the NTSC version, where it has one more argument. */
void VU1_addGSregister(int reg, long value) {
    g_render_packet_cursor[0] = DMA_CNT(2);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(2);
    g_render_packet_cursor[4] = GIF_LAST | 1;
    g_render_packet_cursor[5] = GIF_ONE_REGISTER;
    g_render_packet_cursor[6] = GIF_REGS_AD;
    g_render_packet_cursor[7] = 0;
    *(long *)(g_render_packet_cursor + 8) = value;
    g_render_packet_cursor[10] = reg;
    g_render_packet_cursor[11] = 0;
    g_render_packet_cursor += 12;
}

LINKER_REMNANT("asm/remnants/text", func_00234D50);

extern ScreenExtent g_screen_extent;
#define GS_REG_SCISSOR 0x40

/* From here on only what is inside of this area of the screen is drawn. The right and the lower edge are inside. */
void VU1_setScissor(int left, int right, int top, int bottom) {
    left = left < 0 ? 0 : left;
    right = right > g_screen_extent.width - 1 ? g_screen_extent.width - 1 : right;
    top = top < 0 ? 0 : top;
    bottom = bottom > g_screen_extent.height - 1 ? g_screen_extent.height - 1 : bottom;
    g_render_packet_cursor[0] = DMA_CNT(2);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(2);
    g_render_packet_cursor[4] = GIF_LAST | 1;
    g_render_packet_cursor[5] = GIF_ONE_REGISTER;
    g_render_packet_cursor[6] = GIF_REGS_AD;
    g_render_packet_cursor[7] = 0;
    *(long *)(g_render_packet_cursor + 8) = (long)left | ((long)right << 16) | ((long)top << 32) | ((long)bottom << 48);
    g_render_packet_cursor[10] = GS_REG_SCISSOR;
    g_render_packet_cursor[11] = 0;
    g_render_packet_cursor += 12;
}

__asm__(".section .text\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_00234E78);

extern char vu1_gs_regs_tex_flush[];

/* The GS waits for the textures that were sent before it draws on. */
void VU1_texFlush(void) {
    g_render_packet_cursor[0] = DMA_REF(3);
    g_render_packet_cursor[1] = (int)vu1_gs_regs_tex_flush;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(3);
    g_render_packet_cursor += 4;
}

extern char normal_gs_regs_dma_payload[];

/* Sets the registers of the GS that most things are drawn with. */
void VU1_gsRegsNormal(void) {
    g_render_packet_cursor[0] = DMA_REF(3);
    g_render_packet_cursor[1] = (int)normal_gs_regs_dma_payload;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(3);
    g_render_packet_cursor += 4;
}

extern char vu1_gs_regs_alt_dma_source[];

/* The same with an alpha test at 128, not 96: what is thinner writes its colour but no depth. draw.c uses it for the
   draw callbacks, the effects, the particles and the HUD. */
void vu1_gs_regs_alt(void) {
    g_render_packet_cursor[0] = DMA_REF(3);
    g_render_packet_cursor[1] = (int)vu1_gs_regs_alt_dma_source;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(3);
    g_render_packet_cursor += 4;
}

LINKER_REMNANT("asm/remnants/text", func_00234FA0);

/* Sends the registers of draw_environment (SetPalMode fills them): drawing goes to the whole screen again.
   queue_strip_vu_state uses it. */
void VU1_gsRegsDrawEnvironment(void) {
    g_render_packet_cursor[0] = DMA_REF(11);
    g_render_packet_cursor[1] = (int)draw_environment;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(11);
    g_render_packet_cursor += 4;
}

LINKER_REMNANT("asm/remnants/text", func_00235008);

#define DMA_VIF1_MAY_INTERRUPT 0x20000 /* DMA_STATUS; writing a 1 changes it */
#define DMA_CHANNEL_VIF1 1
#define DMA_CHANNEL_BUS_ERROR 15

extern int vif1_dma_handler_id MACRO_ADDR;
extern int vu1_halt_handler_id MACRO_ADDR;

extern void enable_dmac_atomic(int);

extern void print_register_values_and_halt(void);

/* Starts the interrupts of the DMA to VU1, once: one for each part of the packet that is done, and one for errors.
   KEPT: the store is not volatile, unlike the one in DMAC_VIF1_Disable. */
void DMAC_VIF1_Enable(void) {
    if (vif1_dma_handler_id == 0 && vu1_halt_handler_id == 0) {
        if ((HW_REG(DMA_STATUS) & DMA_VIF1_MAY_INTERRUPT) == 0) {
            *(int *)DMA_STATUS = DMA_VIF1_MAY_INTERRUPT;
        }
        vif1_dma_handler_id = add_dmac_handler(DMA_CHANNEL_VIF1, (void *)vif1_dma_interrupt_handler, (void *)0);
        vu1_halt_handler_id =
            add_dmac_handler(DMA_CHANNEL_BUS_ERROR, (void *)print_register_values_and_halt, (void *)0);
        enable_dmac_atomic(DMA_CHANNEL_VIF1);
    }
}

/* Stops the interrupts of the DMA to VU1 again and removes both handlers. */
void DMAC_VIF1_Disable(void) {
    if ((HW_REG(DMA_STATUS) & DMA_VIF1_MAY_INTERRUPT) != 0) {
        HW_REG(DMA_STATUS) = DMA_VIF1_MAY_INTERRUPT;
    }
    remove_dmac_handler(DMA_CHANNEL_VIF1, vif1_dma_handler_id);
    remove_dmac_handler(DMA_CHANNEL_BUS_ERROR, vu1_halt_handler_id);
    disable_dmac_atomic(DMA_CHANNEL_VIF1);
    vif1_dma_handler_id = 0;
    vu1_halt_handler_id = 0;
}

/* vif1_dma_interrupt_handler: the DMA to VU1 stopped at a tag: marks that part of the packet (enum ChainPart) as
   done and starts the DMA again. At the end of the packet it marks all parts as done. A bus error has its own handler,
   print_register_values_and_halt. */
ASM_FUNC("asm/handwritten/text", func_00235118);

/* The registers of the DMA channel to VU1. */
#define DMA_VIF1_CONTROL 0x10009000
#define DMA_VIF1_TAG 0x10009030

extern char dmac_bus_error_message[];
extern char dma1_register_values_format[];
extern char dma_halt_question_message[];

/* The DMA read from a bad address: prints where, and stops the game. */
void print_register_values_and_halt(void) {
    int control = HW_REG(DMA_VIF1_CONTROL);
    int tag_address = HW_REG(DMA_VIF1_TAG);

    STUB_printf(dmac_bus_error_message);
    STUB_printf(dma1_register_values_format, control, tag_address);
    STUB_printf(dma_halt_question_message);
    while (1) {
        ;
    }
}

/* KEPT: the same cursor again, as rows: a pointer to int gives one instruction less. */
extern struct DmaTag *g_render_packet_cursor_q __asm__("D_00161000") MACRO_ADDR;

#define DMA_CNT_INTERRUPT 0x90000000

/* Adds a tag with an interrupt: CHAIN_PART_DONE(part) says which part ends here. */
void append_dma_tag(int bits) {
    struct DmaTag *tag = g_render_packet_cursor_q++;
    tag->tag = bits + DMA_CNT_INTERRUPT;
    tag->addr = 0;
    tag->vif0 = 0;
    tag->vif1 = 0;
}
