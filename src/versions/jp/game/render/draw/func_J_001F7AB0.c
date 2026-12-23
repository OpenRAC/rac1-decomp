#include "versions/jp.h"
extern void FontPrint_jp(void *, void *, void *, void *, void *, long, unsigned char *);

/* Draws a text in the normal font that ends at x if it is as wide as in the large font. */
void font_print_right_large_jp(char *x, void *y, void *color, unsigned char *text, int count) {
    char *left = x - measure_text_width_large(text, count);
    long tex0 = GetEffectTex64(1);

    FontPrint_jp(left, y, color, text, (void *)count, tex0, normal_font_metrics);
}
