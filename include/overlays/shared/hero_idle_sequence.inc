/* The animation for standing still: hurt with one health left, on ice, or 0 (HERO_ANIM_IDLE). With with_item set
   also the one for the item in use, unless a wall is so near that the arms are lifted. Clank, Giant Clank and the
   Hologuise always get 0, which is theirs too. The body of hero_idle_sequence, for every level: see hero_features.h. */
    int item;

    switch (g_hero.vehicle_mode) {
#if HERO_HAS_CLANK
        case HERO_AS_CLANK:
            return HERO_ANIM_IDLE;
#endif
#if HERO_HAS_GIANT_CLANK
        case HERO_AS_GIANT_CLANK:
            return HERO_ANIM_IDLE;
#endif
        case HERO_AS_HOLOGUISE:
            return HERO_ANIM_IDLE;
    }
    if (g_hero.health.hp == 1) {
        return HERO_ANIM_IDLE_HURT;
    }
#if HERO_HAS_ICE
    if (g_hero.on_ice_ground != 0) {
        return HERO_ANIM_IDLE_ICE;
    }
#endif
    if (with_item == 0) {
        return HERO_ANIM_IDLE;
    }
    if (g_hero.item_anim_active == 0) {
        return HERO_ANIM_IDLE;
    }
    if (g_hero.item_anim_held == 0) {
        return HERO_ANIM_IDLE;
    }
    if (g_hero.item_near_wall != 0) {
        return HERO_ANIM_IDLE;
    }
    item = hero_slot_item_id(0);
    return item_defs[item].idle_anim;
