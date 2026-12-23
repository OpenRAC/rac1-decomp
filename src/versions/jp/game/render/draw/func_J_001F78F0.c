#include "versions/jp.h"
extern void draw_text_scaled_jp(u64 color, u8 *str, f32 x, s32 count, s64 tex0, struct Glyph *glyphs, f32 y, f32 scale);
/* Draws a text in the normal font, in any size. */
void draw_text_scaled_normal_jp(int color, float x, float y, char *text, int count, float scale) {
    int tex0 = GetEffectTex(1);

    ((void (*)(float, float, int, char *, int, float, int, void *))draw_text_scaled_jp)(x, y, color, text, count, scale,
                                                                                        tex0, normal_font_metrics);
}
