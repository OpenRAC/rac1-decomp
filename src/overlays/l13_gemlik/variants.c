/* Functions of level 13 added after the first split; stubs added by tools/overlay_variants.py, replaced by C as
   functions are matched. */
#include "common.h"
#include "include_asm.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "enums/level.h"
#include "game/render/vuchain.h"
#include "structs/gs_packet.h"

extern int g_current_level_index MACRO_ADDR;

extern int depth_buffer_address MACRO_ADDR;
/* Draws the Gemlik sky shells and particles on level 13, then restores the GS draw registers. */
void draw_paged_sky_shells(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_GEMLIK) {
        draw_three_sky_shells_with_particles();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
