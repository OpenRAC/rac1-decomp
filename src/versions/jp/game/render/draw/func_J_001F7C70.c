extern void func_J_001F6EE8(void *, void *, void *, void *, void *, long, unsigned char *);

/* The same, but the middle is the one for the large font. */
int func_J_001F7C70(int x, int y, int color, int text, int count) {
    int left = x - (measure_text_width_large((unsigned char *)text, count) >> 1);
    long tex0 = GetEffectTex64(1);

    func_J_001F6EE8((void *)left, (void *)y, (void *)color, (void *)text, (void *)count, tex0, normal_font_metrics);
    return left;
}
