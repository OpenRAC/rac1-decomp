/*
 * Loads the font for the debug texts, and sends its picture to the memory of the GS. The level programs have a copy
 * of this file. (The b in the name may stand for boot; assumed.)
 *
 * bloaders.cpp in the original source; text 0x1E94E8-0x1E9730. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/misc.h"
#include "structs/disc.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "game/system/bloaders.h"
#include "data/executable.h"
#include "asm_functions/executable.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "core/gs/load_image.h"

/* Sends a picture with 256 colours to the memory of the GS: the palette (colours of 32 or 16 bits) to `cbp` and the
   pixels to `tbp`, both in bytes. The pixels are GS_PIXELS_8H: they use only the top 8 bits of each word, which are
   free in the depth buffer. tex0_out gets TEX0 for drawing with it, then 1 and 0 (TEX1 and MIPTBP1; assumed). The
   values go through a struct in memory because the game reads them again after each call. */
void LoadPifAsPSMT8H(void *pif_data, void *tex0_out, int tbp, int cbp) {
    MipUpload upload;
    GsLoadImage load;
    PictureFile *picture = pif_data;
    unsigned long *out = tex0_out;
    int block;

    FastMemSet(&upload, 0, sizeof(upload));
    upload.palette_address = (int)picture->palette;
    if (picture->palette_pixels == GS_PIXELS_32) {
        upload.palette_size = GS_PALETTE_SIZE;
    } else {
        upload.palette_size = GS_PALETTE_SIZE / 2;
    }
    block = cbp >> 8;
    upload.width_log2 = log2dim(picture->width);
    upload.height_log2 = log2dim(picture->height);
    upload.mip_addresses[0] = (int)((char *)picture + (upload.palette_size + 32));
    upload.mip_sizes[0] = picture->width * picture->height;
    sceGsSetDefLoadImage(&load, block, 1, picture->palette_pixels, 0, 0, 16, 16);
    flush_cache(0);
    sceGsExecLoadImage(&load, (void *)upload.palette_address);
    wait_for_graphics_pipeline_idle(0, 0);
    upload.buffer_widths[0] = picture->width >> 6;
    if (upload.buffer_widths[0] <= 0) {
        upload.buffer_widths[0] = 1;
    }
    upload.blocks[0] = tbp >> 8;
    sceGsSetDefLoadImage(&load, upload.blocks[0], upload.buffer_widths[0], GS_PIXELS_8H, 0, 0, picture->width,
                         picture->height);
    flush_cache(0);
    sceGsExecLoadImage(&load, (void *)upload.mip_addresses[0]);
    wait_for_graphics_pipeline_idle(0, 0);
    out[0] = (unsigned long)upload.blocks[0] | GS_TEX0_BUFFER_WIDTH(upload.buffer_widths[0]) |
             GS_TEX0_PIXELS(GS_PIXELS_8H) | GS_TEX0_WIDTH_LOG2(upload.width_log2) |
             GS_TEX0_HEIGHT_LOG2(upload.height_log2) | GS_TEX0_HAS_ALPHA | GS_TEX0_PALETTE_BLOCK(block) |
             GS_TEX0_PALETTE_PIXELS(picture->palette_pixels) | GS_TEX0_LOAD_PALETTE;
    out[1] = 1;
    out[2] = 0;
}

extern DiscTable disc_table;
extern int Load(void *, int, int);

extern int depth_buffer_address MACRO_ADDR;
extern long debug_font_tex0 MACRO_ADDR;

#define DEBUG_FONT_IN_DEPTH 0xC0000 /* bytes from the start of the depth buffer */

/* Reads the debug font from the disc (DiscTable.debug_font), puts it in the free bits of the depth buffer, and
   keeps its TEX0 for the text functions. */
void LoadDebugFont(void) {
    long registers[3];

    Load(debug_font_buffer, disc_table.debug_font.sector, disc_table.debug_font.size);
    LoadPifAsPSMT8H(debug_font_buffer, registers, depth_buffer_address + DEBUG_FONT_IN_DEPTH,
                    TEXTURE_MEMORY - GS_PALETTE_SIZE);
    debug_font_tex0 = registers[0];
}

LINKER_REMNANT("asm/remnants/text", func_001E9728);
