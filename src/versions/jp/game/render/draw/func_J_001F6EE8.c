#include "versions/jp.h"
/* Draws a text on one line, like FontPrint. A mark that changes the sound of a letter (characters 189 and 190) stands
   at the end of the letter before it. */
void FontPrint_jp(void *x_data, void *y_data, void *color_data, void *text_data, void *count_data, long tex0,
                  unsigned char *glyph_data) {
    s32 x = (s32)x_data;
    s32 y = (s32)y_data;
    u64 color = (long)color_data;
    u8 *text = text_data;
    s32 character_limit = (s32)count_data;
    struct Glyph *glyphs = (struct Glyph *)glyph_data;
    s32 character_count;
    u8 *cursor;
    u8 character;
    s32 grey;
    s32 grey_color;

    if (font_window_active_r == 0) {
        font_palette_colors_r[0] = color;
    }
    character_count = 0;
    if (character_limit == 0 || *text == 0) {
        return;
    }
    cursor = text;
    do {
        if (*cursor >= CHAR_COLOR && *cursor < CHAR_COLOR + CHAR_COLORS) {
            if (font_color_codes_gp != 0) {
                color &= ALPHA_BITS;
                color |= font_palette_colors_r[*cursor - CHAR_COLOR] & RGB_BITS;
            }
        } else {
            character = *cursor;
            if (glyphs[character].width != 0) {
                if (*cursor < ' ') {
                    grey = (s32)((color & 0xFF) + ((color >> 8) & 0xFF) + ((color >> 16) & 0xFF)) / 3;
                    grey_color = (s32)(color & ALPHA_BITS);
                    grey_color += grey << 16;
                    grey_color += grey << 8;
                    grey += grey_color;
                    DrawTexturedQuad_r(x, y + glyphs[*cursor].top, 24, 16, glyphs[*cursor].u, glyphs[*cursor].v, 24, 16,
                                       grey, tex0);
                } else if ((u8)(character - CHAR_VOICED) < 2) {
                    s32 previous = cursor[-1];
                    struct Glyph *mark = (struct Glyph *)(((previous + 128) << 2) + (s32)glyphs);
                    s32 step;
                    s32 next;

                    DrawTexturedQuad_r(x - glyphs[previous].width + mark->width, y + mark->top, 16, 16,
                                       glyphs[*cursor].u, glyphs[*cursor].v, 16, 16, color, tex0);
                    step = mark->width - glyphs[cursor[-1]].width + 4;
                    if (*cursor == CHAR_HALF_VOICED) {
                        s32 next_x = x + 1;

                        next = next_x + step;
                    } else {
                        next = x + step;
                    }
                    x = next;
                    goto next;
                } else if (*cursor > ' ') {
                    DrawTexturedQuad_r(x, y + glyphs[*cursor].top, 16, 16, glyphs[*cursor].u, glyphs[*cursor].v, 16, 16,
                                       color, tex0);
                }
                x += glyphs[*cursor].width;
            }
        }
    next:
        cursor++;
        character_count++;
        if (character_count == character_limit) {
            break;
        }
    } while (*cursor != 0);
}
