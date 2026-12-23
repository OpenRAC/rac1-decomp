#include "versions/jp.h"
extern void FontPrint_jp(void *, void *, void *, void *, void *, long, unsigned char *);

/* The JP version. The shared one, in src/game/render/draw.c, says what it does. */
int FontPrintCenter(int x, int y, int color, int text, int count) {
    int left = x - (measure_text_width_small((unsigned char *)text, count) >> 1);
    long tex0 = GetEffectTex64(1);

    FontPrint_jp((void *)left, (void *)y, (void *)color, (void *)text, (void *)count, tex0, normal_font_metrics);
    return left;
}
