extern void func_J_001F6EE8(void *, void *, void *, void *, void *, long, unsigned char *);

/* Draws a text in the normal font that ends at x. */
void func_J_001F7990(char *x, void *y, void *color, unsigned char *text, int count) {
    char *left = x - measure_text_width_regular(text, count);
    long tex0 = GetEffectTex64(1);

    func_J_001F6EE8(left, y, color, text, (void *)count, tex0, normal_font_metrics);
}
