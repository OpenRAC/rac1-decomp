#include "versions/jp.h"
extern void FontPrint_jp(void *, void *, void *, void *, void *, long, unsigned char *);

/* The JP version. The shared one, in src/game/render/draw.c, says what it does. */
void font_print_right(char *x, void *y, void *color, unsigned char *text, int count) {
    char *left = x - measure_text_width_small(text, count);
    long tex0 = GetEffectTex64(1);

    FontPrint_jp(left, y, color, text, (void *)count, tex0, normal_font_metrics);
}
