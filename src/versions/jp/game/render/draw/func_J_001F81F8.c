#include "versions/jp.h"
extern void draw_text_scaled_jp(u64 color, u8 *str, f32 x, s32 count, s64 tex0, struct Glyph *glyphs, f32 y, f32 scale);
extern void FontPrint_jp(void *, void *, void *, void *, void *, long, unsigned char *);

/* Draws a text in a box, with as many lines as it needs. */
void FontPrintWindow_jp(void *window_data, long color, void *text_data, int count, long tex0, unsigned char *glyphs) {
    FontWindow *window = (FontWindow *)window_data;
    unsigned char *text = (unsigned char *)text_data;
    short line_start[FONT_WINDOW_LINES];
    short line_end[FONT_WINDOW_LINES];
    short line_color[FONT_WINDOW_LINES];
    int max_width, lines, i, line_break, width, color_code;
    int line, y, glyph_width;

    VU1_setScissor(window->left, window->right - 1, window->top, window->bottom - 1);
    font_window_active = 1;
    if ((window->flags ^ FONT_WINDOW_CENTER_X) & FONT_WINDOW_CENTER_X) {
        max_width = window->right - window->x;
    } else {
        int l = window->x;
        int a = window->right - l;
        max_width = l - window->left;
        if (a < max_width)
            max_width = a;
        max_width = max_width * 2;
    }
    lines = 0;
    color_code = 0;
    i = 0;
    if (count != 0 && text[0] != 0) {
        for (;;) {
            line_start[lines] = i;
            line_color[lines] = color_code;
            width = 0;
            line_break = i;
            {
                while (width < max_width) {
                    if (text[i] == ' ' || text[i] < 16)
                        line_break = i;
                    if (*(int *)&font_color_codes_enabled != 0 && (unsigned char)(text[i] - CHAR_COLOR) < CHAR_COLORS)
                        color_code = text[i] - CHAR_COLOR;
                    if (text[i] < 2)
                        break;
                    glyph_width = ((struct Glyph *)glyphs)[text[i]].width;
                    i++;
                    if (glyph_width != 0)
                        width += glyph_width;
                }
            }
            line_end[lines] = line_break;
            if ((short)line_break == line_start[lines])
                line_end[lines] = i;
            i = line_end[lines];
            if (text[i] == ' ' || text[i] < 16)
                line_end[lines] = line_end[lines] - 1;
            lines++;
            if (text[i] == 0) {
                break;
            }
            i++;
            if (i == count || text[i] == 0)
                break;
        }
    }

    {
        FontWindow *win = window;
        int length, width;
        win->text_width = 0;
        y = win->y;
        win->text_height = lines * win->line_height;
        if (win->flags & FONT_WINDOW_CENTER_Y)
            y -= (lines * win->line_height) >> 1;
        for (line = 0; line < lines; line++, y += win->line_height) {
            if (y + win->line_height < win->top)
                continue;
            if (win->bottom < y)
                continue;
            length = line_end[line] - line_start[line] + 1;
            width = measure_text_width(text + line_start[line], length, glyphs);
            if (win->text_width < width)
                win->text_width = width;
            if (win->flags & FONT_WINDOW_MEASURE)
                continue;
            font_palette_colors[0] = color;
            if (win->flags & FONT_WINDOW_SUBPIXEL) {
                float x;
                if (win->flags & FONT_WINDOW_CENTER_X)
                    x = (win->x - (width >> 1)) + win->x_part * (1.0f / 16.0f);
                else
                    x = win->x + win->x_part * (1.0f / 16.0f);
                draw_text_scaled_jp(font_palette_colors[line_color[line]], text + line_start[line], x, length, tex0,
                                    (struct Glyph *)glyphs, y + win->y_part * (1.0f / 16.0f), 1.0f);
            } else if (win->flags & FONT_WINDOW_CENTER_X) {
                FontPrint_jp((void *)(win->x - (width >> 1)), (void *)y, (void *)font_palette_colors[line_color[line]],
                             text + line_start[line], (void *)length, tex0, glyphs);
            } else {
                FontPrint_jp((void *)(int)win->x, (void *)y, (void *)font_palette_colors[line_color[line]],
                             text + line_start[line], (void *)length, tex0, glyphs);
            }
        }
    }
    font_window_active = 0;
    VU1_setScissor(0, SCREEN.width - 1, 0, SCREEN.height - 1);
}
