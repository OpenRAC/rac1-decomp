#include "versions/jp.h"
extern void FontPrintWindow_jp(void *win_p, long a1, void *text_p, int len, long a4, unsigned char *glyphs);

/* The JP version. The shared one, in src/game/render/draw.c, says what it does. */
void font_print_window_regular(void *window, void *color, void *text, void *count) {
    int tex0 = GetEffectTex(1);

    FontPrintWindow_jp(window, color, text, count, tex0, normal_font_metrics);
}
