/* Two parts of what level 02 (Aridia) draws. See docs/game/aridia.md.
   The counters of the hunt for Skid: how many sand sharks and how many of their nests are left
   (update_skid_mcmarx_relocation_sequence shows them, one on each side of the screen). And the sky.
   Starts at 0x0023D600 (was hud_0023D600.c). */
#include "common.h"
#include "include_asm.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "asm_functions/executable.h"
#include "game/ui/hud.h"
#include "enums/level.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/render/vuchain.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "core/libc/sprintf.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/gs_packet.h"

/* HudElement.fade of these counters */
#define COUNTER_OPEN 0 /* how far the bar is open */
#define COUNTER_TEXT 1 /* and how far the number is faded in, once it is open */

/* The ticks that the bar takes to open, and the number to fade in: HudElement.fade counts them. The functions that draw
   have the same number as aridia_hud_counter_open_steps and aridia_hud_counter_text_fade_steps. */
#define COUNTER_TICKS scale_ticks(8)

/* Update function of the counters: opens the bar and then shows the number; in the last 5 ticks the other way round.
   Each call is one step, so closing takes up to 16, longer than those 5 ticks: `slide` is set to 1 meanwhile, so
   update_hud_elements does not put the element that waits in its place before the bar is closed. */
void update_hud_counter_transition(HudElement *hud) {
    unsigned char *fade = hud->fade;
    if (hud->timer >= scale_ticks(5)) {
        if (fade[COUNTER_OPEN] < COUNTER_TICKS) {
            fade[COUNTER_OPEN] = fade[COUNTER_OPEN] + 1;
        } else if (fade[COUNTER_TEXT] < COUNTER_TICKS) {
            fade[COUNTER_TEXT] = fade[COUNTER_TEXT] + 1;
        }
    } else {
        if (fade[COUNTER_TEXT] != 0 || fade[COUNTER_OPEN] != 0) {
            hud->slide = 1;
        }
        if (fade[COUNTER_TEXT] != 0) {
            fade[COUNTER_TEXT] = fade[COUNTER_TEXT] - 1;
        } else if (fade[COUNTER_OPEN] != 0) {
            fade[COUNTER_OPEN] = fade[COUNTER_OPEN] - 1;
        }
    }
    hud->shown = *hud->value;
}

extern s32 truncate_float_to_s32(f32);

extern s32 frame_size[];
extern s32 pal_mode MACRO_ADDR;
extern char hud_counter_decimal_format[];
/* All numbers here are in the data: 8 and 8 steps, x 24 and 480, light blue from alpha 0 to
   128, a bar 48 or 70 wide. */
extern s32 aridia_hud_counter_open_steps SDATA(aridia_hud_counter_open_steps);
extern s32 aridia_hud_counter_text_fade_steps SDATA(aridia_hud_counter_text_fade_steps);
extern s32 l02_hud_counter_left_anchor_x SDATA(l02_hud_counter_left_anchor_x);
extern s32 l02_hud_counter_right_anchor_x SDATA(l02_hud_counter_right_anchor_x);
extern s32 l02_hud_counter_text_fade_start_color SDATA(l02_hud_counter_text_fade_start_color);
extern s32 l02_hud_counter_text_fade_end_color SDATA(l02_hud_counter_text_fade_end_color);
extern s32 l02_hud_counter_narrow_bar_width SDATA(l02_hud_counter_narrow_bar_width);
extern s32 l02_hud_counter_wide_bar_width SDATA(l02_hud_counter_wide_bar_width);

/* Draws a counter: a bar at the bottom of the screen that opens to the inside, with the icon at its outer end and the
   number on it, right-aligned. The bar is one picture stretched, with a rounded end on each side. A value that goes up
   to 9 gets a shorter bar. Returns the width of the element.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/ui/text/0023ccc8.c, FUN_L02_0023cda8. */
s32 draw_hud_counter(HudElement *hud) {
    char text[16];
    int x;
    int y;
    unsigned char *fade = hud->fade;
    int on_left;
    f32 opened;
    f32 text_shown;
    int alpha;
    int width;
    int frame;
    int colour;
    int shadow;
    int full_width;
    int left_x;
    int bar_x; /* the end of the bar at the edge of the screen */
    int screen_height;

    if (fade[COUNTER_OPEN] == 0) {
        return hud->w;
    }
    x = hud->x;
    y = hud->y;
    hud_corner_from_anchor(hud, &x, &y);
    on_left = x <= 256; /* the middle of the screen */
    if (on_left) {
        x = l02_hud_counter_left_anchor_x;
    } else {
        x = l02_hud_counter_right_anchor_x;
    }
    screen_height = frame_size[0];
    y = pal_mode != 0 ? screen_height - 42 : screen_height - 50;
    opened = IntToFloat(fade[COUNTER_OPEN]) / IntToFloat(aridia_hud_counter_open_steps);
    if (1.0f < opened) {
        opened = 1.0f;
    } else if (opened < 0.0f) {
        opened = 0.0f;
    }
    text_shown = IntToFloat(fade[COUNTER_TEXT]) / IntToFloat(aridia_hud_counter_text_fade_steps);
    if (1.0f < text_shown) {
        text_shown = 1.0f;
    } else if (text_shown < 0.0f) {
        text_shown = 0.0f;
    }
    sprintf(text, hud_counter_decimal_format, hud->shown);
    alpha = truncate_float_to_s32((f32)truncate_float_to_s32(opened * 128.0f) * 0.7f);
    if (hud->max < 10) {
        full_width = l02_hud_counter_narrow_bar_width;
    } else {
        full_width = l02_hud_counter_wide_bar_width;
    }
    left_x = x;
    bar_x = left_x + 4;
    width = truncate_float_to_s32((f32)full_width * opened);
    if (on_left) {
        frame = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        draw_hud_sprite(frame, left_x - 28, y, 32, 32, alpha);
        frame = GetIconFrame(HUD_ICON_TEXT_FRAME, 0);
        draw_hud_sprite(frame, bar_x, y, width, 32, alpha);
        frame = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        draw_hud_sprite_flipped(frame, bar_x + width, y, 32, 32, alpha);
    } else {
        frame = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        draw_hud_sprite_flipped(frame, bar_x, y, 32, 32, alpha);
        left_x = bar_x - width;
        frame = GetIconFrame(HUD_ICON_TEXT_FRAME, 0);
        draw_hud_sprite(frame, left_x, y, width, 32, alpha);
        frame = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        draw_hud_sprite(frame, left_x - 32, y, 32, 32, alpha);
    }
    if (on_left) {
        hud_frame(hud, hud->anim.frame, x, y, 0, 128);
    } else {
        hud_frame(hud, hud->anim.frame, x - 22, y, 0, 128);
    }
    colour = FastTweenColor(l02_hud_counter_text_fade_start_color, l02_hud_counter_text_fade_end_color, text_shown);
    shadow = FastTweenColor(0, 0x80000000, text_shown);
    if (on_left) {
        font_print_right(x + 67, y + 9, (int)shadow, text, -1);
        font_print_right(x + 66, y + 8, (int)colour, text, -1);
    } else {
        font_print_right(x - 25, y + 9, (int)shadow, text, -1);
        font_print_right(x - 26, y + 8, (int)colour, text, -1);
    }
    return hud->w;
}

/* ---- Sky ---- */

extern int g_current_level_index MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;

/* Draws the sky of this level, then sets the depth and alpha tests for what comes after it. KEPT: it asks for the
   level, though only Aridia has this code; the other way never runs there. */
void l02_draw_level_sky(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_ARIDIA) {
        draw_four_sky_shells_with_animated_particles();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
