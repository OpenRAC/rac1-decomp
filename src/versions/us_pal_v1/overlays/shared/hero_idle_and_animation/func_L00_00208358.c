/* The US and PAL v1.00 version. The shared one, in src/overlays/shared/hero_idle_and_animation.c, says what it does. */
void draw_hero_glow_quads(void) {
    Hero *hero;
    int i;
    float size;
    float lift;
    if (level_game_mode == GAME_MODE_CUTSCENE || level_game_mode == GAME_MODE_SPACE) {
        for (i = 0; i < g_hero.draw_queue_count; i++) {
            draw_glow_facing_camera(&g_hero.draw_queue_vec[i], g_hero.draw_queue_val[i], g_hero.draw_queue_f0[i],
                                    g_hero.draw_queue_f1[i]);
        }
        return;
    }
    hero = &g_hero;
    if (hero->vehicle_mode == HERO_AS_HOLOGUISE) {
        int color = hero->hologuise_glow_color;
        Vec4 *point = hero->glow_pos;
        int left = 2;
        while (left >= 0) {
            draw_glow_facing_camera(point, color, 0.2f, 0.08f);
            point++;
            left--;
        }
        return;
    }
    if (hero->vehicle_mode == HERO_AS_RATCHET) {
        if ((hero_slot_item_id(3) == ITEM_THRUSTER_PACK || hero_slot_item_id(3) == ITEM_HELI_PACK) &&
            hero->pack_disabled == 0) {
            lift = 0.015f;
            hero->glow_pos[3].f[2] = hero->glow_pos[3].f[2] + lift;
            draw_glow_facing_camera(&hero->glow_pos[3], 0x280000C0, 0.057f, 0.08f);
            hero->glow_pos[3].f[2] = hero->glow_pos[3].f[2] - lift;
        }
        for (i = 0; i < g_hero.draw_queue_count; i++) {
            draw_glow_facing_camera(&g_hero.draw_queue_vec[i], g_hero.draw_queue_val[i], g_hero.draw_queue_f0[i],
                                    g_hero.draw_queue_f1[i]);
        }
        return;
    }
    if (hero->vehicle_mode == HERO_AS_GIANT_CLANK) {
        lift = 0.07f;
        hero->glow_pos[3].f[2] = hero->glow_pos[3].f[2] - lift;
        draw_glow_facing_camera(&hero->glow_pos[3], 0x300000C0, 0.25f, 0.08f);
        hero->glow_pos[3].f[2] = hero->glow_pos[3].f[2] + lift;
        return;
    }
    if (hero->vehicle_mode == HERO_AS_CLANK) {
        size = 0.07f;
        if (hero->antenna_flash_timer != 0)
            size = 0.101500005f;
        if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
            hero->glow_pos[3].f[2] = hero->glow_pos[3].f[2] - 0.01f;
            size = size * 1.7f;
        } else {
            hero->glow_pos[3].f[2] = hero->glow_pos[3].f[2] - 0.02f;
        }
        ApproachValue(&g_hero.antenna_glow_size, size, frame_scale * 0.003f);
        {
            Hero *h = &g_hero;
            draw_glow_facing_camera(&h->glow_pos[3], h->antenna_glow_color, h->antenna_glow_size, 0.08f);
        }
    }
}
