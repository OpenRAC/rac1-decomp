/*
 * Drawing the vendor: its six screens, each drawn into a texture that then goes onto the body of the vendor. What
 * the vendor does (rows, buying, the shopkeeper) is level code: src/overlays/shared/vendor_menu.c,
 * vendor_screen_init.c and vendor_screen_drawing.c. See docs/game/ui.md.
 *
 * The second half has nothing to do with the vendor: the height of the waves on water, and rectangles that hang on
 * the joints of a moby.
 *
 * vendor.cpp in the original source; text 0x239628-0x23B670. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/data/game_ui_vendor.h"
#include "enums/text_id.h"
#include "structs/moby.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "game/render/framebuf.h"
#include "game/system/update.h"
#include "game/render/vuchain.h"
#include "data/executable.h"
#include "game/ui/hud.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "core/libc/sprintf.h"
#include "game/ui/help.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/gs_packet.h"
#include "structs/world_quad.h"
#include "structs/vendor.h"
#include "structs/item_info.h"
#include "structs/font_window.h"
#include "structs/draw.h"
#include "enums/item_id.h"

extern void truncate_float_to_s32(float);

#define VENDOR_TEXT_COLOUR 0x80F0F0F0L

extern s32 capture_glyph_coordinates[64];
extern s32 capture_glyph_advances[64];
extern s32 game_frame_counter MACRO_ADDR;

#define GLYPH_SIZE 9 /* pixels */
#define GLYPH_COUNT ('Z' - ' ' + 1)

#define TRUNC(x) ((s32 (*)(f32))truncate_float_to_s32)(x)

/* Draws text with the dot letters of the vendor: capitals and ! ' , - . only, and after a "b" the next letter blinks.
   Only what fits on the screen is drawn.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/assembly/textbin/fun_00238310.c, render_capture_scrolling_text. */
void render_capture_scrolling_text(char *text, s32 start_x, s32 start_y, f32 scale) {
    s64 texture;
    s32 cursor_x;
    s32 cursor_y;
    s32 glyph_index;
    s32 blink_next_glyph;
    s32 skip_draw;
    s32 long_blink_period;
    s32 short_blink_period;
    s32 blink_period;
    s32 blink_remainder;
    char *cursor_text;
    s32 packed_coordinates;
    s32 texture_v;
    s32 texture_u;
    s32 glyph_width;
    s32 glyph_height;
    u8 character;

    blink_next_glyph = 0;
    cursor_text = text;
    texture = GetFrameTex(GetIconFrame(HUD_ICON_VENDOR_FONT, 0));
    cursor_x = start_x;
    cursor_y = start_y;

    for (;;) {
        skip_draw = 0;
        if (*(u8 *)cursor_text == 0) {
            return;
        }
        character = (u8)*cursor_text++;
        glyph_index = (s32)character - ' ';

        if (glyph_index == 'b' - ' ') {
            blink_next_glyph = 1;
        }
        /* A new line. BUG: never true, as a letter minus 32 is at most 223. */
        if (glyph_index == 234) {
            cursor_x = start_x;
            cursor_y += GLYPH_SIZE;
        }

        if (glyph_index < GLYPH_COUNT) {
            {
                s32 *glyph_entry;
                glyph_entry = capture_glyph_coordinates + glyph_index;
                if (*glyph_entry != -1 || glyph_index == 0) {
                    if (blink_next_glyph != 0) {
                        skip_draw = 0;
                        blink_next_glyph = 0;
                        long_blink_period = scale_game_frame_count(30);
                        short_blink_period = scale_game_frame_count(10);
                        blink_period = long_blink_period + short_blink_period;
                        blink_remainder = game_frame_counter % blink_period;
                        long_blink_period = scale_game_frame_count(10);
                        if (blink_remainder < long_blink_period) {
                            skip_draw = 1;
                        }
                    }

                    if (glyph_index != 0 && skip_draw == 0) {
                        packed_coordinates = *glyph_entry;
                        texture_v = (u32)packed_coordinates >> 20;
                        texture_u = (packed_coordinates & 0xFFFF) >> 4;

                        if (cursor_x + GLYPH_SIZE > 0) {
                            if (cursor_x < 256) {
                                glyph_width = TRUNC(IntToFloat(GLYPH_SIZE) * scale);
                                glyph_height = TRUNC(IntToFloat(GLYPH_SIZE) * scale);
                                DrawTexturedQuad(cursor_x, cursor_y, glyph_width, glyph_height, texture_u, texture_v,
                                                 GLYPH_SIZE, GLYPH_SIZE, (s64)0x80404040, texture);
                            }
                        }
                    }

                    cursor_x += TRUNC(IntToFloat(capture_glyph_advances[glyph_index]) * scale);
                }
            }
        }
    }
}

extern int scrolling_status_message_ids[];

extern void render_capture_scrolling_text(char *, int, int, float);

/* The top screen of the vendor: moves the status text to the left, and picks a random one when it is gone. KEPT: the
   second pointer to vendor_state; with one, the address is kept over the calls. */
void update_scrolling_status_message(void) {
    VendorState *vendor;
    VendorState *same_vendor;
    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    vendor = &vendor_state;
    if (libc_strlen(vendor->status) - vendor->status_scroll / 20 > 0) {
        vendor->status_scroll += 2;
    } else {
        set_scrolling_status_message(msg_string(scrolling_status_message_ids[random_integer_below(24)]));
    }
    same_vendor = &vendor_state;
    render_capture_scrolling_text(same_vendor->status, -same_vendor->status_scroll, 8, 2.0f);
    draw_framebuffer_rect(0, 0, 4, 64, 512, 128, 0);
    draw_framebuffer_rect(226, 0, 230, 64, 512, 128, 0);
}

extern int capture_moby_pass_enabled MACRO_ADDR;

/* The screen with the shopkeeper. */
void draw_vendor_shopkeeper(void) {
    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    if (capture_moby_pass_enabled == 1) {
        DrawMobyList(vendor_state.shopkeeper, 1);
    }
}

extern char thousands_grouped_integer_format[];
extern char plain_integer_format[];
/* Writes a number as text, with the separator of thousands from 1000 up. */
void format_with_thousands(void *text, int value) {
    if (value >= 1000) {
        sprintf(text, thousands_grouped_integer_format, value / 1000, value % 1000);
    } else {
        sprintf(text, plain_integer_format, value);
    }
}


extern ItemInfo item_info_table[];
extern VendorItemPrice vendor_item_prices[];

extern void draw_framebuffer_rect_u(int, int, int, int, int, int, unsigned int) __asm__("func_001FBAB8");

/* The row of icons of everything for sale. Up to seven stand still and the frame moves; with more the row moves under
   the frame in the middle. */
void render_vendor_item_icon_strip_pass(void) {
    int frame_x;
    int row_offset;
    int first_row;
    int x;
    int i;
    int row;
    int item_x;
    int frame;
    int frame2;
    u16 icon;
    u16 icon2;
    int *is_ammo;
    int color;

    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    if (vendor_state.row_count < 8) {
        item_x = 12;
        row = 0;
        frame_x = vendor_state.selected * VENDOR_ITEM_WIDTH;
        color = ((absolute_int(((vendor_state.timer * 4) & 0x3F) - 32) + 64) * 0x10202) | 0x80000000;
        draw_framebuffer_rect(frame_x + 8, 2, frame_x + 64, 58, 512, 128, color);
        draw_framebuffer_rect_u(frame_x + 10, 4, frame_x + 62, 56, 512, 128, 0x80000000);
        if (vendor_state.row_count > 0) {
            do {
                is_ammo = &vendor_state.rows[row].is_ammo;
                icon2 = item_info_table[is_ammo[-1]].icon;
                if (is_ammo[0] == 1) {
                    frame2 = GetIconFrame(icon2, 2);
                } else {
                    frame2 = GetIconFrame(icon2, 0);
                }
                draw_hud_sprite(frame2, item_x, 6, 48, 48, 128);
                item_x += VENDOR_ITEM_WIDTH;
                row += 1;
            } while (row < vendor_state.row_count);
        }
    } else {
        if (vendor_state.row_scroll < 0) {
            vendor_state.row_scroll = (s32)(vendor_state.row_scroll + 4);
        } else if (vendor_state.row_scroll > 0) {
            vendor_state.row_scroll = (s32)(vendor_state.row_scroll - 4);
        } else {
            draw_framebuffer_rect(176, 2, 232, 58, 512, 128,
                                  ((absolute_int(((vendor_state.timer * 4) & 0x3F) - 32) + 64) * 0x10202) -
                                      (s32)0x80000000);
            draw_framebuffer_rect_u(178, 4, 230, 56, 512, 128, 0x80000000);
        }
        x = vendor_state.row_scroll - 100;
        i = -2;
        do {
            first_row = vendor_state.selected - 3;
            row_offset = ((s32)((vendor_state.row_count * 2) + i + first_row) % (s32)vendor_state.row_count) * 20;
            /* KEPT: the same row as rows[...], with the offset worked out once. */
            icon = item_info_table[*(int *)(void *)(row_offset + (u8 *)vendor_state.rows)].icon;
            if (*(int *)(void *)(row_offset + (u8 *)&vendor_state.rows[0].is_ammo) == 1) {
                frame = GetIconFrame(icon, 2);
            } else {
                frame = GetIconFrame(icon, 0);
            }
            i += 1;
            draw_hud_sprite(frame, x, 6, 48, 48, 0x80808080);
            x += VENDOR_ITEM_WIDTH;
        } while (i < 9);
    }
}


extern void format_with_thousands(void *, int);

extern unsigned char item_available_b[] __asm__("D_0013D5C8") NOT_SDA;

#define OLD_PRICE_COLOUR 0x80808080L

/* A blue-green line through the price that is not the one to pay: seven bars over each other, each shorter and
   stronger. */
#define strike_out_price(width)                                              \
    append_screen_rect_packet(117 - (width), 109, 123, 112, 0x20959544L, 0); \
    append_screen_rect_packet(118 - (width), 109, 122, 112, 0x30959544L, 0); \
    append_screen_rect_packet(119 - (width), 109, 121, 112, 0x40959544L, 0); \
    append_screen_rect_packet(120 - (width), 109, 120, 112, 0x50959544L, 0); \
    append_screen_rect_packet(121 - (width), 109, 119, 112, 0x60959544L, 0); \
    append_screen_rect_packet(122 - (width), 109, 118, 112, 0x70959544L, 0); \
    append_screen_rect_packet(123 - (width), 109, 117, 112, 0x80959544L, 0)

/* The screen with the item: its model, its name and its price. A second price (the PDA is more expensive, and the
   Persuader gives a discount) is drawn above the first, which is struck out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_002389e0.c, fun_002389e0. */
void render_vendor_item_details_pass(void) {
    char text[256];
    int width;

    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    DrawMobyList(&vendor_state.models[VENDOR_MODEL_ITEM], 1);
    DrawMobyList(&vendor_state.models[VENDOR_MODEL_PRICE_BOLT], 1);
    if (vendor_state.rows[vendor_state.selected].is_ammo == 1) {
        FontPrintSmall(6, 8, VENDOR_TEXT_COLOUR,
                       msg_string(item_info_table[vendor_state.rows[vendor_state.selected].item].name_id), -1);
        FontPrintSmall(24, 24, VENDOR_TEXT_COLOUR, msg_string(TEXT_AMMO), -1);
        format_with_thousands(text, vendor_item_prices[vendor_state.rows[vendor_state.selected].item].ammo_price);
        font_print_right_small(118, 101, VENDOR_TEXT_COLOUR, text, -1);
        if (vendor_state.is_portable != 0) {
            width = measure_text_width_regular((unsigned char *)text, -1);
            strike_out_price(width);
            format_with_thousands(text,
                                  vendor_state.is_portable
                                      ? vendor_item_prices[vendor_state.rows[vendor_state.selected].item].ammo_price_alt
                                      : vendor_item_prices[vendor_state.rows[vendor_state.selected].item].ammo_price);
            font_print_right_small(118, 85, VENDOR_TEXT_COLOUR, text, -1);
        }
    } else {
        FontPrintSmall(6, 8, VENDOR_TEXT_COLOUR,
                       msg_string(item_info_table[vendor_state.rows[vendor_state.selected].item].name_id), -1);
        format_with_thousands(text, vendor_item_prices[vendor_state.rows[vendor_state.selected].item].price);
        font_print_right_small(118, 101, item_available_b[ITEM_PERSUADER] ? OLD_PRICE_COLOUR : VENDOR_TEXT_COLOUR, text,
                               -1);
        if (item_available_b[ITEM_PERSUADER] != 0) {
            width = measure_text_width_regular((unsigned char *)text, -1);
            strike_out_price(width);
            format_with_thousands(text,
                                  item_available_b[ITEM_PERSUADER]
                                      ? vendor_item_prices[vendor_state.rows[vendor_state.selected].item].discount_price
                                      : vendor_item_prices[vendor_state.rows[vendor_state.selected].item].price);
            font_print_right_small(118, 85, VENDOR_TEXT_COLOUR, text, -1);
        }
    }
}

extern int weapon_ammo_counts[];
extern int gBolts MACRO_ADDR;
extern unsigned char gHavePersuader[];
extern void libc_memset(void *, int, int);

/* The screen of the buy button, WIDTH x HEIGHT: what Cross does now. */
void render_vendor_buy_label_pass(char *unused, int width, int height) {
    FontWindow window;
    VendorState *vendor;
    int selected;
    int text_id;
    int price;
    int row_size = sizeof(VendorItemPrice); /* KEPT: the size in a variable keeps the order of the multiply */

    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    ((void *(*)(void *, int, int))libc_memset)(&window, 0, sizeof(window));
    window.bottom = height;
    window.right = width;
    window.x = width >> 1;
    window.y = (height >> 1) - 7;
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X;
    if (vendor_state.buy_step != VENDOR_BUY_NONE) {
        if (vendor_state.rows[vendor_state.selected].is_ammo == 1 &&
            weapon_ammo_counts[vendor_state.rows[vendor_state.selected].item] >=
                ((VendorItemPrice *)((char *)vendor_item_prices +
                                     vendor_state.rows[vendor_state.selected].item * row_size))
                    ->max_ammo) {
            text_id = TEXT_BACK;
        } else {
            vendor = &vendor_state;
            if (vendor->rows[vendor->selected].is_ammo == 1) {
                if (vendor->is_portable) {
                    price = vendor_item_prices[vendor->rows[vendor->selected].item].ammo_price_alt;
                } else {
                    price = vendor_item_prices[vendor->rows[vendor->selected].item].ammo_price;
                }
                text_id = TEXT_BACK;
                if (gBolts >= price)
                    text_id = TEXT_BUY;
            } else {
                int cost;
                if (gHavePersuader[0] != 0) {
                    cost = vendor_item_prices[vendor->rows[vendor->selected].item].discount_price;
                } else {
                    cost = vendor_item_prices[vendor->rows[vendor->selected].item].price;
                }
                text_id = gBolts < cost ? TEXT_BACK : 0;
            }
        }
    } else {
        text_id = TEXT_BUY;
    }
    if (text_id != 0) {
        window.flags |= FONT_WINDOW_MEASURE;
        font_print_window_small(&window, VENDOR_TEXT_COLOUR, msg_string(text_id), -1);
        window.flags ^= FONT_WINDOW_MEASURE;
        window.y = (height - window.text_height) >> 1;
        font_print_window_small(&window, VENDOR_TEXT_COLOUR, msg_string(text_id), -1);
    }
}

extern int weapon_ammo_counts[];
extern int gBolts MACRO_ADDR;


/* The screen of the exit button: what Triangle does now. During a purchase it is only there for ammo that the player
   can pay for and has room for. KEPT: the two tests for ammo; one test in their place changes the code. */
void draw_vendor_exit_label(void) {
    VendorState *vendor;
    int selected;
    int price;

    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    vendor = &vendor_state;
    if (vendor->buy_step != VENDOR_BUY_NONE) {
        selected = vendor->selected;
        if (vendor->rows[selected].is_ammo == 1 && weapon_ammo_counts[vendor->rows[selected].item] >=
                                                       vendor_item_prices[vendor->rows[selected].item].max_ammo) {
            return;
        }
        if (vendor->rows[selected].is_ammo == 1) {
            if (vendor->is_portable) {
                price = vendor_item_prices[vendor->rows[selected].item].ammo_price_alt;
            } else {
                price = vendor_item_prices[vendor->rows[selected].item].ammo_price;
            }
            if (gBolts >= price) {
                FontPrintCenterSmall(40, 20, VENDOR_TEXT_COLOUR, msg_string(TEXT_EXIT), -1);
            }
        }
    } else {
        FontPrintCenterSmall(40, 20, VENDOR_TEXT_COLOUR, msg_string(TEXT_EXIT), -1);
    }
}

/* Padding: the next function starts at a multiple of 8. */
__asm__(".section .text\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_0023A5D8);

extern s32 vendor_flash_timers[];
extern s32 vendor_scroll_timers[];
extern void VU1_addGSregister_r(s32, u64) __asm__("func_00234C98");

/* Makes a screen look like an old monitor: noise that flashes now and then, and a bright band that moves down.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/render_vendor_capture_texture_overlays_pass.c, render_vendor_capture_texture_overlays_pass. */
void render_vendor_capture_texture_overlays_pass(s32 pass_index, f32 capture_width, f32 capture_height) {
    s32 flash_timer;
    s32 scroll_opacity;
    s32 flash_opacity;
    f32 random_u;
    f32 random_v;
    f32 zero_offset;
    f32 scroll_offset;
    f32 overlay_height;
    s32 overlay_width;

    VU1_addGSregister_r(GS_REG_TEST, GS_DEPTH_ALWAYS | GS_FAIL_DEPTH | GS_TEST_ALPHA_ALWAYS);
    if (vendor_flash_timers[pass_index] != 0 || pass_index == VENDOR_SCREEN_STATUS) {
        if (vendor_flash_timers[pass_index] != 0) {
            vendor_flash_timers[pass_index] += 2;
        }
        flash_timer = vendor_flash_timers[pass_index];
        if (pass_index == VENDOR_SCREEN_STATUS) {
            /* The top screen always flickers a little. */
            if (flash_timer < 24) {
                flash_timer = 24;
            }
        }
        random_u = random_integer_below(200);
        random_v = random_integer_below(200);
        zero_offset = 0.0f;
        flash_opacity = 128 - absolute_int(flash_timer - 128);
        VU1_addGSregister_r(GS_REG_CLAMP, GS_CLAMP_REPEAT);
        flash_opacity *= 2;
        if (flash_opacity > 128)
            flash_opacity = 128;
        VU1_addGSregister_r(GS_REG_ALPHA, ((u64)flash_opacity << 32) | GS_BLEND_ADD_FIXED);
        append_subpixel_textured_screen_quad(
            0.0f, 0.0f, capture_width, capture_height, random_u + zero_offset, random_v + zero_offset,
            capture_width + random_u, capture_height + random_v, 0x808080, GetEffectTex(EFFECT_TEXTURE_VENDOR_NOISE));
        if (vendor_flash_timers[pass_index] >= 256) {
            vendor_flash_timers[pass_index] = 0;
        }
    }
    if (vendor_flash_timers[pass_index] == 0 && random_integer_below(700) == 0) {
        vendor_flash_timers[pass_index] = 2;
    }
    VU1_addGSregister_r(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister_r(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    if (pass_index > VENDOR_SCREEN_STATUS) {
        if (vendor_scroll_timers[pass_index] != 0) {
            vendor_scroll_timers[pass_index] += 2;
            overlay_width = capture_width;
            scroll_opacity = 256 - absolute_int(vendor_scroll_timers[pass_index] - 256);
            if (scroll_opacity > 80) {
                scroll_opacity = 80;
            }
            scroll_offset = -(IntToFloat(512 - vendor_scroll_timers[pass_index]) * 0.03125f);
            overlay_height = capture_height + 16.0f;
            append_subpixel_textured_screen_quad(
                0.0f, scroll_offset, capture_width, overlay_height, 0, 0, overlay_width, (s32)(overlay_height * 1.5f),
                (scroll_opacity << 24) | 0x505050, GetEffectTex(EFFECT_TEXTURE_VENDOR_BAND));
            if (vendor_scroll_timers[pass_index] >= 512) {
                vendor_scroll_timers[pass_index] = 0;
            }
        } else if (random_integer_below(360) == 0) {
            vendor_scroll_timers[pass_index] = 2;
        }
    }
    if (pass_index == VENDOR_SCREEN_PANEL) {
        /* The purchase panel, which the level program draws, has glass in front of it as well. */
        append_subpixel_textured_screen_quad(0.0f, 0.0f, capture_width, capture_height, 0, 0, 64, 64, 0x80808080,
                                             GetEffectTex(EFFECT_TEXTURE_VENDOR_GLASS));
    }
}

/* Sends what is drawn next to a texture of (1 << width_log2) x (1 << height_log2) pixels, at the end of GS memory. */
void configure_capture_target(int width_log2, int height_log2, float tan_half_fov) {
    int size_log2 = width_log2 + height_log2;

    if (size_log2 > 16) {
        size_log2 = 16;
    }
    setup_render_target(width_log2, height_log2, ((TEXTURE_MEMORY - 0x1000 - (4 << size_log2)) >> 13) << 13);
    configure_graphics_projection(1 << width_log2, 1 << height_log2, tan_half_fov, 0.0f, 524288.0f, 255.0f, 0.0f);
    VU1_addGSregister(GS_REG_TEST, GS_DEPTH_ALWAYS);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
}

/* Padding: the next function starts at a multiple of 8. */
__asm__(".section .text\n\tnop\n");

/* Goes back to drawing on the screen. */
void end_capture_target(void) {
    PutDrawBufferLarge();
    InitViewContext();
    UpdateViewContext();
}

extern float vendor_screen_insets[][4];
extern int vendor_screens_grow MACRO_ADDR;
extern int vendor_screens_shrink SDATA(vendor_screens_shrink);
extern int vendor_screens_shrink_step SDATA(vendor_screens_shrink_step);
extern int vendor_screens_grow_step SDATA(vendor_screens_grow_step);
extern int pal_mode MACRO_ADDR;
extern long capture_texture_tex0 MACRO_ADDR;

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");
extern void update_scrolling_status_message_r(char *) __asm__("func_00239838");
extern void render_vendor_item_details_pass_r(char *) __asm__("func_00239CF8");
extern void draw_vendor_shopkeeper_r(char *) __asm__("func_00239948");
extern void render_vendor_buy_label_pass(char *, int, int);
extern void draw_vendor_exit_label_r(char *) __asm__("func_0023A478");
extern void render_vendor_item_icon_strip_pass_r(char *) __asm__("func_00239A00");

/* Draws the six screens of the vendor. Each goes to a texture first, and from there onto the place that three joints
   of the vendor give. Two switches make the screens grow or shrink in eight steps; nothing was found that sets them. */
void draw_vendor_screens(char *vendor) {
    float len;
    float shown;
    float hidden;
    int screen;
    long tex0;

    for (screen = 0; screen < VENDOR_SCREENS; screen++) {
        VecQuad side[1];
        VecQuad down[1];
        VecQuad corner[1];
        VecQuad joint_places[3];
        int joints[3] = {screen * 4, screen * 4 + 1, screen * 4 + 2};
        VecQuad offset[1]; /* also: the corner opposite CORNER */
        WorldQuad quad; /* only the corners are used */
        Vec4 first_corner, last_corner;
        float texture_width, texture_height, texture_x, texture_y;
        float width, height, left, top;
        get_moby_joint_places(vendor, 3, joints, (char *)joint_places);
        qcopy(corner, joint_places);
        FastVecSub(side, &joint_places[1], joint_places);
        FastVecSub(down, &joint_places[2], joint_places);
        len = FastVecLength(side);
        fast_vec_normalize(offset, side, vendor_screen_insets[screen][0]);
        FastVecAdd(corner, corner, offset);
        fast_vec_normalize(side, side, len - 2.0f * vendor_screen_insets[screen][2]);
        len = FastVecLength(down);
        fast_vec_normalize(offset, down, vendor_screen_insets[screen][1]);
        FastVecAdd(corner, corner, offset);
        fast_vec_normalize(down, down, len - 2.0f * vendor_screen_insets[screen][3]);
        FastVecAdd(offset, corner, side);
        FastVecAdd(offset, offset, down);
        project_graphics_bounds_float(*(Vec4 *)corner, *(Vec4 *)offset, &texture_width, &texture_height, &texture_x,
                                      &texture_y);
        if (vendor_screens_grow != 0 || vendor_screens_shrink != 0) {
            shown = 1.0f;
            if (vendor_screens_shrink != 0) {
                shown = IntToFloat(8 - vendor_screens_shrink_step) * 0.125f;
            }
            if (vendor_screens_grow != 0) {
                shown = IntToFloat(vendor_screens_grow_step) * 0.125f;
            }
            len = FastVecLength(side);
            hidden = 1.0f - shown;
            fast_vec_normalize(offset, side, len * hidden * 0.5f);
            fast_vec_normalize(side, side, len * shown);
            FastVecAdd(corner, corner, offset);
            len = FastVecLength(down);
            fast_vec_normalize(offset, down, len * hidden * 0.5f);
            fast_vec_normalize(down, down, len * shown);
            FastVecAdd(corner, corner, offset);
        }
        qcopy(quad.corner[0], corner);
        FastVecAdd(quad.corner[1], corner, side);
        FastVecAdd(quad.corner[2], corner, down);
        FastVecAdd(quad.corner[3], quad.corner[2], side);
        first_corner = *(Vec4 *)quad.corner[0];
        last_corner = *(Vec4 *)quad.corner[3];
        project_graphics_bounds_float(first_corner, last_corner, &width, &height, &left, &top);
        configure_capture_target(9, 7, 1.0f);
        draw_centered_capture_background(512, 512);
        VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(128));
        switch (screen) {
            case VENDOR_SCREEN_STATUS:
                update_scrolling_status_message_r(vendor);
                break;
            case VENDOR_SCREEN_ITEM:
                render_vendor_item_details_pass_r(vendor);
                break;
            case VENDOR_SCREEN_SHOPKEEPER:
                draw_vendor_shopkeeper_r(vendor);
                break;
            case VENDOR_SCREEN_BUY:
                render_vendor_buy_label_pass(vendor, (int)width, (int)height);
                break;
            case VENDOR_SCREEN_EXIT:
                draw_vendor_exit_label_r(vendor);
                break;
            case VENDOR_SCREEN_ROW:
                render_vendor_item_icon_strip_pass_r(vendor);
                break;
        }
        render_vendor_capture_texture_overlays_pass(screen, width, height);
        end_capture_target();
        draw_centered_capture_background(512, 512);
        VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(128));
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        VU1_texFlush();
        tex0 = capture_texture_tex0;
        if (pal_mode != 0) {
            append_subpixel_textured_screen_quad(left, top, width, height, 0, 0, (int)(texture_width - 1.0f),
                                                 truncate_float_to_s32_r(texture_height * 0.92857146f - 1.0f),
                                                 0x80808080, tex0);
        } else {
            append_subpixel_textured_screen_quad(left, top, width, height, 0, 0, (int)(texture_width - 1.0f),
                                                 (int)(texture_height - 1.0f), 0x80808080, tex0);
        }
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    }
}

LINKER_REMNANT("asm/remnants/text", func_0023B008);

/* The box around a piece of water, in 1/1024 of a unit. */
typedef struct {
    int x;
    int y;
    int z;
    unsigned short width;
    unsigned short length;
} ZoneBox;

typedef struct {
    f32 samples[16][16];
    u8 pad_400[128];
    f32 bottom_edge[16];
    f32 right_edge[16];
    u8 pad_500[140];
    f32 corner;
    u8 pad_590[48];
} SurfaceHeightLayer; /* the heights at the corners of 16x16 cells */
typedef struct {
    f32 x;
    f32 y;
    f32 z;
    u8 pad_C[18];
    u16 used_parts; /* 0x1E: one bit for each 4x4 cells that have water */
    u8 pad_20[48];
    SurfaceHeightLayer layers[3];
} SurfaceHeightTile;
typedef struct {
    u8 pad_0[8];
    f32 origin_x;
    f32 origin_y;
    f32 cell_width;
    f32 cell_height;
} SurfaceHeightGrid;
extern ZoneBox *water_height_boxes MACRO_ADDR;
extern SurfaceHeightTile *surface_height_tiles MACRO_ADDR;
extern int water_box_count MACRO_ADDR;
extern SurfaceHeightGrid surface_height_grid;
extern int truncate_float_to_s32_i(float) __asm__("func_001FA898");

/* Which piece of water is this point in? Looks at the box around each, and then at the parts of it that have water. -1
   none. */
int find_water_at_point(float x, float y, float z) {
    int ix = truncate_float_to_s32_i(x * 1024.0f);
    int iy = truncate_float_to_s32_i(y * 1024.0f);
    int iz = truncate_float_to_s32_i(z * 1024.0f);
    ZoneBox *box = water_height_boxes;
    int i;

    for (i = 0; i < water_box_count; i++, box++) {
        SurfaceHeightTile *tile;
        int column;
        int row;
        int bit;

        if (ix < box->x || iy < box->y || iz < box->z) {
            continue;
        }
        if (ix >= box->x + box->width || iy >= box->y + box->length || iz >= box->z + 2048) {
            continue;
        }
        tile = &surface_height_tiles[i];
        column =
            truncate_float_to_s32_i((x - (tile->x + surface_height_grid.origin_x)) / surface_height_grid.cell_width);
        row = truncate_float_to_s32_i((y - (tile->y + surface_height_grid.origin_y)) / surface_height_grid.cell_height);
        bit = 1 << (((column >> 2) & 3) | (row & 12));
        if (tile->used_parts & bit) {
            return i;
        }
    }
    return -1;
}

/* Padding: the next function starts at a multiple of 16. */
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_0023B1E8);

extern s32 surface_height_layer SDATA(surface_height_layer);

extern void fast_vec_normalize_r(f32 *, f32 *, f32) __asm__("func_001F9DC0");

/* Gives the height of the waves at a point, and the direction that is up there. Both outputs may be 0. Returns 0 when
   the point is not over water.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_00239f58.c, sample_surface_height_map. */
s32 get_water_height(f32 *height, f32 *normal, f32 x, f32 y, f32 z) {
    f32 x_tangent[4] __attribute__((aligned(16)));
    f32 y_tangent[4] __attribute__((aligned(16)));
    SurfaceHeightTile *tile;
    s32 tile_index;
    s32 column;
    s32 row;
    f32 fraction_x;
    f32 fraction_y;
    f32 h00;
    f32 h10;
    f32 h01;
    f32 h11;
    f32 first_row_height;
    f32 weight_x;
    f32 weight_y;

    tile_index = find_water_at_point(x, y, z);
    if (tile_index < 0) {
        return 0;
    }
    tile = &surface_height_tiles[tile_index];
    fraction_x = tile->x;
    fraction_y = tile->y;
    fraction_x += surface_height_grid.origin_x;
    fraction_y += surface_height_grid.origin_y;
    fraction_x = x - fraction_x;
    fraction_y = y - fraction_y;
    column = truncate_float_to_s32_i(fraction_x / surface_height_grid.cell_width);
    row = truncate_float_to_s32_i(*&fraction_y / surface_height_grid.cell_height);
    fraction_x -= IntToFloat(column) * surface_height_grid.cell_width;
    weight_x = fraction_x / surface_height_grid.cell_width;
    fraction_y -= IntToFloat(row) * surface_height_grid.cell_height;
    weight_y = fraction_y / surface_height_grid.cell_height;
    h00 = tile->layers[surface_height_layer].samples[row][column];
    if (column == 15) {
        h10 = tile->layers[surface_height_layer].right_edge[row];
    } else {
        h10 = tile->layers[surface_height_layer].samples[row][column + 1];
    }
    if (row == 15) {
        h01 = tile->layers[surface_height_layer].bottom_edge[column];
    } else {
        h01 = tile->layers[surface_height_layer].samples[row + 1][column];
    }
    if (column == 15) {
        if (row == 15) {
            h11 = tile->layers[surface_height_layer].corner;
        } else {
            h11 = tile->layers[surface_height_layer].right_edge[row + 1];
        }
    } else if (row == 15) {
        h11 = tile->layers[surface_height_layer].bottom_edge[column + 1];
    } else {
        h11 = tile->layers[surface_height_layer].samples[row + 1][column + 1];
    }
    if (height != 0) {
        first_row_height = h00 + (h10 - h00) * weight_x;
        *height = first_row_height + ((h01 + (h11 - h01) * weight_x) - first_row_height) * weight_y + tile->z;
    }
    if (normal != 0) {
        x_tangent[0] = surface_height_grid.cell_width;
        x_tangent[1] = 0.0f;
        x_tangent[2] = h10 - h00;
        x_tangent[3] = 1.0f;
        y_tangent[0] = 0.0f;
        y_tangent[1] = surface_height_grid.cell_height;
        y_tangent[2] = h01 - h00;
        y_tangent[3] = 1.0f;
        FastVecCross(normal, x_tangent, y_tangent);
        fast_vec_normalize_r(normal, normal, 1.0f);
    }
    return 1;
}
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_0023B510);

extern void update_instance_attachment_points_and_lengths(Moby *moby);

/* Stops a moby on the last frame of its animation, and then updates its rectangle. */
void settle_attachment_weight_and_update(Moby *moby) {
    if (moby->anim_flags & 2) {
        float speed = moby->anim_speed;
        float start = 0.0f;
        float time = 1.0f;
        if (start < speed) {
            time = start;
        }
        moby->anim_time = time;
        moby->anim_speed = start;
    }
    update_instance_attachment_points_and_lengths(moby);
}

/* Four joint numbers. KEPT: as bytes, so the copy is the unaligned one of the game. */

extern JointIds attachment_point_indices NOT_SDA;

/* A flat rectangle with its corners on four joints of a moby. */
typedef struct {
    Vec4 corner; /* 0x00 */
    Vec4 corner_x; /* 0x10 */
    Vec4 corner_y; /* 0x20 */
    Vec4 corner_xy; /* 0x30 */
    f32 width; /* 0x40 */
    f32 height; /* 0x44 */
} AttachedRectVars;

/* Works out where the rectangle of a moby is now, and how big. */
void update_instance_attachment_points_and_lengths(Moby *moby) {
    float side_x[4];
    float side_y[4];
    JointIds joints;
    AttachedRectVars *vars = (AttachedRectVars *)moby->pvars;

    joints = attachment_point_indices;
    get_moby_joint_places(moby, 4, &joints, vars);
    FastVecSub(side_x, &vars->corner_x, vars);
    FastVecSub(side_y, &vars->corner_y, vars);
    vars->width = FastVecLength(side_x);
    vars->height = FastVecLength(side_y);
}
