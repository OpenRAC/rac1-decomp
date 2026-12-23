#include "versions/jp.h"
extern void FontPrint_jp(void *, void *, void *, void *, void *, long, unsigned char *);

/* The JP version. The shared one, in src/game/render/draw.c, says what it does. */
void FontPrintNormal(void *x, void *y, void *color, void *text, void *count) {
    long tex0 = GetEffectTex64(1);

    FontPrint_jp(x, y, color, text, count, tex0, normal_font_metrics);
}
