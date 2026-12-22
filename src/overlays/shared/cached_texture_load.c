/* A copy of LoadDebugFont (src/game/system/bloaders.c) in the level programs. Only the level's copy of InitOnce calls
   it, and nothing calls that: the font is loaded once, at the start of the game. Starts at 0x001EB380 (was
   bloaders_001EB380.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/disc.h"
#include "structs/gs_packet.h"
#include "game/system/bloaders.h"

extern DiscTable disc_table;
extern char debug_font_pif_buffer[];
extern int Load(void *, int, int);
extern int depth_buffer_address MACRO_ADDR;
extern long debug_font_tex0 MACRO_ADDR;

#define DEBUG_FONT_IN_DEPTH 0xC0000 /* bytes from the start of the depth buffer */

/* Reads the debug font from the disc, puts it in the free bits of the depth buffer, and keeps its TEX0 for the text
   functions. */
void LoadCachedTexture(void) {
    long registers[3];

    Load(debug_font_pif_buffer, disc_table.debug_font.sector, disc_table.debug_font.size);
    LoadPifAsPSMT8H(debug_font_pif_buffer, registers, depth_buffer_address + DEBUG_FONT_IN_DEPTH, 0x3FFC00);
    debug_font_tex0 = registers[0];
}
