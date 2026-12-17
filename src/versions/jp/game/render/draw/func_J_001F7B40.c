extern void func_J_001F6EE8(void *, void *, void *, void *, void *, long, unsigned char *);

/* Draws a text in the normal font with its middle at x. Returns where it starts. */
int func_J_001F7B40(int x, int y, int color, int text, int count) {
    int left = x - (measure_text_width_regular((unsigned char *)text, count) >> 1);
    long tex0 = GetEffectTex64(1);

    func_J_001F6EE8((void *)left, (void *)y, (void *)color, (void *)text, (void *)count, tex0, normal_font_metrics);
    return left;
}
