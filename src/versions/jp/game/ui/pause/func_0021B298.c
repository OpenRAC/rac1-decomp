#include "versions/jp.h"
extern void FontPrintWindow_jp(void);
#undef DRAW_LABEL
#define DRAW_LABEL(colour, text)                                                                                 \
    ((void (*)(void *, long, char *, long, long, unsigned char *))FontPrintWindow_jp)(&window, colour, text, -1, \
                                                                                      texture, glyphs)

/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_menu_label(MenuScreen *screen) {
    extern void disable_font_color_codes(void);
    extern void enable_font_color_codes(void);
    char buf[64];
    int id;
    FontWindow window;
    FontWindow first;
    char *text = str_default;
    unsigned char *glyphs = normal_font_metrics;
    int font = 1;
    int font_flags, flags, source, draw_flags, content, variant = 0, y, x, colour, timer, window_flags;
    /* All 64 bits of the TEX0 of the font: with an int the console still has them, a PC does not. */
    long texture;

    if (font_flags & LABEL_LARGE_FONT) {
        font = 1;
        glyphs = normal_font_metrics;
    }
    if (font_flags & LABEL_SMALL_FONT) {
        font = 1;
        glyphs = normal_font_metrics;
    }
    font_flags = screen->data.label.flags;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, 0x2004B);

    flags = screen->data.label.flags;
    if (flags & LABEL_OF_THIS_LEVEL) {
        content = g_current_level_index - 1;
        if ((unsigned int)content >= 18) {
            content = -1;
        }
    } else if (flags & LABEL_OF_SELECTED_LEVEL) {
        content = selected_level_index - 1;
    } else if (flags & LABEL_TEXT) {
        timer = scale_game_frame_count(menu_fade_duration);
        if (screen->data.label.fade_timer < timer) {
            screen->data.label.fade_timer = scale_game_frame_count(menu_fade_duration);
        }
        content = 0;
        screen->data.label.cached_value = 0;
        screen->data.label.value_variant = 0;
    } else if (flags & LABEL_OF_LIST_ENTRY) {
        content = current_menu_page->focus->data.list.selected;
        if (flags & LABEL_BY_VIDEO_MODE) {
            variant = pal_mode != 0;
        }
    } else if (flags & LABEL_OF_GRID_CELL) {
        MenuGridCell *cell;
        u8 *owned;
        content = current_menu_page->focus->data.grid.selected_cell;
        cell = &current_menu_page->focus->data.grid.cells[content];
        if (cell->kind == 0) {
            owned = item_available;
            id = owned[cell->id];
        } else {
            owned = gSpecialItems;
            id = owned[cell->id];
        }
        if (id == 0) {
            content = -1;
            timer = 0;
        }
    } else if (flags & LABEL_HELP) {
        MenuScreen *focus = current_menu_page->focus;
        content = focus->data.list.selected;
        id = focus->data.list.items[content].text;
        screen->data.label.text_id = NO_TEXT;
        find_help_entry(id, 1, &screen->data.label.text_id);
    } else {
        int item = current_menu_page->focus->data.grid.cells[current_menu_page->focus->data.grid.selected_cell].id;
        variant = gold_weapon_purchased[item] != 0;
        content = item;
    }

    if (screen->data.label.fade_timer == -1) {
        screen->data.label.fade_timer = scale_game_frame_count(menu_fade_duration);
        screen->data.label.cached_value = content;
        screen->data.label.value_variant = variant;
    }
    if (content != screen->data.label.cached_value) {
        timer = scale_game_frame_count(menu_fade_duration);
        if (timer < screen->data.label.fade_timer) {
            screen->data.label.fade_timer = scale_game_frame_count(menu_fade_duration);
        }
        timer = screen->data.label.fade_timer;
        timer = timer < 1 ? 0 : timer - 1;
        timer = timer < 1 ? 0 : timer - 1;
        timer = timer < 1 ? 0 : timer - 1;
        screen->data.label.fade_timer = timer;
        if (timer != 0) {
            content = screen->data.label.cached_value;
            variant = screen->data.label.value_variant;
        } else {
            screen->data.label.cached_value = content;
            screen->data.label.value_variant = variant;
            screen->data.label.flags &= ~0x400;
            screen->data.label.scroll_offset = 0;
        }
    } else {
        screen->data.label.fade_timer += 3;
    }

    source = screen->data.label.flags;
    if (source & LABEL_TEXT) {
        if (screen->data.label.text_id == 0) {
            return 1;
        }
        text = msg_string(screen->data.label.text_id);
    } else if (source & LABEL_HELP) {
        if (screen->data.label.text_id == NO_TEXT) {
            return 1;
        }
        text = msg_string(screen->data.label.text_id);
    } else if ((source & LABEL_OF_GRID_CELL) && content == -1) {
        text = str_empty_menu_label;
    } else if (screen->data.label.text_id != 0) {
        unsigned int at = (unsigned int)(content * *(int *)&screen->data.label.text_stride) >> 2 << 2;
        char *table = *(char **)&screen->data.label.text_id;
        text = msg_string(*(int *)(at + (unsigned int)(table + variant * 4)));
    }
    if ((screen->data.label.flags & LABEL_NOT_AN_ITEM) == 0 && item_available[content] == 0) {
        text = str_empty_menu_label;
    }
    if (screen->data.label.flags & LABEL_PLANET) {
        unsigned int at = (unsigned int)(content * *(int *)&screen->data.label.text_stride) >> 2 << 2;
        char *table = *(char **)&screen->data.label.text_id;
        int id = *(int *)(at + (unsigned int)table);
        if (id != TEXT_NEBULA_G34 && id != TEXT_OLTANIS_ORBIT && id != TEXT_VELDIN_ORBIT) {
            sprintf(buf, fmt_two_strings, msg_string(TEXT_PLANET), text);
            text = buf;
        }
    }
    draw_flags = screen->data.label.flags;
    x = 4;
    y = 4;
    if ((draw_flags & (LABEL_CENTER_WHEN_DONE | LABEL_TEXT)) == (LABEL_CENTER_WHEN_DONE | LABEL_TEXT) &&
        screen->data.label.text_id == TEXT_MISSION_COMPLETED) {
        draw_flags |= LABEL_CENTER_X;
        y = 12;
    }
    if ((screen->data.label.flags & LABEL_SKILL_POINT) && gSkillPoints[content] == 0) {
        text = msg_string(TEXT_UNKNOWN_NAME);
        draw_flags |= LABEL_CENTER_X | LABEL_CENTER_Y;
    }
    if (text == 0) {
        text = str_null_text;
    }
    window_flags = FONT_WINDOW_SUBPIXEL;
    if (draw_flags & LABEL_CENTER_X) {
        window_flags = FONT_WINDOW_SUBPIXEL | FONT_WINDOW_CENTER_X;
        x = screen->width / 2;
    }
    if (draw_flags & LABEL_CENTER_Y) {
        window_flags |= FONT_WINDOW_CENTER_Y;
        y = screen->height / 2;
    }

    SetupGifPaging(0);
    texture = GetEffectTex(font);
    libc_memset(&first, 0, 24);
    first.top = menu_label_text_inset;
    first.bottom = *(unsigned short *)&screen->height - menu_label_text_inset;
    first.left = 1;
    first.right = *(unsigned short *)&screen->width - 4;
    first.x = x;
    first.y = y - (screen->data.label.scroll_offset >> 4);
    first.line_height = menu_label_marquee_gap;
    first.flags = window_flags;
    first.y_part = -(*(unsigned short *)&screen->data.label.scroll_offset & 0xF);
    window = first;
    if (screen->data.label.flags & LABEL_FULL_HEIGHT) {
        window.bottom = *(unsigned short *)&screen->height - 1;
    }
    colour = fade_menu_color(screen->data.label.fade_timer, FastTweenColor(panel_clear_color, MENU_TEXT_COLOUR, 0.5f),
                             MENU_TEXT_COLOUR);
    window.flags |= FONT_WINDOW_MEASURE;
    DRAW_LABEL(colour, text);
    window.flags ^= FONT_WINDOW_MEASURE;
    if (!(screen->data.label.flags & LABEL_NEVER_SCROLLS) && !(window.text_height + 4 < window.bottom - window.top)) {
        if (!(screen->data.label.flags & LABEL_SCROLLS)) {
            screen->data.label.flags |= LABEL_SCROLLS;
            screen->data.label.scroll_offset = -(screen->height << 3);
        }
    } else if (screen->data.label.flags & LABEL_SCROLLS) {
        screen->data.label.scroll_offset = 0;
        screen->data.label.flags ^= LABEL_SCROLLS;
    }

    window.y = y - (screen->data.label.scroll_offset >> 4);
    move_to_shadow(&window);
    disable_font_color_codes();
    DRAW_LABEL(MENU_SHADOW_COLOUR, text);
    enable_font_color_codes();
    move_from_shadow(&window);
    if (screen->data.label.flags & LABEL_PLAIN) {
        disable_font_color_codes();
    }
    DRAW_LABEL(colour, text);
    if (screen->data.label.flags & LABEL_PLAIN) {
        enable_font_color_codes();
    }
    if (screen->data.label.flags & LABEL_SCROLLS) {
        window.y = window.y + (window.text_height + menu_label_marquee_gap * 3);
        move_to_shadow(&window);
        disable_font_color_codes();
        DRAW_LABEL(MENU_SHADOW_COLOUR, text);
        enable_font_color_codes();
        move_from_shadow(&window);
        DRAW_LABEL(colour, text);
        if (screen->data.label.flags & LABEL_SCROLLS) {
            int span = (window.text_height + menu_label_marquee_gap * 3) << 4;
            screen->data.label.scroll_offset += (pad_held[0] & PAD_L2) ? 10 : 3;
            screen->data.label.scroll_offset %= span;
        }
    }
    DoGifPaging();
    return 2;
}
