/* The US and PAL v1.00 version. The shared one, in src/overlays/shared/hero_idle_and_animation.c, says what it does. */
void update_hero_and_equipped_item_glows(void) {
    Vec4 v;
    Moby *item;
    int i;
    int c, g;

    if (g_hero.items[2].item_id == ITEM_SONIC_SUMMONER) {
        Moby *summoner = g_hero.items[2].moby;
        if (summoner != 0 && ((summoner->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN)) {
            for (i = 0; i < 2; i++) {
                moby_point_position(summoner, i, &v);
                enqueue_hero_glow_quad_r(&v, 0x301EAA1E, 0.057f, 0.15f);
            }
        }
    }

    g_hero.glow_phase = FastAddRots(g_hero.glow_phase, g_frame_time_r * DEG(130));
    g_hero.moby->glow_color = FastTweenColor(0x806E8C6E, 0x805A3232, FastSin(g_hero.glow_phase) * 0.5f + 0.5f);

    item = g_hero.items[0].moby;
    if (item == 0)
        return;
    if (!((item->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN))
        return;

    switch (g_hero.items[0].item_id) {
        case ITEM_MINE_GLOVE: {
            int c5;
            int x1, x2, col;
            float fr;
            float f = FastAddRots(g_hero.items[0].glow_phase, g_frame_time_r * DEG(250));
            c5 = 0x28C8C8C8;
            g_hero.items[0].glow_phase = f;
            if (0.0f < f && f < DEG(130))
                c5 = 0x280A0A0A;
            item->glow_color = FastTweenColor(item->glow_color, c5, 0.07f);
            v.q = 0;
            v.f[0] = 0.0173452497f;
            v.f[1] = -0.0391772911f;
            v.f[2] = 0.0962345004f;
            transform_vector_by_basis(&v, &v, &item->rot_row0);
            FastVecAdd(&v, &v, &item->pos);
            c = (*(unsigned char *)&item->glow_color);
            g = ((unsigned char *)&item->glow_color)[1];
            fr = (float)c;
            c = ((unsigned char *)&item->glow_color)[2];
            x1 = truncate_float_to_s32_r(fr * 0.2f);
            x2 = truncate_float_to_s32_r((float)c * 0.2f);
            col = ((g << 5) / 200) << 24;
            col |= x2 << 16;
            g <<= 8;
            col |= g;
            col |= x1;
            enqueue_hero_glow_quad_r(&v, col, 0.15f, 0.1f);
            break;
        }
        case ITEM_PYROCITOR:
            if (scale_ticks(50) < g_hero.items[0].ready_frames) {
                float k, f;
                int r, g, b, a, col, col1, bs, gs;
                k = g_frame_time_r * DEG(180);
                if (g_hero.item_anim_active != 0)
                    k = g_frame_time_r * DEG(270);
                f = FastAddRots(g_hero.items[0].glow_phase, k);
                g_hero.items[0].glow_phase = f;
                r = truncate_float_to_s32_r(FastSin(f) * 20.0f) + 30;
                g = truncate_float_to_s32_r(FastSin(f) * 90.0f) + 150;
                b = truncate_float_to_s32_r(FastSin(f) * 20.0f) + 30;
                if (g_hero.item_anim_active != 0) {
                    int tmp = r;
                    r = g;
                    g = tmp;
                }
                bs = b << 16;
                col1 = bs | 0x20000000;
                gs = g << 8;
                col1 |= gs;
                col1 |= r;
                item->glow_color = FastTweenColor(item->glow_color, col1, 0.13f);
                a = g_hero.items[0].ready_frames - scale_ticks(50);
                if (a > 32)
                    a = 32;
                col = (a << 24) | bs | gs | r;
                moby_point_position(item, 1, &v);
                enqueue_hero_glow_quad_r(&v, col, 0.15f, 0.04f);
            }
            break;
        case ITEM_TESLA_CLAW: {
            float k, f;
            int r, g, b, col;
            k = g_frame_time_r * DEG(130);
            if (g_hero.item_anim_active != 0)
                k = g_frame_time_r * DEG(420);
            f = FastAddRots(g_hero.items[0].glow_phase, k);
            g_hero.items[0].glow_phase = f;
            if (g_hero.item_anim_active != 0) {
                r = truncate_float_to_s32_r(FastSin(f) * 30.0f) + 50;
                g = truncate_float_to_s32_r(FastSin(f) * 30.0f) + 50;
                b = truncate_float_to_s32_r(FastSin(f) * 90.0f) + 170;
            } else {
                r = truncate_float_to_s32_r(FastSin(f) * 70.0f) + 100;
                g = truncate_float_to_s32_r(FastSin(f) * 40.0f) + 70;
                b = truncate_float_to_s32_r(FastSin(f) * 40.0f) + 70;
            }
            col = b << 16;
            col |= 0x80000000;
            col |= g << 8;
            col |= r;
            item->glow_color = FastTweenColor(item->glow_color, col, 0.15f);
            break;
        }
        case ITEM_GLOVE_OF_DOOM: {
            int c5;
            int x1, x2, col;
            float fr;
            float f = FastAddRots(g_hero.items[0].glow_phase, g_frame_time_r * DEG(250));
            c5 = 0xDCDCDC;
            g_hero.items[0].glow_phase = f;
            if (0.0f < f && f < DEG(140))
                c5 = 0xA0A0A;
            item->glow_color = FastTweenColor(item->glow_color, c5, 0.07f);
            v.q = 0;
            v.f[0] = 0.0171042103f;
            v.f[1] = -0.0939194188f;
            v.f[2] = 0.140954122f;
            transform_vector_by_basis(&v, &v, &item->rot_row0);
            FastVecAdd(&v, &v, &item->pos);
            c = (*(unsigned char *)&item->glow_color);
            g = ((unsigned char *)&item->glow_color)[1];
            fr = (float)c;
            c = ((unsigned char *)&item->glow_color)[2];
            x1 = truncate_float_to_s32_r(fr * 0.2f);
            x2 = truncate_float_to_s32_r((float)c * 0.2f);
            col = ((g << 5) / 200) << 24;
            col |= x2 << 16;
            g <<= 8;
            col |= g;
            col |= x1;
            enqueue_hero_glow_quad_r(&v, col, 0.17f, 0.1f);
            break;
        }
        case ITEM_VISIBOMB: {
            int c5;
            float f = FastAddRots(g_hero.items[0].glow_phase, g_frame_time_r * DEG(270));
            c5 = 0x2814D214;
            g_hero.items[0].glow_phase = f;
            if (0.0f < f && f < DEG(120))
                c5 = 0x281414D2;
            item->glow_color = FastTweenColor(item->glow_color, c5, frame_scale_r * 0.05f);
            moby_point_position(item, 0, &v);
            enqueue_hero_glow_quad_r(&v, item->glow_color, 0.1f, 0.03f);
            break;
        }
    }
}
