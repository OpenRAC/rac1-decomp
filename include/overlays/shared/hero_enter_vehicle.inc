/* Makes the player somebody else than Ratchet: mode is HERO_AS_*, state the one to start in, and body the moby to
   play as, which takes the place of Ratchet's. Ratchet's own moby stays, hidden and without collision. The body of
   enter_hero_vehicle_mode, for every level: see hero_features.h. */
    cancel_hero_item_animation();
    g_hero.force_slot0_item8 = 1; /* back to the Wrench */
    hero_update_items();
    g_hero.moby = g_hero.own_moby;
    end_moby_trail(&g_hero.trail);
    g_hero.moby->collision_disable = -1;
    hide_hero_and_items();
    release_and_clear_hero_voice_slots();
    reset_hero_easing_records();
    g_hero.vehicle_mode = mode;
    g_hero.vehicle_moby = body;
    g_hero.moby = body;
    update_hero_collision_capsule_dimensions();
    g_hero.capsule_top = g_hero.capsule_top_target;
    g_hero.capsule_bottom = g_hero.capsule_bottom_target;
    g_hero.moby->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
    g_hero.anim_speed = 1.0f;
    g_hero.anim_frame_rate = 1.0f;
    clear_hero_queued_animation();
    apply_env_zone_lighting(g_hero.moby);
    apply_hero_and_item_scale_sequence();
    g_hero.vehicle_start_state = state;
    switch (mode) {
        case HERO_AS_CLANK: /* has health of their own */
            g_hero.health.saved_hp = g_hero.health.hp;
            g_hero.health.hp = g_hero.health.vehicle_mode_hp;
            break;
#if HERO_HAS_GIANT_CLANK
        case HERO_AS_GIANT_CLANK:
            g_hero.vehicle_hp = 200;
            break;
#endif
    }
    HeroEnterMoveState(state, 1);
