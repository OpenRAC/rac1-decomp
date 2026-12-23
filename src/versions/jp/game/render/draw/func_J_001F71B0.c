#include "versions/jp.h"
extern void FontPrint_jp(void *, void *, void *, void *, void *, long, unsigned char *);

/* Draws a text in the normal font. The JP version has only that font here: FontPrintNormal, at the next address, is the
   same code, and stands where the other versions have the small font. */
void FontPrintNormal_jp(void *x, void *y, void *color, void *text, void *count) {
    long tex0 = GetEffectTex64(1);

    FontPrint_jp(x, y, color, text, count, tex0, normal_font_metrics);
}
