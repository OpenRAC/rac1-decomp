#include "versions/us.h"
/* The US version of MissionMenu_DrawObjectives. It draws the texts with its own function, which gives the height of
   the text back, so there is a box only for the last line.
   Adapted from Lombyte's project (GPL-3.0): src/ui/menus/missions/draw_missions_menu2.c, draw_missions_menu2. */
extern int font_print_wrapped_small(int, int, int, int, int, int, int);

int MissionMenu_DrawObjectives_us(MenuScreen *screen) {
    FontWindow window;
    FontWindow first;
    int done;
    int count;
    int i;
    int y;
    int chosen;
    int colour;
    int lines;
    int height;
    int is_done;
    int middle;
    int *missions;

    y = 24;
    i = 0;
    done = 0;
    SetupGifPaging(0);
    count = collect_mission_ids(MISSION_IDS, &done, (void *)0, 0);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(16));
    FontPrintNormal(4, 4, MENU_TEXT_COLOUR, msg_string(TEXT_MISSIONS), -1);
    if (i < count) {
        missions = MISSION_IDS;
        do {
            middle = y + 10;
            chosen = screen->data.missions.choice[level_map_selection.level] == i;
            colour = chosen ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR;
            if (chosen) {
                disable_font_color_codes();
            }
            height = font_print_wrapped_small(16, y, screen->width - 17, 1000, colour, msg_string(*missions), -1);
            if (chosen) {
                enable_font_color_codes();
            }
            lines = (height >= 17) ? 2 : 1;
            if (lines == 2) {
                middle = y + 16;
            }
            is_done = (done >> i) & 1;
            i++;
            draw_menu_selection_marker(9, middle, is_done);
            missions++;
            y += lines * 16;
        } while (i < count);
    }
    /* The highest bit is set when all of them are done. */
    if (done < 0) {
        libc_memset(&first, 0, sizeof(first));
        first.bottom = *(unsigned short *)&screen->height;
        first.right = *(unsigned short *)&screen->width;
        first.x = screen->height >> 1;
        first.y = y + 8;
        first.line_height = 16;
        first.flags = FONT_WINDOW_CENTER_X;
        window = first;
        font_print_window_small(&window, MENU_SELECTED_COLOUR, msg_string(TEXT_ALL_MISSIONS_COMPLETE), -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
