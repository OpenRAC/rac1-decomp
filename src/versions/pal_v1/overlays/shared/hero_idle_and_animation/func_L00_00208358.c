/* The PAL v1.00 version. The shared one, in src/overlays/shared/hero_idle_and_animation.c, says what it does. */
void draw_hero_glow_quads(void) {
    Hero *g;
    int i;
    float f;
    float u;
    if (cinematic_mode == 2 || cinematic_mode == 6) {
        for (i = 0; i < ((Hero *)VIA_BASE(g_hero))->draw_queue_count; i++) {
            draw_offset_textured_effect_quad(
                &((Hero *)VIA_BASE(g_hero))->draw_queue_vec[i], ((Hero *)VIA_BASE(g_hero))->draw_queue_val[i],
                ((Hero *)VIA_BASE(g_hero))->draw_queue_f0[i], ((Hero *)VIA_BASE(g_hero))->draw_queue_f1[i]);
        }
        return;
    }
    g = (Hero *)VIA_BASE(g_hero);
    if (g->vehicle_mode == HERO_AS_HOLOGUISE) {
        int v = g->hologuise_glow_color;
        Vec4 *q = g->glow_pos;
        int k = 2;
        while (k >= 0) {
            draw_offset_textured_effect_quad(q, v, 0.2f, 0.08f);
            q++;
            k--;
        }
        return;
    }
    if (g->vehicle_mode == HERO_AS_RATCHET) {
        if ((hero_slot_item_id(3) == ITEM_THRUSTER_PACK || hero_slot_item_id(3) == ITEM_HELI_PACK) &&
            g->pack_disabled == 0) {
            u = 0.015f;
            g->glow_pos[3].f[2] = g->glow_pos[3].f[2] + u;
            draw_offset_textured_effect_quad(&g->glow_pos[3], 0x280000C0, 0.057f, 0.08f);
            g->glow_pos[3].f[2] = g->glow_pos[3].f[2] - u;
        }
        for (i = 0; i < ((Hero *)VIA_BASE(g_hero))->draw_queue_count; i++) {
            draw_offset_textured_effect_quad(
                &((Hero *)VIA_BASE(g_hero))->draw_queue_vec[i], ((Hero *)VIA_BASE(g_hero))->draw_queue_val[i],
                ((Hero *)VIA_BASE(g_hero))->draw_queue_f0[i], ((Hero *)VIA_BASE(g_hero))->draw_queue_f1[i]);
        }
        return;
    }
    if (g->vehicle_mode == HERO_AS_GIANT_CLANK) {
        u = 0.07f;
        g->glow_pos[3].f[2] = g->glow_pos[3].f[2] - u;
        draw_offset_textured_effect_quad(&g->glow_pos[3], 0x300000C0, 0.25f, 0.08f);
        g->glow_pos[3].f[2] = g->glow_pos[3].f[2] + u;
        return;
    }
    if (g->vehicle_mode == HERO_AS_CLANK) {
        f = 0.07f;
        if (g->antenna_flash_timer != 0)
            f = 0.101500005f;
        if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
            g->glow_pos[3].f[2] = g->glow_pos[3].f[2] - 0.01f;
            f = f * 1.7f;
        } else {
            g->glow_pos[3].f[2] = g->glow_pos[3].f[2] - 0.02f;
        }
        ApproachValue(&((Hero *)VIA_BASE(g_hero))->antenna_glow_size, f, frame_scale * 0.003f);
        {
            Hero *h = (Hero *)VIA_BASE(g_hero);
            draw_offset_textured_effect_quad(&h->glow_pos[3], h->antenna_glow_color, h->antenna_glow_size, 0.08f);
        }
    }
}
