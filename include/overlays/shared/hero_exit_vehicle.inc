/* Makes the hero Ratchet again, with his own moby, where they are. They stand still next, but not in a cutscene,
   which goes on with its own state. The body of the Hologuise is deleted. Clank and Ratchet each have their own
   health, which change places here, and the two mobys of Clank go. The body of exit_hero_vehicle_mode, for every
   level: see hero_features.h. */
    Moby *body;
    Moby *ratchet;

#if HERO_HAS_CLANK
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        g_hero.health.vehicle_mode_hp = g_hero.health.hp;
        g_hero.health.hp = g_hero.health.saved_hp;
        if (g_hero.clank_pack_moby) {
            DeleteMoby(g_hero.clank_pack_moby);
            g_hero.clank_pack_moby = 0;
        }
        if (g_hero.antenna_moby) {
            DeleteMoby(g_hero.antenna_moby);
            g_hero.antenna_moby = 0;
        }
    }
#endif
#if HERO_HAS_GIANT_CLANK
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        if (g_hero.vehicle_hud_element != -1) {
            set_hud_element_flags(g_hero.vehicle_hud_element, 0);
            g_hero.vehicle_hud_element = -1;
        }
    }
#endif
    reset_hero_easing_records();
    body = g_hero.vehicle_moby;
    g_hero.vehicle_mode = HERO_AS_RATCHET;
    if (body) {
        body->flags &= ~(MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
    }
    g_hero.vehicle_moby = 0;
    if (g_hero.hologuise_moby) {
        DeleteMoby(g_hero.hologuise_moby);
        g_hero.hologuise_moby = 0;
    }
    release_and_clear_hero_voice_slots();
    ratchet = g_hero.own_moby;
    g_hero.moby = ratchet;
    qcopy(&ratchet->pos, &g_hero.motion.pos);
    ratchet->collision_disable = 0;
    g_hero.anim_frame_rate = 1.0f;
    clear_hero_queued_animation();
    if (g_hero.state.current != HERO_STATE_CUTSCENE ||
        (level_game_mode != GAME_MODE_CUTSCENE && level_game_mode != GAME_MODE_SPACE)) {
        HeroEnterMoveState(HERO_STATE_IDLE, 1);
    }
