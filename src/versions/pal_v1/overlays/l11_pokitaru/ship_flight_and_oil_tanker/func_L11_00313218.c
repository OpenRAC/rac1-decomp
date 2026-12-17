/* The PAL v1.00 version. The shared one, in src/overlays/l11_pokitaru/ship_flight_and_oil_tanker.c,
   says what it does. */
void draw_ship_hud(char *moby) {
    char *d = *(char **)(moby + 0x78);
    char *s;
    short *p;
    unsigned char *base;
    unsigned char *g;
    void *list[12];
    int sp40;
    int sp44;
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
    int per;
    float t;
    float k;
    float m;
    float f;
    float q;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    DrawTexturedQuad(368, (s = g_screen_extent, *(int *)(s + 4)) - 0x90, 128, 128, 0, 0, 128, 128, 0x70808080,
                     GetEffectTex_l(60));
    DrawTexturedQuad(368, *(int *)(s + 4) - 0x90, 128, 128, 0, 0, 128, 128, 0x70808080, GetEffectTex_l(61));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
    GetEffectTex(62);
    p = pokitaru_moby_groups[*(short *)(d + 0x108)];
    if (p != 0) {
        do {
            char *o = (char *)(((*(unsigned short *)p & 0x7FFF) << 8) + pokitaru_mobys_m);
            if (o[0x20] >= 0) {
                int cnt = collect_oil_tanker_chain_mobys(o, list);
                int w;
                for (w = 0; w < cnt; w++) {
                    draw_ship_radar_moby_icon((char *)pokitaru_camera_rot, (char *)(pokitaru_camera_rot - 4), list[w],
                                              0, 0x75808080);
                }
            }
        } while (*p++ >= 0);
    }
    y = 64;
    x = 24;
    base = g_hero;
    i = 0;
    if (base[0x15F7] != 0) {
        do {
            g = g_hero;
            if (i < g[0x15F6]) {
                append_scaled_screen_triangle_strip(ship_hud_missile_pip, 25, x, y, 0xFFFFF3, 0x50008F00, 0.5f);
            } else {
                append_scaled_screen_triangle_strip(ship_hud_missile_pip, 25, x, y, 0xFFFFF3, 0x20004F00, 0.5f);
            }
            n = g[0x15F7];
            if (i == n >> 1) {
                y = 46;
                x += 30;
            }
            y += 18;
            i++;
        } while (i < n);
    }
    ex = *(int *)(d + 0xE0);
    ey = *(int *)(d + 0xE4);
    tex = GetEffectTex(17);
    append_rotated_sprite_quad(ex, ey, 40.0f, 40.0f, 0.0f, 63, 63, tex, 0xFFFFF3, 0xFF20FF20, 0, 0, 0.5f, 0.5f);
    tex = GetEffectTex(18);
    append_rotated_sprite_quad(ex, ey, 40.0f, 40.0f, 0.0f, 63, 63, tex, 0xFFFFF3, 0xFF20FF20, 0, 0, 0.5f, 0.5f);
    tex = GetEffectTex(8);
    append_rotated_sprite_quad(ex, ey, 10.0f, 10.0f, 0.0f, 31, 31, tex, 0xFFFFF3, 0xFF20FF20, 0, 0, 0.5f, 0.5f);
    update_ship_lock_on_target((int)moby, d);
    if (*(int *)(d + 0x88) != 0) {
        project_world_point_to_screen_pixels(*(char **)(d + 0x88) + 0x10, &sp40, &sp44, 0);
        if (*(int *)(d + 0x8C) > lock_hold_frames) {
            t = IntToFloat(*(int *)(d + 0x8C) - lock_hold_frames);
            t = t / IntToFloat(lock_fade_frames);
            m = 2.0f * (1.0f - t);
            k = t * 5.0f + 1.0f;
            if (m > 1.0f)
                m = 1.0f;
            c = truncate_float_to_s32_r(m * 96.0f);
            draw_quarter_turn_textured_quads(IntToFloat(sp40), IntToFloat(sp44), k,
                                             normalize_angle(IntToFloat(level_frame) / 30.0f), 0, 255, 0, c);
            *(int *)(d + 0xEC) = 0;
        } else {
            a = 255;
            if ((*(int *)(d + 0x8C) / scale_ticks(20)) & 1)
                a = 0;
            draw_quarter_turn_textured_quads(IntToFloat(sp40), IntToFloat(sp44), 1.0f, 0.0f, 255, a, 0, 96);
            *(int *)(d + 0xEC) = *(int *)(d + 0x88);
        }
    }
    {
        unsigned char *b = g_hero;
        if (*(float *)(b + 0x15FC) < *(float *)(b + 0x1600) * 0.25f) {
            int cnt = ((HelpTab *)help_records)->r[0x58].count;
            if (cnt == 0) {
                help_request(HELP_SHOOT_FOR_HEALTH, 88);
            } else if (cnt < 2) {
                *(int *)(d + 0x11C) += 1;
                if (*(int *)(d + 0x11C) > scale_ticks(1800)) {
                    help_request(HELP_SHOOT_FOR_HEALTH, 88);
                }
            }
        } else if (*(int *)(d + 0x11C) != 0) {
            if (((HelpTab *)help_records)->r[0x58].count < 0xFFFF) {
                ((HelpTab *)help_records)->r[0x58].count++;
            }
            per = 600;
            if (scale_ticks(gameplay_event_frame_count) / per > ((HelpTab *)help_records)->r[0x58].best) {
                ((HelpTab *)help_records)->r[0x58].best = scale_ticks(gameplay_event_frame_count) / 600;
            }
            ((HelpTab *)help_records)->r[0x58].flags =
                ((HelpTab *)help_records)->r[0x58].flags | (1 << g_current_level_index) | 0x80000000;
            *(int *)(d + 0x11C) = 0;
        }
    }
    fast_dec_timer(d + 0x120);
    {
        unsigned char *g2 = g_hero;
        if ((g2[0x15F6] < 5 && ((HelpTab *)help_records)->r[0x57].count == 0) ||
            (g2[0x15F6] == 0 && ((HelpTab *)help_records)->r[0x57].count < 2 && *(int *)(d + 0x120) == 0)) {
            help_request(HELP_SHOOT_FOR_MISSILES, 87);
            *(int *)(d + 0x120) = scale_ticks(1200);
        }
    }
    if (((HelpTab *)help_records)->r[0x56].count == 0) {
        if ((*(int *)(d + 0x128))++ > scale_ticks(3600)) {
            help_request(HELP_JET_MISSILES, 86);
        }
    }
    if (*(unsigned char *)(moby + 0x20) == 8) {
        FontPrintCenterLarge_c(0x100, 200, 0x80005080L, msg_string(TEXT_MISSION_COMPLETED), 17);
    }
    {
        unsigned char *h = g_hero;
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
                (*(int **)&ship_hud_clut)[idx] = ship_hud_clut_backup[idx];
            } else {
                (*(int **)&ship_hud_clut)[idx] = 0x80000000;
            }
        }
        *(int *)(d + 0xF4) = v;
    }
}
