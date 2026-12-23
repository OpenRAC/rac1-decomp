#include "versions/jp.h"
/* Draws a text on one line, in any size and at any part of a pixel. A mark that changes the sound of a letter
   (characters 189 and 190) stands at the end of the letter before it. */
void draw_text_scaled_jp(u64 color, u8 *str, f32 x, s32 count, s64 tex0, struct Glyph *glyphs, f32 y, f32 scale) {
    u8 *cursor;
    s32 i;
    f32 size;
    f32 top;
    s32 grey;
    s32 grey_color;

    if (font_window_active == 0) {
        font_palette_colors[0] = color;
    }
    size = scale * 16.0f;
    i = 0;
    if (count == 0 || *str == 0) {
        return;
    }
    cursor = str;
    do {
        if (*cursor >= CHAR_COLOR && *cursor < CHAR_COLOR + CHAR_COLORS) {
            if ((*(s32 *)&font_color_codes_enabled) != 0) {
                color &= ALPHA_BITS;
                color |= font_palette_colors[*cursor - CHAR_COLOR] & RGB_BITS;
            }
        } else {
            u8 character;

            top = IntToFloat(glyphs[*cursor].top) * scale;
            character = *cursor;
            if (glyphs[character].width != 0) {
                if (*cursor < ' ') {
                    grey = (s32)((color & 0xFF) + ((color >> 8) & 0xFF) + ((color >> 16) & 0xFF)) / 3;
                    grey_color = (s32)(color & ALPHA_BITS);
                    grey_color += grey << 16;
                    grey_color += grey << 8;
                    grey += grey_color;
                    emit_textured_rectangle_r(x, y + top, scale * 24.0f, scale * 16.0f, glyphs[*cursor].u,
                                              glyphs[*cursor].v, 24, 16, grey, tex0);
                } else if ((u8)(character - CHAR_VOICED) < 2) {
                    s32 previous = cursor[-1];
                    struct Glyph *mark = (struct Glyph *)(((previous + 128) << 2) + (s32)glyphs);
                    s32 step;
                    f32 next;

                    emit_textured_rectangle_r(x + (mark->width - glyphs[previous].width) * scale, y + mark->top * scale,
                                              size, size, glyphs[*cursor].u, glyphs[*cursor].v, 16, 16, color, tex0);
                    step = mark->width - glyphs[cursor[-1]].width + 4;
                    if (*cursor == CHAR_HALF_VOICED) {
                        next = x + (step + 1) * scale;
                    } else {
                        next = x + step * scale;
                    }
                    x = next;
                    goto next;
                } else if (*cursor > ' ') {
                    emit_textured_rectangle_r(x, y + top, size, size, glyphs[*cursor].u, glyphs[*cursor].v, 16, 16,
                                              color, tex0);
                }
                x += IntToFloat(glyphs[*cursor].width) * scale;
            }
        }
    next:
        i++;
        if (i == count) {
            break;
        }
        cursor++;
    } while (*cursor != 0);
}
