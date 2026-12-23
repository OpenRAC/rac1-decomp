#include "versions/us.h"
/* Only in the US version. The other versions use FontPrintWindow for this.
   Adapted from Lombyte's project (GPL-3.0): src/ui/text/font/font_print_wrapped.c, font_print_wrapped. */
extern s32 font_color_codes_u SDATA(D_0015F59C);

/* Draws a text in a box, in lines of 16 with no more than width in each. It goes to the next line in front of a word
   that does not fit. Returns the height of the text. */
int font_print_wrapped(int x, int y, int width, int height, unsigned long color, unsigned char *text, int count,
                       long tex0, struct Glyph *glyphs) {
    int i;
    int j;
    int cx;
    int cy;
    unsigned char *cursor;
    unsigned int character;
    float start;
    float word_width;
    struct Glyph *accent;

    cx = x;
    cy = y;
    i = 0;
    font_palette_colors[0] = color;
    while (i != count && text[i] != 0 && y + height >= cy + 16) {
        j = i;
        word_width = 0.0f;
        cursor = &text[i];
        start = cx;
        while (j != count && text[j] != ' ' && text[j] >= 16) {
            word_width += glyphs[text[j]].width;
            j++;
        }
        if ((float)(x + width) < start + word_width) {
            if (*cursor != ' ' && *cursor >= 16) {
                i--;
            }
            cx = x;
            cy += 16;
        } else if ((unsigned char)(*cursor - CHAR_COLOR) < CHAR_COLORS) {
            if (font_color_codes_u != 0) {
                color &= ALPHA_BITS;
                color |= font_palette_colors[*cursor - CHAR_COLOR] & RGB_BITS;
            }
        } else {
            character = *cursor;
            if (glyphs[character].width != 0) {
                if ((unsigned char)(character + CHAR_ACCENTED) < CHAR_ACCENTS) {
                    accent = (struct Glyph *)(((character + 64) << 2) + (int)glyphs);
                    DrawTexturedQuad_r(cx + accent->width, cy + accent->top, 16, 16, accent->u, accent->v, 16, 16,
                                       color, tex0);
                }
                if (*cursor < ' ') {
                    DrawTexturedQuad_r(cx, cy + glyphs[*cursor].top, 24, 16, glyphs[*cursor].u, glyphs[*cursor].v, 24,
                                       16, color, tex0);
                } else if (*cursor > ' ') {
                    DrawTexturedQuad_r(cx, cy + glyphs[*cursor].top, 16, 16, glyphs[*cursor].u, glyphs[*cursor].v, 16,
                                       16, color, tex0);
                }
                cx += glyphs[*cursor].width;
            }
        }
        i++;
    }
    return cy - y + 16;
}
