#include "versions/jp.h"
extern void FontPrintWindow_jp(void);

/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_menu_text_list(MenuScreen *menu) {
    int size;
    int font_number;
    int focused;
    unsigned char *metrics;
    int count;
    struct MenuTextItem *entry;
    int row_height;
    int texture;
    int i;
    int selected;
    int enabled;
    int color;
    char *text;
    int end;
    int y;

    size = 14;
    font_number = 1;
    metrics = normal_font_metrics;
    focused = current_menu_page->focus == menu;
    if (menu->data.list.flags & LIST_LARGE_FONT) {
        size = 14;
        font_number = 1;
        metrics = normal_font_metrics;
    }
    if (menu->data.list.flags & LIST_SMALL_FONT) {
        size = 14;
        font_number = 1;
        metrics = normal_font_metrics;
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);

    count = 0;
    entry = menu->data.list.items;
    while (entry->text != 0) {
        entry++;
        count++;
    }
    if (menu->data.list.flags & LIST_FIXED_ROWS) {
        row_height = size + 3;
    } else {
        row_height = menu->height / (count + 1);
    }
    y = row_height - size / 2;
    {
        FontWindow box = {4, menu->height - 4, 0, menu->width - 2, 0, y - menu->data.list.scroll, 0, 0, size + 2};

        texture = GetEffectTex(font_number);
        for (i = 0; menu->data.list.items[i].text != 0; i++) {
            selected = 0;
            if (focused && menu->data.list.selected == i) {
                selected = 1;
            }
            enabled = menu->data.list.items[i].action != 0;
            if (menu->data.list.flags & LIST_NO_HIGHLIGHT) {
                color = MENU_TEXT_COLOUR;
            } else if (selected) {
                color = enabled ? MENU_SELECTED_COLOUR : 0x80006060;
            } else {
                color = enabled ? MENU_TEXT_COLOUR : 0x80303030;
            }
            if (!(menu->data.list.flags & LIST_NEVER_SCROLLS) && selected && box.y < 4) {
                menu->data.list.scroll -= 4;
            }
            text = msg_string(menu->data.list.items[i].text);
            box.x = (menu->data.list.flags & (LIST_SKILL_POINTS | LIST_LANGUAGES)) ? 32 : 4;
            if (menu->data.list.flags & LIST_CENTER) {
                box.flags = FONT_WINDOW_CENTER_X;
                box.x = menu->width >> 1;
            }
            if (selected) {
                disable_font_color_codes();
            }
            ((void (*)(void *, long, char *, int, int, void *))FontPrintWindow_jp)(&box, color, text, -1, texture,
                                                                                   metrics);
            if (selected) {
                enable_font_color_codes();
            }
            if (menu->data.list.flags & LIST_SKILL_POINTS) {
                draw_menu_selection_marker(15, box.y + 9, gSkillPoints[i] != 0);
            }
            if (menu->data.list.flags & LIST_LANGUAGES) {
                draw_menu_selection_marker(15, box.y + 9, g_game_language == menu->data.list.items[i].param.value);
            }
            box.y += box.text_height;
            if (menu->data.list.items[i].subtext != 0) {
                text = msg_string(menu->data.list.items[i].subtext);
                box.x = 20;
                ((void (*)(void *, long, char *, int, int, void *))FontPrintWindow_jp)(&box, color, text, -1, texture,
                                                                                       metrics);
                box.y += row_height;
            }
            box.y += 8;
            if (!(menu->data.list.flags & LIST_NEVER_SCROLLS) && selected) {
                end = box.y + box.text_height;
                if (box.bottom < end) {
                    if (menu->data.list.flags & LIST_SCROLLS_AT_ONCE) {
                        menu->data.list.scroll += end - box.bottom;
                    } else {
                        menu->data.list.scroll += 4;
                    }
                }
            }
        }
    }
    DoGifPaging();
    if (menu->data.list.flags & LIST_SCROLLS_AT_ONCE) {
        menu->data.list.flags ^= LIST_SCROLLS_AT_ONCE;
        return 1;
    }
    return 2;
}
