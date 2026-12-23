/* Acts on the kind of ground (ground_type) the hero is on. First a flag for it: water, magnet, ice, slippery and so
   on. Then the states that such ground starts, as sliding, sinking, burning and freezing. The body of
   apply_hero_ground_effects, for every level: see hero_features.h. */
    int sound_class = g_hero.ground_sound_class;
    int ground = g_hero.ground_type;

    /* Clears ground_type and the flags after it, on_magnet_ground to on_no_ledge_ground among them. */
    FastMemZero16(&g_hero.ground_type, 16);
    g_hero.ground_sound_class = sound_class;
    g_hero.ground_type = GROUND_NONE;
    g_hero.wading = 0;
    g_hero.magnet_mode = 0;
    if (ground == GROUND_NONE) {
        return;
    }
    if (ground == GROUND_MAGNET) {
        if (g_hero.frames_off_ground.s == 0 || g_hero.ground_distance < 0.3f) {
            g_hero.on_magnet_ground = 1;
            if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
                Moby *boots = g_hero.items[1].moby;

                if (boots != 0 && boots->oclass == MOBY_CLASS_MAGNEBOOTS) {
                    g_hero.magnet_mode = 1;
                }
            }
        }
    }
#if HERO_HAS_SWIM
    if (ground == GROUND_SHALLOW_WATER) {
        g_hero.in_water = 1;
        g_hero.water_depth = 0.2f;
        g_hero.water_surface_z = g_hero.ground_z.f + 0.2f;
    }
    if (ground == GROUND_WATER) {
        g_hero.water_depth = g_hero.water_surface_z - g_hero.ground_z.f;
        if (g_hero.water_depth < 0.85f && g_hero.water_depth > 0.25f) {
            g_hero.wading = 1;
        }
        g_hero.in_water = 1;
    }
#endif
#if HERO_HAS_QUICKSAND
    if (ground == GROUND_QUICKSAND) {
        g_hero.on_quicksand = 1;
    }
#endif
#if HERO_HAS_DEADLY_GROUND
    /* Gemlik only: deadly ground counts as soon as the body touches it, from any side. */
    if (g_current_level_index == LEVEL_GEMLIK) {
        if (g_hero.state.current != HERO_STATE_DEADLY_GROUND_SINK) {
            if (coll_sphere(&g_hero.motion.body_center, g_hero.capsule_radius + 0.03f, COLL_NO_SHAPES, 0)) {
                if (CollType() == GROUND_DEADLY) {
                    HeroEnterMoveState(HERO_STATE_DEADLY_GROUND_SINK, 1);
                    return;
                }
            }
        }
    }
    if (ground == GROUND_DEADLY) {
        g_hero.on_deadly_ground = 1;
    }
#endif
#if HERO_HAS_HOVERBOARD
    if (ground == GROUND_JUMP_BOOST) {
        g_hero.on_jump_boost_ground = 1;
    }
    if (ground == 6) {
        g_hero.on_ground_type_6 = 1;
    }
#endif
#if HERO_HAS_MAGNEBOOTS
    if (ground == GROUND_MAGNET) {
        g_hero.on_magnet_ground = 1;
    }
#endif
#if HERO_HAS_SLIDE
    if (ground == GROUND_SLIDE) {
        g_hero.on_slide_ground = 1;
    }
#endif
#if HERO_HAS_ICE
    if (ground == GROUND_ICE) {
        g_hero.on_ice_ground = 1;
    }
#endif
#if HERO_HAS_ICE_WATER
    if (ground == GROUND_ICE_WATER) {
        g_hero.on_ice_water = 1;
    }
#endif
#if HERO_HAS_BURNING_GROUND
    if (ground == GROUND_BURNING) {
        g_hero.on_burning_ground = 1;
    }
#endif
    if (ground == GROUND_SLIPPERY) {
        g_hero.on_slip_ground = 1;
    }
    if (ground == GROUND_NO_LEDGE) {
        g_hero.on_no_ledge_ground = 1;
    }
    if (ground == GROUND_SLIPPERY_NO_LEDGE) {
        g_hero.on_slip_ground = 1;
    }
#if HERO_HAS_SLIDE
    if (g_hero.on_slide_ground != 0 && g_hero.grounded_frames != 0 && g_hero.state.control_mode != HERO_MODE_SLIDE &&
        g_hero.state.control_mode != HERO_MODE_DYING && g_hero.state.control_mode != HERO_MODE_HURT) {
        HeroEnterMoveState(HERO_STATE_SLIDE, 1);
        return;
    }
#endif
#if HERO_HAS_CLANK
    if (g_hero.on_burning_ground != 0 && g_hero.grounded_frames != 0 && g_hero.vehicle_mode == HERO_AS_CLANK &&
        g_hero.state.current != HERO_STATE_CLANK_BURN_DEATH) {
        HeroEnterMoveState(HERO_STATE_CLANK_BURN_DEATH, 1);
        return;
    }
#endif
#if HERO_HAS_BURNING_GROUND
    if (g_hero.on_burning_ground != 0 && g_hero.grounded_frames != 0 &&
        (g_hero.state.current != HERO_STATE_BURN_JUMP || g_hero.past_jump_apex != 0)) {
        take_off_hologuise();
        if (g_hero.health.hp != 0) {
            HeroEnterMoveState(HERO_STATE_BURN_JUMP, 1);
        } else {
            HeroEnterMoveState(HERO_STATE_BURN_DEATH, 1);
        }
        return;
    }
#endif
#if HERO_HAS_ICE_WATER
    if (g_hero.on_ice_water != 0 && g_hero.state.current != HERO_STATE_FREEZE_IN_WATER &&
        absolute_float(g_hero.water_surface_z - (g_hero.motion.pos.f[2] + 0.25f)) < 1.0f &&
        g_hero.water_surface_z - g_hero.motion.pos.f[2] > 0.0f && g_hero.motion.displacement.f[2] < 0.0f) {
        take_off_hologuise();
        HeroEnterMoveState(HERO_STATE_FREEZE_IN_WATER, 1);
        return;
    }
#endif
#if HERO_HAS_QUICKSAND
    if (g_hero.on_quicksand != 0 && g_hero.state.current != HERO_STATE_QUICKSAND_STUCK &&
        g_hero.state.current != HERO_STATE_DEADLY_GROUND_SINK &&
        absolute_float(g_hero.sink_surface_z - (g_hero.motion.pos.f[2] + 0.25f)) < 1.0f &&
        g_hero.sink_surface_z - g_hero.motion.pos.f[2] > 0.0f &&
        (g_hero.state.current != HERO_STATE_QUICKSAND_JUMP || g_hero.past_jump_apex != 0) &&
        g_hero.motion.displacement.f[2] < 0.0f) {
        take_off_hologuise();
        if (g_hero.health.hp != 0) {
            HeroEnterMoveState(HERO_STATE_QUICKSAND_STUCK, 1);
        } else {
            HeroEnterMoveState(HERO_STATE_DEADLY_GROUND_SINK, 1);
        }
        return;
    }
    if (g_hero.on_deadly_ground != 0 && g_hero.state.current != HERO_STATE_DEADLY_GROUND_SINK &&
        absolute_float(g_hero.sink_surface_z - (g_hero.motion.pos.f[2] + 0.25f)) < 1.0f &&
        g_hero.sink_surface_z - g_hero.motion.pos.f[2] > 0.0f && g_hero.motion.displacement.f[2] < 0.0f) {
#if HERO_HAS_V200_FIXES
        if ((unsigned)(g_hero.vehicle_mode - HERO_AS_CLANK) < 2) {
            count_hero_death();
            return;
        }
#endif
        take_off_hologuise();
        HeroEnterMoveState(HERO_STATE_DEADLY_GROUND_SINK, 1);
        return;
    }
#endif
