#include "versions/us.h"
/* Only in the US version.
   Adapted from Lombyte's project (GPL-3.0): src/ui/text/font/font_print_wrapped_small.c, font_print_wrapped_small. */
extern int print_wrapped(int, int, int, int, int, int, int, int, void *) __asm__("func_U_001F6CB8");

/* Draws a text in a box, in the small font. Returns its height. */
int font_print_wrapped_small(int x, int y, int width, int height, int color, int text, int count) {
    return print_wrapped(x, y, width, height, color, text, count, GetEffectTex(EFFECT_TEXTURE_FONT_SMALL),
                         small_font_metrics);
}
