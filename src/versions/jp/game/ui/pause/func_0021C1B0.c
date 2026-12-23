#include "versions/jp.h"
extern void FontPrint_jp(s32, s32, u64, char *, s32, s64, u8 *);
extern int measure_text_width_jp(char *, int, void *);

/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 render_localized_ui_entry_list(MenuScreen *menu) {
    s32 focused;
    u8 *glyphs;
    s32 font_texture_index;
    s32 row_height;
    s32 half_width;
    s32 maximum_text_width;
    s32 selection_index;
    s32 font_height;
    s32 entry_count;
    struct MenuTextItem *entry;
    struct MenuTextItem *scan_entry;
    s32 entry_index;
    s32 selected_entry;
    s32 enabled;
    s32 color;
    char *text;
    char *secondary_text;
    s32 x;
    s32 y;
    s32 text_width;
    s32 flags;
    s32 menu_width;
    struct MenuTextItem *selected_item;
    s32 shadow_y;
    s32 shadow_x;
    font_height = 14;
    font_texture_index = 1;
    glyphs = normal_font_metrics;
    focused = current_menu_page->focus == menu;
    if (menu->data.list.flags & LIST_LARGE_FONT) {
        font_height = 14;
        font_texture_index = 1;
        glyphs = normal_font_metrics;
    }
    if (menu->data.list.flags & LIST_SMALL_FONT) {
        font_height = 14;
        font_texture_index = 1;
        glyphs = normal_font_metrics;
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    entry_count = 0;
    entry = menu->data.list.items;
    while (entry->text != 0) {
        entry++;
        entry_count++;
    }

    if (menu->data.list.flags & LIST_FIXED_ROWS) {
        row_height = font_height + 3;
    } else {
        row_height = menu->height / (entry_count + 1);
    }
    half_width = menu->width >> 1;
    maximum_text_width = 0;
    y = (row_height - (font_height / 2)) - 1;
    if (menu->data.list.flags & LIST_LEFT_IN_MIDDLE) {
        scan_entry = menu->data.list.items;
        if (scan_entry[0].text != 0) {
            entry_index = 0;
            selection_index = 0;
            do {
                text_width = measure_text_width_jp(msg_string(scan_entry[entry_index].text), -1, glyphs);
                entry_index++;
                selection_index++;
                maximum_text_width = (maximum_text_width < text_width) ? (text_width) : (maximum_text_width);
                scan_entry = menu->data.list.items;
            } while (menu->data.list.items[selection_index].text != 0);
        }
    }
    flags = menu->data.list.flags;
    menu_width = menu->width;
    if (flags & LIST_SMALL_IF_WIDE) {
        if (menu_width < (maximum_text_width + 6)) {
            if (!(flags & LIST_SMALL_FONT)) {
                menu->data.list.flags = flags | LIST_SMALL_FONT;
                return 1;
            }
        }
    }
    entry_index = selection_index = 0;
    maximum_text_width = (menu_width < maximum_text_width) ? (menu_width) : (maximum_text_width);
    if (menu->data.list.items[0].text != 0) {
        do {
            selected_entry = 0;
            if (focused) {
                selected_entry = menu->data.list.selected == selection_index;
            }
            selected_item =
                (struct MenuTextItem *)((u32)(entry_index * sizeof(struct MenuTextItem)) + (u32)menu->data.list.items);
            enabled = selected_item->action != 0;
            if (menu->data.list.flags & LIST_NO_HIGHLIGHT) {
                color = MENU_TEXT_COLOUR;
            } else if (selected_entry) {
                if (enabled) {
                    goto fade_timer;
                }
                color = 0x80006060;
            } else if (enabled) {
            fade_timer:
                color = fade_menu_color(selected_item->fade_timer, -1, -1);

            } else {
                color = 0x80303030;
            }
            text = msg_string(menu->data.list.items[entry_index].text);
            if (menu->data.list.items[entry_index].action == LIST_REFUSES) {
                text = msg_string(TEXT_UNKNOWN_NAME);
            }
            x = half_width - (measure_text_width_jp(text, -1, glyphs) >> 1);
            if (menu->data.list.flags & LIST_LEFT) {
                x = 4;
            } else if (menu->data.list.flags & LIST_LEFT_IN_MIDDLE) {
                x = half_width - (maximum_text_width >> 1);
            }
            disable_font_color_codes();
            FontPrint_jp(x + text_shadow_x, y + text_shadow_y, MENU_SHADOW_COLOUR, text, -1,
                         GetEffectTex(font_texture_index), glyphs);
            enable_font_color_codes();
            if (menu->data.list.flags & LIST_PLAIN) {
                disable_font_color_codes();
            }
            FontPrint_jp(x, y, color, text, -1, GetEffectTex(font_texture_index), glyphs);
            y += row_height;
            if (menu->data.list.items[entry_index].subtext != 0) {
                disable_font_color_codes();
                shadow_x = x + text_shadow_x;
                shadow_y = y + text_shadow_y;
                secondary_text = msg_string(menu->data.list.items[entry_index].subtext);
                FontPrint_jp(shadow_x, shadow_y, MENU_SHADOW_COLOUR, secondary_text, -1,
                             GetEffectTex(font_texture_index), glyphs);
                if (!(menu->data.list.flags & LIST_PLAIN)) {
                    enable_font_color_codes();
                }
                FontPrint_jp(x, y, color, msg_string(menu->data.list.items[entry_index].subtext), -1,
                             GetEffectTex(font_texture_index), glyphs);
                y += row_height;
            }
            if (menu->data.list.flags & LIST_PLAIN) {
                enable_font_color_codes();
            }
            entry_index++;
            selection_index++;
        } while (menu->data.list.items[entry_index].text != 0);
    }
    DoGifPaging();
    return 2;
}
