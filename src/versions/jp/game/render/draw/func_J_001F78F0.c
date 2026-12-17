/* Draws a text in the normal font, in any size. */
void func_J_001F78F0(int color, float x, float y, char *text, int count, float scale) {
    int tex0 = GetEffectTex(1);

    ((void (*)(float, float, int, char *, int, float, int, void *))func_J_001F75A8)(x, y, color, text, count, scale,
                                                                                    tex0, normal_font_metrics);
}
