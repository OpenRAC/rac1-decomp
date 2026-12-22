/* Sets how large the hero's collision capsule should be, by body and by what they do, and eases to it: 0.2 lower at the
   bottom while falling, cut off at the top while crouching, without height while swimming. Not while a wall is nearer
   than half the radius, so that it does not grow into the wall (assumed). Giant Clank is about 6.5 times as high as
   Ratchet and 8 times as wide. The body of update_hero_collision_capsule_dimensions, for every level:
   see hero_features.h. */
    f32 *capsule;

    switch (g_hero.vehicle_mode) {
        case HERO_AS_RATCHET:
            g_hero.capsule_top_target = 0.8f;
            g_hero.capsule_bottom_target = 0.7f;
            g_hero.capsule_radius_target = 0.45f;
            break;
#if HERO_HAS_CLANK
        case HERO_AS_CLANK:
            g_hero.capsule_top_target = 0.59999996f;
            g_hero.capsule_bottom_target = 0.45000002f;
            g_hero.capsule_radius_target = 0.3f;
            break;
#endif
#if HERO_HAS_GIANT_CLANK
        case HERO_AS_GIANT_CLANK:
            g_hero.capsule_top_target = 5.25f;
            g_hero.capsule_bottom_target = 4.45f;
            g_hero.capsule_radius_target = 3.75f;
            break;
#endif
        case HERO_AS_HOLOGUISE:
            g_hero.capsule_top_target = 0.8f;
            g_hero.capsule_bottom_target = 0.6f;
            g_hero.capsule_radius_target = 0.45f;
            break;
    }
    if (g_hero.state.control_mode == HERO_MODE_JUMP) {
        if (g_hero.state_timer > g_hero.takeoff_frame && g_hero.past_jump_apex == 0) {
            g_hero.capsule_bottom_target = g_hero.jump_capsule_bottom;
        }
    } else if (g_hero.state.current == HERO_STATE_FALL) {
        g_hero.capsule_bottom_target = 0.5f;
    } else if (g_hero.state.current == HERO_STATE_CROUCH) {
        g_hero.capsule_top_target = 0.35000002f; /* one float step more than 0.35 */
#if HERO_HAS_SWIM
    } else if (g_hero.state.control_mode == HERO_MODE_SWIM || g_hero.state.control_mode == HERO_MODE_WATER_SURFACE) {
        g_hero.capsule_top_target = 0.0f;
        g_hero.capsule_bottom_target = 0.0f;
#endif
#if HERO_HAS_ICE
    } else if (g_hero.on_ice_ground != 0 && g_hero.grounded_frames != 0) {
        g_hero.capsule_top_target = 0.8f;
        g_hero.capsule_bottom_target = 0.9f;
#endif
    } else if (g_hero.state.current == HERO_STATE_FREEZE_IN_WATER) {
        g_hero.capsule_radius_target = 0.8f;
    }
    /* Nearer to a wall than half the radius it keeps its size, so that it does not grow into the wall (assumed). */
    if (g_hero.wall_hit != 0 && g_hero.state.prev_control_mode != HERO_MODE_WATER_SURFACE &&
        g_hero.state.control_mode != HERO_MODE_SWIM && g_hero.in_water == 0) {
        f32 distance = vec_distance_xy(&g_hero.wall_contact_point, &g_hero.motion.pos);

        if (!(g_hero.capsule_radius * 0.5f < distance)) {
            return;
        }
    }
    capsule = &g_hero.capsule_top; /* 1: capsule_bottom, 5: capsule_radius, 6: its speed */
    ApproachValue(capsule, g_hero.capsule_top_target, frame_scale * 0.02f);
    ApproachValue(capsule + 1, g_hero.capsule_bottom_target, frame_scale * 0.02f);
    Spring(capsule + 5, capsule + 6, g_hero.capsule_radius_target, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f,
           g_frame_time * 4.0f);
