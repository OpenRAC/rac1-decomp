/* The PAL v1.00 version. The shared one, in src/overlays/l13_gemlik/turrets_and_fighter_jet.c, says what it does. */
void DrawGemlikTurretHud(char *moby) {
    char *d = *(char **)(moby + 0x78);
    char *s;
    unsigned char *base;
    unsigned char *g;
    unsigned char *h;
    unsigned char *b;
    int sp10;
    int sp14;
    int tex;
    int i;
    unsigned char n;
    unsigned char c;
    int j;
    int x;
    int y;
    int ex;
    int ey;
    int a;
    int v;
    int lo;
    int hi;
    int idx;
    float t;
    float k;
    float m;
    float f;
    float q;

    update_fighter_jet_target_tracking((int)moby, d);
    if (*(int *)(d + 0x88) != 0) {
        project_world_point_to_screen_pixels(*(char **)(d + 0x88) + 0x10, &sp10, &sp14, 0);
        if (*(int *)(d + 0x8C) > scale_ticks(500)) {
            t = IntToFloat(*(int *)(d + 0x8C) - scale_ticks(500));
            t = t / IntToFloat(scale_ticks(75));
            m = 2.0f * (1.0f - t);
            k = t * 5.0f + 1.0f;
            if (m > 1.0f)
                m = 1.0f;
            c = truncate_float_to_s32_r(m * 96.0f);
            append_four_quarter_turn_effect_quads_f(IntToFloat(sp10), IntToFloat(sp14), k,
                                                    normalize_angle(IntToFloat(gemlik_frame_count) / 30.0f), 0, 255, 0,
                                                    c);
            *(int *)(d + 0xEC) = 0;
        } else {
            a = 255;
            if ((*(int *)(d + 0x8C) / scale_ticks(20)) & 1)
                a = 0;
            append_four_quarter_turn_effect_quads_f(IntToFloat(sp10), IntToFloat(sp14), 1.0f, 0.0f, 255, a, 0, 96);
            *(int *)(d + 0xEC) = *(int *)(d + 0x88);
        }
    }
    y = 64;
    x = 24;
    base = (char *)&g_hero;
    n = base[0x15F7];
    for (i = 0; i < n; i++) {
        g = (char *)&g_hero;
        if (i < g[0x15F6]) {
            append_scaled_screen_triangle_strip(gemlik_turret_hud_pip_strip, 25, x, y, 0xFFFFF3, 0x50008F00, 0.5f);
        } else {
            append_scaled_screen_triangle_strip(gemlik_turret_hud_pip_strip, 25, x, y, 0xFFFFF3, 0x20004F00, 0.5f);
        }
        n = g[0x15F7];
        if (i == n >> 1) {
            y = 46;
            x += 30;
        }
        y += 18;
    }
    ex = *(int *)(d + 0xE0);
    ey = *(int *)(d + 0xE4);
    tex = GetEffectTex(17);
    append_rotated_sprite_quad(ex, ey, 40.0f, 40.0f, 0.0f, 63, 63, tex, 0xFFFFF3, 0xFF20FF20, 0, 0, 0.5f, 0.5f);
    append_rotated_sprite_quad(ex, ey, 40.0f, 40.0f, 0.0f, 63, 63, GetEffectTex(18), 0xFFFFF3, 0xFF20FF20, 0, 0, 0.5f,
                               0.5f);
    append_rotated_sprite_quad(ex, ey, 10.0f, 10.0f, 0.0f, 31, 31, GetEffectTex(8), 0xFFFFF3, 0xFF20FF20, 0, 0, 0.5f,
                               0.5f);
    b = (char *)&g_hero;
    if (*(float *)(b + 0x15FC) < *(float *)(b + 0x1600) / 10.0f && (gemlik_frame_count / 90) & 1) {
        FontPrintCenterSmall(0x100, 390, 0x80000080L, msg_string(TEXT_SHIP_NEEDS_REPAIR), 100);
    }
    h = (char *)&g_hero;
    f = *(float *)(h + 0x15FC) - *(float *)(d + 0xF0);
    f *= 0.2f;
    q = absolute_float(f);
    if (q > 1.0f)
        f /= q;
    *(float *)(d + 0xF0) += f;
    v = truncate_float_to_s32_r(*(float *)(d + 0xF0) * 251.0f / *(float *)(h + 0x1600)) + 2;
    if (v > 253)
        v = 253;
    if (v < 2)
        v = 2;
    lo = *(int *)(d + 0xF4) <= v ? *(int *)(d + 0xF4) : v;
    hi = *(int *)(d + 0xF4) < v ? v : *(int *)(d + 0xF4);
    for (j = lo; j <= hi; j++) {
        idx = (j & 0xE7) | ((j & 0x10) >> 1) | ((j & 8) << 1);
        if (j < v) {
            (jet_hud_palette)[idx] = jet_hud_palette_backup[idx];
        } else {
            (jet_hud_palette)[idx] = 0x80000000;
        }
    }
    s = g_screen_extent;
    DrawTexturedQuad(368, *(int *)(s + 4) - 0x90, 128, 128, 0, 0, 128, 128, 0x70808080,
                     GetEffectTex_l(*(int *)(d + 0x104) + 0x28));
    DrawTexturedQuad(368, *(int *)(s + 4) - 0x90, 128, 128, 0, 0, 128, 128, 0x70808080,
                     GetEffectTex_l(*(int *)(d + 0x104) + 0x29));
    *(int *)(d + 0xF4) = v;
}
