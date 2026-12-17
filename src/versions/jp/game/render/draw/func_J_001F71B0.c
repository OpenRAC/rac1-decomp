extern void func_J_001F6EE8(void *, void *, void *, void *, void *, long, unsigned char *);

/* Draws a text in the normal font. */
void func_J_001F71B0(void *x, void *y, void *color, void *text, void *count) {
    long tex0 = GetEffectTex64(1);

    func_J_001F6EE8(x, y, color, text, count, tex0, normal_font_metrics);
}
