/* Lets the hero stand still, in the state that the body they are in has for it. The body of
   set_hero_idle_state_for_vehicle_mode, for every level: see hero_features.h. */
    switch (g_hero.vehicle_mode) {
        case HERO_AS_RATCHET:
            HeroEnterMoveState(HERO_STATE_IDLE, 1);
            break;
#if HERO_HAS_CLANK
        case HERO_AS_CLANK:
            HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 1);
            break;
#endif
#if HERO_HAS_GIANT_CLANK
        case HERO_AS_GIANT_CLANK:
            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
            break;
#endif
        case HERO_AS_HOLOGUISE:
            HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 1);
            break;
    }
