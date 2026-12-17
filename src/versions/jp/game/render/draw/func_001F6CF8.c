extern void func_J_001F6EE8(void *, void *, void *, void *, void *, long, unsigned char *);

/* The JP version. The shared one, in src/game/render/draw.c, says what it does. */
void font_print_right(char *a, void *b, void *c, unsigned char *d, int e) {
    char *p = a - measure_text_width_small(d, e);
    long mode = GetEffectTex64(1);

    func_J_001F6EE8(p, b, c, d, (void *)e, mode, normal_font_metrics);
}
