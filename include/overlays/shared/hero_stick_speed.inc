/* The speed the stick asks for: a walk when it is pushed a little, else a run. In magnet boots it is 3.5 a second
   times the stick but at least 2, and wading 0.8 times the normal one but at least 2.5. The body of
   update_hero_target_speed_from_stick, for every level: see hero_features.h. */
    stick_target_v(0, 1.0f);
#if HERO_HAS_MAGNEBOOTS
    /* 3.5 a second times the stick, but at least 2. */
    if (g_hero.state.current == HERO_STATE_MAGNET_RUN) {
        g_hero.target_speed = g_frame_time * 3.5f * g_hero.target_speed;
        if (g_hero.target_speed < g_frame_time * 2.0f) {
            g_hero.target_speed = g_frame_time * 2.0f;
        }
        return;
    }
#endif
    if (0.0f < g_hero.target_speed) {
        if (g_hero.target_speed < hero_speed_steps[0].next_speed) {
            g_hero.target_speed = hero_speed_steps[0].speed * g_frame_time;
        } else {
            g_hero.target_speed = hero_speed_steps[1].speed * g_frame_time;
        }
    }
#if HERO_HAS_SWIM
    /* 0.8 times the normal speed, but at least 2.5 a second. */
    if (g_hero.state.current == HERO_STATE_WADE) {
        g_hero.target_speed *= 0.8f;
        if (g_hero.target_speed < g_frame_time * 2.5f) {
            g_hero.target_speed = g_frame_time * 2.5f;
        }
    }
#endif
